// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5 | Mean: 0.34700999999999999 abs | Max: 0.79742000000000002 abs
inline float fast_atan2_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c1 = 1.01859462f; // 0x3f82614f
    const float c2 = -0.23312147f; // 0xbe6eb765
    const float c4 = 3.14490914f; // 0x40494631
    const float c5 = -5.20428237e-41f; // 0x80009113
    int32_t ia, ib, ir;
    r0 = c1 + c2;
    r2 = c4 - r0;
    r0 = (x < 0.0f) ? r2 : r0;
    std::memcpy(&ia, &y, 4); std::memcpy(&ib, &c5, 4); ir = ia & ib; std::memcpy(&r2, &ir, 4);
    std::memcpy(&ia, &r0, 4); std::memcpy(&ib, &r2, 4); ir = ia ^ ib; std::memcpy(&r0, &ir, 4);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_atan2_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(1.01859462f);
    const __m256 c2 = _mm256_set1_ps(-0.23312147f);
    const __m256 c4 = _mm256_set1_ps(3.14490914f);
    const __m256 c5 = _mm256_set1_ps(-5.20428237e-41f);
    r0 = _mm256_add_ps(c1, c2);
    r2 = _mm256_sub_ps(c4, r0);
    r0 = _mm256_blendv_ps(r0, r2, x);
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
    const __m512 c1 = _mm512_set1_ps(1.01859462f);
    const __m512 c2 = _mm512_set1_ps(-0.23312147f);
    const __m512 c4 = _mm512_set1_ps(3.14490914f);
    const __m512 c5 = _mm512_set1_ps(-5.20428237e-41f);
    r0 = _mm512_add_ps(c1, c2);
    r2 = _mm512_sub_ps(c4, r0);
    r0 = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(x)), r0, r2);
    r2 = _mm512_and_ps(y, c5);
    r0 = _mm512_xor_ps(r0, r2);
    return r0;
}
#endif

// Balanced (6..12 тактов) | Cycles: 11 | Mean: 0.02612532804442011 abs | Max: 0.059061527252197266 abs
inline float fast_atan2_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.63531625f; // 0x3fd1520b
    const float c1 = -3.91193414f; // 0xc07a5d21
    const float c2 = -10.1007595f; // 0xc1219cb6
    const float c3 = -0.401645511f; // 0xbecda47b
    const float c4 = -0.0f; // 0x80000000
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
    const __m256 c4 = _mm256_set1_ps(-0.0f);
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
    const __m512 c4 = _mm512_set1_ps(-0.0f);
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

// High-Prec (12..22 тактов) | Cycles: 17 | Mean: 0.00087000000000000001 abs | Max: 0.0028800000000000002 abs
inline float fast_atan2_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.0925604925f; // 0x3dbd905b
    const float c1 = 1.03227687f; // 0x3f8421a6
    const float c2 = -0.189948291f; // 0xbe4281ce
    const float c3 = 1.57136261f; // 0x3fc92269
    const float c4 = 3.14188623f; // 0x404914aa
    const float c5 = -1.12103877e-44f; // 0x80000008
    int32_t ia, ib, ir;
    r1 = std::fabs(x);
    r2 = std::fabs(y);
    r3 = std::fmin(r1, r2);
    r0 = std::fmax(r1, r2);
    r0 = r3 * c0 + r0;
    r0 = 1.0f / r0;
    r3 = r3 * r0;
    r0 = r3 * r3 + c0;
    r0 = r0 * c2 + c1;
    r0 = r0 * r3;
    r1 = r1 - r2;
    r2 = c3 - r0;
    r0 = (r1 < 0.0f) ? r2 : r0;
    r2 = c4 - r0;
    r0 = (x < 0.0f) ? r2 : r0;
    std::memcpy(&ia, &y, 4); std::memcpy(&ib, &c5, 4); ir = ia & ib; std::memcpy(&r2, &ir, 4);
    std::memcpy(&ia, &r0, 4); std::memcpy(&ib, &r2, 4); ir = ia ^ ib; std::memcpy(&r0, &ir, 4);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_atan2_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.0925604925f);
    const __m256 c1 = _mm256_set1_ps(1.03227687f);
    const __m256 c2 = _mm256_set1_ps(-0.189948291f);
    const __m256 c3 = _mm256_set1_ps(1.57136261f);
    const __m256 c4 = _mm256_set1_ps(3.14188623f);
    const __m256 c5 = _mm256_set1_ps(-1.12103877e-44f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y);
    r3 = _mm256_min_ps(r1, r2);
    r0 = _mm256_max_ps(r1, r2);
    r0 = _mm256_fmadd_ps(r3, c0, r0);
    { auto _e = _mm256_rcp_ps(r0); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r0, _e, two)); }
    r3 = _mm256_mul_ps(r3, r0);
    r0 = _mm256_fmadd_ps(r3, r3, c0);
    r0 = _mm256_fmadd_ps(r0, c2, c1);
    r0 = _mm256_mul_ps(r0, r3);
    r1 = _mm256_sub_ps(r1, r2);
    r2 = _mm256_sub_ps(c3, r0);
    r0 = _mm256_blendv_ps(r0, r2, r1);
    r2 = _mm256_sub_ps(c4, r0);
    r0 = _mm256_blendv_ps(r0, r2, x);
    r2 = _mm256_and_ps(y, c5);
    r0 = _mm256_xor_ps(r0, r2);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_atan2_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.0925604925f);
    const __m512 c1 = _mm512_set1_ps(1.03227687f);
    const __m512 c2 = _mm512_set1_ps(-0.189948291f);
    const __m512 c3 = _mm512_set1_ps(1.57136261f);
    const __m512 c4 = _mm512_set1_ps(3.14188623f);
    const __m512 c5 = _mm512_set1_ps(-1.12103877e-44f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_abs_ps(x);
    r2 = _mm512_abs_ps(y);
    r3 = _mm512_min_ps(r1, r2);
    r0 = _mm512_max_ps(r1, r2);
    r0 = _mm512_fmadd_ps(r3, c0, r0);
    { auto _e = _mm512_rcp14_ps(r0); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r0, _e, two)); }
    r3 = _mm512_mul_ps(r3, r0);
    r0 = _mm512_fmadd_ps(r3, r3, c0);
    r0 = _mm512_fmadd_ps(r0, c2, c1);
    r0 = _mm512_mul_ps(r0, r3);
    r1 = _mm512_sub_ps(r1, r2);
    r2 = _mm512_sub_ps(c3, r0);
    r0 = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(r1)), r0, r2);
    r2 = _mm512_sub_ps(c4, r0);
    r0 = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(x)), r0, r2);
    r2 = _mm512_and_ps(y, c5);
    r0 = _mm512_xor_ps(r0, r2);
    return r0;
}
#endif
