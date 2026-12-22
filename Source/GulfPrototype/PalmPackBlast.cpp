#include "PalmPackBlast.h"
#include "PalmMap.h"
#include "PalmPackPaintTest.h"
#include "PalmAction.h"
#include "GulfCharacter.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace
{
void PalmHotelPackChanged(IConsoleVariable*)
{
    if (!GEngine) return;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
        if (UWorld* World = Context.World())
            if (UPalmPackStage* Stage = World->GetSubsystem<UPalmPackStage>()) Stage->Apply();
}

TAutoConsoleVariable<int32> CVarPalmHotelPack(TEXT("palm.HotelPack"), 1,
    TEXT("A building to blow up (the bought pack Sharur's Concrete City). 1 = one building of the pack stands in the park across ")
    TEXT("Ocean Drive and the game's rocket and grenade break its modules. 0 = nothing of it exists in the level."),
    FConsoleVariableDelegate::CreateStatic(&PalmHotelPackChanged), ECVF_Default);

const TCHAR* const PackLevel = TEXT("/Game/ConcreteCity/Levels/Assembly/MASS_House_00A");
const TCHAR* const PackBomb = TEXT("/Game/ConcreteCity/Blueprints/BP_FS_BombField_Grenade.BP_FS_BombField_Grenade_C");
const double PlaceX = 5000., PlaceY = 2757.;
const float PlaceYaw = -90.f;
const float KeepFromLocalX = -350.f;
const double HalfX = 1557., HalfY = 1837.;
const double Underside = 1076.;
const double BlastRadius = 620.;
const FName PackLooseEvent(TEXT("ReceiveGlobalEvent"));

struct FPackRow { const TCHAR* Tag; const TCHAR* Class; };
const FPackRow PackRows[] = {
    {TEXT("Solid00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_Fracture_00A.BP_GC_SM_Wall6x6_Fracture_00A_C")},
    {TEXT("Floor00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Floor6x6_Fracture_00A.BP_GC_SM_Floor6x6_Fracture_00A_C")},
    {TEXT("PillarShell00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_ConcretePillar6x6_Fracture_00A.BP_GC_SM_ConcretePillar6x6_Fracture_00A_C")},
    {TEXT("Shell00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_Shell_00A_Fracture.BP_GC_SM_Wall6x6_Shell_00A_Fracture_C")},
    {TEXT("Shell01"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_Shell_01A_Fracture.BP_GC_SM_Wall6x6_Shell_01A_Fracture_C")},
    {TEXT("Ground00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_Ground_Shell_00A_Fracture.BP_GC_SM_Wall6x6_Ground_Shell_00A_Fracture_C")},
    {TEXT("Entrance00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_Entrance_00A_Fracture.BP_GC_SM_Wall6x6_Entrance_00A_Fracture_C")},
    {TEXT("BrickPillar00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_ConcretePillar6x6_Bricks_Fracture_00A.BP_GC_SM_ConcretePillar6x6_Bricks_Fracture_00A_C")},
    {TEXT("BRPillar00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_BR_Pillar_00A_Fracture.BP_GC_SM_BR_Pillar_00A_Fracture_C")},
    {TEXT("WallBricks00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_Bricks_Fracture_00A.BP_GC_SM_Wall6x6_Bricks_Fracture_00A_C")},
    {TEXT("WindowGlass00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_Window_00A_Fracture.BP_GC_SM_Wall6x6_Window_00A_Fracture_C")},
    {TEXT("WindowCorner00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_WindowCorner_00A_Fracture.BP_GC_SM_Wall6x6_WindowCorner_00A_Fracture_C")},
    {TEXT("WindowBlocky00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Wall6x6_WindowBlocky_00A_Fracture.BP_GC_SM_Wall6x6_WindowBlocky_00A_Fracture_C")},
    {TEXT("Stairs00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Stairs_00A_Fracture.BP_GC_SM_Stairs_00A_Fracture_C")},
    {TEXT("FloorBare00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Floor_Bare_00A_Fracture.BP_GC_SM_Floor_Bare_00A_Fracture_C")},
    {TEXT("Debris00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Debris_00A.BP_GC_SM_Debris_00A_C")},
    {TEXT("BricksFracture00"), TEXT("/Game/ConcreteCity/Chaos/BP_GC_SM_Debris_00A.BP_GC_SM_Debris_00A_C")},
};

UWorld* WorldOf(const UObject* WorldContext)
{
    return GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
}
}

static FAutoConsoleCommandWithWorldAndArgs CmdPalmHotelPackBlast(TEXT("palm.HotelPack.Blast"),
    TEXT("palm.HotelPack.Blast <x> <y> <z> [radius=620]: breaks the modules of the placed pack building in the sphere, as the game's rocket does."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 3) return;
        const FVector Where(FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), FCString::Atod(*Args[2]));
        UPalmPackBlast::Blast(World, Where, Args.IsValidIndex(3) ? FCString::Atof(*Args[3]) : float(BlastRadius), true);
    }));

#include "PalmPackBlock.h"
UClass* PalmPackRowClass(FName Tag)
{
    const TCHAR* Path = Tag.IsNone() ? PackBomb : nullptr;
    for (const FPackRow& Row : PackRows)
        if (!Path && Tag == FName(Row.Tag)) Path = Row.Class;
    return Path && FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))) ? LoadClass<AActor>(nullptr, Path) : nullptr;
}

bool UPalmPackBlast::Enabled(const UObject* WorldContext)
{
    if (UPalmPackBlock::Standing(WorldContext)) return true;
    if (CVarPalmHotelPack.GetValueOnGameThread() == 0) return false;
    const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
    const UPalmPackStage* Stage = World ? World->GetSubsystem<UPalmPackStage>() : nullptr;
    return Stage && Stage->IsPlaced();
}

FString UPalmPackBlast::Blast(UObject* WorldContext, FVector Where, float Radius, bool bField)
{
    UWorld* World = WorldOf(WorldContext);
    UPalmPackStage* Stage = World ? World->GetSubsystem<UPalmPackStage>() : nullptr;
    if (UPalmPackBlock::Standing(World)) { const FString Block = UPalmPackBlock::Blast(World, Where, Radius, bField); if (!Stage || !Stage->IsPlaced()) return Block; }
    if (!Stage || !Stage->IsPlaced()) return TEXT("the building is not placed");
    return Stage->BlastHere(Where, Radius, bField);
}

FString UPalmPackBlast::Pieces(UObject* WorldContext, float MoveCm)
{
    UWorld* World = WorldOf(WorldContext);
    if (!World) return TEXT("no world");
    static TMap<TWeakObjectPtr<UGeometryCollectionComponent>, TArray<FVector>> First, Last;
    int32 Collections = 0, Broken = 0, Pieces = 0, Released = 0, Moving = 0, Fell = 0;
    double MinZ = 1.e9, MaxZ = -1.e9, Far = 0.;
    FBox2D FellBox(ForceInit);
    for (TObjectIterator<UGeometryCollectionComponent> It; It; ++It)
    {
        UGeometryCollectionComponent* Component = *It;
        if (!IsValid(Component) || Component->GetWorld() != World || !Component->IsRegistered()) continue;
        ++Collections;
        if (Component->IsRootBroken()) ++Broken;
        const TArray<FTransform3f>& Local = Component->GetComponentSpaceTransforms3f();
        const FTransform ToWorld = Component->GetComponentTransform();
        const int32 Root = Component->GetRootIndex();
        TArray<FVector> Now;
        Now.SetNum(Local.Num());
        for (int32 Index = 0; Index < Local.Num(); ++Index) Now[Index] = ToWorld.TransformPosition(FVector(Local[Index].GetLocation()));
        TArray<FVector>& Start = First.FindOrAdd(Component);
        if (Start.Num() != Now.Num()) Start = Now;
        TArray<FVector>& Before = Last.FindOrAdd(Component);
        for (int32 Index = 0; Index < Now.Num(); ++Index)
        {
            if (Index == Root) continue;
            ++Pieces;
            const double FromStart = FVector::Dist(Now[Index], Start[Index]);
            if (FromStart > 1.) ++Released;
            if (Before.Num() == Now.Num() && FVector::Dist(Now[Index], Before[Index]) > MoveCm) ++Moving;
            Far = FMath::Max(Far, FromStart);
            MinZ = FMath::Min(MinZ, Now[Index].Z);
            MaxZ = FMath::Max(MaxZ, Now[Index].Z);
            if (Now[Index].Z < -700.)
            {
                ++Fell;
                FellBox += FVector2D(Now[Index].X, Now[Index].Y);
            }
        }
        Before = Now;
    }
    if (Pieces == 0) { MinZ = 0.; MaxZ = 0.; }
    return FString::Printf(TEXT("collections=%d broken=%d pieces=%d released=%d moving=%d min_z=%.0f max_z=%.0f far=%.0f fell=%d fell_x0=%.0f fell_x1=%.0f fell_y0=%.0f fell_y1=%.0f"),
        Collections, Broken, Pieces, Released, Moving, MinZ, MaxZ, Far, Fell, Fell ? FellBox.Min.X : 0., Fell ? FellBox.Max.X : 0., Fell ? FellBox.Min.Y : 0., Fell ? FellBox.Max.Y : 0.);
}

bool UPalmPackStage::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPalmPackStage::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    int32 Switch = 0;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelPack="), Switch)) CVarPalmHotelPack->Set(Switch != 0 ? 1 : 0, ECVF_SetByCommandline);
    bBegun = true;
    Apply();
}

void UPalmPackStage::Apply()
{
    if (!bBegun) return;
    const bool bWant = CVarPalmHotelPack.GetValueOnGameThread() != 0;
    if (bWant && !bPlaced) PlaceBuilding();
    else if (!bWant && bPlaced) RemoveBuilding(TEXT("variable"));
}

void UPalmPackStage::PlaceBuilding()
{
    UWorld* World = GetWorld();
    if (!World) return;
    if (!PalmMap::Of(World).bParkRuin)
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELPACK state=off reason=other_map map=%s"), *World->GetMapName());
        return;
    }
    FString Level = PackLevel;
    FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelPackLevel="), Level, false);
    if (!FPackageName::DoesPackageExist(Level))
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELPACK state=off reason=no_content level=%s"), *Level);
        return;
    }

    double X = PlaceX, Y = PlaceY;
    Yaw = PlaceYaw;
    KeepMinX = KeepFromLocalX;

    Life = 6.f;
    FString At;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelPackAt="), At, false))
    {
        TArray<FString> Parts;
        At.ParseIntoArray(Parts, TEXT(","));
        if (Parts.Num() >= 2) { X = FCString::Atod(*Parts[0]); Y = FCString::Atod(*Parts[1]); }
        if (Parts.Num() >= 3) Yaw = FCString::Atof(*Parts[2]);
    }
    FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelPackKeep="), KeepMinX);
    FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelPackLife="), Life);
    int32 LooseSwitch = 0;
    bLoosen = FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelPackLoose="), LooseSwitch) && LooseSwitch != 0;

    const FTransform Flat(FRotator(0., Yaw, 0.), FVector(X, Y, 0.));
    auto GroundAt = [World, &Flat](double LocalX, double LocalY, double& OutZ)
    {
        const FVector P = Flat.TransformPosition(FVector(LocalX, LocalY, 0.));
        FHitResult Hit;
        if (!World->LineTraceSingleByObjectType(Hit, FVector(P.X, P.Y, 3000.), FVector(P.X, P.Y, -500.),
                FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(PalmHotelPackGround), true)))
            return false;
        OutZ = Hit.ImpactPoint.Z;
        return true;
    };

    const double Tile = 300.;
    const double SlabX0 = KeepMinX - 1200., SlabX1 = HalfX + 600., SlabY = HalfY + 1200.;
    const int32 CountX = FMath::CeilToInt32((SlabX1 - SlabX0) / Tile), CountY = FMath::CeilToInt32(2. * SlabY / Tile);

    TArray<double>& Heights = GroundHeights;
    double& FootMin = GroundFootMin;
    double& FootMax = GroundFootMax;
    double& SlabMin = GroundSlabMin;
    int32& Samples = GroundSamples;
    const bool bRead = Heights.Num() != (CountX + 1) * (CountY + 1);
    if (bRead)
    {
        Heights.Init(1.e9, (CountX + 1) * (CountY + 1));
        FootMin = 1.e9;
        FootMax = -1.e9;
        SlabMin = 1.e9;
        Samples = 0;
    }
    for (int32 Ix = 0; bRead && Ix <= CountX; ++Ix)
        for (int32 Iy = 0; Iy <= CountY; ++Iy)
        {
            const double Lx = SlabX0 + Ix * Tile, Ly = -SlabY + Iy * Tile;
            double Z = 0.;
            if (!GroundAt(Lx, Ly, Z)) continue;
            ++Samples;
            Heights[Ix * (CountY + 1) + Iy] = Z;
            SlabMin = FMath::Min(SlabMin, Z);
            if (Lx >= KeepMinX && Lx <= HalfX && FMath::Abs(Ly) <= HalfY)
            {
                FootMin = FMath::Min(FootMin, Z);
                FootMax = FMath::Max(FootMax, Z);
            }
        }
    if (FootMin > 1.e8) { FootMin = 15.; FootMax = 15.; }
    if (SlabMin > 1.e8) SlabMin = FootMin;
    Origin = FVector(X, Y, FootMin + Underside - 3.);

    bool bOk = false;
    Streaming = ULevelStreamingDynamic::LoadLevelInstance(World, Level, Origin, FRotator(0., Yaw, 0.), bOk);
    if (!bOk || !Streaming)
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELPACK state=off reason=level_not_loaded level=%s"), *Level);
        Streaming = nullptr;
        return;
    }
    Streaming->OnLevelShown.AddDynamic(this, &UPalmPackStage::HandleLevelShown);

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    int32 Tiles = 0;
    double TopMin = 1.e9, TopMax = -1.e9;
    Slab = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator(0., Yaw, 0.), FVector(X, Y, SlabMin - 202.)), Params);
    if (Slab)
        for (int32 Ix = 0; Ix < CountX; ++Ix)
            for (int32 Iy = 0; Iy < CountY; ++Iy)
            {
                double Low = 1.e9;
                for (int32 Corner = 0; Corner < 4; ++Corner)
                    Low = FMath::Min(Low, Heights[(Ix + (Corner & 1)) * (CountY + 1) + Iy + (Corner >> 1)]);
                if (Low > 1.e8) Low = SlabMin;
                const double Top = FMath::Min(Low, SlabMin + 60.) - 2.;
                FVector Centre = Flat.TransformPosition(FVector(SlabX0 + (Ix + .5) * Tile, -SlabY + (Iy + .5) * Tile, 0.));
                Centre.Z = Top - 200.;
                UBoxComponent* Box = NewObject<UBoxComponent>(Slab);
                Box->SetMobility(EComponentMobility::Static);
                Box->SetBoxExtent(FVector(Tile * .5, Tile * .5, 200.));
                Box->SetCollisionObjectType(ECC_WorldStatic);
                Box->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
                Box->SetCollisionResponseToAllChannels(ECR_Block);
                Box->SetGenerateOverlapEvents(false);
                Box->SetCanEverAffectNavigation(false);
                if (Tiles == 0) Slab->SetRootComponent(Box);
                Box->SetWorldLocationAndRotation(Centre, FRotator(0., Yaw, 0.));
                Box->RegisterComponent();
                ++Tiles;
                TopMin = FMath::Min(TopMin, Top);
                TopMax = FMath::Max(TopMax, Top);
            }
    bPlaced = true;
    bShown = false;
    Kept = Cut = Blasts = 0;
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELPACK state=on level=%s at=(%.0f,%.0f,%.1f) yaw=%.0f keep_from=%.0f ground_samples=%d ground_min=%.1f ground_max=%.1f slab_tiles=%d slab_top_min=%.1f slab_top_max=%.1f life=%.0f"),
        *Level, Origin.X, Origin.Y, Origin.Z, Yaw, KeepMinX, Samples, FootMin, FootMax, Tiles, TopMin, TopMax, Life);
}

void UPalmPackStage::HandleLevelShown()
{
    ULevel* Loaded = Streaming ? Streaming->GetLoadedLevel() : nullptr;
    if (!Loaded || bShown) return;
    bShown = true;

    const FTransform ToWorld(FRotator(0., Yaw, 0.), Origin);
    const TArray<TObjectPtr<AActor>> Actors = Loaded->Actors;
    Kept = Cut = 0;
    for (AActor* Actor : Actors)
    {
        if (!IsValid(Actor) || !Actor->FindComponentByClass<UStaticMeshComponent>()) continue;
        if (ToWorld.InverseTransformPosition(Actor->GetActorLocation()).X < KeepMinX) { Actor->Destroy(); ++Cut; }
        else ++Kept;
    }

    const double LoadStart = FPlatformTime::Seconds();
    TSet<FName> Standing;
    for (const AActor* Actor : Loaded->Actors)
        if (IsValid(Actor))
            if (const UStaticMeshComponent* Mesh = Actor->FindComponentByClass<UStaticMeshComponent>())
                for (const FName& Tag : Mesh->ComponentTags) Standing.Add(Tag);
    Rows.Reset();
    int32 Missing = 0;
    for (const FPackRow& Row : PackRows)
    {
        if (!Standing.Contains(FName(Row.Tag))) continue;
        UClass* Class = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Row.Class))) ? LoadClass<AActor>(nullptr, Row.Class) : nullptr;
        if (Class) Rows.Add(FName(Row.Tag), Class);
        else ++Missing;
    }
    Bomb = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(PackBomb))) ? LoadClass<AActor>(nullptr, PackBomb) : nullptr;
    const double LoadSeconds = FPlatformTime::Seconds() - LoadStart;
    int32 Modules = 0;
    const int32 All = CountPackActors(&Modules);
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELPACK shown kept=%d cut=%d modules=%d pack_actors=%d rows=%d rows_missing=%d bomb=%d preload_s=%.2f"),
        Kept, Cut, Modules, All, Rows.Num(), Missing, Bomb ? 1 : 0, LoadSeconds);
}

int32 UPalmPackStage::CountPackActors(int32* Modules) const
{
    int32 Count = 0, Tagged = 0;
    if (const ULevel* Loaded = Streaming ? Streaming->GetLoadedLevel() : nullptr)
        for (const AActor* Actor : Loaded->Actors)
        {
            if (!IsValid(Actor)) continue;
            ++Count;
            if (const UStaticMeshComponent* Mesh = Actor->FindComponentByClass<UStaticMeshComponent>())
                for (const FName& Tag : Mesh->ComponentTags)
                    if (Rows.Contains(Tag)) { ++Tagged; break; }
        }
    for (const TWeakObjectPtr<AActor>& Weak : Fractured)
        if (Weak.IsValid()) ++Count;
    if (Slab) ++Count;
    if (Modules) *Modules = Tagged;
    return Count;
}

void UPalmPackStage::RemoveBuilding(const TCHAR* Reason)
{
    int32 Removed = 0;
    for (const TWeakObjectPtr<AActor>& Weak : Fractured)
        if (AActor* Actor = Weak.Get()) { Actor->Destroy(); ++Removed; }
    Fractured.Reset();
    if (Slab) { Slab->Destroy(); Slab = nullptr; }
    if (Streaming)
    {
        Streaming->OnLevelShown.RemoveDynamic(this, &UPalmPackStage::HandleLevelShown);
        Streaming->SetIsRequestingUnloadAndRemoval(true);
        Streaming = nullptr;
    }
    Rows.Reset();
    Bomb = nullptr;
    bPlaced = bShown = false;
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELPACK state=off reason=%s removed_fractured=%d"), Reason, Removed);
}

FString UPalmPackStage::BlastHere(FVector Where, float Radius, bool bField)
{
    UWorld* World = GetWorld();
    const ULevel* Loaded = Streaming ? Streaming->GetLoadedLevel() : nullptr;
    if (!World || !Loaded) return TEXT("the building is not loaded yet");
    TArray<FOverlapResult> Overlaps;
    World->OverlapMultiByObjectType(Overlaps, Where, FQuat::Identity,
        FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(Radius),
        FCollisionQueryParams(SCENE_QUERY_STAT(PalmPackBlast), false));

    struct FHit { UPrimitiveComponent* Component; UClass* Class; FTransform At; };
    TArray<FHit> Hits;
    TSet<UPrimitiveComponent*> Seen;
    TSet<AActor*> Loose;
    for (const FOverlapResult& Overlap : Overlaps)
    {
        UPrimitiveComponent* Component = Overlap.GetComponent();
        if (!Component || Seen.Contains(Component)) continue;
        Seen.Add(Component);
        const AActor* Owner = Component->GetOwner();
        if (!Owner || Owner->GetLevel() != Loaded) continue;
        UClass* Class = nullptr;
        for (const FName& Tag : Component->ComponentTags)
            if (const TObjectPtr<UClass>* Found = Rows.Find(Tag)) { Class = *Found; break; }
        if (!Class)
            for (const FName& Tag : Owner->Tags)
                if (const TObjectPtr<UClass>* Found = Rows.Find(Tag)) { Class = *Found; break; }
        if (!Class)
        {
            if (bLoosen && Owner->FindFunction(PackLooseEvent)) Loose.Add(const_cast<AActor*>(Owner));
            continue;
        }
        Hits.Add({Component, Class, Component->GetComponentTransform()});
    }
    int32 Swapped = 0;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for (const FHit& Hit : Hits)
    {
        if (!IsValid(Hit.Component)) continue;
        AActor* Spawned = World->SpawnActor(Hit.Class, &Hit.At, Params);
        if (!Spawned) continue;
        UPalmPackPaint::DressLike(Spawned, Hit.Component);
        ++Swapped;
        if (Life > 0.f) Spawned->SetLifeSpan(Life);
        Fractured.Add(Spawned);
        AActor* Owner = Hit.Component->GetOwner();
        if (Owner && Owner->GetRootComponent() == Hit.Component) Owner->Destroy();
        else Hit.Component->DestroyComponent();
    }

    int32 Loosened = 0;
    if (bLoosen)
        for (AActor* Actor : Loose)
        {
            if (!IsValid(Actor)) continue;
            bool bAny = false;
            TInlineComponentArray<UStaticMeshComponent*> Pieces(Actor);
            for (UStaticMeshComponent* Piece : Pieces)
            {
                Piece->SetSimulatePhysics(true);
                bAny |= Piece->IsSimulatingPhysics();
            }
            if (!bAny) continue;
            Actor->SetLifeSpan(Life > 0.f ? Life : 16.f);
            ++Loosened;
        }
    bool bSpawnedField = false;

    if (bField && Bomb && (Swapped > 0 || Loosened > 0))
    {
        const FTransform At(Where);
        if (AActor* Field = World->SpawnActor(Bomb, &At, Params))
        {
            Field->SetLifeSpan(2.f);
            bSpawnedField = true;
        }
    }
    Fractured.RemoveAll([](const TWeakObjectPtr<AActor>& Weak) { return !Weak.IsValid(); });
    ++Blasts;
    const FString Result = FString::Printf(TEXT("rows=%d found=%d tagged=%d swapped=%d loosened=%d field=%d"), Rows.Num(), Seen.Num(), Hits.Num(), Swapped,
        Loosened, bSpawnedField ? 1 : 0);
    UE_LOG(LogTemp, Display, TEXT("PALM_PACK_BLAST at=(%.0f,%.0f,%.0f) radius=%.0f %s"), Where.X, Where.Y, Where.Z, Radius, *Result);
    return Result;
}

FString UPalmPackStage::Status(UObject* WorldContext)
{
    const UWorld* World = WorldOf(WorldContext);
    const UPalmPackStage* Stage = World ? World->GetSubsystem<UPalmPackStage>() : nullptr;
    if (!Stage) return TEXT("no stage");
    int32 Modules = 0, Alive = 0;
    const int32 All = Stage->CountPackActors(&Modules);
    for (const TWeakObjectPtr<AActor>& Weak : Stage->Fractured)
        if (Weak.IsValid()) ++Alive;
    return FString::Printf(TEXT("variable=%d placed=%d shown=%d kept=%d cut=%d modules=%d pack_actors=%d fractured=%d blasts=%d at=(%.0f,%.0f,%.1f) yaw=%.0f keep_from=%.0f"),
        CVarPalmHotelPack.GetValueOnGameThread(), Stage->bPlaced ? 1 : 0, Stage->bShown ? 1 : 0, Stage->Kept, Stage->Cut, Modules, All, Alive,
        Stage->Blasts, Stage->Origin.X, Stage->Origin.Y, Stage->Origin.Z, Stage->Yaw, Stage->KeepMinX);
}

bool UPalmPackStage::Rocket(UObject* WorldContext, FVector From, FVector Direction, bool bLob)
{
    UWorld* World = WorldOf(WorldContext);
    AGulfCharacter* Hero = World ? Cast<AGulfCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)) : nullptr;
    if (!Hero || Direction.IsNearlyZero()) return false;
    APalmArcadeProjectile::Launch(Hero, From, Direction.GetSafeNormal(), bLob);
    return true;
}

int32 UPalmPackStage::Compiling()
{
#if WITH_EDITOR
    return FAssetCompilingManager::Get().GetNumRemainingAssets();
#else
    return 0;
#endif
}
