#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/SoftObjectPath.h"
#include "PalmGroundFinish.generated.h"

class APlayerController;
class UWorld;

struct FPalmGroundFinish
{

    static void Initialize(UWorld* World);

    static void Apply(UWorld* World, int32 FromPhase, int32 ToPhase, float Mix);

    static void SetOld(UWorld* World, bool bOld);
    static bool IsOld();

    static void KeyPressed(APlayerController* Controller);

    static FString HudLine();

    static FString Summary();

    static FString StateJson();
};

USTRUCT()
struct FPalmGroundLightValue
{
    GENERATED_BODY()
    UPROPERTY() FName Name;
    UPROPERTY() float Day = 0.f;
    UPROPERTY() float Sunset = 0.f;
    UPROPERTY() float Night = 0.f;
};

UCLASS(Config=PalmGround)
class UPalmGroundSettings : public UObject
{
    GENERATED_BODY()
public:

    UPROPERTY(Config) bool bEnabled = true;

    UPROPERTY(Config) bool bExcludeDecalsFromRayTracing = true;

    UPROPERTY(Config) int32 RealDefault = 0;
    UPROPERTY(Config) TArray<FPalmGroundLightValue> LightValues;
};

UCLASS()
class GULFPROTOTYPE_API UPalmGroundLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Palm Heat|Ground", meta=(WorldContext="WorldContext"))
    static void SetOldGround(UObject* WorldContext, bool bOld);
    UFUNCTION(BlueprintPure, Category="Palm Heat|Ground")
    static bool IsOldGround();
    UFUNCTION(BlueprintPure, Category="Palm Heat|Ground")
    static FString GetGroundSummary();
    UFUNCTION(BlueprintPure, Category="Palm Heat|Ground")
    static FString GetGroundState();
    UFUNCTION(BlueprintPure, Category="Palm Heat|Ground")
    static FString GetGroundHudLine();
};
