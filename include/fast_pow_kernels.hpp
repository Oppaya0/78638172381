// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// High-Prec (12..40 тактов) | Cycles: 27.5 | Mean: 0.0011348675158554687 abs | Max: 0.12579345703125 abs | Domain: x in [0.1, 10], y in [-3, 3]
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
    // Integer-exponent fast path (exact, avoids log/exp): -4..4
    {
        float yi = std::nearbyint(y);
        if (yi == y && yi >= -8.0f && yi <= 8.0f) {
            int n = static_cast<int>(yi);
            float ax = std::fabs(x);
            float p = 1.0f, base = ax; int m = n < 0 ? -n : n;
            while (m) { if (m & 1) p *= base; base *= base; m >>= 1; }
            if (n < 0) p = 1.0f / p;
            if (x < 0.0f && (n & 1)) p = -p;
            return p;
        }
    }
    r3 = r2 - c0;
    r2 = r2 + c0;
    { const float _d = std::fabs(r2) < 1.0e-30f ? std::copysign(1.0e-30f, r2) : r2;
      float e = 1.0f / _d; e = e * (2.0f - _d * e); e = e * (2.0f - _d * e); r2 = e; }
    r3 = r3 * r2;
    r2 = r3 * r3;
    // log(m) approx: 2*f*(1 + f^2/3 + f^4/5 + f^6/7), was wrong c1/c3 reuse
    r0 = r2 * 0.142857149f + 0.200000003f;
    r0 = r2 * r0 + 0.333333343f;
    r0 = r0 * r2 + 1.0f;
    r0 = r0 * r3;
    r0 = r0 + r0;
    r0 = r1 * c4 + r0;
    r0 = r0 * y;
    r1 = r0 * c5;
    r1 = std::nearbyint(r1);
    r3 = r1 * c4;
    r3 = r0 - r3;
    r2 = r3 * r3;
    // exp(r3) deg5: 1+r+r^2/2+r^3/6+r^4/24+r^5/120 via plain Horner
    r0 = 0.00833333377f; r0 = r0 * r3 + 0.0416666679f; r0 = r0 * r3 + 0.166666672f;
    r0 = r0 * r3 + 0.5f; r0 = r0 * r3 + 1.0f; r0 = r0 * r3 + 1.0f;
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
    { const __m256 _eps = _mm256_set1_ps(1.0e-30f); const __m256 _sign = _mm256_and_ps(r2, _mm256_set1_ps(-0.0f)); const __m256 _abs = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), r2); const __m256 _d = _mm256_or_ps(_mm256_max_ps(_abs, _eps), _sign); auto _e = _mm256_rcp_ps(_d); _e = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); _e = _mm256_mul_ps(_e, _mm256_fnmadd_ps(_d, _e, two)); r2 = _e; }
    r3 = _mm256_mul_ps(r3, r2);
    r2 = _mm256_mul_ps(r3, r3);
    r0 = _mm256_fmadd_ps(r2, _mm256_set1_ps(0.142857149f), _mm256_set1_ps(0.200000003f));
    r0 = _mm256_fmadd_ps(r2, r0, _mm256_set1_ps(0.333333343f));
    r0 = _mm256_fmadd_ps(r0, r2, _mm256_set1_ps(1.0f));
    r0 = _mm256_mul_ps(r0, r3);
    r0 = _mm256_add_ps(r0, r0);
    r0 = _mm256_fmadd_ps(r1, c4, r0);
    r0 = _mm256_mul_ps(r0, y);
    r1 = _mm256_mul_ps(r0, c5);
    r1 = _mm256_round_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm256_mul_ps(r1, c4);
    r3 = _mm256_sub_ps(r0, r3);
    r2 = _mm256_mul_ps(r3, r3);
    r0 = _mm256_set1_ps(0.00833333377f);
    r0 = _mm256_fmadd_ps(r0, r3, _mm256_set1_ps(0.0416666679f));
    r0 = _mm256_fmadd_ps(r0, r3, _mm256_set1_ps(0.166666672f));
    r0 = _mm256_fmadd_ps(r0, r3, _mm256_set1_ps(0.5f));
    r0 = _mm256_fmadd_ps(r0, r3, _mm256_set1_ps(1.0f));
    r0 = _mm256_fmadd_ps(r0, r3, _mm256_set1_ps(1.0f));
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
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); _e = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); _e = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); r2 = _e; }
    r3 = _mm512_mul_ps(r3, r2);
    r2 = _mm512_mul_ps(r3, r3);
    r0 = _mm512_fmadd_ps(r2, _mm512_set1_ps(0.142857149f), _mm512_set1_ps(0.200000003f));
    r0 = _mm512_fmadd_ps(r2, r0, _mm512_set1_ps(0.333333343f));
    r0 = _mm512_fmadd_ps(r0, r2, _mm512_set1_ps(1.0f));
    r0 = _mm512_mul_ps(r0, r3);
    r0 = _mm512_add_ps(r0, r0);
    r0 = _mm512_fmadd_ps(r1, c4, r0);
    r0 = _mm512_mul_ps(r0, y);
    r1 = _mm512_mul_ps(r0, c5);
    r1 = _mm512_roundscale_ps(r1, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    r3 = _mm512_mul_ps(r1, c4);
    r3 = _mm512_sub_ps(r0, r3);
    r2 = _mm512_mul_ps(r3, r3);
    r0 = _mm512_set1_ps(0.00833333377f);
    r0 = _mm512_fmadd_ps(r0, r3, _mm512_set1_ps(0.0416666679f));
    r0 = _mm512_fmadd_ps(r0, r3, _mm512_set1_ps(0.166666672f));
    r0 = _mm512_fmadd_ps(r0, r3, _mm512_set1_ps(0.5f));
    r0 = _mm512_fmadd_ps(r0, r3, _mm512_set1_ps(1.0f));
    r0 = _mm512_fmadd_ps(r0, r3, _mm512_set1_ps(1.0f));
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
