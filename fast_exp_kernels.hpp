// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Ultra-Fast (<= 6 тактов) | Cycles: 5.5 | Mean Err: 49.237969999999997% | Max Err: 97.797389999999993%
inline float fast_exp_tier1_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = -0.0765242949f; // 0xbd9cb8c5

    const float c1 = 0.040959239f; // 0x3d27c4e0

    const float c3 = -1.53775465f; // 0xbfc4d525

    int32_t ia, ib, ir;

    r1 = x * c0 + c3;

    ir = static_cast<int32_t>(r1); std::memcpy(&r3, &ir, 4);

    r0 = r3 * c1;

    r0 = r1 * r0 + r0;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_exp_tier1_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(-0.0765242949f);

    const __m256 c1 = _mm256_set1_ps(0.040959239f);

    const __m256 c3 = _mm256_set1_ps(-1.53775465f);

    r1 = _mm256_fmadd_ps(x, c0, c3);

    r3 = _mm256_castsi256_ps(_mm256_cvtps_epi32(r1));

    r0 = _mm256_mul_ps(r3, c1);

    r0 = _mm256_fmadd_ps(r1, r0, r0);

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_exp_tier1_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(-0.0765242949f);

    const __m512 c1 = _mm512_set1_ps(0.040959239f);

    const __m512 c3 = _mm512_set1_ps(-1.53775465f);

    r1 = _mm512_fmadd_ps(x, c0, c3);

    r3 = _mm512_castsi512_ps(_mm512_cvtps_epi32(r1));

    r0 = _mm512_mul_ps(r3, c1);

    r0 = _mm512_fmadd_ps(r1, r0, r0);

    return r0;
}
#endif

// Balanced (6..12 тактов) | Cycles: 11 | Mean Err: 3.6658599999999999% | Max Err: 19.454599999999999%
inline float fast_exp_tier2_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = 5.24875927f; // 0x40a7f5d6

    const float c1 = 288353536f; // 0x4d897f68

    const float c2 = 0.56701839f; // 0x3f11281e

    const float c3 = 1.42127872e+09f; // 0x4ea96dfc

    const float c4 = 6.89126027e-05f; // 0x3890852c

    const float c5 = 1.28304973e+09f; // 0x4e98f392

    r0 = x * c2 + c0;

    r3 = r0 * c5 + c1;

    r0 = c4 * r0 + r1;

    r2 = r3 * r0;

    r1 = r2 * c4 + c0;

    r0 = r0 * r1 + c4;

    r1 = r1 * r0 + c2;

    r0 = r1 * r0;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_exp_tier2_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(5.24875927f);

    const __m256 c1 = _mm256_set1_ps(288353536f);

    const __m256 c2 = _mm256_set1_ps(0.56701839f);

    const __m256 c3 = _mm256_set1_ps(1.42127872e+09f);

    const __m256 c4 = _mm256_set1_ps(6.89126027e-05f);

    const __m256 c5 = _mm256_set1_ps(1.28304973e+09f);

    r0 = _mm256_fmadd_ps(x, c2, c0);

    r3 = _mm256_fmadd_ps(r0, c5, c1);

    r0 = _mm256_fmadd_ps(c4, r0, r1);

    r2 = _mm256_mul_ps(r3, r0);

    r1 = _mm256_fmadd_ps(r2, c4, c0);

    r0 = _mm256_fmadd_ps(r0, r1, c4);

    r1 = _mm256_fmadd_ps(r1, r0, c2);

    r0 = _mm256_mul_ps(r1, r0);

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_exp_tier2_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(5.24875927f);

    const __m512 c1 = _mm512_set1_ps(288353536f);

    const __m512 c2 = _mm512_set1_ps(0.56701839f);

    const __m512 c3 = _mm512_set1_ps(1.42127872e+09f);

    const __m512 c4 = _mm512_set1_ps(6.89126027e-05f);

    const __m512 c5 = _mm512_set1_ps(1.28304973e+09f);

    r0 = _mm512_fmadd_ps(x, c2, c0);

    r3 = _mm512_fmadd_ps(r0, c5, c1);

    r0 = _mm512_fmadd_ps(c4, r0, r1);

    r2 = _mm512_mul_ps(r3, r0);

    r1 = _mm512_fmadd_ps(r2, c4, c0);

    r0 = _mm512_fmadd_ps(r0, r1, c4);

    r1 = _mm512_fmadd_ps(r1, r0, c2);

    r0 = _mm512_mul_ps(r1, r0);

    return r0;
}
#endif

// High-Prec (12..20 тактов) | Cycles: 12.5 | Mean Err: 2.8774999999999999% | Max Err: 14.167249999999999%
inline float fast_exp_tier3_scalar(float x) noexcept {

    float r0 = x;

    float r1 = 0.0f;

    float r2 = 0.0f;

    float r3 = 0.0f;

    const float c0 = 5.18911219f; // 0x40a60d35

    const float c1 = 354375712f; // 0x4da8fac1

    const float c2 = 0.566955149f; // 0x3f1123f9

    const float c3 = -1.12966272e+09f; // 0xce86aa92

    const float c4 = 6.84370898e-05f; // 0x388f85e2

    const float c5 = 1.38352794e+09f; // 0x4ea4edec

    r0 = x * c2 + c0;

    r3 = r0 * c5 + c1;

    r0 = c4 * r0 + r1;

    r2 = r3 * r0;

    r1 = r2 * c4 + c0;

    r0 = r0 * r1 + c4;

    r1 = r2 * c4;

    r1 = r1 * r0 + c2;

    r0 = r1 * r0 + c4;

    return r0;
}

#if defined(__AVX2__)
inline __m256 fast_exp_tier3_avx2(__m256 x) noexcept {

    __m256 r0 = x;

    __m256 r1 = _mm256_setzero_ps();

    __m256 r2 = _mm256_setzero_ps();

    __m256 r3 = _mm256_setzero_ps();

    const __m256 c0 = _mm256_set1_ps(5.18911219f);

    const __m256 c1 = _mm256_set1_ps(354375712f);

    const __m256 c2 = _mm256_set1_ps(0.566955149f);

    const __m256 c3 = _mm256_set1_ps(-1.12966272e+09f);

    const __m256 c4 = _mm256_set1_ps(6.84370898e-05f);

    const __m256 c5 = _mm256_set1_ps(1.38352794e+09f);

    r0 = _mm256_fmadd_ps(x, c2, c0);

    r3 = _mm256_fmadd_ps(r0, c5, c1);

    r0 = _mm256_fmadd_ps(c4, r0, r1);

    r2 = _mm256_mul_ps(r3, r0);

    r1 = _mm256_fmadd_ps(r2, c4, c0);

    r0 = _mm256_fmadd_ps(r0, r1, c4);

    r1 = _mm256_mul_ps(r2, c4);

    r1 = _mm256_fmadd_ps(r1, r0, c2);

    r0 = _mm256_fmadd_ps(r1, r0, c4);

    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_exp_tier3_avx512(__m512 x) noexcept {

    __m512 r0 = x;

    __m512 r1 = _mm512_setzero_ps();

    __m512 r2 = _mm512_setzero_ps();

    __m512 r3 = _mm512_setzero_ps();

    const __m512 c0 = _mm512_set1_ps(5.18911219f);

    const __m512 c1 = _mm512_set1_ps(354375712f);

    const __m512 c2 = _mm512_set1_ps(0.566955149f);

    const __m512 c3 = _mm512_set1_ps(-1.12966272e+09f);

    const __m512 c4 = _mm512_set1_ps(6.84370898e-05f);

    const __m512 c5 = _mm512_set1_ps(1.38352794e+09f);

    r0 = _mm512_fmadd_ps(x, c2, c0);

    r3 = _mm512_fmadd_ps(r0, c5, c1);

    r0 = _mm512_fmadd_ps(c4, r0, r1);

    r2 = _mm512_mul_ps(r3, r0);

    r1 = _mm512_fmadd_ps(r2, c4, c0);

    r0 = _mm512_fmadd_ps(r0, r1, c4);

    r1 = _mm512_mul_ps(r2, c4);

    r1 = _mm512_fmadd_ps(r1, r0, c2);

    r0 = _mm512_fmadd_ps(r1, r0, c4);

    return r0;
}
#endif
