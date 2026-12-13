#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "BatchFastMathLibrary.generated.h"

UCLASS()
class FASTMATHSIMD_API UBatchFastMathLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchSinCos(
        const TArray<float>& Angles, TArray<float>& OutSin,
        TArray<float>& OutCos);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchAtan2(
        const TArray<float>& Y, const TArray<float>& X, TArray<float>& OutAngles);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchDistance2D(
        const TArray<float>& X, const TArray<float>& Y, TArray<float>& OutDistances);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchNormalize2D(
        const TArray<float>& X, const TArray<float>& Y, TArray<float>& OutX,
        TArray<float>& OutY);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchDistance3D(
        const TArray<float>& X, const TArray<float>& Y, const TArray<float>& Z,
        TArray<float>& OutDistances);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchNormalize3D(
        const TArray<float>& X, const TArray<float>& Y, const TArray<float>& Z,
        TArray<float>& OutX, TArray<float>& OutY, TArray<float>& OutZ);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchExpDecay(
        const TArray<float>& Current, const TArray<float>& Target,
        const TArray<float>& Lambda, const TArray<float>& DeltaTime,
        TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchSmoothstep(
        const TArray<float>& Edge0, const TArray<float>& Edge1,
        const TArray<float>& Values, TArray<float>& OutValues,
        bool bQuintic = false);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchQuatSlerp(
        const TArray<float>& AX, const TArray<float>& AY,
        const TArray<float>& AZ, const TArray<float>& AW,
        const TArray<float>& BX, const TArray<float>& BY,
        const TArray<float>& BZ, const TArray<float>& BW,
        const TArray<float>& Alpha, TArray<float>& OutX,
        TArray<float>& OutY, TArray<float>& OutZ, TArray<float>& OutW);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchGravityFalloff(
        const TArray<float>& DistanceSquared, float Epsilon,
        TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchExp(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchLog(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchPow(
        const TArray<float>& Bases, const TArray<float>& Exponents,
        TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchCbrt(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchSigmoid(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchSiLU(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchGELU(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchErf(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchGaussian(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchRsqrt(const TArray<float>& Values, TArray<float>& OutValues);

    UFUNCTION(BlueprintCallable, Category = "FastMath|Batch")
    static void BatchHypot(
        const TArray<float>& X, const TArray<float>& Y, TArray<float>& OutValues);

    UFUNCTION(BlueprintPure, Category = "FastMath|Batch")
    static FString GetActiveSIMDInstructionSet();
};
