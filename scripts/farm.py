import argparse
import json
import os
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

INCLUDE_DIR = ROOT / "include"
RESULTS_DIR = ROOT / "bench" / "results"
CONFIG_PATH = ROOT / "src" / "config.py"
HOF_PATH = ROOT / "hall_of_fame.json"

PRESETS = [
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
]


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


def main():
    parser = argparse.ArgumentParser(description="Run the continuous kernel farm.")
    parser.add_argument(
        "--minutes",
        type=int,
        default=os.environ.get("FARM_MINUTES", "45"),
        help="farm budget in minutes (default: FARM_MINUTES or 45)",
    )
    args = parser.parse_args()
    if args.minutes <= 0:
        parser.error("--minutes must be greater than zero")

    sync_from_github(
        hof_path=str(HOF_PATH),
        regenerate=False,
        prune_invalid=False,
    )
    with CONFIG_PATH.open("r", encoding="utf-8") as file:
        original_config = file.read()

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    end_time = time.monotonic() + args.minutes * 60
    improved_records = 0
    cycle = 0

    print(f"[*] Запуск автономного фарма на {args.minutes} минут. Пресеты: {PRESETS}")
    try:
        while time.monotonic() < end_time:
            cycle += 1
            for preset in PRESETS:
                remaining = int(end_time - time.monotonic())
                if remaining <= 0:
                    break

                print(
                    f"\n=== КРУГ {cycle} | ПРЕСЕТ: {preset} | Осталось: "
                    f"{remaining // 60} мин {remaining % 60} сек ==="
                )
                with CONFIG_PATH.open("r", encoding="utf-8") as file:
                    code = file.read()

                updated, count = re.subn(
                    r"(?m)^ACTIVE_PRESET\s*=.*$",
                    f'ACTIVE_PRESET = "{preset}"',
                    code,
                    count=1,
                )
                if count != 1:
                    raise RuntimeError("Could not find ACTIVE_PRESET in config.py")
                with CONFIG_PATH.open("w", encoding="utf-8") as file:
                    file.write(updated)

                with tempfile.TemporaryDirectory(prefix=f"numba-{preset}-") as cache_dir:
                    environment = os.environ.copy()
                    environment["NUMBA_CACHE_DIR"] = cache_dir
                    before = _read_records()
                    result = subprocess.run(
                        [sys.executable, "main.py"],
                        cwd=ROOT,
                        env=environment,
                    )
                    if result.returncode != 0:
                        raise SystemExit(result.returncode)
                    improved_records += _merge_improvements(before)

                    before = _read_records()
                    result = subprocess.run(
                        [sys.executable, "-m", "src.remez_polisher"],
                        cwd=ROOT,
                        env=environment,
                    )
                    if result.returncode != 0:
                        raise SystemExit(result.returncode)
                    improved_records += _merge_improvements(before)

                timestamp = time.strftime("%H%M%S")
                for filename in os.listdir(INCLUDE_DIR):
                    if filename.endswith("_kernels.hpp"):
                        new_name = filename.replace(
                            "_kernels.hpp", f"_{timestamp}.hpp"
                        )
                        shutil.copy2(INCLUDE_DIR / filename, RESULTS_DIR / new_name)
                        print(f"[+] Сохранено в bench/results/{new_name}")

            before = _read_records()
            sync_from_github(regenerate=False, prune_invalid=False)
            improved_records += _merge_improvements(before)
    finally:
        with CONFIG_PATH.open("w", encoding="utf-8") as file:
            file.write(original_config)
        print(f"IMPROVED_RECORDS={improved_records}", flush=True)

    print(
        f"\n[*] Время вышло ({args.minutes} минут прошло). "
        "Результаты сохранены в bench/results/."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
