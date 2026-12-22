#pragma once

#include "CoreMinimal.h"

class UCanvas;

namespace PalmWantedNow
{

    int32 Value();
    inline bool On() { return Value() != 0; }

    int32 Least(bool bExplosive);

    bool Rises(const UObject* WorldContext);

    bool Stars(UCanvas* Canvas, float W, float S, int32 Level, double Now, const FLinearColor& Lit, const FLinearColor& Unlit);
}
