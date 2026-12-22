#include "PalmBlast.h"
#include "PalmAction.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"

void UPalmPropBlastWatch::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!World.IsGameWorld() || DestroyedHandle.IsValid()) return;
    DestroyedHandle = World.AddOnActorDestroyedHandler(
        FOnActorDestroyed::FDelegate::CreateUObject(this, &UPalmPropBlastWatch::ActorDestroyed));
}

void UPalmPropBlastWatch::Deinitialize()
{
    if (DestroyedHandle.IsValid())
    {
        if (const UWorld* World = GetWorld()) World->RemoveOnActorDestroyedHandler(DestroyedHandle);
        DestroyedHandle.Reset();
    }
    OnBlast.Clear();
    Super::Deinitialize();
}

void UPalmPropBlastWatch::Raise(FPalmPropBlastEvent Event)
{
    Event.Serial = ++Bursts;
    UE_LOG(LogTemp, Verbose, TEXT("PALM_BLAST n=%d at=%s radius=%.0f grenade=%d flight=%s"), Event.Serial,
        *Event.Where.ToCompactString(), Event.RadiusCm, Event.bGrenade ? 1 : 0, *Event.Flight.ToCompactString());
    OnBlast.Broadcast(Event);
}

void UPalmPropBlastWatch::ActorDestroyed(AActor* Actor)
{

    if (!OnBlast.IsBound()) return;
    const auto* Projectile = Cast<APalmArcadeProjectile>(Actor);
    const UWorld* World = GetWorld();
    if (!Projectile || !World || World->bIsTearingDown) return;
    FPalmPropBlastEvent Event;
    Event.Where = Projectile->GetActorLocation();
    if (Event.Where.ContainsNaN()) return;
    if (const auto* Flight = Projectile->FindComponentByClass<UProjectileMovementComponent>())
    {
        Event.bGrenade = Flight->bShouldBounce;
        Event.Flight = Flight->Velocity.GetSafeNormal();
    }
    Event.Instigator = Projectile->GetInstigator();
    Event.Projectile = Actor;
    Raise(MoveTemp(Event));
}
