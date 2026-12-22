#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "PalmPackPaintTest.generated.h"

class AActor;
class UActorComponent;
class UPrimitiveComponent;

UCLASS()
class UPalmPackPaint : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint")
    static int32 Dress(UPrimitiveComponent* Component, const FString& Dressing, const FString& Role);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint")
    static int32 DressActor(AActor* Actor, const FString& Dressing, const FString& Role);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint")
    static int32 DressLike(AActor* Fractured, const UActorComponent* Module);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static int32 DressWorld(UObject* WorldContext, const FString& Dressing);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static FString Stand(UObject* WorldContext, const FString& Name, FVector At, float Yaw, const FString& Layout, const FString& Dressing);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static FString Redress(UObject* WorldContext, const FString& Name, const FString& Dressing);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static FString Remove(UObject* WorldContext, const FString& Name);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static FString Break(UObject* WorldContext, const FString& Name, const FString& Tag, int32 Index, const FString& Dressing, FVector FieldOffset, bool bField);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static FString Dump(UObject* WorldContext, const FString& Name, const FString& File);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint")
    static FString TexCap(int32 MaxSize);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static FString TexMem(UObject* WorldContext, const FString& Name, const FString& File);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint", meta=(WorldContext="WorldContext"))
    static FString WallColours(UObject* WorldContext, const FString& Material, FVector Min, FVector Max, const FString& File);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint")
    static FString TextureMean(const FString& Path);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint")
    static FString FindMaterials(const FString& NamePart);

    UFUNCTION(BlueprintCallable, Category="PalmPackPaint")
    static FString IniPath();
};
