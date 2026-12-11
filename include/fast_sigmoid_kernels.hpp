// Remez-Polished Hall-of-Fame Kernels (1D) for fast_sigmoid
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 3.5 | Mean: 0.02957 abs | Max: 0.07868 abs
inline float fast_sigmoid_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r3 = 0.0f;
    const float c1 = 0.686722457f; // 0x3f2fcd0b
    const float c2 = 0.120977722f; // 0x3df7c32b
    const float c3 = 0.994955957f; // 0x3f7eb56f
    r0 = x * c2 + c1;
    r0 = r0 * r0 + r3;
    r0 = std::fmin(r0, c3);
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
    const __m256 c1 = _mm256_set1_ps(0.686722457f);
    const __m256 c2 = _mm256_set1_ps(0.120977722f);
    const __m256 c3 = _mm256_set1_ps(0.994955957f);
    r0 = _mm256_fmadd_ps(x, c2, c1);
    r0 = _mm256_fmadd_ps(r0, r0, r3);
    r0 = _mm256_min_ps(r0, c3);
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
    const __m512 c1 = _mm512_set1_ps(0.686722457f);
    const __m512 c2 = _mm512_set1_ps(0.120977722f);
    const __m512 c3 = _mm512_set1_ps(0.994955957f);
    r0 = _mm512_fmadd_ps(x, c2, c1);
    r0 = _mm512_fmadd_ps(r0, r0, r3);
    r0 = _mm512_min_ps(r0, c3);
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

// Ultra-Fast (<= 6 тактов) [imported from fast_sigmoid_kernels.hpp] | Cycles: 3.5 | Mean: 0.02959 abs | Max: 0.07868 abs
inline float fast_sigmoid_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r3 = 0.0f;
    const float c1 = 0.686722457f; // 0x3f2fcd0b
    const float c2 = 0.120977722f; // 0x3df7c32b
    const float c3 = 0.994955957f; // 0x3f7eb56f
    r0 = x * c2 + c1;
    r0 = r0 * r0 + r3;
    r0 = std::fmin(r0, c3);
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
inline __m256 fast_sigmoid_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(0.686722457f);
    const __m256 c2 = _mm256_set1_ps(0.120977722f);
    const __m256 c3 = _mm256_set1_ps(0.994955957f);
    r0 = _mm256_fmadd_ps(x, c2, c1);
    r0 = _mm256_fmadd_ps(r0, r0, r3);
    r0 = _mm256_min_ps(r0, c3);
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
inline __m512 fast_sigmoid_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(0.686722457f);
    const __m512 c2 = _mm512_set1_ps(0.120977722f);
    const __m512 c3 = _mm512_set1_ps(0.994955957f);
    r0 = _mm512_fmadd_ps(x, c2, c1);
    r0 = _mm512_fmadd_ps(r0, r0, r3);
    r0 = _mm512_min_ps(r0, c3);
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

