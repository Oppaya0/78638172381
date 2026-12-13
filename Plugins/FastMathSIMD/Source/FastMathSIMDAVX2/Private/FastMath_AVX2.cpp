#include "FastMathKernels.h"
#include "FastMathScalarOperations.h"

#include <immintrin.h>

namespace {

__m256 SigmoidValue(__m256 value) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 one = _mm256_set1_ps(1.0f);
    const __m256 half = _mm256_set1_ps(0.5f);
    const __m256 magnitude = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), value);
    const __m256 exponential = fast_exp_tier2_avx2(_mm256_sub_ps(zero, magnitude));
    const __m256 positive = _mm256_cmp_ps(value, zero, _CMP_GE_OQ);
    const __m256 numerator = _mm256_blendv_ps(exponential, one, positive);
    return _mm256_div_ps(numerator, _mm256_add_ps(one, exponential));
}

__m256 GELUValue(__m256 value) noexcept
{
    const __m256 half = _mm256_set1_ps(0.5f);
    const __m256 two = _mm256_set1_ps(2.0f);
    const __m256 one = _mm256_set1_ps(1.0f);
    const __m256 cubic = _mm256_set1_ps(0.044715f);
    const __m256 sqrtTwoOverPi = _mm256_set1_ps(0.7978845608028654f);
    const __m256 square = _mm256_mul_ps(value, value);
    const __m256 cube = _mm256_mul_ps(square, value);
    const __m256 inner = _mm256_mul_ps(
        sqrtTwoOverPi, _mm256_fmadd_ps(cubic, cube, value));
    const __m256 tanhApprox = _mm256_sub_ps(
        _mm256_mul_ps(two, SigmoidValue(_mm256_mul_ps(two, inner))), one);
    return _mm256_mul_ps(
        _mm256_mul_ps(half, value), _mm256_add_ps(one, tanhApprox));
}

__m256 UnaryValue(EFastMathUnaryOperation operation, __m256 value) noexcept
{
    switch (operation) {
    case EFastMathUnaryOperation::Exp:
        return fast_exp_tier2_avx2(value);
    case EFastMathUnaryOperation::Log:
        return fast_log_tier3_avx2(value);
    case EFastMathUnaryOperation::Cbrt:
        return fast_cbrt_tier3_avx2(value);
    case EFastMathUnaryOperation::Sigmoid:
        return SigmoidValue(value);
    case EFastMathUnaryOperation::SiLU:
        return _mm256_mul_ps(value, SigmoidValue(value));
    case EFastMathUnaryOperation::GELU:
        return GELUValue(value);
    }
    return value;
}

__m256 BinaryValue(
    EFastMathBinaryOperation operation, __m256 first, __m256 second) noexcept
{
    switch (operation) {
    case EFastMathBinaryOperation::Atan2:
        return fast_atan2_tier3_avx2(second, first);
    case EFastMathBinaryOperation::Distance2D:
    {
        const __m256 zero = _mm256_setzero_ps();
        const __m256 one = _mm256_set1_ps(1.0f);
        const __m256 half = _mm256_set1_ps(0.5f);
        const __m256 oneAndHalf = _mm256_set1_ps(1.5f);
        const __m256 d2 = _mm256_fmadd_ps(second, second, _mm256_mul_ps(first, first));
        const __m256 positive = _mm256_cmp_ps(d2, zero, _CMP_GT_OQ);
        const __m256 safeD2 = _mm256_blendv_ps(one, d2, positive);
        __m256 inverseRoot = _mm256_rsqrt_ps(safeD2);
        inverseRoot = _mm256_mul_ps(
            inverseRoot,
            _mm256_fnmadd_ps(
                _mm256_mul_ps(half, safeD2),
                _mm256_mul_ps(inverseRoot, inverseRoot), oneAndHalf));
        return _mm256_and_ps(_mm256_mul_ps(d2, inverseRoot), positive);
    }
    case EFastMathBinaryOperation::Pow:
        return fast_pow_tier3_avx2(first, second);
    }
    return first;
}

__m256 RefinedRsqrt(__m256 value) noexcept
{
    const __m256 half = _mm256_set1_ps(0.5f);
    const __m256 oneAndHalf = _mm256_set1_ps(1.5f);
    __m256 reciprocalRoot = _mm256_rsqrt_ps(value);
    const __m256 square = _mm256_mul_ps(reciprocalRoot, reciprocalRoot);
    reciprocalRoot = _mm256_mul_ps(
        reciprocalRoot,
        _mm256_fnmadd_ps(
            _mm256_mul_ps(half, value), square, oneAndHalf));
    return reciprocalRoot;
}

__m256 AccurateNegativeExp(__m256 value) noexcept
{
    const __m256 one = _mm256_set1_ps(1.0f);
    const __m256 log2e = _mm256_set1_ps(1.4426950408889634f);
    const __m256 ln2High = _mm256_set1_ps(0.693145751953125f);
    const __m256 ln2Low = _mm256_set1_ps(1.428606765330187e-6f);
    __m256 exponent = _mm256_mul_ps(value, log2e);
    exponent = _mm256_round_ps(
        exponent, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m256 remainder = _mm256_fnmadd_ps(exponent, ln2High, value);
    remainder = _mm256_fnmadd_ps(exponent, ln2Low, remainder);
    __m256 polynomial = _mm256_set1_ps(1.0f / 720.0f);
    polynomial = _mm256_fmadd_ps(
        polynomial, remainder, _mm256_set1_ps(1.0f / 120.0f));
    polynomial = _mm256_fmadd_ps(
        polynomial, remainder, _mm256_set1_ps(1.0f / 24.0f));
    polynomial = _mm256_fmadd_ps(
        polynomial, remainder, _mm256_set1_ps(1.0f / 6.0f));
    polynomial = _mm256_fmadd_ps(
        polynomial, remainder, _mm256_set1_ps(0.5f));
    polynomial = _mm256_fmadd_ps(polynomial, remainder, one);
    polynomial = _mm256_fmadd_ps(polynomial, remainder, one);
    const __m256i exponentBits = _mm256_slli_epi32(
        _mm256_add_epi32(
            _mm256_cvttps_epi32(exponent), _mm256_set1_epi32(127)),
        23);
    return _mm256_mul_ps(polynomial, _mm256_castsi256_ps(exponentBits));
}

}

void FastMathAVX2Unary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept
{
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 value = _mm256_loadu_ps(input + index);
        _mm256_storeu_ps(output + index, UnaryValue(operation, value));
    }
    for (; index < count; ++index) {
        output[index] = FastMathDetail::UnaryValue(operation, input[index]);
    }
}

void FastMathAVX2Binary(
    EFastMathBinaryOperation operation, const float* first,
    const float* second, float* output, std::size_t count) noexcept
{
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 firstValue = _mm256_loadu_ps(first + index);
        const __m256 secondValue = _mm256_loadu_ps(second + index);
        _mm256_storeu_ps(
            output + index, BinaryValue(operation, firstValue, secondValue));
    }
    for (; index < count; ++index) {
        output[index] = FastMathDetail::BinaryValue(
            operation, first[index], second[index]);
    }
}

void FastMathAVX2SinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept
{
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 value = _mm256_loadu_ps(input + index);
        __m256 sine;
        __m256 cosine;
        fast_sin_cos_tier2_avx2(value, &sine, &cosine);
        _mm256_storeu_ps(outputSin + index, sine);
        _mm256_storeu_ps(outputCos + index, cosine);
    }
    for (; index < count; ++index) {
        FastMathDetail::SinCosValue(
            input[index], outputSin + index, outputCos + index);
    }
}

void FastMathAVX2Normalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 one = _mm256_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 x = _mm256_loadu_ps(inputX + index);
        const __m256 y = _mm256_loadu_ps(inputY + index);
        const __m256 length = _mm256_sqrt_ps(
            _mm256_add_ps(_mm256_mul_ps(x, x), _mm256_mul_ps(y, y)));
        const __m256 isZero = _mm256_cmp_ps(length, zero, _CMP_EQ_OQ);
        const __m256 divisor = _mm256_blendv_ps(length, one, isZero);
        const __m256 normalizedX = _mm256_div_ps(x, divisor);
        const __m256 normalizedY = _mm256_div_ps(y, divisor);
        _mm256_storeu_ps(outputX + index, _mm256_blendv_ps(normalizedX, zero, isZero));
        _mm256_storeu_ps(outputY + index, _mm256_blendv_ps(normalizedY, zero, isZero));
    }
    for (; index < count; ++index) {
        FastMathDetail::Normalize2DValue(
            inputX[index], inputY[index], outputX + index, outputY + index);
    }
}

void FastMathAVX2Distance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 one = _mm256_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 x = _mm256_loadu_ps(inputX + index);
        const __m256 y = _mm256_loadu_ps(inputY + index);
        const __m256 z = _mm256_loadu_ps(inputZ + index);
        const __m256 d2 = _mm256_fmadd_ps(
            z, z, _mm256_fmadd_ps(y, y, _mm256_mul_ps(x, x)));
        const __m256 positive = _mm256_cmp_ps(d2, zero, _CMP_GT_OQ);
        const __m256 safeD2 = _mm256_blendv_ps(one, d2, positive);
        const __m256 reciprocalRoot = RefinedRsqrt(safeD2);
        const __m256 distance = _mm256_and_ps(
            _mm256_mul_ps(d2, reciprocalRoot), positive);
        _mm256_storeu_ps(output + index, distance);
    }
    for (; index < count; ++index) {
        const float x = inputX[index];
        const float y = inputY[index];
        const float z = inputZ[index];
        output[index] = std::sqrt(x * x + y * y + z * z);
    }
}

void FastMathAVX2Normalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 one = _mm256_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 x = _mm256_loadu_ps(inputX + index);
        const __m256 y = _mm256_loadu_ps(inputY + index);
        const __m256 z = _mm256_loadu_ps(inputZ + index);
        const __m256 d2 = _mm256_fmadd_ps(
            z, z, _mm256_fmadd_ps(y, y, _mm256_mul_ps(x, x)));
        const __m256 positive = _mm256_cmp_ps(d2, zero, _CMP_GT_OQ);
        const __m256 safeD2 = _mm256_blendv_ps(one, d2, positive);
        const __m256 inverseLength = RefinedRsqrt(safeD2);
        _mm256_storeu_ps(
            outputX + index, _mm256_and_ps(_mm256_mul_ps(x, inverseLength), positive));
        _mm256_storeu_ps(
            outputY + index, _mm256_and_ps(_mm256_mul_ps(y, inverseLength), positive));
        _mm256_storeu_ps(
            outputZ + index, _mm256_and_ps(_mm256_mul_ps(z, inverseLength), positive));
    }
    for (; index < count; ++index) {
        FastMathScalarNormalize3D(
            inputX + index, inputY + index, inputZ + index,
            outputX + index, outputY + index, outputZ + index, 1);
    }
}

void FastMathAVX2ExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 twenty = _mm256_set1_ps(20.0f);
    const __m256 one = _mm256_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 x = _mm256_min_ps(
            _mm256_max_ps(
                _mm256_mul_ps(
                    _mm256_loadu_ps(lambda + index),
                    _mm256_loadu_ps(deltaTime + index)),
                zero),
            twenty);
        const __m256 decay = AccurateNegativeExp(_mm256_sub_ps(zero, x));
        const __m256 alpha = _mm256_sub_ps(one, decay);
        const __m256 c = _mm256_loadu_ps(current + index);
        const __m256 t = _mm256_loadu_ps(target + index);
        _mm256_storeu_ps(
            output + index, _mm256_fmadd_ps(_mm256_sub_ps(t, c), alpha, c));
    }
    for (; index < count; ++index) {
        FastMathScalarExpDecay(
            current + index, target + index, lambda + index,
            deltaTime + index, output + index, 1);
    }
}

void FastMathAVX2Smoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 one = _mm256_set1_ps(1.0f);
    const __m256 half = _mm256_set1_ps(0.5f);
    const __m256 two = _mm256_set1_ps(2.0f);
    const __m256 three = _mm256_set1_ps(3.0f);
    const __m256 six = _mm256_set1_ps(6.0f);
    const __m256 fifteen = _mm256_set1_ps(15.0f);
    const __m256 ten = _mm256_set1_ps(10.0f);
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 low = _mm256_loadu_ps(edge0 + index);
        const __m256 high = _mm256_loadu_ps(edge1 + index);
        const __m256 x = _mm256_loadu_ps(value + index);
        const __m256 width = _mm256_sub_ps(high, low);
        const __m256 equal = _mm256_cmp_ps(width, zero, _CMP_EQ_OQ);
        const __m256 safeWidth = _mm256_blendv_ps(width, one, equal);
        __m256 t = _mm256_div_ps(_mm256_sub_ps(x, low), safeWidth);
        t = _mm256_min_ps(_mm256_max_ps(t, zero), one);
        const __m256 upperHalf = _mm256_cmp_ps(t, half, _CMP_GT_OQ);
        const __m256 lowerT = _mm256_blendv_ps(
            t, _mm256_sub_ps(one, t), upperHalf);
        __m256 result;
        if (quintic) {
            const __m256 polynomial = _mm256_fmadd_ps(
                lowerT,
                _mm256_fmadd_ps(
                    lowerT, six, _mm256_sub_ps(zero, fifteen)),
                ten);
            result = _mm256_mul_ps(_mm256_mul_ps(lowerT, lowerT), lowerT);
            result = _mm256_mul_ps(result, polynomial);
        } else {
            result = _mm256_mul_ps(
                _mm256_mul_ps(lowerT, lowerT),
                _mm256_fnmadd_ps(two, lowerT, three));
        }
        result = _mm256_blendv_ps(
            result, _mm256_sub_ps(one, result), upperHalf);
        const __m256 step = _mm256_cmp_ps(x, low, _CMP_GE_OQ);
        result = _mm256_blendv_ps(result, _mm256_and_ps(step, one), equal);
        _mm256_storeu_ps(output + index, result);
    }
    for (; index < count; ++index) {
        FastMathScalarSmoothstep(
            edge0 + index, edge1 + index, value + index, output + index, 1, quintic);
    }
}

void FastMathAVX2QuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 one = _mm256_set1_ps(1.0f);
    const __m256 minusOne = _mm256_set1_ps(-1.0f);
    const __m256 threshold = _mm256_set1_ps(0.9995f);
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 a0 = _mm256_loadu_ps(ax + index);
        const __m256 a1 = _mm256_loadu_ps(ay + index);
        const __m256 a2 = _mm256_loadu_ps(az + index);
        const __m256 a3 = _mm256_loadu_ps(aw + index);
        __m256 b0 = _mm256_loadu_ps(bx + index);
        __m256 b1 = _mm256_loadu_ps(by + index);
        __m256 b2 = _mm256_loadu_ps(bz + index);
        __m256 b3 = _mm256_loadu_ps(bw + index);
        const __m256 t = _mm256_loadu_ps(alpha + index);
        __m256 dot = _mm256_fmadd_ps(
            a3, b3,
            _mm256_fmadd_ps(
                a2, b2, _mm256_fmadd_ps(a1, b1, _mm256_mul_ps(a0, b0))));
        const __m256 flip = _mm256_cmp_ps(dot, zero, _CMP_LT_OQ);
        const __m256 sign = _mm256_blendv_ps(one, minusOne, flip);
        b0 = _mm256_mul_ps(b0, sign);
        b1 = _mm256_mul_ps(b1, sign);
        b2 = _mm256_mul_ps(b2, sign);
        b3 = _mm256_mul_ps(b3, sign);
        dot = _mm256_min_ps(
            _mm256_max_ps(
                _mm256_blendv_ps(dot, _mm256_sub_ps(zero, dot), flip), zero),
            one);
        const __m256 linear = _mm256_cmp_ps(dot, threshold, _CMP_GT_OQ);
        const __m256 sinSquared = _mm256_max_ps(
            _mm256_fnmadd_ps(dot, dot, one), zero);
        const __m256 sinTheta = _mm256_sqrt_ps(sinSquared);
        const __m256 theta = fast_atan2_tier3_avx2(dot, sinTheta);
        const __m256 safeTheta = _mm256_blendv_ps(theta, one, linear);
        __m256 sinDenominator;
        __m256 unusedCosine;
        fast_sin_cos_tier2_avx2(safeTheta, &sinDenominator, &unusedCosine);
        __m256 sinA;
        __m256 cosA;
        __m256 sinB;
        __m256 cosB;
        fast_sin_cos_tier2_avx2(
            _mm256_mul_ps(_mm256_sub_ps(one, t), safeTheta), &sinA, &cosA);
        fast_sin_cos_tier2_avx2(_mm256_mul_ps(t, safeTheta), &sinB, &cosB);
        const __m256 slerpA = _mm256_div_ps(sinA, sinDenominator);
        const __m256 slerpB = _mm256_div_ps(sinB, sinDenominator);
        const __m256 weightA = _mm256_blendv_ps(
            slerpA, _mm256_sub_ps(one, t), linear);
        const __m256 weightB = _mm256_blendv_ps(slerpB, t, linear);
        __m256 q0 = _mm256_fmadd_ps(weightB, b0, _mm256_mul_ps(weightA, a0));
        __m256 q1 = _mm256_fmadd_ps(weightB, b1, _mm256_mul_ps(weightA, a1));
        __m256 q2 = _mm256_fmadd_ps(weightB, b2, _mm256_mul_ps(weightA, a2));
        __m256 q3 = _mm256_fmadd_ps(weightB, b3, _mm256_mul_ps(weightA, a3));
        const __m256 lengthSquared = _mm256_fmadd_ps(
            q3, q3,
            _mm256_fmadd_ps(
                q2, q2, _mm256_fmadd_ps(q1, q1, _mm256_mul_ps(q0, q0))));
        const __m256 inverseLength = RefinedRsqrt(lengthSquared);
        q0 = _mm256_mul_ps(q0, inverseLength);
        q1 = _mm256_mul_ps(q1, inverseLength);
        q2 = _mm256_mul_ps(q2, inverseLength);
        q3 = _mm256_mul_ps(q3, inverseLength);
        _mm256_storeu_ps(outX + index, q0);
        _mm256_storeu_ps(outY + index, q1);
        _mm256_storeu_ps(outZ + index, q2);
        _mm256_storeu_ps(outW + index, q3);
    }
    for (; index < count; ++index) {
        FastMathScalarQuatSlerp(
            ax + index, ay + index, az + index, aw + index,
            bx + index, by + index, bz + index, bw + index,
            alpha + index, outX + index, outY + index, outZ + index, outW + index, 1);
    }
}

void FastMathAVX2GravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept
{
    const __m256 zero = _mm256_setzero_ps();
    const __m256 eps = _mm256_set1_ps(epsilon);
    std::size_t index = 0;
    for (; index + 8 <= count; index += 8) {
        const __m256 d2 = _mm256_add_ps(
            _mm256_max_ps(_mm256_loadu_ps(distanceSquared + index), zero), eps);
        const __m256 inverseRoot = RefinedRsqrt(d2);
        _mm256_storeu_ps(
            output + index,
            _mm256_mul_ps(_mm256_mul_ps(inverseRoot, inverseRoot), inverseRoot));
    }
    for (; index < count; ++index) {
        FastMathScalarGravityFalloff(
            distanceSquared + index, epsilon, output + index, 1);
    }
}
