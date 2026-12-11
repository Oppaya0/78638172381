// Hall-of-Fame kernels
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

// High-Prec (12..22 тактов) | Cycles: 14 | Mean Err: 3.280227593166291e-05% | Max Err: 0.0016041270981982446%
inline float fast_log_tier3_scalar(float x) noexcept {
    float r0 = x;
    float r1 = 0.0f;
    float r2 = 0.0f;
    float r3 = 0.0f;
    const float c0 = 1.00000131f; // 0x3f80000b
    const float c1 = 1.9999994f; // 0x3ffffffb
    const float c2 = 0.333334714f; // 0x3eaaaad9
    const float c3 = 0.214470804f; // 0x3e5b9e3c
    const float c4 = 0.693147182f; // 0x3f317218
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
    r0 = r0 * c1;
    r0 = r1 * c4 + r0;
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
inline __m256 fast_log_tier3_avx2(__m256 x) noexcept {
    __m256 r0 = x;
    __m256 r1 = _mm256_setzero_ps();
    __m256 r2 = _mm256_setzero_ps();
    __m256 r3 = _mm256_setzero_ps();
    const __m256 c0 = _mm256_set1_ps(1.00000131f);
    const __m256 c1 = _mm256_set1_ps(1.9999994f);
    const __m256 c2 = _mm256_set1_ps(0.333334714f);
    const __m256 c3 = _mm256_set1_ps(0.214470804f);
    const __m256 c4 = _mm256_set1_ps(0.693147182f);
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
    r0 = _mm256_mul_ps(r0, c1);
    r0 = _mm256_fmadd_ps(r1, c4, r0);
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
inline __m512 fast_log_tier3_avx512(__m512 x) noexcept {
    __m512 r0 = x;
    __m512 r1 = _mm512_setzero_ps();
    __m512 r2 = _mm512_setzero_ps();
    __m512 r3 = _mm512_setzero_ps();
    const __m512 c0 = _mm512_set1_ps(1.00000131f);
    const __m512 c1 = _mm512_set1_ps(1.9999994f);
    const __m512 c2 = _mm512_set1_ps(0.333334714f);
    const __m512 c3 = _mm512_set1_ps(0.214470804f);
    const __m512 c4 = _mm512_set1_ps(0.693147182f);
    const __m512 two = _mm512_set1_ps(2.0f);
    {
        const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
        const __m512i _bits = _mm512_castps_si512(_abs);
        const __m512i _field = _mm512_and_si512(_mm512_srli_epi32(_bits, 23), _mm512_set1_epi32(0xff));
        const __mmask16 _sub = _mm512_cmpeq_epi32_mask(_field, _mm512_setzero_si512());
        const __m512 _scaled = _mm512_mask_blend_ps(_sub, _abs, _mm512_mul_ps(_abs, _mm512_set1_ps(8388608.0f)));
        const __m512i _scaled_field = _mm512_and_si512(_mm512_srli_epi32(_mm512_castps_si512(_scaled), 23), _mm512_set1_epi32(0xff));
        __m512i _e = _mm512_sub_epi32(_scaled_field, _mm512_set1_epi32(127));
        _e = _mm512_mask_sub_epi32(_e, _sub, _e, _mm512_set1_epi32(23));
        const __mmask16 _zero = _mm512_cmpeq_epi32_mask(_bits, _mm512_setzero_si512());
        _e = _mm512_mask_mov_epi32(_e, _zero, _mm512_setzero_si512());
        r1 = _mm512_cvtepi32_ps(_e);
    }
    {
        const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), x);
        const __m512i _bits = _mm512_castps_si512(_abs);
        const __m512i _field = _mm512_and_si512(_mm512_srli_epi32(_bits, 23), _mm512_set1_epi32(0xff));
        const __mmask16 _sub = _mm512_cmpeq_epi32_mask(_field, _mm512_setzero_si512());
        const __m512 _scaled = _mm512_mask_blend_ps(_sub, _abs, _mm512_mul_ps(_abs, _mm512_set1_ps(8388608.0f)));
        auto _mant = _mm512_or_si512(_mm512_and_si512(_mm512_castps_si512(_scaled), _mm512_set1_epi32(0x007fffff)), _mm512_set1_epi32(0x3f800000));
        const __mmask16 _zero = _mm512_cmpeq_epi32_mask(_bits, _mm512_setzero_si512());
        _mant = _mm512_mask_mov_epi32(_mant, _zero, _mm512_setzero_si512());
        r2 = _mm512_castsi512_ps(_mant);
    }
    r3 = _mm512_sub_ps(r2, c0);
    r2 = _mm512_add_ps(r2, c0);
    { const __m512 _eps = _mm512_set1_ps(1.0e-30f); const __m512 _sign = _mm512_and_ps(r2, _mm512_set1_ps(-0.0f)); const __m512 _abs = _mm512_andnot_ps(_mm512_set1_ps(-0.0f), r2); const __m512 _d = _mm512_or_ps(_mm512_max_ps(_abs, _eps), _sign); auto _e = _mm512_rcp14_ps(_d); r2 = _mm512_mul_ps(_e, _mm512_fnmadd_ps(_d, _e, two)); }
    r3 = _mm512_mul_ps(r3, r2);
    r2 = _mm512_mul_ps(r3, r3);
    r0 = _mm512_fmadd_ps(r2, c3, c2);
    r0 = _mm512_fmadd_ps(r2, r0, c0);
    r0 = _mm512_mul_ps(r0, r3);
    r0 = _mm512_mul_ps(r0, c1);
    r0 = _mm512_fmadd_ps(r1, c4, r0);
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
