// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// High-Prec (12..22 тактов) | Cycles: 17.5 | Mean Err: 8.4231129671995076e-06% | Max Err: 4.6272661891559323e-05% | Domain: x in [0, 100]
inline float fast_gravity_falloff_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.33743033e+19f; // 0x5f399b12
    const float c1 = -0.499974877f; // 0xbefffcb5
    const float c2 = 1.5f; // 0x3fc00000
    const float c3 = 0.00999999885f; // 0x3c23d709
    const float c4 = -0.5f; // 0xbf000000
    std::int32_t ia, ib, ir;
    r1 = x + c3;
    {
        std::int32_t _ia, _ib; std::memcpy(&_ia, &r1, sizeof(_ia)); std::memcpy(&_ib, &c0, sizeof(_ib));
        std::uint32_t _bits = static_cast<std::uint32_t>(_ib) - static_cast<std::uint32_t>(_ia >> 1);
        if ((_bits & 0x7f800000u) == 0x7f800000u)
            _bits = (_bits & 0x80000000u) | 0x7f7fffffu;
        std::memcpy(&r0, &_bits, sizeof(_bits));
    }
    r2 = r1 * c1;
    r3 = r0 * r0;
    r3 = r3 * r2 + c2;
    r0 = r0 * r3;
    r3 = r0 * r0;
    r3 = r3 * r2 + c2;
    r0 = r0 * r3;
    r2 = r1 * c4;
    r3 = r0 * r0;
    r3 = r3 * r2 + c2;
    r0 = r0 * r3;
    r1 = r0 * r0;
    r0 = r1 * r0;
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
inline __m256 fast_gravity_falloff_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.33743033e+19f);
    const __m256 c1 = _mm256_set1_ps(-0.499974877f);
    const __m256 c2 = _mm256_set1_ps(1.5f);
    const __m256 c3 = _mm256_set1_ps(0.00999999885f);
    const __m256 c4 = _mm256_set1_ps(-0.5f);
    r1 = _mm256_add_ps(x, c3);
    {
        auto _bits = _mm256_sub_epi32(_mm256_castps_si256(c0), _mm256_srai_epi32(_mm256_castps_si256(r1), 1));
        auto _bad = _mm256_cmpeq_epi32(   _mm256_and_si256(_bits, _mm256_set1_epi32(0x7f800000)),    _mm256_set1_epi32(0x7f800000));
        auto _finite = _mm256_or_si256(   _mm256_and_si256(_bits, _mm256_set1_epi32(-2147483647 - 1)),    _mm256_set1_epi32(0x7f7fffff));
        _bits = _mm256_blendv_epi8(_bits, _finite, _bad);
        r0 = _mm256_castsi256_ps(_bits);
    }
    r2 = _mm256_mul_ps(r1, c1);
    r3 = _mm256_mul_ps(r0, r0);
    r3 = _mm256_fmadd_ps(r3, r2, c2);
    r0 = _mm256_mul_ps(r0, r3);
    r3 = _mm256_mul_ps(r0, r0);
    r3 = _mm256_fmadd_ps(r3, r2, c2);
    r0 = _mm256_mul_ps(r0, r3);
    r2 = _mm256_mul_ps(r1, c4);
    r3 = _mm256_mul_ps(r0, r0);
    r3 = _mm256_fmadd_ps(r3, r2, c2);
    r0 = _mm256_mul_ps(r0, r3);
    r1 = _mm256_mul_ps(r0, r0);
    r0 = _mm256_mul_ps(r1, r0);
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
inline __m512 fast_gravity_falloff_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.33743033e+19f);
    const __m512 c1 = _mm512_set1_ps(-0.499974877f);
    const __m512 c2 = _mm512_set1_ps(1.5f);
    const __m512 c3 = _mm512_set1_ps(0.00999999885f);
    const __m512 c4 = _mm512_set1_ps(-0.5f);
    r1 = _mm512_add_ps(x, c3);
    {
        auto _bits = _mm512_sub_epi32(_mm512_castps_si512(c0), _mm512_srai_epi32(_mm512_castps_si512(r1), 1));
        auto _bad = _mm512_cmpeq_epi32_mask(   _mm512_and_si512(_bits, _mm512_set1_epi32(0x7f800000)),    _mm512_set1_epi32(0x7f800000));
        auto _finite = _mm512_or_si512(   _mm512_and_si512(_bits, _mm512_set1_epi32(-2147483647 - 1)),    _mm512_set1_epi32(0x7f7fffff));
        _bits = _mm512_mask_blend_epi32(_bad, _bits, _finite);
        r0 = _mm512_castsi512_ps(_bits);
    }
    r2 = _mm512_mul_ps(r1, c1);
    r3 = _mm512_mul_ps(r0, r0);
    r3 = _mm512_fmadd_ps(r3, r2, c2);
    r0 = _mm512_mul_ps(r0, r3);
    r3 = _mm512_mul_ps(r0, r0);
    r3 = _mm512_fmadd_ps(r3, r2, c2);
    r0 = _mm512_mul_ps(r0, r3);
    r2 = _mm512_mul_ps(r1, c4);
    r3 = _mm512_mul_ps(r0, r0);
    r3 = _mm512_fmadd_ps(r3, r2, c2);
    r0 = _mm512_mul_ps(r0, r3);
    r1 = _mm512_mul_ps(r0, r0);
    r0 = _mm512_mul_ps(r1, r0);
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
