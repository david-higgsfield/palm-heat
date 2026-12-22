#pragma once
#include "CoreMinimal.h"

struct FPalmPortHud
{

    static void Row(FName Id, const FString& Text);

    static void Flash(const FString& Text, float Seconds);
};
