#include "GulfGameMode.h"
#include "GulfCharacter.h"
#include "GulfHUD.h"
#include "PalmController.h"
#include "PalmMap.h"
#include "PalmPopulation.h"
#include "PalmVehicle.h"
#include "PalmAction.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"

AGulfGameMode::AGulfGameMode()
{
    DefaultPawnClass=AGulfCharacter::StaticClass();
    PlayerControllerClass=APalmController::StaticClass();
    HUDClass=AGulfHUD::StaticClass();
}
void AGulfGameMode::StartPlay()
{
    Super::StartPlay();

    const FPalmMapRecord& Map=PalmMap::Of(GetWorld());
    if(Map.bFleet) APalmVehicle::SpawnFleet(GetWorld());
    if(Map.bPeople) APalmPopulation::SpawnPopulation(GetWorld());
    if(Map.bFleet || Map.bPeople) UE_LOG(LogTemp,Display,TEXT("PALM_HEAT_ACTIVE map=%s"),*GetWorld()->GetMapName());
}
void AGulfGameMode::RestartPlayer(AController* NewPlayer)
{

    const FPalmMapRecord& Map=PalmMap::Of(GetWorld());
    if(!Map.bOwnStart || !NewPlayer || NewPlayer->IsPendingKillPending()){ Super::RestartPlayer(NewPlayer); return; }

    float Half=92.f;
    if(const ACharacter* Shape=DefaultPawnClass?Cast<ACharacter>(DefaultPawnClass->GetDefaultObject()):nullptr)
        if(Shape->GetCapsuleComponent()) Half=Shape->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Feet=PalmAction::Floor(GetWorld(),Map.Start,0.f);
    RestartPlayerAtTransform(NewPlayer,FTransform(FRotator(0.f,Map.StartYaw,0.f),Feet+FVector(0.,0.,Half+2.)));
    const APawn* Made=NewPlayer->GetPawn();
    UE_LOG(LogTemp,Display,TEXT("PALM_MAP start place=(%.0f,%.0f,%.0f) yaw=%.0f floor_z=%.1f pawn=%d pawn_at=(%.0f,%.0f,%.0f)"),
        Map.Start.X,Map.Start.Y,Map.Start.Z,Map.StartYaw,Feet.Z,Made?1:0,Made?Made->GetActorLocation().X:0.,Made?Made->GetActorLocation().Y:0.,Made?Made->GetActorLocation().Z:0.);
}
