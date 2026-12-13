// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5 | Mean: 0.16758964085408148 abs | Max: 0.41977304220199585 abs | Domain: x in [0, 15]
inline float fast_bessel_j0_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    const float c0 = -0.523592651f; // 0xbf060a2b
    const float c2 = 1.02744257f; // 0x3f83833d
    const float c5 = 2.68495626e-08f; // 0x32e6a2d0
    r0 = c0 * x;
    r1 = x * r0;
    r0 = r1 * r1 + c2;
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
inline __m256 fast_bessel_j0_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.523592651f);
    const __m256 c2 = _mm256_set1_ps(1.02744257f);
    const __m256 c5 = _mm256_set1_ps(2.68495626e-08f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r0 = _mm256_mul_ps(c0, x);
    r1 = _mm256_mul_ps(x, r0);
    r0 = _mm256_fmadd_ps(r1, r1, c2);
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
inline __m512 fast_bessel_j0_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.523592651f);
    const __m512 c2 = _mm512_set1_ps(1.02744257f);
    const __m512 c5 = _mm512_set1_ps(2.68495626e-08f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r0 = _mm512_mul_ps(c0, x);
    r1 = _mm512_mul_ps(x, r0);
    r0 = _mm512_fmadd_ps(r1, r1, c2);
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

// Balanced (6..12 тактов) | Cycles: 10 | Mean: 0.15795501318015143 abs | Max: 0.40297204256057739 abs | Domain: x in [0, 15]
inline float fast_bessel_j0_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.369281262f; // 0xbebd126f
    const float c1 = 22.8369961f; // 0x41b6b22b
    const float c2 = -1.85379243f; // 0xbfed4912
    const float c3 = 33.7377548f; // 0x4206f376
    const float c5 = 6517373.5f; // 0x4ac6e4fb
    r2 = r0 * c0;
    r3 = x * x + c2;
    r0 = std::fmax(x, r3);
    r3 = r0 * r2 + c2;
    r1 = r3 * r3 + r2;
    r2 = r1 * r1 + c1;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r0 = c3 * r2;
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
inline __m256 fast_bessel_j0_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.369281262f);
    const __m256 c1 = _mm256_set1_ps(22.8369961f);
    const __m256 c2 = _mm256_set1_ps(-1.85379243f);
    const __m256 c3 = _mm256_set1_ps(33.7377548f);
    const __m256 c5 = _mm256_set1_ps(6517373.5f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r2 = _mm256_mul_ps(r0, c0);
    r3 = _mm256_fmadd_ps(x, x, c2);
    r0 = _mm256_max_ps(x, r3);
    r3 = _mm256_fmadd_ps(r0, r2, c2);
    r1 = _mm256_fmadd_ps(r3, r3, r2);
    r2 = _mm256_fmadd_ps(r1, r1, c1);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r0 = _mm256_mul_ps(c3, r2);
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
inline __m512 fast_bessel_j0_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.369281262f);
    const __m512 c1 = _mm512_set1_ps(22.8369961f);
    const __m512 c2 = _mm512_set1_ps(-1.85379243f);
    const __m512 c3 = _mm512_set1_ps(33.7377548f);
    const __m512 c5 = _mm512_set1_ps(6517373.5f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r2 = _mm512_mul_ps(r0, c0);
    r3 = _mm512_fmadd_ps(x, x, c2);
    r0 = _mm512_max_ps(x, r3);
    r3 = _mm512_fmadd_ps(r0, r2, c2);
    r1 = _mm512_fmadd_ps(r3, r3, r2);
    r2 = _mm512_fmadd_ps(r1, r1, c1);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r0 = _mm512_mul_ps(c3, r2);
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

// High-Prec (12..22 тактов) | Cycles: 21.5 | Mean: 0.005119129981516291 abs | Max: 0.012990593910217285 abs | Domain: x in [0, 15]
inline float fast_bessel_j0_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.824449956f; // 0x3f530f27
    const float c1 = -0.222204939f; // 0xbe6389b1
    const float c3 = 0.296603322f; // 0x3e97dc64
    const float c5 = 1.0113342e+19f; // 0x5f0c59cf
    std::int32_t ia, ib, ir;
    r2 = x * x;
    { const float _d = std::fabs(c0) < 1.0e-30f ? std::copysign(1.0e-30f, c0) : c0; r3 = 1.0f / _d; }
    r3 = c0 * r3;
    r2 = r2 * c1 + r3;
    { const float _d = std::fabs(c0) < 1.0e-30f ? std::copysign(1.0e-30f, c0) : c0; r1 = 1.0f / _d; }
    r3 = c3 + r1;
    r3 = x - r3;
    r0 = x - c0;
    {
        const int _q = static_cast<int>(std::nearbyint(r0 * 0.63661977236758134308f));
        const float _r = r0 - static_cast<float>(_q) * 1.57079632679489661923f;
        const float _z = _r * _r;
        const float _s = _r * (1.0f + _z * (-0.16666666666666666667f + _z * (0.00833333333333333333f + _z * (-0.00019841269841269841f + _z * 0.00000275573192239859f))));
        const float _c = 1.0f + _z * (-0.5f + _z * (0.04166666666666666667f + _z * (-0.00138888888888888889f + _z * 0.00002480158730158730f)));
        switch (static_cast<unsigned>(_q) & 3u) {
        case 0u: r0 = _s; r1 = _c; break;
        case 1u: r0 = _c; r1 = -_s; break;
        case 2u: r0 = -_s; r1 = -_c; break;
        default: r0 = -_c; r1 = _s; break;
        }
    }
    {
        std::int32_t _ia, _ib; std::memcpy(&_ia, &x, sizeof(_ia)); std::memcpy(&_ib, &c5, sizeof(_ib));
        std::uint32_t _bits = static_cast<std::uint32_t>(_ib) - static_cast<std::uint32_t>(_ia >> 1);
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    r0 = r0 * r1;
    r0 = (r3 < 0.0f) ? r2 : r0;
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
inline __m256 fast_bessel_j0_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.824449956f);
    const __m256 c1 = _mm256_set1_ps(-0.222204939f);
    const __m256 c3 = _mm256_set1_ps(0.296603322f);
    const __m256 c5 = _mm256_set1_ps(1.0113342e+19f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r2 = _mm256_mul_ps(x, x);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(c0, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), c0); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r3 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r3 = _mm256_mul_ps(c0, r3);
    r2 = _mm256_fmadd_ps(r2, c1, r3);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(c0, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), c0); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r1 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r3 = _mm256_add_ps(c3, r1);
    r3 = _mm256_sub_ps(x, r3);
    r0 = _mm256_sub_ps(x, c0);
    {
        const __m256 _q = _mm256_round_ps(_mm256_mul_ps(r0, _mm256_set1_ps(0.63661977236758134308f)), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        const __m256i _qi = _mm256_cvtps_epi32(_q);
        const __m256 _r = _mm256_fnmadd_ps(_q, _mm256_set1_ps(1.57079632679489661923f), r0);
        const __m256 _z = _mm256_mul_ps(_r, _r);
        __m256 _s = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.00000275573192239859f), _mm256_set1_ps(-0.00019841269841269841f));
        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(0.00833333333333333333f));
        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(-0.16666666666666666667f));
        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(1.0f));
        _s = _mm256_mul_ps(_s, _r);
        __m256 _c = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.00002480158730158730f), _mm256_set1_ps(-0.00138888888888888889f));
        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(0.04166666666666666667f));
        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(-0.5f));
        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(1.0f));
        const __m256i _qmod = _mm256_and_si256(_qi, _mm256_set1_epi32(3));
        const __m256i _swap_bits = _mm256_slli_epi32(_qmod, 31);
        const __m256 _swap = _mm256_castsi256_ps(_swap_bits);
        const __m256i _sin_sign = _mm256_slli_epi32(_mm256_and_si256(_qmod, _mm256_set1_epi32(2)), 30);
        const __m256i _cos_sign = _mm256_slli_epi32(_mm256_and_si256(_mm256_xor_si256(_qmod, _mm256_srli_epi32(_qmod, 1)), _mm256_set1_epi32(1)), 31);
        __m256 _sin = _mm256_xor_ps(_mm256_blendv_ps(_s, _c, _swap), _mm256_castsi256_ps(_sin_sign));
        __m256 _cos = _mm256_xor_ps(_mm256_blendv_ps(_c, _s, _swap), _mm256_castsi256_ps(_cos_sign));
        r0 = _sin; r1 = _cos;
    }
    {
        auto _bits = _mm256_sub_epi32(_mm256_castps_si256(c5), _mm256_srai_epi32(_mm256_castps_si256(x), 1));
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
    r0 = _mm256_mul_ps(r0, r1);
    r0 = _mm256_blendv_ps(r0, r2, r3);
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
inline __m512 fast_bessel_j0_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.824449956f);
    const __m512 c1 = _mm512_set1_ps(-0.222204939f);
    const __m512 c3 = _mm512_set1_ps(0.296603322f);
    const __m512 c5 = _mm512_set1_ps(1.0113342e+19f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r2 = _mm512_mul_ps(x, x);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(c0, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), c0); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r3 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r3 = _mm512_mul_ps(c0, r3);
    r2 = _mm512_fmadd_ps(r2, c1, r3);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(c0, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), c0); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r1 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r3 = _mm512_add_ps(c3, r1);
    r3 = _mm512_sub_ps(x, r3);
    r0 = _mm512_sub_ps(x, c0);
    {
        const __m512 _q = _mm512_roundscale_ps(_mm512_mul_ps(r0, _mm512_set1_ps(0.63661977236758134308f)), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        const __m512i _qi = _mm512_cvtps_epi32(_q);
        const __m512 _r = _mm512_fnmadd_ps(_q, _mm512_set1_ps(1.57079632679489661923f), r0);
        const __m512 _z = _mm512_mul_ps(_r, _r);
        __m512 _s = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.00000275573192239859f), _mm512_set1_ps(-0.00019841269841269841f));
        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(0.00833333333333333333f));
        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(-0.16666666666666666667f));
        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(1.0f));
        _s = _mm512_mul_ps(_s, _r);
        __m512 _c = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.00002480158730158730f), _mm512_set1_ps(-0.00138888888888888889f));
        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(0.04166666666666666667f));
        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(-0.5f));
        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(1.0f));
        const __m512i _qmod = _mm512_and_si512(_qi, _mm512_set1_epi32(3));
        const __m512i _swap_bits = _mm512_slli_epi32(_qmod, 31);
        const __mmask16 _swap = _mm512_movepi32_mask(_swap_bits);
        const __m512i _sin_sign = _mm512_slli_epi32(_mm512_and_si512(_qmod, _mm512_set1_epi32(2)), 30);
        const __m512i _cos_sign = _mm512_slli_epi32(_mm512_and_si512(_mm512_xor_si512(_qmod, _mm512_srli_epi32(_qmod, 1)), _mm512_set1_epi32(1)), 31);
        __m512 _sin = _mm512_xor_ps(_mm512_mask_blend_ps(_swap, _s, _c), _mm512_castsi512_ps(_sin_sign));
        __m512 _cos = _mm512_xor_ps(_mm512_mask_blend_ps(_swap, _c, _s), _mm512_castsi512_ps(_cos_sign));
        r0 = _sin; r1 = _cos;
    }
    {
        auto _bits = _mm512_sub_epi32(_mm512_castps_si512(c5), _mm512_srai_epi32(_mm512_castps_si512(x), 1));
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
    r0 = _mm512_mul_ps(r0, r1);
    r0 = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(r3)), r0, r2);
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
