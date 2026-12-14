#pragma once

#include "FastMathKernels.h"

#include <cstddef>
#include <cstdint>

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

using FFastMathUnaryKernel = void (*)(
    EFastMathUnaryOperation, const float*, float*, std::size_t) noexcept;
using FFastMathBinaryKernel = void (*)(
    EFastMathBinaryOperation, const float*, const float*, float*,
    std::size_t) noexcept;
using FFastMathSinCosKernel = void (*)(
    const float*, float*, float*, std::size_t) noexcept;
using FFastMathNormalize2DKernel = void (*)(
    const float*, const float*, float*, float*, std::size_t) noexcept;
using FFastMathDistance3DKernel = void (*)(
    const float*, const float*, const float*, float*, std::size_t) noexcept;
using FFastMathNormalize3DKernel = void (*)(
    const float*, const float*, const float*, float*, float*, float*,
    std::size_t) noexcept;
using FFastMathExpDecayKernel = void (*)(
    const float*, const float*, const float*, const float*, float*,
    std::size_t) noexcept;
using FFastMathSmoothstepKernel = void (*)(
    const float*, const float*, const float*, float*, std::size_t,
    bool) noexcept;
using FFastMathQuatSlerpKernel = void (*)(
    const float*, const float*, const float*, const float*, const float*,
    const float*, const float*, const float*, const float*, float*, float*,
    float*, float*, std::size_t) noexcept;
using FFastMathGravityFalloffKernel = void (*)(
    const float*, float, float*, std::size_t) noexcept;

// AVX2 backend (FastMath_AVX2.cpp).
FASTMATHSIMD_DISPATCH_API void FastMathAVX2Unary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2Binary(
    EFastMathBinaryOperation operation, const float* first,
    const float* second, float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2SinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2Normalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2Distance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2Normalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2ExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2Smoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2QuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX2GravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept;

// AVX-512 backend (FastMath_AVX512.cpp).
FASTMATHSIMD_DISPATCH_API void FastMathAVX512Unary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512Binary(
    EFastMathBinaryOperation operation, const float* first,
    const float* second, float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512SinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512Normalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512Distance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512Normalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512ExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512Smoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512QuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathAVX512GravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept;

// Scalar backend (FastMath_Scalar.cpp); also used as the tail handler by the
// AVX2/AVX-512 translation units.
FASTMATHSIMD_DISPATCH_API void FastMathScalarUnary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarBinary(
    EFastMathBinaryOperation operation, const float* first,
    const float* second, float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarSinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarNormalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarDistance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarNormalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarSmoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarQuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept;
FASTMATHSIMD_DISPATCH_API void FastMathScalarGravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept;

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
