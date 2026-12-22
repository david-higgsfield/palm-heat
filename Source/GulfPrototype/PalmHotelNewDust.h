#pragma once

#include "CoreMinimal.h"

class AActor;
class UInstancedStaticMeshComponent;
class UMaterialInterface;

class FPalmHotelDust
{
public:
    void Start(AActor* Holder, UMaterialInterface* Material);
    void Burst(const FVector& WorldAt, const FVector& WorldPush, float Size, int32 Count, FRandomStream& Rng);
    void Landing(const FVector& WorldAt, float Size, FRandomStream& Rng);
    void Trail(const FVector& WorldAt, const FVector& V, float Size, FRandomStream& Rng);
    void Tick(float Dt, const FVector& CameraAt, float FloorZ, const FVector& Wind);
    void Clear();
    int32 Num() const;

private:
    enum class EKind : uint8 { Cloud, Ring, Wake };

    struct FSprite
    {
        FVector Position, Velocity;
        double DistanceSq = 0.;
        float Time = 0.f;
        float Life, Width, Aspect, Roll, Spin;
        float Opacity, Seed, Darkness;
        EKind Kind;

        void Advance(float Dt, float FloorZ, const FVector& Wind);
        FTransform Billboard(const FVector& CameraAt) const;
    };

    static constexpr int32 Capacity = 1400;
    void MakeRoom(int32 Count);
    FSprite& Spawn(EKind Kind, FRandomStream& Rng);

    TWeakObjectPtr<UInstancedStaticMeshComponent> Planes;
    TArray<FSprite> Sprites;
    TArray<int32> DrawOrder;
    TArray<FTransform> Transforms;
};
