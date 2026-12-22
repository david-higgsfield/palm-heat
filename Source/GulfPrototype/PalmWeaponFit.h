#pragma once

#include "CoreMinimal.h"

class AGulfCharacter;

struct FPalmWeaponFit
{
    static int32 Value();

    static bool Refit(AGulfCharacter& Hero, const TCHAR* SlotId);

    static void Fired(AGulfCharacter& Hero);

    static void LaunchPoint(const AGulfCharacter& Hero, FVector& InOutMuzzle);

    static void RefitAll();
};
