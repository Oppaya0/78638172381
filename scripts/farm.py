import argparse
import json
import os
import random
import re
import shutil
import sys
import tempfile
import time
import subprocess
from pathlib import Path

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from scripts.sync_hof import _record_score, sync_from_github
from scripts.presets import PRESETS

INCLUDE_DIR = ROOT / "include"
RESULTS_DIR = ROOT / "bench" / "results"
HOF_PATH = ROOT / "hall_of_fame.json"
FARM_STATE_PATH = ROOT / "farm_state.json"

NEW_PRESETS = [
    "fast_inv_sqrt_rsqrt",
    "fast_exp_decay",
    "fast_smoothstep_hermite",
    "fast_quat_slerp_approx",
    "fast_gravity_falloff",
    "fast_gaussian",
    "fast_erf",
    "fast_bessel_j0",
]


def _resolve_presets(value):
    if value is None:
        return list(PRESETS)

    raw_value = value.strip()
    if raw_value == "new":
        requested = NEW_PRESETS.copy()
    else:
        requested = [name.strip() for name in raw_value.split(",")]
        if not raw_value or any(not name for name in requested):
            raise ValueError("--presets must contain one or more preset names")

    unknown = [name for name in requested if name not in PRESETS]
    if unknown:
        raise ValueError(
            "unknown preset name(s): "
            + ", ".join(unknown)
            + f". Available presets: {', '.join(PRESETS)}"
        )

    selected = []
    for name in requested:
        if name not in selected:
            selected.append(name)
    return selected


def _read_records():
    with HOF_PATH.open("r", encoding="utf-8") as file:
        records = json.load(file)
    if not isinstance(records, dict):
        raise ValueError(f"{HOF_PATH} must contain a JSON object at the top level")
    return records


def _count_improvements(before, after):
    improved = 0
    for preset, tiers in after.items():
        if not isinstance(tiers, dict):
            continue
        previous_tiers = before.get(preset, {})
        if not isinstance(previous_tiers, dict):
            previous_tiers = {}
        for tier, entry in tiers.items():
            if entry == previous_tiers.get(tier):
                continue
            new_score = _record_score(preset, entry)
            if new_score is None:
                continue
            old_score = _record_score(preset, previous_tiers.get(tier))
            if old_score is None or new_score < old_score:
                improved += 1
    return improved


def _merge_improvements(before):
    return _count_improvements(before, _read_records())


def _read_farm_state():
    if not FARM_STATE_PATH.exists():
        return {"stale_runs": {}}
    try:
        with FARM_STATE_PATH.open("r", encoding="utf-8") as file:
            state = json.load(file)
    except json.JSONDecodeError as error:
        print(
            f"[!] Warning: Could not parse farm state at {FARM_STATE_PATH}: "
            f"{error}. Resetting stale-run counters.",
            file=sys.stderr,
        )
        return {"stale_runs": {}}
    if not isinstance(state, dict) or not isinstance(
        state.get("stale_runs"), dict
    ):
        raise ValueError(f"{FARM_STATE_PATH} must contain a stale_runs object")
    for preset, count in state["stale_runs"].items():
        if (
            not isinstance(preset, str)
            or not isinstance(count, int)
            or isinstance(count, bool)
            or count < 0
        ):
            raise ValueError(
                f"{FARM_STATE_PATH} contains an invalid stale run count"
            )
    return {"stale_runs": state["stale_runs"]}


def _write_farm_state(state):
    temporary_path = None
    try:
        with tempfile.NamedTemporaryFile(
            "w",
            encoding="utf-8",
            dir=FARM_STATE_PATH.parent,
            prefix=f"{FARM_STATE_PATH.name}.",
            suffix=".tmp",
            delete=False,
        ) as file:
            temporary_path = Path(file.name)
            json.dump(state, file, indent=2)
            file.write("\n")
            file.flush()
            os.fsync(file.fileno())
        os.replace(temporary_path, FARM_STATE_PATH)
    finally:
        if temporary_path is not None and temporary_path.exists():
            temporary_path.unlink()

_SNAPSHOT_SUFFIX_RE = re.compile(r"(?:\d{6}|\d{8}_\d{6})")


def _snapshot_include_headers(preset):
    """Keep only the newest result snapshot for *preset*.

    Only the header for the preset that just ran is copied. Older
    timestamped snapshots for that preset are removed first. Both the
    current ``{preset}_{timestamp}.hpp`` naming and the legacy
    ``{preset}_kernels_{timestamp}.hpp`` naming are recognized. The
    timestamp check prevents a short preset name such as ``fast_exp``
    from pruning snapshots belonging to ``fast_exp_decay``.
    """
    source = INCLUDE_DIR / f"{preset}_kernels.hpp"
    if not source.is_file():
        return None

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    prefix = f"{preset}_"
    for stale in RESULTS_DIR.glob(f"{preset}_*.hpp"):
        suffix = stale.name[len(prefix) : -len(".hpp")]
        if suffix.startswith("kernels_"):
            suffix = suffix[len("kernels_") :]
        if _SNAPSHOT_SUFFIX_RE.fullmatch(suffix):
            stale.unlink(missing_ok=True)

    timestamp = time.strftime("%Y%m%d_%H%M%S")
    snapshot = RESULTS_DIR / f"{preset}_{timestamp}.hpp"
    shutil.copy2(source, snapshot)
    print(f"[+] Сохранено в bench/results/{snapshot.name}")
    return snapshot


def main():
    parser = argparse.ArgumentParser(description="Run the continuous kernel farm.")
    parser.add_argument(
        "--minutes",
        type=int,
        default=os.environ.get("FARM_MINUTES", "45"),
        help="farm budget in minutes (default: FARM_MINUTES or 45)",
    )
    parser.add_argument(
        "--presets",
        default=None,
        help=(
            "comma-separated preset names, or 'new' for the new targets "
            "(default: all presets)"
        ),
    )
    parser.add_argument(
        "--runs",
        type=int,
        default=None,
        help=(
            "exact full main.py + Remez iterations per selected preset; "
            "when set, --minutes is ignored"
        ),
    )
    args = parser.parse_args()
    try:
        selected_presets = _resolve_presets(args.presets)
    except ValueError as error:
        parser.error(str(error))
    if args.runs is not None and args.runs <= 0:
        parser.error("--runs must be greater than zero")
    if args.runs is None and args.minutes <= 0:
        parser.error("--minutes must be greater than zero")

    farm_state = _read_farm_state()
    stale_runs = farm_state["stale_runs"]
    default_ci_mode = args.presets is None

    def active_presets():
        if not default_ci_mode:
            return selected_presets.copy()
        active = []
        for preset in selected_presets:
            if stale_runs.get(preset, 0) >= 10:
                print(f"[~] Skipping plateaued preset: {preset}")
            else:
                active.append(preset)
        return active

    if default_ci_mode and not active_presets():
        return 0

    sync_from_github(
        hof_path=str(HOF_PATH),
        regenerate=False,
        prune_invalid=False,
    )
    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    end_time = (
        time.monotonic() + args.minutes * 60
        if args.runs is None
        else None
    )
    improved_records = 0

    if args.runs is None:
        print(
            f"[*] Запуск автономного фарма на {args.minutes} минут. "
            f"Пресеты: {selected_presets}"
        )
    else:
        print(
            f"[*] Запуск автономного фарма: {args.runs} итераций на пресет. "
            f"Пресеты: {selected_presets}"
        )

    def run_preset(preset, cycle, remaining=None):
        if remaining is None:
            print(
                f"\n=== ИТЕРАЦИЯ {cycle}/{args.runs} | ПРЕСЕТ: {preset} ==="
            )
        else:
            print(
                f"\n=== КРУГ {cycle} | ПРЕСЕТ: {preset} | Осталось: "
                f"{remaining // 60} мин {remaining % 60} сек ==="
            )

        improvements = 0
        with tempfile.TemporaryDirectory(prefix=f"numba-{preset}-") as cache_dir:
            environment = os.environ.copy()
            environment["NUMBA_CACHE_DIR"] = cache_dir
            environment["GP_PRESET"] = preset
            before = _read_records()
            result = subprocess.run(
                [sys.executable, "main.py"],
                cwd=ROOT,
                env=environment,
            )
            if result.returncode != 0:
                print(f"[!] Warning: {preset} failed, skipping...")
                return improvements, False
            improvements += _merge_improvements(before)

            before = _read_records()
            result = subprocess.run(
                [sys.executable, "-m", "src.remez_polisher"],
                cwd=ROOT,
                env=environment,
            )
            if result.returncode != 0:
                print(f"[!] Warning: {preset} failed, skipping...")
                return improvements, False
            improvements += _merge_improvements(before)

        _snapshot_include_headers(preset)
        return improvements, True

    def update_stale_runs(preset, improvements, completed):
        if improvements:
            stale_runs[preset] = 0
        elif completed:
            stale_runs[preset] = stale_runs.get(preset, 0) + 1
        else:
            return
        _write_farm_state(farm_state)

    try:
        if args.runs is None:
            cycle = 0
            while time.monotonic() < end_time:
                cycle += 1
                cycle_presets = active_presets()
                if not cycle_presets:
                    break
                random.shuffle(cycle_presets)
                for preset in cycle_presets:
                    remaining = int(end_time - time.monotonic())
                    if remaining <= 0:
                        break
                    improvements, completed = run_preset(
                        preset, cycle, remaining
                    )
                    improved_records += improvements
                    update_stale_runs(preset, improvements, completed)

                before = _read_records()
                sync_from_github(regenerate=False, prune_invalid=False)
                improved_records += _merge_improvements(before)
        else:
            for cycle in range(1, args.runs + 1):
                cycle_presets = active_presets()
                if not cycle_presets:
                    break
                random.shuffle(cycle_presets)
                for preset in cycle_presets:
                    improvements, completed = run_preset(preset, cycle)
                    improved_records += improvements
                    update_stale_runs(preset, improvements, completed)

                before = _read_records()
                sync_from_github(regenerate=False, prune_invalid=False)
                improved_records += _merge_improvements(before)
    finally:
        print(f"IMPROVED_RECORDS={improved_records}", flush=True)

    if args.runs is None:
        print(
            f"\n[*] Время вышло ({args.minutes} минут прошло). "
            "Результаты сохранены в bench/results/."
        )
    else:
        print(
            f"\n[*] Завершено {args.runs} итераций на каждый выбранный пресет. "
            "Результаты сохранены в bench/results/."
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
