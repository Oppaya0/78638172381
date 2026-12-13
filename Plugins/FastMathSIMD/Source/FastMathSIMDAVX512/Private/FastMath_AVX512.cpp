#include "FastMathKernels.h"
#include "FastMathScalarOperations.h"

#include <immintrin.h>

namespace {

__m512 SigmoidValue(__m512 value) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 one = _mm512_set1_ps(1.0f);
    const __m512 magnitude = _mm512_abs_ps(value);
    const __m512 exponential = fast_exp_tier2_avx512(_mm512_sub_ps(zero, magnitude));
    const __mmask16 positive = _mm512_cmp_ps_mask(value, zero, _CMP_GE_OQ);
    const __m512 numerator = _mm512_mask_blend_ps(positive, exponential, one);
    return _mm512_div_ps(numerator, _mm512_add_ps(one, exponential));
}

__m512 GELUValue(__m512 value) noexcept
{
    const __m512 half = _mm512_set1_ps(0.5f);
    const __m512 two = _mm512_set1_ps(2.0f);
    const __m512 one = _mm512_set1_ps(1.0f);
    const __m512 cubic = _mm512_set1_ps(0.044715f);
    const __m512 sqrtTwoOverPi = _mm512_set1_ps(0.7978845608028654f);
    const __m512 square = _mm512_mul_ps(value, value);
    const __m512 cube = _mm512_mul_ps(square, value);
    const __m512 inner = _mm512_mul_ps(
        sqrtTwoOverPi, _mm512_fmadd_ps(cubic, cube, value));
    const __m512 tanhApprox = _mm512_sub_ps(
        _mm512_mul_ps(two, SigmoidValue(_mm512_mul_ps(two, inner))), one);
    return _mm512_mul_ps(
        _mm512_mul_ps(half, value), _mm512_add_ps(one, tanhApprox));
}

__m512 UnaryValue(EFastMathUnaryOperation operation, __m512 value) noexcept
{
    switch (operation) {
    case EFastMathUnaryOperation::Exp:
        return fast_exp_tier2_avx512(value);
    case EFastMathUnaryOperation::Log:
        return fast_log_tier3_avx512(value);
    case EFastMathUnaryOperation::Cbrt:
        return fast_cbrt_tier3_avx512(value);
    case EFastMathUnaryOperation::Sigmoid:
        return SigmoidValue(value);
    case EFastMathUnaryOperation::SiLU:
        return _mm512_mul_ps(value, SigmoidValue(value));
    case EFastMathUnaryOperation::GELU:
        return GELUValue(value);
    }
    return value;
}

__m512 BinaryValue(
    EFastMathBinaryOperation operation, __m512 first, __m512 second) noexcept
{
    switch (operation) {
    case EFastMathBinaryOperation::Atan2:
        return fast_atan2_tier3_avx512(second, first);
    case EFastMathBinaryOperation::Distance2D:
    {
        const __m512 zero = _mm512_setzero_ps();
        const __m512 one = _mm512_set1_ps(1.0f);
        const __m512 half = _mm512_set1_ps(0.5f);
        const __m512 oneAndHalf = _mm512_set1_ps(1.5f);
        const __m512 d2 = _mm512_fmadd_ps(second, second, _mm512_mul_ps(first, first));
        const __mmask16 positive = _mm512_cmp_ps_mask(d2, zero, _CMP_GT_OQ);
        const __m512 safeD2 = _mm512_mask_blend_ps(positive, one, d2);
        __m512 inverseRoot = _mm512_rsqrt14_ps(safeD2);
        inverseRoot = _mm512_mul_ps(
            inverseRoot,
            _mm512_fnmadd_ps(
                _mm512_mul_ps(half, safeD2),
                _mm512_mul_ps(inverseRoot, inverseRoot), oneAndHalf));
        return _mm512_maskz_mov_ps(positive, _mm512_mul_ps(d2, inverseRoot));
    }
    case EFastMathBinaryOperation::Pow:
        return fast_pow_tier3_avx512(first, second);
    }
    return first;
}

__m512 RefinedRsqrt(__m512 value) noexcept
{
    const __m512 half = _mm512_set1_ps(0.5f);
    const __m512 oneAndHalf = _mm512_set1_ps(1.5f);
    __m512 reciprocalRoot = _mm512_rsqrt14_ps(value);
    const __m512 square = _mm512_mul_ps(reciprocalRoot, reciprocalRoot);
    reciprocalRoot = _mm512_mul_ps(
        reciprocalRoot,
        _mm512_fnmadd_ps(
            _mm512_mul_ps(half, value), square, oneAndHalf));
    return reciprocalRoot;
}

__m512 AccurateNegativeExp(__m512 value) noexcept
{
    const __m512 one = _mm512_set1_ps(1.0f);
    const __m512 log2e = _mm512_set1_ps(1.4426950408889634f);
    const __m512 ln2High = _mm512_set1_ps(0.693145751953125f);
    const __m512 ln2Low = _mm512_set1_ps(1.428606765330187e-6f);
    __m512 exponent = _mm512_mul_ps(value, log2e);
    exponent = _mm512_roundscale_ps(
        exponent, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m512 remainder = _mm512_fnmadd_ps(exponent, ln2High, value);
    remainder = _mm512_fnmadd_ps(exponent, ln2Low, remainder);
    __m512 polynomial = _mm512_set1_ps(1.0f / 720.0f);
    polynomial = _mm512_fmadd_ps(
        polynomial, remainder, _mm512_set1_ps(1.0f / 120.0f));
    polynomial = _mm512_fmadd_ps(
        polynomial, remainder, _mm512_set1_ps(1.0f / 24.0f));
    polynomial = _mm512_fmadd_ps(
        polynomial, remainder, _mm512_set1_ps(1.0f / 6.0f));
    polynomial = _mm512_fmadd_ps(
        polynomial, remainder, _mm512_set1_ps(0.5f));
    polynomial = _mm512_fmadd_ps(polynomial, remainder, one);
    polynomial = _mm512_fmadd_ps(polynomial, remainder, one);
    const __m512i exponentBits = _mm512_slli_epi32(
        _mm512_add_epi32(
            _mm512_cvttps_epi32(exponent), _mm512_set1_epi32(127)),
        23);
    return _mm512_mul_ps(polynomial, _mm512_castsi512_ps(exponentBits));
}

}

void FastMathAVX512Unary(
    EFastMathUnaryOperation operation, const float* input, float* output,
    std::size_t count) noexcept
{
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 value = _mm512_loadu_ps(input + index);
        _mm512_storeu_ps(output + index, UnaryValue(operation, value));
    }
    for (; index < count; ++index) {
        output[index] = FastMathDetail::UnaryValue(operation, input[index]);
    }
}

void FastMathAVX512Binary(
    EFastMathBinaryOperation operation, const float* first,
    const float* second, float* output, std::size_t count) noexcept
{
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 firstValue = _mm512_loadu_ps(first + index);
        const __m512 secondValue = _mm512_loadu_ps(second + index);
        _mm512_storeu_ps(
            output + index, BinaryValue(operation, firstValue, secondValue));
    }
    for (; index < count; ++index) {
        output[index] = FastMathDetail::BinaryValue(
            operation, first[index], second[index]);
    }
}

void FastMathAVX512SinCos(
    const float* input, float* outputSin, float* outputCos,
    std::size_t count) noexcept
{
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 value = _mm512_loadu_ps(input + index);
        __m512 sine;
        __m512 cosine;
        fast_sin_cos_tier2_avx512(value, &sine, &cosine);
        _mm512_storeu_ps(outputSin + index, sine);
        _mm512_storeu_ps(outputCos + index, cosine);
    }
    for (; index < count; ++index) {
        FastMathDetail::SinCosValue(
            input[index], outputSin + index, outputCos + index);
    }
}

void FastMathAVX512Normalize2D(
    const float* inputX, const float* inputY, float* outputX, float* outputY,
    std::size_t count) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 one = _mm512_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 x = _mm512_loadu_ps(inputX + index);
        const __m512 y = _mm512_loadu_ps(inputY + index);
        const __m512 length = _mm512_sqrt_ps(
            _mm512_add_ps(_mm512_mul_ps(x, x), _mm512_mul_ps(y, y)));
        const __mmask16 isZero = _mm512_cmp_ps_mask(length, zero, _CMP_EQ_OQ);
        const __m512 divisor = _mm512_mask_blend_ps(isZero, length, one);
        _mm512_storeu_ps(outputX + index, _mm512_mask_mov_ps(
            _mm512_div_ps(x, divisor), isZero, zero));
        _mm512_storeu_ps(outputY + index, _mm512_mask_mov_ps(
            _mm512_div_ps(y, divisor), isZero, zero));
    }
    for (; index < count; ++index) {
        FastMathDetail::Normalize2DValue(
            inputX[index], inputY[index], outputX + index, outputY + index);
    }
}

void FastMathAVX512Distance3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* output, std::size_t count) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 one = _mm512_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 x = _mm512_loadu_ps(inputX + index);
        const __m512 y = _mm512_loadu_ps(inputY + index);
        const __m512 z = _mm512_loadu_ps(inputZ + index);
        const __m512 d2 = _mm512_fmadd_ps(
            z, z, _mm512_fmadd_ps(y, y, _mm512_mul_ps(x, x)));
        const __mmask16 positive = _mm512_cmp_ps_mask(d2, zero, _CMP_GT_OQ);
        const __m512 safeD2 = _mm512_mask_blend_ps(positive, one, d2);
        const __m512 reciprocalRoot = RefinedRsqrt(safeD2);
        const __m512 distance = _mm512_maskz_mov_ps(
            positive, _mm512_mul_ps(d2, reciprocalRoot));
        _mm512_storeu_ps(output + index, distance);
    }
    for (; index < count; ++index) {
        const float x = inputX[index];
        const float y = inputY[index];
        const float z = inputZ[index];
        output[index] = std::sqrt(x * x + y * y + z * z);
    }
}

void FastMathAVX512Normalize3D(
    const float* inputX, const float* inputY, const float* inputZ,
    float* outputX, float* outputY, float* outputZ,
    std::size_t count) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 one = _mm512_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 x = _mm512_loadu_ps(inputX + index);
        const __m512 y = _mm512_loadu_ps(inputY + index);
        const __m512 z = _mm512_loadu_ps(inputZ + index);
        const __m512 d2 = _mm512_fmadd_ps(
            z, z, _mm512_fmadd_ps(y, y, _mm512_mul_ps(x, x)));
        const __mmask16 positive = _mm512_cmp_ps_mask(d2, zero, _CMP_GT_OQ);
        const __m512 safeD2 = _mm512_mask_blend_ps(positive, one, d2);
        const __m512 inverseLength = RefinedRsqrt(safeD2);
        _mm512_storeu_ps(
            outputX + index,
            _mm512_maskz_mov_ps(positive, _mm512_mul_ps(x, inverseLength)));
        _mm512_storeu_ps(
            outputY + index,
            _mm512_maskz_mov_ps(positive, _mm512_mul_ps(y, inverseLength)));
        _mm512_storeu_ps(
            outputZ + index,
            _mm512_maskz_mov_ps(positive, _mm512_mul_ps(z, inverseLength)));
    }
    for (; index < count; ++index) {
        FastMathScalarNormalize3D(
            inputX + index, inputY + index, inputZ + index,
            outputX + index, outputY + index, outputZ + index, 1);
    }
}

void FastMathAVX512ExpDecay(
    const float* current, const float* target, const float* lambda,
    const float* deltaTime, float* output, std::size_t count) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 twenty = _mm512_set1_ps(20.0f);
    const __m512 one = _mm512_set1_ps(1.0f);
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 x = _mm512_min_ps(
            _mm512_max_ps(
                _mm512_mul_ps(
                    _mm512_loadu_ps(lambda + index),
                    _mm512_loadu_ps(deltaTime + index)),
                zero),
            twenty);
        const __m512 decay = AccurateNegativeExp(_mm512_sub_ps(zero, x));
        const __m512 alpha = _mm512_sub_ps(one, decay);
        const __m512 c = _mm512_loadu_ps(current + index);
        const __m512 t = _mm512_loadu_ps(target + index);
        _mm512_storeu_ps(
            output + index, _mm512_fmadd_ps(_mm512_sub_ps(t, c), alpha, c));
    }
    for (; index < count; ++index) {
        FastMathScalarExpDecay(
            current + index, target + index, lambda + index,
            deltaTime + index, output + index, 1);
    }
}

void FastMathAVX512Smoothstep(
    const float* edge0, const float* edge1, const float* value,
    float* output, std::size_t count, bool quintic) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 one = _mm512_set1_ps(1.0f);
    const __m512 half = _mm512_set1_ps(0.5f);
    const __m512 two = _mm512_set1_ps(2.0f);
    const __m512 three = _mm512_set1_ps(3.0f);
    const __m512 six = _mm512_set1_ps(6.0f);
    const __m512 fifteen = _mm512_set1_ps(15.0f);
    const __m512 ten = _mm512_set1_ps(10.0f);
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 low = _mm512_loadu_ps(edge0 + index);
        const __m512 high = _mm512_loadu_ps(edge1 + index);
        const __m512 x = _mm512_loadu_ps(value + index);
        const __m512 width = _mm512_sub_ps(high, low);
        const __mmask16 equal = _mm512_cmp_ps_mask(width, zero, _CMP_EQ_OQ);
        const __m512 safeWidth = _mm512_mask_blend_ps(equal, width, one);
        __m512 t = _mm512_div_ps(_mm512_sub_ps(x, low), safeWidth);
        t = _mm512_min_ps(_mm512_max_ps(t, zero), one);
        const __mmask16 upperHalf = _mm512_cmp_ps_mask(t, half, _CMP_GT_OQ);
        const __m512 lowerT = _mm512_mask_blend_ps(
            upperHalf, t, _mm512_sub_ps(one, t));
        __m512 result;
        if (quintic) {
            const __m512 polynomial = _mm512_fmadd_ps(
                lowerT,
                _mm512_fmadd_ps(
                    lowerT, six, _mm512_sub_ps(zero, fifteen)),
                ten);
            result = _mm512_mul_ps(_mm512_mul_ps(lowerT, lowerT), lowerT);
            result = _mm512_mul_ps(result, polynomial);
        } else {
            result = _mm512_mul_ps(
                _mm512_mul_ps(lowerT, lowerT),
                _mm512_fnmadd_ps(two, lowerT, three));
        }
        result = _mm512_mask_blend_ps(
            upperHalf, result, _mm512_sub_ps(one, result));
        const __mmask16 step = _mm512_cmp_ps_mask(x, low, _CMP_GE_OQ);
        result = _mm512_mask_blend_ps(equal, result, _mm512_maskz_mov_ps(step, one));
        _mm512_storeu_ps(output + index, result);
    }
    for (; index < count; ++index) {
        FastMathScalarSmoothstep(
            edge0 + index, edge1 + index, value + index, output + index, 1, quintic);
    }
}

void FastMathAVX512QuatSlerp(
    const float* ax, const float* ay, const float* az, const float* aw,
    const float* bx, const float* by, const float* bz, const float* bw,
    const float* alpha, float* outX, float* outY, float* outZ, float* outW,
    std::size_t count) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 one = _mm512_set1_ps(1.0f);
    const __m512 minusOne = _mm512_set1_ps(-1.0f);
    const __m512 threshold = _mm512_set1_ps(0.9995f);
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 a0 = _mm512_loadu_ps(ax + index);
        const __m512 a1 = _mm512_loadu_ps(ay + index);
        const __m512 a2 = _mm512_loadu_ps(az + index);
        const __m512 a3 = _mm512_loadu_ps(aw + index);
        __m512 b0 = _mm512_loadu_ps(bx + index);
        __m512 b1 = _mm512_loadu_ps(by + index);
        __m512 b2 = _mm512_loadu_ps(bz + index);
        __m512 b3 = _mm512_loadu_ps(bw + index);
        const __m512 t = _mm512_loadu_ps(alpha + index);
        __m512 dot = _mm512_fmadd_ps(
            a3, b3,
            _mm512_fmadd_ps(
                a2, b2, _mm512_fmadd_ps(a1, b1, _mm512_mul_ps(a0, b0))));
        const __mmask16 flip = _mm512_cmp_ps_mask(dot, zero, _CMP_LT_OQ);
        const __m512 sign = _mm512_mask_blend_ps(flip, one, minusOne);
        b0 = _mm512_mul_ps(b0, sign);
        b1 = _mm512_mul_ps(b1, sign);
        b2 = _mm512_mul_ps(b2, sign);
        b3 = _mm512_mul_ps(b3, sign);
        dot = _mm512_min_ps(
            _mm512_max_ps(
                _mm512_mask_blend_ps(flip, dot, _mm512_sub_ps(zero, dot)), zero),
            one);
        const __mmask16 linear = _mm512_cmp_ps_mask(dot, threshold, _CMP_GT_OQ);
        const __m512 sinSquared = _mm512_max_ps(
            _mm512_fnmadd_ps(dot, dot, one), zero);
        const __m512 sinTheta = _mm512_sqrt_ps(sinSquared);
        const __m512 theta = fast_atan2_tier3_avx512(dot, sinTheta);
        const __m512 safeTheta = _mm512_mask_blend_ps(linear, theta, one);
        __m512 sinDenominator;
        __m512 unusedCosine;
        fast_sin_cos_tier2_avx512(safeTheta, &sinDenominator, &unusedCosine);
        __m512 sinA;
        __m512 cosA;
        __m512 sinB;
        __m512 cosB;
        fast_sin_cos_tier2_avx512(
            _mm512_mul_ps(_mm512_sub_ps(one, t), safeTheta), &sinA, &cosA);
        fast_sin_cos_tier2_avx512(_mm512_mul_ps(t, safeTheta), &sinB, &cosB);
        const __m512 slerpA = _mm512_div_ps(sinA, sinDenominator);
        const __m512 slerpB = _mm512_div_ps(sinB, sinDenominator);
        const __m512 weightA = _mm512_mask_blend_ps(
            linear, slerpA, _mm512_sub_ps(one, t));
        const __m512 weightB = _mm512_mask_blend_ps(linear, slerpB, t);
        __m512 q0 = _mm512_fmadd_ps(weightB, b0, _mm512_mul_ps(weightA, a0));
        __m512 q1 = _mm512_fmadd_ps(weightB, b1, _mm512_mul_ps(weightA, a1));
        __m512 q2 = _mm512_fmadd_ps(weightB, b2, _mm512_mul_ps(weightA, a2));
        __m512 q3 = _mm512_fmadd_ps(weightB, b3, _mm512_mul_ps(weightA, a3));
        const __m512 lengthSquared = _mm512_fmadd_ps(
            q3, q3,
            _mm512_fmadd_ps(
                q2, q2, _mm512_fmadd_ps(q1, q1, _mm512_mul_ps(q0, q0))));
        const __m512 inverseLength = RefinedRsqrt(lengthSquared);
        q0 = _mm512_mul_ps(q0, inverseLength);
        q1 = _mm512_mul_ps(q1, inverseLength);
        q2 = _mm512_mul_ps(q2, inverseLength);
        q3 = _mm512_mul_ps(q3, inverseLength);
        _mm512_storeu_ps(outX + index, q0);
        _mm512_storeu_ps(outY + index, q1);
        _mm512_storeu_ps(outZ + index, q2);
        _mm512_storeu_ps(outW + index, q3);
    }
    for (; index < count; ++index) {
        FastMathScalarQuatSlerp(
            ax + index, ay + index, az + index, aw + index,
            bx + index, by + index, bz + index, bw + index,
            alpha + index, outX + index, outY + index, outZ + index, outW + index, 1);
    }
}

void FastMathAVX512GravityFalloff(
    const float* distanceSquared, float epsilon, float* output,
    std::size_t count) noexcept
{
    const __m512 zero = _mm512_setzero_ps();
    const __m512 eps = _mm512_set1_ps(epsilon);
    std::size_t index = 0;
    for (; index + 16 <= count; index += 16) {
        const __m512 d2 = _mm512_add_ps(
            _mm512_max_ps(_mm512_loadu_ps(distanceSquared + index), zero), eps);
        const __m512 inverseRoot = RefinedRsqrt(d2);
        _mm512_storeu_ps(
            output + index,
            _mm512_mul_ps(_mm512_mul_ps(inverseRoot, inverseRoot), inverseRoot));
    }
    for (; index < count; ++index) {
        FastMathScalarGravityFalloff(
            distanceSquared + index, epsilon, output + index, 1);
    }
}
