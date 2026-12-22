#pragma once

#include "CoreMinimal.h"

class ULevel;
class UWorld;

struct GULFPROTOTYPE_API FPalmBeachLook
{

    static void NightShown(UWorld& World, ULevel* NightLevel, const FString& NightPath);

    static void NightGone(UWorld& World);

    static FString Status(const UWorld* World);
    static bool IsReferenceDay(const UWorld* World);
};
