// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Balanced (6..12 тактов) | Cycles: 12 | Mean: 1.1116114944894151e-07 abs | Max: 4.3511390686035156e-06 abs | Domain: x in [0, 20]
inline float fast_exp_decay_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -1.44258904f; // 0xbfb8a6c2
    const float c1 = 0.693147123f; // 0x3f317217
    const float c2 = 0.167531237f; // 0x3e2b8d4f
    const float c3 = 0.500060618f; // 0x3f0003f9
    const float c4 = 0.999999821f; // 0x3f7ffffd
    const float c5 = 0.0412310027f; // 0x3d28e1d7
    r1 = x * c0;
    r1 = std::nearbyint(r1);
    r2 = r1 * c1 + x;
    r2 = r5 - r2;
    r3 = r2 * c5 + c2;
    r3 = r2 * r3 + c3;
    r3 = r2 * r3 + c4;
    r3 = r2 * r3 + c4;
    r0 = (r1 >= -1000.0f && r1 <= 1000.0f) ? std::ldexp(r3, static_cast<int>(r1)) : std::nan("");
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
inline __m256 fast_exp_decay_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-1.44258904f);
    const __m256 c1 = _mm256_set1_ps(0.693147123f);
    const __m256 c2 = _mm256_set1_ps(0.167531237f);
    const __m256 c3 = _mm256_set1_ps(0.500060618f);
    const __m256 c4 = _mm256_set1_ps(0.999999821f);
    const __m256 c5 = _mm256_set1_ps(0.0412310027f);
    r1 = _mm256_mul_ps(x, c0);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm256_fmadd_ps(r1, c1, x);
    r2 = _mm256_sub_ps(r5, r2);
    r3 = _mm256_fmadd_ps(r2, c5, c2);
    r3 = _mm256_fmadd_ps(r2, r3, c3);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); auto _bad = _mm256_cmp_ps(r1, _mm256_set1_ps(-1000.0f), _CMP_LT_OQ); _bad = _mm256_or_ps(_bad, _mm256_cmp_ps(r1, _mm256_set1_ps(1000.0f), _CMP_GT_OQ)); _bad = _mm256_or_ps(_bad, _mm256_cmp_ps(r1, r1, _CMP_UNORD_Q)); r0 = _mm256_blendv_ps(_mm256_mul_ps(r3, _mm256_castsi256_ps(_scale_bits)), _mm256_set1_ps(std::nan("")), _bad); }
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
inline __m512 fast_exp_decay_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-1.44258904f);
    const __m512 c1 = _mm512_set1_ps(0.693147123f);
    const __m512 c2 = _mm512_set1_ps(0.167531237f);
    const __m512 c3 = _mm512_set1_ps(0.500060618f);
    const __m512 c4 = _mm512_set1_ps(0.999999821f);
    const __m512 c5 = _mm512_set1_ps(0.0412310027f);
    r1 = _mm512_mul_ps(x, c0);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm512_fmadd_ps(r1, c1, x);
    r2 = _mm512_sub_ps(r5, r2);
    r3 = _mm512_fmadd_ps(r2, c5, c2);
    r3 = _mm512_fmadd_ps(r2, r3, c3);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); auto _bad = _mm512_cmp_ps_mask(r1, _mm512_set1_ps(-1000.0f), _CMP_LT_OQ) | _mm512_cmp_ps_mask(r1, _mm512_set1_ps(1000.0f), _CMP_GT_OQ) | _mm512_cmp_ps_mask(r1, r1, _CMP_UNORD_Q); r0 = _mm512_mask_blend_ps(_bad, _mm512_mul_ps(r3, _mm512_castsi512_ps(_scale_bits)), _mm512_set1_ps(std::nan(""))); }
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

// High-Prec (12..22 тактов) | Cycles: 13 | Mean: 1.1745645024053019e-07 abs | Max: 4.4703483581542969e-06 abs | Domain: x in [0, 20]
inline float fast_exp_decay_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -1.44232297f; // 0xbfb89e0a
    const float c1 = 0.693146706f; // 0x3f317210
    const float c2 = 0.167533278f; // 0x3e2b8dd8
    const float c3 = 0.500056565f; // 0x3f0003b5
    const float c4 = 0.999999821f; // 0x3f7ffffd
    const float c5 = 0.0412798561f; // 0x3d291511
    r1 = x * c0;
    r1 = std::nearbyint(r1);
    r2 = r1 * c1 + x;
    r2 = r5 - r2;
    r3 = r2 * c5 + c2;
    r3 = r2 * r3 + c3;
    r3 = r2 * r3 + c4;
    r3 = r2 * r3 + c4;
    r0 = (r1 >= -1000.0f && r1 <= 1000.0f) ? std::ldexp(r3, static_cast<int>(r1)) : std::nan("");
    r0 = (x < 0.0f) ? r0 : r0;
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
inline __m256 fast_exp_decay_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-1.44232297f);
    const __m256 c1 = _mm256_set1_ps(0.693146706f);
    const __m256 c2 = _mm256_set1_ps(0.167533278f);
    const __m256 c3 = _mm256_set1_ps(0.500056565f);
    const __m256 c4 = _mm256_set1_ps(0.999999821f);
    const __m256 c5 = _mm256_set1_ps(0.0412798561f);
    r1 = _mm256_mul_ps(x, c0);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm256_fmadd_ps(r1, c1, x);
    r2 = _mm256_sub_ps(r5, r2);
    r3 = _mm256_fmadd_ps(r2, c5, c2);
    r3 = _mm256_fmadd_ps(r2, r3, c3);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); auto _bad = _mm256_cmp_ps(r1, _mm256_set1_ps(-1000.0f), _CMP_LT_OQ); _bad = _mm256_or_ps(_bad, _mm256_cmp_ps(r1, _mm256_set1_ps(1000.0f), _CMP_GT_OQ)); _bad = _mm256_or_ps(_bad, _mm256_cmp_ps(r1, r1, _CMP_UNORD_Q)); r0 = _mm256_blendv_ps(_mm256_mul_ps(r3, _mm256_castsi256_ps(_scale_bits)), _mm256_set1_ps(std::nan("")), _bad); }
    r0 = _mm256_blendv_ps(r0, r0, _mm256_cmp_ps(x, _mm256_setzero_ps(), _CMP_LT_OQ));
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
inline __m512 fast_exp_decay_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-1.44232297f);
    const __m512 c1 = _mm512_set1_ps(0.693146706f);
    const __m512 c2 = _mm512_set1_ps(0.167533278f);
    const __m512 c3 = _mm512_set1_ps(0.500056565f);
    const __m512 c4 = _mm512_set1_ps(0.999999821f);
    const __m512 c5 = _mm512_set1_ps(0.0412798561f);
    r1 = _mm512_mul_ps(x, c0);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm512_fmadd_ps(r1, c1, x);
    r2 = _mm512_sub_ps(r5, r2);
    r3 = _mm512_fmadd_ps(r2, c5, c2);
    r3 = _mm512_fmadd_ps(r2, r3, c3);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); auto _bad = _mm512_cmp_ps_mask(r1, _mm512_set1_ps(-1000.0f), _CMP_LT_OQ) | _mm512_cmp_ps_mask(r1, _mm512_set1_ps(1000.0f), _CMP_GT_OQ) | _mm512_cmp_ps_mask(r1, r1, _CMP_UNORD_Q); r0 = _mm512_mask_blend_ps(_bad, _mm512_mul_ps(r3, _mm512_castsi512_ps(_scale_bits)), _mm512_set1_ps(std::nan(""))); }
    r0 = _mm512_mask_blend_ps(_mm512_cmp_ps_mask(x, _mm512_setzero_ps(), _CMP_LT_OQ), r0, r0);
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
