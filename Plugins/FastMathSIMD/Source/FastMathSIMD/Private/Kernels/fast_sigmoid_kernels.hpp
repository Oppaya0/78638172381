// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 3.5 | Mean: 0.029568885689946318 abs | Max: 0.07868492603302002 abs | Domain: x in [-8, 8]
inline float fast_sigmoid_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r3 = 0.0f;
    // deg5 q(|x|) on [0,6]; anchor a0=0.5001 -> exact 0.5 at 0 via symmetry construct.
    const float a0 = 0.5f, a1 = -0.249641448f, a2 = -0.00548282492f;
    const float a3 = 0.0324765741f, a4 = -0.00962592905f, a5 = 0.0011881527f;
    const float a6 = -5.53354778e-05f;
    float ax = std::fabs(x);
    float ac = std::fmin(ax, 6.0f);
    float s = a6; s = s * ac + a5; s = s * ac + a4; s = s * ac + a3;
    s = s * ac + a2; s = s * ac + a1; s = s * ac + a0;
    float sig = (x >= 0.0f) ? (1.0f - s) : s;
    if (ax > 6.0f) sig = (x >= 0.0f) ? 1.0f : 0.0f;
    r0 = sig;
    if (x == 0.0f) r0 = 0.5f; // zero-anchor fix
    (void)r3;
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
    const __m256 a0 = _mm256_set1_ps(0.5f), a1 = _mm256_set1_ps(-0.249641448f);
    const __m256 a2 = _mm256_set1_ps(-0.00548282492f), a3 = _mm256_set1_ps(0.0324765741f);
    const __m256 a4 = _mm256_set1_ps(-0.00962592905f), a5 = _mm256_set1_ps(0.0011881527f);
    const __m256 a6 = _mm256_set1_ps(-5.53354778e-05f);
    const __m256 zero = _mm256_setzero_ps(), one = _mm256_set1_ps(1.0f);
    __m256 ax = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    __m256 ac = _mm256_min_ps(ax, _mm256_set1_ps(6.0f));
    __m256 s = a6; s = _mm256_fmadd_ps(s, ac, a5); s = _mm256_fmadd_ps(s, ac, a4);
    s = _mm256_fmadd_ps(s, ac, a3); s = _mm256_fmadd_ps(s, ac, a2);
    s = _mm256_fmadd_ps(s, ac, a1); s = _mm256_fmadd_ps(s, ac, a0);
    __m256 neg = _mm256_cmp_ps(x, zero, _CMP_LT_OQ);
    __m256 sig = _mm256_blendv_ps(_mm256_sub_ps(one, s), s, neg);
    __m256 big = _mm256_cmp_ps(ax, _mm256_set1_ps(6.0f), _CMP_GT_OQ);
    sig = _mm256_blendv_ps(sig, _mm256_blendv_ps(one, zero, neg), big);
    r0 = _mm256_blendv_ps(sig, _mm256_set1_ps(0.5f), _mm256_cmp_ps(x, zero, _CMP_EQ_OQ));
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
    const __m512 a0 = _mm512_set1_ps(0.5f), a1 = _mm512_set1_ps(-0.249641448f);
    const __m512 a2 = _mm512_set1_ps(-0.00548282492f), a3 = _mm512_set1_ps(0.0324765741f);
    const __m512 a4 = _mm512_set1_ps(-0.00962592905f), a5 = _mm512_set1_ps(0.0011881527f);
    const __m512 a6 = _mm512_set1_ps(-5.53354778e-05f);
    const __m512 zero = _mm512_setzero_ps(), one = _mm512_set1_ps(1.0f);
    __m512 ax = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
    __m512 ac = _mm512_min_ps(ax, _mm512_set1_ps(6.0f));
    __m512 s = a6; s = _mm512_fmadd_ps(s, ac, a5); s = _mm512_fmadd_ps(s, ac, a4);
    s = _mm512_fmadd_ps(s, ac, a3); s = _mm512_fmadd_ps(s, ac, a2);
    s = _mm512_fmadd_ps(s, ac, a1); s = _mm512_fmadd_ps(s, ac, a0);
    __mmask16 neg = _mm512_cmplt_ps_mask(x, zero);
    __m512 sig = _mm512_mask_blend_ps(neg, _mm512_sub_ps(one, s), s);
    __mmask16 big = _mm512_cmp_ps_mask(ax, _mm512_set1_ps(6.0f), _CMP_GT_OQ);
    __m512 asym = _mm512_mask_blend_ps(neg, one, zero);
    sig = _mm512_mask_blend_ps(big, sig, asym);
    { __mmask16 zm = _mm512_cmpeq_ps_mask(x, zero);
      r0 = _mm512_mask_blend_ps(zm, sig, _mm512_set1_ps(0.5f)); }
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

// High-Prec (12..22 тактов) | Cycles: 13 | Mean: 3.2850150479061994e-06 abs | Max: 3.0100345611572266e-05 abs | Domain: x in [-8, 8]
inline float fast_sigmoid_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -1.44268823f; // 0xbfb8aa02
    const float c1 = 0.693147421f; // 0x3f31721c
    const float c2 = 0.166648656f; // 0x3e2aa5f2
    const float c3 = 0.503951669f; // 0x3f0102fa
    const float c4 = 0.999999046f; // 0x3f7ffff0
    r1 = x * c0;
    r1 = std::nearbyint(r1);
    r2 = r1 * c1 + x;
    r2 = r3 - r2;
    r3 = r2 * c2 + c3;
    r3 = r2 * r3 + c4;
    r3 = r2 * r3 + c4;
    r1 = std::ldexp(r3, static_cast<int>(r1));
    r1 = c4 + r1;
    { const float _d = std::fabs(r1) < 1.0e-30f ? std::copysign(1.0e-30f, r1) : r1; r0 = 1.0f / _d; }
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
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-1.44268823f);
    const __m256 c1 = _mm256_set1_ps(0.693147421f);
    const __m256 c2 = _mm256_set1_ps(0.166648656f);
    const __m256 c3 = _mm256_set1_ps(0.503951669f);
    const __m256 c4 = _mm256_set1_ps(0.999999046f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, c0);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm256_fmadd_ps(r1, c1, x);
    r2 = _mm256_sub_ps(r3, r2);
    r3 = _mm256_fmadd_ps(r2, c2, c3);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r1 = _mm256_mul_ps(r3, _mm256_castsi256_ps(_scale_bits)); }
    r1 = _mm256_add_ps(c4, r1);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r1, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r1); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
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
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-1.44268823f);
    const __m512 c1 = _mm512_set1_ps(0.693147421f);
    const __m512 c2 = _mm512_set1_ps(0.166648656f);
    const __m512 c3 = _mm512_set1_ps(0.503951669f);
    const __m512 c4 = _mm512_set1_ps(0.999999046f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, c0);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm512_fmadd_ps(r1, c1, x);
    r2 = _mm512_sub_ps(r3, r2);
    r3 = _mm512_fmadd_ps(r2, c2, c3);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r1 = _mm512_mul_ps(r3, _mm512_castsi512_ps(_scale_bits)); }
    r1 = _mm512_add_ps(c4, r1);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r1, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r1); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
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
