#pragma once

#include "CoreMinimal.h"

class AGulfCharacter;
struct FPoseContext;

struct FPalmWeaponCarry
{
    static int32 Value();

    static bool Tick(AGulfCharacter& Hero, float Dt, bool bSprinting, bool bGone);

    static bool IsLow(const AGulfCharacter& Hero);

    static void Fired(AGulfCharacter& Hero);

    static int32 HipShot(const AGulfCharacter& Hero);

    static FTransform LaunchPose(const AGulfCharacter& Hero, const FTransform& InHand, const FTransform& Drawn);

    static void Layer(FPoseContext& Output);
};
