#pragma once

#include "FastMathKernels.h"

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4189)
#endif

#include "Kernels/fast_atan2_kernels.hpp"
#include "Kernels/fast_cbrt_kernels.hpp"
#include "Kernels/fast_exp_kernels.hpp"
#include "Kernels/fast_gelu_kernels.hpp"
#include "Kernels/fast_hypot_kernels.hpp"
#include "Kernels/fast_log_kernels.hpp"
#include "Kernels/fast_pow_kernels.hpp"
#include "Kernels/fast_sigmoid_kernels.hpp"
#include "Kernels/fast_silu_kernels.hpp"
#include "Kernels/fast_sin_cos_kernels.hpp"
#include "Kernels/fast_erf_kernels.hpp"
#include "Kernels/fast_gaussian_kernels.hpp"
#include "Kernels/fast_rsqrt_kernels.hpp"

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

#include <cmath>

namespace FastMathDetail {

inline float SigmoidValue(float x) noexcept;
inline float SiLUValue(float x) noexcept;
inline float GELUValue(float x) noexcept;

inline float UnaryValue(
    EFastMathUnaryOperation operation, float value) noexcept
{
    switch (operation) {
    case EFastMathUnaryOperation::Exp:
        return fast_exp_tier2_scalar(value);
    case EFastMathUnaryOperation::Log:
        return fast_log_tier3_scalar(value);
    case EFastMathUnaryOperation::Cbrt:
        return fast_cbrt_tier3_scalar(value);
    case EFastMathUnaryOperation::Sigmoid:
        return SigmoidValue(value);
    case EFastMathUnaryOperation::SiLU:
        return SiLUValue(value);
    case EFastMathUnaryOperation::GELU:
        return GELUValue(value);
    case EFastMathUnaryOperation::Erf:
        return fast_erf_tier1_scalar(value);
    case EFastMathUnaryOperation::Gaussian:
        return fast_gaussian_tier2_scalar(value);
    case EFastMathUnaryOperation::Rsqrt:
        return fast_rsqrt_tier2_scalar(value);
    }
    return value;
}

inline float BinaryValue(
    EFastMathBinaryOperation operation, float first, float second) noexcept
{
    switch (operation) {
    case EFastMathBinaryOperation::Atan2:
        return fast_atan2_tier3_scalar(second, first);
    case EFastMathBinaryOperation::Distance2D:
        return std::hypot(first, second);
    case EFastMathBinaryOperation::Pow:
        return fast_pow_tier3_scalar(first, second);
    case EFastMathBinaryOperation::Hypot:
        return fast_hypot_tier3_scalar(first, second);
    }
    return first;
}

inline void SinCosValue(
    float input, float* outputSin, float* outputCos) noexcept
{
    fast_sin_cos_tier2_scalar(input, outputSin, outputCos);
}

inline void Normalize2DValue(
    float x, float y, float* outputX, float* outputY) noexcept
{
    const float length = std::sqrt(x * x + y * y);
    if (length == 0.0f) {
        *outputX = 0.0f;
        *outputY = 0.0f;
    } else {
        *outputX = x / length;
        *outputY = y / length;
    }
}

inline float SigmoidValue(float x) noexcept
{
    const float e = std::exp(-std::fabs(x));
    return x >= 0.0f ? 1.0f / (1.0f + e) : e / (1.0f + e);
}

inline float SiLUValue(float x) noexcept
{
    return x * SigmoidValue(x);
}

inline float GELUValue(float x) noexcept
{
    constexpr float kSqrtTwoOverPi = 0.7978845608028654f;
    constexpr float kCubic = 0.044715f;
    const float inner = kSqrtTwoOverPi * (x + kCubic * x * x * x);
    const float tanhApprox = 2.0f / (1.0f + std::exp(-2.0f * inner)) - 1.0f;
    return 0.5f * x * (1.0f + tanhApprox);
}

inline float SmoothstepValue(float edge0, float edge1, float value, bool quintic) noexcept
{
    const double width = static_cast<double>(edge1) - edge0;
    const double equalEdges = static_cast<double>(width == 0.0);
    const double safeWidth = width + equalEdges;
    const double t = std::fmin(
        std::fmax(
            (static_cast<double>(value) - edge0) / safeWidth, 0.0),
        1.0);
    double result;
    if (quintic) {
        result = t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
    } else {
        result = t * t * (3.0 - 2.0 * t);
    }
    const double step = static_cast<double>(value >= edge0);
    return static_cast<float>(
        result * (1.0 - equalEdges) + step * equalEdges);
}

inline void QuatSlerpValue(
    float ax, float ay, float az, float aw,
    float bx, float by, float bz, float bw, float alpha,
    float* outX, float* outY, float* outZ, float* outW) noexcept
{
    float dot = ax * bx + ay * by + az * bz + aw * bw;
    const float hemisphere = std::copysign(1.0f, dot);
    dot = std::fabs(dot);
    bx *= hemisphere;
    by *= hemisphere;
    bz *= hemisphere;
    bw *= hemisphere;
    dot = std::fmin(std::fmax(dot, 0.0f), 1.0f);
    float weightA;
    float weightB;
    if (dot > 0.9995f) {
        weightA = 1.0f - alpha;
        weightB = alpha;
    } else {
        const float angle = std::acos(dot);
        const float inverseSine = 1.0f / std::sin(angle);
        weightA = std::sin((1.0f - alpha) * angle) * inverseSine;
        weightB = std::sin(alpha * angle) * inverseSine;
    }
    float x = weightA * ax + weightB * bx;
    float y = weightA * ay + weightB * by;
    float z = weightA * az + weightB * bz;
    float w = weightA * aw + weightB * bw;
    const float inverseLength = 1.0f / std::sqrt(x * x + y * y + z * z + w * w);
    x *= inverseLength;
    y *= inverseLength;
    z *= inverseLength;
    w *= inverseLength;
    *outX = x;
    *outY = y;
    *outZ = z;
    *outW = w;
}

}
