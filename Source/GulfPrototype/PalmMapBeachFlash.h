#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmMapBeachFlash.generated.h"

class APostProcessVolume;

UCLASS()
class GULFPROTOTYPE_API UPalmMapBeachFlash : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override { return bOn; }
    virtual TStatId GetStatId() const override;
    FString StatusLine() const;
    void Changed() { bChanged = true; }

private:
    void OnActorSpawned(AActor* Actor);
    void Put(UWorld& World, int32 Wanted, double Now, const TCHAR* Why);

    UPROPERTY(Transient) TObjectPtr<APostProcessVolume> Hold;
    TArray<TWeakObjectPtr<AActor>> Fresh;
    FDelegateHandle ActorSpawned;
    bool bOn = false;
    int32 State = 0;
    int32 Bursts = 0, Holds = 0;
    double HeldAt = 0., HoldUntil = 0., ReleaseUntil = 0.;
    float LastAwayCm = -1.f;
    int32 Applied = 0, Nudge = 0;
    float NudgeWas = -1.f;
    bool bChanged = false;
};
