// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5.5 | Mean: 0.029474383859941677 abs | Max: 0.089600827544927597 abs
inline float fast_gelu_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 0.751005173f; // 0x3f4041e0
    const float c1 = -0.448949814f; // 0xbee5dcc0
    const float c2 = -0.491698027f; // 0xbefbbfd8
    const float c3 = -0.0731189847f; // 0xbd95bf68
    const float c4 = 0.109533533f; // 0x3de0531e
    const float c5 = 16516.2734f; // 0x4681088c
    r1 = std::fmax(x, c3);
    r2 = c4 * c2 + r1;
    r0 = std::fmin(x, c0);
    r1 = x * c1 + r0;
    r0 = r1 * c3 + r2;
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
inline __m256 fast_gelu_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.751005173f);
    const __m256 c1 = _mm256_set1_ps(-0.448949814f);
    const __m256 c2 = _mm256_set1_ps(-0.491698027f);
    const __m256 c3 = _mm256_set1_ps(-0.0731189847f);
    const __m256 c4 = _mm256_set1_ps(0.109533533f);
    const __m256 c5 = _mm256_set1_ps(16516.2734f);
    r1 = _mm256_max_ps(x, c3);
    r2 = _mm256_fmadd_ps(c4, c2, r1);
    r0 = _mm256_min_ps(x, c0);
    r1 = _mm256_fmadd_ps(x, c1, r0);
    r0 = _mm256_fmadd_ps(r1, c3, r2);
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
inline __m512 fast_gelu_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.751005173f);
    const __m512 c1 = _mm512_set1_ps(-0.448949814f);
    const __m512 c2 = _mm512_set1_ps(-0.491698027f);
    const __m512 c3 = _mm512_set1_ps(-0.0731189847f);
    const __m512 c4 = _mm512_set1_ps(0.109533533f);
    const __m512 c5 = _mm512_set1_ps(16516.2734f);
    r1 = _mm512_max_ps(x, c3);
    r2 = _mm512_fmadd_ps(c4, c2, r1);
    r0 = _mm512_min_ps(x, c0);
    r1 = _mm512_fmadd_ps(x, c1, r0);
    r0 = _mm512_fmadd_ps(r1, c3, r2);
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

// Balanced (6..12 тактов) | Cycles: 11.5 | Mean: 0.016145618622136419 abs | Max: 0.072058838763950916 abs
inline float fast_gelu_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -1.41270244f; // 0xbfb4d36f
    const float c1 = -0.880639255f; // 0xbf617193
    const float c3 = 0.206319943f; // 0x3e534589
    const float c4 = 5.39258735e-08f; // 0x33679c20
    r1 = c3 * c4;
    r2 = x * x + c0;
    r3 = r2 + r2;
    r2 = r3 * c3 + c4;
    r0 = std::fmax(r1, r0);
    r3 = r3 * r2 + r5;
    r2 = r3 * c1 + c0;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r0 = c3 * r2 + r0;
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
inline __m256 fast_gelu_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-1.41270244f);
    const __m256 c1 = _mm256_set1_ps(-0.880639255f);
    const __m256 c3 = _mm256_set1_ps(0.206319943f);
    const __m256 c4 = _mm256_set1_ps(5.39258735e-08f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(c3, c4);
    r2 = _mm256_fmadd_ps(x, x, c0);
    r3 = _mm256_add_ps(r2, r2);
    r2 = _mm256_fmadd_ps(r3, c3, c4);
    r0 = _mm256_max_ps(r1, r0);
    r3 = _mm256_fmadd_ps(r3, r2, r5);
    r2 = _mm256_fmadd_ps(r3, c1, c0);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r0 = _mm256_fmadd_ps(c3, r2, r0);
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
inline __m512 fast_gelu_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-1.41270244f);
    const __m512 c1 = _mm512_set1_ps(-0.880639255f);
    const __m512 c3 = _mm512_set1_ps(0.206319943f);
    const __m512 c4 = _mm512_set1_ps(5.39258735e-08f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(c3, c4);
    r2 = _mm512_fmadd_ps(x, x, c0);
    r3 = _mm512_add_ps(r2, r2);
    r2 = _mm512_fmadd_ps(r3, c3, c4);
    r0 = _mm512_max_ps(r1, r0);
    r3 = _mm512_fmadd_ps(r3, r2, r5);
    r2 = _mm512_fmadd_ps(r3, c1, c0);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r0 = _mm512_fmadd_ps(c3, r2, r0);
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

// High-Prec (12..22 тактов) | Cycles: 13 | Mean: 0.019329754622619048 abs | Max: 0.068162900367497059 abs
inline float fast_gelu_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -4.0063839f; // 0xc080344c
    const float c1 = -3.26281714f; // 0xc050d1ff
    const float c3 = -2.44709134f; // 0xc01c9d25
    const float c4 = -0.0133323027f; // 0xbc5a6fbb
    const float c5 = 1.75051825e+13f; // 0x557ebbe3
    r0 = x * r0;
    r3 = c0 + r0;
    r0 = r0 + r5;
    r0 = r0 * r3 + r3;
    r1 = std::fmax(x, r5);
    r3 = r0 * c4 + c0;
    r2 = std::fmin(r0, c3);
    r3 = c1 * r2 + r3;
    r0 = r2 * c4 + r1;
    r2 = c4 * r1 + r3;
    r0 = r2 * c4 + r0;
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
inline __m256 fast_gelu_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-4.0063839f);
    const __m256 c1 = _mm256_set1_ps(-3.26281714f);
    const __m256 c3 = _mm256_set1_ps(-2.44709134f);
    const __m256 c4 = _mm256_set1_ps(-0.0133323027f);
    const __m256 c5 = _mm256_set1_ps(1.75051825e+13f);
    r0 = _mm256_mul_ps(x, r0);
    r3 = _mm256_add_ps(c0, r0);
    r0 = _mm256_add_ps(r0, r5);
    r0 = _mm256_fmadd_ps(r0, r3, r3);
    r1 = _mm256_max_ps(x, r5);
    r3 = _mm256_fmadd_ps(r0, c4, c0);
    r2 = _mm256_min_ps(r0, c3);
    r3 = _mm256_fmadd_ps(c1, r2, r3);
    r0 = _mm256_fmadd_ps(r2, c4, r1);
    r2 = _mm256_fmadd_ps(c4, r1, r3);
    r0 = _mm256_fmadd_ps(r2, c4, r0);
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
inline __m512 fast_gelu_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-4.0063839f);
    const __m512 c1 = _mm512_set1_ps(-3.26281714f);
    const __m512 c3 = _mm512_set1_ps(-2.44709134f);
    const __m512 c4 = _mm512_set1_ps(-0.0133323027f);
    const __m512 c5 = _mm512_set1_ps(1.75051825e+13f);
    r0 = _mm512_mul_ps(x, r0);
    r3 = _mm512_add_ps(c0, r0);
    r0 = _mm512_add_ps(r0, r5);
    r0 = _mm512_fmadd_ps(r0, r3, r3);
    r1 = _mm512_max_ps(x, r5);
    r3 = _mm512_fmadd_ps(r0, c4, c0);
    r2 = _mm512_min_ps(r0, c3);
    r3 = _mm512_fmadd_ps(c1, r2, r3);
    r0 = _mm512_fmadd_ps(r2, c4, r1);
    r2 = _mm512_fmadd_ps(c4, r1, r3);
    r0 = _mm512_fmadd_ps(r2, c4, r0);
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
