// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 3.5 | Mean Err: 0.00097043242815881973% | Max Err: 0.20366382598876953% | Domain: x in [0.01, 1000]
inline float fast_rsqrt_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r2 = 0.0f;
    const float c0 = -0.434822649f; // 0xbedea113
    const float c2 = 0.509292364f; // 0x3f0260fc
    const float c5 = 8.37600976e+18f; // 0x5ee87b21
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); std::memcpy(&ib, &c5, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r0 = c2 * r2 + r2;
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
inline __m256 fast_rsqrt_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.434822649f);
    const __m256 c2 = _mm256_set1_ps(0.509292364f);
    const __m256 c5 = _mm256_set1_ps(8.37600976e+18f);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c5), _mm256_srai_epi32(_mm256_castps_si256(x), 1)));
    r0 = _mm256_fmadd_ps(c2, r2, r2);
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
inline __m512 fast_rsqrt_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.434822649f);
    const __m512 c2 = _mm512_set1_ps(0.509292364f);
    const __m512 c5 = _mm512_set1_ps(8.37600976e+18f);
    r2 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c5), _mm512_srai_epi32(_mm512_castps_si512(x), 1)));
    r0 = _mm512_fmadd_ps(c2, r2, r2);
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

// Balanced (6..12 тактов) | Cycles: 11 | Mean Err: 0.00014545230081100047% | Max Err: 0.00028833513677350216% | Domain: x in [0.01, 1000]
inline float fast_rsqrt_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 1.31964991e+19f; // 0x5f372362
    const float c1 = -0.499997705f; // 0xbeffffb3
    const float c2 = 1.5f; // 0x3fc00000
    std::int32_t ia, ib, ir;
    {
        std::int32_t _ia, _ib; std::memcpy(&_ia, &x, sizeof(_ia)); std::memcpy(&_ib, &c0, sizeof(_ib));
        std::uint32_t _bits = static_cast<std::uint32_t>(_ib) - static_cast<std::uint32_t>(_ia >> 1);
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    r1 = r0 * r0;
    r1 = x * r1;
    r2 = r1 * c1 + c2;
    r0 = r0 * r2;
    r1 = r0 * r0;
    r1 = x * r1;
    r2 = r1 * c1 + c2;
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
inline __m256 fast_rsqrt_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.31964991e+19f);
    const __m256 c1 = _mm256_set1_ps(-0.499997705f);
    const __m256 c2 = _mm256_set1_ps(1.5f);
    {
        auto _bits = _mm256_sub_epi32(_mm256_castps_si256(c0), _mm256_srai_epi32(_mm256_castps_si256(x), 1));
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
    r1 = _mm256_mul_ps(r0, r0);
    r1 = _mm256_mul_ps(x, r1);
    r2 = _mm256_fmadd_ps(r1, c1, c2);
    r0 = _mm256_mul_ps(r0, r2);
    r1 = _mm256_mul_ps(r0, r0);
    r1 = _mm256_mul_ps(x, r1);
    r2 = _mm256_fmadd_ps(r1, c1, c2);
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
inline __m512 fast_rsqrt_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.31964991e+19f);
    const __m512 c1 = _mm512_set1_ps(-0.499997705f);
    const __m512 c2 = _mm512_set1_ps(1.5f);
    {
        auto _bits = _mm512_sub_epi32(_mm512_castps_si512(c0), _mm512_srai_epi32(_mm512_castps_si512(x), 1));
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
    r1 = _mm512_mul_ps(r0, r0);
    r1 = _mm512_mul_ps(x, r1);
    r2 = _mm512_fmadd_ps(r1, c1, c2);
    r0 = _mm512_mul_ps(r0, r2);
    r1 = _mm512_mul_ps(r0, r0);
    r1 = _mm512_mul_ps(x, r1);
    r2 = _mm512_fmadd_ps(r1, c1, c2);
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

// High-Prec (12..22 тактов) | Cycles: 14 | Mean Err: 0.00015009075026711953% | Max Err: 0.00027651655504615062% | Domain: x in [0.01, 1000]
inline float fast_rsqrt_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 1.31964826e+19f; // 0x5f372353
    const float c1 = -0.499997556f; // 0xbeffffae
    const float c2 = 1.5f; // 0x3fc00000
    std::int32_t ia, ib, ir;
    {
        std::int32_t _ia, _ib; std::memcpy(&_ia, &x, sizeof(_ia)); std::memcpy(&_ib, &c0, sizeof(_ib));
        std::uint32_t _bits = static_cast<std::uint32_t>(_ib) - static_cast<std::uint32_t>(_ia >> 1);
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    r1 = r0 * r0;
    r1 = x * r1;
    r2 = r1 * c1 + c2;
    r0 = r0 * r2;
    r1 = r0 * r0;
    r1 = x * r1;
    r2 = r1 * c1 + c2;
    r0 = r0 * r2;
    { const float _d = std::fabs(r0) < 1.0e-30f ? std::copysign(1.0e-30f, r0) : r0; r0 = 1.0f / _d; }
    { const float _d = std::fabs(r0) < 1.0e-30f ? std::copysign(1.0e-30f, r0) : r0; r0 = 1.0f / _d; }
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
inline __m256 fast_rsqrt_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.31964826e+19f);
    const __m256 c1 = _mm256_set1_ps(-0.499997556f);
    const __m256 c2 = _mm256_set1_ps(1.5f);
    const __m256 two = _mm256_set1_ps(2.0f);
    {
        auto _bits = _mm256_sub_epi32(_mm256_castps_si256(c0), _mm256_srai_epi32(_mm256_castps_si256(x), 1));
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
    r1 = _mm256_mul_ps(r0, r0);
    r1 = _mm256_mul_ps(x, r1);
    r2 = _mm256_fmadd_ps(r1, c1, c2);
    r0 = _mm256_mul_ps(r0, r2);
    r1 = _mm256_mul_ps(r0, r0);
    r1 = _mm256_mul_ps(x, r1);
    r2 = _mm256_fmadd_ps(r1, c1, c2);
    r0 = _mm256_mul_ps(r0, r2);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r0, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r0); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r0, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r0); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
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
inline __m512 fast_rsqrt_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.31964826e+19f);
    const __m512 c1 = _mm512_set1_ps(-0.499997556f);
    const __m512 c2 = _mm512_set1_ps(1.5f);
    const __m512 two = _mm512_set1_ps(2.0f);
    {
        auto _bits = _mm512_sub_epi32(_mm512_castps_si512(c0), _mm512_srai_epi32(_mm512_castps_si512(x), 1));
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
    r1 = _mm512_mul_ps(r0, r0);
    r1 = _mm512_mul_ps(x, r1);
    r2 = _mm512_fmadd_ps(r1, c1, c2);
    r0 = _mm512_mul_ps(r0, r2);
    r1 = _mm512_mul_ps(r0, r0);
    r1 = _mm512_mul_ps(x, r1);
    r2 = _mm512_fmadd_ps(r1, c1, c2);
    r0 = _mm512_mul_ps(r0, r2);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r0, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r0); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r0, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r0); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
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
