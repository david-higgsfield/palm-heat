#include "PalmWorldInstances.h"
#include "PalmWorldDamage.h"
#include "Engine/DamageEvents.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

APalmWorldInstances::APalmWorldInstances()
{
    PrimaryActorTick.bCanEverTick = false;
    Instances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Instances"));
    SetRootComponent(Instances);
    Instances->SetMobility(EComponentMobility::Static);
    Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Instances->SetCanEverAffectNavigation(false);
}

float APalmWorldInstances::TakeDamage(float Damage, const FDamageEvent& Event, AController* Instigator, AActor* Source)
{
    if (Event.IsOfType(FPointDamageEvent::ClassID))
    {
        const auto& Point = static_cast<const FPointDamageEvent&>(Event);
        FPalmWorldDamage::TryPointDamage(Point.HitInfo, Point.ShotDirection, Damage, Source);
    }
    return Super::TakeDamage(Damage, Event, Instigator, Source);
}
