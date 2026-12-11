// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5.5 | Mean: 0.057510721927177162 abs | Max: 0.20015105605125427 abs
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
