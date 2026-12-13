// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5 | Mean: 0.018812370790758055 abs | Max: 0.05844348669052124 abs | Domain: x in [-4, 4]
inline float fast_gaussian_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 0.470999539f; // 0x3ef126da
    const float c2 = 0.500235021f; // 0x3f000f67
    const float c4 = 0.352044076f; // 0x3eb43f1f
    r1 = x * x;
    r2 = r1 * r1 + c2;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r0 = c0 * r2;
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
inline __m256 fast_gaussian_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.470999539f);
    const __m256 c2 = _mm256_set1_ps(0.500235021f);
    const __m256 c4 = _mm256_set1_ps(0.352044076f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, x);
    r2 = _mm256_fmadd_ps(r1, r1, c2);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r0 = _mm256_mul_ps(c0, r2);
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
inline __m512 fast_gaussian_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.470999539f);
    const __m512 c2 = _mm512_set1_ps(0.500235021f);
    const __m512 c4 = _mm512_set1_ps(0.352044076f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, x);
    r2 = _mm512_fmadd_ps(r1, r1, c2);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r0 = _mm512_mul_ps(c0, r2);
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

// Balanced (6..12 тактов) | Cycles: 7 | Mean: 0.012838025250206934 abs | Max: 0.023066096007823944 abs | Domain: x in [-4, 4]
inline float fast_gaussian_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 2.64552188f; // 0x4029503b
    const float c2 = 0.736922324f; // 0x3f3ca6f1
    const float c3 = 0.0110453591f; // 0x3c34f798
    const float c5 = 0.217506811f; // 0x3e5eba1b
    r0 = c0 * c3 + c2;
    r1 = x * x + c5;
    r2 = r1 * r1 + c2;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r0 = r0 * r2;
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
inline __m256 fast_gaussian_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(2.64552188f);
    const __m256 c2 = _mm256_set1_ps(0.736922324f);
    const __m256 c3 = _mm256_set1_ps(0.0110453591f);
    const __m256 c5 = _mm256_set1_ps(0.217506811f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r0 = _mm256_fmadd_ps(c0, c3, c2);
    r1 = _mm256_fmadd_ps(x, x, c5);
    r2 = _mm256_fmadd_ps(r1, r1, c2);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r0 = _mm256_mul_ps(r0, r2);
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
inline __m512 fast_gaussian_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(2.64552188f);
    const __m512 c2 = _mm512_set1_ps(0.736922324f);
    const __m512 c3 = _mm512_set1_ps(0.0110453591f);
    const __m512 c5 = _mm512_set1_ps(0.217506811f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r0 = _mm512_fmadd_ps(c0, c3, c2);
    r1 = _mm512_fmadd_ps(x, x, c5);
    r2 = _mm512_fmadd_ps(r1, r1, c2);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r0 = _mm512_mul_ps(r0, r2);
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
