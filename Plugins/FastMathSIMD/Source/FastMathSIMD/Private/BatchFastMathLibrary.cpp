#include "BatchFastMathLibrary.h"

#include "FastMathDispatch.h"

namespace {

bool SameCount(const TCHAR* operation, int32 first, int32 second)
{
    if (first == second) {
        return true;
    }
    UE_LOG(
        LogTemp, Error,
        TEXT("FastMathSIMD %s requires matching input lengths (%d != %d)."),
        operation, first, second);
    return false;
}

void RunUnary(
    EFastMathUnaryOperation operation, const TArray<float>& input,
    TArray<float>& output, const TCHAR* operationName)
{
    output.SetNumUninitialized(input.Num());
    if (!FastMathBatchUnary(
            operation, input.GetData(), output.GetData(),
            static_cast<std::size_t>(input.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD %s received an invalid buffer."), operationName);
        output.SetNum(0);
    }
}

}

void UBatchFastMathLibrary::BatchSinCos(
    const TArray<float>& Angles, TArray<float>& OutSin, TArray<float>& OutCos)
{
    OutSin.SetNumUninitialized(Angles.Num());
    OutCos.SetNumUninitialized(Angles.Num());
    if (!FastMathBatchSinCos(
            Angles.GetData(), OutSin.GetData(), OutCos.GetData(),
            static_cast<std::size_t>(Angles.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchSinCos received an invalid buffer."));
        OutSin.SetNum(0);
        OutCos.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchAtan2(
    const TArray<float>& Y, const TArray<float>& X, TArray<float>& OutAngles)
{
    if (!SameCount(TEXT("BatchAtan2"), Y.Num(), X.Num())) {
        OutAngles.SetNum(0);
        return;
    }
    OutAngles.SetNumUninitialized(Y.Num());
    if (!FastMathBatchBinary(
            EFastMathBinaryOperation::Atan2, Y.GetData(), X.GetData(),
            OutAngles.GetData(), static_cast<std::size_t>(Y.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchAtan2 received an invalid buffer."));
        OutAngles.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchDistance2D(
    const TArray<float>& X, const TArray<float>& Y, TArray<float>& OutDistances)
{
    if (!SameCount(TEXT("BatchDistance2D"), X.Num(), Y.Num())) {
        OutDistances.SetNum(0);
        return;
    }
    OutDistances.SetNumUninitialized(X.Num());
    if (!FastMathBatchBinary(
            EFastMathBinaryOperation::Distance2D, X.GetData(), Y.GetData(),
            OutDistances.GetData(), static_cast<std::size_t>(X.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchDistance2D received an invalid buffer."));
        OutDistances.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchNormalize2D(
    const TArray<float>& X, const TArray<float>& Y, TArray<float>& OutX,
    TArray<float>& OutY)
{
    if (!SameCount(TEXT("BatchNormalize2D"), X.Num(), Y.Num())) {
        OutX.SetNum(0);
        OutY.SetNum(0);
        return;
    }
    OutX.SetNumUninitialized(X.Num());
    OutY.SetNumUninitialized(X.Num());
    if (!FastMathBatchNormalize2D(
            X.GetData(), Y.GetData(), OutX.GetData(), OutY.GetData(),
            static_cast<std::size_t>(X.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchNormalize2D received an invalid buffer."));
        OutX.SetNum(0);
        OutY.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchDistance3D(
    const TArray<float>& X, const TArray<float>& Y, const TArray<float>& Z,
    TArray<float>& OutDistances)
{
    if (!SameCount(TEXT("BatchDistance3D"), X.Num(), Y.Num()) ||
        !SameCount(TEXT("BatchDistance3D"), X.Num(), Z.Num())) {
        OutDistances.SetNum(0);
        return;
    }
    OutDistances.SetNumUninitialized(X.Num());
    if (!FastMathBatchDistance3D(
            X.GetData(), Y.GetData(), Z.GetData(), OutDistances.GetData(),
            static_cast<std::size_t>(X.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchDistance3D received an invalid buffer."));
        OutDistances.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchNormalize3D(
    const TArray<float>& X, const TArray<float>& Y, const TArray<float>& Z,
    TArray<float>& OutX, TArray<float>& OutY, TArray<float>& OutZ)
{
    if (!SameCount(TEXT("BatchNormalize3D"), X.Num(), Y.Num()) ||
        !SameCount(TEXT("BatchNormalize3D"), X.Num(), Z.Num())) {
        OutX.SetNum(0);
        OutY.SetNum(0);
        OutZ.SetNum(0);
        return;
    }
    OutX.SetNumUninitialized(X.Num());
    OutY.SetNumUninitialized(X.Num());
    OutZ.SetNumUninitialized(X.Num());
    if (!FastMathBatchNormalize3D(
            X.GetData(), Y.GetData(), Z.GetData(), OutX.GetData(), OutY.GetData(),
            OutZ.GetData(), static_cast<std::size_t>(X.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchNormalize3D received an invalid buffer."));
        OutX.SetNum(0);
        OutY.SetNum(0);
        OutZ.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchExpDecay(
    const TArray<float>& Current, const TArray<float>& Target,
    const TArray<float>& Lambda, const TArray<float>& DeltaTime,
    TArray<float>& OutValues)
{
    if (!SameCount(TEXT("BatchExpDecay"), Current.Num(), Target.Num()) ||
        !SameCount(TEXT("BatchExpDecay"), Current.Num(), Lambda.Num()) ||
        !SameCount(TEXT("BatchExpDecay"), Current.Num(), DeltaTime.Num())) {
        OutValues.SetNum(0);
        return;
    }
    OutValues.SetNumUninitialized(Current.Num());
    if (!FastMathBatchExpDecay(
            Current.GetData(), Target.GetData(), Lambda.GetData(),
            DeltaTime.GetData(), OutValues.GetData(),
            static_cast<std::size_t>(Current.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchExpDecay received an invalid buffer."));
        OutValues.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchSmoothstep(
    const TArray<float>& Edge0, const TArray<float>& Edge1,
    const TArray<float>& Values, TArray<float>& OutValues, bool bQuintic)
{
    if (!SameCount(TEXT("BatchSmoothstep"), Edge0.Num(), Edge1.Num()) ||
        !SameCount(TEXT("BatchSmoothstep"), Edge0.Num(), Values.Num())) {
        OutValues.SetNum(0);
        return;
    }
    OutValues.SetNumUninitialized(Values.Num());
    if (!FastMathBatchSmoothstep(
            Edge0.GetData(), Edge1.GetData(), Values.GetData(), OutValues.GetData(),
            static_cast<std::size_t>(Values.Num()), bQuintic)) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchSmoothstep received an invalid buffer."));
        OutValues.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchQuatSlerp(
    const TArray<float>& AX, const TArray<float>& AY,
    const TArray<float>& AZ, const TArray<float>& AW,
    const TArray<float>& BX, const TArray<float>& BY,
    const TArray<float>& BZ, const TArray<float>& BW,
    const TArray<float>& Alpha, TArray<float>& OutX,
    TArray<float>& OutY, TArray<float>& OutZ, TArray<float>& OutW)
{
    const int32 count = AX.Num();
    if (!SameCount(TEXT("BatchQuatSlerp"), count, AY.Num()) ||
        !SameCount(TEXT("BatchQuatSlerp"), count, AZ.Num()) ||
        !SameCount(TEXT("BatchQuatSlerp"), count, AW.Num()) ||
        !SameCount(TEXT("BatchQuatSlerp"), count, BX.Num()) ||
        !SameCount(TEXT("BatchQuatSlerp"), count, BY.Num()) ||
        !SameCount(TEXT("BatchQuatSlerp"), count, BZ.Num()) ||
        !SameCount(TEXT("BatchQuatSlerp"), count, BW.Num()) ||
        !SameCount(TEXT("BatchQuatSlerp"), count, Alpha.Num())) {
        OutX.SetNum(0);
        OutY.SetNum(0);
        OutZ.SetNum(0);
        OutW.SetNum(0);
        return;
    }
    OutX.SetNumUninitialized(count);
    OutY.SetNumUninitialized(count);
    OutZ.SetNumUninitialized(count);
    OutW.SetNumUninitialized(count);
    if (!FastMathBatchQuatSlerp(
            AX.GetData(), AY.GetData(), AZ.GetData(), AW.GetData(),
            BX.GetData(), BY.GetData(), BZ.GetData(), BW.GetData(),
            Alpha.GetData(), OutX.GetData(), OutY.GetData(), OutZ.GetData(),
            OutW.GetData(), static_cast<std::size_t>(count))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchQuatSlerp received an invalid buffer."));
        OutX.SetNum(0);
        OutY.SetNum(0);
        OutZ.SetNum(0);
        OutW.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchGravityFalloff(
    const TArray<float>& DistanceSquared, float Epsilon, TArray<float>& OutValues)
{
    OutValues.SetNumUninitialized(DistanceSquared.Num());
    if (!FastMathBatchGravityFalloff(
            DistanceSquared.GetData(), Epsilon, OutValues.GetData(),
            static_cast<std::size_t>(DistanceSquared.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchGravityFalloff requires positive epsilon."));
        OutValues.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchExp(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(EFastMathUnaryOperation::Exp, Values, OutValues, TEXT("BatchExp"));
}

void UBatchFastMathLibrary::BatchLog(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(EFastMathUnaryOperation::Log, Values, OutValues, TEXT("BatchLog"));
}

void UBatchFastMathLibrary::BatchPow(
    const TArray<float>& Bases, const TArray<float>& Exponents,
    TArray<float>& OutValues)
{
    if (!SameCount(TEXT("BatchPow"), Bases.Num(), Exponents.Num())) {
        OutValues.SetNum(0);
        return;
    }
    OutValues.SetNumUninitialized(Bases.Num());
    if (!FastMathBatchBinary(
            EFastMathBinaryOperation::Pow, Bases.GetData(), Exponents.GetData(),
            OutValues.GetData(), static_cast<std::size_t>(Bases.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchPow received an invalid buffer."));
        OutValues.SetNum(0);
    }
}

void UBatchFastMathLibrary::BatchCbrt(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(EFastMathUnaryOperation::Cbrt, Values, OutValues, TEXT("BatchCbrt"));
}

void UBatchFastMathLibrary::BatchSigmoid(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(
        EFastMathUnaryOperation::Sigmoid, Values, OutValues, TEXT("BatchSigmoid"));
}

void UBatchFastMathLibrary::BatchSiLU(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(EFastMathUnaryOperation::SiLU, Values, OutValues, TEXT("BatchSiLU"));
}

void UBatchFastMathLibrary::BatchGELU(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(EFastMathUnaryOperation::GELU, Values, OutValues, TEXT("BatchGELU"));
}

void UBatchFastMathLibrary::BatchErf(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(EFastMathUnaryOperation::Erf, Values, OutValues, TEXT("BatchErf"));
}

void UBatchFastMathLibrary::BatchGaussian(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(
        EFastMathUnaryOperation::Gaussian, Values, OutValues, TEXT("BatchGaussian"));
}

void UBatchFastMathLibrary::BatchRsqrt(
    const TArray<float>& Values, TArray<float>& OutValues)
{
    RunUnary(EFastMathUnaryOperation::Rsqrt, Values, OutValues, TEXT("BatchRsqrt"));
}

void UBatchFastMathLibrary::BatchHypot(
    const TArray<float>& X, const TArray<float>& Y, TArray<float>& OutValues)
{
    if (!SameCount(TEXT("BatchHypot"), X.Num(), Y.Num())) {
        OutValues.SetNum(0);
        return;
    }
    OutValues.SetNumUninitialized(X.Num());
    if (!FastMathBatchBinary(
            EFastMathBinaryOperation::Hypot, X.GetData(), Y.GetData(),
            OutValues.GetData(), static_cast<std::size_t>(X.Num()))) {
        UE_LOG(LogTemp, Error, TEXT("FastMathSIMD BatchHypot received an invalid buffer."));
        OutValues.SetNum(0);
    }
}

FString UBatchFastMathLibrary::GetActiveSIMDInstructionSet()
{
    return FString(UTF8_TO_TCHAR(FastMathGetActiveSIMDInstructionSet()));
}
