import json
import math
import re
from pathlib import Path


PRESETS = (
    "fast_exp",
    "fast_gelu",
    "fast_silu",
    "fast_rsqrt",
    "fast_sigmoid",
    "fast_atan2",
    "fast_hypot",
    "fast_pow",
)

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
        records[_unique_key(records, tier, entry["source"])] = entry


def _run_quick_main(preset, root):
    import config
    import sync_hof

    source = Path(config.__file__).read_text(encoding="utf-8")
    source, replacements = re.subn(
        r'^ACTIVE_PRESET\s*=\s*["\'][^"\']+["\']\s*$',
        f'ACTIVE_PRESET = "{preset}"',
        source,
        count=1,
        flags=re.MULTILINE,
    )
    if replacements != 1:
        raise RuntimeError("Could not select the missing preset in config.py")
    exec(compile(source, str(config.__file__), "exec"), config.__dict__)
    config.GENERATIONS = 50
    config.MIGRATION_INTERVAL = 25
    config.ISLAND_POP = 64
    config.TRAIN_SAMPLES = 256
    config.POLISH_SAMPLES = 512
    config.VAL_SAMPLES = 1_000_000

    sync_hof.sync_from_github = lambda *args, **kwargs: {}
    import main

    main.sync_from_github = lambda *args, **kwargs: {}
    main.run_evolution(seed=2026)
    if not (root / f"{preset}_kernels.hpp").is_file():
        raise RuntimeError(f"Quick main.py pass did not create {preset}_kernels.hpp")


def rebuild(root=None, run_missing=True):
    root = Path(root) if root is not None else Path(__file__).resolve().parent
    hpp_dir = root / "hpp"
    hof_path = root / "hall_of_fame.json"
    with hof_path.open("r", encoding="utf-8") as file:
        hall_of_fame = json.load(file)
    if not isinstance(hall_of_fame, dict):
        raise ValueError(f"{hof_path} must contain a JSON object at the top level")

    candidates = []
    for directory in (root, hpp_dir):
        if directory.is_dir():
            candidates.extend(sorted(directory.glob("*_kernels.hpp")))

    imported_count = 0
    header_presets = set()
    for path in candidates:
        preset = path.name.removesuffix("_kernels.hpp")
        if preset not in PRESETS:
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

    missing = [preset for preset in PRESETS if preset not in header_presets]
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
            header = root / f"{preset}_kernels.hpp"
            records = hall_of_fame[preset]
            for tier, entry in parse_header(header):
                _merge_record(records, tier, entry)
                imported_count += 1

    still_missing = [preset for preset in PRESETS if not hall_of_fame.get(preset)]
    if still_missing:
        raise RuntimeError(f"No benchmark records found for: {', '.join(still_missing)}")

    hof_path.write_text(
        json.dumps(hall_of_fame, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )

    from sync_hof import write_preset_header

    for preset in PRESETS:
        write_preset_header(preset, hall_of_fame[preset], str(root))
        write_preset_header(preset, hall_of_fame[preset], str(hpp_dir))

    from generate_report import generate_report

    generate_report(hof_path=str(hof_path))
    return imported_count, hall_of_fame


if __name__ == "__main__":
    count, results = rebuild()
    print(f"Imported {count} tier records; rebuilt {len(results)} presets.")
