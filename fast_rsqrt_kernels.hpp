// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 3.5 | Mean Err: 1.6838204921503366% | Max Err: 3.0437597703051287%
inline float fast_rsqrt_tier1_scalar(float x) noexcept {
    float r0 = x;
    const float c3 = -20757044.0f; // 0xcb9e5d1a
    const float c4 = 3.59121843e+09f; // 0x4f560da5
    int32_t ia, ib, ir;
    std::memcpy(&ia, &x, 4); std::memcpy(&ib, &c4, 4); ir = ib - (ia >> 1); std::memcpy(&r0, &ir, 4);
    r0 = r0 * c4 + r0;
    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_rsqrt_tier1_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    const __m256 c3 = _mm256_set1_ps(-20757044.0f);
    const __m256 c4 = _mm256_set1_ps(3.59121843e+09f);
    r0 = _mm256_castsi256_ps(_mm256_sub_epi32(_mm256_castps_si256(c4), _mm256_srai_epi32(_mm256_castps_si256(x), 1)));
    r0 = _mm256_fmadd_ps(r0, c4, r0);
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_rsqrt_tier1_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    const __m512 c3 = _mm512_set1_ps(-20757044.0f);
    const __m512 c4 = _mm512_set1_ps(3.59121843e+09f);
    r0 = _mm512_castsi512_ps(_mm512_sub_epi32(_mm512_castps_si512(c4), _mm512_srai_epi32(_mm512_castps_si512(x), 1)));
    r0 = _mm512_fmadd_ps(r0, c4, r0);
    return r0;
}
#endif
