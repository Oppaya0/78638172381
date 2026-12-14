#pragma once
// SIMD-friendly SoA batch API: 64B-aligned, 16-wide AVX-512 / 8-wide AVX2.
// Scalar tails route to std:: functions (library scalar kernels are slower than <cmath>).
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <immintrin.h>
#if defined(_MSC_VER)
#include <malloc.h>
#else
#include <mm_malloc.h>
#endif

namespace fastmath_soa {

inline float* aligned_alloc_f32(std::size_t n) noexcept {
    void* p = _mm_malloc(n * sizeof(float), 64);
    return static_cast<float*>(p);
}
inline void aligned_free_f32(float* p) noexcept { _mm_free(p); }

inline bool is_64b_aligned(const void* p) noexcept {
    return (reinterpret_cast<std::uintptr_t>(p) % 64) == 0;
}

// Generic SoA loop: Fn(float)->float unary, Fn(float,float)->float binary.
// Func objects are the existing *_scalar / *_avx2 / *_avx512 kernels.
template <typename UnaryScalar, typename UnaryAvx2, typename UnaryAvx512>
inline void for_each_unary(const float* __restrict x, float* __restrict y,
                           std::size_t n, UnaryScalar scalar,
                           UnaryAvx2 avx2fn, UnaryAvx512 avx512fn) noexcept {
    std::size_t i = 0;
#if defined(__AVX512F__)
    for (; i + 16 <= n; i += 16) {
        __m512 v = _mm512_load_ps(x + i);
        _mm512_store_ps(y + i, avx512fn(v));
    }
#endif
#if defined(__AVX2__)
    for (; i + 8 <= n; i += 8) {
        __m256 v = _mm256_loadu_ps(x + i);
        _mm256_storeu_ps(y + i, avx2fn(v));
    }
#endif
    for (; i < n; ++i) y[i] = scalar(x[i]);
}

template <typename BinaryScalar, typename BinaryAvx2, typename BinaryAvx512>
inline void for_each_binary(const float* __restrict x, const float* __restrict y_in,
                            float* __restrict y_out, std::size_t n,
                            BinaryScalar scalar, BinaryAvx2 avx2fn, BinaryAvx512 avx512fn) noexcept {
    std::size_t i = 0;
#if defined(__AVX512F__)
    for (; i + 16 <= n; i += 16) {
        __m512 a = _mm512_load_ps(x + i), b = _mm512_load_ps(y_in + i);
        _mm512_store_ps(y_out + i, avx512fn(a, b));
    }
#endif
#if defined(__AVX2__)
    for (; i + 8 <= n; i += 8) {
        __m256 a = _mm256_loadu_ps(x + i), b = _mm256_loadu_ps(y_in + i);
        _mm256_storeu_ps(y_out + i, avx2fn(a, b));
    }
#endif
    for (; i < n; ++i) y_out[i] = scalar(x[i], y_in[i]);
}

// std:: tail helpers (preferred over scalar kernels for remainders)
inline float tail_silu(float v) noexcept { return v / (1.0f + std::exp(-v)); }
inline float tail_sigmoid(float v) noexcept { return 1.0f / (1.0f + std::exp(-v)); }
inline float tail_gelu(float v) noexcept {
    return 0.5f * v * (1.0f + std::erf(v * 0.70710678118654752440f));
}
inline float tail_pow(float a, float b) noexcept { return std::pow(a, b); }
inline float tail_hypot(float a, float b) noexcept { return std::hypot(a, b); }

} // namespace fastmath_soa
