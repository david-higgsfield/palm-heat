#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "PalmMotionAuthoring.generated.h"

class UAnimSequence;
class USkeletalMesh;
class USkeleton;

UCLASS()
class UPalmMotionAuthoring : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString DescribeSkeleton(USkeleton* Skeleton, USkeletalMesh* Mesh);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString DescribeSequence(UAnimSequence* Sequence);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString Bind(UAnimSequence* Sequence, USkeleton* Target, USkeletalMesh* Leader, const TArray<FName>& AlsoRemove);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString RootKeys(UAnimSequence* Sequence, TArray<FTransform>& Keys, float& FramesPerSecond);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString FlattenRoot(UAnimSequence* Sequence);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString GroundFeet(UAnimSequence* Sequence, USkeletalMesh* Leader, float FloorCm, float SoftCm, float ToeFloorCm);

    UFUNCTION(BlueprintCallable, Category="PalmAuthoring")
    static FString Compress(UAnimSequence* Sequence);
};
