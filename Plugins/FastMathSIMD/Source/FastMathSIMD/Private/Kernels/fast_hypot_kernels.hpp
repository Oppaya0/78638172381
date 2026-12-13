// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Balanced (6..12 тактов) | Cycles: 10.5 | Mean: 0.028587252242252229 abs | Max: 0.08063507080078125 abs | Domain: x, y in [-100, 100]
inline float fast_hypot_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    // Scaled: t=(min/max)^2 in [0,1]; sqrt(1+t) deg4 (rel ~2e-5). No overflow.
    const float c0 = 1.00002274f, c1 = 0.499271459f, c2 = -0.119349854f;
    const float c3 = 0.0445163425f, c4 = -0.0102642652f;
    float ax = std::fabs(x), ay = std::fabs(y);
    float mx = std::fmax(ax, ay), mn = std::fmin(ax, ay);
    if (mx == 0.0f) return 0.0f;
    r1 = mn / mx; r1 = r1 * r1;
    r0 = c4; r0 = r0 * r1 + c3; r0 = r0 * r1 + c2; r0 = r0 * r1 + c1; r0 = r0 * r1 + c0;
    r0 = mx * r0;
    (void)r2; (void)r3;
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
inline __m256 fast_hypot_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.00002274f), c1 = _mm256_set1_ps(0.499271459f);
    const __m256 c2 = _mm256_set1_ps(-0.119349854f), c3 = _mm256_set1_ps(0.0445163425f);
    const __m256 c4 = _mm256_set1_ps(-0.0102642652f), zero = _mm256_setzero_ps();
    const __m256 absm = _mm256_set1_ps(-0.0f);
    r1 = _mm256_andnot_ps(absm, x); r2 = _mm256_andnot_ps(absm, y);
    r3 = _mm256_max_ps(r1, r2);
    r1 = _mm256_min_ps(r1, r2);
    r1 = _mm256_div_ps(r1, _mm256_max_ps(r3, _mm256_set1_ps(1e-30f)));
    r1 = _mm256_mul_ps(r1, r1);
    r0 = c4; r0 = _mm256_fmadd_ps(r0, r1, c3); r0 = _mm256_fmadd_ps(r0, r1, c2);
    r0 = _mm256_fmadd_ps(r0, r1, c1); r0 = _mm256_fmadd_ps(r0, r1, c0);
    r0 = _mm256_mul_ps(r3, r0);
    r0 = _mm256_blendv_ps(r0, zero, _mm256_cmp_ps(r3, zero, _CMP_EQ_OQ));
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
inline __m512 fast_hypot_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.00002274f), c1 = _mm512_set1_ps(0.499271459f);
    const __m512 c2 = _mm512_set1_ps(-0.119349854f), c3 = _mm512_set1_ps(0.0445163425f);
    const __m512 c4 = _mm512_set1_ps(-0.0102642652f), zero = _mm512_setzero_ps();
    const __m512 absm = _mm512_set1_ps(-0.0f);
    r1 = _mm512_andnot_ps(absm, x); r2 = _mm512_andnot_ps(absm, y);
    r3 = _mm512_max_ps(r1, r2);
    r1 = _mm512_min_ps(r1, r2);
    r1 = _mm512_div_ps(r1, _mm512_max_ps(r3, _mm512_set1_ps(1e-30f)));
    r1 = _mm512_mul_ps(r1, r1);
    r0 = c4; r0 = _mm512_fmadd_ps(r0, r1, c3); r0 = _mm512_fmadd_ps(r0, r1, c2);
    r0 = _mm512_fmadd_ps(r0, r1, c1); r0 = _mm512_fmadd_ps(r0, r1, c0);
    r0 = _mm512_mul_ps(r3, r0);
    { __mmask16 zm = _mm512_cmpeq_ps_mask(r3, zero); r0 = _mm512_mask_blend_ps(zm, r0, zero); }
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

// High-Prec (12..22 тактов) | Cycles: 14.5 | Mean: 0.0010784293807707727 abs | Max: 0.0072388648986816406 abs | Domain: x, y in [-100, 100]
inline float fast_hypot_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    // FIX: was dividing by (max + c3), c3=-0.0103 -> sign flip/garbage near 0.
    // Now: u=(min/max)^2 in [0,1]; sqrt(1+u) deg6 (rel ~5e-7), zero-guarded.
    const float c0 = 1.00000047f, c1 = 0.499972517f, c2 = -0.124602404f;
    const float c3 = 0.0600569501f, c4 = -0.0311984197f;
    const float c5 = 0.0125147991f, c6 = -0.00253069291f;
    r1 = std::fabs(x);
    r2 = std::fabs(y);
    r3 = std::fmax(r1, r2);
    r1 = std::fmin(r1, r2);
    if (r3 == 0.0f) return 0.0f;
    r1 = r1 / r3;
    r1 = r1 * r1;
    r0 = c6;
    r0 = r0 * r1 + c5;
    r0 = r0 * r1 + c4;
    r0 = r0 * r1 + c3;
    r0 = r0 * r1 + c2;
    r0 = r0 * r1 + c1;
    r0 = r0 * r1 + c0;
    r0 = r3 * r0;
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
inline __m256 fast_hypot_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.00000047f), c1 = _mm256_set1_ps(0.499972517f);
    const __m256 c2 = _mm256_set1_ps(-0.124602404f), c3 = _mm256_set1_ps(0.0600569501f);
    const __m256 c4 = _mm256_set1_ps(-0.0311984197f), c5 = _mm256_set1_ps(0.0125147991f);
    const __m256 c6 = _mm256_set1_ps(-0.00253069291f), zero = _mm256_setzero_ps();
    r1 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y);
    r3 = _mm256_max_ps(r1, r2);
    r1 = _mm256_min_ps(r1, r2);
    r1 = _mm256_div_ps(r1, _mm256_max_ps(r3, _mm256_set1_ps(1e-30f)));
    r1 = _mm256_mul_ps(r1, r1);
    r0 = c6;
    r0 = _mm256_fmadd_ps(r0, r1, c5);
    r0 = _mm256_fmadd_ps(r0, r1, c4);
    r0 = _mm256_fmadd_ps(r0, r1, c3);
    r0 = _mm256_fmadd_ps(r0, r1, c2);
    r0 = _mm256_fmadd_ps(r0, r1, c1);
    r0 = _mm256_fmadd_ps(r0, r1, c0);
    r0 = _mm256_mul_ps(r3, r0);
    r0 = _mm256_blendv_ps(r0, zero, _mm256_cmp_ps(r3, zero, _CMP_EQ_OQ));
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
inline __m512 fast_hypot_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.00000047f), c1 = _mm512_set1_ps(0.499972517f);
    const __m512 c2 = _mm512_set1_ps(-0.124602404f), c3 = _mm512_set1_ps(0.0600569501f);
    const __m512 c4 = _mm512_set1_ps(-0.0311984197f), c5 = _mm512_set1_ps(0.0125147991f);
    const __m512 c6 = _mm512_set1_ps(-0.00253069291f), zero = _mm512_setzero_ps();
    r1 = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
    r2 = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), y);
    r3 = _mm512_max_ps(r1, r2);
    r1 = _mm512_min_ps(r1, r2);
    r1 = _mm512_div_ps(r1, _mm512_max_ps(r3, _mm512_set1_ps(1e-30f)));
    r1 = _mm512_mul_ps(r1, r1);
    r0 = c6;
    r0 = _mm512_fmadd_ps(r0, r1, c5);
    r0 = _mm512_fmadd_ps(r0, r1, c4);
    r0 = _mm512_fmadd_ps(r0, r1, c3);
    r0 = _mm512_fmadd_ps(r0, r1, c2);
    r0 = _mm512_fmadd_ps(r0, r1, c1);
    r0 = _mm512_fmadd_ps(r0, r1, c0);
    r0 = _mm512_mul_ps(r3, r0);
    { __mmask16 zm = _mm512_cmpeq_ps_mask(r3, zero); r0 = _mm512_mask_blend_ps(zm, r0, zero); }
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
