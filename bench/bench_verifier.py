import os
import re
import time
import ctypes
import subprocess
import sys
import numpy as np
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parents[1]
BENCH_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(PROJECT_ROOT))
from src.config import PRESET_NAME, IS_2D, X_MIN, X_MAX, Y_MIN, Y_MAX, target_function

def build_and_bench(hpp_file=None, n_elems=16_777_216, runs=25):
    hpp_file = Path(hpp_file) if hpp_file else PROJECT_ROOT / "include" / f"{PRESET_NAME}_kernels.hpp"
    if not hpp_file.is_file():
        print(f"[!] Файл {hpp_file} ещё не создан.")
        return

    with hpp_file.open("r", encoding="utf-8") as f:
        code = f.read()

    tiers = sorted(set(re.findall(rf"{PRESET_NAME}_tier(\d+)_scalar", code)))
    if not tiers:
        print(f"[!] В {hpp_file} не найдено ни одного ядра.")
        return

    args_sig = "const float* __restrict x, const float* __restrict y, float* __restrict out, size_t n" if IS_2D else "const float* __restrict x, float* __restrict out, size_t n"
    call_sc = "x[i], y[i]" if IS_2D else "x[i]"
    load_256 = f"_mm256_loadu_ps(x + i), _mm256_loadu_ps(y + i)" if IS_2D else "_mm256_loadu_ps(x + i)"
    load_512 = f"_mm512_loadu_ps(x + i), _mm512_loadu_ps(y + i)" if IS_2D else "_mm512_loadu_ps(x + i)"

    cpp_lines = [
        f'#include "{os.path.relpath(hpp_file, BENCH_DIR).replace(os.sep, "/")}"',
        "#include <cstddef>",
        'extern "C" {'
    ]

    std_call = "std::atan2(y[i], x[i])" if PRESET_NAME == "fast_atan2" else (
        "std::hypot(x[i], y[i])" if PRESET_NAME == "fast_hypot" else (
            "std::pow(x[i], y[i])" if PRESET_NAME == "fast_pow" else (
                "x[i] / (1.0f + std::exp(-x[i]))" if PRESET_NAME == "fast_silu" else (
                    "1.0f / (1.0f + std::exp(-x[i]))" if PRESET_NAME == "fast_sigmoid" else (
                        "1.0f / std::sqrt(x[i])" if PRESET_NAME == "fast_rsqrt" else "std::exp(x[i])"
                    )
                )
            )
        )
    )

    cpp_lines.append(f"""
    __declspec(dllexport) void bench_std({args_sig}) {{
        for (size_t i = 0; i < n; ++i) out[i] = {std_call};
    }}""")

    for t in tiers:
        fn = f"{PRESET_NAME}_tier{t}"
        cpp_lines.append(f"""
    __declspec(dllexport) void bench_t{t}_scalar({args_sig}) {{
        for (size_t i = 0; i < n; ++i) out[i] = {fn}_scalar({call_sc});
    }}
    __declspec(dllexport) void bench_t{t}_avx2({args_sig}) {{
        size_t i = 0;
        for (; i + 8 <= n; i += 8) _mm256_storeu_ps(out + i, {fn}_avx2({load_256}));
        for (; i < n; ++i) out[i] = {fn}_scalar({call_sc});
    }}
    __declspec(dllexport) void bench_t{t}_avx512({args_sig}) {{
        size_t i = 0;
        for (; i + 16 <= n; i += 16) _mm512_storeu_ps(out + i, {fn}_avx512({load_512}));
        for (; i < n; ++i) out[i] = {fn}_scalar({call_sc});
    }}""")

    cpp_lines.append("}")
    cpp_src = BENCH_DIR / "_temp_bench.cpp"
    dll_out = BENCH_DIR / "_temp_bench.dll"
    with cpp_src.open("w", encoding="utf-8") as f:
        f.write("\n".join(cpp_lines))

    print(f"[*] Компиляция {hpp_file} под Zen 4 (-O3 -march=znver4 -fno-math-errno)...")
    cmd = ["g++", "-O3", "-march=znver4", "-fno-math-errno", "-shared", str(cpp_src), "-o", str(dll_out)]
    res = subprocess.run(cmd, capture_output=True, text=True, cwd=BENCH_DIR)
    if res.returncode != 0:
        print(f"[!] Ошибка компиляции C++:\n{res.stderr}")
        return

    lib = ctypes.CDLL(str(dll_out.resolve()))
    rng = np.random.default_rng(123)
    x = rng.uniform(X_MIN, X_MAX, n_elems).astype(np.float32)
    y = rng.uniform(Y_MIN, Y_MAX, n_elems).astype(np.float32) if IS_2D else np.zeros(1, dtype=np.float32)
    out = np.empty(n_elems, dtype=np.float32)
    ref = np.empty(n_elems, dtype=np.float32)

    p_f = ctypes.POINTER(ctypes.c_float)
    xp = x.ctypes.data_as(p_f)
    yp = y.ctypes.data_as(p_f)
    op = out.ctypes.data_as(p_f)
    rp = ref.ctypes.data_as(p_f)

    def measure(fn_name, dst_ptr):
        fn = getattr(lib, fn_name)
        if IS_2D:
            fn.argtypes = [p_f, p_f, p_f, ctypes.c_size_t]
            fn(xp, yp, dst_ptr, n_elems)
            t0 = time.perf_counter()
            for _ in range(runs): fn(xp, yp, dst_ptr, n_elems)
        else:
            fn.argtypes = [p_f, p_f, ctypes.c_size_t]
            fn(xp, dst_ptr, n_elems)
            t0 = time.perf_counter()
            for _ in range(runs): fn(xp, dst_ptr, n_elems)
        return (time.perf_counter() - t0) / runs * 1000.0

    t_std = measure("bench_std", rp)
    print(f"\n[*] Эталон C++ std ({n_elems:,} эл., 1 поток): {t_std:.2f} мс ({t_std * 1e6 / n_elems:.2f} нс/эл.)")

    unit = "abs" if IS_2D else "%"
    scale = 1.0 if IS_2D else 100.0

    for t in tiers:
        print(f"\n--- Tier {t} ---")
        for mode in ("scalar", "avx2", "avx512"):
            dt = measure(f"bench_t{t}_{mode}", op)
            diff = np.abs(out - ref) if IS_2D else (np.abs(out - ref) / np.maximum(np.abs(ref), 1e-3))
            mean_e = float(np.mean(diff)) * scale
            max_e = float(np.max(diff)) * scale
            print(f"    {mode.upper():6s} | {dt:6.2f} мс ({dt * 1e6 / n_elems:4.2f} нс) | Ускорение: {t_std / dt:5.2f}x | Mean: {mean_e:.5f} {unit} | Max: {max_e:.5f} {unit}")

    del lib
    for fn in (cpp_src, dll_out):
        if fn.exists(): fn.unlink()

if __name__ == "__main__":
    build_and_bench()

