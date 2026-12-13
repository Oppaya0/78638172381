#include "FastMathShowcaseActor.h"

#if defined(FASTMATHSIMD_STANDALONE)
#else
#include "FastMathDispatch.h"
#endif

#include <cmath>

AFastMathShowcaseActor::AFastMathShowcaseActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AFastMathShowcaseActor::RunSinCosShowcase()
{
    SineValues.Reset();
    CosineValues.Reset();
    SineValues.Reserve(Angles.Num());
    CosineValues.Reserve(Angles.Num());

    for (const float angle : Angles)
    {
        float sineValue = 0.0f;
        float cosineValue = 0.0f;
#if defined(FASTMATHSIMD_STANDALONE)
        sineValue = std::sin(angle);
        cosineValue = std::cos(angle);
#else
        FastMathSinCos(angle, &sineValue, &cosineValue);
#endif
        SineValues.Add(sineValue);
        CosineValues.Add(cosineValue);
    }
}
