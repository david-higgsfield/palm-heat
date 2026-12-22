#pragma once
#include "CoreMinimal.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class ULocalLightComponent;
class USkyLightComponent;
class UWorld;

struct FPalmSceneLighting
{
    void Select(UWorld* World, int32 Phase);
    void Tick(UWorld* World, float DeltaSeconds);

private:
    struct FPractical
    {
        TWeakObjectPtr<ULocalLightComponent> Light;
        float Lumens;
        bool bLobby;
    };
    TWeakObjectPtr<UDirectionalLightComponent> Sun;
    TWeakObjectPtr<USkyLightComponent> Sky;
    TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
    TArray<FPractical> Practicals;
    bool bInitialized = false;
    int32 From = 1, To = 1, Requested = 1;
    float Elapsed = 0.f;

    void Initialize(UWorld* World);
    void Apply(UWorld* World, float Mix);
};
