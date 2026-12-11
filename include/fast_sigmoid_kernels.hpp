// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 3.5 | Mean: 0.029568885701293009 abs | Max: 0.07868492603302002 abs
inline float fast_sigmoid_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r3 = 0.0f;
    const float c1 = 0.686722457f; // 0x3f2fcd0b
    const float c2 = 0.120977722f; // 0x3df7c32b
    const float c3 = 0.994955957f; // 0x3f7eb56f
    r0 = x * c2 + c1;
    r0 = r0 * r0 + r3;
    r0 = std::fmin(r0, c3);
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
inline __m256 fast_sigmoid_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(0.686722457f);
    const __m256 c2 = _mm256_set1_ps(0.120977722f);
    const __m256 c3 = _mm256_set1_ps(0.994955957f);
    r0 = _mm256_fmadd_ps(x, c2, c1);
    r0 = _mm256_fmadd_ps(r0, r0, r3);
    r0 = _mm256_min_ps(r0, c3);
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
inline __m512 fast_sigmoid_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(0.686722457f);
    const __m512 c2 = _mm512_set1_ps(0.120977722f);
    const __m512 c3 = _mm512_set1_ps(0.994955957f);
    r0 = _mm512_fmadd_ps(x, c2, c1);
    r0 = _mm512_fmadd_ps(r0, r0, r3);
    r0 = _mm512_min_ps(r0, c3);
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

// High-Prec (12..22 тактов) | Cycles: 15 | Mean: 0.027720558406747878 abs | Max: 0.4730525016784668 abs
inline float fast_sigmoid_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.0533223003f; // 0xbd5a687c
    const float c2 = -3.61701465f; // 0xc0677d2b
    const float c3 = -0.10206265f; // 0xbdd10639
    const float c4 = 0.0269436073f; // 0x3cdcb8d7
    const float c5 = 0.00645336509f; // 0x3bd376c0
    r0 = y * c0 + r1;
    r3 = y * r0 + c3;
    r3 = std::fmin(r3, x);
    r0 = r3 * r3 + y;
    r3 = x * r0 + c3;
    r0 = std::fabs(x);
    r2 = r3 * c2 + r0;
    r0 = std::fabs(x);
    r3 = c2 * x + r2;
    r0 = r3 * y + r0;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r0 = r0 * r2 + c4;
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
inline __m256 fast_sigmoid_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.0533223003f);
    const __m256 c2 = _mm256_set1_ps(-3.61701465f);
    const __m256 c3 = _mm256_set1_ps(-0.10206265f);
    const __m256 c4 = _mm256_set1_ps(0.0269436073f);
    const __m256 c5 = _mm256_set1_ps(0.00645336509f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r0 = _mm256_fmadd_ps(y, c0, r1);
    r3 = _mm256_fmadd_ps(y, r0, c3);
    r3 = _mm256_min_ps(r3, x);
    r0 = _mm256_fmadd_ps(r3, r3, y);
    r3 = _mm256_fmadd_ps(x, r0, c3);
    r0 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_fmadd_ps(r3, c2, r0);
    r0 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r3 = _mm256_fmadd_ps(c2, x, r2);
    r0 = _mm256_fmadd_ps(r3, y, r0);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r0 = _mm256_fmadd_ps(r0, r2, c4);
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
inline __m512 fast_sigmoid_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.0533223003f);
    const __m512 c2 = _mm512_set1_ps(-3.61701465f);
    const __m512 c3 = _mm512_set1_ps(-0.10206265f);
    const __m512 c4 = _mm512_set1_ps(0.0269436073f);
    const __m512 c5 = _mm512_set1_ps(0.00645336509f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r0 = _mm512_fmadd_ps(y, c0, r1);
    r3 = _mm512_fmadd_ps(y, r0, c3);
    r3 = _mm512_min_ps(r3, x);
    r0 = _mm512_fmadd_ps(r3, r3, y);
    r3 = _mm512_fmadd_ps(x, r0, c3);
    r0 = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
    r2 = _mm512_fmadd_ps(r3, c2, r0);
    r0 = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
    r3 = _mm512_fmadd_ps(c2, x, r2);
    r0 = _mm512_fmadd_ps(r3, y, r0);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r0 = _mm512_fmadd_ps(r0, r2, c4);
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
