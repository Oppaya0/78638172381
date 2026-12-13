// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов)
inline float fast_silu_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.227330625f; // 0xbe68c95c
    const float c1 = -0.775217772f; // 0xbf4674ac
    const float c2 = 0.112014182f; // 0x3de567b1
    const float c3 = 0.0564029031f; // 0x3d6706bb
    const float c4 = 0.0810238868f; // 0x3da5efda
    const float c5 = 2.94215773e+22f; // 0x64c75e4d
    r2 = c3 * x + c4;
    r2 = c0 - r2;
    r3 = c1 * r2;
    r2 = std::fmin(r3, r2);
    r0 = x - c4;
    r0 = std::fmax(r2, r0);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_silu_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.227330625f);
    const __m256 c1 = _mm256_set1_ps(-0.775217772f);
    const __m256 c2 = _mm256_set1_ps(0.112014182f);
    const __m256 c3 = _mm256_set1_ps(0.0564029031f);
    const __m256 c4 = _mm256_set1_ps(0.0810238868f);
    const __m256 c5 = _mm256_set1_ps(2.94215773e+22f);
    r2 = _mm256_fmadd_ps(c3, x, c4);
    r2 = _mm256_sub_ps(c0, r2);
    r3 = _mm256_mul_ps(c1, r2);
    r2 = _mm256_min_ps(r3, r2);
    r0 = _mm256_sub_ps(x, c4);
    r0 = _mm256_max_ps(r2, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_silu_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.227330625f);
    const __m512 c1 = _mm512_set1_ps(-0.775217772f);
    const __m512 c2 = _mm512_set1_ps(0.112014182f);
    const __m512 c3 = _mm512_set1_ps(0.0564029031f);
    const __m512 c4 = _mm512_set1_ps(0.0810238868f);
    const __m512 c5 = _mm512_set1_ps(2.94215773e+22f);
    r2 = _mm512_fmadd_ps(c3, x, c4);
    r2 = _mm512_sub_ps(c0, r2);
    r3 = _mm512_mul_ps(c1, r2);
    r2 = _mm512_min_ps(r3, r2);
    r0 = _mm512_sub_ps(x, c4);
    r0 = _mm512_max_ps(r2, r0);
    return r0;
}
#endif

// Ultra-Fast (<= 6 тактов) [imported from fast_silu_kernels.hpp]
inline float fast_silu_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.227330625f; // 0xbe68c95c
    const float c1 = -0.775217772f; // 0xbf4674ac
    const float c2 = 0.112014182f; // 0x3de567b1
    const float c3 = 0.0564029031f; // 0x3d6706bb
    const float c4 = 0.0810238868f; // 0x3da5efda
    const float c5 = 2.94215773e+22f; // 0x64c75e4d
    r2 = c3 * x + c4;
    r2 = c0 - r2;
    r3 = c1 * r2;
    r2 = std::fmin(r3, r2);
    r0 = x - c4;
    r0 = std::fmax(r2, r0);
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
inline __m256 fast_silu_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.227330625f);
    const __m256 c1 = _mm256_set1_ps(-0.775217772f);
    const __m256 c2 = _mm256_set1_ps(0.112014182f);
    const __m256 c3 = _mm256_set1_ps(0.0564029031f);
    const __m256 c4 = _mm256_set1_ps(0.0810238868f);
    const __m256 c5 = _mm256_set1_ps(2.94215773e+22f);
    r2 = _mm256_fmadd_ps(c3, x, c4);
    r2 = _mm256_sub_ps(c0, r2);
    r3 = _mm256_mul_ps(c1, r2);
    r2 = _mm256_min_ps(r3, r2);
    r0 = _mm256_sub_ps(x, c4);
    r0 = _mm256_max_ps(r2, r0);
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
inline __m512 fast_silu_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.227330625f);
    const __m512 c1 = _mm512_set1_ps(-0.775217772f);
    const __m512 c2 = _mm512_set1_ps(0.112014182f);
    const __m512 c3 = _mm512_set1_ps(0.0564029031f);
    const __m512 c4 = _mm512_set1_ps(0.0810238868f);
    const __m512 c5 = _mm512_set1_ps(2.94215773e+22f);
    r2 = _mm512_fmadd_ps(c3, x, c4);
    r2 = _mm512_sub_ps(c0, r2);
    r3 = _mm512_mul_ps(c1, r2);
    r2 = _mm512_min_ps(r3, r2);
    r0 = _mm512_sub_ps(x, c4);
    r0 = _mm512_max_ps(r2, r0);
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

// Balanced (6..12 тактов)
inline float fast_silu_tier2_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = 4.1066184f; // 0x4083696b

    const float c1 = -80.989418f; // 0xc2a1fa95

    const float c3 = 2.72877192f; // 0x402ea433

    const float c4 = 0.000950333371f; // 0x3a791fcb

    const float c5 = 1.29534927e-09f; // 0x30b2080d

    r2 = r0 * x + r1;

    r1 = r2 * c3 + c1;

    r0 = r0 > 0.0f ? r0 : 0.0f;

    r3 = r3 * c5 + c1;

    r1 = r1 * r1 + c1;

    r1 = r3 * r1 + c5;

    r2 = r1 * c4 + r3;

    r2 = 1.0f / r2;

    r0 = r0 + r2;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_silu_tier2_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(4.1066184f);

    const __m256 c1 = _mm256_set1_ps(-80.989418f);

    const __m256 c3 = _mm256_set1_ps(2.72877192f);

    const __m256 c4 = _mm256_set1_ps(0.000950333371f);

    const __m256 c5 = _mm256_set1_ps(1.29534927e-09f);

    r2 = _mm256_fmadd_ps(r0, x, r1);

    r1 = _mm256_fmadd_ps(r2, c3, c1);

    r0 = _mm256_max_ps(r0, _mm256_setzero_ps());

    r3 = _mm256_fmadd_ps(r3, c5, c1);

    r1 = _mm256_fmadd_ps(r1, r1, c1);

    r1 = _mm256_fmadd_ps(r3, r1, c5);

    r2 = _mm256_fmadd_ps(r1, c4, r3);

    r2 = _mm256_rcp_ps(r2);

    r0 = _mm256_add_ps(r0, r2);

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_silu_tier2_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(4.1066184f);

    const __m512 c1 = _mm512_set1_ps(-80.989418f);

    const __m512 c3 = _mm512_set1_ps(2.72877192f);

    const __m512 c4 = _mm512_set1_ps(0.000950333371f);

    const __m512 c5 = _mm512_set1_ps(1.29534927e-09f);

    r2 = _mm512_fmadd_ps(r0, x, r1);

    r1 = _mm512_fmadd_ps(r2, c3, c1);

    r0 = _mm512_max_ps(r0, _mm512_setzero_ps());

    r3 = _mm512_fmadd_ps(r3, c5, c1);

    r1 = _mm512_fmadd_ps(r1, r1, c1);

    r1 = _mm512_fmadd_ps(r3, r1, c5);

    r2 = _mm512_fmadd_ps(r1, c4, r3);

    r2 = _mm512_rcp14_ps(r2);

    r0 = _mm512_add_ps(r0, r2);

    return r0;
}
#endif

// Balanced (6..12 тактов) [imported from fast_silu_kernels.hpp]
inline float fast_silu_tier2_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = 4.1066184f; // 0x4083696b

    const float c1 = -80.989418f; // 0xc2a1fa95

    const float c3 = 2.72877192f; // 0x402ea433

    const float c4 = 0.000950333371f; // 0x3a791fcb

    const float c5 = 1.29534927e-09f; // 0x30b2080d

    r2 = r0 * x + r1;

    r1 = r2 * c3 + c1;

    r0 = r0 > 0.0f ? r0 : 0.0f;

    r3 = r3 * c5 + c1;

    r1 = r1 * r1 + c1;

    r1 = r3 * r1 + c5;

    r2 = r1 * c4 + r3;

    r2 = 1.0f / r2;

    r0 = r0 + r2;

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
inline __m256 fast_silu_tier2_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(4.1066184f);

    const __m256 c1 = _mm256_set1_ps(-80.989418f);

    const __m256 c3 = _mm256_set1_ps(2.72877192f);

    const __m256 c4 = _mm256_set1_ps(0.000950333371f);

    const __m256 c5 = _mm256_set1_ps(1.29534927e-09f);

    r2 = _mm256_fmadd_ps(r0, x, r1);

    r1 = _mm256_fmadd_ps(r2, c3, c1);

    r0 = _mm256_max_ps(r0, _mm256_setzero_ps());

    r3 = _mm256_fmadd_ps(r3, c5, c1);

    r1 = _mm256_fmadd_ps(r1, r1, c1);

    r1 = _mm256_fmadd_ps(r3, r1, c5);

    r2 = _mm256_fmadd_ps(r1, c4, r3);

    r2 = _mm256_rcp_ps(r2);

    r0 = _mm256_add_ps(r0, r2);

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
inline __m512 fast_silu_tier2_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(4.1066184f);

    const __m512 c1 = _mm512_set1_ps(-80.989418f);

    const __m512 c3 = _mm512_set1_ps(2.72877192f);

    const __m512 c4 = _mm512_set1_ps(0.000950333371f);

    const __m512 c5 = _mm512_set1_ps(1.29534927e-09f);

    r2 = _mm512_fmadd_ps(r0, x, r1);

    r1 = _mm512_fmadd_ps(r2, c3, c1);

    r0 = _mm512_max_ps(r0, _mm512_setzero_ps());

    r3 = _mm512_fmadd_ps(r3, c5, c1);

    r1 = _mm512_fmadd_ps(r1, r1, c1);

    r1 = _mm512_fmadd_ps(r3, r1, c5);

    r2 = _mm512_fmadd_ps(r1, c4, r3);

    r2 = _mm512_rcp14_ps(r2);

    r0 = _mm512_add_ps(r0, r2);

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

// High-Prec (12..20 тактов)
inline float fast_silu_tier3_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = -15.7283249f; // 0xc17ba738

    const float c1 = -66.3044739f; // 0xc2849be4

    const float c2 = -8.52900887f; // 0xc10876d2

    const float c3 = 14.9851818f; // 0x416fc34e

    const float c4 = 0.000950333371f; // 0x3a791fcb

    r0 = x * x + r3;

    r1 = r0 * c3 + c1;

    r0 = x > 0.0f ? x : 0.0f;

    r3 = r0 * c2 + c3;

    r3 = r3 * c0 + c1;

    r1 = r1 * r1 + x;

    r2 = c1 * x + c1;

    r1 = c1 * r1 + r2;

    r2 = r1 * c4 + r3;

    r2 = 1.0f / r2;

    r0 = r0 + r2;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_silu_tier3_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-15.7283249f);

    const __m256 c1 = _mm256_set1_ps(-66.3044739f);

    const __m256 c2 = _mm256_set1_ps(-8.52900887f);

    const __m256 c3 = _mm256_set1_ps(14.9851818f);

    const __m256 c4 = _mm256_set1_ps(0.000950333371f);

    r0 = _mm256_fmadd_ps(x, x, r3);

    r1 = _mm256_fmadd_ps(r0, c3, c1);

    r0 = _mm256_max_ps(x, _mm256_setzero_ps());

    r3 = _mm256_fmadd_ps(r0, c2, c3);

    r3 = _mm256_fmadd_ps(r3, c0, c1);

    r1 = _mm256_fmadd_ps(r1, r1, x);

    r2 = _mm256_fmadd_ps(c1, x, c1);

    r1 = _mm256_fmadd_ps(c1, r1, r2);

    r2 = _mm256_fmadd_ps(r1, c4, r3);

    r2 = _mm256_rcp_ps(r2);

    r0 = _mm256_add_ps(r0, r2);

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_silu_tier3_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-15.7283249f);

    const __m512 c1 = _mm512_set1_ps(-66.3044739f);

    const __m512 c2 = _mm512_set1_ps(-8.52900887f);

    const __m512 c3 = _mm512_set1_ps(14.9851818f);

    const __m512 c4 = _mm512_set1_ps(0.000950333371f);

    r0 = _mm512_fmadd_ps(x, x, r3);

    r1 = _mm512_fmadd_ps(r0, c3, c1);

    r0 = _mm512_max_ps(x, _mm512_setzero_ps());

    r3 = _mm512_fmadd_ps(r0, c2, c3);

    r3 = _mm512_fmadd_ps(r3, c0, c1);

    r1 = _mm512_fmadd_ps(r1, r1, x);

    r2 = _mm512_fmadd_ps(c1, x, c1);

    r1 = _mm512_fmadd_ps(c1, r1, r2);

    r2 = _mm512_fmadd_ps(r1, c4, r3);

    r2 = _mm512_rcp14_ps(r2);

    r0 = _mm512_add_ps(r0, r2);

    return r0;
}
#endif

// High-Prec (12..20 тактов) [imported from fast_silu_kernels.hpp]
inline float fast_silu_tier3_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = -15.7283249f; // 0xc17ba738

    const float c1 = -66.3044739f; // 0xc2849be4

    const float c2 = -8.52900887f; // 0xc10876d2

    const float c3 = 14.9851818f; // 0x416fc34e

    const float c4 = 0.000950333371f; // 0x3a791fcb

    r0 = x * x + r3;

    r1 = r0 * c3 + c1;

    r0 = x > 0.0f ? x : 0.0f;

    r3 = r0 * c2 + c3;

    r3 = r3 * c0 + c1;

    r1 = r1 * r1 + x;

    r2 = c1 * x + c1;

    r1 = c1 * r1 + r2;

    r2 = r1 * c4 + r3;

    r2 = 1.0f / r2;

    r0 = r0 + r2;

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
inline __m256 fast_silu_tier3_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-15.7283249f);

    const __m256 c1 = _mm256_set1_ps(-66.3044739f);

    const __m256 c2 = _mm256_set1_ps(-8.52900887f);

    const __m256 c3 = _mm256_set1_ps(14.9851818f);

    const __m256 c4 = _mm256_set1_ps(0.000950333371f);

    r0 = _mm256_fmadd_ps(x, x, r3);

    r1 = _mm256_fmadd_ps(r0, c3, c1);

    r0 = _mm256_max_ps(x, _mm256_setzero_ps());

    r3 = _mm256_fmadd_ps(r0, c2, c3);

    r3 = _mm256_fmadd_ps(r3, c0, c1);

    r1 = _mm256_fmadd_ps(r1, r1, x);

    r2 = _mm256_fmadd_ps(c1, x, c1);

    r1 = _mm256_fmadd_ps(c1, r1, r2);

    r2 = _mm256_fmadd_ps(r1, c4, r3);

    r2 = _mm256_rcp_ps(r2);

    r0 = _mm256_add_ps(r0, r2);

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
inline __m512 fast_silu_tier3_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-15.7283249f);

    const __m512 c1 = _mm512_set1_ps(-66.3044739f);

    const __m512 c2 = _mm512_set1_ps(-8.52900887f);

    const __m512 c3 = _mm512_set1_ps(14.9851818f);

    const __m512 c4 = _mm512_set1_ps(0.000950333371f);

    r0 = _mm512_fmadd_ps(x, x, r3);

    r1 = _mm512_fmadd_ps(r0, c3, c1);

    r0 = _mm512_max_ps(x, _mm512_setzero_ps());

    r3 = _mm512_fmadd_ps(r0, c2, c3);

    r3 = _mm512_fmadd_ps(r3, c0, c1);

    r1 = _mm512_fmadd_ps(r1, r1, x);

    r2 = _mm512_fmadd_ps(c1, x, c1);

    r1 = _mm512_fmadd_ps(c1, r1, r2);

    r2 = _mm512_fmadd_ps(r1, c4, r3);

    r2 = _mm512_rcp14_ps(r2);

    r0 = _mm512_add_ps(r0, r2);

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
