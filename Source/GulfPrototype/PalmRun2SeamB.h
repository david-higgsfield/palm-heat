#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class AGulfCharacter;

namespace PalmRun2SeamB
{

    int32 Bits();

    bool Early();

    void Shape(TFunctionRef<float*(const TCHAR*)> Key, float Speed, float DeltaSeconds, bool bComesIn, double Phase);

    void Keys(AGulfCharacter& Hero, float Forward, float Turn);

    void Limit(AGulfCharacter& Hero, float DeltaSeconds);
}
