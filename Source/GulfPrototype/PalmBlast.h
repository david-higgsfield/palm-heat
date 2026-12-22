#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmBlast.generated.h"

class AActor;

struct FPalmPropBlastEvent
{
    FVector Where = FVector::ZeroVector;
    float RadiusCm = 620.f;
    bool bGrenade = false;
    FVector Flight = FVector::ZeroVector;
    TWeakObjectPtr<AActor> Instigator;
    TWeakObjectPtr<AActor> Projectile;
    int32 Serial = 0;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FPalmPropBlastDelegate, const FPalmPropBlastEvent&);

UCLASS()
class GULFPROTOTYPE_API UPalmPropBlastWatch : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;

    FPalmPropBlastDelegate OnBlast;

    void Raise(FPalmPropBlastEvent Event);
    int32 Count() const { return Bursts; }

private:
    void ActorDestroyed(AActor* Actor);
    FDelegateHandle DestroyedHandle;
    int32 Bursts = 0;
};

UCLASS(Config=PalmPropBlast)
class UPalmPropBlastSettings : public UObject
{
    GENERATED_BODY()
public:

    UPROPERTY(Config) int32 Default = 0;

    UPROPERTY(Config) int32 PutBack = 1;
    UPROPERTY(Config) float PutBackSeconds = 45.f;
    UPROPERTY(Config) float PutBackDistanceCm = 8000.f;

    UPROPERTY(Config) float RestSeconds = 1.5f;
    UPROPERTY(Config) float RestLimitSeconds = 20.f;

    UPROPERTY(Config) float ShieldHeightCm = 150.f;

    UPROPERTY(Config) int32 Solid = 1;

    UPROPERTY(Config) float ShoveMaxKg = 40.f;

    UPROPERTY(Config) int32 ShovedIsGround = 0;

    UPROPERTY(Config) float LyingThresholdShare = .5f;
    UPROPERTY(Config) float PressSeconds = 1.2f;

    UPROPERTY(Config) int32 Floor = 1;

    UPROPERTY(Config) float LightDragKg = 0.f;
    UPROPERTY(Config) float LightDrag = .9f;

    UPROPERTY(Config) float ThrownGrip = 0.f;

    UPROPERTY(Config) int32 FloorPlateLifts = 0;

    UPROPERTY(Config) int32 TrafficYield = 1;
    UPROPERTY(Config) float TrafficYieldCm = 1600.f;

    UPROPERTY(Config) int32 DoorYield = 0;
    UPROPERTY(Config) float DoorYieldCm = 150.f;

    UPROPERTY(Config) int32 PutBackUnseen = 1;

    UPROPERTY(Config) int32 Explosive = 0;
    UPROPERTY(Config) FString ExplosiveModel = TEXT("SM_I_2bd580a30a53fd65");
    UPROPERTY(Config) float ExplosiveHealth = 70.f;
    UPROPERTY(Config) float ExplosiveDelay = .35f;
    UPROPERTY(Config) float ExplosiveKg = 85.f;

    UPROPERTY(Config) float ExplosiveSwapDelay = 0.f;
};
