// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 6 | Mean Err: 0.051725902946994598% | Max Err: 0.14302916401447874% | Domain: x in [-6, 6]
inline float fast_silu_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -20.0985432f; // 0xc1a0c9d1
    const float c2 = -675.920166f; // 0xc428fae4
    const float c4 = 0.000211610488f; // 0x395de3c2
    r3 = r3 - x;
    r3 = r3 * c0 + r3;
    r1 = r0 * r3 + c2;
    r0 = x > 0.0f ? x : 0.0f;
    r0 = r1 * c4 + r0;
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
    __m256 r1 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-20.0985432f);
    const __m256 c2 = _mm256_set1_ps(-675.920166f);
    const __m256 c4 = _mm256_set1_ps(0.000211610488f);
    r3 = _mm256_sub_ps(r3, x);
    r3 = _mm256_fmadd_ps(r3, c0, r3);
    r1 = _mm256_fmadd_ps(r0, r3, c2);
    r0 = _mm256_max_ps(x, _mm256_setzero_ps());
    r0 = _mm256_fmadd_ps(r1, c4, r0);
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
    __m512 r1 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-20.0985432f);
    const __m512 c2 = _mm512_set1_ps(-675.920166f);
    const __m512 c4 = _mm512_set1_ps(0.000211610488f);
    r3 = _mm512_sub_ps(r3, x);
    r3 = _mm512_fmadd_ps(r3, c0, r3);
    r1 = _mm512_fmadd_ps(r0, r3, c2);
    r0 = _mm512_max_ps(x, _mm512_setzero_ps());
    r0 = _mm512_fmadd_ps(r1, c4, r0);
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
