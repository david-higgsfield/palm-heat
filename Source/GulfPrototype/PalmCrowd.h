#pragma once

#include "CoreMinimal.h"

class APalmPed;
class AGulfCharacter;
class UWorld;

struct FPalmCrowd
{

    static void Tick(UWorld* World, const TArray<TObjectPtr<APalmPed>>& People, AGulfCharacter* Hero, float DeltaSeconds, bool bRosterDone);

    static bool IsAway(const APalmPed* Ped);

    static int32 ExtraWanted();
    static int32 ExtraPreset(int32 K, int32 Total, int32 PlayerPreset);
    static void NoteExtra(const APalmPed* Ped);

    static bool NoHeroLook();

    static bool NoRoadWay();

    static bool SidewalkFor(const FVector& P, const FVector& Along, float Extent, FVector& OutHome, FVector& OutAlong, FString& OutLane);

    static void Say(const FString& Line);

    static void Reset();

    static FString Describe();

    static FString Rows();
};
