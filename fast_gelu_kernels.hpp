// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 0.5 | Mean Err: 52.423969999999997% | Max Err: 100%
inline float fast_gelu_tier1_scalar(float x) noexcept {

    float r0 = x;

    const float c2 = 0.952176869f; // 0x3f73c1dd

    const float c4 = 8.64316415e+18f; // 0x5eefe560

    r0 = x > 0.0f ? x : 0.0f;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_gelu_tier1_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    const __m256 c2 = _mm256_set1_ps(0.952176869f);

    const __m256 c4 = _mm256_set1_ps(8.64316415e+18f);

    r0 = _mm256_max_ps(x, _mm256_setzero_ps());

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_gelu_tier1_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    const __m512 c2 = _mm512_set1_ps(0.952176869f);

    const __m512 c4 = _mm512_set1_ps(8.64316415e+18f);

    r0 = _mm512_max_ps(x, _mm512_setzero_ps());

    return r0;
}
#endif
