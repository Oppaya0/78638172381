// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов)
inline float fast_sigmoid_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r3 = 0.0f;
    const float c1 = 0.686722457f; // 0x3f2fcd0b
    const float c2 = 0.120977722f; // 0x3df7c32b
    const float c3 = 0.994955957f; // 0x3f7eb56f
    r0 = x * c2 + c1;
    r0 = r0 * r0 + r3;
    r0 = std::fmin(r0, c3);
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
    return r0;
}
#endif

// Ultra-Fast (<= 6 тактов) [imported from fast_sigmoid_kernels.hpp]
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

// Balanced (6..12 тактов)
inline float fast_sigmoid_tier2_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = -0.00745855086f; // 0xbbf466dc

    const float c1 = 0.448148936f; // 0x3ee573c7

    const float c2 = 0.15290834f; // 0x3e1c9401

    const float c4 = 1.32800591f; // 0x3fa9fc19

    r2 = x * c2;

    r0 = r2 * c0 + r1;

    r3 = x * c4;

    r3 = r3 * r0 + c2;

    r0 = x * r3 + c1;

    r0 = r0 > 0.0f ? r0 : 0.0f;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_sigmoid_tier2_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-0.00745855086f);

    const __m256 c1 = _mm256_set1_ps(0.448148936f);

    const __m256 c2 = _mm256_set1_ps(0.15290834f);

    const __m256 c4 = _mm256_set1_ps(1.32800591f);

    r2 = _mm256_mul_ps(x, c2);

    r0 = _mm256_fmadd_ps(r2, c0, r1);

    r3 = _mm256_mul_ps(x, c4);

    r3 = _mm256_fmadd_ps(r3, r0, c2);

    r0 = _mm256_fmadd_ps(x, r3, c1);

    r0 = _mm256_max_ps(r0, _mm256_setzero_ps());

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_sigmoid_tier2_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-0.00745855086f);

    const __m512 c1 = _mm512_set1_ps(0.448148936f);

    const __m512 c2 = _mm512_set1_ps(0.15290834f);

    const __m512 c4 = _mm512_set1_ps(1.32800591f);

    r2 = _mm512_mul_ps(x, c2);

    r0 = _mm512_fmadd_ps(r2, c0, r1);

    r3 = _mm512_mul_ps(x, c4);

    r3 = _mm512_fmadd_ps(r3, r0, c2);

    r0 = _mm512_fmadd_ps(x, r3, c1);

    r0 = _mm512_max_ps(r0, _mm512_setzero_ps());

    return r0;
}
#endif

// Balanced (6..12 тактов) [imported from fast_sigmoid_kernels.hpp]
inline float fast_sigmoid_tier2_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = -0.00745855086f; // 0xbbf466dc

    const float c1 = 0.448148936f; // 0x3ee573c7

    const float c2 = 0.15290834f; // 0x3e1c9401

    const float c4 = 1.32800591f; // 0x3fa9fc19

    r2 = x * c2;

    r0 = r2 * c0 + r1;

    r3 = x * c4;

    r3 = r3 * r0 + c2;

    r0 = x * r3 + c1;

    r0 = r0 > 0.0f ? r0 : 0.0f;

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
inline __m256 fast_sigmoid_tier2_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-0.00745855086f);

    const __m256 c1 = _mm256_set1_ps(0.448148936f);

    const __m256 c2 = _mm256_set1_ps(0.15290834f);

    const __m256 c4 = _mm256_set1_ps(1.32800591f);

    r2 = _mm256_mul_ps(x, c2);

    r0 = _mm256_fmadd_ps(r2, c0, r1);

    r3 = _mm256_mul_ps(x, c4);

    r3 = _mm256_fmadd_ps(r3, r0, c2);

    r0 = _mm256_fmadd_ps(x, r3, c1);

    r0 = _mm256_max_ps(r0, _mm256_setzero_ps());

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
inline __m512 fast_sigmoid_tier2_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-0.00745855086f);

    const __m512 c1 = _mm512_set1_ps(0.448148936f);

    const __m512 c2 = _mm512_set1_ps(0.15290834f);

    const __m512 c4 = _mm512_set1_ps(1.32800591f);

    r2 = _mm512_mul_ps(x, c2);

    r0 = _mm512_fmadd_ps(r2, c0, r1);

    r3 = _mm512_mul_ps(x, c4);

    r3 = _mm512_fmadd_ps(r3, r0, c2);

    r0 = _mm512_fmadd_ps(x, r3, c1);

    r0 = _mm512_max_ps(r0, _mm512_setzero_ps());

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
