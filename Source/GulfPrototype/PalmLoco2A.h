#pragma once

#include "CoreMinimal.h"

class ACharacter;
class USkeleton;
struct FPalmLead;

namespace PalmLoco2A
{

    int32 Bits();

    bool On();

    bool Stale(const void* Driver);

    void Leads(const void* Driver, FName Family, const USkeleton* Skeleton, TArray<FPalmLead>& Leads);

    float EntryTime(const FPalmLead& Clip, float Time, float DeltaSeconds);

    FName StopAfterStart(FName StartSlot, const TArray<FPalmLead>& Leads);

    void SpeedSet(ACharacter& Character);

    void Momentum(ACharacter& Character, float DeltaSeconds);
}
