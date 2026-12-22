#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "PalmMapBeachOursPaint.generated.h"

class AActor;
class ULevel;
class ULightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;
class UWorld;

UCLASS()
class GULFPROTOTYPE_API UPalmMapBeachOursPaint : public UTickableWorldSubsystem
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

    bool Begun() const { return bBegun; }
    void Ask(const FString& SetName, const TCHAR* Why);
    void Next(const TCHAR* Why);
    void Reload();
    void Check(const TCHAR* Why);
    void Houses();
    void InstancesOn(bool bOn, const TCHAR* Why);
    FString StatusLine() const;

private:

    struct FSource
    {
        int32 House = 0;
        TWeakObjectPtr<UMaterialInterface> Material;
        FName Name;
        uint8 Kind = 0;
        uint8 Role = 0;
        FName Param;
        FLinearColor Own = FLinearColor::White;
        FLinearColor Own2 = FLinearColor::White;
        float OwnBright = 1.f;
        bool bHas2 = false, bHasBright = false, bPainted = false;
        int32 Places = 0;
        int32 Instance = INDEX_NONE;
        FLinearColor Now = FLinearColor::White;
    };

    struct FPlace
    {
        TWeakObjectPtr<UStaticMeshComponent> Part;
        int32 Slot = 0;
        int32 Source = 0;
        bool bHadOverride = false;
        bool bOurs = false;
    };

    struct FLamp
    {
        TWeakObjectPtr<ULightComponent> Light;
        int32 House = 0;
        FColor Own = FColor::White;
        uint8 OwnMobility = 0;
        bool bNeon = false;
        bool bMadeMovable = false;
    };
    struct FHouse
    {
        FString Id;
        int32 Pieces = 0, ByOwner = 0, AllPlaces = 0, Places = 0, Lamps = 0;
        int32 PlacesByKind[6] = {0, 0, 0, 0, 0, 0};
        TMap<FObjectKey, int32> ByMaterial;
        TMap<FName, int32> Left;
        TMap<FName, int32> Named;
        bool bDirty = false;
    };

    void LevelAdded(ULevel* Level, UWorld* World);
    void LevelRemoved(ULevel* Level, UWorld* World);
    void Look(ULevel* Level);
    int32 SourceFor(int32 House, UMaterialInterface* Material, int32 Kind);
    void Plan(int32 House);
    void PaintHouse(int32 House);
    void PaintLamp(FLamp& Lamp);
    void PaintAll(const TCHAR* Why, bool bSay);
    void Lay(FPlace& Place, bool bOurs);
    void Prune();
    void Summary(const TCHAR* Why);
    void ReadIni();
    void Flash() const;
    bool Colour(int32 House, int32 Role, FLinearColor& Out) const;

    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Instances;

    TArray<FSource> Sources;
    TArray<FPlace> Places;
    TArray<FLamp> Lamps;
    TArray<FHouse> HouseRows;
    TMap<FString, int32> HouseIndex;
    TMap<FName, int8> KindByName;
    TSet<FObjectKey> Seen;
    TArray<FString> SetNames;
    FString SetNow;
    FDelegateHandle AddedHandle, RemovedHandle;
    bool bBegun = false, bInstancesOn = true, bSummaryDue = false, bPruneDue = false, bIniFromFile = false;
    int32 Levels = 0, Ticks = 0, Calm = 0, Summaries = 0, MadeMovable = 0, NoParam = 0, KeptFabric = 0, SkippedLens = 0, SkippedLamps = 0, PlainLamps = 0;
    int32 OtherHouse = 0, Steps = 0, PendingAt = INDEX_NONE, LaidInSight = 0, LampsInSight = 0;
    bool bPendingOurs = true;
    double Began = 0., LookSeconds = 0., PaintSeconds = 0., LastStep = 0., LastStepMs = 0., LastPieceAt = 0.;
};
