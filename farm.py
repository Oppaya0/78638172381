import os
import re
import shutil
import sys
import tempfile
import time
import subprocess
from pathlib import Path

sys.dont_write_bytecode = True

from sync_hof import sync_from_github

MAX_MINUTES = 320
END_TIME = time.time() + MAX_MINUTES * 60
ROOT = Path(__file__).resolve().parent
os.chdir(ROOT)

os.makedirs("results", exist_ok=True)

CONFIG_PATH = ROOT / "config.py"
sync_from_github()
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
                    [sys.executable, "remez_polisher.py"],
                    cwd=ROOT,
                    env=environment,
                )
                if result.returncode != 0:
                    raise SystemExit(result.returncode)

            timestamp = time.strftime("%H%M%S")
            for filename in os.listdir(ROOT):
                if filename.endswith("_kernels.hpp"):
                    new_name = filename.replace("_kernels.hpp", f"_{timestamp}.hpp")
                    shutil.copy2(ROOT / filename, ROOT / "results" / new_name)
                    print(f"[+] Сохранено в results/{new_name}")

        sync_from_github()
finally:
    with open(CONFIG_PATH, "w", encoding="utf-8") as f:
        f.write(original_config)

print(f"\n[*] Время вышло ({MAX_MINUTES} минут прошло). Все результаты сохранены в папку results/.")
