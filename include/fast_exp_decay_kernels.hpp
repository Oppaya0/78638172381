// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Balanced (6..12 тактов) | Cycles: 12 | Mean: 9.7514673616004633e-08 abs | Max: 4.7087669372558594e-06 abs | Domain: x in [0, 20]
inline float fast_exp_decay_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -1.44192171f; // 0xbfb890e4
    const float c1 = 0.693147302f; // 0x3f31721a
    const float c2 = 0.167512581f; // 0x3e2b886b
    const float c3 = 0.500117064f; // 0x3f0007ac
    const float c4 = 0.999999642f; // 0x3f7ffffa
    const float c5 = 0.0406918935f; // 0x3d26ac8b
    r1 = x * c0;
    r1 = std::nearbyint(r1);
    r2 = r1 * c1 + x;
    r2 = r5 - r2;
    r3 = r2 * c5 + c2;
    r3 = r2 * r3 + c3;
    r3 = r2 * r3 + c4;
    r3 = r2 * r3 + c4;
    r0 = std::ldexp(r3, static_cast<int>(r1));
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
    const __m256 c0 = _mm256_set1_ps(-1.44192171f);
    const __m256 c1 = _mm256_set1_ps(0.693147302f);
    const __m256 c2 = _mm256_set1_ps(0.167512581f);
    const __m256 c3 = _mm256_set1_ps(0.500117064f);
    const __m256 c4 = _mm256_set1_ps(0.999999642f);
    const __m256 c5 = _mm256_set1_ps(0.0406918935f);
    r1 = _mm256_mul_ps(x, c0);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm256_fmadd_ps(r1, c1, x);
    r2 = _mm256_sub_ps(r5, r2);
    r3 = _mm256_fmadd_ps(r2, c5, c2);
    r3 = _mm256_fmadd_ps(r2, r3, c3);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r0 = _mm256_mul_ps(r3, _mm256_castsi256_ps(_scale_bits)); }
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
    const __m512 c0 = _mm512_set1_ps(-1.44192171f);
    const __m512 c1 = _mm512_set1_ps(0.693147302f);
    const __m512 c2 = _mm512_set1_ps(0.167512581f);
    const __m512 c3 = _mm512_set1_ps(0.500117064f);
    const __m512 c4 = _mm512_set1_ps(0.999999642f);
    const __m512 c5 = _mm512_set1_ps(0.0406918935f);
    r1 = _mm512_mul_ps(x, c0);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm512_fmadd_ps(r1, c1, x);
    r2 = _mm512_sub_ps(r5, r2);
    r3 = _mm512_fmadd_ps(r2, c5, c2);
    r3 = _mm512_fmadd_ps(r2, r3, c3);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r0 = _mm512_mul_ps(r3, _mm512_castsi512_ps(_scale_bits)); }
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

// High-Prec (12..22 тактов) | Cycles: 15 | Mean: 1.2463451733346596e-07 abs | Max: 4.76837158203125e-06 abs | Domain: x in [0, 20]
inline float fast_exp_decay_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -1.43191218f; // 0xbfb748e6
    const float c1 = 0.693147838f; // 0x3f317223
    const float c2 = 0.167494223f; // 0x3e2b839b
    const float c3 = 0.50011313f; // 0x3f00076a
    const float c4 = 1.0f; // 0x3f800000
    const float c5 = 0.0406041332f; // 0x3d265085
    r1 = x * c0;
    r1 = std::nearbyint(r1);
    r2 = r1 * c1 + x;
    r2 = r5 - r2;
    r3 = r2 * c5 + c2;
    r3 = r2 * r3 + c3;
    r3 = r2 * r3 + c4;
    r3 = r2 * r3 + c4;
    r0 = std::ldexp(r3, static_cast<int>(r1));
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
inline __m256 fast_exp_decay_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-1.43191218f);
    const __m256 c1 = _mm256_set1_ps(0.693147838f);
    const __m256 c2 = _mm256_set1_ps(0.167494223f);
    const __m256 c3 = _mm256_set1_ps(0.50011313f);
    const __m256 c4 = _mm256_set1_ps(1.0f);
    const __m256 c5 = _mm256_set1_ps(0.0406041332f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, c0);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm256_fmadd_ps(r1, c1, x);
    r2 = _mm256_sub_ps(r5, r2);
    r3 = _mm256_fmadd_ps(r2, c5, c2);
    r3 = _mm256_fmadd_ps(r2, r3, c3);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    r3 = _mm256_fmadd_ps(r2, r3, c4);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r0 = _mm256_mul_ps(r3, _mm256_castsi256_ps(_scale_bits)); }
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
inline __m512 fast_exp_decay_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-1.43191218f);
    const __m512 c1 = _mm512_set1_ps(0.693147838f);
    const __m512 c2 = _mm512_set1_ps(0.167494223f);
    const __m512 c3 = _mm512_set1_ps(0.50011313f);
    const __m512 c4 = _mm512_set1_ps(1.0f);
    const __m512 c5 = _mm512_set1_ps(0.0406041332f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, c0);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r2 = _mm512_fmadd_ps(r1, c1, x);
    r2 = _mm512_sub_ps(r5, r2);
    r3 = _mm512_fmadd_ps(r2, c5, c2);
    r3 = _mm512_fmadd_ps(r2, r3, c3);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    r3 = _mm512_fmadd_ps(r2, r3, c4);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r0 = _mm512_mul_ps(r3, _mm512_castsi512_ps(_scale_bits)); }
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
