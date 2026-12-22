#pragma once

#include "CoreMinimal.h"

class AActor;
class UBoxComponent;
class UWorld;
struct FHitResult;

struct FPalmBeachPockets
{

    static bool Record(const UWorld* World);

    static bool On(const UWorld* World);

    static bool MoveOut(AActor& Car, UBoxComponent* Hull, const FHitResult& Hit, float Dt, bool bDriven, FVector& Out);

    static void End(AActor& Car, UBoxComponent* Hull, const FHitResult& Hit, const FVector& From, const FVector& Out, float Dt, bool bInside,
        bool bWantsDown, float OverFloorCm, bool bDriven, FVector& Velocity, uint8& Held);
};
