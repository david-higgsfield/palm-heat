#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmTraffic.generated.h"

struct FPalmTrafficState;

UCLASS(Config=PalmTraffic)
class GULFPROTOTYPE_API UPalmTrafficSettings : public UObject
{
    GENERATED_BODY()
public:
    UPROPERTY(Config) int32 Loaded = 0;
    UPROPERTY(Config) int32 TrafficDefault = 0;
    UPROPERTY(Config) int32 Count = 8;
    UPROPERTY(Config) float HeavyShare = .15f;
    UPROPERTY(Config) int32 Turns = 2;
    UPROPERTY(Config) int32 Look = 0;
};

UCLASS()
class GULFPROTOTYPE_API UPalmTrafficSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual bool IsTickable() const override;
    virtual TStatId GetStatId() const override;

    UFUNCTION(BlueprintPure, Category="Palm Heat|Traffic", meta=(WorldContext="WorldContext"))
    static FString Describe(const UObject* WorldContext);

private:
    friend struct FPalmTrafficPort;
    TSharedPtr<FPalmTrafficState> State;
};
