import time
import numpy as np
from numba import njit, prange

# =====================================================================
# 1. ВАШЕ СИНТЕЗИРОВАННОЕ ЯДРО FAST_SILU (из ai_activations_avx512.hpp)
# =====================================================================
@njit(fastmath=True)
def fast_silu_kernel(x: np.float32) -> np.float32:
    # Коэффициенты, найденные вашим движком (ошибка 0.000089!)
    a0 = np.float32(0.250003755)
    a1 = np.float32(0.0110688489)
    a2 = np.float32(0.000105397383)
    b1 = np.float32(0.110924609)
    b2 = np.float32(0.00237502134)

    x2 = x * x
    num = (a2 * x2 + a1) * x2 + a0
    den = (b2 * x2 + b1) * x2 + np.float32(1.0)
    return (x2 * num) / den + np.float32(0.5) * x

@njit(parallel=True, fastmath=True)
def run_fast_silu_avx(arr: np.ndarray, out: np.ndarray):
    for i in prange(arr.shape[0]):
        out[i] = fast_silu_kernel(arr[i])

# Эталонная реализация через стандартный expf
@njit(parallel=True, fastmath=False)
def run_std_silu(arr: np.ndarray, out: np.ndarray):
    for i in prange(arr.shape[0]):
        x = arr[i]
        out[i] = x / (np.float32(1.0) + np.exp(-x))

# =====================================================================
# 2. ВАШЕ СИНТЕЗИРОВАННОЕ ЯДРО FAST_RSQRT (ошибка 0.043% за 9 тактов)
# =====================================================================
@njit(inline='always')
def f2i(val: np.float32) -> np.int32:
    arr = np.empty(1, dtype=np.float32)
    arr[0] = val
    return arr.view(np.int32)[0]

@njit(inline='always')
def i2f(val: np.int32) -> np.float32:
    arr = np.empty(1, dtype=np.int32)
    arr[0] = val
    return arr.view(np.float32)[0]

@njit(fastmath=True)
def fast_rsqrt_kernel(x: np.float32) -> np.float32:
    # Ваши константы из v3.6 (в 2 раза точнее Quake III!)
    c0 = np.float32(-0.510676026)
    c1 = np.float32(1.51116884)
    c4_bits = np.int32(0x5f348b10)
    c5 = np.float32(0.00012720935)

    r0 = i2f(c4_bits - (f2i(x) >> np.int32(1))) + c5
    r1 = r0 * r0
    r2 = x * r1
    r2 = r2 * c0 + c1
    return r0 * r2

@njit(parallel=True, fastmath=True)
def run_fast_rsqrt_avx(arr: np.ndarray, out: np.ndarray):
    for i in prange(arr.shape[0]):
        out[i] = fast_rsqrt_kernel(arr[i])

@njit(parallel=True, fastmath=False)
def run_std_rsqrt(arr: np.ndarray, out: np.ndarray):
    for i in prange(arr.shape[0]):
        out[i] = np.float32(1.0) / np.sqrt(arr[i])

# =====================================================================
# ЗАМЕР ПРОИЗВОДИТЕЛЬНОСТИ НА 16 777 216 ЭЛЕМЕНТОВ (12 ПОТОКОВ)
# =====================================================================
def bench(name, fn, inp, out, runs=20):
    fn(inp, out) # Прогрев JIT
    t0 = time.perf_counter()
    for _ in range(runs):
        fn(inp, out)
    dt = (time.perf_counter() - t0) / runs * 1000.0
    print(f"    {name:35s}: {dt:6.2f} мс")
    return dt

if __name__ == "__main__":
    N = 16 * 1024 * 1024  # 16.7 миллионов float32 (64 МБ)
    x_silu = np.random.uniform(-6.0, 6.0, N).astype(np.float32)
    x_rsqrt = np.random.uniform(0.01, 1000.0, N).astype(np.float32)
    out = np.empty(N, dtype=np.float32)

    print(f"[*] Тест скорости на Ryzen 5 7600X (12 потоков, {N:,} элементов)...")
    print("\n--- ТЕСТ 1: SiLU / Swish (Llama 3 / Qwen) ---")
    t_std = bench("Стандартный math (1 / (1 + exp(-x)))", run_std_silu, x_silu, out)
    t_fast = bench("Ваше ядро Fast-Math (AVX-512 LLVM)", run_fast_silu_avx, x_silu, out)
    print(f"    >>> УСКОРЕНИЕ SiLU: {t_std / t_fast:.2f}x <<<")

    print("\n--- ТЕСТ 2: Inverse Square Root (1 / sqrt(x)) ---")
    t_std2 = bench("Стандартный math (1.0f / sqrt(x))", run_std_rsqrt, x_rsqrt, out)
    t_fast2 = bench("Ваше ядро Fast-Math (Quake-Plus)", run_fast_rsqrt_avx, x_rsqrt, out)
    print(f"    >>> УСКОРЕНИЕ RSQRT: {t_std2 / t_fast2:.2f}x <<<")
