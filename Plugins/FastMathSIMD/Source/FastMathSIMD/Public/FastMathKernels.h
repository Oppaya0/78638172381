#pragma once

#if defined(FASTMATHSIMD_STANDALONE)
#include <cstdint>
using uint8 = std::uint8_t;
#define UMETA(...)
#define UENUM(...)
#else
#include "CoreMinimal.h"
#endif

UENUM(BlueprintType)
enum class EFastMathUnaryOperation : uint8
{
    Exp UMETA(DisplayName = "Exp"),
    Log UMETA(DisplayName = "Log"),
    Cbrt UMETA(DisplayName = "Cbrt"),
    Sigmoid UMETA(DisplayName = "Sigmoid"),
    SiLU UMETA(DisplayName = "SiLU"),
    GELU UMETA(DisplayName = "GELU"),
    Erf UMETA(DisplayName = "Erf"),
    Gaussian UMETA(DisplayName = "Gaussian"),
    Rsqrt UMETA(DisplayName = "Rsqrt"),
};

UENUM(BlueprintType)
enum class EFastMathBinaryOperation : uint8
{
    Atan2 UMETA(DisplayName = "Atan2"),
    Distance2D UMETA(DisplayName = "Distance 2D"),
    Pow UMETA(DisplayName = "Pow"),
    Hypot UMETA(DisplayName = "Hypot"),
};
