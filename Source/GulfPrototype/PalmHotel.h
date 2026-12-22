#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmHotel.generated.h"

class AActor;
class AStaticMeshActor;
class UStaticMesh;

UCLASS()
class GULFPROTOTYPE_API UPalmHotel : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:

    static constexpr float LotMinX = 700.f;
    static constexpr float LotMaxX = 3400.f;
    static constexpr float LotMinY = -4560.f;
    static constexpr float LotMaxY = -1000.f;
    static constexpr float LotPorchY = -1600.f;
    static constexpr float LotGroundZ = 15.f;

    static FBox2D LotRect() { return FBox2D(FVector2D(LotMinX, LotMinY), FVector2D(LotMaxX, LotMaxY)); }

    static FVector LotCentre() { return FVector((LotMinX + LotMaxX) * .5f, (LotMinY + LotMaxY) * .5f, LotGroundZ); }

    static FVector LotStreetSide() { return FVector(0.f, 1.f, 0.f); }

    static bool IsOnLot(const FVector& Point)
    {
        return Point.X >= LotMinX && Point.X <= LotMaxX && Point.Y >= LotMinY && Point.Y <= LotMaxY;
    }

    UFUNCTION(BlueprintPure, Category = "Palm Heat|Hotel", meta = (WorldContext = "WorldContext"))
    static bool IsLotClear(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Hotel", meta = (WorldContext = "WorldContext"))
    static bool EnsureLotCleared(UObject* WorldContext, bool bEvenIfOff = false);

    UFUNCTION(BlueprintPure, Category = "Palm Heat|Hotel", meta = (WorldContext = "WorldContext"))
    static FString GetLotSummary(const UObject* WorldContext);

    AStaticMeshActor* GetLotSlab() const { return Slab; }

    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickable() const override { return bLotCleared; }
    virtual bool IsTickableWhenPaused() const override { return true; }

    const TArray<TObjectPtr<AStaticMeshActor>>& GetParts() const { return Parts; }

    AStaticMeshActor* GetCollision() const { return Collision; }

private:
    bool ClearLot(UWorld& World);
    void Carve(UWorld& World, int32 Mode);
    void AfterBeginPlay();
    void KeepLotClear(UWorld& World);

    UPROPERTY()
    TArray<TObjectPtr<AStaticMeshActor>> Parts;
    UPROPERTY()
    TObjectPtr<AStaticMeshActor> Collision;
    UPROPERTY()
    TObjectPtr<AStaticMeshActor> Slab;
    TWeakObjectPtr<AActor> GroundLayers;
    FString LotSummary;
    int32 GroundLayerComponents = 0;
    int32 LightLooks = 0;
    bool bLotTried = false;
    bool bLotCleared = false;
    bool bLightDone = false;
};
