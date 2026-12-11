import os
import re
import time
import shutil
import subprocess

MAX_MINUTES = 10
END_TIME = time.time() + MAX_MINUTES * 60

os.makedirs("results", exist_ok=True)

with open("config.py", "r", encoding="utf-8") as f:
    cfg_text = f.read()

if re.search(r'ACTIVE_PRESET\s*=\s*["\']', cfg_text):
    presets = ['"fast_exp"', '"fast_gelu"', '"fast_silu"', '"fast_rsqrt"', '"fast_sigmoid"']
else:
    presets = ["1", "2", "3", "4", "5"]

print(f"[*] Запуск автономного фарма на {MAX_MINUTES} минут. Пресеты: {presets}")
cycle = 0

while time.time() < END_TIME:
    cycle += 1
    for p in presets:
        rem = int(END_TIME - time.time())
        if rem <= 0:
            break

        print(f"\n=== КРУГ {cycle} | ПРЕСЕТ: {p} | Осталось: {rem // 60} мин {rem % 60} сек ===")
        with open("config.py", "r", encoding="utf-8") as f:
            code = f.read()

        code = re.sub(r"ACTIVE_PRESET\s*=\s*[^\r\n#]+", f"ACTIVE_PRESET = {p} ", code, count=1)
        with open("config.py", "w", encoding="utf-8") as f:
            f.write(code)

        if os.path.exists("__pycache__"):
            shutil.rmtree("__pycache__", ignore_errors=True)

        res = subprocess.run(["python", "main.py"])
        if res.returncode != 0:
            print("[!] Ошибка при запуске main.py! Останавливаю цикл, чтобы вы увидели текст ошибки выше.")
            exit(1)

        ts = time.strftime("%H%M%S")
        for fname in os.listdir("."):
            if fname.endswith("_kernels.hpp"):
                new_name = fname.replace("_kernels.hpp", f"_{ts}.hpp")
                shutil.move(fname, os.path.join("results", new_name))
                print(f"[+] Сохранено в results/{new_name}")

print("\n[*] Время вышло (10 минут прошло). Все результаты сохранены в папку results/.")
