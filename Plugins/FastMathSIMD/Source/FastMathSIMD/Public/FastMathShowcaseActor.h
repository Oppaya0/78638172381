#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "FastMathShowcaseActor.generated.h"

UCLASS()
class FASTMATHSIMD_API AFastMathShowcaseActor : public AActor
{
    GENERATED_BODY()

public:
    AFastMathShowcaseActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FastMath|Showcase")
    TArray<float> Angles;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FastMath|Showcase")
    TArray<float> SineValues;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FastMath|Showcase")
    TArray<float> CosineValues;

    UFUNCTION(BlueprintCallable, Category = "FastMath|Showcase")
    void RunSinCosShowcase();
};
