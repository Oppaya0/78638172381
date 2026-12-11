// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов)
inline float fast_rsqrt_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r2 = 0.0f;
    const float c0 = -0.434822649f; // 0xbedea113
    const float c2 = 0.509292364f; // 0x3f0260fc
    const float c5 = 8.37600976e+18f; // 0x5ee87b21
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); std::memcpy(&ib, &c5, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r0 = c2 * r2 + r2;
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
    return r0;
}
#endif

// Ultra-Fast (<= 6 тактов) [imported from fast_rsqrt_kernels.hpp]
inline float fast_rsqrt_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r2 = 0.0f;
    const float c0 = -0.434822649f; // 0xbedea113
    const float c2 = 0.509292364f; // 0x3f0260fc
    const float c5 = 8.37600976e+18f; // 0x5ee87b21
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); std::memcpy(&ib, &c5, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r0 = c2 * r2 + r2;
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
inline __m256 fast_rsqrt_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.434822649f);
    const __m256 c2 = _mm256_set1_ps(0.509292364f);
    const __m256 c5 = _mm256_set1_ps(8.37600976e+18f);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c5), _mm256_srai_epi32(_mm256_castps_si256(x), 1)));
    r0 = _mm256_fmadd_ps(c2, r2, r2);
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
inline float fast_rsqrt_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.93223089f; // 0xbf6ea6af
    const float c1 = -3.92450595f; // 0xc07b2b1b
    const float c3 = -12.2494497f; // 0xc143fdbf
    const float c4 = 0.0271687675f; // 0x3cde9109
    const float c5 = 0.000123073914f; // 0x39010d67
    r1 = x * c1 + c1;
    r3 = r1 * c4 + c3;
    r0 = x * r3 + r1;
    r2 = c0 * r1 + r0;
    r3 = r0 * c4 + r0;
    r2 = r1 * x + r2;
    r2 = 1.0f / r2;
    r0 = r3 * r2 + c4;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_rsqrt_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.93223089f);
    const __m256 c1 = _mm256_set1_ps(-3.92450595f);
    const __m256 c3 = _mm256_set1_ps(-12.2494497f);
    const __m256 c4 = _mm256_set1_ps(0.0271687675f);
    const __m256 c5 = _mm256_set1_ps(0.000123073914f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_fmadd_ps(x, c1, c1);
    r3 = _mm256_fmadd_ps(r1, c4, c3);
    r0 = _mm256_fmadd_ps(x, r3, r1);
    r2 = _mm256_fmadd_ps(c0, r1, r0);
    r3 = _mm256_fmadd_ps(r0, c4, r0);
    r2 = _mm256_fmadd_ps(r1, x, r2);
    { auto _e = _mm256_rcp_ps(r2); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r2, _e, two)); }
    r0 = _mm256_fmadd_ps(r3, r2, c4);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_rsqrt_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.93223089f);
    const __m512 c1 = _mm512_set1_ps(-3.92450595f);
    const __m512 c3 = _mm512_set1_ps(-12.2494497f);
    const __m512 c4 = _mm512_set1_ps(0.0271687675f);
    const __m512 c5 = _mm512_set1_ps(0.000123073914f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_fmadd_ps(x, c1, c1);
    r3 = _mm512_fmadd_ps(r1, c4, c3);
    r0 = _mm512_fmadd_ps(x, r3, r1);
    r2 = _mm512_fmadd_ps(c0, r1, r0);
    r3 = _mm512_fmadd_ps(r0, c4, r0);
    r2 = _mm512_fmadd_ps(r1, x, r2);
    { auto _e = _mm512_rcp14_ps(r2); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r2, _e, two)); }
    r0 = _mm512_fmadd_ps(r3, r2, c4);
    return r0;
}
#endif

// Balanced (6..12 тактов) [imported from fast_rsqrt_kernels.hpp]
inline float fast_rsqrt_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.93223089f; // 0xbf6ea6af
    const float c1 = -3.92450595f; // 0xc07b2b1b
    const float c3 = -12.2494497f; // 0xc143fdbf
    const float c4 = 0.0271687675f; // 0x3cde9109
    const float c5 = 0.000123073914f; // 0x39010d67
    r1 = x * c1 + c1;
    r3 = r1 * c4 + c3;
    r0 = x * r3 + r1;
    r2 = c0 * r1 + r0;
    r3 = r0 * c4 + r0;
    r2 = r1 * x + r2;
    r2 = 1.0f / r2;
    r0 = r3 * r2 + c4;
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
inline __m256 fast_rsqrt_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.93223089f);
    const __m256 c1 = _mm256_set1_ps(-3.92450595f);
    const __m256 c3 = _mm256_set1_ps(-12.2494497f);
    const __m256 c4 = _mm256_set1_ps(0.0271687675f);
    const __m256 c5 = _mm256_set1_ps(0.000123073914f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_fmadd_ps(x, c1, c1);
    r3 = _mm256_fmadd_ps(r1, c4, c3);
    r0 = _mm256_fmadd_ps(x, r3, r1);
    r2 = _mm256_fmadd_ps(c0, r1, r0);
    r3 = _mm256_fmadd_ps(r0, c4, r0);
    r2 = _mm256_fmadd_ps(r1, x, r2);
    { auto _e = _mm256_rcp_ps(r2); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r2, _e, two)); }
    r0 = _mm256_fmadd_ps(r3, r2, c4);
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
inline __m512 fast_rsqrt_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.93223089f);
    const __m512 c1 = _mm512_set1_ps(-3.92450595f);
    const __m512 c3 = _mm512_set1_ps(-12.2494497f);
    const __m512 c4 = _mm512_set1_ps(0.0271687675f);
    const __m512 c5 = _mm512_set1_ps(0.000123073914f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_fmadd_ps(x, c1, c1);
    r3 = _mm512_fmadd_ps(r1, c4, c3);
    r0 = _mm512_fmadd_ps(x, r3, r1);
    r2 = _mm512_fmadd_ps(c0, r1, r0);
    r3 = _mm512_fmadd_ps(r0, c4, r0);
    r2 = _mm512_fmadd_ps(r1, x, r2);
    { auto _e = _mm512_rcp14_ps(r2); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r2, _e, two)); }
    r0 = _mm512_fmadd_ps(r3, r2, c4);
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
