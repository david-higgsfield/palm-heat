#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"

class APalmVehicle;
class ACharacter;
class UWorld;

struct FPalmBoardNewB
{

    static int32 Mode();

    static bool OwnsDoor(const APalmVehicle& Car, const ACharacter* Character);

    static bool Pose(APalmVehicle& Car, float IntoSeat);

    static bool Takes(const APalmVehicle& Car, const ACharacter* Who, float Side) { return Eligible(Car, Who, Side); }

private:
    static bool Eligible(const APalmVehicle& Car, const ACharacter* Who, float Side);
    static bool Plan(APalmVehicle& Car);
    static void Apply(APalmVehicle& Car, float T);
    static void Tail(APalmVehicle& Car, float U);
    static void Measure(APalmVehicle& Car, float T, const TCHAR* Route);
    static void WorldTick(UWorld* World, ELevelTick Type, float DeltaSeconds);
    friend struct FPalmBoardNewBStart;
};
