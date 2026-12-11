// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 4 | Mean Err: 40.501309999999997% | Max Err: 100%
inline float fast_sigmoid_tier1_scalar(float x) noexcept {

    float r0 = x;

    float r3 = 0.0f;

    const float c0 = -0.884399533f; // 0xbf626802

    const float c1 = 0.383421004f; // 0x3ec44fc2

    const float c2 = 0.114205606f; // 0x3de9e4a1

    const float c3 = -1.25600672f; // 0xbfa0c4d4

    r3 = c3 + x;

    r3 = r3 - c3;

    r0 = r3 * c2 + c1;

    r0 = r0 > 0.0f ? r0 : 0.0f;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_sigmoid_tier1_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-0.884399533f);

    const __m256 c1 = _mm256_set1_ps(0.383421004f);

    const __m256 c2 = _mm256_set1_ps(0.114205606f);

    const __m256 c3 = _mm256_set1_ps(-1.25600672f);

    r3 = _mm256_add_ps(c3, x);

    r3 = _mm256_sub_ps(r3, c3);

    r0 = _mm256_fmadd_ps(r3, c2, c1);

    r0 = _mm256_max_ps(r0, _mm256_setzero_ps());

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_sigmoid_tier1_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-0.884399533f);

    const __m512 c1 = _mm512_set1_ps(0.383421004f);

    const __m512 c2 = _mm512_set1_ps(0.114205606f);

    const __m512 c3 = _mm512_set1_ps(-1.25600672f);

    r3 = _mm512_add_ps(c3, x);

    r3 = _mm512_sub_ps(r3, c3);

    r0 = _mm512_fmadd_ps(r3, c2, c1);

    r0 = _mm512_max_ps(r0, _mm512_setzero_ps());

    return r0;
}
#endif

// Balanced (6..12 тактов) | Cycles: 7 | Mean Err: 34.821559999999998% | Max Err: 100%
inline float fast_sigmoid_tier2_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = -0.00745855086f; // 0xbbf466dc

    const float c1 = 0.448148936f; // 0x3ee573c7

    const float c2 = 0.15290834f; // 0x3e1c9401

    const float c4 = 1.32800591f; // 0x3fa9fc19

    r2 = x * c2;

    r0 = r2 * c0 + r1;

    r3 = x * c4;

    r3 = r3 * r0 + c2;

    r0 = x * r3 + c1;

    r0 = r0 > 0.0f ? r0 : 0.0f;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_sigmoid_tier2_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-0.00745855086f);

    const __m256 c1 = _mm256_set1_ps(0.448148936f);

    const __m256 c2 = _mm256_set1_ps(0.15290834f);

    const __m256 c4 = _mm256_set1_ps(1.32800591f);

    r2 = _mm256_mul_ps(x, c2);

    r0 = _mm256_fmadd_ps(r2, c0, r1);

    r3 = _mm256_mul_ps(x, c4);

    r3 = _mm256_fmadd_ps(r3, r0, c2);

    r0 = _mm256_fmadd_ps(x, r3, c1);

    r0 = _mm256_max_ps(r0, _mm256_setzero_ps());

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_sigmoid_tier2_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-0.00745855086f);

    const __m512 c1 = _mm512_set1_ps(0.448148936f);

    const __m512 c2 = _mm512_set1_ps(0.15290834f);

    const __m512 c4 = _mm512_set1_ps(1.32800591f);

    r2 = _mm512_mul_ps(x, c2);

    r0 = _mm512_fmadd_ps(r2, c0, r1);

    r3 = _mm512_mul_ps(x, c4);

    r3 = _mm512_fmadd_ps(r3, r0, c2);

    r0 = _mm512_fmadd_ps(x, r3, c1);

    r0 = _mm512_max_ps(r0, _mm512_setzero_ps());

    return r0;
}
#endif
