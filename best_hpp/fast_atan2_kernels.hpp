// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// High-Prec (12..22 тактов) | Cycles: 13 | Mean: 7.2774106628312442e-06 abs | Max: 1.1682510375976562e-05 abs | Domain: x, y in [-10, 10]
inline float fast_atan2_tier3_scalar(float x, float y) noexcept {
    float r0 = x;
    {
        const float _ax = std::fabs(x);
        const float _ay = std::fabs(y);
        const float _lo = std::fmin(_ax, _ay);
        const float _hi = std::fmax(_ax, _ay);
        const float _ratio = _lo / (_hi + 1.0e-30f);
        const float _z = _ratio * _ratio;
        const float _p = 0.9998660f + _z * (-0.3302995f + _z * (0.1801410f + _z * (-0.0851330f + _z * 0.0208351f)));
        float _angle = _ratio * _p;
        if (_ay > _ax) _angle = 1.5707963267948966f - _angle;
        if (std::signbit(x)) _angle = 3.141592653589793f - _angle;
        if (std::signbit(y)) _angle = -_angle;
        r0 = _angle;
    }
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
inline __m256 fast_atan2_tier3_avx2(__m256 x, __m256 y) noexcept {
    __m256 r0 = x;
    { const __m256 _ax = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x); const __m256 _ay = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), y); const __m256 _lo = _mm256_min_ps(_ax, _ay); const __m256 _hi = _mm256_max_ps(_ax, _ay); const __m256 _den = _mm256_add_ps(_hi, _mm256_set1_ps(1.0e-30f)); auto _e = _mm256_rcp_ps(_den); const __m256 _two = _mm256_set1_ps(2.0f); _e = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_den, _e, _two)); const __m256 _t = _mm256_mul_ps(_lo, _e); const __m256 _z = _mm256_mul_ps(_t, _t); auto _p = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.0208351f), _mm256_set1_ps(-0.0851330f)); _p = _mm256_fmadd_ps(_p, _z, _mm256_set1_ps(0.1801410f)); _p = _mm256_fmadd_ps(_p, _z, _mm256_set1_ps(-0.3302995f)); _p = _mm256_fmadd_ps(_p, _z, _mm256_set1_ps(0.9998660f)); auto _angle = _mm256_mul_ps(_t, _p); const __m256 _swap = _mm256_cmp_ps(_ay, _ax, _CMP_GT_OQ); const __m256 _swapped = _mm256_sub_ps(_mm256_set1_ps(1.5707963267948966f), _angle); _angle = _mm256_blendv_ps(_angle, _swapped, _swap); const __m256i _xbits = _mm256_castps_si256(x); const __m256i _ybits = _mm256_castps_si256(y); const __m256i _zero = _mm256_setzero_si256(); const __m256 _xneg = _mm256_castsi256_ps(_mm256_cmpgt_epi32(_zero, _xbits)); const __m256 _yneg = _mm256_castsi256_ps(_mm256_cmpgt_epi32(_zero, _ybits)); const __m256 _left = _mm256_sub_ps(_mm256_set1_ps(3.141592653589793f), _angle); _angle = _mm256_blendv_ps(_angle, _left, _xneg); auto _sign = _mm256_and_ps(_yneg, _mm256_set1_ps(-0.0f)); r0 = _mm256_xor_ps(_angle, _sign); }
    return r0;
}
#endif

#if defined(__AVX512F__)
inline __m512 fast_atan2_tier3_avx512(__m512 x, __m512 y) noexcept {
    __m512 r0 = x;
    { const __m512 _ax = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x); const __m512 _ay = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), y); const __m512 _lo = _mm512_min_ps(_ax, _ay); const __m512 _hi = _mm512_max_ps(_ax, _ay); const __m512 _den = _mm512_add_ps(_hi, _mm512_set1_ps(1.0e-30f)); auto _e = _mm512_rcp14_ps(_den); const __m512 _two = _mm512_set1_ps(2.0f); _e = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_den, _e, _two)); const __m512 _t = _mm512_mul_ps(_lo, _e); const __m512 _z = _mm512_mul_ps(_t, _t); auto _p = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.0208351f), _mm512_set1_ps(-0.0851330f)); _p = _mm512_fmadd_ps(_p, _z, _mm512_set1_ps(0.1801410f)); _p = _mm512_fmadd_ps(_p, _z, _mm512_set1_ps(-0.3302995f)); _p = _mm512_fmadd_ps(_p, _z, _mm512_set1_ps(0.9998660f)); auto _angle = _mm512_mul_ps(_t, _p); const __mmask16 _swap = _mm512_cmp_ps_mask(_ay, _ax, _CMP_GT_OQ); const __m512 _swapped = _mm512_sub_ps(_mm512_set1_ps(1.5707963267948966f), _angle); _angle = _mm512_mask_blend_ps(_swap, _angle, _swapped); const __m512i _xbits = _mm512_castps_si512(x); const __m512i _ybits = _mm512_castps_si512(y); const __mmask16 _xneg = _mm512_cmp_epi32_mask(_xbits, _mm512_setzero_si512(), _MM_CMPINT_LT); const __mmask16 _yneg = _mm512_cmp_epi32_mask(_ybits, _mm512_setzero_si512(), _MM_CMPINT_LT); const __m512 _left = _mm512_sub_ps(_mm512_set1_ps(3.141592653589793f), _angle); _angle = _mm512_mask_blend_ps(_xneg, _angle, _left); const __m512 _sign = _mm512_castsi512_ps(_mm512_maskz_mov_epi32(_yneg, _mm512_set1_epi32(-2147483647 - 1))); r0 = _mm512_xor_ps(_angle, _sign); }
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
