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
from scripts.sync_hof import sync_from_github

MAX_MINUTES = 320
END_TIME = time.time() + MAX_MINUTES * 60
os.chdir(ROOT)

INCLUDE_DIR = ROOT / "include"
RESULTS_DIR = ROOT / "bench" / "results"
RESULTS_DIR.mkdir(parents=True, exist_ok=True)

CONFIG_PATH = ROOT / "src" / "config.py"
sync_from_github(hof_path=str(ROOT / "hall_of_fame.json"))
with open(CONFIG_PATH, "r", encoding="utf-8") as f:
    original_config = f.read()

presets = [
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

print(f"[*] Запуск автономного фарма на {MAX_MINUTES} минут. Пресеты: {presets}")
cycle = 0

try:
    while time.time() < END_TIME:
        cycle += 1
        for preset in presets:
            rem = int(END_TIME - time.time())
            if rem <= 0:
                break

            print(f"\n=== КРУГ {cycle} | ПРЕСЕТ: {preset} | Осталось: {rem // 60} мин {rem % 60} сек ===")
            with open(CONFIG_PATH, "r", encoding="utf-8") as f:
                code = f.read()

            updated, count = re.subn(
                r"(?m)^ACTIVE_PRESET\s*=.*$",
                f'ACTIVE_PRESET = "{preset}"',
                code,
                count=1,
            )
            if count != 1:
                raise RuntimeError("Could not find ACTIVE_PRESET in config.py")
            with open(CONFIG_PATH, "w", encoding="utf-8") as f:
                f.write(updated)

            with tempfile.TemporaryDirectory(prefix=f"numba-{preset}-") as cache_dir:
                environment = os.environ.copy()
                environment["NUMBA_CACHE_DIR"] = cache_dir
                result = subprocess.run(
                    [sys.executable, "main.py"], cwd=ROOT, env=environment
                )
                if result.returncode != 0:
                    raise SystemExit(result.returncode)

                result = subprocess.run(
                    [sys.executable, "-m", "src.remez_polisher"],
                    cwd=ROOT,
                    env=environment,
                )
                if result.returncode != 0:
                    raise SystemExit(result.returncode)

            timestamp = time.strftime("%H%M%S")
            for filename in os.listdir(INCLUDE_DIR):
                if filename.endswith("_kernels.hpp"):
                    new_name = filename.replace("_kernels.hpp", f"_{timestamp}.hpp")
                    shutil.copy2(INCLUDE_DIR / filename, RESULTS_DIR / new_name)
                    print(f"[+] Сохранено в bench/results/{new_name}")

        sync_from_github()
finally:
    with open(CONFIG_PATH, "w", encoding="utf-8") as f:
        f.write(original_config)

print(f"\n[*] Время вышло ({MAX_MINUTES} минут прошло). Результаты сохранены в bench/results/.")
