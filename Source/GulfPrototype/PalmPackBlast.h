#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmPackBlast.generated.h"

class ULevelStreamingDynamic;

UCLASS()
class UPalmPackBlast : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:

    UFUNCTION(BlueprintCallable, Category="PalmHotelPack", meta=(WorldContext="WorldContext"))
    static FString Blast(UObject* WorldContext, FVector Where, float Radius, bool bField);

    static bool Enabled(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="PalmHotelPack", meta=(WorldContext="WorldContext"))
    static FString Pieces(UObject* WorldContext, float MoveCm);
};

UCLASS()
class UPalmPackStage : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    void Apply();
    bool IsPlaced() const { return bPlaced; }
    FString BlastHere(FVector Where, float Radius, bool bField);

    UFUNCTION(BlueprintCallable, Category="PalmHotelPack", meta=(WorldContext="WorldContext"))
    static FString Status(UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="PalmHotelPack", meta=(WorldContext="WorldContext"))
    static bool Rocket(UObject* WorldContext, FVector From, FVector Direction, bool bLob);

    UFUNCTION(BlueprintCallable, Category="PalmHotelPack")
    static int32 Compiling();

private:
    void PlaceBuilding();
    void RemoveBuilding(const TCHAR* Reason);
    int32 CountPackActors(int32* Modules = nullptr) const;
    UFUNCTION()
    void HandleLevelShown();

    UPROPERTY()
    TObjectPtr<ULevelStreamingDynamic> Streaming;
    UPROPERTY()
    TObjectPtr<AActor> Slab;
    UPROPERTY()
    TMap<FName, TObjectPtr<UClass>> Rows;
    UPROPERTY()
    TObjectPtr<UClass> Bomb;
    TArray<TWeakObjectPtr<AActor>> Fractured;
    TArray<double> GroundHeights;
    double GroundFootMin = 0., GroundFootMax = 0., GroundSlabMin = 0.;
    int32 GroundSamples = 0;
    FVector Origin = FVector::ZeroVector;
    float Yaw = 0.f;
    float KeepMinX = 0.f;
    float Life = 0.f;
    int32 Kept = 0;
    int32 Cut = 0;
    int32 Blasts = 0;
    bool bLoosen = false;
    bool bBegun = false;
    bool bPlaced = false;
    bool bShown = false;
};
