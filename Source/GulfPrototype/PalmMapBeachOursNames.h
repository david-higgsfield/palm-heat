#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "PalmMapBeachOursNames.generated.h"

class ULevel;
class USceneComponent;
class UStaticMeshComponent;
class UWorld;

UCLASS()
class GULFPROTOTYPE_API UPalmMapBeachOursNames : public UTickableWorldSubsystem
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

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static int32 SetNow(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static bool Choose(const UObject* WorldContext, int32 Set);

    void Switch(int32 Set, const TCHAR* Why, bool bSay);
    void Reload(const TCHAR* Why);
    void Census();
    FString Line(const TCHAR* Why) const;
    bool Begun() const { return bBegun; }

private:
    struct FTaken
    {
        TWeakObjectPtr<USceneComponent> Component;
        TWeakObjectPtr<UStaticMeshComponent> Plate;
        int32 Row = 0;
        int32 Slot = 0;
        uint8 Kind = 0;
        uint8 CollisionWas = 0;
        bool bByMesh = false;
        bool bMineOff = false;
        bool bHidden = false;
    };

    void LevelAdded(ULevel* Level, UWorld* World);
    void Look(ULevel* Level);
    void Put(FTaken& Thing, bool bOff);
    void Head();
    FString Label(int32 Set) const;

    TArray<FTaken> Taken;
    TSet<FObjectKey> Seen;
    FDelegateHandle AddedHandle;
    FKey Key;
    FString KeyName;
    bool bBegun = false, bSummaryDue = false, bKeyWasDown = false;
    bool bLampsOff = true, bReliefOn = true, bCollisionOff = true;
    float Seconds = 2.f;
    int32 SetIs = 1, Switches = 0, Levels = 0, Ticks = 0, Calm = 0, Relit = 0;
    int32 ByMesh = 0, MeshDiffers = 0, FolderDiffers = 0, AfterBlack = 0, PlatesFailed = 0;
    double Began = 0., LookSeconds = 0.;
};
