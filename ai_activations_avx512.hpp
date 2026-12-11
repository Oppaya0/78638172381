#pragma once
#include <immintrin.h>

// fast_gelu [-4.5, 4.5] | Mean Abs Err: 0.009035 | Max Abs Err: 0.015019
inline float fast_gelu_scalar(float x) noexcept {
    const float a0 = 0.363548934f, a1 = 0.0125915771f, a2 = 0.00105933589f;
    const float b1 = 0.142957911f, b2 = 0.0134579269f;
    float x2 = x * x;
    float num = (a2 * x2 + a1) * x2 + a0;
    float den = (b2 * x2 + b1) * x2 + 1.0f;
    return (x2 * num) / den + 0.5f * x;
}

#if defined(__AVX2__)
inline __m256 fast_gelu_avx2(__m256 x) noexcept {
    const __m256 a0 = _mm256_set1_ps(0.363548934f), a1 = _mm256_set1_ps(0.0125915771f), a2 = _mm256_set1_ps(0.00105933589f);
    const __m256 b1 = _mm256_set1_ps(0.142957911f), b2 = _mm256_set1_ps(0.0134579269f), one = _mm256_set1_ps(1.0f);
    __m256 x2 = _mm256_mul_ps(x, x);
    __m256 num = _mm256_fmadd_ps(_mm256_fmadd_ps(a2, x2, a1), x2, a0);
    __m256 den = _mm256_fmadd_ps(_mm256_fmadd_ps(b2, x2, b1), x2, one);
    return _mm256_fmadd_ps(_mm256_mul_ps(x2, num), _mm256_rcp_ps(den), _mm256_mul_ps(_mm256_set1_ps(0.5f), x));
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_gelu_avx512(__m512 x) noexcept {
    const __m512 a0 = _mm512_set1_ps(0.363548934f), a1 = _mm512_set1_ps(0.0125915771f), a2 = _mm512_set1_ps(0.00105933589f);
    const __m512 b1 = _mm512_set1_ps(0.142957911f), b2 = _mm512_set1_ps(0.0134579269f), one = _mm512_set1_ps(1.0f);
    __m512 x2 = _mm512_mul_ps(x, x);
    __m512 num = _mm512_fmadd_ps(_mm512_fmadd_ps(a2, x2, a1), x2, a0);
    __m512 den = _mm512_fmadd_ps(_mm512_fmadd_ps(b2, x2, b1), x2, one);
    return _mm512_fmadd_ps(_mm512_mul_ps(x2, num), _mm512_rcp14_ps(den), _mm512_mul_ps(_mm512_set1_ps(0.5f), x));
}
#endif

// fast_silu [-6.0, 6.0] | Mean Abs Err: 0.000089 | Max Abs Err: 0.000149
inline float fast_silu_scalar(float x) noexcept {
    const float a0 = 0.250161648f, a1 = 0.00627919566f, a2 = 7.71109899e-06f;
    const float b1 = 0.108618446f, b2 = 0.000735724519f;
    float x2 = x * x;
    float num = (a2 * x2 + a1) * x2 + a0;
    float den = (b2 * x2 + b1) * x2 + 1.0f;
    return (x2 * num) / den + 0.5f * x;
}

#if defined(__AVX2__)
inline __m256 fast_silu_avx2(__m256 x) noexcept {
    const __m256 a0 = _mm256_set1_ps(0.250161648f), a1 = _mm256_set1_ps(0.00627919566f), a2 = _mm256_set1_ps(7.71109899e-06f);
    const __m256 b1 = _mm256_set1_ps(0.108618446f), b2 = _mm256_set1_ps(0.000735724519f), one = _mm256_set1_ps(1.0f);
    __m256 x2 = _mm256_mul_ps(x, x);
    __m256 num = _mm256_fmadd_ps(_mm256_fmadd_ps(a2, x2, a1), x2, a0);
    __m256 den = _mm256_fmadd_ps(_mm256_fmadd_ps(b2, x2, b1), x2, one);
    return _mm256_fmadd_ps(_mm256_mul_ps(x2, num), _mm256_rcp_ps(den), _mm256_mul_ps(_mm256_set1_ps(0.5f), x));
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_silu_avx512(__m512 x) noexcept {
    const __m512 a0 = _mm512_set1_ps(0.250161648f), a1 = _mm512_set1_ps(0.00627919566f), a2 = _mm512_set1_ps(7.71109899e-06f);
    const __m512 b1 = _mm512_set1_ps(0.108618446f), b2 = _mm512_set1_ps(0.000735724519f), one = _mm512_set1_ps(1.0f);
    __m512 x2 = _mm512_mul_ps(x, x);
    __m512 num = _mm512_fmadd_ps(_mm512_fmadd_ps(a2, x2, a1), x2, a0);
    __m512 den = _mm512_fmadd_ps(_mm512_fmadd_ps(b2, x2, b1), x2, one);
    return _mm512_fmadd_ps(_mm512_mul_ps(x2, num), _mm512_rcp14_ps(den), _mm512_mul_ps(_mm512_set1_ps(0.5f), x));
}
#endif

// fast_sigmoid [-8.0, 8.0] | Mean Abs Err: 0.000214 | Max Abs Err: 0.000358
inline float fast_sigmoid_scalar(float x) noexcept {
    const float a0 = 0.250239998f, a1 = 0.00875836425f, a2 = 3.0877356e-05f;
    const float b1 = 0.1192929f, b2 = 0.00155334291f;
    float x2 = x * x;
    float num = (a2 * x2 + a1) * x2 + a0;
    float den = (b2 * x2 + b1) * x2 + 1.0f;
    return (x * num) / den + 0.5f;
}

#if defined(__AVX2__)
inline __m256 fast_sigmoid_avx2(__m256 x) noexcept {
    const __m256 a0 = _mm256_set1_ps(0.250239998f), a1 = _mm256_set1_ps(0.00875836425f), a2 = _mm256_set1_ps(3.0877356e-05f);
    const __m256 b1 = _mm256_set1_ps(0.1192929f), b2 = _mm256_set1_ps(0.00155334291f), one = _mm256_set1_ps(1.0f);
    __m256 x2 = _mm256_mul_ps(x, x);
    __m256 num = _mm256_fmadd_ps(_mm256_fmadd_ps(a2, x2, a1), x2, a0);
    __m256 den = _mm256_fmadd_ps(_mm256_fmadd_ps(b2, x2, b1), x2, one);
    return _mm256_fmadd_ps(_mm256_mul_ps(x, num), _mm256_rcp_ps(den), _mm256_set1_ps(0.5f));
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_sigmoid_avx512(__m512 x) noexcept {
    const __m512 a0 = _mm512_set1_ps(0.250239998f), a1 = _mm512_set1_ps(0.00875836425f), a2 = _mm512_set1_ps(3.0877356e-05f);
    const __m512 b1 = _mm512_set1_ps(0.1192929f), b2 = _mm512_set1_ps(0.00155334291f), one = _mm512_set1_ps(1.0f);
    __m512 x2 = _mm512_mul_ps(x, x);
    __m512 num = _mm512_fmadd_ps(_mm512_fmadd_ps(a2, x2, a1), x2, a0);
    __m512 den = _mm512_fmadd_ps(_mm512_fmadd_ps(b2, x2, b1), x2, one);
    return _mm512_fmadd_ps(_mm512_mul_ps(x, num), _mm512_rcp14_ps(den), _mm512_set1_ps(0.5f));
}
#endif

