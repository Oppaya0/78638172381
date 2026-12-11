// Remez-Polished Hall-of-Fame Kernels (1D) for fast_exp
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Balanced (6..12 тактов) | Cycles: 11.5 | Mean: 0.00018 % | Max: 0.00056 %
inline float fast_exp_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.999999881f; // 0x3f7ffffe
    const float c1 = 0.500054061f; // 0x3f00038b
    const float c2 = 0.167533442f; // 0x3e2b8de3
    const float c3 = 0.0412577614f; // 0x3d28fde6
    const float c4 = 0.693147182f; // 0x3f317218
    const float c5 = 1.44264233f; // 0x3fb8a881
    r1 = x * c5;
    r1 = std::nearbyint(r1);
    r3 = r1 * c4;
    r2 = x - r3;
    r3 = r2 * c3 + c2;
    r3 = r2 * r3 + c1;
    r3 = r2 * r3 + c0;
    r0 = r2 * r3 + c0;
    r0 = std::ldexp(r0, static_cast<int>(r1));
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
inline __m256 fast_exp_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.999999881f);
    const __m256 c1 = _mm256_set1_ps(0.500054061f);
    const __m256 c2 = _mm256_set1_ps(0.167533442f);
    const __m256 c3 = _mm256_set1_ps(0.0412577614f);
    const __m256 c4 = _mm256_set1_ps(0.693147182f);
    const __m256 c5 = _mm256_set1_ps(1.44264233f);
    r1 = _mm256_mul_ps(x, c5);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm256_mul_ps(r1, c4);
    r2 = _mm256_sub_ps(x, r3);
    r3 = _mm256_fmadd_ps(r2, c3, c2);
    r3 = _mm256_fmadd_ps(r2, r3, c1);
    r3 = _mm256_fmadd_ps(r2, r3, c0);
    r0 = _mm256_fmadd_ps(r2, r3, c0);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r0 = _mm256_mul_ps(r0, _mm256_castsi256_ps(_scale_bits)); }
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
inline __m512 fast_exp_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.999999881f);
    const __m512 c1 = _mm512_set1_ps(0.500054061f);
    const __m512 c2 = _mm512_set1_ps(0.167533442f);
    const __m512 c3 = _mm512_set1_ps(0.0412577614f);
    const __m512 c4 = _mm512_set1_ps(0.693147182f);
    const __m512 c5 = _mm512_set1_ps(1.44264233f);
    r1 = _mm512_mul_ps(x, c5);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm512_mul_ps(r1, c4);
    r2 = _mm512_sub_ps(x, r3);
    r3 = _mm512_fmadd_ps(r2, c3, c2);
    r3 = _mm512_fmadd_ps(r2, r3, c1);
    r3 = _mm512_fmadd_ps(r2, r3, c0);
    r0 = _mm512_fmadd_ps(r2, r3, c0);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r0 = _mm512_mul_ps(r0, _mm512_castsi512_ps(_scale_bits)); }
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

// High-Prec (12..22 тактов) | Cycles: 12.5 | Mean: 0.00020 % | Max: 0.00076 %
inline float fast_exp_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.999999344f; // 0x3f7ffff5
    const float c1 = 0.499997854f; // 0x3effffb8
    const float c2 = 0.167519554f; // 0x3e2b8a3f
    const float c3 = 0.0418226272f; // 0x3d2b4e34
    const float c4 = 0.693147302f; // 0x3f31721a
    const float c5 = 1.44447482f; // 0x3fb8e48d
    std::int32_t ia, ib, ir;
    r1 = x * c5;
    r1 = std::nearbyint(r1);
    r3 = r1 * c4;
    r2 = x - r3;
    r3 = r2 * c3 + c2;
    r3 = r2 * r3 + c1;
    r3 = r2 * r3 + c0;
    r0 = r2 * r3 + c0;
    r0 = std::ldexp(r0, static_cast<int>(r1));
    std::memcpy(&ia, &r0, 4); std::memcpy(&ib, &r0, 4); ir = ia & ib;
    {
        std::uint32_t _bits = static_cast<std::uint32_t>(ir);
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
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
inline __m256 fast_exp_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.999999344f);
    const __m256 c1 = _mm256_set1_ps(0.499997854f);
    const __m256 c2 = _mm256_set1_ps(0.167519554f);
    const __m256 c3 = _mm256_set1_ps(0.0418226272f);
    const __m256 c4 = _mm256_set1_ps(0.693147302f);
    const __m256 c5 = _mm256_set1_ps(1.44447482f);
    r1 = _mm256_mul_ps(x, c5);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm256_mul_ps(r1, c4);
    r2 = _mm256_sub_ps(x, r3);
    r3 = _mm256_fmadd_ps(r2, c3, c2);
    r3 = _mm256_fmadd_ps(r2, r3, c1);
    r3 = _mm256_fmadd_ps(r2, r3, c0);
    r0 = _mm256_fmadd_ps(r2, r3, c0);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r0 = _mm256_mul_ps(r0, _mm256_castsi256_ps(_scale_bits)); }
    {
        auto _bits = _mm256_and_si256(_mm256_castps_si256(r0), _mm256_castps_si256(r0));
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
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
inline __m512 fast_exp_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.999999344f);
    const __m512 c1 = _mm512_set1_ps(0.499997854f);
    const __m512 c2 = _mm512_set1_ps(0.167519554f);
    const __m512 c3 = _mm512_set1_ps(0.0418226272f);
    const __m512 c4 = _mm512_set1_ps(0.693147302f);
    const __m512 c5 = _mm512_set1_ps(1.44447482f);
    r1 = _mm512_mul_ps(x, c5);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm512_mul_ps(r1, c4);
    r2 = _mm512_sub_ps(x, r3);
    r3 = _mm512_fmadd_ps(r2, c3, c2);
    r3 = _mm512_fmadd_ps(r2, r3, c1);
    r3 = _mm512_fmadd_ps(r2, r3, c0);
    r0 = _mm512_fmadd_ps(r2, r3, c0);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r0 = _mm512_mul_ps(r0, _mm512_castsi512_ps(_scale_bits)); }
    {
        auto _bits = _mm512_and_si512(_mm512_castps_si512(r0), _mm512_castps_si512(r0));
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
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

