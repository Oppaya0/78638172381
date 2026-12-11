// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов)
inline float fast_pow_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    const float c1 = 29.1835938f; // 0x41e97800
    r1 = x * y + c1;
    r0 = r1 * y + x;
    r0 = (y < 0.0f) ? y : r0;
    r0 = r0 * y;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(29.1835938f);
    r1 = _mm256_fmadd_ps(x, y, c1);
    r0 = _mm256_fmadd_ps(r1, y, x);
    r0 = _mm256_blendv_ps(r0, y, y);
    r0 = _mm256_mul_ps(r0, y);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier1_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(29.1835938f);
    r1 = _mm512_fmadd_ps(x, y, c1);
    r0 = _mm512_fmadd_ps(r1, y, x);
    r0 = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(y)), r0, y);
    r0 = _mm512_mul_ps(r0, y);
    return r0;
}
#endif

// Ultra-Fast (<= 6 тактов) [imported from fast_pow_kernels.hpp]
inline float fast_pow_tier1_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    const float c1 = 29.1835938f; // 0x41e97800
    r1 = x * y + c1;
    r0 = r1 * y + x;
    r0 = (y < 0.0f) ? y : r0;
    r0 = r0 * y;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier1_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    const __m256 c1 = _mm256_set1_ps(29.1835938f);
    r1 = _mm256_fmadd_ps(x, y, c1);
    r0 = _mm256_fmadd_ps(r1, y, x);
    r0 = _mm256_blendv_ps(r0, y, y);
    r0 = _mm256_mul_ps(r0, y);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier1_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    const __m512 c1 = _mm512_set1_ps(29.1835938f);
    r1 = _mm512_fmadd_ps(x, y, c1);
    r0 = _mm512_fmadd_ps(r1, y, x);
    r0 = _mm512_mask_blend_ps(_mm512_movepi32_mask(_mm512_castps_si512(y)), r0, y);
    r0 = _mm512_mul_ps(r0, y);
    return r0;
}
#endif

// Balanced (6..12 тактов)
inline float fast_pow_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.17910758e-07f; // 0x33fd3620
    const float c1 = -125.561424f; // 0xc2fb1f73
    const float c2 = 8459357.0f; // 0x4b01145d
    const float c3 = 1.06488384e+09f; // 0x4e7de35a
    const float c4 = -0.0f; // 0x80000000
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); r1 = static_cast<float>(ia);
    r1 = r1 * c0 + c1;
    r1 = r1 * y;
    r1 = r1 * c2 + c3;
    ir = static_cast<int32_t>(r1); std::memcpy(&r0, &ir, 4);
    r3 = x * x + r0;
    r2 = r0 * r3 + r2;
    r0 = c0 * r2 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.17910758e-07f);
    const __m256 c1 = _mm256_set1_ps(-125.561424f);
    const __m256 c2 = _mm256_set1_ps(8459357.0f);
    const __m256 c3 = _mm256_set1_ps(1.06488384e+09f);
    const __m256 c4 = _mm256_set1_ps(-0.0f);
    r1 = _mm256_cvtepi32_ps(_mm256_castps_si256(x));
    r1 = _mm256_fmadd_ps(r1, c0, c1);
    r1 = _mm256_mul_ps(r1, y);
    r1 = _mm256_fmadd_ps(r1, c2, c3);
    r0 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));
    r3 = _mm256_fmadd_ps(x, x, r0);
    r2 = _mm256_fmadd_ps(r0, r3, r2);
    r0 = _mm256_fmadd_ps(c0, r2, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.17910758e-07f);
    const __m512 c1 = _mm512_set1_ps(-125.561424f);
    const __m512 c2 = _mm512_set1_ps(8459357.0f);
    const __m512 c3 = _mm512_set1_ps(1.06488384e+09f);
    const __m512 c4 = _mm512_set1_ps(-0.0f);
    r1 = _mm512_cvtepi32_ps(_mm512_castps_si512(x));
    r1 = _mm512_fmadd_ps(r1, c0, c1);
    r1 = _mm512_mul_ps(r1, y);
    r1 = _mm512_fmadd_ps(r1, c2, c3);
    r0 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));
    r3 = _mm512_fmadd_ps(x, x, r0);
    r2 = _mm512_fmadd_ps(r0, r3, r2);
    r0 = _mm512_fmadd_ps(c0, r2, r0);
    return r0;
}
#endif

// Balanced (6..12 тактов) [imported from fast_pow_kernels.hpp]
inline float fast_pow_tier2_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.17910758e-07f; // 0x33fd3620
    const float c1 = -125.561424f; // 0xc2fb1f73
    const float c2 = 8459357.0f; // 0x4b01145d
    const float c3 = 1.06488384e+09f; // 0x4e7de35a
    const float c4 = -0.0f; // 0x80000000
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); r1 = static_cast<float>(ia);
    r1 = r1 * c0 + c1;
    r1 = r1 * y;
    r1 = r1 * c2 + c3;
    ir = static_cast<int32_t>(r1); std::memcpy(&r0, &ir, 4);
    r3 = x * x + r0;
    r2 = r0 * r3 + r2;
    r0 = c0 * r2 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier2_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.17910758e-07f);
    const __m256 c1 = _mm256_set1_ps(-125.561424f);
    const __m256 c2 = _mm256_set1_ps(8459357.0f);
    const __m256 c3 = _mm256_set1_ps(1.06488384e+09f);
    const __m256 c4 = _mm256_set1_ps(-0.0f);
    r1 = _mm256_cvtepi32_ps(_mm256_castps_si256(x));
    r1 = _mm256_fmadd_ps(r1, c0, c1);
    r1 = _mm256_mul_ps(r1, y);
    r1 = _mm256_fmadd_ps(r1, c2, c3);
    r0 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));
    r3 = _mm256_fmadd_ps(x, x, r0);
    r2 = _mm256_fmadd_ps(r0, r3, r2);
    r0 = _mm256_fmadd_ps(c0, r2, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier2_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.17910758e-07f);
    const __m512 c1 = _mm512_set1_ps(-125.561424f);
    const __m512 c2 = _mm512_set1_ps(8459357.0f);
    const __m512 c3 = _mm512_set1_ps(1.06488384e+09f);
    const __m512 c4 = _mm512_set1_ps(-0.0f);
    r1 = _mm512_cvtepi32_ps(_mm512_castps_si512(x));
    r1 = _mm512_fmadd_ps(r1, c0, c1);
    r1 = _mm512_mul_ps(r1, y);
    r1 = _mm512_fmadd_ps(r1, c2, c3);
    r0 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));
    r3 = _mm512_fmadd_ps(x, x, r0);
    r2 = _mm512_fmadd_ps(r0, r3, r2);
    r0 = _mm512_fmadd_ps(c0, r2, r0);
    return r0;
}
#endif

// High-Prec (12..22 тактов)
inline float fast_pow_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.18432119e-07f; // 0x33fe54bf
    const float c1 = -126.148643f; // 0xc2fc4c1b
    const float c2 = 8560878.0f; // 0x4b02a0ee
    const float c3 = 1.06433946e+09f; // 0x4e7dc220
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); r1 = static_cast<float>(ia);
    r1 = r1 * c0 + c1;
    r1 = r1 * y + c0;
    r1 = r1 * c2 + c3;
    ir = static_cast<int32_t>(r1); std::memcpy(&r0, &ir, 4);
    r3 = r0 * x + r0;
    r3 = r3 * c0 + r3;
    r3 = x * r3 + r3;
    r0 = r3 * c0 + r0;
    r3 = x * x + r3;
    r2 = r0 * r3 + x;
    r0 = c0 * r2 + r0;
    r3 = 1.0f / x;
    r0 = c0 * r3 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.18432119e-07f);
    const __m256 c1 = _mm256_set1_ps(-126.148643f);
    const __m256 c2 = _mm256_set1_ps(8560878.0f);
    const __m256 c3 = _mm256_set1_ps(1.06433946e+09f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_cvtepi32_ps(_mm256_castps_si256(x));
    r1 = _mm256_fmadd_ps(r1, c0, c1);
    r1 = _mm256_fmadd_ps(r1, y, c0);
    r1 = _mm256_fmadd_ps(r1, c2, c3);
    r0 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));
    r3 = _mm256_fmadd_ps(r0, x, r0);
    r3 = _mm256_fmadd_ps(r3, c0, r3);
    r3 = _mm256_fmadd_ps(x, r3, r3);
    r0 = _mm256_fmadd_ps(r3, c0, r0);
    r3 = _mm256_fmadd_ps(x, x, r3);
    r2 = _mm256_fmadd_ps(r0, r3, x);
    r0 = _mm256_fmadd_ps(c0, r2, r0);
    { auto _e = _mm256_rcp_ps(x); r3 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(x, _e, two)); }
    r0 = _mm256_fmadd_ps(c0, r3, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.18432119e-07f);
    const __m512 c1 = _mm512_set1_ps(-126.148643f);
    const __m512 c2 = _mm512_set1_ps(8560878.0f);
    const __m512 c3 = _mm512_set1_ps(1.06433946e+09f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_cvtepi32_ps(_mm512_castps_si512(x));
    r1 = _mm512_fmadd_ps(r1, c0, c1);
    r1 = _mm512_fmadd_ps(r1, y, c0);
    r1 = _mm512_fmadd_ps(r1, c2, c3);
    r0 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));
    r3 = _mm512_fmadd_ps(r0, x, r0);
    r3 = _mm512_fmadd_ps(r3, c0, r3);
    r3 = _mm512_fmadd_ps(x, r3, r3);
    r0 = _mm512_fmadd_ps(r3, c0, r0);
    r3 = _mm512_fmadd_ps(x, x, r3);
    r2 = _mm512_fmadd_ps(r0, r3, x);
    r0 = _mm512_fmadd_ps(c0, r2, r0);
    { auto _e = _mm512_rcp14_ps(x); r3 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(x, _e, two)); }
    r0 = _mm512_fmadd_ps(c0, r3, r0);
    return r0;
}
#endif

// High-Prec (12..22 тактов) [imported from fast_pow_kernels.hpp]
inline float fast_pow_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.18432119e-07f; // 0x33fe54bf
    const float c1 = -126.148643f; // 0xc2fc4c1b
    const float c2 = 8560878.0f; // 0x4b02a0ee
    const float c3 = 1.06433946e+09f; // 0x4e7dc220
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); r1 = static_cast<float>(ia);
    r1 = r1 * c0 + c1;
    r1 = r1 * y + c0;
    r1 = r1 * c2 + c3;
    ir = static_cast<int32_t>(r1); std::memcpy(&r0, &ir, 4);
    r3 = r0 * x + r0;
    r3 = r3 * c0 + r3;
    r3 = x * r3 + r3;
    r0 = r3 * c0 + r0;
    r3 = x * x + r3;
    r2 = r0 * r3 + x;
    r0 = c0 * r2 + r0;
    r3 = 1.0f / x;
    r0 = c0 * r3 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_pow_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.18432119e-07f);
    const __m256 c1 = _mm256_set1_ps(-126.148643f);
    const __m256 c2 = _mm256_set1_ps(8560878.0f);
    const __m256 c3 = _mm256_set1_ps(1.06433946e+09f);
    const __m256 two = _mm256_set1_ps(2.0f);
    r1 = _mm256_cvtepi32_ps(_mm256_castps_si256(x));
    r1 = _mm256_fmadd_ps(r1, c0, c1);
    r1 = _mm256_fmadd_ps(r1, y, c0);
    r1 = _mm256_fmadd_ps(r1, c2, c3);
    r0 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));
    r3 = _mm256_fmadd_ps(r0, x, r0);
    r3 = _mm256_fmadd_ps(r3, c0, r3);
    r3 = _mm256_fmadd_ps(x, r3, r3);
    r0 = _mm256_fmadd_ps(r3, c0, r0);
    r3 = _mm256_fmadd_ps(x, x, r3);
    r2 = _mm256_fmadd_ps(r0, r3, x);
    r0 = _mm256_fmadd_ps(c0, r2, r0);
    { auto _e = _mm256_rcp_ps(x); r3 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(x, _e, two)); }
    r0 = _mm256_fmadd_ps(c0, r3, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_pow_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.18432119e-07f);
    const __m512 c1 = _mm512_set1_ps(-126.148643f);
    const __m512 c2 = _mm512_set1_ps(8560878.0f);
    const __m512 c3 = _mm512_set1_ps(1.06433946e+09f);
    const __m512 two = _mm512_set1_ps(2.0f);
    r1 = _mm512_cvtepi32_ps(_mm512_castps_si512(x));
    r1 = _mm512_fmadd_ps(r1, c0, c1);
    r1 = _mm512_fmadd_ps(r1, y, c0);
    r1 = _mm512_fmadd_ps(r1, c2, c3);
    r0 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));
    r3 = _mm512_fmadd_ps(r0, x, r0);
    r3 = _mm512_fmadd_ps(r3, c0, r3);
    r3 = _mm512_fmadd_ps(x, r3, r3);
    r0 = _mm512_fmadd_ps(r3, c0, r0);
    r3 = _mm512_fmadd_ps(x, x, r3);
    r2 = _mm512_fmadd_ps(r0, r3, x);
    r0 = _mm512_fmadd_ps(c0, r2, r0);
    { auto _e = _mm512_rcp14_ps(x); r3 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(x, _e, two)); }
    r0 = _mm512_fmadd_ps(c0, r3, r0);
    return r0;
}
#endif

// High-Prec (12..40 тактов)
inline float fast_pow_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 0.999992192f; // 0x3f7fff7d
    const float c1 = 0.503700554f; // 0x3f00f285
    const float c2 = 0.333229363f; // 0x3eaa9d0a
    const float c3 = 0.212374136f; // 0x3e59789b
    const float c4 = 0.693148255f; // 0x3f31722a
    const float c5 = 1.43964744f; // 0x3fb8465e
    {
        float _v = std::fabs(x);
        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));
        int _e = static_cast<int>((_bits >> 23) & 0xffu);
        if (_v == 0.0f) _e = 0;
        else if (_e == 0) { _v *= 8388608.0f; std::memcpy(&_bits, &_v, sizeof(_bits)); _e = static_cast<int>((_bits >> 23) & 0xffu) - 150; }
        else _e -= 127;
        r1 = static_cast<float>(_e);
    }
    {
        float _v = std::fabs(x);
        std::uint32_t _bits; std::memcpy(&_bits, &_v, sizeof(_bits));
        if (_v == 0.0f) {
            r2 = 0.0f;
        } else {
            if (((_bits >> 23) & 0xffu) == 0) { _v *= 8388608.0f; std::memcpy(&_bits, &_v, sizeof(_bits)); }
            _bits = (_bits & 0x007fffffu) | 0x3f800000u; std::memcpy(&r2, &_bits, sizeof(_bits));
        }
    }
    r3 = r2 - c0;
    r2 = r2 + c0;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2; r2 = 1.0f / _d; }
    r3 = r3 * r2;
    r2 = r3 * r3;
    r0 = r2 * c3 + c2;
    r0 = r2 * r0 + c0;
    r0 = r0 * r3;
    r0 = r0 + r0;
    r0 = r1 * c4 + r0;
    r0 = r0 * y;
    r1 = r0 * c5;
    r1 = std::nearbyint(r1);
    r3 = r1 * c4;
    r3 = r0 - r3;
    r2 = r3 * r3;
    r0 = r3 * c2;
    r0 = r0 * c1;
    r0 = r0 + c1;
    r0 = r0 * r2;
    r0 = r0 + r3;
    r0 = r0 + c0;
    r0 = std::ldexp(r0, static_cast<int>(r1));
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
inline __m256 fast_pow_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(0.999992192f);
    const __m256 c1 = _mm256_set1_ps(0.503700554f);
    const __m256 c2 = _mm256_set1_ps(0.333229363f);
    const __m256 c3 = _mm256_set1_ps(0.212374136f);
    const __m256 c4 = _mm256_set1_ps(0.693148255f);
    const __m256 c5 = _mm256_set1_ps(1.43964744f);
    const __m256 two = _mm256_set1_ps(2.0f);
    {
        const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
        const __m256i _bits = _mm256_castps_si256(_abs);
        const __m256i _field = _mm256_and_si256(_mm256_srli_epi32(_bits, 23), _mm256_set1_epi32(0xff));
        const __m256i _sub = _mm256_cmpeq_epi32(_field, _mm256_setzero_si256());
        const __m256 _scaled = _mm256_blendv_ps(_abs, _mm256_mul_ps(_abs, _mm256_set1_ps(8388608.0f)), _mm256_castsi256_ps(_sub));
        const __m256i _scaled_field = _mm256_and_si256(_mm256_srli_epi32(_mm256_castps_si256(_scaled), 23), _mm256_set1_epi32(0xff));
        __m256i _e = _mm256_sub_epi32(_scaled_field, _mm256_set1_epi32(127));
        _e = _mm256_sub_epi32(_e, _mm256_and_si256(_sub, _mm256_set1_epi32(23)));
        const __m256i _zero = _mm256_cmpeq_epi32(_bits, _mm256_setzero_si256());
        _e = _mm256_andnot_si256(_zero, _e);
        r1 = _mm256_cvtepi32_ps(_e);
    }
    {
        const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
        const __m256i _bits = _mm256_castps_si256(_abs);
        const __m256i _field = _mm256_and_si256(_mm256_srli_epi32(_bits, 23), _mm256_set1_epi32(0xff));
        const __m256i _sub = _mm256_cmpeq_epi32(_field, _mm256_setzero_si256());
        const __m256 _scaled = _mm256_blendv_ps(_abs, _mm256_mul_ps(_abs, _mm256_set1_ps(8388608.0f)), _mm256_castsi256_ps(_sub));
        auto _mant = _mm256_or_si256(_mm256_and_si256(_mm256_castps_si256(_scaled), _mm256_set1_epi32(0x007fffff)), _mm256_set1_epi32(0x3f800000));
        const __m256i _zero = _mm256_cmpeq_epi32(_bits, _mm256_setzero_si256());
        _mant = _mm256_andnot_si256(_zero, _mant);
        r2 = _mm256_castsi256_ps(_mant);
    }
    r3 = _mm256_sub_ps(r2, c0);
    r2 = _mm256_add_ps(r2, c0);
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); r2 = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); }
    r3 = _mm256_mul_ps(r3, r2);
    r2 = _mm256_mul_ps(r3, r3);
    r0 = _mm256_fmadd_ps(r2, c3, c2);
    r0 = _mm256_fmadd_ps(r2, r0, c0);
    r0 = _mm256_mul_ps(r0, r3);
    r0 = _mm256_add_ps(r0, r0);
    r0 = _mm256_fmadd_ps(r1, c4, r0);
    r0 = _mm256_mul_ps(r0, y);
    r1 = _mm256_mul_ps(r0, c5);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm256_mul_ps(r1, c4);
    r3 = _mm256_sub_ps(r0, r3);
    r2 = _mm256_mul_ps(r3, r3);
    r0 = _mm256_mul_ps(r3, c2);
    r0 = _mm256_mul_ps(r0, c1);
    r0 = _mm256_add_ps(r0, c1);
    r0 = _mm256_mul_ps(r0, r2);
    r0 = _mm256_add_ps(r0, r3);
    r0 = _mm256_add_ps(r0, c0);
    { auto _k = _mm256_min_epi32(_mm256_max_epi32(_mm256_cvttps_epi32(r1), _mm256_set1_epi32(-149)), _mm256_set1_epi32(127)); auto _normal = _mm256_cmpgt_epi32(_k, _mm256_set1_epi32(-127)); auto _normal_bits = _mm256_slli_epi32(_mm256_add_epi32(_k, _mm256_set1_epi32(127)), 23); auto _sub_bits = _mm256_sllv_epi32(_mm256_set1_epi32(1), _mm256_add_epi32(_k, _mm256_set1_epi32(149))); auto _scale_bits = _mm256_blendv_epi8(_sub_bits, _normal_bits, _normal); r0 = _mm256_mul_ps(r0, _mm256_castsi256_ps(_scale_bits)); }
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
inline __m512 fast_pow_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(0.999992192f);
    const __m512 c1 = _mm512_set1_ps(0.503700554f);
    const __m512 c2 = _mm512_set1_ps(0.333229363f);
    const __m512 c3 = _mm512_set1_ps(0.212374136f);
    const __m512 c4 = _mm512_set1_ps(0.693148255f);
    const __m512 c5 = _mm512_set1_ps(1.43964744f);
    const __m512 two = _mm512_set1_ps(2.0f);
    {
        const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
        const __mmask16 _zero = _mm512_cmp_ps_mask(_abs, _mm512_setzero_ps(), _CMP_EQ_OQ);
        const __m512 _exponent = _mm512_getexp_ps(_abs);
        r1 = _mm512_mask_mov_ps(_exponent, _zero, _mm512_setzero_ps());
    }
    {
        const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
        const __mmask16 _zero = _mm512_cmp_ps_mask(_abs, _mm512_setzero_ps(), _CMP_EQ_OQ);
        const __m512 _mant = _mm512_getmant_ps(_abs, _MM_MANT_NORM_1_2, _MM_MANT_SIGN_src);
        r2 = _mm512_mask_mov_ps(_mant, _zero, _mm512_setzero_ps());
    }
    r3 = _mm512_sub_ps(r2, c0);
    r2 = _mm512_add_ps(r2, c0);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r3 = _mm512_mul_ps(r3, r2);
    r2 = _mm512_mul_ps(r3, r3);
    r0 = _mm512_fmadd_ps(r2, c3, c2);
    r0 = _mm512_fmadd_ps(r2, r0, c0);
    r0 = _mm512_mul_ps(r0, r3);
    r0 = _mm512_add_ps(r0, r0);
    r0 = _mm512_fmadd_ps(r1, c4, r0);
    r0 = _mm512_mul_ps(r0, y);
    r1 = _mm512_mul_ps(r0, c5);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm512_mul_ps(r1, c4);
    r3 = _mm512_sub_ps(r0, r3);
    r2 = _mm512_mul_ps(r3, r3);
    r0 = _mm512_mul_ps(r3, c2);
    r0 = _mm512_mul_ps(r0, c1);
    r0 = _mm512_add_ps(r0, c1);
    r0 = _mm512_mul_ps(r0, r2);
    r0 = _mm512_add_ps(r0, r3);
    r0 = _mm512_add_ps(r0, c0);
    { auto _k = _mm512_min_epi32(_mm512_max_epi32(_mm512_cvttps_epi32(r1), _mm512_set1_epi32(-149)), _mm512_set1_epi32(127)); auto _normal = _mm512_cmp_epi32_mask(_k, _mm512_set1_epi32(-127), _MM_CMPINT_GT); auto _normal_bits = _mm512_slli_epi32(_mm512_add_epi32(_k, _mm512_set1_epi32(127)), 23); auto _sub_bits = _mm512_sllv_epi32(_mm512_set1_epi32(1), _mm512_add_epi32(_k, _mm512_set1_epi32(149))); auto _scale_bits = _mm512_mask_blend_epi32(_normal, _sub_bits, _normal_bits); r0 = _mm512_mul_ps(r0, _mm512_castsi512_ps(_scale_bits)); }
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
