// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// Balanced (6..12 тактов) | Cycles: 8 | Mean: 2.7913763681453929e-08 abs | Max: 1.1920928955078125e-07 abs
inline void fast_sin_cos_tier2_scalar(float x, float* out_sin, float* out_cos) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    {
        const int _q = static_cast<int>(std::nearbyint(x * 0.63661977236758134308f));
        const float _r = x - static_cast<float>(_q) * 1.57079632679489661923f;
        const float _z = _r * _r;
        const float _s = _r * (1.0f + _z * (-0.16666666666666666667f + _z * (0.00833333333333333333f + _z * (-0.00019841269841269841f + _z * 0.00000275573192239859f))));
        const float _c = 1.0f + _z * (-0.5f + _z * (0.04166666666666666667f + _z * (-0.00138888888888888889f + _z * 0.00002480158730158730f)));
        switch (static_cast<unsigned>(_q) & 3u) {
        case 0u: r0 = _s; r1 = _c; break;
        case 1u: r0 = _c; r1 = -_s; break;
        case 2u: r0 = -_s; r1 = -_c; break;
        default: r0 = -_c; r1 = _s; break;
        }
    }
    *out_sin = r0; *out_cos = r1;
    return;
}

#if defined(__AVX2__)
inline void fast_sin_cos_tier2_avx2(__m256 x, __m256* out_sin, __m256* out_cos) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    {
        const __m256 _q = _mm256_round_ps(_mm256_mul_ps(x, _mm256_set1_ps(0.63661977236758134308f)), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        const __m256i _qi = _mm256_cvtps_epi32(_q);
        const __m256 _r = _mm256_fnmadd_ps(_q, _mm256_set1_ps(1.57079632679489661923f), x);
        const __m256 _z = _mm256_mul_ps(_r, _r);
        __m256 _s = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.00000275573192239859f), _mm256_set1_ps(-0.00019841269841269841f));
        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(0.00833333333333333333f));
        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(-0.16666666666666666667f));
        _s = _mm256_fmadd_ps(_s, _z, _mm256_set1_ps(1.0f));
        _s = _mm256_mul_ps(_s, _r);
        __m256 _c = _mm256_fmadd_ps(_z, _mm256_set1_ps(0.00002480158730158730f), _mm256_set1_ps(-0.00138888888888888889f));
        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(0.04166666666666666667f));
        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(-0.5f));
        _c = _mm256_fmadd_ps(_c, _z, _mm256_set1_ps(1.0f));
        const __m256i _qmod = _mm256_and_si256(_qi, _mm256_set1_epi32(3));
        const __m256 _q1 = _mm256_castsi256_ps(_mm256_cmpeq_epi32(_qmod, _mm256_set1_epi32(1)));
        const __m256 _q2 = _mm256_castsi256_ps(_mm256_cmpeq_epi32(_qmod, _mm256_set1_epi32(2)));
        const __m256 _q3 = _mm256_castsi256_ps(_mm256_cmpeq_epi32(_qmod, _mm256_set1_epi32(3)));
        __m256 _sin = _mm256_blendv_ps(_s, _c, _q1);
        _sin = _mm256_blendv_ps(_sin, _mm256_sub_ps(_mm256_setzero_ps(), _s), _q2);
        _sin = _mm256_blendv_ps(_sin, _mm256_sub_ps(_mm256_setzero_ps(), _c), _q3);
        __m256 _cos = _mm256_blendv_ps(_c, _mm256_sub_ps(_mm256_setzero_ps(), _s), _q1);
        _cos = _mm256_blendv_ps(_cos, _mm256_sub_ps(_mm256_setzero_ps(), _c), _q2);
        _cos = _mm256_blendv_ps(_cos, _s, _q3);
        r0 = _sin; r1 = _cos;
    }
    *out_sin = r0; *out_cos = r1;
    return;
}
#endif

#if defined(__AVX512F__)
inline void fast_sin_cos_tier2_avx512(__m512 x, __m512* out_sin, __m512* out_cos) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    {
        const __m512 _q = _mm512_roundscale_ps(_mm512_mul_ps(x, _mm512_set1_ps(0.63661977236758134308f)), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
        const __m512i _qi = _mm512_cvtps_epi32(_q);
        const __m512 _r = _mm512_fnmadd_ps(_q, _mm512_set1_ps(1.57079632679489661923f), x);
        const __m512 _z = _mm512_mul_ps(_r, _r);
        __m512 _s = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.00000275573192239859f), _mm512_set1_ps(-0.00019841269841269841f));
        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(0.00833333333333333333f));
        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(-0.16666666666666666667f));
        _s = _mm512_fmadd_ps(_s, _z, _mm512_set1_ps(1.0f));
        _s = _mm512_mul_ps(_s, _r);
        __m512 _c = _mm512_fmadd_ps(_z, _mm512_set1_ps(0.00002480158730158730f), _mm512_set1_ps(-0.00138888888888888889f));
        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(0.04166666666666666667f));
        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(-0.5f));
        _c = _mm512_fmadd_ps(_c, _z, _mm512_set1_ps(1.0f));
        const __m512i _qmod = _mm512_and_si512(_qi, _mm512_set1_epi32(3));
        const __mmask16 _q1 = _mm512_cmpeq_epi32_mask(_qmod, _mm512_set1_epi32(1));
        const __mmask16 _q2 = _mm512_cmpeq_epi32_mask(_qmod, _mm512_set1_epi32(2));
        const __mmask16 _q3 = _mm512_cmpeq_epi32_mask(_qmod, _mm512_set1_epi32(3));
        __m512 _sin = _mm512_mask_blend_ps(_q1, _s, _c);
        _sin = _mm512_mask_blend_ps(_q2, _sin, _mm512_sub_ps(_mm512_setzero_ps(), _s));
        _sin = _mm512_mask_blend_ps(_q3, _sin, _mm512_sub_ps(_mm512_setzero_ps(), _c));
        __m512 _cos = _mm512_mask_blend_ps(_q1, _c, _mm512_sub_ps(_mm512_setzero_ps(), _s));
        _cos = _mm512_mask_blend_ps(_q2, _cos, _mm512_sub_ps(_mm512_setzero_ps(), _c));
        _cos = _mm512_mask_blend_ps(_q3, _cos, _s);
        r0 = _sin; r1 = _cos;
    }
    *out_sin = r0; *out_cos = r1;
    return;
}
#endif
