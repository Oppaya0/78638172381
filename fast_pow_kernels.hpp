// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5 | Mean: 47.241875439107183 abs | Max: 870.14990234375 abs
inline float fast_pow_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    const float c1 = 29.1835938f; // 0x41e97800
    r1 = x * y + c1;
    r0 = r1 * y + x;
    r0 = (y < 0.0f) ? y : r0;
    r0 = r0 * y;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(29.1835938f);
    r1 = _mm256_fmadd_ps(x, y, c1);
    r0 = _mm256_fmadd_ps(r1, y, x);
    r0 = _mm256_blendv_ps(r0, y, y);
    r0 = _mm256_mul_ps(r0, y);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier1_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(29.1835938f);
    r1 = _mm512_fmadd_ps(x, y, c1);
    r0 = _mm512_fmadd_ps(r1, y, x);
    r0 = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(y)), r0, y);
    r0 = _mm512_mul_ps(r0, y);
    return r0;
}
#endif

// Balanced (6..12 тактов) | Cycles: 11.5 | Mean: 0.77702000000000004 abs | Max: 64.857479999999995 abs
inline float fast_pow_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.17910758e-07f; // 0x33fd3620
    const float c1 = -125.561424f; // 0xc2fb1f73
    const float c2 = 8459357.0f; // 0x4b01145d
    const float c3 = 1.06488384e+09f; // 0x4e7de35a
    const float c4 = -0.0f; // 0x80000000
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); r1 = static_cast<float>(ia);
    r1 = r1 * c0 + c1;
    r1 = r1 * y;
    r1 = r1 * c2 + c3;
    ir = static_cast<int32_t>(r1); std::memcpy(&r0, &ir, 4);
    r3 = x * x + r0;
    r2 = r0 * r3 + r2;
    r0 = c0 * r2 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.17910758e-07f);
    const __m256 c1 = _mm256_set1_ps(-125.561424f);
    const __m256 c2 = _mm256_set1_ps(8459357.0f);
    const __m256 c3 = _mm256_set1_ps(1.06488384e+09f);
    const __m256 c4 = _mm256_set1_ps(-0.0f);
    r1 = _mm256_cvtepi32_ps(_mm256_castps_si256(x));
    r1 = _mm256_fmadd_ps(r1, c0, c1);
    r1 = _mm256_mul_ps(r1, y);
    r1 = _mm256_fmadd_ps(r1, c2, c3);
    r0 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));
    r3 = _mm256_fmadd_ps(x, x, r0);
    r2 = _mm256_fmadd_ps(r0, r3, r2);
    r0 = _mm256_fmadd_ps(c0, r2, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.17910758e-07f);
    const __m512 c1 = _mm512_set1_ps(-125.561424f);
    const __m512 c2 = _mm512_set1_ps(8459357.0f);
    const __m512 c3 = _mm512_set1_ps(1.06488384e+09f);
    const __m512 c4 = _mm512_set1_ps(-0.0f);
    r1 = _mm512_cvtepi32_ps(_mm512_castps_si512(x));
    r1 = _mm512_fmadd_ps(r1, c0, c1);
    r1 = _mm512_mul_ps(r1, y);
    r1 = _mm512_fmadd_ps(r1, c2, c3);
    r0 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));
    r3 = _mm512_fmadd_ps(x, x, r0);
    r2 = _mm512_fmadd_ps(r0, r3, r2);
    r0 = _mm512_fmadd_ps(c0, r2, r0);
    return r0;
}
#endif

// High-Prec (12..22 тактов) | Cycles: 21 | Mean: 0.89540831008575317 abs | Max: 130.01483154296875 abs
inline float fast_pow_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.18432119e-07f; // 0x33fe54bf
    const float c1 = -126.148643f; // 0xc2fc4c1b
    const float c2 = 8560878.0f; // 0x4b02a0ee
    const float c3 = 1.06433946e+09f; // 0x4e7dc220
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); r1 = static_cast<float>(ia);
    r1 = r1 * c0 + c1;
    r1 = r1 * y + c0;
    r1 = r1 * c2 + c3;
    ir = static_cast<int32_t>(r1); std::memcpy(&r0, &ir, 4);
    r3 = r0 * x + r0;
    r3 = r3 * c0 + r3;
    r3 = x * r3 + r3;
    r0 = r3 * c0 + r0;
    r3 = x * x + r3;
    r2 = r0 * r3 + x;
    r0 = c0 * r2 + r0;
    r3 = 1.0f / x;
    r0 = c0 * r3 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.18432119e-07f);
    const __m256 c1 = _mm256_set1_ps(-126.148643f);
    const __m256 c2 = _mm256_set1_ps(8560878.0f);
    const __m256 c3 = _mm256_set1_ps(1.06433946e+09f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_cvtepi32_ps(_mm256_castps_si256(x));
    r1 = _mm256_fmadd_ps(r1, c0, c1);
    r1 = _mm256_fmadd_ps(r1, y, c0);
    r1 = _mm256_fmadd_ps(r1, c2, c3);
    r0 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));
    r3 = _mm256_fmadd_ps(r0, x, r0);
    r3 = _mm256_fmadd_ps(r3, c0, r3);
    r3 = _mm256_fmadd_ps(x, r3, r3);
    r0 = _mm256_fmadd_ps(r3, c0, r0);
    r3 = _mm256_fmadd_ps(x, x, r3);
    r2 = _mm256_fmadd_ps(r0, r3, x);
    r0 = _mm256_fmadd_ps(c0, r2, r0);
    { auto _e = _mm256_rcp_ps(x); r3 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(x, _e, two)); }
    r0 = _mm256_fmadd_ps(c0, r3, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.18432119e-07f);
    const __m512 c1 = _mm512_set1_ps(-126.148643f);
    const __m512 c2 = _mm512_set1_ps(8560878.0f);
    const __m512 c3 = _mm512_set1_ps(1.06433946e+09f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_cvtepi32_ps(_mm512_castps_si512(x));
    r1 = _mm512_fmadd_ps(r1, c0, c1);
    r1 = _mm512_fmadd_ps(r1, y, c0);
    r1 = _mm512_fmadd_ps(r1, c2, c3);
    r0 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));
    r3 = _mm512_fmadd_ps(r0, x, r0);
    r3 = _mm512_fmadd_ps(r3, c0, r3);
    r3 = _mm512_fmadd_ps(x, r3, r3);
    r0 = _mm512_fmadd_ps(r3, c0, r0);
    r3 = _mm512_fmadd_ps(x, x, r3);
    r2 = _mm512_fmadd_ps(r0, r3, x);
    r0 = _mm512_fmadd_ps(c0, r2, r0);
    { auto _e = _mm512_rcp14_ps(x); r3 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(x, _e, two)); }
    r0 = _mm512_fmadd_ps(c0, r3, r0);
    return r0;
}
#endif
