#include "FastMathDispatch.h"
#include "FastMathScalarOperations.h"

#include <cmath>
#include <cstddef>

void FastMathScalarUnary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        output[i] = FastMathDetail::UnaryValue(operation, input[i]);
    }
}

void FastMathScalarBinary(
    EFastMathBinaryOperation operation, const float* first,
    const float* second, float* output, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        output[i] = FastMathDetail::BinaryValue(operation, first[i], second[i]);
    }
}

void FastMathScalarSinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        FastMathDetail::SinCosValue(input[i], outputSin + i, outputCos + i);
    }
}

void FastMathScalarNormalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        FastMathDetail::Normalize2DValue(
            inputX[i], inputY[i], outputX + i, outputY + i);
    }
}

void FastMathScalarDistance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        const float x = inputX[i];
        const float y = inputY[i];
        const float z = inputZ[i];
        output[i] = std::sqrt(x * x + y * y + z * z);
    }
}

void FastMathScalarNormalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        const float x = inputX[i];
        const float y = inputY[i];
        const float z = inputZ[i];
        const float length = std::sqrt(x * x + y * y + z * z);
        if (length == 0.0f) {
            outputX[i] = 0.0f;
            outputY[i] = 0.0f;
            outputZ[i] = 0.0f;
        } else {
            outputX[i] = x / length;
            outputY[i] = y / length;
            outputZ[i] = z / length;
        }
    }
}

void FastMathScalarExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        float x = lambda[i] * deltaTime[i];
        if (x < 0.0f) x = 0.0f;
        if (x > 20.0f) x = 20.0f;
        const float decay = std::exp(-x);
        const float alpha = 1.0f - decay;
        output[i] = current[i] + (target[i] - current[i]) * alpha;
    }
}

void FastMathScalarSmoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        output[i] = FastMathDetail::SmoothstepValue(
            edge0[i], edge1[i], value[i], quintic);
    }
}

void FastMathScalarQuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        FastMathDetail::QuatSlerpValue(
            ax[i], ay[i], az[i], aw[i], bx[i], by[i], bz[i], bw[i], alpha[i],
            outX + i, outY + i, outZ + i, outW + i);
    }
}

void FastMathScalarGravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i) {
        const float d2 = distanceSquared[i] > 0.0f ? distanceSquared[i] : 0.0f;
        output[i] = 1.0f / std::pow(d2 + epsilon, 1.5f);
    }
}
