// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5.5 | Mean Err: 49.237969999999997% | Max Err: 97.797389999999993%
inline float fast_exp_tier1_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = -0.0765242949f; // 0xbd9cb8c5

    const float c1 = 0.040959239f; // 0x3d27c4e0

    const float c3 = -1.53775465f; // 0xbfc4d525

    int32_t ia, ib, ir;

    r1 = x * c0 + c3;

    ir = static_cast<int32_t>(r1); std::memcpy(&r3, &ir, 4);

    r0 = r3 * c1;

    r0 = r1 * r0 + r0;

    // Clamp exponent-all-ones return values to signed max finite.
    {
        std::uint32_t _result_bits; std::memcpy(&_result_bits, &r0, sizeof(r0));
        std::uint32_t _bits = _result_bits;
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_exp_tier1_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-0.0765242949f);

    const __m256 c1 = _mm256_set1_ps(0.040959239f);

    const __m256 c3 = _mm256_set1_ps(-1.53775465f);

    r1 = _mm256_fmadd_ps(x, c0, c3);

    r3 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));

    r0 = _mm256_mul_ps(r3, c1);

    r0 = _mm256_fmadd_ps(r1, r0, r0);

    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm256_castps_si256(r0);
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_exp_tier1_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-0.0765242949f);

    const __m512 c1 = _mm512_set1_ps(0.040959239f);

    const __m512 c3 = _mm512_set1_ps(-1.53775465f);

    r1 = _mm512_fmadd_ps(x, c0, c3);

    r3 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));

    r0 = _mm512_mul_ps(r3, c1);

    r0 = _mm512_fmadd_ps(r1, r0, r0);

    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm512_castps_si512(r0);
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
    return r0;
}
#endif

// Balanced (6..12 тактов) | Cycles: 11.5 | Mean Err: 0.00018637029536939021% | Max Err: 0.0010281936601073249%
inline float fast_exp_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.00000012f; // 0x3f800001
    const float c1 = 0.499960721f; // 0x3efffada
    const float c2 = 0.167474329f; // 0x3e2b7e64
    const float c3 = 0.0420929156f; // 0x3d2c699f
    const float c4 = 0.693147182f; // 0x3f317218
    const float c5 = 1.44335341f; // 0x3fb8bfce
    r1 = x * c5;
    r1 = std::nearbyint(r1);
    r3 = r1 * c4;
    r2 = x - r3;
    r3 = r2 * c3 + c2;
    r3 = r2 * r3 + c1;
    r3 = r2 * r3 + c0;
    r0 = r2 * r3 + c0;
    r0 = std::ldexp(r0, static_cast<int>(r1));
    // Clamp exponent-all-ones return values to signed max finite.
    {
        std::uint32_t _result_bits; std::memcpy(&_result_bits, &r0, sizeof(r0));
        std::uint32_t _bits = _result_bits;
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_exp_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.00000012f);
    const __m256 c1 = _mm256_set1_ps(0.499960721f);
    const __m256 c2 = _mm256_set1_ps(0.167474329f);
    const __m256 c3 = _mm256_set1_ps(0.0420929156f);
    const __m256 c4 = _mm256_set1_ps(0.693147182f);
    const __m256 c5 = _mm256_set1_ps(1.44335341f);
    r1 = _mm256_mul_ps(x, c5);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm256_mul_ps(r1, c4);
    r2 = _mm256_sub_ps(x, r3);
    r3 = _mm256_fmadd_ps(r2, c3, c2);
    r3 = _mm256_fmadd_ps(r2, r3, c1);
    r3 = _mm256_fmadd_ps(r2, r3, c0);
    r0 = _mm256_fmadd_ps(r2, r3, c0);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r0 = _mm256_mul_ps(r0, _mm256_castsi256_ps(_scale_bits)); }
    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm256_castps_si256(r0);
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_exp_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.00000012f);
    const __m512 c1 = _mm512_set1_ps(0.499960721f);
    const __m512 c2 = _mm512_set1_ps(0.167474329f);
    const __m512 c3 = _mm512_set1_ps(0.0420929156f);
    const __m512 c4 = _mm512_set1_ps(0.693147182f);
    const __m512 c5 = _mm512_set1_ps(1.44335341f);
    r1 = _mm512_mul_ps(x, c5);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm512_mul_ps(r1, c4);
    r2 = _mm512_sub_ps(x, r3);
    r3 = _mm512_fmadd_ps(r2, c3, c2);
    r3 = _mm512_fmadd_ps(r2, r3, c1);
    r3 = _mm512_fmadd_ps(r2, r3, c0);
    r0 = _mm512_fmadd_ps(r2, r3, c0);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r0 = _mm512_mul_ps(r0, _mm512_castsi512_ps(_scale_bits)); }
    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm512_castps_si512(r0);
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
    return r0;
}
#endif

// High-Prec (12..20 тактов) | Cycles: 12.5 | Mean Err: 2.8774999999999999% | Max Err: 14.167249999999999%
inline float fast_exp_tier3_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = 5.18911219f; // 0x40a60d35

    const float c1 = 354375712.0f; // 0x4da8fac1

    const float c2 = 0.566955149f; // 0x3f1123f9

    const float c3 = -1.12966272e+09f; // 0xce86aa92

    const float c4 = 6.84370898e-05f; // 0x388f85e2

    const float c5 = 1.38352794e+09f; // 0x4ea4edec

    r0 = x * c2 + c0;

    r3 = r0 * c5 + c1;

    r0 = c4 * r0 + r1;

    r2 = r3 * r0;

    r1 = r2 * c4 + c0;

    r0 = r0 * r1 + c4;

    r1 = r2 * c4;

    r1 = r1 * r0 + c2;

    r0 = r1 * r0 + c4;

    // Clamp exponent-all-ones return values to signed max finite.
    {
        std::uint32_t _result_bits; std::memcpy(&_result_bits, &r0, sizeof(r0));
        std::uint32_t _bits = _result_bits;
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_exp_tier3_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(5.18911219f);

    const __m256 c1 = _mm256_set1_ps(354375712.0f);

    const __m256 c2 = _mm256_set1_ps(0.566955149f);

    const __m256 c3 = _mm256_set1_ps(-1.12966272e+09f);

    const __m256 c4 = _mm256_set1_ps(6.84370898e-05f);

    const __m256 c5 = _mm256_set1_ps(1.38352794e+09f);

    r0 = _mm256_fmadd_ps(x, c2, c0);

    r3 = _mm256_fmadd_ps(r0, c5, c1);

    r0 = _mm256_fmadd_ps(c4, r0, r1);

    r2 = _mm256_mul_ps(r3, r0);

    r1 = _mm256_fmadd_ps(r2, c4, c0);

    r0 = _mm256_fmadd_ps(r0, r1, c4);

    r1 = _mm256_mul_ps(r2, c4);

    r1 = _mm256_fmadd_ps(r1, r0, c2);

    r0 = _mm256_fmadd_ps(r1, r0, c4);

    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm256_castps_si256(r0);
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_exp_tier3_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(5.18911219f);

    const __m512 c1 = _mm512_set1_ps(354375712.0f);

    const __m512 c2 = _mm512_set1_ps(0.566955149f);

    const __m512 c3 = _mm512_set1_ps(-1.12966272e+09f);

    const __m512 c4 = _mm512_set1_ps(6.84370898e-05f);

    const __m512 c5 = _mm512_set1_ps(1.38352794e+09f);

    r0 = _mm512_fmadd_ps(x, c2, c0);

    r3 = _mm512_fmadd_ps(r0, c5, c1);

    r0 = _mm512_fmadd_ps(c4, r0, r1);

    r2 = _mm512_mul_ps(r3, r0);

    r1 = _mm512_fmadd_ps(r2, c4, c0);

    r0 = _mm512_fmadd_ps(r0, r1, c4);

    r1 = _mm512_mul_ps(r2, c4);

    r1 = _mm512_fmadd_ps(r1, r0, c2);

    r0 = _mm512_fmadd_ps(r1, r0, c4);

    // Clamp exponent-all-ones return values to signed max finite.
    {
        auto _bits = _mm512_castps_si512(r0);
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
    return r0;
}
#endif
