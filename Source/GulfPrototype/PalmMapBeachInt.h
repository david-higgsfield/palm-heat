#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "PalmMapBeachInt.generated.h"

class ULevel;
class ULocalLightComponent;
class UWorld;

UCLASS()
class GULFPROTOTYPE_API UPalmMapBeachLamps : public UTickableWorldSubsystem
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
    struct FLamp
    {
        TWeakObjectPtr<ULocalLightComponent> Light;
        uint8 Kind = 0;
        bool bOff = false;
        bool bShadowOff = false;
    };

    void LevelAdded(ULevel* Level, UWorld* World);
    void Look(ULevel* Level);
    void PutAll(bool bWantOff);
    bool WantOff(const UWorld& World) const;
    FString Line(const TCHAR* Why) const;

    TArray<FLamp> Lamps;
    TSet<FObjectKey> Seen;
    FDelegateHandle AddedHandle;
    bool bBegun = false, bOff = false, bSummaryDue = false, bNoShadows = false;
    int32 Levels = 0, NotTheMaps = 0, Shadowed = 0, Relit = 0, Ticks = 0, Calm = 0, Flips = 0;
    double Began = 0., LookSeconds = 0.;
    FString FirstNotTheMaps;
};
