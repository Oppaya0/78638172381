#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class EFastMathUnaryOperation : uint8
{
    Exp UMETA(DisplayName = "Exp"),
    Log UMETA(DisplayName = "Log"),
    Cbrt UMETA(DisplayName = "Cbrt"),
    Sigmoid UMETA(DisplayName = "Sigmoid"),
    SiLU UMETA(DisplayName = "SiLU"),
    GELU UMETA(DisplayName = "GELU"),
};

UENUM(BlueprintType)
enum class EFastMathBinaryOperation : uint8
{
    Atan2 UMETA(DisplayName = "Atan2"),
    Distance2D UMETA(DisplayName = "Distance 2D"),
    Pow UMETA(DisplayName = "Pow"),
};
