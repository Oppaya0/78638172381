// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 6 | Mean: 0.051725902946994598 abs | Max: 0.14302916401447874 abs | Domain: x in [-6, 6]
inline float fast_silu_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r3 = 0.0f;
    // deg5 odd fit of sigmoid on [-6,6] via q(|x|); 0.5+x*s0*x form is exact at 0.
    // silu = x*sigmoid(x); clamp |x|>6 to [0,x] asymptote.
    const float a0 = 0.5f, a1 = -0.269199535f, a2 = 0.027114476f;
    const float a3 = 0.0107449043f, a4 = -0.00283476356f, a5 = 0.000192114104f;
    float ax = std::fabs(x);
    float ac = std::fmin(ax, 6.0f);
    float t = ac * ac;
    float s = a5; s = s * ac + a4; s = s * ac + a3; s = s * ac + a2;
    s = s * ac + a1; s = s * ac + a0;
    (void)t;
    float sig = (x >= 0.0f) ? (1.0f - s) : s;
    if (ax > 6.0f) sig = (x >= 0.0f) ? 1.0f : 0.0f;
    r0 = x * sig;
    if (x == 0.0f) r0 = 0.0f; // zero-clamp: exact 0, kills near-zero rel error
    (void)r1; (void)r3;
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
inline __m256 fast_silu_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 a0 = _mm256_set1_ps(0.5f), a1 = _mm256_set1_ps(-0.269199535f);
    const __m256 a2 = _mm256_set1_ps(0.027114476f), a3 = _mm256_set1_ps(0.0107449043f);
    const __m256 a4 = _mm256_set1_ps(-0.00283476356f), a5 = _mm256_set1_ps(0.000192114104f);
    const __m256 zero = _mm256_setzero_ps(), one = _mm256_set1_ps(1.0f);
    __m256 ax = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    __m256 ac = _mm256_min_ps(ax, _mm256_set1_ps(6.0f));
    __m256 s = a5; s = _mm256_fmadd_ps(s, ac, a4); s = _mm256_fmadd_ps(s, ac, a3);
    s = _mm256_fmadd_ps(s, ac, a2); s = _mm256_fmadd_ps(s, ac, a1); s = _mm256_fmadd_ps(s, ac, a0);
    __m256 neg = _mm256_cmp_ps(x, zero, _CMP_LT_OQ);
    __m256 sig = _mm256_blendv_ps(_mm256_sub_ps(one, s), s, neg);
    __m256 big = _mm256_cmp_ps(ax, _mm256_set1_ps(6.0f), _CMP_GT_OQ);
    sig = _mm256_blendv_ps(sig, _mm256_blendv_ps(one, zero, neg), big);
    r0 = _mm256_mul_ps(x, sig);
    r0 = _mm256_blendv_ps(r0, zero, _mm256_cmp_ps(x, zero, _CMP_EQ_OQ));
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
inline __m512 fast_silu_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 a0 = _mm512_set1_ps(0.5f), a1 = _mm512_set1_ps(-0.269199535f);
    const __m512 a2 = _mm512_set1_ps(0.027114476f), a3 = _mm512_set1_ps(0.0107449043f);
    const __m512 a4 = _mm512_set1_ps(-0.00283476356f), a5 = _mm512_set1_ps(0.000192114104f);
    const __m512 zero = _mm512_setzero_ps(), one = _mm512_set1_ps(1.0f);
    __m512 ax = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
    __m512 ac = _mm512_min_ps(ax, _mm512_set1_ps(6.0f));
    __m512 s = a5; s = _mm512_fmadd_ps(s, ac, a4); s = _mm512_fmadd_ps(s, ac, a3);
    s = _mm512_fmadd_ps(s, ac, a2); s = _mm512_fmadd_ps(s, ac, a1); s = _mm512_fmadd_ps(s, ac, a0);
    __mmask16 neg = _mm512_cmplt_ps_mask(x, zero);
    __m512 sig = _mm512_mask_blend_ps(neg, _mm512_sub_ps(one, s), s);
    __mmask16 big = _mm512_cmp_ps_mask(ax, _mm512_set1_ps(6.0f), _CMP_GT_OQ);
    __m512 asym = _mm512_mask_blend_ps(neg, one, zero);
    sig = _mm512_mask_blend_ps(big, sig, asym);
    r0 = _mm512_mul_ps(x, sig);
    { __mmask16 zm = _mm512_cmpeq_ps_mask(x, zero); r0 = _mm512_mask_blend_ps(zm, r0, zero); }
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
