#include "CoreMinimal.h"
#include "PalmMap.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "PalmVehicle.h"

#include "ph/Contracts.h"
#include "ph/Core.h"
#include "ph/GameRules.h"
#include "ph/Heat.h"
#include "ph/MiamiMap.h"
#include "ph/Peds.h"
#include "ph/Pickups.h"
#include "ph/TrafficDriver.h"
#include "ph/TrafficGraph.h"
#include "ph/TrafficJunctions.h"
#include "ph/VehicleModels.h"
#include "ph/VehicleSim.h"
#include "ph/VehicleSpecs.h"
#include "ph/Weapons.h"
#include "PHConv.h"
#include "PHPedMap.h"
#include "PalmPortSelfTestBody.h"

namespace
{

const FVector2D OurHeroCar(3100., -430.), OurHelipad(22100., -3000.);

struct FPalmPortNearest { FString Name = TEXT("none"); double Distance = -1.; };

FPalmPortNearest NearestOfKind(UWorld& World, EPalmVehicleKind Kind, const FVector& Point)
{
    FPalmPortNearest Best;
    for (TActorIterator<APalmVehicle> It(&World); It; ++It)
    {
        if (It->GetVehicleKind() != Kind) continue;
        const double D = FVector::Dist2D(It->GetActorLocation(), Point);
        if (Best.Distance < 0. || D < Best.Distance) { Best.Distance = D; Best.Name = It->GetDisplayName(); }
    }
    return Best;
}

void PalmPortBaseLine(UWorld& World)
{
    const FVector HeroCar = PH::ToUE(ph::kHeroCarStart), Helipad = PH::ToUE(ph::map::Helipad);
    const FPalmPortNearest Car = NearestOfKind(World, EPalmVehicleKind::Car, HeroCar);
    const FPalmPortNearest Heli = NearestOfKind(World, EPalmVehicleKind::Helicopter, Helipad);
    PHPedMap::FZone Zones[PHPedMap::kMaxZones];
    const int32 PedZones = PHPedMap::BuildZones(Zones);
    int32 Vehicles = 0;
    for (TActorIterator<APalmVehicle> It(&World); It; ++It) ++Vehicles;
    UE_LOG(LogTemp, Display, TEXT("PALM_PORT base hero_car_ref=(%.1f,%.1f) spawn_diff=%.1fcm actor=\"%s\" actor_diff=%.1fcm ")
        TEXT("helipad_ref=(%.1f,%.1f) spawn_diff=%.1fcm actor=\"%s\" actor_diff=%.1fcm lanes=%d junctions=%d parkslots=%d lots=%d ")
        TEXT("ped_zones=%d vehicles=%d layout=Public/ph unity_build=off"),
        HeroCar.X, HeroCar.Y, FVector2D::Distance(FVector2D(HeroCar.X, HeroCar.Y), OurHeroCar), *Car.Name, Car.Distance,
        Helipad.X, Helipad.Y, FVector2D::Distance(FVector2D(Helipad.X, Helipad.Y), OurHelipad), *Heli.Name, Heli.Distance,
        int32(ph::map::Lanes().size()), int32(ph::map::Junctions.size()), int32(ph::map::ParkSlots.count), int32(ph::map::LotCount),
        PedZones, Vehicles);
}

struct FPalmPortBaseHook
{
    FPalmPortBaseHook()
    {
        FWorldDelegates::OnWorldInitializedActors.AddStatic(&FPalmPortBaseHook::ActorsReady);
    }
    static void ActorsReady(const FActorsInitializedParams& Params)
    {
        UWorld* World = Params.World;
        if (!World || !World->IsGameWorld() || !PalmMap::Of(World).bPort) return;

        TWeakObjectPtr<UWorld> Weak(World);
        World->OnWorldBeginPlay.AddLambda([Weak]() { if (UWorld* W = Weak.Get()) PalmPortBaseLine(*W); });
    }
};
FPalmPortBaseHook GPalmPortBaseHook;

FAutoConsoleCommand GPalmPortSelfTest(TEXT("palm.Port.SelfTest"),
    TEXT("Port base: runs the self test of the rule headers under Public/ph once (compile-time facts hold if this module was built) and logs its sum."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        const float Sum = PHCoreSelfTest::Touch();
        UE_LOG(LogTemp, Display, TEXT("PALM_PORT selftest sum=%.6f finite=%d lanes=%d junctions=%d parkslots=%d"), Sum, FMath::IsFinite(Sum) ? 1 : 0,
            int32(ph::map::Lanes().size()), int32(ph::map::Junctions.size()), int32(ph::map::ParkSlots.count));
    }));
}
