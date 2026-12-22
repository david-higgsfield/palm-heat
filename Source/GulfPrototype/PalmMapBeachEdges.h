#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmMapBeachEdges.generated.h"

class AActor;
class ACharacter;
class APawn;
class UPrimitiveComponent;
class UWorld;

struct FPalmBeachSea
{
    float Depth = 0.f;
    float SwimDepth = 76.f;
    float StandBand = 4.f;
    float FloatZ = 0.f;
    float WadeMax = 0.f;
    bool bSplash = false;
};

UCLASS()
class GULFPROTOTYPE_API UPalmMapBeachEdges : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override { return bBegun; }
    virtual bool IsTickableWhenPaused() const override { return true; }
    virtual TStatId GetStatId() const override;

    static bool Sea(const ACharacter& Hero, bool bSwimmingNow, FPalmBeachSea& Out);

    static void SeaStop(ACharacter& Hero, FVector& Velocity, float WadePaceNow = 0.f);

    static bool CoverWord(const UObject* WorldContext, FString& OutWord, int32& OutStep);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString Status(const UObject* WorldContext);

private:
    void Build(UWorld& World);
    void ReadShore(UWorld& World);
    void SetSea(bool bOn);
    void HoldKeys(UWorld& World, bool bHold);
    bool BedAt(const UWorld& World, double X, double Y, double FromZ, double& OutZ, const AActor* Ignore = nullptr) const;
    double ShoreX(double Y) const;
    double LineX(const TArray<float>& Line, double Y) const;

    struct FBlock { FVector At; FVector Extent; double Yaw; int32 Way; };
    TArray<FBlock> Blocks;
    UPROPERTY(Transient) TObjectPtr<AActor> Holder;
    TArray<TWeakObjectPtr<UPrimitiveComponent>> SeaPlanes;
    TWeakObjectPtr<APawn> KeysHeldPawn;
    TArray<float> Shore;
    TArray<float> SwimLine;
    int32 SeaModeNow = -1;
    double ShoreY0 = 0., NorthY = 0., SouthY = 0.;
    bool bBegun = false, bBuilt = false, bEdges = false, bSea = false, bWord = false, bSeaOn = false;
    bool bCoverSeen = false, bStartOver = false, bKeysHeld = false, bShown = false;
    int32 Ticks = 0, WallCount = 0, HedgeCount = 0, BoxCount = 0, Traced = 0, Kept = 0, SeaState = 0, WordNow = 0;
    int32 LidCount = 0, FootsDeep = 0;
    float LastCover = 0.f;
    double Began = 0., WallMetres = 0., SeaMetres = 0., BuildSeconds = 0., LastSeaLine = -10.;

    void LayPools(UWorld& World);
    TArray<TWeakObjectPtr<UPrimitiveComponent>> PoolFloors;
    double PoolDepthNow = -1., LastPoolLine = -10.;
    int32 PoolNow = 0;

};
