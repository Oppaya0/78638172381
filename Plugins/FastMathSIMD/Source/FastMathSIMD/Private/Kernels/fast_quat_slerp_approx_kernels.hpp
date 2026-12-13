// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// High-Prec (12..22 тактов) | Cycles: 16.5 | Mean: 0.00011913165685334752 abs | Max: 0.0003039240837097168 abs | Domain: x in [0, 1], y in [0, 1]
inline float fast_quat_slerp_approx_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.00005269f; // 0x3f8001ba
    const float c1 = 1.05217659f; // 0x3f86adb9
    const float c2 = -0.249358818f; // 0xbe7f57eb
    const float c4 = -0.25099504f; // 0xbe80826c
    const float c5 = 0.0f; // 0x00000000
    r0 = c0 - y;
    r1 = c0 - x;
    r3 = c0 + c0;
    r3 = r3 - y;
    r2 = y * r3;
    r2 = r2 * r1 + c5;
    r3 = x * c1 + c0;
    { const float _d = std::fabs(y) < 1.0e-30f ? std::copysign(1.0e-30f, y) : y; r1 = 1.0f / _d; }
    r3 = r1 * y + r3;
    r3 = r2 * c2 + r3;
    { const float _d = std::fabs(r3) < 1.0e-30f ? std::copysign(1.0e-30f, r3) : r3; r3 = 1.0f / _d; }
    r2 = r2 * r3;
    r0 = r0 * r2 + r0;
#ifdef FASTMATH_SAFE_CLAMP
    // Clamp exponent-all-ones return values to signed max finite.
    {
        std::uint32_t _result_bits; std::memcpy(&_result_bits, &r0, sizeof(r0));
        std::uint32_t _bits = _result_bits;
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
#endif
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_quat_slerp_approx_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.00005269f);
    const __m256 c1 = _mm256_set1_ps(1.05217659f);
    const __m256 c2 = _mm256_set1_ps(-0.249358818f);
    const __m256 c4 = _mm256_set1_ps(-0.25099504f);
    const __m256 c5 = _mm256_set1_ps(0.0f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r0 = _mm256_sub_ps(c0, y);
    r1 = _mm256_sub_ps(c0, x);
    r3 = _mm256_add_ps(c0, c0);
    r3 = _mm256_sub_ps(r3, y);
    r2 = _mm256_mul_ps(y, r3);
    r2 = _mm256_fmadd_ps(r2, r1, c5);
    r3 = _mm256_fmadd_ps(x, c1, c0);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(y, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r1 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r3 = _mm256_fmadd_ps(r1, y, r3);
    r3 = _mm256_fmadd_ps(r2, c2, r3);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r3, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r3); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r3 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r2 = _mm256_mul_ps(r2, r3);
    r0 = _mm256_fmadd_ps(r0, r2, r0);
#ifdef FASTMATH_SAFE_CLAMP
    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm256_castps_si256(r0);
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
#endif
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_quat_slerp_approx_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.00005269f);
    const __m512 c1 = _mm512_set1_ps(1.05217659f);
    const __m512 c2 = _mm512_set1_ps(-0.249358818f);
    const __m512 c4 = _mm512_set1_ps(-0.25099504f);
    const __m512 c5 = _mm512_set1_ps(0.0f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r0 = _mm512_sub_ps(c0, y);
    r1 = _mm512_sub_ps(c0, x);
    r3 = _mm512_add_ps(c0, c0);
    r3 = _mm512_sub_ps(r3, y);
    r2 = _mm512_mul_ps(y, r3);
    r2 = _mm512_fmadd_ps(r2, r1, c5);
    r3 = _mm512_fmadd_ps(x, c1, c0);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(y, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), y); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r1 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r3 = _mm512_fmadd_ps(r1, y, r3);
    r3 = _mm512_fmadd_ps(r2, c2, r3);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r3, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r3); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r3 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r2 = _mm512_mul_ps(r2, r3);
    r0 = _mm512_fmadd_ps(r0, r2, r0);
#ifdef FASTMATH_SAFE_CLAMP
    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm512_castps_si512(r0);
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
#endif
    return r0;
}
#endif
