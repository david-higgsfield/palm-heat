#include "PalmMapBeachPockets.h"

#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "PalmMap.h"
#include "PalmMapBeachPalms.h"
#include "PalmWorldDamage.h"

namespace
{
TAutoConsoleVariable<int32> CVarPkOn(TEXT("palm.Map.Pockets"), -1,
    TEXT("A road vehicle's box that begins a step inside a static shape is first moved out flat along the overlap's own normal (PalmMapBeachPockets.h). -1 = the map record's own (on where the record has bPockets), 0 = off on this map (build 50a's lines), 1 = on where the record has it."));
TAutoConsoleVariable<float> CVarPkStep(TEXT("palm.Map.Pockets.StepCm"), 4.f,
    TEXT("The most a box is moved out of a static shape in one frame of 1/30 s, in cm (a shorter frame moves by its share)."));
TAutoConsoleVariable<int32> CVarPkPace(TEXT("palm.Map.Pockets.Pace"), 1,
    TEXT("1 = a step that began inside a static shape and was refused again leaves the road model the pace really driven; 0 = the pace is left as the wall rule leaves it."));
TAutoConsoleVariable<int32> CVarPkDown(TEXT("palm.Map.Pockets.LetDown"), 1,
    TEXT("1 = a box that a static thing that is no ground holds up for 6 frames is moved flat away from it until it comes down; 0 = it hangs as in build 50a."));
TAutoConsoleVariable<int32> CVarPkTrace(TEXT("palm.Map.Pockets.Trace"), 0,
    TEXT("1 = a line PALM_PK out / down for every step this rule acts in; 0 = at most one line a second."));

const float PkPullBackCm = .125f;
const float PkGroundZ = .55f;
const float PkOverFloorCm = 3.f;
const int32 PkHeldFrames = 6;

struct FPkState
{
    TWeakObjectPtr<const UWorld> World;
    int32 Inside = 0, Moved = 0, Far = 0, Second = 0, Stayed = 0, Pace = 0, Down = 0;
    double Cm = 0., OutLine = -10., DownLine = -10.;
} GPk;

float PkMost(float Dt)
{
    return FMath::Max(0.f, CVarPkStep.GetValueOnGameThread()) * FMath::Clamp(Dt * 30.f, 0.f, 1.f);
}

bool PkStatic(const FHitResult& Hit)
{
    const UPrimitiveComponent* Thing = Hit.GetComponent();
    const AActor* Owner = Hit.GetActor();
    if (!Thing || !Owner || Owner->IsA<APawn>() || Thing->IsSimulatingPhysics()) return false;
    return !FPalmWorldDamage::IsLooseProp(Hit);
}

bool PkWay(const AActor& Car, const FHitResult& Hit, const FVector& Normal, FVector& Way, float& Share)
{
    const UPrimitiveComponent* Thing = Hit.GetComponent();
    const bool bTrunk = Thing && Thing->IsA<UPalmTrunkShape>();
    if (Normal.Z > PkGroundZ && !bTrunk) return false;
    Share = float(Normal.Size2D());
    if (Share >= .2f) Way = Normal.GetSafeNormal2D();
    else if (Thing)
    {
        Way = (Car.GetActorLocation() - Thing->Bounds.Origin).GetSafeNormal2D();
        Share = 1.f;
    }
    else return false;
    return !Way.IsNearlyZero();
}

bool PkFarSide(AActor& Car, const UBoxComponent& Hull, const UPrimitiveComponent* Thing, const FVector& Way, float Move)
{
    const FVector Mid = Hull.GetComponentLocation();
    FVector Closest;
    if (Thing && Thing->GetClosestPointOnCollision(Mid, Closest) == 0.f) return true;
    const UWorld* World = Car.GetWorld();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PalmPocketFarSide), false, &Car);
    return World && World->LineTraceTestByChannel(Mid, Mid + Way * (Move + 2.f), ECC_Pawn, Query);
}

FString PkName(const FHitResult& Hit)
{
    return FString::Printf(TEXT("%s.%s"), *GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()));
}

FString PkStatus()
{
    return FString::Printf(TEXT("switch=%d step_cm=%.1f pace=%d let_down=%d steps_begun_inside=%d moved_out=%d moved_cm=%.1f far_side_refused=%d second_shape=%d held=%d pace_made_real=%d let_down_steps=%d"),
        CVarPkOn.GetValueOnGameThread(), CVarPkStep.GetValueOnGameThread(), CVarPkPace.GetValueOnGameThread(), CVarPkDown.GetValueOnGameThread(),
        GPk.Inside, GPk.Moved, GPk.Cm, GPk.Far, GPk.Second, GPk.Stayed, GPk.Pace, GPk.Down);
}

FAutoConsoleCommandWithWorld CmdPkStatus(TEXT("palm.Map.Pockets.Status"), TEXT("Writes one line PALM_PK status ... (the static pockets' rule: what it did in this session)."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (FPalmBeachPockets::Record(World)) UE_LOG(LogTemp, Display, TEXT("PALM_PK status %s"), *PkStatus());
    }));
}

bool FPalmBeachPockets::Record(const UWorld* World)
{
    return World && PalmMap::Of(World).bPockets;
}

bool FPalmBeachPockets::On(const UWorld* World)
{
    if (!Record(World)) return false;
    if (GPk.World.Get() != World)
    {
        GPk = FPkState();
        GPk.World = World;
        UE_LOG(LogTemp, Display, TEXT("PALM_PK start map=%s switch=%d step_cm=%.1f pace=%d let_down=%d (a road vehicle's box that begins a step inside a static shape is first moved out flat along the overlap's own normal, swept, never to the far side; the pace is the pace really driven)"),
            *World->GetMapName(), CVarPkOn.GetValueOnGameThread(), CVarPkStep.GetValueOnGameThread(), CVarPkPace.GetValueOnGameThread(), CVarPkDown.GetValueOnGameThread());
    }
    return CVarPkOn.GetValueOnGameThread() != 0;
}

bool FPalmBeachPockets::MoveOut(AActor& Car, UBoxComponent* Hull, const FHitResult& Hit, float Dt, bool bDriven, FVector& Out)
{
    Out = FVector::ZeroVector;
    FVector Way;
    float Share = 1.f;
    if (!Hull || !Hit.bStartPenetrating || !PkStatic(Hit) || !PkWay(Car, Hit, Hit.Normal, Way, Share)) return false;
    ++GPk.Inside;

    const float Most = PkMost(Dt);
    const float Depth = Hit.PenetrationDepth > 0.f ? Hit.PenetrationDepth : PkPullBackCm;
    const float Move = FMath::Min((Depth + PkPullBackCm) / FMath::Max(Share, .2f), Most);
    const FVector From = Car.GetActorLocation();
    bool bFar = false, bSecond = false;
    if (Move > 0.f)
    {
        bFar = PkFarSide(Car, *Hull, Hit.GetComponent(), Way, Move);
        if (!bFar)
        {

            FHitResult Held(1.f);
            Car.AddActorWorldOffset(Way * Move, true, &Held);
            if ((Car.GetActorLocation() - From).SizeSquared2D() < FMath::Square(.01) && Held.bBlockingHit && Held.bStartPenetrating)
            {

                FVector Way2;
                float Share2 = 1.f;
                if (PkStatic(Held) && PkWay(Car, Held, Held.Normal, Way2, Share2) && !Way2.Equals(Way, .01) && !PkFarSide(Car, *Hull, Held.GetComponent(), Way2, Move))
                {
                    const float Depth2 = Held.PenetrationDepth > 0.f ? Held.PenetrationDepth : PkPullBackCm;
                    const FVector Both = (Way * Move + Way2 * FMath::Min((Depth2 + PkPullBackCm) / FMath::Max(Share2, .2f), Most)).GetClampedToMaxSize(Most);
                    if (!Both.IsNearlyZero(.01))
                    {
                        bSecond = true;
                        Car.AddActorWorldOffset(Both, true);
                    }
                }
            }
        }
    }
    Out = Car.GetActorLocation() - From;
    const float Went = float(Out.Size2D());
    if (bFar) ++GPk.Far;
    if (bSecond) ++GPk.Second;
    if (Went > .01f) { ++GPk.Moved; GPk.Cm += Went; } else { ++GPk.Stayed; Out = FVector::ZeroVector; }
    const UWorld* World = Car.GetWorld();
    const double Now = World ? World->GetTimeSeconds() : 0.;
    if (CVarPkTrace.GetValueOnGameThread() != 0 || Now - GPk.OutLine >= 1.)
    {
        GPk.OutLine = Now;
        const FVector At = Car.GetActorLocation();
        UE_LOG(LogTemp, Display, TEXT("PALM_PK out car=%s on=%s n=(%.2f,%.2f,%.2f) depth_cm=%.1f way=(%.2f,%.2f) asked_cm=%.1f moved_cm=%.2f far_side=%d second=%d at=(%.0f,%.0f,%.1f) driver=%d n_so_far=%d frame=%llu"),
            *Car.GetName(), *PkName(Hit), Hit.Normal.X, Hit.Normal.Y, Hit.Normal.Z, Hit.PenetrationDepth, Way.X, Way.Y, Move, Went, bFar ? 1 : 0, bSecond ? 1 : 0,
            At.X, At.Y, At.Z, bDriven ? 1 : 0, GPk.Inside, (unsigned long long)GFrameCounter);
    }
    return true;
}

void FPalmBeachPockets::End(AActor& Car, UBoxComponent* Hull, const FHitResult& Hit, const FVector& From, const FVector& Out, float Dt, bool bInside,
    bool bWantsDown, float OverFloorCm, bool bDriven, FVector& Velocity, uint8& Held)
{
    const FVector Now = Car.GetActorLocation();

    if (bInside && Hit.bBlockingHit && Hit.bStartPenetrating && Dt > 1.e-4f && CVarPkPace.GetValueOnGameThread() != 0)
    {
        const FVector Real = (Now - From - Out) / Dt;
        if (Velocity.SizeSquared2D() > Real.SizeSquared2D() + 1.)
        {
            Velocity.X = Real.X;
            Velocity.Y = Real.Y;
            ++GPk.Pace;
        }
    }

    const bool bHeldNow = !bInside && Hull && Hit.bBlockingHit && !Hit.bStartPenetrating && bWantsDown && OverFloorCm > PkOverFloorCm
        && From.Z - Now.Z < .2 && Hit.ImpactNormal.Z <= PkGroundZ && CVarPkDown.GetValueOnGameThread() != 0 && PkStatic(Hit);
    Held = bHeldNow ? uint8(FMath::Min(int32(Held) + 1, 250)) : uint8(0);
    if (Held < PkHeldFrames) return;
    FVector Way;
    float Share = 1.f;
    const float Most = PkMost(Dt);
    if (Most <= 0.f || !PkWay(Car, Hit, Hit.ImpactNormal, Way, Share) || PkFarSide(Car, *Hull, nullptr, Way, Most)) return;
    Car.AddActorWorldOffset(Way * Most, true);
    const float Went = float((Car.GetActorLocation() - Now).Size2D());
    ++GPk.Down;
    const UWorld* World = Car.GetWorld();
    const double Time = World ? World->GetTimeSeconds() : 0.;
    if (CVarPkTrace.GetValueOnGameThread() != 0 || Time - GPk.DownLine >= 1.)
    {
        GPk.DownLine = Time;
        UE_LOG(LogTemp, Display, TEXT("PALM_PK down car=%s on=%s n=(%.2f,%.2f,%.2f) way=(%.2f,%.2f) moved_cm=%.2f over_floor_cm=%.1f held_frames=%d at=(%.0f,%.0f,%.1f) driver=%d n_so_far=%d frame=%llu"),
            *Car.GetName(), *PkName(Hit), Hit.ImpactNormal.X, Hit.ImpactNormal.Y, Hit.ImpactNormal.Z, Way.X, Way.Y, Went, OverFloorCm, int32(Held),
            Now.X, Now.Y, Now.Z, bDriven ? 1 : 0, GPk.Down, (unsigned long long)GFrameCounter);
    }
}
