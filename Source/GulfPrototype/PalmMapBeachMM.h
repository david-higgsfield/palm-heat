#pragma once

#include "CoreMinimal.h"

class AGulfHUD;
class UCanvas;

namespace PalmMapBeachMM
{

    GULFPROTOTYPE_API bool On(const UObject* WorldContext);

    void DrawMini(AGulfHUD& Hud, UCanvas* Canvas, float W, float H, float S);

    void DrawBig(AGulfHUD& Hud, UCanvas* Canvas, float W, float H, float S);

    GULFPROTOTYPE_API FString District(const FVector& World);

    GULFPROTOTYPE_API FString Street(const FVector& World);

    GULFPROTOTYPE_API FString PlaceName(const FVector& World);

    GULFPROTOTYPE_API FString SoundDistrict(const FVector& World);
}
