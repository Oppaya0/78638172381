#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <immintrin.h>
#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#if defined(_MSC_VER)
#include <malloc.h>
#include <intrin.h>
#else
#include <mm_malloc.h>
#endif

#include "../include/fast_atan2_kernels.hpp"
#include "../include/fast_exp_kernels.hpp"
#include "../include/fast_gelu_kernels.hpp"
#include "../include/fast_hypot_kernels.hpp"
#include "../include/fast_pow_kernels.hpp"
#include "../include/fast_rsqrt_kernels.hpp"
#include "../include/fast_sigmoid_kernels.hpp"
#include "../include/fast_sin_cos_kernels.hpp"
#include "../include/fast_silu_kernels.hpp"
#include "../include/fast_cbrt_kernels.hpp"
#include "../include/fast_log_kernels.hpp"
#include "../include/fast_erf_kernels.hpp"
#include "../include/fast_gaussian_kernels.hpp"
#include "../include/fast_bessel_j0_kernels.hpp"
#include "../include/fast_exp_decay_kernels.hpp"
#include "../include/fast_gravity_falloff_kernels.hpp"
#include "../include/fast_quat_slerp_approx_kernels.hpp"
#include "../include/fast_smoothstep_hermite_kernels.hpp"
#include "../include/fast_inv_sqrt_rsqrt_kernels.hpp"
#include "../include/soa_batch.hpp"

// fast_exp_decay tier-3 kernels omit the "_tier3_" infix; alias them so the
// uniform RUN_*_TIER macros below can name all three implementations.
inline float fast_exp_decay_tier3_scalar(float x) noexcept { return fast_exp_decay_scalar(x); }
#if defined(__AVX2__)
inline __m256 fast_exp_decay_tier3_avx2(__m256 x) noexcept { return fast_exp_decay_avx2(x); }
#endif
#if defined(__AVX512F__)
inline __m512 fast_exp_decay_tier3_avx512(__m512 x) noexcept { return fast_exp_decay_avx512(x); }
#endif

namespace {

constexpr std::size_t kElementCount = 1'048'576;
constexpr std::size_t kAlignment = 64;
constexpr std::size_t kWarmupPasses = 1;
constexpr std::size_t kTimedPasses = 3;
constexpr double kRelativeErrorFloor = 1.0e-3;

volatile double g_sink = 0.0;

#if defined(_MSC_VER)
#define BENCH_DISABLE_LOOP_VECTORIZE __pragma(loop(no_vector))
#else
#define BENCH_DISABLE_LOOP_VECTORIZE
#endif

class AlignedFloats {
public:
    explicit AlignedFloats(std::size_t count)
        : data_(static_cast<float*>(_mm_malloc(count * sizeof(float), kAlignment))),
          count_(count) {
        if (data_ == nullptr) {
            throw std::bad_alloc();
        }
    }

    ~AlignedFloats() {
        _mm_free(data_);
    }

    AlignedFloats(const AlignedFloats&) = delete;
    AlignedFloats& operator=(const AlignedFloats&) = delete;

    float* data() noexcept { return data_; }
    const float* data() const noexcept { return data_; }
    std::size_t size() const noexcept { return count_; }

private:
    float* data_;
    std::size_t count_;
};

struct ErrorMetrics {
    double mean_abs = 0.0;
    double max_abs = 0.0;
    double mean_rel_percent = 0.0;
    double max_rel_percent = 0.0;
    std::uint64_t max_ulp = 0;
    std::size_t non_finite_outputs = 0;
    bool ulp_defined = true;
};

struct Result {
    std::string family;
    std::string tier;
    std::string implementation;
    double elements_per_ns = 0.0;
    double ns_per_element = 0.0;
    double speedup = 0.0;
    ErrorMetrics error;
};

std::vector<Result> g_results;

bool finite_float(float value) noexcept {
    const std::uint32_t bits = std::bit_cast<std::uint32_t>(value);
    return (bits & 0x7f800000u) != 0x7f800000u;
}

bool finite_double(double value) noexcept {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(value);
    return (bits & 0x7ff0000000000000ull) != 0x7ff0000000000000ull;
}

std::uint32_t ordered_float_bits(float value) noexcept {
    const std::uint32_t bits = std::bit_cast<std::uint32_t>(value);
    return (bits & 0x80000000u) != 0 ? ~bits : (bits ^ 0x80000000u);
}

std::uint64_t ulp_distance(float lhs, float rhs) noexcept {
    const std::uint32_t a = ordered_float_bits(lhs);
    const std::uint32_t b = ordered_float_bits(rhs);
    return a > b ? static_cast<std::uint64_t>(a - b)
                 : static_cast<std::uint64_t>(b - a);
}

void validate_inputs(const std::string& family, const float* x,
                     const float* y) {
    if ((reinterpret_cast<std::uintptr_t>(x) % kAlignment) != 0 ||
        (reinterpret_cast<std::uintptr_t>(y) % kAlignment) != 0) {
        throw std::runtime_error(family + " input buffer is not 64-byte aligned");
    }
    for (std::size_t i = 0; i < kElementCount; ++i) {
        if (!finite_float(x[i]) || !finite_float(y[i])) {
            throw std::runtime_error(family + " inputs contain a non-finite value");
        }
    }
}

template <typename Loop>
double measure_ns_per_element(Loop&& loop, const float* output) {
    auto consume_output = [output]() {
        double checksum = 0.0;
        for (std::size_t i = 0; i < kElementCount; ++i) {
            checksum += static_cast<double>(output[i]);
        }
        g_sink = checksum;
    };

    for (std::size_t pass = 0; pass < kWarmupPasses; ++pass) {
        loop();
        consume_output();
    }

    std::array<double, kTimedPasses> samples{};
    for (std::size_t pass = 0; pass < kTimedPasses; ++pass) {
        const auto start = std::chrono::high_resolution_clock::now();
        loop();
        const auto stop = std::chrono::high_resolution_clock::now();
        consume_output();
        samples[pass] =
            std::chrono::duration<double, std::nano>(stop - start).count() /
            static_cast<double>(kElementCount);
    }
    std::sort(samples.begin(), samples.end());
    return samples[samples.size() / 2];
}

template <typename Reference>
ErrorMetrics measure_error(const float* x, const float* y, const float* output,
                           Reference&& reference) {
    long double abs_sum = 0.0L;
    long double rel_sum = 0.0L;
    ErrorMetrics metrics;

    for (std::size_t i = 0; i < kElementCount; ++i) {
        const double expected =
            reference(static_cast<double>(x[i]), static_cast<double>(y[i]));
        const float actual = output[i];
        if (!finite_float(actual) || !finite_double(expected)) {
            ++metrics.non_finite_outputs;
            metrics.max_abs = std::numeric_limits<double>::infinity();
            metrics.max_rel_percent = std::numeric_limits<double>::infinity();
            metrics.ulp_defined = false;
            continue;
        }

        const double abs_error =
            std::fabs(static_cast<double>(actual) - expected);
        const double rel_percent =
            abs_error / std::max(std::fabs(expected), kRelativeErrorFloor) *
            100.0;
        abs_sum += static_cast<long double>(abs_error);
        rel_sum += static_cast<long double>(rel_percent);
        metrics.max_abs = std::max(metrics.max_abs, abs_error);
        metrics.max_rel_percent = std::max(metrics.max_rel_percent, rel_percent);

        const float rounded_reference = static_cast<float>(expected);
        if (finite_float(rounded_reference)) {
            metrics.max_ulp =
                std::max(metrics.max_ulp, ulp_distance(actual, rounded_reference));
        } else {
            metrics.ulp_defined = false;
        }
    }

    const long double count = static_cast<long double>(kElementCount);
    metrics.mean_abs = static_cast<double>(abs_sum / count);
    metrics.mean_rel_percent = static_cast<double>(rel_sum / count);
    if (metrics.non_finite_outputs != 0) {
        metrics.mean_abs = std::numeric_limits<double>::infinity();
        metrics.mean_rel_percent = std::numeric_limits<double>::infinity();
    }
    return metrics;
}

void add_result(const std::string& family, const std::string& tier,
                const std::string& implementation, double ns_per_element,
                double baseline_ns_per_element, const float* x, const float* y,
                const float* output, const auto& reference) {
    Result result;
    result.family = family;
    result.tier = tier;
    result.implementation = implementation;
    result.ns_per_element = ns_per_element;
    result.elements_per_ns = ns_per_element > 0.0 ? 1.0 / ns_per_element : 0.0;
    result.speedup = ns_per_element > 0.0
                         ? baseline_ns_per_element / ns_per_element
                         : 0.0;
    result.error = measure_error(x, y, output, reference);
    g_results.push_back(std::move(result));
}

template <typename Reference>
ErrorMetrics measure_pair_error(const float* x, const float* y,
                                const float* output_sin,
                                const float* output_cos,
                                const Reference& reference) {
    const ErrorMetrics sin_metrics = measure_error(
        x, y, output_sin,
        [&](double a, double b) { return reference(a, b).first; });
    const ErrorMetrics cos_metrics = measure_error(
        x, y, output_cos,
        [&](double a, double b) { return reference(a, b).second; });
    ErrorMetrics combined;
    combined.mean_abs = (sin_metrics.mean_abs + cos_metrics.mean_abs) * 0.5;
    combined.max_abs = std::max(sin_metrics.max_abs, cos_metrics.max_abs);
    combined.mean_rel_percent =
        (sin_metrics.mean_rel_percent + cos_metrics.mean_rel_percent) * 0.5;
    combined.max_rel_percent =
        std::max(sin_metrics.max_rel_percent, cos_metrics.max_rel_percent);
    combined.max_ulp = std::max(sin_metrics.max_ulp, cos_metrics.max_ulp);
    combined.non_finite_outputs =
        sin_metrics.non_finite_outputs + cos_metrics.non_finite_outputs;
    combined.ulp_defined = sin_metrics.ulp_defined && cos_metrics.ulp_defined;
    return combined;
}

template <typename Kernel, typename Reference>
double run_pair_baseline(const std::string& family, const char* domain,
                         const float* x, const float* y, float* output_sin,
                         float* output_cos, Kernel&& kernel,
                         const Reference& reference) {
    validate_inputs(family, x, y);
    const double ns = measure_ns_per_element(
        [&]() {
            BENCH_DISABLE_LOOP_VECTORIZE
            for (std::size_t i = 0; i < kElementCount; ++i) {
                const auto values = kernel(x[i]);
                output_sin[i] = values.first;
                output_cos[i] = values.second;
            }
        },
        output_sin);
    Result result;
    result.family = family;
    result.tier = "std";
    result.implementation = "Standard <cmath>";
    result.ns_per_element = ns;
    result.elements_per_ns = ns > 0.0 ? 1.0 / ns : 0.0;
    result.speedup = 1.0;
    result.error = measure_pair_error(x, y, output_sin, output_cos, reference);
    g_results.push_back(std::move(result));
    std::cout << "Prepared " << family << " inputs (" << domain << ")\n";
    return ns;
}

template <auto Kernel, typename Reference>
void run_pair_scalar_tier(const char* family, const char* tier,
                          const float* x, const float* y, float* output_sin,
                          float* output_cos, double baseline_ns,
                          const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            BENCH_DISABLE_LOOP_VECTORIZE
            for (std::size_t i = 0; i < kElementCount; ++i) {
                Kernel(x[i], &output_sin[i], &output_cos[i]);
            }
        },
        output_sin);
    Result result;
    result.family = family;
    result.tier = tier;
    result.implementation = "Scalar";
    result.ns_per_element = ns;
    result.elements_per_ns = ns > 0.0 ? 1.0 / ns : 0.0;
    result.speedup = ns > 0.0 ? baseline_ns / ns : 0.0;
    result.error = measure_pair_error(x, y, output_sin, output_cos, reference);
    g_results.push_back(std::move(result));
}

#if defined(__AVX2__)
template <auto Kernel, typename Reference>
void run_pair_avx2_tier(const char* family, const char* tier,
                        const float* x, const float* y, float* output_sin,
                        float* output_cos, double baseline_ns,
                        const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            for (std::size_t i = 0; i < kElementCount; i += 8) {
                const __m256 vx = _mm256_load_ps(x + i);
                __m256 vs, vc;
                Kernel(vx, &vs, &vc);
                _mm256_store_ps(output_sin + i, vs);
                _mm256_store_ps(output_cos + i, vc);
            }
        },
        output_sin);
    Result result;
    result.family = family;
    result.tier = tier;
    result.implementation = "AVX2";
    result.ns_per_element = ns;
    result.elements_per_ns = ns > 0.0 ? 1.0 / ns : 0.0;
    result.speedup = ns > 0.0 ? baseline_ns / ns : 0.0;
    result.error = measure_pair_error(x, y, output_sin, output_cos, reference);
    g_results.push_back(std::move(result));
}
#endif

#if defined(__AVX512F__)
template <auto Kernel, typename Reference>
void run_pair_avx512_tier(const char* family, const char* tier,
                          const float* x, const float* y, float* output_sin,
                          float* output_cos, double baseline_ns,
                          const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            for (std::size_t i = 0; i < kElementCount; i += 16) {
                const __m512 vx = _mm512_load_ps(x + i);
                __m512 vs, vc;
                Kernel(vx, &vs, &vc);
                _mm512_store_ps(output_sin + i, vs);
                _mm512_store_ps(output_cos + i, vc);
            }
        },
        output_sin);
    Result result;
    result.family = family;
    result.tier = tier;
    result.implementation = "AVX-512";
    result.ns_per_element = ns;
    result.elements_per_ns = ns > 0.0 ? 1.0 / ns : 0.0;
    result.speedup = ns > 0.0 ? baseline_ns / ns : 0.0;
    result.error = measure_pair_error(x, y, output_sin, output_cos, reference);
    g_results.push_back(std::move(result));
}
#endif

template <typename Kernel, typename Reference>
double run_unary_baseline(const std::string& family, const char* domain,
                          const float* x, const float* y, float* output,
                          Kernel&& kernel, Reference&& reference) {
    validate_inputs(family, x, y);
    const double ns = measure_ns_per_element(
        [&]() {
            BENCH_DISABLE_LOOP_VECTORIZE
            for (std::size_t i = 0; i < kElementCount; ++i) {
                output[i] = kernel(x[i]);
            }
        },
        output);
    add_result(family, "std", "Standard <cmath>", ns, ns, x, y, output,
               reference);
    std::cout << "Prepared " << family << " inputs (" << domain << ")\n";
    return ns;
}

template <typename Kernel, typename Reference>
double run_binary_baseline(const std::string& family, const char* domain,
                           const float* x, const float* y, float* output,
                           Kernel&& kernel, Reference&& reference) {
    validate_inputs(family, x, y);
    const double ns = measure_ns_per_element(
        [&]() {
            BENCH_DISABLE_LOOP_VECTORIZE
            for (std::size_t i = 0; i < kElementCount; ++i) {
                output[i] = kernel(x[i], y[i]);
            }
        },
        output);
    add_result(family, "std", "Standard <cmath>", ns, ns, x, y, output,
               reference);
    std::cout << "Prepared " << family << " inputs (" << domain << ")\n";
    return ns;
}

template <auto Kernel, typename Reference>
void run_unary_scalar_tier(const char* family, const char* tier,
                           const float* x, const float* y, float* output,
                           double baseline_ns, const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            BENCH_DISABLE_LOOP_VECTORIZE
            for (std::size_t i = 0; i < kElementCount; ++i) {
                output[i] = Kernel(x[i]);
            }
        },
        output);
    add_result(family, tier, "Scalar", ns, baseline_ns, x, y, output,
               reference);
}

template <auto Kernel, typename Reference>
void run_binary_scalar_tier(const char* family, const char* tier,
                            const float* x, const float* y, float* output,
                            double baseline_ns, const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            BENCH_DISABLE_LOOP_VECTORIZE
            for (std::size_t i = 0; i < kElementCount; ++i) {
                output[i] = Kernel(x[i], y[i]);
            }
        },
        output);
    add_result(family, tier, "Scalar", ns, baseline_ns, x, y, output,
               reference);
}

#if defined(__AVX2__)
template <auto Kernel, typename Reference>
void run_unary_avx2_tier(const char* family, const char* tier,
                         const float* x, const float* y, float* output,
                         double baseline_ns, const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            for (std::size_t i = 0; i < kElementCount; i += 8) {
                const __m256 vx = _mm256_load_ps(x + i);
                _mm256_store_ps(output + i, Kernel(vx));
            }
        },
        output);
    add_result(family, tier, "AVX2", ns, baseline_ns, x, y, output, reference);
}

template <auto Kernel, typename Reference>
void run_binary_avx2_tier(const char* family, const char* tier,
                          const float* x, const float* y, float* output,
                          double baseline_ns, const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            for (std::size_t i = 0; i < kElementCount; i += 8) {
                const __m256 vx = _mm256_load_ps(x + i);
                const __m256 vy = _mm256_load_ps(y + i);
                _mm256_store_ps(output + i, Kernel(vx, vy));
            }
        },
        output);
    add_result(family, tier, "AVX2", ns, baseline_ns, x, y, output, reference);
}
#endif

#if defined(__AVX512F__)
template <auto Kernel, typename Reference>
void run_unary_avx512_tier(const char* family, const char* tier,
                           const float* x, const float* y, float* output,
                           double baseline_ns, const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            for (std::size_t i = 0; i < kElementCount; i += 16) {
                const __m512 vx = _mm512_load_ps(x + i);
                _mm512_store_ps(output + i, Kernel(vx));
            }
        },
        output);
    add_result(family, tier, "AVX-512", ns, baseline_ns, x, y, output,
               reference);
}

template <auto Kernel, typename Reference>
void run_binary_avx512_tier(const char* family, const char* tier,
                            const float* x, const float* y, float* output,
                            double baseline_ns, const Reference& reference) {
    const double ns = measure_ns_per_element(
        [&]() {
            for (std::size_t i = 0; i < kElementCount; i += 16) {
                const __m512 vx = _mm512_load_ps(x + i);
                const __m512 vy = _mm512_load_ps(y + i);
                _mm512_store_ps(output + i, Kernel(vx, vy));
            }
        },
        output);
    add_result(family, tier, "AVX-512", ns, baseline_ns, x, y, output,
               reference);
}
#endif

// SoA-harness tiers: the timed loop runs through fastmath_soa::for_each_*
// (auto-dispatch: AVX-512 -> AVX2 -> scalar tail), and the result is labeled
// with the widest ISA actually compiled in. Scalar/AVX2/AVX-512 attribution
// rows come from the in-loop runners below.
#if defined(__AVX512F__)
constexpr const char* kSoaAutoImpl = "AVX-512";
#elif defined(__AVX2__)
constexpr const char* kSoaAutoImpl = "AVX2";
#else
constexpr const char* kSoaAutoImpl = "Scalar";
#endif

template <auto ScalarFn, auto Avx2Fn, auto Avx512Fn, typename Reference>
void run_unary_soa_tier(const char* family, const char* tier,
                        const float* x, const float* y, float* output,
                        double baseline_ns, const Reference& reference) {
    validate_inputs(family, x, y);
    const double ns = measure_ns_per_element(
        [&]() { fastmath_soa::for_each_unary(x, output, kElementCount, ScalarFn, Avx2Fn, Avx512Fn); },
        output);
    run_unary_scalar_tier<ScalarFn>(family, tier, x, y, output, baseline_ns, reference);
#if defined(__AVX2__)
    run_unary_avx2_tier<Avx2Fn>(family, tier, x, y, output, baseline_ns, reference);
#endif
#if defined(__AVX512F__)
    run_unary_avx512_tier<Avx512Fn>(family, tier, x, y, output, baseline_ns, reference);
#endif
    add_result(family, tier, kSoaAutoImpl, ns, baseline_ns, x, y, output, reference);
}

template <auto ScalarFn, auto Avx2Fn, auto Avx512Fn, typename Reference>
void run_binary_soa_tier(const char* family, const char* tier,
                         const float* x, const float* y, float* output,
                         double baseline_ns, const Reference& reference) {
    validate_inputs(family, x, y);
    const double ns = measure_ns_per_element(
        [&]() { fastmath_soa::for_each_binary(x, y, output, kElementCount, ScalarFn, Avx2Fn, Avx512Fn); },
        output);
    run_binary_scalar_tier<ScalarFn>(family, tier, x, y, output, baseline_ns, reference);
#if defined(__AVX2__)
    run_binary_avx2_tier<Avx2Fn>(family, tier, x, y, output, baseline_ns, reference);
#endif
#if defined(__AVX512F__)
    run_binary_avx512_tier<Avx512Fn>(family, tier, x, y, output, baseline_ns, reference);
#endif
    add_result(family, tier, kSoaAutoImpl, ns, baseline_ns, x, y, output, reference);
}

#define RUN_UNARY_SOA_TIER(FAMILY, TIER, SCALAR, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    run_unary_soa_tier<SCALAR, AVX2, AVX512>(FAMILY, TIER, X, Y, OUT, BASE, REF)

#define RUN_BINARY_SOA_TIER(FAMILY, TIER, SCALAR, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    run_binary_soa_tier<SCALAR, AVX2, AVX512>(FAMILY, TIER, X, Y, OUT, BASE, REF)

#define RUN_UNARY_TIER(FAMILY, TIER, SCALAR, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    do {                                                                          \
        run_unary_scalar_tier<SCALAR>(FAMILY, TIER, X, Y, OUT, BASE, REF);         \
        /* Keep each implementation a direct, inlinable call in the hot loop. */  \
        RUN_UNARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF);   \
    } while (false)

#if defined(__AVX2__) && defined(__AVX512F__)
#define RUN_UNARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    do {                                                                        \
        run_unary_avx2_tier<AVX2>(FAMILY, TIER, X, Y, OUT, BASE, REF);           \
        run_unary_avx512_tier<AVX512>(FAMILY, TIER, X, Y, OUT, BASE, REF);       \
    } while (false)
#elif defined(__AVX2__)
#define RUN_UNARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    run_unary_avx2_tier<AVX2>(FAMILY, TIER, X, Y, OUT, BASE, REF)
#elif defined(__AVX512F__)
#define RUN_UNARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    run_unary_avx512_tier<AVX512>(FAMILY, TIER, X, Y, OUT, BASE, REF)
#else
#define RUN_UNARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    do { (void)0; } while (false)
#endif

#define RUN_BINARY_TIER(FAMILY, TIER, SCALAR, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    do {                                                                           \
        run_binary_scalar_tier<SCALAR>(FAMILY, TIER, X, Y, OUT, BASE, REF);         \
        RUN_BINARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF);   \
    } while (false)

#if defined(__AVX2__) && defined(__AVX512F__)
#define RUN_BINARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    do {                                                                         \
        run_binary_avx2_tier<AVX2>(FAMILY, TIER, X, Y, OUT, BASE, REF);           \
        run_binary_avx512_tier<AVX512>(FAMILY, TIER, X, Y, OUT, BASE, REF);       \
    } while (false)
#elif defined(__AVX2__)
#define RUN_BINARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    run_binary_avx2_tier<AVX2>(FAMILY, TIER, X, Y, OUT, BASE, REF)
#elif defined(__AVX512F__)
#define RUN_BINARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    run_binary_avx512_tier<AVX512>(FAMILY, TIER, X, Y, OUT, BASE, REF)
#else
#define RUN_BINARY_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, OUT, BASE, REF) \
    do { (void)0; } while (false)
#endif

#define RUN_PAIR_TIER(FAMILY, TIER, SCALAR, AVX2, AVX512, X, Y, SIN, COS, BASE, REF) \
    do {                                                                               \
        run_pair_scalar_tier<SCALAR>(FAMILY, TIER, X, Y, SIN, COS, BASE, REF);         \
        RUN_PAIR_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, SIN, COS, BASE, REF);   \
    } while (false)

#if defined(__AVX2__) && defined(__AVX512F__)
#define RUN_PAIR_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, SIN, COS, BASE, REF) \
    do {                                                                           \
        run_pair_avx2_tier<AVX2>(FAMILY, TIER, X, Y, SIN, COS, BASE, REF);          \
        run_pair_avx512_tier<AVX512>(FAMILY, TIER, X, Y, SIN, COS, BASE, REF);      \
    } while (false)
#elif defined(__AVX2__)
#define RUN_PAIR_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, SIN, COS, BASE, REF) \
    run_pair_avx2_tier<AVX2>(FAMILY, TIER, X, Y, SIN, COS, BASE, REF)
#elif defined(__AVX512F__)
#define RUN_PAIR_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, SIN, COS, BASE, REF) \
    run_pair_avx512_tier<AVX512>(FAMILY, TIER, X, Y, SIN, COS, BASE, REF)
#else
#define RUN_PAIR_VECTOR_TIER(FAMILY, TIER, AVX2, AVX512, X, Y, SIN, COS, BASE, REF) \
    do { (void)0; } while (false)
#endif

std::uint64_t splitmix64(std::uint64_t& state) noexcept {
    std::uint64_t z = (state += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

double unit_random(std::uint64_t& state) noexcept {
    return static_cast<double>(splitmix64(state) >> 11) *
           (1.0 / 9007199254740992.0);
}

void fill_unary_inputs(const std::string& family, float* x, float* y) {
    std::uint64_t state = 0x7a4d3c2b1908e6f5ull;
    static constexpr std::array<float, 12> exp_edges = {
        -10.0f, -8.0f, -4.0f, -1.0f, -0.01f, -1.0e-6f,
        -0.0f, 0.0f, -2.0f, -6.0f, -9.0f, -0.1f};
    static constexpr std::array<float, 10> gelu_edges = {
        -4.0f, -2.0f, -1.0f, -1.0e-6f, -0.0f,
        0.0f, 1.0e-6f, 1.0f, 2.0f, 4.0f};
    static constexpr std::array<float, 10> silu_edges = {
        -6.0f, -3.0f, -1.0f, -1.0e-6f, -0.0f,
        0.0f, 1.0e-6f, 1.0f, 3.0f, 6.0f};
    static constexpr std::array<float, 10> sigmoid_edges = {
        -8.0f, -5.0f, -1.0f, -1.0e-6f, -0.0f,
        0.0f, 1.0e-6f, 1.0f, 5.0f, 8.0f};
    static constexpr std::array<float, 10> rsqrt_edges = {
        0.0001f, 0.01f, 0.1f, 1.0f, 10.0f,
        100.0f, 1000.0f, 10000.0f, 0.5f, 2.0f};
    static constexpr std::array<float, 12> sin_cos_edges = {
        -3.1415927f, -2.3561945f, -1.5707964f, -0.7853982f,
        -0.0f, 0.0f, 0.7853982f, 1.5707964f, 2.3561945f,
        3.1415927f, -3.0f, 3.0f};
    static constexpr std::array<float, 12> wide_positive_edges = {
        1.0e-6f, 1.0e-5f, 1.0e-4f, 1.0e-3f, 0.01f, 0.1f,
        1.0f, 10.0f, 100.0f, 1.0e3f, 1.0e5f, 1.0e6f};

    for (std::size_t i = 0; i < kElementCount; ++i) {
        const double u = unit_random(state);
        if (family == "fast_exp") {
            x[i] = static_cast<float>(-10.0 + u * 10.0);
            if ((i & 255u) == 0) x[i] = exp_edges[(i >> 8) % exp_edges.size()];
        } else if (family == "fast_gelu") {
            x[i] = static_cast<float>(-4.0 + u * 8.0);
            if ((i & 255u) == 0) x[i] = gelu_edges[(i >> 8) % gelu_edges.size()];
        } else if (family == "fast_silu") {
            x[i] = static_cast<float>(-6.0 + u * 12.0);
            if ((i & 255u) == 0) x[i] = silu_edges[(i >> 8) % silu_edges.size()];
        } else if (family == "fast_sigmoid") {
            x[i] = static_cast<float>(-8.0 + u * 16.0);
            if ((i & 255u) == 0) x[i] = sigmoid_edges[(i >> 8) % sigmoid_edges.size()];
        } else if (family == "fast_erf" || family == "fast_gaussian") {
            x[i] = static_cast<float>(-4.0 + u * 8.0);
            if ((i & 255u) == 0) x[i] = gelu_edges[(i >> 8) % gelu_edges.size()];
        } else if (family == "fast_bessel_j0") {
            x[i] = static_cast<float>(u * 15.0);
            if ((i & 255u) == 0) x[i] = static_cast<float>((i >> 8) % 16);
        } else if (family == "fast_exp_decay") {
            x[i] = static_cast<float>(u * 20.0);
            if ((i & 255u) == 0) x[i] = static_cast<float>((i >> 8) % 21);
        } else if (family == "fast_gravity_falloff") {
            x[i] = static_cast<float>(u * 100.0);
            if ((i & 255u) == 0) x[i] = static_cast<float>(((i >> 8) % 11) * 10);
        } else if (family == "fast_smoothstep_hermite") {
            x[i] = static_cast<float>(u);
            if ((i & 255u) == 0) x[i] = static_cast<float>((i >> 8) % 5) * 0.25f;
        } else if (family == "fast_inv_sqrt_rsqrt") {
            x[i] = static_cast<float>(std::exp(std::log(1.0e-4) + u * std::log(1.0e8)));
            if ((i & 255u) == 0) x[i] = wide_positive_edges[(i >> 8) % wide_positive_edges.size()];
        } else if (family == "fast_sin_cos") {
            x[i] = static_cast<float>(-3.141592653589793 + u * 6.283185307179586);
            if ((i & 255u) == 0) x[i] = sin_cos_edges[(i >> 8) % sin_cos_edges.size()];
        } else if (family == "fast_cbrt" || family == "fast_log") {
            x[i] = static_cast<float>(std::exp(std::log(1.0e-6) + u * std::log(1.0e12)));
            if ((i & 255u) == 0) x[i] = wide_positive_edges[(i >> 8) % wide_positive_edges.size()];
        } else {
            const double low = std::log(0.01);
            const double high = std::log(1000.0);
            x[i] = static_cast<float>(std::exp(low + u * (high - low)));
            if ((i & 255u) == 0) x[i] = rsqrt_edges[(i >> 8) % rsqrt_edges.size()];
        }
        y[i] = 0.0f;
    }
}

void fill_binary_inputs(const std::string& family, float* x, float* y) {
    std::uint64_t state = 0xb71e35a942d60c8full;
    static constexpr std::array<std::array<float, 2>, 12> atan_edges = {{
        {{0.0f, 0.0f}}, {{1.0e-7f, 0.0f}}, {{-1.0e-7f, 0.0f}},
        {{0.0f, 1.0e-7f}}, {{0.0f, -1.0e-7f}}, {{10.0f, 10.0f}},
        {{-10.0f, 10.0f}}, {{10.0f, -10.0f}}, {{-10.0f, -10.0f}},
        {{1.0f, 0.0f}}, {{0.0f, -1.0f}}, {{-1.0f, 0.0f}}
    }};
    static constexpr std::array<std::array<float, 2>, 12> hypot_edges = {{
        {{0.0f, 0.0f}}, {{1.0e-6f, 0.0f}}, {{-1.0e-6f, 0.0f}},
        {{0.0f, 1.0e-6f}}, {{0.0f, -1.0e-6f}}, {{100.0f, 100.0f}},
        {{-100.0f, 100.0f}}, {{100.0f, -100.0f}}, {{-100.0f, -100.0f}},
        {{100.0f, 0.0f}}, {{0.0f, -100.0f}}, {{-100.0f, 0.0f}}
    }};
    static constexpr std::array<std::array<float, 2>, 12> pow_edges = {{
        {{0.1f, -3.0f}}, {{0.1f, 3.0f}}, {{0.5f, -3.0f}},
        {{0.5f, 3.0f}}, {{1.0f, -3.0f}}, {{1.0f, 0.0f}},
        {{1.0f, 3.0f}}, {{10.0f, -3.0f}}, {{10.0f, 3.0f}},
        {{2.0f, -3.0f}}, {{2.0f, 3.0f}}, {{2.0f, -0.000001f}}
    }};

    for (std::size_t i = 0; i < kElementCount; ++i) {
        const double ux = unit_random(state);
        const double uy = unit_random(state);
        if (family == "fast_atan2") {
            x[i] = static_cast<float>(-10.0 + ux * 20.0);
            y[i] = static_cast<float>(-10.0 + uy * 20.0);
            if ((i & 255u) == 0) {
                const auto& edge = atan_edges[(i >> 8) % atan_edges.size()];
                x[i] = edge[0];
                y[i] = edge[1];
            }
        } else if (family == "fast_hypot") {
            x[i] = static_cast<float>(-100.0 + ux * 200.0);
            y[i] = static_cast<float>(-100.0 + uy * 200.0);
            if ((i & 255u) == 0) {
                const auto& edge = hypot_edges[(i >> 8) % hypot_edges.size()];
                x[i] = edge[0];
                y[i] = edge[1];
            }
        } else if (family == "fast_quat_slerp_approx") {
            x[i] = static_cast<float>(ux);
            y[i] = static_cast<float>(uy);
            if ((i & 255u) == 0) {
                x[i] = static_cast<float>((i >> 8) % 4) * 0.25f;
                y[i] = static_cast<float>((i >> 8) % 5) * 0.25f;
            }
        } else {
            const double low = std::log(0.1);
            const double high = std::log(10.0);
            x[i] = static_cast<float>(std::exp(low + ux * (high - low)));
            y[i] = static_cast<float>(-3.0 + uy * 6.0);
            if ((i & 255u) == 0) {
                const auto& edge = pow_edges[(i >> 8) % pow_edges.size()];
                x[i] = edge[0];
                y[i] = edge[1];
            }
        }
    }
}

bool cpu_has_avx2() noexcept {
#if defined(_MSC_VER)
    int registers[4]{};
    __cpuid(registers, 1);
    if ((registers[2] & (1 << 27)) == 0 || (registers[2] & (1 << 28)) == 0) {
        return false;
    }
    if ((_xgetbv(0) & 0x6) != 0x6) return false;
    __cpuidex(registers, 7, 0);
    return (registers[1] & (1 << 5)) != 0;
#elif defined(__GNUC__) || defined(__clang__)
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx2");
#else
    return false;
#endif
}

bool cpu_has_avx512f() noexcept {
#if defined(_MSC_VER)
    int registers[4]{};
    __cpuid(registers, 1);
    if ((registers[2] & (1 << 27)) == 0 || (registers[2] & (1 << 28)) == 0) {
        return false;
    }
    if ((_xgetbv(0) & 0xe6) != 0xe6) return false;
    __cpuidex(registers, 7, 0);
    return (registers[1] & (1 << 16)) != 0;
#elif defined(__GNUC__) || defined(__clang__)
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx512f");
#else
    return false;
#endif
}

std::string utc_timestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    std::tm utc{};
#if defined(_WIN32)
    gmtime_s(&utc, &now);
#else
    gmtime_r(&now, &utc);
#endif
    std::array<char, 32> buffer{};
    std::strftime(buffer.data(), buffer.size(), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buffer.data();
}

const char* compiler_name() noexcept {
#if defined(__clang__)
    return "Clang " __clang_version__;
#elif defined(_MSC_VER)
    return "MSVC";
#elif defined(__GNUC__)
    return "GCC " __VERSION__;
#else
    return "Unknown C++ compiler";
#endif
}

void print_value(std::ostream& out, double value, int precision = 8) {
    if (!finite_double(value)) {
        out << "inf";
        return;
    }
    out << std::fixed << std::setprecision(precision) << value;
}

void print_markdown() {
    std::cout << "\n| Family | Tier | Implementation | Elem/ns | ns/elem | Speedup | "
                 "Mean Abs | Max Abs | Mean Rel % | Max Rel % | Max ULP |\n";
    std::cout << "|:--|:--|:--|--:|--:|--:|--:|--:|--:|--:|--:|\n";
    for (const Result& row : g_results) {
        std::cout << "| " << row.family << " | " << row.tier << " | "
                  << row.implementation << " | ";
        print_value(std::cout, row.elements_per_ns, 5);
        std::cout << " | ";
        print_value(std::cout, row.ns_per_element, 5);
        std::cout << " | ";
        print_value(std::cout, row.speedup, 3);
        std::cout << " | ";
        print_value(std::cout, row.error.mean_abs, 6);
        std::cout << " | ";
        print_value(std::cout, row.error.max_abs, 6);
        std::cout << " | ";
        print_value(std::cout, row.error.mean_rel_percent, 6);
        std::cout << " | ";
        print_value(std::cout, row.error.max_rel_percent, 6);
        std::cout << " | ";
        if (row.error.ulp_defined) {
            std::cout << row.error.max_ulp;
        } else {
            std::cout << "n/a";
        }
        std::cout << " |\n";
    }
}

void write_json_number(std::ostream& out, double value) {
    if (finite_double(value)) {
        out << std::setprecision(17) << value;
    } else {
        out << "null";
    }
}

void write_json_report(bool avx2, bool avx512) {
    std::ofstream out("native_bench_results.json", std::ios::binary);
    if (!out) {
        throw std::runtime_error("Unable to create native_bench_results.json");
    }

    out << "{\n"
        << "  \"benchmark\": \"Fast-Math & Physics Kernel Crafter native benchmark\",\n"
        << "  \"timestamp_utc\": \"" << utc_timestamp() << "\",\n"
        << "  \"compiler\": \"" << compiler_name() << "\",\n"
        << "  \"elements\": " << kElementCount << ",\n"
        << "  \"buffer_bytes_per_array\": " << kElementCount * sizeof(float) << ",\n"
        << "  \"alignment_bytes\": " << kAlignment << ",\n"
        << "  \"warmup_passes\": " << kWarmupPasses << ",\n"
        << "  \"timed_passes_median\": " << kTimedPasses << ",\n"
        << "  \"relative_error_denominator_floor\": "
        << std::setprecision(17) << kRelativeErrorFloor << ",\n"
        << "  \"compiled_isa\": {\"avx2\": "
        << (
#if defined(__AVX2__)
               "true"
#else
               "false"
#endif
           )
        << ", \"avx512f\": "
        << (
#if defined(__AVX512F__)
               "true"
#else
               "false"
#endif
           )
        << "},\n"
        << "  \"runtime_isa\": {\"avx2\": " << (avx2 ? "true" : "false")
        << ", \"avx512f\": " << (avx512 ? "true" : "false") << "},\n"
        << "  \"input_domains\": [\n"
        << "    \"fast_exp: src/config.py [-10, 0] with zero and negative near-zero edges\",\n"
        << "    \"fast_gelu: src/config.py [-4, 4] with signed near-zero edges\",\n"
        << "    \"fast_silu: src/config.py [-6, 6] with signed near-zero edges\",\n"
        << "    \"fast_rsqrt: src/config.py log-grid [0.01, 1000] plus positive 0.0001 and 10000 edges\",\n"
        << "    \"fast_sigmoid: src/config.py [-8, 8] with signed near-zero edges\",\n"
        << "    \"fast_atan2: src/config.py x,y in [-10, 10] including axes and origin\",\n"
        << "    \"fast_hypot: src/config.py x,y in [-100, 100] including near-zero and large magnitudes\",\n"
        << "    \"fast_pow: src/config.py x in [0.1, 10], y in [-3, 3], positive bases and in-domain edge cases\",\n"
        << "    \"fast_sin_cos: src/config.py x in [-pi, pi] with quadrant boundaries\",\n"
        << "    \"fast_cbrt: src/config.py x in [1e-6, 1e6] on a log grid\",\n"
        << "    \"fast_log: src/config.py x in [1e-6, 1e6] on a log grid\",\n"
        << "    \"fast_erf: src/config.py x in [-4, 4]\",\n"
        << "    \"fast_gaussian: src/config.py x in [-4, 4]\",\n"
        << "    \"fast_bessel_j0: src/config.py x in [0, 15]\",\n"
        << "    \"fast_exp_decay: src/config.py x in [0, 20]\",\n"
        << "    \"fast_gravity_falloff: src/config.py x in [0, 100]\",\n"
        << "    \"fast_quat_slerp_approx: src/config.py x,y in [0, 1]\",\n"
        << "    \"fast_smoothstep_hermite: src/config.py x in [0, 1]\",\n"
        << "    \"fast_inv_sqrt_rsqrt: src/config.py x in [1e-4, 1e4] on a log grid\"\n"
        << "  ],\n"
        << "  \"results\": [\n";

    for (std::size_t i = 0; i < g_results.size(); ++i) {
        const Result& row = g_results[i];
        out << "    {\"family\": \"" << row.family << "\", "
            << "\"tier\": \"" << row.tier << "\", "
            << "\"implementation\": \"" << row.implementation << "\", "
            << "\"elements_per_ns\": ";
        write_json_number(out, row.elements_per_ns);
        out << ", \"ns_per_element\": ";
        write_json_number(out, row.ns_per_element);
        out << ", \"speedup_vs_std\": ";
        write_json_number(out, row.speedup);
        out << ", \"mean_abs_error\": ";
        write_json_number(out, row.error.mean_abs);
        out << ", \"max_abs_error\": ";
        write_json_number(out, row.error.max_abs);
        out << ", \"mean_rel_percent\": ";
        write_json_number(out, row.error.mean_rel_percent);
        out << ", \"max_rel_percent\": ";
        write_json_number(out, row.error.max_rel_percent);
        out << ", \"max_ulp_error\": ";
        if (row.error.ulp_defined) {
            out << row.error.max_ulp;
        } else {
            out << "null";
        }
        out << ", \"non_finite_outputs\": " << row.error.non_finite_outputs
            << "}" << (i + 1 == g_results.size() ? "\n" : ",\n");
    }
    out << "  ]\n}\n";
    if (!out) {
        throw std::runtime_error("Failed while writing native_bench_results.json");
    }
}

}  // namespace

int main() {
    try {
        const bool runtime_avx2 = cpu_has_avx2();
        const bool runtime_avx512 = cpu_has_avx512f();
        if (!runtime_avx2 || !runtime_avx512) {
            std::cerr << "This benchmark target requires runtime AVX2 and AVX-512F "
                         "support; detected avx2="
                      << (runtime_avx2 ? "yes" : "no") << ", avx512f="
                      << (runtime_avx512 ? "yes" : "no") << ".\n";
            return 2;
        }

        AlignedFloats x(kElementCount);
        AlignedFloats y(kElementCount);
        AlignedFloats output(kElementCount);

        std::cout << "Fast-Math & Physics Kernel Crafter — native C++20 benchmark\n"
                  << "Compiler: " << compiler_name() << "\n"
                  << "CPU runtime ISA: AVX2 + AVX-512F\n"
                  << "Elements: " << kElementCount << " ("
                  << kElementCount * sizeof(float) / (1024 * 1024)
                  << " MiB per array); aligned to " << kAlignment << " bytes\n"
                  << "Timing: " << kWarmupPasses << " warmup + " << kTimedPasses
                  << " measured passes (median)\n";

        const auto exp_ref = [](double a, double) { return std::exp(a); };
        fill_unary_inputs("fast_exp", x.data(), y.data());
        const double exp_std = run_unary_baseline(
            "fast_exp", "src/config.py x=[-10, 0], near-zero values", x.data(),
            y.data(), output.data(),
            [](float a) { return std::exp(a); }, exp_ref);
        RUN_UNARY_TIER("fast_exp", "Balanced", fast_exp_tier2_scalar,
                       fast_exp_tier2_avx2, fast_exp_tier2_avx512, x.data(),
                       y.data(), output.data(), exp_std, exp_ref);

        const auto sin_cos_ref = [](double a, double) {
            return std::pair<double, double>{std::sin(a), std::cos(a)};
        };
        AlignedFloats output_pair(2 * kElementCount);
        float* output_cos = output_pair.data() + kElementCount;
        fill_unary_inputs("fast_sin_cos", x.data(), y.data());
        const double sin_cos_std = run_pair_baseline(
            "fast_sin_cos", "src/config.py x=[-pi, pi], quadrant boundaries",
            x.data(), y.data(), output.data(), output_cos,
            [](float a) { return std::pair<float, float>{std::sin(a), std::cos(a)}; },
            sin_cos_ref);
        RUN_PAIR_TIER("fast_sin_cos", "Balanced", fast_sin_cos_tier2_scalar,
                      fast_sin_cos_tier2_avx2, fast_sin_cos_tier2_avx512,
                      x.data(), y.data(), output.data(), output_cos,
                      sin_cos_std, sin_cos_ref);

        const auto cbrt_ref = [](double a, double) { return std::cbrt(a); };
        fill_unary_inputs("fast_cbrt", x.data(), y.data());
        const double cbrt_std = run_unary_baseline(
            "fast_cbrt", "src/config.py log-grid x=[1e-6, 1e6]", x.data(),
            y.data(), output.data(), [](float a) { return std::cbrt(a); },
            cbrt_ref);
        RUN_UNARY_TIER("fast_cbrt", "High-Prec", fast_cbrt_tier3_scalar,
                       fast_cbrt_tier3_avx2, fast_cbrt_tier3_avx512,
                       x.data(), y.data(), output.data(), cbrt_std, cbrt_ref);

        const auto log_ref = [](double a, double) { return std::log(a); };
        fill_unary_inputs("fast_log", x.data(), y.data());
        const double log_std = run_unary_baseline(
            "fast_log", "src/config.py log-grid x=[1e-6, 1e6]", x.data(),
            y.data(), output.data(), [](float a) { return std::log(a); },
            log_ref);
        RUN_UNARY_TIER("fast_log", "High-Prec", fast_log_tier3_scalar,
                       fast_log_tier3_avx2, fast_log_tier3_avx512,
                       x.data(), y.data(), output.data(), log_std, log_ref);

        const auto gelu_ref = [](double a, double) {
            constexpr double kSqrtTwoOverPi = 0.79788456080286535587989211986876;
            return 0.5 * a *
                   (1.0 + std::tanh(kSqrtTwoOverPi *
                                    (a + 0.044715 * a * a * a)));
        };
        fill_unary_inputs("fast_gelu", x.data(), y.data());
        const double gelu_std = run_unary_baseline(
            "fast_gelu", "src/config.py x=[-4, 4], near-zero values", x.data(),
            y.data(), output.data(),
            [](float a) {
                constexpr float kSqrtTwoOverPi = 0.7978845608f;
                return 0.5f * a *
                       (1.0f + std::tanh(kSqrtTwoOverPi *
                                        (a + 0.044715f * a * a * a)));
            },
            gelu_ref);
        RUN_UNARY_TIER("fast_gelu", "Ultra-Fast", fast_gelu_tier1_scalar,
                       fast_gelu_tier1_avx2, fast_gelu_tier1_avx512, x.data(),
                       y.data(), output.data(), gelu_std, gelu_ref);
        RUN_UNARY_TIER("fast_gelu", "Balanced", fast_gelu_tier2_scalar,
                       fast_gelu_tier2_avx2, fast_gelu_tier2_avx512, x.data(),
                       y.data(), output.data(), gelu_std, gelu_ref);

        const auto silu_ref = [](double a, double) {
            return a / (1.0 + std::exp(-a));
        };
        fill_unary_inputs("fast_silu", x.data(), y.data());
        const double silu_std = run_unary_baseline(
            "fast_silu", "src/config.py x=[-6, 6], near-zero values", x.data(),
            y.data(), output.data(),
            [](float a) { return a / (1.0f + std::exp(-a)); }, silu_ref);
        RUN_UNARY_TIER("fast_silu", "Ultra-Fast", fast_silu_tier1_scalar,
                       fast_silu_tier1_avx2, fast_silu_tier1_avx512, x.data(),
                       y.data(), output.data(), silu_std, silu_ref);

        const auto rsqrt_ref = [](double a, double) {
            return 1.0 / std::sqrt(a);
        };
        fill_unary_inputs("fast_rsqrt", x.data(), y.data());
        const double rsqrt_std = run_unary_baseline(
            "fast_rsqrt", "src/config.py log-grid x=[0.01, 1000], positive edges",
            x.data(), y.data(), output.data(),
            [](float a) { return 1.0f / std::sqrt(a); }, rsqrt_ref);
        RUN_UNARY_TIER("fast_rsqrt", "Ultra-Fast", fast_rsqrt_tier1_scalar,
                       fast_rsqrt_tier1_avx2, fast_rsqrt_tier1_avx512, x.data(),
                       y.data(), output.data(), rsqrt_std, rsqrt_ref);
        RUN_UNARY_TIER("fast_rsqrt", "Balanced", fast_rsqrt_tier2_scalar,
                       fast_rsqrt_tier2_avx2, fast_rsqrt_tier2_avx512, x.data(),
                       y.data(), output.data(), rsqrt_std, rsqrt_ref);

        const auto sigmoid_ref = [](double a, double) {
            return 1.0 / (1.0 + std::exp(-a));
        };
        fill_unary_inputs("fast_sigmoid", x.data(), y.data());
        const double sigmoid_std = run_unary_baseline(
            "fast_sigmoid", "src/config.py x=[-8, 8], near-zero values", x.data(),
            y.data(), output.data(),
            [](float a) { return 1.0f / (1.0f + std::exp(-a)); },
            sigmoid_ref);
        RUN_UNARY_TIER("fast_sigmoid", "Ultra-Fast", fast_sigmoid_tier1_scalar,
                       fast_sigmoid_tier1_avx2, fast_sigmoid_tier1_avx512,
                       x.data(), y.data(), output.data(), sigmoid_std,
                       sigmoid_ref);

        const auto atan_ref = [](double a, double b) { return std::atan2(b, a); };
        fill_binary_inputs("fast_atan2", x.data(), y.data());
        const double atan_std = run_binary_baseline(
            "fast_atan2", "src/config.py x,y=[-10, 10], axes and origin", x.data(),
            y.data(), output.data(),
            [](float a, float b) { return std::atan2(b, a); }, atan_ref);
        RUN_BINARY_TIER("fast_atan2", "High-Prec", fast_atan2_tier3_scalar,
                        fast_atan2_tier3_avx2, fast_atan2_tier3_avx512,
                        x.data(), y.data(), output.data(), atan_std, atan_ref);

        const auto hypot_ref = [](double a, double b) {
            return std::hypot(a, b);
        };
        fill_binary_inputs("fast_hypot", x.data(), y.data());
        const double hypot_std = run_binary_baseline(
            "fast_hypot", "src/config.py x,y=[-100, 100], near-zero and large",
            x.data(), y.data(), output.data(),
            [](float a, float b) { return std::hypot(a, b); }, hypot_ref);
        RUN_BINARY_TIER("fast_hypot", "Balanced", fast_hypot_tier2_scalar,
                        fast_hypot_tier2_avx2, fast_hypot_tier2_avx512,
                        x.data(), y.data(), output.data(), hypot_std, hypot_ref);
        RUN_BINARY_TIER("fast_hypot", "High-Prec", fast_hypot_tier3_scalar,
                        fast_hypot_tier3_avx2, fast_hypot_tier3_avx512,
                        x.data(), y.data(), output.data(), hypot_std, hypot_ref);

        const auto pow_ref = [](double a, double b) { return std::pow(a, b); };
        fill_binary_inputs("fast_pow", x.data(), y.data());
        const double pow_std = run_binary_baseline(
            "fast_pow", "src/config.py x=[0.1, 10], y=[-3, 3], positive bases",
            x.data(), y.data(), output.data(),
            [](float a, float b) { return std::pow(a, b); }, pow_ref);
        RUN_BINARY_TIER("fast_pow", "High-Prec", fast_pow_tier3_scalar,
                        fast_pow_tier3_avx2, fast_pow_tier3_avx512, x.data(),
                        y.data(), output.data(), pow_std, pow_ref);

        const auto erf_ref = [](double a, double) { return std::erf(a); };
        fill_unary_inputs("fast_erf", x.data(), y.data());
        const double erf_std = run_unary_baseline(
            "fast_erf", "src/config.py x=[-4, 4]", x.data(), y.data(),
            output.data(), [](float a) { return std::erf(a); }, erf_ref);
        RUN_UNARY_SOA_TIER("fast_erf", "Ultra-Fast", fast_erf_tier1_scalar,
                           fast_erf_tier1_avx2, fast_erf_tier1_avx512, x.data(),
                           y.data(), output.data(), erf_std, erf_ref);

        const auto gaussian_ref = [](double a, double) { return std::exp(-a * a); };
        fill_unary_inputs("fast_gaussian", x.data(), y.data());
        const double gaussian_std = run_unary_baseline(
            "fast_gaussian", "src/config.py x=[-4, 4]", x.data(), y.data(),
            output.data(),
            [](float a) { return std::exp(-a * a); }, gaussian_ref);
        RUN_UNARY_SOA_TIER("fast_gaussian", "Ultra-Fast", fast_gaussian_tier1_scalar,
                           fast_gaussian_tier1_avx2, fast_gaussian_tier1_avx512,
                           x.data(), y.data(), output.data(), gaussian_std,
                           gaussian_ref);
        RUN_UNARY_SOA_TIER("fast_gaussian", "Balanced", fast_gaussian_tier2_scalar,
                           fast_gaussian_tier2_avx2, fast_gaussian_tier2_avx512,
                           x.data(), y.data(), output.data(), gaussian_std,
                           gaussian_ref);

        const auto bessel_ref = [](double a, double) { return std::cyl_bessel_j(0, a); };
        fill_unary_inputs("fast_bessel_j0", x.data(), y.data());
        const double bessel_std = run_unary_baseline(
            "fast_bessel_j0", "src/config.py x=[0, 15]", x.data(), y.data(),
            output.data(),
            [](float a) { return static_cast<float>(std::cyl_bessel_j(0, a)); },
            bessel_ref);
        RUN_UNARY_SOA_TIER("fast_bessel_j0", "Ultra-Fast", fast_bessel_j0_tier1_scalar,
                           fast_bessel_j0_tier1_avx2, fast_bessel_j0_tier1_avx512,
                           x.data(), y.data(), output.data(), bessel_std,
                           bessel_ref);
        RUN_UNARY_SOA_TIER("fast_bessel_j0", "Balanced", fast_bessel_j0_tier2_scalar,
                           fast_bessel_j0_tier2_avx2, fast_bessel_j0_tier2_avx512,
                           x.data(), y.data(), output.data(), bessel_std,
                           bessel_ref);
        RUN_UNARY_SOA_TIER("fast_bessel_j0", "High-Prec", fast_bessel_j0_tier3_scalar,
                           fast_bessel_j0_tier3_avx2, fast_bessel_j0_tier3_avx512,
                           x.data(), y.data(), output.data(), bessel_std,
                           bessel_ref);

        const auto exp_decay_ref = [](double a, double) { return std::exp(-a); };
        fill_unary_inputs("fast_exp_decay", x.data(), y.data());
        const double exp_decay_std = run_unary_baseline(
            "fast_exp_decay", "src/config.py x=[0, 20]", x.data(), y.data(),
            output.data(), [](float a) { return std::exp(-a); }, exp_decay_ref);
        RUN_UNARY_SOA_TIER("fast_exp_decay", "Balanced", fast_exp_decay_tier2_scalar,
                           fast_exp_decay_tier2_avx2, fast_exp_decay_tier2_avx512,
                           x.data(), y.data(), output.data(), exp_decay_std,
                           exp_decay_ref);
        RUN_UNARY_SOA_TIER("fast_exp_decay", "High-Prec", fast_exp_decay_tier3_scalar,
                           fast_exp_decay_tier3_avx2, fast_exp_decay_tier3_avx512,
                           x.data(), y.data(), output.data(), exp_decay_std,
                           exp_decay_ref);

        const auto gravity_ref = [](double a, double) {
            return 1.0 / std::pow(a + 0.01, 1.5);
        };
        fill_unary_inputs("fast_gravity_falloff", x.data(), y.data());
        const double gravity_std = run_unary_baseline(
            "fast_gravity_falloff", "src/config.py x=[0, 100]", x.data(), y.data(),
            output.data(),
            [](float a) { return 1.0f / std::pow(a + 0.01f, 1.5f); },
            gravity_ref);
        RUN_UNARY_SOA_TIER("fast_gravity_falloff", "High-Prec",
                           fast_gravity_falloff_tier3_scalar,
                           fast_gravity_falloff_tier3_avx2,
                           fast_gravity_falloff_tier3_avx512, x.data(), y.data(),
                           output.data(), gravity_std, gravity_ref);

        const auto slerp_ref = [](double a, double b) {
            const double dot = std::fmin(std::fmax(a, 0.0), 1.0);
            const double t = std::fmin(std::fmax(b, 0.0), 1.0);
            const double theta = std::acos(dot);
            const double sin_theta = std::sin(theta);
            if (sin_theta > 1.0e-8) {
                return std::sin((1.0 - t) * theta) / sin_theta;
            }
            return 1.0 - t;
        };
        fill_binary_inputs("fast_quat_slerp_approx", x.data(), y.data());
        const double slerp_std = run_binary_baseline(
            "fast_quat_slerp_approx", "src/config.py x,y=[0, 1]", x.data(),
            y.data(), output.data(),
            [](float a, float b) {
                const float dot = std::fmin(std::fmax(a, 0.0f), 1.0f);
                const float t = std::fmin(std::fmax(b, 0.0f), 1.0f);
                const float theta = std::acos(dot);
                const float sin_theta = std::sin(theta);
                return sin_theta > 1.0e-8f
                           ? std::sin((1.0f - t) * theta) / sin_theta
                           : 1.0f - t;
            },
            slerp_ref);
        RUN_BINARY_SOA_TIER("fast_quat_slerp_approx", "High-Prec",
                            fast_quat_slerp_approx_tier3_scalar,
                            fast_quat_slerp_approx_tier3_avx2,
                            fast_quat_slerp_approx_tier3_avx512, x.data(), y.data(),
                            output.data(), slerp_std, slerp_ref);

        const auto smoothstep_ref = [](double a, double) {
            const double t = std::fmin(std::fmax(a, 0.0), 1.0);
            return t * t * (3.0 - 2.0 * t);
        };
        fill_unary_inputs("fast_smoothstep_hermite", x.data(), y.data());
        const double smoothstep_std = run_unary_baseline(
            "fast_smoothstep_hermite", "src/config.py x=[0, 1]", x.data(),
            y.data(), output.data(),
            [](float a) {
                const float t = std::fmin(std::fmax(a, 0.0f), 1.0f);
                return t * t * (3.0f - 2.0f * t);
            },
            smoothstep_ref);
        RUN_UNARY_SOA_TIER("fast_smoothstep_hermite", "Ultra-Fast",
                           fast_smoothstep_hermite_tier1_scalar,
                           fast_smoothstep_hermite_tier1_avx2,
                           fast_smoothstep_hermite_tier1_avx512, x.data(), y.data(),
                           output.data(), smoothstep_std, smoothstep_ref);

        const auto inv_sqrt_ref = [](double a, double) { return 1.0 / std::sqrt(a); };
        fill_unary_inputs("fast_inv_sqrt_rsqrt", x.data(), y.data());
        const double inv_sqrt_std = run_unary_baseline(
            "fast_inv_sqrt_rsqrt", "src/config.py log-grid x=[1e-4, 1e4]",
            x.data(), y.data(), output.data(),
            [](float a) { return 1.0f / std::sqrt(a); }, inv_sqrt_ref);
        RUN_UNARY_SOA_TIER("fast_inv_sqrt_rsqrt", "Balanced",
                           fast_inv_sqrt_rsqrt_tier2_scalar,
                           fast_inv_sqrt_rsqrt_tier2_avx2,
                           fast_inv_sqrt_rsqrt_tier2_avx512, x.data(), y.data(),
                           output.data(), inv_sqrt_std, inv_sqrt_ref);
        RUN_UNARY_SOA_TIER("fast_inv_sqrt_rsqrt", "High-Prec",
                           fast_inv_sqrt_rsqrt_tier3_scalar,
                           fast_inv_sqrt_rsqrt_tier3_avx2,
                           fast_inv_sqrt_rsqrt_tier3_avx512, x.data(), y.data(),
                           output.data(), inv_sqrt_std, inv_sqrt_ref);

        print_markdown();
        write_json_report(runtime_avx2, runtime_avx512);
        std::cout << "\nJSON report written to native_bench_results.json\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }
}
