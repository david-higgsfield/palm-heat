#pragma once

#include "CoreMinimal.h"

class APalmVehicle;
class UWorld;

struct FPalmHullFit
{
    static int32 Value();
    static FVector Extent(APalmVehicle& Vehicle);
    static void FleetSpawned(UWorld* World);
    static void Changed();
    static void ApplyAll(UWorld* World, int32& Fitted, int32& Kept, int32& Others);
    static bool Free(const APalmVehicle& Vehicle, const FVector& Wanted, FString& OutBlocker);
};
