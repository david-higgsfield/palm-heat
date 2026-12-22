#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "PalmMapBeachPeriod.generated.h"

class ULevel;
class USceneComponent;
class UWorld;

UCLASS()
class GULFPROTOTYPE_API UPalmMapBeachPeriod : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override { return bBegun; }
    virtual bool IsTickableWhenPaused() const override { return true; }
    virtual TStatId GetStatId() const override;

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString Status(const UObject* WorldContext);

private:
    struct FTaken
    {
        TWeakObjectPtr<USceneComponent> Component;
        int32 Row = 0;
        uint8 CollisionWas = 0;
        uint8 Level = 1;
        bool bMesh = true;
    };

    void LevelAdded(ULevel* Level, UWorld* World);
    void Look(ULevel* Level);
    void Put(FTaken& Piece, bool bHide);
    void PutAll(int32 Level);
    int32 HiddenNow() const;
    FString Kinds() const;
    void Summary(const TCHAR* Why);

    TArray<FTaken> Taken;
    TSet<FObjectKey> Seen;
    TArray<int32> PerRow;
    FDelegateHandle AddedHandle;
    bool bBegun = false, bSummaryDue = false;
    int32 LevelNow = 0, Levels = 0, InstancedSkipped = 0, Ticks = 0, Calm = 0, Summaries = 0;
    double Began = 0., LookSeconds = 0.;
};
