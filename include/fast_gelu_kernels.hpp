// Remez-Polished Hall-of-Fame Kernels (1D) for fast_gelu
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5.5 | Mean: 0.02947 abs | Max: 0.08960 abs
inline float fast_gelu_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 0.751005173f; // 0x3f4041e0
    const float c1 = -0.448949814f; // 0xbee5dcc0
    const float c2 = -0.491698027f; // 0xbefbbfd8
    const float c3 = -0.0731189847f; // 0xbd95bf68
    const float c4 = 0.109533533f; // 0x3de0531e
    const float c5 = 16516.2734f; // 0x4681088c
    r1 = std::fmax(x, c3);
    r2 = c4 * c2 + r1;
    r0 = std::fmin(x, c0);
    r1 = x * c1 + r0;
    r0 = r1 * c3 + r2;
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
inline __m256 fast_gelu_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.751005173f);
    const __m256 c1 = _mm256_set1_ps(-0.448949814f);
    const __m256 c2 = _mm256_set1_ps(-0.491698027f);
    const __m256 c3 = _mm256_set1_ps(-0.0731189847f);
    const __m256 c4 = _mm256_set1_ps(0.109533533f);
    const __m256 c5 = _mm256_set1_ps(16516.2734f);
    r1 = _mm256_max_ps(x, c3);
    r2 = _mm256_fmadd_ps(c4, c2, r1);
    r0 = _mm256_min_ps(x, c0);
    r1 = _mm256_fmadd_ps(x, c1, r0);
    r0 = _mm256_fmadd_ps(r1, c3, r2);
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
inline __m512 fast_gelu_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.751005173f);
    const __m512 c1 = _mm512_set1_ps(-0.448949814f);
    const __m512 c2 = _mm512_set1_ps(-0.491698027f);
    const __m512 c3 = _mm512_set1_ps(-0.0731189847f);
    const __m512 c4 = _mm512_set1_ps(0.109533533f);
    const __m512 c5 = _mm512_set1_ps(16516.2734f);
    r1 = _mm512_max_ps(x, c3);
    r2 = _mm512_fmadd_ps(c4, c2, r1);
    r0 = _mm512_min_ps(x, c0);
    r1 = _mm512_fmadd_ps(x, c1, r0);
    r0 = _mm512_fmadd_ps(r1, c3, r2);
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

// Balanced (6..12 тактов) | Cycles: 12.0 | Mean: 0.02081 abs | Max: 0.07709 abs
inline float fast_gelu_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -4.20215321f; // 0xc086780a
    const float c1 = 0.886958003f; // 0x3f630fae
    const float c3 = 1.65332139f; // 0x3fd3a009
    const float c4 = 0.00634070067f; // 0x3bcfc5a7
    r0 = x * x;
    r3 = c0 + r0;
    r0 = r0 * r3 + r3;
    r1 = std::fmax(x, r2);
    r3 = r0 * c4 + c0;
    r2 = std::fmin(r0, c3);
    r3 = c1 * r2 + r3;
    r0 = r2 * c4 + r1;
    r2 = c4 * r0 + r3;
    r0 = r2 * c4 + r0;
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
inline __m256 fast_gelu_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-4.20215321f);
    const __m256 c1 = _mm256_set1_ps(0.886958003f);
    const __m256 c3 = _mm256_set1_ps(1.65332139f);
    const __m256 c4 = _mm256_set1_ps(0.00634070067f);
    r0 = _mm256_mul_ps(x, x);
    r3 = _mm256_add_ps(c0, r0);
    r0 = _mm256_fmadd_ps(r0, r3, r3);
    r1 = _mm256_max_ps(x, r2);
    r3 = _mm256_fmadd_ps(r0, c4, c0);
    r2 = _mm256_min_ps(r0, c3);
    r3 = _mm256_fmadd_ps(c1, r2, r3);
    r0 = _mm256_fmadd_ps(r2, c4, r1);
    r2 = _mm256_fmadd_ps(c4, r0, r3);
    r0 = _mm256_fmadd_ps(r2, c4, r0);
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
inline __m512 fast_gelu_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-4.20215321f);
    const __m512 c1 = _mm512_set1_ps(0.886958003f);
    const __m512 c3 = _mm512_set1_ps(1.65332139f);
    const __m512 c4 = _mm512_set1_ps(0.00634070067f);
    r0 = _mm512_mul_ps(x, x);
    r3 = _mm512_add_ps(c0, r0);
    r0 = _mm512_fmadd_ps(r0, r3, r3);
    r1 = _mm512_max_ps(x, r2);
    r3 = _mm512_fmadd_ps(r0, c4, c0);
    r2 = _mm512_min_ps(r0, c3);
    r3 = _mm512_fmadd_ps(c1, r2, r3);
    r0 = _mm512_fmadd_ps(r2, c4, r1);
    r2 = _mm512_fmadd_ps(c4, r0, r3);
    r0 = _mm512_fmadd_ps(r2, c4, r0);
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

// Ultra-Fast (<= 6 тактов) [imported from fast_gelu_kernels.hpp] | Cycles: 5.5 | Mean: 0.02952 abs | Max: 0.08960 abs
inline float fast_gelu_tier1_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    const float c0 = 0.751005173f; // 0x3f4041e0
    const float c1 = -0.448949814f; // 0xbee5dcc0
    const float c2 = -0.491698027f; // 0xbefbbfd8
    const float c3 = -0.0731189847f; // 0xbd95bf68
    const float c4 = 0.109533533f; // 0x3de0531e
    const float c5 = 16516.2734f; // 0x4681088c
    r1 = std::fmax(x, c3);
    r2 = c4 * c2 + r1;
    r0 = std::fmin(x, c0);
    r1 = x * c1 + r0;
    r0 = r1 * c3 + r2;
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
inline __m256 fast_gelu_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.751005173f);
    const __m256 c1 = _mm256_set1_ps(-0.448949814f);
    const __m256 c2 = _mm256_set1_ps(-0.491698027f);
    const __m256 c3 = _mm256_set1_ps(-0.0731189847f);
    const __m256 c4 = _mm256_set1_ps(0.109533533f);
    const __m256 c5 = _mm256_set1_ps(16516.2734f);
    r1 = _mm256_max_ps(x, c3);
    r2 = _mm256_fmadd_ps(c4, c2, r1);
    r0 = _mm256_min_ps(x, c0);
    r1 = _mm256_fmadd_ps(x, c1, r0);
    r0 = _mm256_fmadd_ps(r1, c3, r2);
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
inline __m512 fast_gelu_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.751005173f);
    const __m512 c1 = _mm512_set1_ps(-0.448949814f);
    const __m512 c2 = _mm512_set1_ps(-0.491698027f);
    const __m512 c3 = _mm512_set1_ps(-0.0731189847f);
    const __m512 c4 = _mm512_set1_ps(0.109533533f);
    const __m512 c5 = _mm512_set1_ps(16516.2734f);
    r1 = _mm512_max_ps(x, c3);
    r2 = _mm512_fmadd_ps(c4, c2, r1);
    r0 = _mm512_min_ps(x, c0);
    r1 = _mm512_fmadd_ps(x, c1, r0);
    r0 = _mm512_fmadd_ps(r1, c3, r2);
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

// Balanced (6..12 тактов) [imported from fast_gelu_kernels.hpp] | Cycles: 6.5 | Mean: 0.03159 abs | Max: 0.10986 abs
inline float fast_gelu_tier2_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    const float c0 = 0.391267598f; // 0x3ec8543a
    const float c1 = -0.349906951f; // 0xbeb32701
    const float c2 = -0.0505375043f; // 0xbd4f006a
    const float c3 = 0.0083532054f; // 0x3c08dbe2
    const float c4 = -0.00388866919f; // 0xbb7ed90b
    const float c5 = 0.0599272437f; // 0x3d757645
    r1 = std::fmax(x, c5);
    r1 = std::fmax(x, r1);
    r0 = c2 * x + c1;
    r0 = r0 * c0 + r1;
    r0 = c5 * r1 + r0;
    r0 = r0 + c4;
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
inline __m256 fast_gelu_tier2_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.391267598f);
    const __m256 c1 = _mm256_set1_ps(-0.349906951f);
    const __m256 c2 = _mm256_set1_ps(-0.0505375043f);
    const __m256 c3 = _mm256_set1_ps(0.0083532054f);
    const __m256 c4 = _mm256_set1_ps(-0.00388866919f);
    const __m256 c5 = _mm256_set1_ps(0.0599272437f);
    r1 = _mm256_max_ps(x, c5);
    r1 = _mm256_max_ps(x, r1);
    r0 = _mm256_fmadd_ps(c2, x, c1);
    r0 = _mm256_fmadd_ps(r0, c0, r1);
    r0 = _mm256_fmadd_ps(c5, r1, r0);
    r0 = _mm256_add_ps(r0, c4);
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
inline __m512 fast_gelu_tier2_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.391267598f);
    const __m512 c1 = _mm512_set1_ps(-0.349906951f);
    const __m512 c2 = _mm512_set1_ps(-0.0505375043f);
    const __m512 c3 = _mm512_set1_ps(0.0083532054f);
    const __m512 c4 = _mm512_set1_ps(-0.00388866919f);
    const __m512 c5 = _mm512_set1_ps(0.0599272437f);
    r1 = _mm512_max_ps(x, c5);
    r1 = _mm512_max_ps(x, r1);
    r0 = _mm512_fmadd_ps(c2, x, c1);
    r0 = _mm512_fmadd_ps(r0, c0, r1);
    r0 = _mm512_fmadd_ps(c5, r1, r0);
    r0 = _mm512_add_ps(r0, c4);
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

// High-Prec (12..22 тактов) | Cycles: 13.0 | Mean: 0.02139 abs | Max: 0.07684 abs
inline float fast_gelu_tier5_scalar(float x) noexcept {
    float r0 = x;
    float r5 = 0.0f;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -4.58839273f; // 0xc092d41d
    const float c1 = 0.850154817f; // 0x3f59a3bf
    const float c3 = 1.95417118f; // 0x3ffa2248
    const float c4 = 0.00586360879f; // 0x3bc02384
    const float c5 = 1.75051825e+13f; // 0x557ebbe3
    r0 = x * r0;
    r3 = c0 + r0;
    r0 = r0 + y;
    r0 = r0 * r3 + r3;
    r1 = std::fmax(x, y);
    r3 = r0 * c4 + c0;
    r2 = std::fmin(r0, c3);
    r3 = c1 * r2 + r3;
    r0 = r2 * c4 + r1;
    r2 = c4 * r1 + r3;
    r0 = r2 * c4 + r0;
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
inline __m256 fast_gelu_tier5_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r5 = _mm256_setzero_ps();
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-4.58839273f);
    const __m256 c1 = _mm256_set1_ps(0.850154817f);
    const __m256 c3 = _mm256_set1_ps(1.95417118f);
    const __m256 c4 = _mm256_set1_ps(0.00586360879f);
    const __m256 c5 = _mm256_set1_ps(1.75051825e+13f);
    r0 = _mm256_mul_ps(x, r0);
    r3 = _mm256_add_ps(c0, r0);
    r0 = _mm256_add_ps(r0, y);
    r0 = _mm256_fmadd_ps(r0, r3, r3);
    r1 = _mm256_max_ps(x, y);
    r3 = _mm256_fmadd_ps(r0, c4, c0);
    r2 = _mm256_min_ps(r0, c3);
    r3 = _mm256_fmadd_ps(c1, r2, r3);
    r0 = _mm256_fmadd_ps(r2, c4, r1);
    r2 = _mm256_fmadd_ps(c4, r1, r3);
    r0 = _mm256_fmadd_ps(r2, c4, r0);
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
inline __m512 fast_gelu_tier5_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r5 = _mm512_setzero_ps();
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-4.58839273f);
    const __m512 c1 = _mm512_set1_ps(0.850154817f);
    const __m512 c3 = _mm512_set1_ps(1.95417118f);
    const __m512 c4 = _mm512_set1_ps(0.00586360879f);
    const __m512 c5 = _mm512_set1_ps(1.75051825e+13f);
    r0 = _mm512_mul_ps(x, r0);
    r3 = _mm512_add_ps(c0, r0);
    r0 = _mm512_add_ps(r0, y);
    r0 = _mm512_fmadd_ps(r0, r3, r3);
    r1 = _mm512_max_ps(x, y);
    r3 = _mm512_fmadd_ps(r0, c4, c0);
    r2 = _mm512_min_ps(r0, c3);
    r3 = _mm512_fmadd_ps(c1, r2, r3);
    r0 = _mm512_fmadd_ps(r2, c4, r1);
    r2 = _mm512_fmadd_ps(c4, r1, r3);
    r0 = _mm512_fmadd_ps(r2, c4, r0);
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

