import numpy as np
from scipy.optimize import minimize
from pathlib import Path

def fit_rational_activation(name: str, func, x_min: float, x_max: float):
    """Синтезирует дробно-рациональное ядро Паде (без деления на 0) для нейросетей."""
    X = np.linspace(x_min, x_max, 8192, dtype=np.float64)
    Y = func(X)

    is_sigmoid = (name == "fast_sigmoid")

    def eval_model(p):
        x2 = X * X
        x4 = x2 * x2
        num = p[0] + p[1] * x2 + p[2] * x4
        den = 1.0 + np.abs(p[3]) * x2 + np.abs(p[4]) * x4
        # Для sigmoid нечетная часть пропорциональна x, для GELU/SiLU — x^2!
        factor = X if is_sigmoid else x2
        res = (factor * num) / den
        return (res + 0.5) if is_sigmoid else (0.5 * X + res)

    def loss(p):
        pred = eval_model(p)
        diff = np.abs(pred - Y)
        return np.mean(diff**2) + 0.05 * np.max(diff)

    p0 = np.array([0.25, 0.01, 0.0001, 0.1, 0.001], dtype=np.float64)
    res = minimize(loss, p0, method='BFGS', options={'maxiter': 2000})
    res = minimize(loss, res.x, method='Nelder-Mead', options={'maxiter': 5000, 'xatol': 1e-10, 'fatol': 1e-10})

    p = res.x.astype(np.float32)
    b1, b2 = np.float32(abs(res.x[3])), np.float32(abs(res.x[4]))

    # Проверка на 1 000 000 случайных точек float32
    X_val = np.random.uniform(x_min, x_max, 1_000_000).astype(np.float32)
    Y_val = func(X_val.astype(np.float64)).astype(np.float32)

    x2 = X_val * X_val
    num = (p[2] * x2 + p[1]) * x2 + p[0]
    den = (b2 * x2 + b1) * x2 + np.float32(1.0)
    factor_val = X_val if is_sigmoid else x2
    pred_val = (factor_val * num) / den + (np.float32(0.5) if is_sigmoid else np.float32(0.5) * X_val)

    abs_err = np.abs(pred_val - Y_val)
    mean_abs = float(np.mean(abs_err))
    max_abs = float(np.max(abs_err))

    fac_c = "x" if is_sigmoid else "x2"
    bias_c = "0.5f" if is_sigmoid else "0.5f * x"
    fac_avx2 = "x" if is_sigmoid else "x2"
    bias_avx2 = "_mm256_set1_ps(0.5f)" if is_sigmoid else "_mm256_mul_ps(_mm256_set1_ps(0.5f), x)"
    fac_avx512 = "x" if is_sigmoid else "x2"
    bias_avx512 = "_mm512_set1_ps(0.5f)" if is_sigmoid else "_mm512_mul_ps(_mm512_set1_ps(0.5f), x)"

    code = f"""// {name} [{x_min}, {x_max}] | Mean Abs Err: {mean_abs:.6f} | Max Abs Err: {max_abs:.6f}
inline float {name}_scalar(float x) noexcept {{
    const float a0 = {p[0]:.9g}f, a1 = {p[1]:.9g}f, a2 = {p[2]:.9g}f;
    const float b1 = {b1:.9g}f, b2 = {b2:.9g}f;
    float x2 = x * x;
    float num = (a2 * x2 + a1) * x2 + a0;
    float den = (b2 * x2 + b1) * x2 + 1.0f;
    return ({fac_c} * num) / den + {bias_c};
}}

#if defined(__AVX2__)
inline __m256 {name}_avx2(__m256 x) noexcept {{
    const __m256 a0 = _mm256_set1_ps({p[0]:.9g}f), a1 = _mm256_set1_ps({p[1]:.9g}f), a2 = _mm256_set1_ps({p[2]:.9g}f);
    const __m256 b1 = _mm256_set1_ps({b1:.9g}f), b2 = _mm256_set1_ps({b2:.9g}f), one = _mm256_set1_ps(1.0f);
    __m256 x2 = _mm256_mul_ps(x, x);
    __m256 num = _mm256_fmadd_ps(_mm256_fmadd_ps(a2, x2, a1), x2, a0);
    __m256 den = _mm256_fmadd_ps(_mm256_fmadd_ps(b2, x2, b1), x2, one);
    __m256 rcp = _mm256_rcp_ps(den);
    rcp = _mm256_mul_ps(rcp, _mm256_fnmadd_ps(den, rcp, _mm256_set1_ps(2.0f)));
    return _mm256_fmadd_ps(_mm256_mul_ps({fac_avx2}, num), rcp, {bias_avx2});
}}
#endif

#if defined(__AVX512F__)
inline __m512 {name}_avx512(__m512 x) noexcept {{
    const __m512 a0 = _mm512_set1_ps({p[0]:.9g}f), a1 = _mm512_set1_ps({p[1]:.9g}f), a2 = _mm512_set1_ps({p[2]:.9g}f);
    const __m512 b1 = _mm512_set1_ps({b1:.9g}f), b2 = _mm512_set1_ps({b2:.9g}f), one = _mm512_set1_ps(1.0f);
    __m512 x2 = _mm512_mul_ps(x, x);
    __m512 num = _mm512_fmadd_ps(_mm512_fmadd_ps(a2, x2, a1), x2, a0);
    __m512 den = _mm512_fmadd_ps(_mm512_fmadd_ps(b2, x2, b1), x2, one);
    __m512 rcp = _mm512_rcp14_ps(den);
    rcp = _mm512_mul_ps(rcp, _mm512_fnmadd_ps(den, rcp, _mm512_set1_ps(2.0f)));
    return _mm512_fmadd_ps(_mm512_mul_ps({fac_avx512}, num), rcp, {bias_avx512});
}}
#endif
"""
    print(f"[+] {name:12s} | Mean Abs Err: {mean_abs:.6f} | Max Abs Err: {max_abs:.6f}")
    return code

if __name__ == "__main__":
    targets = [
        ("fast_gelu",    lambda x: 0.5 * x * (1.0 + np.tanh(np.sqrt(2.0 / np.pi) * (x + 0.044715 * x**3))), -4.5, 4.5),
        ("fast_silu",    lambda x: x / (1.0 + np.exp(-x)), -6.0, 6.0),
        ("fast_sigmoid", lambda x: 1.0 / (1.0 + np.exp(-x)), -8.0, 8.0),
    ]
    output_path = Path(__file__).resolve().parents[1] / "include" / "ai_activations_avx512.hpp"
    with output_path.open("w", encoding="utf-8") as f:
        f.write("#pragma once\n#include <immintrin.h>\n\n")
        for name, fn, lo, hi in targets:
            f.write(fit_rational_activation(name, fn, lo, hi) + "\n")
    print(f"[*] Готово! Сохранено в {output_path}")
