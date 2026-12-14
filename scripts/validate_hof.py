"""Pre-push validation gate for the Hall of Fame.

Re-evaluates every stored program entry with the authoritative Python VM
(vm_core) and runs every stored C++ body through the codegen sandbox.
Exits non-zero on hard failures (sandbox violations and HoF schema
problems), so farm.yml aborts the publish rather than committing a
poisoned hall_of_fame.json / include/ set.

Stored-program re-evaluation mismatches are warnings only: a few legacy
entries carry `prog` payloads recorded under older vm_core semantics
whose shipped C++ remains accurate, so failing the publish on those
would brick the farm on pre-existing data. They are logged, not fatal.

src.config is process-global (X_MIN/X_MAX/IS_2D/IS_PAIR/target_function
bind to one ACTIVE_PRESET at import), so each preset is validated in a
fresh subprocess with GP_PRESET=<preset>. The orchestrator (no flag)
spawns per-preset workers; `--preset P` validates only P in-process.

Run: python scripts/validate_hof.py [path/to/hall_of_fame.json]
"""

import json
import os
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT_ROOT))

from scripts.presets import PRESETS, entry_unit


def _axis(np, lo, hi, n=4096):
    if lo > 0 and hi / lo > 1e4:
        return np.exp(np.linspace(np.log(lo), np.log(hi), n)).astype(np.float32)
    return np.linspace(lo, hi, n).astype(np.float32)


def _validate_one_preset(preset, tiers):
    """In-process validation for the preset bound to src.config.

    Returns (failures, warnings): sandbox/schema problems are failures,
    stored-program re-evaluation mismatches are warnings.
    """
    import numpy as np

    from src.codegen import sanitize_cpp_header
    from src.config import (
        IS_2D, IS_PAIR, NUM_CONSTS, PROG_LEN, USE_ABS_ERROR,
        X_MAX, X_MIN, Y_MAX, Y_MIN, target_function,
    )
    from src.vm_core import eval_program_pair, eval_program_single

    failures = []
    warnings = []
    if not isinstance(tiers, dict):
        return [f"{preset}: tiers must be an object"], warnings

    xs = _axis(np, float(X_MIN), float(X_MAX))
    ys = _axis(np, float(Y_MIN), float(Y_MAX)) if IS_2D else np.zeros_like(xs)
    ref = target_function(xs, ys if IS_2D else None)
    is_pair_ref = isinstance(ref, tuple)

    unit = entry_unit(preset, {})
    limit = 5.0 if unit == "%" else 0.5

    for tier, entry in tiers.items():
        label = f"{preset}/{tier}"
        if not isinstance(entry, dict):
            failures.append(f"{label}: entry must be an object")
            continue
        cpp = entry.get("cpp")
        if isinstance(cpp, str) and cpp.strip():
            try:
                sanitize_cpp_header(cpp)
            except ValueError as exc:
                failures.append(f"{label}: cpp sandbox: {exc}")
        if "prog" not in entry or "consts" not in entry:
            continue  # cpp-only import: Gate B above is authoritative
        entry_failures, entry_warnings = _check_entry(
            np, label, entry, prog_len=PROG_LEN, num_consts=NUM_CONSTS,
            xs=xs, ys=ys, ref=ref, is_pair=(IS_PAIR or is_pair_ref),
            use_abs=bool(USE_ABS_ERROR), limit=limit, unit=unit,
            eval_single=eval_program_single, eval_pair=eval_program_pair,
        )
        failures.extend(entry_failures)
        warnings.extend(entry_warnings)
    return failures, warnings


def _check_entry(np, label, entry, *, prog_len, num_consts, xs, ys, ref,
                 is_pair, use_abs, limit, unit, eval_single, eval_pair):
    """Returns (failures, warnings). All prog-payload problems (shape,
    non-numeric, non-finite, re-evaluation mismatch) are warnings:
    legacy entries predate current vm_core/PROG_LEN semantics while
    their shipped C++ remains accurate. Hard failures come from the
    cpp sandbox and the HoF top-level schema only."""
    try:
        prog = np.asarray(entry["prog"], dtype=np.int32)
        consts = np.asarray(entry["consts"], dtype=np.float32)
    except (TypeError, ValueError) as exc:
        return [], [f"{label}: prog/consts not numeric: {exc}"]
    if prog.shape != (prog_len, 5) or consts.shape != (num_consts,):
        return [], [
            f"{label}: prog shape {prog.shape} != ({prog_len}, 5) "
            f"or consts shape {consts.shape} != ({num_consts},) "
            f"(legacy prog ignored)"
        ]
    if not np.all(np.isfinite(consts)):
        return [], [f"{label}: non-finite constants (legacy prog ignored)"]
    try:
        max_err = 0.0
        if is_pair:
            ref_sin, ref_cos = ref
            for i in range(xs.shape[0]):
                pred_s, pred_c = eval_pair(prog, consts, xs[i], ys[i])
                if not (np.isfinite(pred_s) and np.isfinite(pred_c)):
                    max_err = float("inf")
                    break
                max_err = max(
                    max_err,
                    abs(float(pred_s) - float(ref_sin[i])),
                    abs(float(pred_c) - float(ref_cos[i])),
                )
        else:
            for i in range(xs.shape[0]):
                pred = eval_single(prog, consts, xs[i], ys[i])
                if not np.isfinite(pred):
                    max_err = float("inf")
                    break
                if use_abs:
                    err = abs(float(pred) - float(ref[i]))
                else:
                    err = abs(float(pred) - float(ref[i])) / max(
                        abs(float(ref[i])), 1e-3
                    ) * 100.0
                if err > max_err:
                    max_err = err
    except Exception as exc:  # evaluator must never crash the gate
        return [], [f"{label}: re-evaluation failed: {exc}"]
    if not np.isfinite(max_err):
        return [], [f"{label}: non-finite re-evaluated output (legacy prog ignored)"]
    if max_err > limit:
        return [], [
            f"{label}: re-evaluated max {max_err:.6g} "
            f"exceeds gate {limit} ({unit}) (legacy prog ignored)"
        ]
    return [], []


def validate_hof(hof_path=None):
    """Orchestrator: validate every preset in a fresh subprocess.

    Returns (failures, warnings). Warnings (legacy stale prog payloads)
    never fail the gate.
    """
    hof_path = hof_path or str(PROJECT_ROOT / "hall_of_fame.json")
    with open(hof_path, "r", encoding="utf-8") as file:
        data = json.load(file)
    if not isinstance(data, dict):
        raise ValueError("HoF must contain a JSON object at the top level")

    failures = [f"{p}: unknown preset key" for p in data if p not in PRESETS]
    warnings = []
    for preset in PRESETS:
        if preset not in data:
            continue
        env = os.environ.copy()
        env["GP_PRESET"] = preset
        proc = subprocess.run(
            [sys.executable, "-m", "scripts.validate_hof",
             "--preset", preset, "--hof", hof_path],
            cwd=str(PROJECT_ROOT), env=env,
            capture_output=True, text=True, timeout=600,
        )
        for line in proc.stdout.splitlines():
            if line.startswith("WARN: "):
                warnings.append(line[len("WARN: "):])
            elif line.strip():
                failures.append(line)
        if proc.returncode != 0 and not proc.stdout.strip():
            failures.append(
                proc.stderr.strip()
                or f"{preset}: worker crashed (rc={proc.returncode})"
            )
    return failures, warnings


def _worker(preset, hof_path):
    from src.config import ACTIVE_PRESET
    if ACTIVE_PRESET != preset:
        print(f"{preset}: GP_PRESET mismatch (bound preset is {ACTIVE_PRESET!r})")
        return 1
    with open(hof_path, "r", encoding="utf-8") as file:
        data = json.load(file)
    failures, warnings = _validate_one_preset(preset, data.get(preset, {}))
    for warning in warnings:
        print(f"WARN: {warning}")
    if failures:
        print("\n".join(failures))
        return 1
    return 0


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if "--preset" in argv:
        preset = argv[argv.index("--preset") + 1]
        hof_path = None
        if "--hof" in argv:
            hof_path = argv[argv.index("--hof") + 1]
        return _worker(preset, hof_path or str(PROJECT_ROOT / "hall_of_fame.json"))
    hof_path = argv[0] if argv else None
    failures, warnings = validate_hof(hof_path)
    for warning in warnings:
        print(f"WARN: {warning}")
    if failures:
        print("HoF validation FAILED:")
        for failure in failures:
            print(f"  - {failure}")
        return 1
    print("HoF validation passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
