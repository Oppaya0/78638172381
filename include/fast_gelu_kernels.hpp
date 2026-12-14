// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5.5 | Mean Err: 0.029474383859941677% | Max Err: 0.089600827544927597% | Domain: x in [-4, 4]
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

// Balanced (6..12 тактов) | Cycles: 11.5 | Mean Err: 0.0083617169798941935% | Max Err: 0.022195219993591309% | Domain: x in [-4, 4]
inline float fast_gelu_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -2.51700163f; // 0xc021168e
    const float c1 = -1.19189751f; // 0xbf989019
    const float c2 = -2.99381328f; // 0xc03f9aa3
    const float c5 = 0.997752786f; // 0x3f7f6cba
    r1 = x * c0;
    r1 = std::nearbyint(r1);
    r2 = x * c2;
    r2 = r1 * c1 + r2;
    r3 = std::fabs(r2);
    r3 = r2 * r3 + c5;
    r2 = std::ldexp(r3, static_cast<int>(r1));
    r2 = c5 + r2;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r0 = 1.0f / _d; }
    r0 = x * r0;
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
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-2.51700163f);
    const __m256 c1 = _mm256_set1_ps(-1.19189751f);
    const __m256 c2 = _mm256_set1_ps(-2.99381328f);
    const __m256 c5 = _mm256_set1_ps(0.997752786f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, c0);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm256_mul_ps(x, c2);
    r2 = _mm256_fmadd_ps(r1, c1, r2);
    r3 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2);
    r3 = _mm256_fmadd_ps(r2, r3, c5);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r2 = _mm256_mul_ps(r3, _mm256_castsi256_ps(_scale_bits)); }
    r2 = _mm256_add_ps(c5, r2);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r0 = _mm256_mul_ps(x, r0);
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
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-2.51700163f);
    const __m512 c1 = _mm512_set1_ps(-1.19189751f);
    const __m512 c2 = _mm512_set1_ps(-2.99381328f);
    const __m512 c5 = _mm512_set1_ps(0.997752786f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, c0);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm512_mul_ps(x, c2);
    r2 = _mm512_fmadd_ps(r1, c1, r2);
    r3 = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2);
    r3 = _mm512_fmadd_ps(r2, r3, c5);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r2 = _mm512_mul_ps(r3, _mm512_castsi512_ps(_scale_bits)); }
    r2 = _mm512_add_ps(c5, r2);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r0 = _mm512_mul_ps(x, r0);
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

// High-Prec (12..22 тактов) | Cycles: 13 | Mean Err: 0.0040021285913606494% | Max Err: 0.010490342974662781% | Domain: x in [-4, 4]
inline float fast_gelu_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -1.47027779f; // 0xbfbc3210
    const float c1 = -0.559533775f; // 0xbf0f3d9b
    const float c2 = -1.37462175f; // 0xbfaff39b
    const float c3 = 0.272759229f; // 0x3e8ba719
    const float c4 = 0.5f; // 0x3f000000
    const float c5 = 0.996060073f; // 0x3f7efdcb
    r1 = x * c0;
    r1 = std::nearbyint(r1);
    r2 = x * c2;
    r2 = r1 * c1 + r2;
    r3 = std::fmax(r1, c3);
    r3 = r2 * r3 + c5;
    r3 = r2 * r3 + c5;
    r2 = (r1 >= -1000.0f && r1 <= 1000.0f) ? std::ldexp(r3, static_cast<int>(r1)) : std::nan("");
    r2 = c5 + r2;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r0 = 1.0f / _d; }
    r0 = x * r0;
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
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-1.47027779f);
    const __m256 c1 = _mm256_set1_ps(-0.559533775f);
    const __m256 c2 = _mm256_set1_ps(-1.37462175f);
    const __m256 c3 = _mm256_set1_ps(0.272759229f);
    const __m256 c4 = _mm256_set1_ps(0.5f);
    const __m256 c5 = _mm256_set1_ps(0.996060073f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, c0);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm256_mul_ps(x, c2);
    r2 = _mm256_fmadd_ps(r1, c1, r2);
    r3 = _mm256_max_ps(r1, c3);
    r3 = _mm256_fmadd_ps(r2, r3, c5);
    r3 = _mm256_fmadd_ps(r2, r3, c5);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); auto _bad = _mm256_cmp_ps(r1, _mm256_set1_ps(-1000.0f), _CMP_LT_OQ); _bad = _mm256_or_ps(_bad, _mm256_cmp_ps(r1, _mm256_set1_ps(1000.0f), _CMP_GT_OQ)); _bad = _mm256_or_ps(_bad, _mm256_cmp_ps(r1, r1, _CMP_UNORD_Q)); r2 = _mm256_blendv_ps(_mm256_mul_ps(r3, _mm256_castsi256_ps(_scale_bits)), _mm256_set1_ps(std::nan("")), _bad); }
    r2 = _mm256_add_ps(c5, r2);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r0 = _mm256_mul_ps(x, r0);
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
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-1.47027779f);
    const __m512 c1 = _mm512_set1_ps(-0.559533775f);
    const __m512 c2 = _mm512_set1_ps(-1.37462175f);
    const __m512 c3 = _mm512_set1_ps(0.272759229f);
    const __m512 c4 = _mm512_set1_ps(0.5f);
    const __m512 c5 = _mm512_set1_ps(0.996060073f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, c0);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm512_mul_ps(x, c2);
    r2 = _mm512_fmadd_ps(r1, c1, r2);
    r3 = _mm512_max_ps(r1, c3);
    r3 = _mm512_fmadd_ps(r2, r3, c5);
    r3 = _mm512_fmadd_ps(r2, r3, c5);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); auto _bad = _mm512_cmp_ps_mask(r1, _mm512_set1_ps(-1000.0f), _CMP_LT_OQ) | _mm512_cmp_ps_mask(r1, _mm512_set1_ps(1000.0f), _CMP_GT_OQ) | _mm512_cmp_ps_mask(r1, r1, _CMP_UNORD_Q); r2 = _mm512_mask_blend_ps(_bad, _mm512_mul_ps(r3, _mm512_castsi512_ps(_scale_bits)), _mm512_set1_ps(std::nan(""))); }
    r2 = _mm512_add_ps(c5, r2);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r0 = _mm512_mul_ps(x, r0);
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
