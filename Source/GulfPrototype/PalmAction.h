#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PalmAction.generated.h"

class AGulfCharacter;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

namespace PalmAction
{
    void Sound(AActor* Source, FName ID, float Volume = 1.f);
    FVector Floor(UWorld* World, FVector Position, float Lift, const AActor* Ignore = nullptr);
    UStaticMesh* EquipmentMesh(FName ID);
}

UCLASS()
class GULFPROTOTYPE_API APalmArcadeProjectile : public AActor
{
    GENERATED_BODY()
public:
    APalmArcadeProjectile();

    static void Launch(AGulfCharacter* Hero, const FVector& Location, const FVector& Direction, bool bLob, const TArray<AActor*>* Through = nullptr);
    virtual void Tick(float DeltaSeconds) override;
    virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved,
        FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;
private:
    UPROPERTY() TObjectPtr<USphereComponent> Sphere;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
    UPROPERTY() TObjectPtr<UProjectileMovementComponent> Motion;
    bool bBounce = false, bFinished = false;
    float Remaining = 1.8f;
    TArray<TWeakObjectPtr<AActor>> Passed;
    void Burst();
};

UCLASS()
class GULFPROTOTYPE_API APalmPickup : public AActor
{
    GENERATED_BODY()
public:
    APalmPickup();
    void SetItem(FName Item);
    virtual void NotifyActorBeginOverlap(AActor* Other) override;
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<USphereComponent> Collision;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Visual;
    FName Kind = TEXT("cash");
    float Wait = 0.f;
};
