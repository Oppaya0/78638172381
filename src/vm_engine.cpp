#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <limits>

#if defined(_MSC_VER)
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C"
#endif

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
            case 11: res = i2f(f2i(v2) - (f2i(v1) >> 1)); break;
            case 12: res = i2f(f2i(v1) ^ f2i(v2)); break;
            case 13: res = i2f(f2i(v1) & f2i(v2)); break;
            case 14: res = i2f(f2i(v1) >> 1); break;
            case 15:
                if (v1 >= -2147483000.0f && v1 <= 2147483000.0f) res = i2f(static_cast<int32_t>(v1));
                else return false;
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
                const int32_t mb = f2i(std::fabs(v1));
                if (mb == 0) res = 0.0f;
                else {
                    res = i2f(mb / 3 + 0x2a5137a0);
                    if (v1 < 0.0f) res = i2f(f2i(res) | static_cast<int32_t>(0x80000000u));
                }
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

EXPORT int eval_batch(
    const int32_t* prog, int prog_len, const float* consts,
    const float* X, const float* Y, float* out, int n, int is_pair
) {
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

EXPORT void run_exam(
    const int32_t* prog, int prog_len, const float* consts,
    const float* X, const float* Y, const float* Z_val,
    int n, int is_pair, int use_abs_error, double* out_mean, double* out_max
) {
    double sum_err = 0.0;
    double max_err = 0.0;
    int invalid = 0;

    #pragma omp parallel for reduction(+:sum_err) reduction(|:invalid) schedule(static)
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
        #pragma omp critical
        { if (err > max_err) max_err = err; }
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
