#pragma once

#include "CoreMinimal.h"

class AActor;
class UBoxComponent;
class UWorld;
struct FHitResult;
struct FPalmRoadDynamics;

struct FPalmBeachCrash
{

    struct FCar
    {
        AActor* Actor = nullptr;
        UBoxComponent* Hull = nullptr;
        FPalmRoadDynamics* Road = nullptr;
        const AActor* Driver = nullptr;
        FString Id;
        FVector Size = FVector::ZeroVector;
        bool bDents = true;
    };
    enum class EAnswer : uint8
    {
        Base,
        First,
        Going,
        Next,
        Theirs
    };

    static bool On(const UWorld* World);

    static EAnswer Meet(const FCar& Car, const FCar* Other, const FHitResult& Hit);

    static void Take(const FCar& Car, const FCar* Other, const FHitResult& Hit, float RestSeconds, float VerticalSpeed);

    static void Tend(const FCar& Car);

    struct FCam { bool bOn; float Kmh, Swing, Rise, Pull, In, Hold, Out, StillKmh, StillWait; };
    static FCam Cam(const UWorld* World);
};
