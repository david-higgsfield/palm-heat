#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "PalmClipAuthoring.generated.h"

class UAnimSequence;
class USkeletalMesh;

UCLASS()
class UPalmClipAuthoring : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString RefitRoot(UAnimSequence* Sequence, float StepSeconds, int32 Shape, float MovingSpeed, bool bApply);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString RaiseFoot(UAnimSequence* Sequence, USkeletalMesh* Leader, int32 Side, const TArray<float>& RaiseCm);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString RelaxHands(UAnimSequence* Sequence, UAnimSequence* Donor, float DonorTime, const TArray<float>& Weight, bool bApply);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString LiftFoot(UAnimSequence* Sequence, USkeletalMesh* Leader, bool bRight, float Cm);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString RetimeRoot(UAnimSequence* Sequence, int32 Shape, float RoundSeconds, float FromSeconds, float ToSeconds, bool bApply);
};
