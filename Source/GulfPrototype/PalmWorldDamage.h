#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/TimerHandle.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/HitResult.h"
#include "PalmWorldDamage.generated.h"

class AActor;
class AStaticMeshActor;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UStaticMeshComponent;
struct FPalmPropBlastEvent;

struct FPalmPropBlastKnock
{
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Cluster;
    FTransform Home;
    TArray<TWeakObjectPtr<AStaticMeshActor>> Bodies;
    TWeakObjectPtr<AActor> Light;
    double KnockedAt = 0.;
    double StillSince = -1.;
    TArray<FTransform> Seen;
    bool bResting = false;
    bool bSolid = false;
    bool bShovePending = false;
    int32 Evictions = 0;
    double PressedSince = -1., PressedLast = -1.;
    TWeakObjectPtr<AActor> Car;
    FVector CarAt = FVector::ZeroVector;
    float Grip = 0.f;
    TWeakObjectPtr<AActor> Yield;
    FVector YieldAt = FVector::ZeroVector;
    bool bAtDoor = false;
};

struct FPalmPropBlastShove
{
    TWeakObjectPtr<AStaticMeshActor> Body;
    FVector Velocity = FVector::ZeroVector;
    FVector Spin = FVector::ZeroVector;
    float MoverSpeed = 0.f;
    bool bHero = false;
    TWeakObjectPtr<AActor> Mover;
};

struct FPalmPropBlastTank
{
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Cluster;
    FVector Foot = FVector::ZeroVector;
    float Health = 0.f;
    double BlowAt = -1.;
    bool bBullet = false;
    int32 Link = 0;
    bool bBurst = false;
};

struct FPalmPropBlastTarget
{
    TWeakObjectPtr<UPrimitiveComponent> Box;
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Cluster;
    FVector Foot = FVector::ZeroVector;
};

UCLASS()
class GULFPROTOTYPE_API UPalmWorldDebris : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    void Track(AStaticMeshActor* Actor);

    int32 Blast(const FVector& Where, float RadiusCm, AActor* Source, bool bGrenade);

    void BeginKnock(UHierarchicalInstancedStaticMeshComponent* Cluster, const FTransform& Home);
    void EndKnock();

    bool DimLight(AActor* Light);

    int32 KnockLoose(const FHitResult& Hit, const FVector& Velocity, float ClosingSpeedCm, AActor* Vehicle);

    int32 KnockBody(AStaticMeshActor* Actor, const FVector& Normal, const FVector& Velocity, float ClosingSpeedCm, AActor* Vehicle, bool bBumper);

    UFUNCTION()
    void OnLooseHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

    bool TankHit(const FHitResult& Hit, float Damage);

    void SeatShard(AStaticMeshActor* Piece);

    UFUNCTION(BlueprintCallable, Category="Palm Heat|Props", meta=(WorldContext="WorldContext"))
    static FString PropBlastStatus(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="Palm Heat|Props", meta=(WorldContext="WorldContext"))
    static FString PropBlastStanding(const UObject* WorldContext, FVector Center, float RadiusCm);

    UFUNCTION(BlueprintCallable, Category="Palm Heat|Props", meta=(WorldContext="WorldContext"))
    static FString PropBlastLoose(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="Palm Heat|Props", meta=(WorldContext="WorldContext"))
    static int32 PropBlastTest(const UObject* WorldContext, FVector Where, float RadiusCm, bool bGrenade);

    UFUNCTION(BlueprintCallable, Category="Palm Heat|Props", meta=(WorldContext="WorldContext"))
    static bool PropBlastDrop(const UObject* WorldContext, FName Label, FVector Where, FRotator Turn);
private:
    TArray<TWeakObjectPtr<AStaticMeshActor>> Detached;

    void HearBlast(const FPalmPropBlastEvent& Event);
    void FindClusters();
    void Hold(AStaticMeshActor* Actor);
    void KeepStreet();
    void ApplyShoves();
    void GuardFloor(UWorld* World, ELevelTick TickType, float DeltaSeconds);
    void Rouse(FPalmPropBlastKnock& Knock, AStaticMeshActor* Actor, const FVector& Velocity, const FVector& SpinRadians);
    FPalmPropBlastKnock* KnockOf(const AStaticMeshActor* Actor);
    bool FloorUnder(const FVector& From, const FVector& To, FHitResult& Out) const;

    void LayPlate(AStaticMeshActor* Piece);
    TMap<TWeakObjectPtr<AStaticMeshActor>, int32> FloorLifts;
    int32 Plated = 0;
    int32 DoorYields = 0;
    void SayState();
    TArray<FPalmPropBlastShove> Shoves;

    void FindTanks();
    void TankTick();
    void BlowTank(const FPalmPropBlastTank& Tank);
    bool BurstTank(const FPalmPropBlastTank& Tank, const FVector& Foot);
    FPalmPropBlastTank& TankAt(UHierarchicalInstancedStaticMeshComponent* Cluster, const FVector& Foot);
    TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> TankClusters;
    TArray<FPalmPropBlastTank> Tanks;
    TArray<FPalmPropBlastTarget> TankTargets;
    void MakeTankTarget(UHierarchicalInstancedStaticMeshComponent* Cluster, const FTransform& Home);
    FTimerHandle TankTimer;
    UPROPERTY() TObjectPtr<UMaterialInterface> CharMaterial;
    int32 Exploded = 0, TankLink = 0, TankShapes = 0;
    int32 Yielding = 0, Yielded = 0, BumperKnocks = 0, PutBackHeld = 0;
    bool SeenByHim(const FVector& Place) const;
    bool bTanksFound = false;
    FDelegateHandle FloorHandle;
    FTimerHandle StateTimer;
    int32 StandingAtStart = 0, Shoved = 0, Knocked = 0, Evicted = 0, Lifted = 0, Seated = 0;
    TArray<FPalmPropBlastKnock> Knocks;
    TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Clusters;
    FTimerHandle KeepTimer;
    bool bClustersFound = false;
    int32 OpenKnock = INDEX_NONE, LastKnock = INDEX_NONE;
    int32 Tracked = 0, PutBack = 0;
    int32 Bursts = 0, LastFound = 0, LastThrown = 0, LastSplit = 0, LastPushed = 0;
    double LastMs = 0., WorstMs = 0.;
    FVector LastWhere = FVector::ZeroVector;
};

struct FPalmWorldDamage
{

    static bool TryBreak(const FHitResult& Hit, const FVector& ImpactVelocity, float ClosingSpeedCm, AActor* Vehicle);
    static bool TryPointDamage(const FHitResult& Hit, const FVector& ShotDirection, float Damage, AActor* Source);

    static int32 Blast(UWorld* World, const FVector& Where, float RadiusCm, AActor* Source, bool bGrenade = false);

    static bool IsLooseProp(const FHitResult& Hit);

    static bool ClassNumbers(int32 Class, float& ThresholdCm, float& Transfer, float& Spin, int32& Surface, bool& bAnchored);

};
