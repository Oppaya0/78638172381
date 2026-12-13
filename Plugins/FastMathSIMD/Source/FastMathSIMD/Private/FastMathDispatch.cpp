#include "FastMathDispatch.h"

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace {

struct FFastMathFunctionTable {
    const char* Name;
    FFastMathUnaryKernel Unary;
    FFastMathBinaryKernel Binary;
    FFastMathSinCosKernel SinCos;
    FFastMathNormalize2DKernel Normalize2D;
    FFastMathDistance3DKernel Distance3D;
    FFastMathNormalize3DKernel Normalize3D;
    FFastMathExpDecayKernel ExpDecay;
    FFastMathSmoothstepKernel Smoothstep;
    FFastMathQuatSlerpKernel QuatSlerp;
    FFastMathGravityFalloffKernel GravityFalloff;
};

const FFastMathFunctionTable GScalarFunctions{
    "Scalar",
    &FastMathScalarUnary,
    &FastMathScalarBinary,
    &FastMathScalarSinCos,
    &FastMathScalarNormalize2D,
    &FastMathScalarDistance3D,
    &FastMathScalarNormalize3D,
    &FastMathScalarExpDecay,
    &FastMathScalarSmoothstep,
    &FastMathScalarQuatSlerp,
    &FastMathScalarGravityFalloff};

const FFastMathFunctionTable GAVX2Functions{
    "AVX2",
    &FastMathAVX2Unary,
    &FastMathAVX2Binary,
    &FastMathAVX2SinCos,
    &FastMathAVX2Normalize2D,
    &FastMathAVX2Distance3D,
    &FastMathAVX2Normalize3D,
    &FastMathAVX2ExpDecay,
    &FastMathAVX2Smoothstep,
    &FastMathAVX2QuatSlerp,
    &FastMathAVX2GravityFalloff};

const FFastMathFunctionTable GAVX512Functions{
    "AVX-512",
    &FastMathAVX512Unary,
    &FastMathAVX512Binary,
    &FastMathAVX512SinCos,
    &FastMathAVX512Normalize2D,
    &FastMathAVX512Distance3D,
    &FastMathAVX512Normalize3D,
    &FastMathAVX512ExpDecay,
    &FastMathAVX512Smoothstep,
    &FastMathAVX512QuatSlerp,
    &FastMathAVX512GravityFalloff};

std::atomic<EFastMathSIMDMode> GForcedMode{EFastMathSIMDMode::Automatic};

bool DetectAVX2() noexcept
{
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    int registers[4]{};
    __cpuid(registers, 0);
    if (registers[0] < 7) {
        return false;
    }

    __cpuidex(registers, 1, 0);
    constexpr int kOsXsave = 1 << 27;
    constexpr int kAvx = 1 << 28;
    if ((registers[2] & (kOsXsave | kAvx)) != (kOsXsave | kAvx)) {
        return false;
    }

    const std::uint64_t xcr0 = _xgetbv(0);
    if ((xcr0 & 0x6u) != 0x6u) {
        return false;
    }

    __cpuidex(registers, 7, 0);
    constexpr int kAvx2 = 1 << 5;
    return (registers[1] & kAvx2) != 0;
#else
    return false;
#endif
}

bool DetectAVX512() noexcept
{
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    int registers[4]{};
    __cpuid(registers, 0);
    if (registers[0] < 7) {
        return false;
    }

    __cpuidex(registers, 1, 0);
    constexpr int kOsXsave = 1 << 27;
    constexpr int kAvx = 1 << 28;
    if ((registers[2] & (kOsXsave | kAvx)) != (kOsXsave | kAvx)) {
        return false;
    }

    constexpr std::uint64_t kAVX512XState = 0xE6u;
    const std::uint64_t xcr0 = _xgetbv(0);
    if ((xcr0 & kAVX512XState) != kAVX512XState) {
        return false;
    }

    __cpuidex(registers, 7, 0);
    constexpr int kAVX512F = 1 << 16;
    return (registers[1] & kAVX512F) != 0;
#else
    return false;
#endif
}

EFastMathSIMDMode DetectBestMode() noexcept
{
    if (DetectAVX512()) {
        return EFastMathSIMDMode::AVX512;
    }
    if (DetectAVX2()) {
        return EFastMathSIMDMode::AVX2;
    }
    return EFastMathSIMDMode::Scalar;
}

const FFastMathFunctionTable& FunctionsFor(EFastMathSIMDMode mode) noexcept
{
    switch (mode) {
    case EFastMathSIMDMode::AVX512:
        return GAVX512Functions;
    case EFastMathSIMDMode::AVX2:
        return GAVX2Functions;
    case EFastMathSIMDMode::Scalar:
    case EFastMathSIMDMode::Automatic:
        return GScalarFunctions;
    }
    return GScalarFunctions;
}

const FFastMathFunctionTable& ActiveFunctions() noexcept
{
    const EFastMathSIMDMode forced = GForcedMode.load(std::memory_order_relaxed);
    if (forced != EFastMathSIMDMode::Automatic) {
        return FunctionsFor(forced);
    }
    static const EFastMathSIMDMode bestMode = DetectBestMode();
    return FunctionsFor(bestMode);
}

bool ValidInput(const void* pointer, std::size_t count) noexcept
{
    return count == 0 || pointer != nullptr;
}

bool ValidUnaryOperation(EFastMathUnaryOperation operation) noexcept
{
    switch (operation) {
    case EFastMathUnaryOperation::Exp:
    case EFastMathUnaryOperation::Log:
    case EFastMathUnaryOperation::Cbrt:
    case EFastMathUnaryOperation::Sigmoid:
    case EFastMathUnaryOperation::SiLU:
    case EFastMathUnaryOperation::GELU:
    case EFastMathUnaryOperation::Erf:
    case EFastMathUnaryOperation::Gaussian:
    case EFastMathUnaryOperation::Rsqrt:
        return true;
    }
    return false;
}

bool ValidBinaryOperation(EFastMathBinaryOperation operation) noexcept
{
    switch (operation) {
    case EFastMathBinaryOperation::Atan2:
    case EFastMathBinaryOperation::Distance2D:
    case EFastMathBinaryOperation::Pow:
    case EFastMathBinaryOperation::Hypot:
        return true;
    }
    return false;
}

}

bool FastMathIsSIMDModeSupported(EFastMathSIMDMode mode) noexcept
{
    switch (mode) {
    case EFastMathSIMDMode::Automatic:
    case EFastMathSIMDMode::Scalar:
        return true;
    case EFastMathSIMDMode::AVX2:
        return DetectAVX2();
    case EFastMathSIMDMode::AVX512:
        return DetectAVX512();
    }
    return false;
}

bool FastMathSetForcedSIMDMode(EFastMathSIMDMode mode) noexcept
{
    if (!FastMathIsSIMDModeSupported(mode)) {
        return false;
    }
    GForcedMode.store(mode, std::memory_order_relaxed);
    return true;
}

void FastMathClearForcedSIMDMode() noexcept
{
    GForcedMode.store(EFastMathSIMDMode::Automatic, std::memory_order_relaxed);
}

const char* FastMathGetActiveSIMDInstructionSet() noexcept
{
    return ActiveFunctions().Name;
}

bool FastMathBatchUnary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept
{
    if (!ValidUnaryOperation(operation) || !ValidInput(input, count) ||
        !ValidInput(output, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().Unary(operation, input, output, count);
    }
    return true;
}

bool FastMathBatchBinary(
    EFastMathBinaryOperation operation, const float* first, const float* second,
    float* output, std::size_t count) noexcept
{
    if (!ValidBinaryOperation(operation) || !ValidInput(first, count) ||
        !ValidInput(second, count) ||
        !ValidInput(output, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().Binary(operation, first, second, output, count);
    }
    return true;
}

bool FastMathBatchSinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept
{
    if (!ValidInput(input, count) || !ValidInput(outputSin, count) ||
        !ValidInput(outputCos, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().SinCos(input, outputSin, outputCos, count);
    }
    return true;
}

bool FastMathBatchNormalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept
{
    if (!ValidInput(inputX, count) || !ValidInput(inputY, count) ||
        !ValidInput(outputX, count) || !ValidInput(outputY, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().Normalize2D(inputX, inputY, outputX, outputY, count);
    }
    return true;
}

bool FastMathBatchDistance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept
{
    if (!ValidInput(inputX, count) || !ValidInput(inputY, count) ||
        !ValidInput(inputZ, count) || !ValidInput(output, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().Distance3D(inputX, inputY, inputZ, output, count);
    }
    return true;
}

bool FastMathBatchNormalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept
{
    if (!ValidInput(inputX, count) || !ValidInput(inputY, count) ||
        !ValidInput(inputZ, count) || !ValidInput(outputX, count) ||
        !ValidInput(outputY, count) || !ValidInput(outputZ, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().Normalize3D(
            inputX, inputY, inputZ, outputX, outputY, outputZ, count);
    }
    return true;
}

bool FastMathBatchExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept
{
    if (!ValidInput(current, count) || !ValidInput(target, count) ||
        !ValidInput(lambda, count) || !ValidInput(deltaTime, count) ||
        !ValidInput(output, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().ExpDecay(
            current, target, lambda, deltaTime, output, count);
    }
    return true;
}

bool FastMathBatchSmoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic) noexcept
{
    if (!ValidInput(edge0, count) || !ValidInput(edge1, count) ||
        !ValidInput(value, count) || !ValidInput(output, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().Smoothstep(edge0, edge1, value, output, count, quintic);
    }
    return true;
}

bool FastMathBatchQuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept
{
    if (!ValidInput(ax, count) || !ValidInput(ay, count) ||
        !ValidInput(az, count) || !ValidInput(aw, count) ||
        !ValidInput(bx, count) || !ValidInput(by, count) ||
        !ValidInput(bz, count) || !ValidInput(bw, count) ||
        !ValidInput(alpha, count) || !ValidInput(outX, count) ||
        !ValidInput(outY, count) || !ValidInput(outZ, count) ||
        !ValidInput(outW, count)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().QuatSlerp(
            ax, ay, az, aw, bx, by, bz, bw, alpha,
            outX, outY, outZ, outW, count);
    }
    return true;
}

bool FastMathBatchGravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept
{
    if (!ValidInput(distanceSquared, count) || !ValidInput(output, count) ||
        !(epsilon > 0.0f) || !std::isfinite(epsilon)) {
        return false;
    }
    if (count != 0) {
        ActiveFunctions().GravityFalloff(distanceSquared, epsilon, output, count);
    }
    return true;
}
