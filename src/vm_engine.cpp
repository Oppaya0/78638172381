#define VM_ENGINE_BUILDING_DLL
#include "vm_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

static inline int32_t f2i(float v) noexcept {
    int32_t i;
    std::memcpy(&i, &v, sizeof(float));
    return i;
}

static inline float i2f(int32_t i) noexcept {
    float v;
    std::memcpy(&v, &i, sizeof(int32_t));
    return v;
}

// Mirror vm_core.clamp_finite_i2f / generated code: exponent-all-ones
// (Inf/NaN) bit patterns clamp to signed FLT_MAX instead of propagating.
static inline float clamp_finite_i2f(int32_t bits) noexcept {
    uint32_t u = static_cast<uint32_t>(bits);
    if ((u & 0x7f800000u) == 0x7f800000u) {
        u = (u & 0x80000000u) | 0x7f7fffffu;
    }
    float v;
    std::memcpy(&v, &u, sizeof(float));
    return v;
}

static inline void sincos_reduced(float x, float& out_sin, float& out_cos) noexcept {
    const int q = static_cast<int>(std::nearbyint(static_cast<double>(x) * 0.63661977236758134308));
    const float r = x - static_cast<float>(q) * 1.57079632679489661923f;
    const float z = r * r;
    const float sin_r = r * (1.0f + z * (
        -0.16666666666666666667f + z * (
            0.00833333333333333333f + z * (
                -0.00019841269841269841f + z * 0.00000275573192239859f
            )
        )
    ));
    const float cos_r = 1.0f + z * (
        -0.5f + z * (
            0.04166666666666666667f + z * (
                -0.00138888888888888889f + z * 0.00002480158730158730f
            )
        )
    );
    switch (static_cast<unsigned>(q) & 3u) {
        case 0u: out_sin = sin_r; out_cos = cos_r; break;
        case 1u: out_sin = cos_r; out_cos = -sin_r; break;
        case 2u: out_sin = -sin_r; out_cos = -cos_r; break;
        default: out_sin = -cos_r; out_cos = sin_r; break;
    }
}

static inline float atan2_octant(float x, float y) noexcept {
    const float ax = std::fabs(x);
    const float ay = std::fabs(y);
    const float lo = ax < ay ? ax : ay;
    const float hi = ax < ay ? ay : ax;
    const float ratio = lo / (hi + 1.0e-30f);
    const float z = ratio * ratio;
    const float poly = 0.9998660f + z * (
        -0.3302995f + z * (
            0.1801410f + z * (-0.0851330f + z * 0.0208351f)
        )
    );
    float angle = ratio * poly;
    if (ay > ax) angle = 1.5707963267948966f - angle;
    if (f2i(x) < 0) angle = 3.141592653589793f - angle;
    if (f2i(y) < 0) angle = -angle;
    return angle;
}

// ABI bounds: the interpreter trusts prog/consts shapes only after this
// pass. Register operands must address the 12-entry regs file built in
// eval_point (0..3 writable, 4=x, 5=y, 6..11=c0..c5); destinations must
// be writable registers.
static inline bool valid_program(const int32_t* prog, int prog_len) noexcept {
    if (prog == nullptr || prog_len <= 0 || prog_len > 1024) return false;
    for (int i = 0; i < prog_len; ++i) {
        const int32_t* ins = prog + i * 5;
        if (ins[0] < 0 || ins[0] > 24) return false;
        if (ins[1] < 0 || ins[1] >= 4) return false;
        if (ins[2] < 0 || ins[2] >= 12) return false;
        if (ins[3] < 0 || ins[3] >= 12) return false;
        if (ins[4] < 0 || ins[4] >= 12) return false;
    }
    return true;
}

static inline bool eval_point(
    const int32_t* prog, int prog_len, const float* consts,
    float x, float y, float& out_r0, float& out_r1
) noexcept {
    float regs[12] = {
        x, 0.0f, 0.0f, 0.0f, x, y,
        consts[0], consts[1], consts[2], consts[3], consts[4], consts[5]
    };

    for (int i = 0; i < prog_len; ++i) {
        const int32_t op = prog[i * 5 + 0];
        if (op == 0) continue;
        const int32_t dst = prog[i * 5 + 1];
        const float v1 = regs[prog[i * 5 + 2]];
        const float v2 = regs[prog[i * 5 + 3]];
        float res = 0.0f;

        switch (op) {
            case 1: res = v1; break;
            case 2: res = v1 + v2; break;
            case 3: res = v1 - v2; break;
            case 4: res = v1 * v2; break;
            case 5: res = std::fmaf(v1, v2, regs[prog[i * 5 + 4]]); break;
            case 6: {
                float d = v1;
                if (std::fabs(d) < 1.0e-30f) d = std::copysign(1.0e-30f, d);
                res = 1.0f / d;
                break;
            }
            case 7: res = v1 > 0.0f ? v1 : 0.0f; break;
            case 8: res = std::fabs(v1); break;
            case 9: res = v1 < v2 ? v1 : v2; break;
            case 10: res = v1 > v2 ? v1 : v2; break;
            case 11: res = clamp_finite_i2f(f2i(v2) - (f2i(v1) >> 1)); break;
            case 12: res = clamp_finite_i2f(f2i(v1) ^ f2i(v2)); break;
            case 13: res = clamp_finite_i2f(f2i(v1) & f2i(v2)); break;
            case 14: res = clamp_finite_i2f(f2i(v1) >> 1); break;
            case 15:
                // Match vm_core/scalar codegen: in-range finite -> trunc
                // int bits (then clamped), otherwise 0.0f. Never aborts.
                if (std::isfinite(v1) && v1 >= -2147483648.0f && v1 < 2147483648.0f) {
                    res = clamp_finite_i2f(static_cast<int32_t>(v1));
                } else {
                    res = 0.0f;
                }
                break;
            case 16: res = static_cast<float>(f2i(v1)); break;
            case 17: res = (v1 < 0.0f) ? v2 : regs[prog[i * 5 + 4]]; break;
            case 18: {
                const float mag = std::fabs(v1);
                if (mag == 0.0f) res = 0.0f;
                else {
                    int32_t bits = f2i(mag);
                    int32_t exp = (bits >> 23) & 0xff;
                    if (exp == 0) {
                        bits = f2i(mag * 8388608.0f);
                        exp = ((bits >> 23) & 0xff) - 150;
                    } else {
                        exp -= 127;
                    }
                    res = static_cast<float>(exp);
                }
                break;
            }
            case 19: {
                const float mag = std::fabs(v1);
                if (mag == 0.0f) res = 0.0f;
                else {
                    int32_t bits = f2i(mag);
                    if (((bits >> 23) & 0xff) == 0) bits = f2i(mag * 8388608.0f);
                    res = i2f((bits & 0x007fffff) | 0x3f800000);
                }
                break;
            }
            case 20:
                if (v2 >= -1000.0f && v2 <= 1000.0f) res = std::ldexp(v1, static_cast<int>(v2));
                else return false;
                break;
            case 21: res = std::nearbyint(v1); break;
            case 22: sincos_reduced(v1, res, regs[1]); break;
            case 23: {
                // Match vm_core/codegen: sign bit preserved bit-exactly
                // (incl. -0.0); magnitude bits /3 + seed, sign re-applied.
                const int32_t raw = f2i(v1);
                const int32_t sign = raw & static_cast<int32_t>(0x80000000u);
                const int32_t magnitude_bits = f2i(std::fabs(v1)) & 0x7fffffff;
                const int32_t estimate_bits = magnitude_bits / 3 + 0x2a5137a0;
                res = i2f((estimate_bits & 0x7fffffff) | sign);
                break;
            }
            case 24: res = atan2_octant(v1, v2); break;
            default: break;
        }

        if (!std::isfinite(res)) return false;
        if (dst >= 0 && dst < 4) regs[dst] = res;
    }

    out_r0 = regs[0];
    out_r1 = regs[1];
    return true;
}

VM_ENGINE_API int eval_batch(
    const int32_t* prog, int prog_len, const float* consts,
    const float* X, const float* Y, float* out, int n, int is_pair
) {
    if (!valid_program(prog, prog_len) || consts == nullptr ||
        X == nullptr || Y == nullptr || out == nullptr || n < 0) {
        return 0;
    }
    int ok = 1;
    #pragma omp parallel for reduction(&:ok) schedule(static) if(n >= 4096)
    for (int i = 0; i < n; ++i) {
        if (!ok) continue;
        float r0 = 0.0f, r1 = 0.0f;
        if (!eval_point(prog, prog_len, consts, X[i], Y[i], r0, r1)) {
            ok = 0;
            continue;
        }
        if (is_pair) {
            out[i] = r0;
            out[n + i] = r1;
        } else {
            out[i] = r0;
        }
    }
    return ok;
}

VM_ENGINE_API void run_exam(
    const int32_t* prog, int prog_len, const float* consts,
    const float* X, const float* Y, const float* Z_val,
    int n, int is_pair, int use_abs_error, double* out_mean, double* out_max
) {
    if (!valid_program(prog, prog_len) || consts == nullptr ||
        X == nullptr || Y == nullptr || Z_val == nullptr ||
        out_mean == nullptr || out_max == nullptr || n < 0) {
        if (out_mean != nullptr) *out_mean = std::numeric_limits<double>::infinity();
        if (out_max != nullptr) *out_max = std::numeric_limits<double>::infinity();
        return;
    }
    double sum_err = 0.0;
    double max_err = 0.0;
    int invalid = 0;

    // MSVC classic OpenMP lacks reduction(max:); use a thread-local max
    // merged once per thread instead of a critical section per element.
    #pragma omp parallel reduction(+:sum_err) reduction(|:invalid)
    {
        double local_max = 0.0;
        #pragma omp for schedule(static)
        for (int i = 0; i < n; ++i) {
        float r0 = 0.0f, r1 = 0.0f;
        if (!eval_point(prog, prog_len, consts, X[i], Y[i], r0, r1)) {
            invalid = 1;
            continue;
        }
        double err = 0.0;
        if (is_pair) {
            const double es = std::fabs(static_cast<double>(r0) - static_cast<double>(Z_val[i]));
            const double ec = std::fabs(static_cast<double>(r1) - static_cast<double>(Z_val[n + i]));
            err = (es + ec) * 0.5;
        } else {
            const double zt = static_cast<double>(Z_val[i]);
            const double diff = std::fabs(static_cast<double>(r0) - zt);
            err = use_abs_error ? diff : (diff / std::max(std::fabs(zt), 1e-3));
        }
            sum_err += err;
            if (err > local_max) local_max = err;
        }
        #pragma omp critical
        { if (local_max > max_err) max_err = local_max; }
    }

    if (invalid) {
        *out_mean = std::numeric_limits<double>::infinity();
        *out_max = std::numeric_limits<double>::infinity();
        return;
    }
    const double scale = use_abs_error ? 1.0 : 100.0;
    *out_mean = (sum_err / static_cast<double>(n)) * scale;
    *out_max = max_err * scale;
}
