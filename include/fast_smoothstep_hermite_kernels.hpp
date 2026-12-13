// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 3.5 | Mean: 0 abs | Max: 0 abs | Domain: x in [0, 1]
inline float fast_smoothstep_hermite_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    const float c0 = -2.0f; // 0xc0000000
    const float c1 = 3.0f; // 0x40400000
    r0 = x * x;
    r1 = x * c0 + c1;
    r0 = r0 * r1;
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
inline __m256 fast_smoothstep_hermite_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-2.0f);
    const __m256 c1 = _mm256_set1_ps(3.0f);
    r0 = _mm256_mul_ps(x, x);
    r1 = _mm256_fmadd_ps(x, c0, c1);
    r0 = _mm256_mul_ps(r0, r1);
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
inline __m512 fast_smoothstep_hermite_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-2.0f);
    const __m512 c1 = _mm512_set1_ps(3.0f);
    r0 = _mm512_mul_ps(x, x);
    r1 = _mm512_fmadd_ps(x, c0, c1);
    r0 = _mm512_mul_ps(r0, r1);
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
