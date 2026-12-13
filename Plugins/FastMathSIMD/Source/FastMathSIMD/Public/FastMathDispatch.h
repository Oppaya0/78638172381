#pragma once

#include "FastMathKernels.h"

#if defined(FASTMATHSIMD_STANDALONE)
#define FASTMATHSIMD_DISPATCH_API
#else
#define FASTMATHSIMD_DISPATCH_API FASTMATHSIMD_API
#endif

enum class EFastMathSIMDMode : std::uint8_t {
    Automatic,
    Scalar,
    AVX2,
    AVX512
};

FASTMATHSIMD_DISPATCH_API const char* FastMathGetActiveSIMDInstructionSet() noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathIsSIMDModeSupported(
    EFastMathSIMDMode mode) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathSetForcedSIMDMode(
    EFastMathSIMDMode mode) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathClearForcedSIMDMode() noexcept;

FASTMATHSIMD_DISPATCH_API bool FastMathBatchUnary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchBinary(
    EFastMathBinaryOperation operation, const float* first, const float* second,
    float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchSinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchNormalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchDistance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchNormalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchSmoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic = false) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchQuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API bool FastMathBatchGravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept;
