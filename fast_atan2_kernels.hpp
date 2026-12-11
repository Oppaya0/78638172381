// Hall-of-Fame Best Kernels (2D) for fast_atan2
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 3.5 | Mean: 0.24837 abs | Max: 1.53923 abs
inline float fast_atan2_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c1 = 1.57382965f; // 0x3fc97340
    const float c2 = -0.133338928f; // 0xbe088a00
    const float c5 = -0f; // 0x80000000
    int32_t ia, ib, ir;
    r0 = x * c2 + c1;
    std::memcpy(&ia, &y, 4); std::memcpy(&ib, &c5, 4); ir = ia & ib; std::memcpy(&r2, &ir, 4);
    std::memcpy(&ia, &r0, 4); std::memcpy(&ib, &r2, 4); ir = ia ^ ib; std::memcpy(&r0, &ir, 4);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_atan2_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(1.57382965f);
    const __m256 c2 = _mm256_set1_ps(-0.133338928f);
    const __m256 c5 = _mm256_set1_ps(-0f);
    r0 = _mm256_fmadd_ps(x, c2, c1);
    r2 = _mm256_and_ps(y, c5);
    r0 = _mm256_xor_ps(r0, r2);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_atan2_tier1_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(1.57382965f);
    const __m512 c2 = _mm512_set1_ps(-0.133338928f);
    const __m512 c5 = _mm512_set1_ps(-0f);
    r0 = _mm512_fmadd_ps(x, c2, c1);
    r2 = _mm512_and_ps(y, c5);
    r0 = _mm512_xor_ps(r0, r2);
    return r0;
}
#endif

// Balanced (6..12 тактов) | Cycles: 11.0 | Mean: 0.02613 abs | Max: 0.05906 abs
inline float fast_atan2_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.63531625f; // 0x3fd1520b
    const float c1 = -3.91193414f; // 0xc07a5d21
    const float c2 = -10.1007595f; // 0xc1219cb6
    const float c3 = -0.401645511f; // 0xbecda47b
    const float c4 = -0f; // 0x80000000
    int32_t ia, ib, ir;
    r1 = std::fabs(x);
    r2 = std::fabs(y);
    r1 = std::fmax(r1, r2);
    r1 = r1 + r2;
    r1 = 1.0f / r1;
    r3 = c3 * r1;
    r1 = r0 * r3;
    r0 = r1 * c2 + c1;
    std::memcpy(&ia, &y, 4); std::memcpy(&ib, &c4, 4); ir = ia & ib; std::memcpy(&r2, &ir, 4);
    std::memcpy(&ia, &r0, 4); std::memcpy(&ib, &r2, 4); ir = ia ^ ib; std::memcpy(&r0, &ir, 4);
    r0 = r0 * c3 + c4;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_atan2_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.63531625f);
    const __m256 c1 = _mm256_set1_ps(-3.91193414f);
    const __m256 c2 = _mm256_set1_ps(-10.1007595f);
    const __m256 c3 = _mm256_set1_ps(-0.401645511f);
    const __m256 c4 = _mm256_set1_ps(-0f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y);
    r1 = _mm256_max_ps(r1, r2);
    r1 = _mm256_add_ps(r1, r2);
    { auto _e = _mm256_rcp_ps(r1); r1 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r1, _e, two)); }
    r3 = _mm256_mul_ps(c3, r1);
    r1 = _mm256_mul_ps(r0, r3);
    r0 = _mm256_fmadd_ps(r1, c2, c1);
    r2 = _mm256_and_ps(y, c4);
    r0 = _mm256_xor_ps(r0, r2);
    r0 = _mm256_fmadd_ps(r0, c3, c4);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_atan2_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.63531625f);
    const __m512 c1 = _mm512_set1_ps(-3.91193414f);
    const __m512 c2 = _mm512_set1_ps(-10.1007595f);
    const __m512 c3 = _mm512_set1_ps(-0.401645511f);
    const __m512 c4 = _mm512_set1_ps(-0f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_abs_ps(x);
    r2 = _mm512_abs_ps(y);
    r1 = _mm512_max_ps(r1, r2);
    r1 = _mm512_add_ps(r1, r2);
    { auto _e = _mm512_rcp14_ps(r1); r1 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r1, _e, two)); }
    r3 = _mm512_mul_ps(c3, r1);
    r1 = _mm512_mul_ps(r0, r3);
    r0 = _mm512_fmadd_ps(r1, c2, c1);
    r2 = _mm512_and_ps(y, c4);
    r0 = _mm512_xor_ps(r0, r2);
    r0 = _mm512_fmadd_ps(r0, c3, c4);
    return r0;
}
#endif

// High-Prec (12..22 тактов) | Cycles: 12.5 | Mean: 0.17523 abs | Max: 0.39988 abs
inline float fast_atan2_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c1 = 11.2973251f; // 0x4134c1d8
    const float c2 = -2.4134624f; // 0xc01a762b
    const float c3 = -0.757314086f; // 0xbf41df56
    const float c4 = -0f; // 0x80000000
    int32_t ia, ib, ir;
    r1 = std::fabs(x);
    r2 = std::fabs(y);
    r1 = std::fmax(r1, r2);
    r3 = r1 + x;
    r1 = 1.0f / r1;
    r3 = r3 * r1;
    r1 = r3 + r3;
    r0 = r1 * c2 + c1;
    r0 = r0 * c3 + r0;
    std::memcpy(&ia, &y, 4); std::memcpy(&ib, &c4, 4); ir = ia & ib; std::memcpy(&r2, &ir, 4);
    std::memcpy(&ia, &r0, 4); std::memcpy(&ib, &r2, 4); ir = ia ^ ib; std::memcpy(&r0, &ir, 4);
    r0 = r0 * r2 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_atan2_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(11.2973251f);
    const __m256 c2 = _mm256_set1_ps(-2.4134624f);
    const __m256 c3 = _mm256_set1_ps(-0.757314086f);
    const __m256 c4 = _mm256_set1_ps(-0f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y);
    r1 = _mm256_max_ps(r1, r2);
    r3 = _mm256_add_ps(r1, x);
    { auto _e = _mm256_rcp_ps(r1); r1 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r1, _e, two)); }
    r3 = _mm256_mul_ps(r3, r1);
    r1 = _mm256_add_ps(r3, r3);
    r0 = _mm256_fmadd_ps(r1, c2, c1);
    r0 = _mm256_fmadd_ps(r0, c3, r0);
    r2 = _mm256_and_ps(y, c4);
    r0 = _mm256_xor_ps(r0, r2);
    r0 = _mm256_fmadd_ps(r0, r2, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_atan2_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(11.2973251f);
    const __m512 c2 = _mm512_set1_ps(-2.4134624f);
    const __m512 c3 = _mm512_set1_ps(-0.757314086f);
    const __m512 c4 = _mm512_set1_ps(-0f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_abs_ps(x);
    r2 = _mm512_abs_ps(y);
    r1 = _mm512_max_ps(r1, r2);
    r3 = _mm512_add_ps(r1, x);
    { auto _e = _mm512_rcp14_ps(r1); r1 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r1, _e, two)); }
    r3 = _mm512_mul_ps(r3, r1);
    r1 = _mm512_add_ps(r3, r3);
    r0 = _mm512_fmadd_ps(r1, c2, c1);
    r0 = _mm512_fmadd_ps(r0, c3, r0);
    r2 = _mm512_and_ps(y, c4);
    r0 = _mm512_xor_ps(r0, r2);
    r0 = _mm512_fmadd_ps(r0, r2, r0);
    return r0;
}
#endif

