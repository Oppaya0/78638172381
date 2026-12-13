// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов)
inline float fast_hypot_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.87005794f; // 0x3f5ebc1e
    const float c1 = 0.515690863f; // 0x3f040451
    const float c3 = -1.38459866e+09f; // 0xcea50e99
    r1 = std::fabs(x);
    r2 = std::fabs(y);
    r3 = std::fmax(r1, r2);
    r1 = std::fmin(r1, r2);
    r0 = r3 * c0;
    r0 = r1 * c1 + r0;
    r0 = std::fmax(r3, r0);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_hypot_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.87005794f);
    const __m256 c1 = _mm256_set1_ps(0.515690863f);
    const __m256 c3 = _mm256_set1_ps(-1.38459866e+09f);
    r1 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y);
    r3 = _mm256_max_ps(r1, r2);
    r1 = _mm256_min_ps(r1, r2);
    r0 = _mm256_mul_ps(r3, c0);
    r0 = _mm256_fmadd_ps(r1, c1, r0);
    r0 = _mm256_max_ps(r3, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_hypot_tier1_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.87005794f);
    const __m512 c1 = _mm512_set1_ps(0.515690863f);
    const __m512 c3 = _mm512_set1_ps(-1.38459866e+09f);
    r1 = _mm512_abs_ps(x);
    r2 = _mm512_abs_ps(y);
    r3 = _mm512_max_ps(r1, r2);
    r1 = _mm512_min_ps(r1, r2);
    r0 = _mm512_mul_ps(r3, c0);
    r0 = _mm512_fmadd_ps(r1, c1, r0);
    r0 = _mm512_max_ps(r3, r0);
    return r0;
}
#endif

// Ultra-Fast (<= 6 тактов) [imported from fast_hypot_kernels.hpp #2]
inline float fast_hypot_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.87005794f; // 0x3f5ebc1e
    const float c1 = 0.515690863f; // 0x3f040451
    const float c3 = -1.38459866e+09f; // 0xcea50e99
    r1 = std::fabs(x);
    r2 = std::fabs(y);
    r3 = std::fmax(r1, r2);
    r1 = std::fmin(r1, r2);
    r0 = r3 * c0;
    r0 = r1 * c1 + r0;
    r0 = std::fmax(r3, r0);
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
inline __m256 fast_hypot_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.87005794f);
    const __m256 c1 = _mm256_set1_ps(0.515690863f);
    const __m256 c3 = _mm256_set1_ps(-1.38459866e+09f);
    r1 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y);
    r3 = _mm256_max_ps(r1, r2);
    r1 = _mm256_min_ps(r1, r2);
    r0 = _mm256_mul_ps(r3, c0);
    r0 = _mm256_fmadd_ps(r1, c1, r0);
    r0 = _mm256_max_ps(r3, r0);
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
inline __m512 fast_hypot_tier1_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.87005794f);
    const __m512 c1 = _mm512_set1_ps(0.515690863f);
    const __m512 c3 = _mm512_set1_ps(-1.38459866e+09f);
    r1 = _mm512_abs_ps(x);
    r2 = _mm512_abs_ps(y);
    r3 = _mm512_max_ps(r1, r2);
    r1 = _mm512_min_ps(r1, r2);
    r0 = _mm512_mul_ps(r3, c0);
    r0 = _mm512_fmadd_ps(r1, c1, r0);
    r0 = _mm512_max_ps(r3, r0);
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

// Ultra-Fast (<= 6 тактов) [imported from fast_hypot_kernels.hpp]
inline float fast_hypot_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.864916265f; // 0x3f5d6b27
    const float c1 = 0.521347761f; // 0x3f05770c
    const float c2 = 0.342395812f; // 0x3eaf4e81
    r1 = std::fabs(x);
    r2 = std::fabs(y);
    r3 = std::fmax(r1, r2);
    r1 = std::fmin(r1, r2);
    r0 = r3 * c0 + c2;
    r0 = r1 * c1 + r0;
    r0 = std::fmax(r0, r3);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_hypot_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.864916265f);
    const __m256 c1 = _mm256_set1_ps(0.521347761f);
    const __m256 c2 = _mm256_set1_ps(0.342395812f);
    r1 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    r2 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y);
    r3 = _mm256_max_ps(r1, r2);
    r1 = _mm256_min_ps(r1, r2);
    r0 = _mm256_fmadd_ps(r3, c0, c2);
    r0 = _mm256_fmadd_ps(r1, c1, r0);
    r0 = _mm256_max_ps(r0, r3);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_hypot_tier1_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.864916265f);
    const __m512 c1 = _mm512_set1_ps(0.521347761f);
    const __m512 c2 = _mm512_set1_ps(0.342395812f);
    r1 = _mm512_abs_ps(x);
    r2 = _mm512_abs_ps(y);
    r3 = _mm512_max_ps(r1, r2);
    r1 = _mm512_min_ps(r1, r2);
    r0 = _mm512_fmadd_ps(r3, c0, c2);
    r0 = _mm512_fmadd_ps(r1, c1, r0);
    r0 = _mm512_max_ps(r0, r3);
    return r0;
}
#endif

// Balanced (6..12 тактов)
inline float fast_hypot_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.0502267703f; // 0x3d4dba96
    const float c1 = 1.57947338f; // 0x3fca2c2f
    const float c2 = -0.583070815f; // 0xbf154421
    const float c4 = 1.24597922e+19f; // 0x5f2cea13
    int32_t ia, ib, ir;
    r1 = r0 * x;
    r1 = y * y + r1;
    std::memcpy(&ia, &r1, 4); std::memcpy(&ib, &c4, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r3 = r2 * r2;
    r3 = r3 * r1;
    r3 = r3 * c2 + c1;
    r2 = r2 * r3;
    r0 = r1 * r2;
    r0 = std::fmax(x, r0);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_hypot_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.0502267703f);
    const __m256 c1 = _mm256_set1_ps(1.57947338f);
    const __m256 c2 = _mm256_set1_ps(-0.583070815f);
    const __m256 c4 = _mm256_set1_ps(1.24597922e+19f);
    r1 = _mm256_mul_ps(r0, x);
    r1 = _mm256_fmadd_ps(y, y, r1);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c4), _mm256_srai_epi32(_mm256_castps_si256(r1), 1)));
    r3 = _mm256_mul_ps(r2, r2);
    r3 = _mm256_mul_ps(r3, r1);
    r3 = _mm256_fmadd_ps(r3, c2, c1);
    r2 = _mm256_mul_ps(r2, r3);
    r0 = _mm256_mul_ps(r1, r2);
    r0 = _mm256_max_ps(x, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_hypot_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.0502267703f);
    const __m512 c1 = _mm512_set1_ps(1.57947338f);
    const __m512 c2 = _mm512_set1_ps(-0.583070815f);
    const __m512 c4 = _mm512_set1_ps(1.24597922e+19f);
    r1 = _mm512_mul_ps(r0, x);
    r1 = _mm512_fmadd_ps(y, y, r1);
    r2 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c4), _mm512_srai_epi32(_mm512_castps_si512(r1), 1)));
    r3 = _mm512_mul_ps(r2, r2);
    r3 = _mm512_mul_ps(r3, r1);
    r3 = _mm512_fmadd_ps(r3, c2, c1);
    r2 = _mm512_mul_ps(r2, r3);
    r0 = _mm512_mul_ps(r1, r2);
    r0 = _mm512_max_ps(x, r0);
    return r0;
}
#endif

// Balanced (6..12 тактов) [imported from fast_hypot_kernels.hpp #2]
inline float fast_hypot_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.0502267703f; // 0x3d4dba96
    const float c1 = 1.57947338f; // 0x3fca2c2f
    const float c2 = -0.583070815f; // 0xbf154421
    const float c4 = 1.24597922e+19f; // 0x5f2cea13
    int32_t ia, ib, ir;
    r1 = r0 * x;
    r1 = y * y + r1;
    std::memcpy(&ia, &r1, 4); std::memcpy(&ib, &c4, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r3 = r2 * r2;
    r3 = r3 * r1;
    r3 = r3 * c2 + c1;
    r2 = r2 * r3;
    r0 = r1 * r2;
    r0 = std::fmax(x, r0);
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
inline __m256 fast_hypot_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.0502267703f);
    const __m256 c1 = _mm256_set1_ps(1.57947338f);
    const __m256 c2 = _mm256_set1_ps(-0.583070815f);
    const __m256 c4 = _mm256_set1_ps(1.24597922e+19f);
    r1 = _mm256_mul_ps(r0, x);
    r1 = _mm256_fmadd_ps(y, y, r1);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c4), _mm256_srai_epi32(_mm256_castps_si256(r1), 1)));
    r3 = _mm256_mul_ps(r2, r2);
    r3 = _mm256_mul_ps(r3, r1);
    r3 = _mm256_fmadd_ps(r3, c2, c1);
    r2 = _mm256_mul_ps(r2, r3);
    r0 = _mm256_mul_ps(r1, r2);
    r0 = _mm256_max_ps(x, r0);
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
inline __m512 fast_hypot_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.0502267703f);
    const __m512 c1 = _mm512_set1_ps(1.57947338f);
    const __m512 c2 = _mm512_set1_ps(-0.583070815f);
    const __m512 c4 = _mm512_set1_ps(1.24597922e+19f);
    r1 = _mm512_mul_ps(r0, x);
    r1 = _mm512_fmadd_ps(y, y, r1);
    r2 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c4), _mm512_srai_epi32(_mm512_castps_si512(r1), 1)));
    r3 = _mm512_mul_ps(r2, r2);
    r3 = _mm512_mul_ps(r3, r1);
    r3 = _mm512_fmadd_ps(r3, c2, c1);
    r2 = _mm512_mul_ps(r2, r3);
    r0 = _mm512_mul_ps(r1, r2);
    r0 = _mm512_max_ps(x, r0);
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

// Balanced (6..12 тактов) [imported from fast_hypot_kernels.hpp]
inline float fast_hypot_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.0502267703f; // 0x3d4dba96
    const float c1 = 1.57947338f; // 0x3fca2c2f
    const float c2 = -0.583070815f; // 0xbf154421
    const float c4 = 1.24597922e+19f; // 0x5f2cea13
    int32_t ia, ib, ir;
    r1 = r0 * x;
    r1 = y * y + r1;
    std::memcpy(&ia, &r1, 4); std::memcpy(&ib, &c4, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r3 = r2 * r2;
    r3 = r3 * r1;
    r3 = r3 * c2 + c1;
    r2 = r2 * r3;
    r0 = r1 * r2;
    r0 = std::fmax(x, r0);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_hypot_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.0502267703f);
    const __m256 c1 = _mm256_set1_ps(1.57947338f);
    const __m256 c2 = _mm256_set1_ps(-0.583070815f);
    const __m256 c4 = _mm256_set1_ps(1.24597922e+19f);
    r1 = _mm256_mul_ps(r0, x);
    r1 = _mm256_fmadd_ps(y, y, r1);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c4), _mm256_srai_epi32(_mm256_castps_si256(r1), 1)));
    r3 = _mm256_mul_ps(r2, r2);
    r3 = _mm256_mul_ps(r3, r1);
    r3 = _mm256_fmadd_ps(r3, c2, c1);
    r2 = _mm256_mul_ps(r2, r3);
    r0 = _mm256_mul_ps(r1, r2);
    r0 = _mm256_max_ps(x, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_hypot_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.0502267703f);
    const __m512 c1 = _mm512_set1_ps(1.57947338f);
    const __m512 c2 = _mm512_set1_ps(-0.583070815f);
    const __m512 c4 = _mm512_set1_ps(1.24597922e+19f);
    r1 = _mm512_mul_ps(r0, x);
    r1 = _mm512_fmadd_ps(y, y, r1);
    r2 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c4), _mm512_srai_epi32(_mm512_castps_si512(r1), 1)));
    r3 = _mm512_mul_ps(r2, r2);
    r3 = _mm512_mul_ps(r3, r1);
    r3 = _mm512_fmadd_ps(r3, c2, c1);
    r2 = _mm512_mul_ps(r2, r3);
    r0 = _mm512_mul_ps(r1, r2);
    r0 = _mm512_max_ps(x, r0);
    return r0;
}
#endif

// High-Prec (12..22 тактов)
inline float fast_hypot_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.276447237f; // 0xbe8d8a7e
    const float c1 = 1.5039233f; // 0x3fc0808f
    const float c2 = -0.503093004f; // 0xbf00cab4
    const float c3 = 1.16653709e+09f; // 0x4e8b0fe3
    const float c4 = 1.31771444e+19f; // 0x5f36de9f
    int32_t ia, ib, ir;
    r1 = x * x;
    r1 = y * y + r1;
    std::memcpy(&ia, &r1, 4); std::memcpy(&ib, &c4, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r3 = r2 * r2;
    r3 = r3 * r1;
    r3 = r3 * c2 + c1;
    r2 = r2 * r3;
    r0 = 1.0f / r2;
    r0 = std::fmax(x, r0);
    r0 = std::fmax(y, r0);
    r0 = std::fabs(r0);
    r0 = std::fmax(y, r0);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_hypot_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.276447237f);
    const __m256 c1 = _mm256_set1_ps(1.5039233f);
    const __m256 c2 = _mm256_set1_ps(-0.503093004f);
    const __m256 c3 = _mm256_set1_ps(1.16653709e+09f);
    const __m256 c4 = _mm256_set1_ps(1.31771444e+19f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, x);
    r1 = _mm256_fmadd_ps(y, y, r1);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c4), _mm256_srai_epi32(_mm256_castps_si256(r1), 1)));
    r3 = _mm256_mul_ps(r2, r2);
    r3 = _mm256_mul_ps(r3, r1);
    r3 = _mm256_fmadd_ps(r3, c2, c1);
    r2 = _mm256_mul_ps(r2, r3);
    { auto _e = _mm256_rcp_ps(r2); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r2, _e, two)); }
    r0 = _mm256_max_ps(x, r0);
    r0 = _mm256_max_ps(y, r0);
    r0 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r0);
    r0 = _mm256_max_ps(y, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_hypot_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.276447237f);
    const __m512 c1 = _mm512_set1_ps(1.5039233f);
    const __m512 c2 = _mm512_set1_ps(-0.503093004f);
    const __m512 c3 = _mm512_set1_ps(1.16653709e+09f);
    const __m512 c4 = _mm512_set1_ps(1.31771444e+19f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, x);
    r1 = _mm512_fmadd_ps(y, y, r1);
    r2 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c4), _mm512_srai_epi32(_mm512_castps_si512(r1), 1)));
    r3 = _mm512_mul_ps(r2, r2);
    r3 = _mm512_mul_ps(r3, r1);
    r3 = _mm512_fmadd_ps(r3, c2, c1);
    r2 = _mm512_mul_ps(r2, r3);
    { auto _e = _mm512_rcp14_ps(r2); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r2, _e, two)); }
    r0 = _mm512_max_ps(x, r0);
    r0 = _mm512_max_ps(y, r0);
    r0 = _mm512_abs_ps(r0);
    r0 = _mm512_max_ps(y, r0);
    return r0;
}
#endif

// High-Prec (12..22 тактов) [imported from fast_hypot_kernels.hpp #2]
inline float fast_hypot_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.276447237f; // 0xbe8d8a7e
    const float c1 = 1.5039233f; // 0x3fc0808f
    const float c2 = -0.503093004f; // 0xbf00cab4
    const float c3 = 1.16653709e+09f; // 0x4e8b0fe3
    const float c4 = 1.31771444e+19f; // 0x5f36de9f
    int32_t ia, ib, ir;
    r1 = x * x;
    r1 = y * y + r1;
    std::memcpy(&ia, &r1, 4); std::memcpy(&ib, &c4, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r3 = r2 * r2;
    r3 = r3 * r1;
    r3 = r3 * c2 + c1;
    r2 = r2 * r3;
    r0 = 1.0f / r2;
    r0 = std::fmax(x, r0);
    r0 = std::fmax(y, r0);
    r0 = std::fabs(r0);
    r0 = std::fmax(y, r0);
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
inline __m256 fast_hypot_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.276447237f);
    const __m256 c1 = _mm256_set1_ps(1.5039233f);
    const __m256 c2 = _mm256_set1_ps(-0.503093004f);
    const __m256 c3 = _mm256_set1_ps(1.16653709e+09f);
    const __m256 c4 = _mm256_set1_ps(1.31771444e+19f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, x);
    r1 = _mm256_fmadd_ps(y, y, r1);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c4), _mm256_srai_epi32(_mm256_castps_si256(r1), 1)));
    r3 = _mm256_mul_ps(r2, r2);
    r3 = _mm256_mul_ps(r3, r1);
    r3 = _mm256_fmadd_ps(r3, c2, c1);
    r2 = _mm256_mul_ps(r2, r3);
    { auto _e = _mm256_rcp_ps(r2); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r2, _e, two)); }
    r0 = _mm256_max_ps(x, r0);
    r0 = _mm256_max_ps(y, r0);
    r0 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r0);
    r0 = _mm256_max_ps(y, r0);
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
inline __m512 fast_hypot_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.276447237f);
    const __m512 c1 = _mm512_set1_ps(1.5039233f);
    const __m512 c2 = _mm512_set1_ps(-0.503093004f);
    const __m512 c3 = _mm512_set1_ps(1.16653709e+09f);
    const __m512 c4 = _mm512_set1_ps(1.31771444e+19f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, x);
    r1 = _mm512_fmadd_ps(y, y, r1);
    r2 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c4), _mm512_srai_epi32(_mm512_castps_si512(r1), 1)));
    r3 = _mm512_mul_ps(r2, r2);
    r3 = _mm512_mul_ps(r3, r1);
    r3 = _mm512_fmadd_ps(r3, c2, c1);
    r2 = _mm512_mul_ps(r2, r3);
    { auto _e = _mm512_rcp14_ps(r2); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r2, _e, two)); }
    r0 = _mm512_max_ps(x, r0);
    r0 = _mm512_max_ps(y, r0);
    r0 = _mm512_abs_ps(r0);
    r0 = _mm512_max_ps(y, r0);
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

// High-Prec (12..22 тактов) [imported from fast_hypot_kernels.hpp]
inline float fast_hypot_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = -0.276447237f; // 0xbe8d8a7e
    const float c1 = 1.5039233f; // 0x3fc0808f
    const float c2 = -0.503093004f; // 0xbf00cab4
    const float c3 = 1.16653709e+09f; // 0x4e8b0fe3
    const float c4 = 1.31771444e+19f; // 0x5f36de9f
    int32_t ia, ib, ir;
    r1 = x * x;
    r1 = y * y + r1;
    std::memcpy(&ia, &r1, 4); std::memcpy(&ib, &c4, 4); ir = ib - (ia >> 1); std::memcpy(&r2, &ir, 4);
    r3 = r2 * r2;
    r3 = r3 * r1;
    r3 = r3 * c2 + c1;
    r2 = r2 * r3;
    r0 = 1.0f / r2;
    r0 = std::fmax(x, r0);
    r0 = std::fmax(y, r0);
    r0 = std::fabs(r0);
    r0 = std::fmax(y, r0);
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_hypot_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(-0.276447237f);
    const __m256 c1 = _mm256_set1_ps(1.5039233f);
    const __m256 c2 = _mm256_set1_ps(-0.503093004f);
    const __m256 c3 = _mm256_set1_ps(1.16653709e+09f);
    const __m256 c4 = _mm256_set1_ps(1.31771444e+19f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_mul_ps(x, x);
    r1 = _mm256_fmadd_ps(y, y, r1);
    r2 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c4), _mm256_srai_epi32(_mm256_castps_si256(r1), 1)));
    r3 = _mm256_mul_ps(r2, r2);
    r3 = _mm256_mul_ps(r3, r1);
    r3 = _mm256_fmadd_ps(r3, c2, c1);
    r2 = _mm256_mul_ps(r2, r3);
    { auto _e = _mm256_rcp_ps(r2); r0 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(r2, _e, two)); }
    r0 = _mm256_max_ps(x, r0);
    r0 = _mm256_max_ps(y, r0);
    r0 = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r0);
    r0 = _mm256_max_ps(y, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_hypot_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(-0.276447237f);
    const __m512 c1 = _mm512_set1_ps(1.5039233f);
    const __m512 c2 = _mm512_set1_ps(-0.503093004f);
    const __m512 c3 = _mm512_set1_ps(1.16653709e+09f);
    const __m512 c4 = _mm512_set1_ps(1.31771444e+19f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_mul_ps(x, x);
    r1 = _mm512_fmadd_ps(y, y, r1);
    r2 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c4), _mm512_srai_epi32(_mm512_castps_si512(r1), 1)));
    r3 = _mm512_mul_ps(r2, r2);
    r3 = _mm512_mul_ps(r3, r1);
    r3 = _mm512_fmadd_ps(r3, c2, c1);
    r2 = _mm512_mul_ps(r2, r3);
    { auto _e = _mm512_rcp14_ps(r2); r0 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(r2, _e, two)); }
    r0 = _mm512_max_ps(x, r0);
    r0 = _mm512_max_ps(y, r0);
    r0 = _mm512_abs_ps(r0);
    r0 = _mm512_max_ps(y, r0);
    return r0;
}
#endif
