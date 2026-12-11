import json
import math
import os
import re
import sys
import subprocess
import tempfile
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT_ROOT))

PRESETS = (
    "fast_exp",
    "fast_gelu",
    "fast_silu",
    "fast_rsqrt",
    "fast_sigmoid",
    "fast_atan2",
    "fast_hypot",
    "fast_pow",
    "fast_sin_cos",
    "fast_cbrt",
    "fast_log",
)

QUICK_OPTIMIZE_PRESETS = {
    "fast_exp", "fast_pow", "fast_atan2",
    "fast_sin_cos", "fast_cbrt", "fast_log",
}
PERCENT_PRESETS = {"fast_exp", "fast_gelu", "fast_silu", "fast_rsqrt", "fast_sigmoid", "fast_cbrt", "fast_log"}
MAX_ERROR_LIMITS = {"%": 5.0, "abs": 0.5}
LEGACY_TIER_NUMBERS = {
    "fast_exp": {1, 3},
    "fast_sigmoid": {2},
    "fast_silu": {2, 3},
    "fast_pow": {1, 2},
}
TIER_COMMENT = re.compile(
    r"^\s*//\s*(?P<tier>[^|\r\n]+?)\s*\|\s*"
    r"Cycles:\s*(?P<cyc>\d+(?:\.\d+)?)\s*\|\s*"
    r"Mean(?: Err)?:\s*(?P<mean>\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s*"
    r"(?P<mean_unit>%|abs)?\s*\|\s*"
    r"Max(?: Err)?:\s*(?P<max>\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s*"
    r"(?P<max_unit>%|abs)?\s*$"
)


def _finite_number(value):
    try:
        number = float(value)
    except (TypeError, ValueError):
        return None
    return number if math.isfinite(number) else None


def _score(entry):
    mean = _finite_number(entry.get("mean"))
    maximum = _finite_number(entry.get("max"))
    if mean is None or maximum is None:
        return None
    return 0.75 * mean + 0.25 * maximum


def _error_limit(entry, preset):
    unit = entry.get("unit", "%" if preset in PERCENT_PRESETS else "abs")
    return MAX_ERROR_LIMITS.get(unit, -1)


def _legacy_tier_number(name):
    if name.startswith("Ultra-Fast"):
        return 1
    if name.startswith("Balanced"):
        return 2
    if name.startswith("High-Prec"):
        return 3
    return None


def _prune_legacy_tiers(hall_of_fame):
    for preset, tier_numbers in LEGACY_TIER_NUMBERS.items():
        records = hall_of_fame.get(preset)
        if not isinstance(records, dict):
            continue
        for tier in list(records):
            if _legacy_tier_number(tier) in tier_numbers:
                print(f"Removing legacy degraded tier {preset}/{tier}")
                del records[tier]


def parse_header(path):
    text = path.read_text(encoding="utf-8")
    lines = text.splitlines()
    parsed = []
    for index, line in enumerate(lines):
        match = TIER_COMMENT.match(line)
        if match is None:
            continue
        end = index + 1
        while end < len(lines) and TIER_COMMENT.match(lines[end]) is None:
            end += 1
        cpp = "\n".join(lines[index + 1:end]).strip()
        if not cpp:
            raise ValueError(f"{path}: tier {match.group('tier')!r} has no implementation")
        mean_unit = match.group("mean_unit") or match.group("max_unit") or "abs"
        max_unit = match.group("max_unit") or mean_unit
        if mean_unit != max_unit:
            raise ValueError(f"{path}: tier {match.group('tier')!r} has inconsistent error units")
        entry = {
            "cyc": float(match.group("cyc")),
            "mean": float(match.group("mean")),
            "max": float(match.group("max")),
            "unit": "%" if mean_unit == "%" else "abs",
            "cpp": cpp,
            "source": path.name,
        }
        if _score(entry) is None:
            raise ValueError(f"{path}: tier {match.group('tier')!r} has invalid metrics")
        parsed.append((match.group("tier").strip(), entry))
    return parsed


def _same_record(left, right):
    if not all(left.get(key) == right.get(key) for key in ("cyc", "mean", "max")):
        return False
    left_cpp = left.get("cpp")
    right_cpp = right.get("cpp")
    return (
        isinstance(left_cpp, str)
        and isinstance(right_cpp, str)
        and left_cpp.replace("-0f", "-0.0f") == right_cpp.replace("-0f", "-0.0f")
    )


def _unique_key(records, tier, source):
    candidate = f"{tier} [imported from {source}]"
    suffix = 2
    while candidate in records:
        candidate = f"{tier} [imported from {source} #{suffix}]"
        suffix += 1
    return candidate


def _merge_record(records, tier, entry):
    for existing in records.values():
        if isinstance(existing, dict) and _same_record(existing, entry):
            for key, value in entry.items():
                existing.setdefault(key, value)
            return
    if tier not in records:
        records[tier] = entry
    else:
        records[_unique_key(records, tier, entry.get("source", "hall_of_fame"))] = entry


def _run_quick_main(preset, root):
    runner = f"""
import src.config as config
from pathlib import Path
import re
source = Path(config.__file__).read_text(encoding="utf-8")
source, replacements = re.subn(
    r'^ACTIVE_PRESET\\s*=\\s*["\\'][^"\\']+["\\']\\s*$',
    'ACTIVE_PRESET = "{preset}"',
    source,
    count=1,
    flags=re.MULTILINE,
)
if replacements != 1:
    raise RuntimeError("Could not select preset {preset!r} in config.py")
exec(compile(source, str(config.__file__), "exec"), config.__dict__)
config.GENERATIONS = 50
config.MIGRATION_INTERVAL = 25
config.ISLAND_POP = 64
config.TRAIN_SAMPLES = 256
config.POLISH_SAMPLES = 512
config.VAL_SAMPLES = 1_000_000
import scripts.sync_hof as sync_hof
sync_hof.sync_from_github = lambda *args, **kwargs: {{}}
import main
main.sync_from_github = lambda *args, **kwargs: {{}}
main.run_evolution(seed=2026)
"""
    with tempfile.TemporaryDirectory(prefix=f"numba-{preset}-") as cache_dir:
        environment = os.environ.copy()
        environment["NUMBA_CACHE_DIR"] = cache_dir
        result = subprocess.run(
            [sys.executable, "-c", runner],
            cwd=root,
            env=environment,
            check=False,
        )
    if result.returncode:
        raise RuntimeError(f"Quick main.py pass failed for {preset} with exit code {result.returncode}")
    if not (root / "include" / f"{preset}_kernels.hpp").is_file():
        raise RuntimeError(f"Quick main.py pass did not create include/{preset}_kernels.hpp")


def rebuild(root=None, run_missing=True):
    root = Path(root) if root is not None else PROJECT_ROOT
    include_dir = root / "include"
    hof_path = root / "hall_of_fame.json"
    with hof_path.open("r", encoding="utf-8") as file:
        hall_of_fame = json.load(file)
    if not isinstance(hall_of_fame, dict):
        raise ValueError(f"{hof_path} must contain a JSON object at the top level")

    _prune_legacy_tiers(hall_of_fame)
    pruned_count = 0
    include_dir.mkdir(parents=True, exist_ok=True)
    for preset in sorted(QUICK_OPTIMIZE_PRESETS):
        records = hall_of_fame.get(preset)
        if not isinstance(records, dict):
            records = {}
        for tier in records:
            print(f"Resetting {preset}/{tier}: replacing it with a fresh v6.3 run")
            pruned_count += 1
        hall_of_fame[preset] = {}
        header_path = include_dir / f"{preset}_kernels.hpp"
        if header_path.is_file():
            header_path.unlink()
    if pruned_count:
        hof_path.write_text(
            json.dumps(hall_of_fame, indent=2, ensure_ascii=False) + "\n",
            encoding="utf-8",
        )

    candidates = []
    if include_dir.is_dir():
        candidates.extend(sorted(include_dir.glob("*_kernels.hpp")))

    imported_count = 0
    header_presets = set()
    for path in candidates:
        preset = path.name.removesuffix("_kernels.hpp")
        if preset not in PRESETS:
            continue
        if preset in QUICK_OPTIMIZE_PRESETS:
            print(f"Skipping pre-pass {preset} header: {path.name}")
            continue
        parsed = parse_header(path)
        if not parsed:
            continue
        header_presets.add(preset)
        records = hall_of_fame.setdefault(preset, {})
        if not isinstance(records, dict):
            raise ValueError(f"{hof_path}: preset {preset!r} must contain an object")
        for tier, entry in parsed:
            _merge_record(records, tier, entry)
            imported_count += 1

    missing = [
        preset for preset in PRESETS
        if preset not in header_presets or preset in QUICK_OPTIMIZE_PRESETS
    ]
    if missing and run_missing:
        for preset in missing:
            _run_quick_main(preset, root)
            with hof_path.open("r", encoding="utf-8") as file:
                updated_hof = json.load(file)
            if not isinstance(updated_hof, dict):
                raise ValueError(f"{hof_path} must contain a JSON object at the top level")
            for updated_preset, updated_records in updated_hof.items():
                if not isinstance(updated_records, dict):
                    continue
                current = hall_of_fame.setdefault(updated_preset, {})
                if not isinstance(current, dict):
                    raise ValueError(f"{hof_path}: preset {updated_preset!r} must contain an object")
                for updated_tier, updated_entry in updated_records.items():
                    if isinstance(updated_entry, dict):
                        _merge_record(current, updated_tier, updated_entry)
            header = include_dir / f"{preset}_kernels.hpp"
            records = hall_of_fame[preset]
            for tier, entry in parse_header(header):
                _merge_record(records, tier, entry)
                imported_count += 1

    _prune_legacy_tiers(hall_of_fame)
    for preset in PRESETS:
        records = hall_of_fame.get(preset)
        if not isinstance(records, dict):
            continue
        for tier, entry in list(records.items()):
            if not isinstance(entry, dict):
                reason = "invalid tier record"
            elif not isinstance(entry.get("prog"), list) or not isinstance(entry.get("consts"), list):
                reason = "missing serialized program or constants"
            else:
                maximum = _finite_number(entry.get("max"))
                limit = _error_limit(entry, preset)
                if maximum is None:
                    reason = "invalid maximum error"
                elif maximum > limit:
                    reason = f"maximum error {maximum:g} exceeds {limit:g}"
                else:
                    continue
            print(f"Pruning {preset}/{tier}: {reason}")
            del records[tier]

    still_missing = [preset for preset in PRESETS if not hall_of_fame.get(preset)]
    if still_missing:
        raise RuntimeError(f"No benchmark records found for: {', '.join(still_missing)}")

    hof_path.write_text(
        json.dumps(hall_of_fame, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )

    from scripts.sync_hof import write_preset_header

    for preset in PRESETS:
        write_preset_header(preset, hall_of_fame[preset], str(include_dir))

    from scripts.generate_report import generate_report

    generate_report(hof_path=str(hof_path))
    return imported_count, hall_of_fame


if __name__ == "__main__":
    count, results = rebuild()
    print(f"Imported {count} tier records; rebuilt {len(results)} presets.")
