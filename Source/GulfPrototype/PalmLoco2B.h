#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/Object.h"
#include "PalmLoco2B.generated.h"

class ACharacter;
struct FPoseContext;

UCLASS(Config=PalmLoco2Turns)
class UPalmLoco2TurnSettings : public UObject
{
    GENERATED_BODY()
public:

    UPROPERTY(Config) int32 OnSpot = 1;
    UPROPERTY(Config) int32 Back = 1;
    UPROPERTY(Config) int32 SideStart = 1;

    UPROPERTY(Config) int32 Arc = 1;

    UPROPERTY(Config) float RateWalk = 220.f;
    UPROPERTY(Config) float RateJog = 160.f;
    UPROPERTY(Config) float RateSprint = 105.f;

    UPROPERTY(Config) float ArcFromSpeed = 60.f;

    UPROPERTY(Config) int32 Lean = 1;

    UPROPERTY(Config) float LeanGain = .45f;
    UPROPERTY(Config) float LeanMost = 9.f;

    UPROPERTY(Config) float LeanSeconds = .22f;

    UPROPERTY(Config) float LeanSpine = .35f;
    UPROPERTY(Config) float LeanHead = .5f;
};

struct FPalmLoco2B
{

    static bool On();

    static void Steer(ACharacter& Hero);
};

UCLASS()
class GULFPROTOTYPE_API UPalmLoco2BLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category="Palm Heat|Loco2") static FString State();
};

struct FPalmLoco2BLean
{

    void PreUpdate(const ACharacter* Owner, float Dt, bool bLoop, FVector (&Ankles)[2]);

    void Evaluate(FPoseContext& Output);

private:
    float Degrees = 0.f;
    float Spine = 0.f, Head = 0.f;
    FVector Shift = FVector::ZeroVector;
    uint64 Stamp = 0;
    float LastYaw = 0.f;
    bool bHasYaw = false;

    uint16 Serial = 0;
    bool bBones = false;
    int32 Pelvis = INDEX_NONE, HeadBone = INDEX_NONE, SpineBones[3] = {INDEX_NONE, INDEX_NONE, INDEX_NONE};
    int32 Thigh[2] = {INDEX_NONE, INDEX_NONE}, Calf[2] = {INDEX_NONE, INDEX_NONE}, Foot[2] = {INDEX_NONE, INDEX_NONE};
    FVector ThighFront[2] = {FVector::ZeroVector, FVector::ZeroVector};
    void FindBones(const struct FBoneContainer& Bones);
};
