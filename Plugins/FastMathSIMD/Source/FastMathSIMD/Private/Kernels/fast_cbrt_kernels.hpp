// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 4 | Mean Err: 1.7292966882928986% | Max Err: 3.1460841065079128% | Domain: x in [1e-6, 1e6]
inline float fast_cbrt_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 0.998757124f; // 0x3f7fae8c
    const float c3 = -1.33079505f; // 0xbfaa577e
    const float c4 = 0.0527857319f; // 0x3d5835da
    {
        float _v = x;
        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));
        const std::uint32_t _sign = _bits & 0x80000000u;
        _bits = (_bits & 0x7fffffffu) / 3u + 0x2a5137a0u;
        _bits = (_bits & 0x7fffffffu) | _sign;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    r2 = std::fabs(r1);
    r0 = r0 * c0 + r2;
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
inline __m256 fast_cbrt_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.998757124f);
    const __m256 c3 = _mm256_set1_ps(-1.33079505f);
    const __m256 c4 = _mm256_set1_ps(0.0527857319f);
    { auto _bits = _mm256_and_si256(_mm256_castps_si256(x), _mm256_set1_epi32(0x7fffffff)); auto _q = _mm256_cvttps_epi32(_mm256_mul_ps(_mm256_cvtepi32_ps(_bits), _mm256_set1_ps(0.33333333333333333333f))); _q = _mm256_add_epi32(_q, _mm256_set1_epi32(0x2a5137a0)); auto _sign = _mm256_and_si256(_mm256_castps_si256(x), _mm256_set1_epi32(-2147483647 - 1)); r0 = _mm256_castsi256_ps(_mm256_or_si256(_q, _sign)); }
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r1);
    r0 = _mm256_fmadd_ps(r0, c0, r2);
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
inline __m512 fast_cbrt_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.998757124f);
    const __m512 c3 = _mm512_set1_ps(-1.33079505f);
    const __m512 c4 = _mm512_set1_ps(0.0527857319f);
    { auto _bits = _mm512_and_si512(_mm512_castps_si512(x), _mm512_set1_epi32(0x7fffffff)); auto _q = _mm512_cvttps_epi32(_mm512_mul_ps(_mm512_cvtepi32_ps(_bits), _mm512_set1_ps(0.33333333333333333333f))); _q = _mm512_add_epi32(_q, _mm512_set1_epi32(0x2a5137a0)); auto _sign = _mm512_and_si512(_mm512_castps_si512(x), _mm512_set1_epi32(-2147483647 - 1)); r0 = _mm512_castsi512_ps(_mm512_or_si512(_q, _sign)); }
    r2 = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r1);
    r0 = _mm512_fmadd_ps(r0, c0, r2);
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

// Balanced (6..12 тактов) | Cycles: 8 | Mean Err: 0.01948812097041424% | Max Err: 0.055360130374005882% | Domain: x in [1e-6, 1e6]
inline float fast_cbrt_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c1 = 1.99649751f; // 0x3fff8d3b
    const float c2 = 0.333577394f; // 0x3eaacaa8
    const float c4 = 0.0f; // 0x00000000
    {
        float _v = x;
        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));
        const std::uint32_t _sign = _bits & 0x80000000u;
        _bits = (_bits & 0x7fffffffu) / 3u + 0x2a5137a0u;
        _bits = (_bits & 0x7fffffffu) | _sign;
        std::memcpy(&r1, &_bits, sizeof(_bits));
    }
    r2 = r1 * r1;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r2 = x * r2;
    r1 = r1 * c1 + r2;
    r0 = r1 * c2;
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
inline __m256 fast_cbrt_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(1.99649751f);
    const __m256 c2 = _mm256_set1_ps(0.333577394f);
    const __m256 c4 = _mm256_set1_ps(0.0f);
    const __m256 two = _mm256_set1_ps(2.0f);
    { auto _bits = _mm256_and_si256(_mm256_castps_si256(x), _mm256_set1_epi32(0x7fffffff)); auto _q = _mm256_cvttps_epi32(_mm256_mul_ps(_mm256_cvtepi32_ps(_bits), _mm256_set1_ps(0.33333333333333333333f))); _q = _mm256_add_epi32(_q, _mm256_set1_epi32(0x2a5137a0)); auto _sign = _mm256_and_si256(_mm256_castps_si256(x), _mm256_set1_epi32(-2147483647 - 1)); r1 = _mm256_castsi256_ps(_mm256_or_si256(_q, _sign)); }
    r2 = _mm256_mul_ps(r1, r1);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r2 = _mm256_mul_ps(x, r2);
    r1 = _mm256_fmadd_ps(r1, c1, r2);
    r0 = _mm256_mul_ps(r1, c2);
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
inline __m512 fast_cbrt_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(1.99649751f);
    const __m512 c2 = _mm512_set1_ps(0.333577394f);
    const __m512 c4 = _mm512_set1_ps(0.0f);
    const __m512 two = _mm512_set1_ps(2.0f);
    { auto _bits = _mm512_and_si512(_mm512_castps_si512(x), _mm512_set1_epi32(0x7fffffff)); auto _q = _mm512_cvttps_epi32(_mm512_mul_ps(_mm512_cvtepi32_ps(_bits), _mm512_set1_ps(0.33333333333333333333f))); _q = _mm512_add_epi32(_q, _mm512_set1_epi32(0x2a5137a0)); auto _sign = _mm512_and_si512(_mm512_castps_si512(x), _mm512_set1_epi32(-2147483647 - 1)); r1 = _mm512_castsi512_ps(_mm512_or_si512(_q, _sign)); }
    r2 = _mm512_mul_ps(r1, r1);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r2 = _mm512_mul_ps(x, r2);
    r1 = _mm512_fmadd_ps(r1, c1, r2);
    r0 = _mm512_mul_ps(r1, c2);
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

// High-Prec (12..22 тактов) | Cycles: 14 | Mean Err: 7.9480656928419023e-06% | Max Err: 3.5325549073840639e-05% | Domain: x in [1e-6, 1e6]
inline float fast_cbrt_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c1 = 1.99711645f; // 0x3fffa183
    const float c2 = 0.333654076f; // 0x3eaad4b5
    {
        float _v = x;
        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));
        const std::uint32_t _sign = _bits & 0x80000000u;
        _bits = (_bits & 0x7fffffffu) / 3u + 0x2a5137a0u;
        _bits = (_bits & 0x7fffffffu) | _sign;
        std::memcpy(&r1, &_bits, sizeof(_bits));
    }
    r2 = r1 * r1;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r2 = x * r2;
    r1 = r1 * c1 + r2;
    r0 = r1 * c2;
    r2 = r0 * r0;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r2 = x * r2;
    r0 = r0 * c1 + r2;
    r0 = r0 * c2;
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
inline __m256 fast_cbrt_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(1.99711645f);
    const __m256 c2 = _mm256_set1_ps(0.333654076f);
    const __m256 two = _mm256_set1_ps(2.0f);
    { auto _bits = _mm256_and_si256(_mm256_castps_si256(x), _mm256_set1_epi32(0x7fffffff)); auto _q = _mm256_cvttps_epi32(_mm256_mul_ps(_mm256_cvtepi32_ps(_bits), _mm256_set1_ps(0.33333333333333333333f))); _q = _mm256_add_epi32(_q, _mm256_set1_epi32(0x2a5137a0)); auto _sign = _mm256_and_si256(_mm256_castps_si256(x), _mm256_set1_epi32(-2147483647 - 1)); r1 = _mm256_castsi256_ps(_mm256_or_si256(_q, _sign)); }
    r2 = _mm256_mul_ps(r1, r1);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r2 = _mm256_mul_ps(x, r2);
    r1 = _mm256_fmadd_ps(r1, c1, r2);
    r0 = _mm256_mul_ps(r1, c2);
    r2 = _mm256_mul_ps(r0, r0);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r2 = _mm256_mul_ps(x, r2);
    r0 = _mm256_fmadd_ps(r0, c1, r2);
    r0 = _mm256_mul_ps(r0, c2);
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
inline __m512 fast_cbrt_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(1.99711645f);
    const __m512 c2 = _mm512_set1_ps(0.333654076f);
    const __m512 two = _mm512_set1_ps(2.0f);
    { auto _bits = _mm512_and_si512(_mm512_castps_si512(x), _mm512_set1_epi32(0x7fffffff)); auto _q = _mm512_cvttps_epi32(_mm512_mul_ps(_mm512_cvtepi32_ps(_bits), _mm512_set1_ps(0.33333333333333333333f))); _q = _mm512_add_epi32(_q, _mm512_set1_epi32(0x2a5137a0)); auto _sign = _mm512_and_si512(_mm512_castps_si512(x), _mm512_set1_epi32(-2147483647 - 1)); r1 = _mm512_castsi512_ps(_mm512_or_si512(_q, _sign)); }
    r2 = _mm512_mul_ps(r1, r1);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r2 = _mm512_mul_ps(x, r2);
    r1 = _mm512_fmadd_ps(r1, c1, r2);
    r0 = _mm512_mul_ps(r1, c2);
    r2 = _mm512_mul_ps(r0, r0);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r2 = _mm512_mul_ps(x, r2);
    r0 = _mm512_fmadd_ps(r0, c1, r2);
    r0 = _mm512_mul_ps(r0, c2);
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
