#include "PalmPackBlock.h"
#include "PalmMap.h"

#include "PalmMapBeachLot.h"

#include "PalmHotel.h"
#include "PalmHotelLobby.h"
#include "PalmHotelNew.h"
#include "PalmImpactFeedback.h"
#include "PalmPackPaintTest.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "Field/FieldSystemObjects.h"
#include "GameFramework/Actor.h"
#include "GeometryCollection/GeometryCollection.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "GeometryCollection/GeometryCollectionEngineTypes.h"
#include "GeometryCollection/GeometryCollectionSimulationTypes.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameters.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "PhysicsEngine/PhysicsSettings.h"
#include "UObject/Package.h"

extern UClass* PalmPackRowClass(FName Tag);

namespace
{
void PalmHotelBlockChanged(IConsoleVariable*)
{
    if (!GEngine) return;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
        if (UWorld* World = Context.World())
            if (UPalmPackBlock* Stage = World->GetSubsystem<UPalmPackBlock>()) Stage->Apply();
}

TAutoConsoleVariable<int32> CVarPalmHotelBlock(TEXT("palm.HotelBlock"), 0,
    TEXT("The whole building: a painted block of intact modules of the bought pack, built from the table of Config/DefaultPalmHotelBlock.ini; ")
    TEXT("the game's rocket and grenade break its modules. 1 = THE SOLSTICE leaves its lot and the block stands there (it wins over palm.HotelPack 2). ")
    TEXT("0 = nothing of it exists (set back while playing: the block goes, the hotel returns at the next start)."),
    FConsoleVariableDelegate::CreateStatic(&PalmHotelBlockChanged), ECVF_Default);

const FName TransformGroup(TEXT("Transform"));
const FName RoleWall(TEXT("Wall")), RolePillar(TEXT("Pillar")), RoleFloor(TEXT("Floor")), RoleRoof(TEXT("Roof")), RoleGlow(TEXT("Glow"));
const FName RoleSkin(TEXT("Skin")), RoleBand(TEXT("Band")), RolePier(TEXT("Pier")), RoleGlowDark(TEXT("GlowDark")), RoleGlowBack(TEXT("GlowBack"));
const FName WindowTag(TEXT("WindowGlass00"));
const FName EntranceName(TEXT("Entrance"));
const FName NoBodyProfile(TEXT("NoCollision"));
const FName BlockTag(TEXT("PalmHotelBlock"));
const FName CarpetTag(TEXT("PalmHotelBlockCarpet"));

UWorld* BlockWorld(const UObject* WorldContext)
{
    return GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
}

UPalmPackBlock* StageOf(const UObject* WorldContext)
{
    UWorld* World = BlockWorld(WorldContext);
    return World ? World->GetSubsystem<UPalmPackBlock>() : nullptr;
}

TCHAR PatternAt(const TArray<FString>& Rows, int32 StoreyInVolume, int32 BayInFace)
{
    if (Rows.Num() == 0) return TEXT('.');
    const FString& Row = Rows[FMath::Min(StoreyInVolume, Rows.Num() - 1)];
    return Row.IsEmpty() ? TEXT('.') : Row[BayInFace % Row.Len()];
}

int32 PiecesOf(const UGeometryCollectionComponent* Part)
{
    return Part ? FMath::Max(0, Part->GetNumElements(TransformGroup) - 1) : 0;
}

void PiecePlaces(UGeometryCollectionComponent* Part, TArray<FVector>& Out, TArray<int32>* Bones = nullptr, TArray<float>* Sizes = nullptr)
{
    const TArray<FTransform3f>& Local = Part->GetComponentSpaceTransforms3f();
    const FTransform ToWorld = Part->GetComponentTransform();
    const UGeometryCollection* Rest = Part->GetRestCollection();
    const TSharedPtr<FGeometryCollection, ESPMode::ThreadSafe> Shapes = Rest ? Rest->GetGeometryCollection() : nullptr;
    if (Shapes.IsValid() && Shapes->BoundingBox.Num() > 0 && Shapes->BoundingBox.Num() == Shapes->TransformIndex.Num())
    {
        for (int32 Shape = 0; Shape < Shapes->TransformIndex.Num(); ++Shape)
        {
            const int32 Bone = Shapes->TransformIndex[Shape];
            if (!Local.IsValidIndex(Bone)) continue;
            Out.Add(ToWorld.TransformPosition(FVector(Local[Bone].TransformPosition(FVector3f(Shapes->BoundingBox[Shape].GetCenter())))));
            if (Bones) Bones->Add(Bone);
            if (Sizes) Sizes->Add(float(Shapes->BoundingBox[Shape].GetExtent().GetMax()));
        }
        return;
    }
    for (int32 Bone = 0; Bone < Local.Num(); ++Bone)
    {
        Out.Add(ToWorld.TransformPosition(FVector(Local[Bone].GetLocation())));
        if (Bones) Bones->Add(Bone);
        if (Sizes) Sizes->Add(60.f);
    }
}

bool PieceBox(UGeometryCollectionComponent* Part, int32 Bone, FBox& Out)
{
    const TArray<FTransform3f>& Local = Part->GetComponentSpaceTransforms3f();
    const FTransform ToWorld = Part->GetComponentTransform();
    const UGeometryCollection* Rest = Part->GetRestCollection();
    const TSharedPtr<FGeometryCollection, ESPMode::ThreadSafe> Shapes = Rest ? Rest->GetGeometryCollection() : nullptr;
    if (!Shapes.IsValid() || !Local.IsValidIndex(Bone) || Shapes->BoundingBox.Num() != Shapes->TransformIndex.Num()) return false;
    for (int32 Shape = 0; Shape < Shapes->TransformIndex.Num(); ++Shape)
    {
        if (Shapes->TransformIndex[Shape] != Bone) continue;
        const FVector Low(Shapes->BoundingBox[Shape].Min), High(Shapes->BoundingBox[Shape].Max);
        Out = FBox(ForceInit);
        for (int32 Corner = 0; Corner < 8; ++Corner)
        {
            const FVector3f Own(float(Corner & 1 ? High.X : Low.X), float(Corner & 2 ? High.Y : Low.Y), float(Corner & 4 ? High.Z : Low.Z));
            Out += ToWorld.TransformPosition(FVector(Local[Bone].TransformPosition(Own)));
        }
        return true;
    }
    return false;
}
}

static FAutoConsoleCommandWithWorldAndArgs CmdPalmHotelBlockBlast(TEXT("palm.HotelBlock.Blast"),
    TEXT("palm.HotelBlock.Blast <x> <y> <z> [radius=620]: breaks the block's modules in the sphere, as the game's rocket does."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 3) return;
        const FVector Where(FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), FCString::Atod(*Args[2]));
        UPalmPackBlock::Blast(World, Where, Args.IsValidIndex(3) ? FCString::Atof(*Args[3]) : 620.f, true);
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmHotelBlockPlace(TEXT("palm.HotelBlock.Place"),
    TEXT("palm.HotelBlock.Place <x> <y> <z> <yaw>: builds the block there (the middle of the street face's line, the top of the ground floor, the street face's direction)."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 4) return;
        UPalmPackBlock::Place(World, FVector(FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), FCString::Atod(*Args[2])), FCString::Atof(*Args[3]));
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmHotelBlockBox(TEXT("palm.HotelBlock.Box"),
    TEXT("palm.HotelBlock.Box <x> <y> <z> <yaw>: prints the block's outer box for that placement against the lot's rectangle (nothing is built)."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 4) return;
        UPalmPackBlock::Box(World, FVector(FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), FCString::Atod(*Args[2])), FCString::Atof(*Args[3]));
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmHotelBlockDress(TEXT("palm.HotelBlock.Dress"),
    TEXT("palm.HotelBlock.Dress <name>: dresses every standing module and every piece of the block again with that dressing of the ini file."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 1) return;
        if (UPalmPackBlock* Stage = World->GetSubsystem<UPalmPackBlock>()) Stage->DressAll(FName(*Args[0]));
    }));

UPalmHotelBlockSettings::UPalmHotelBlockSettings()
{

    Origin = FVector(2050., -1600., 15.);
    Yaw = 90.f;
    bFloorOnGround = false;
    SlabMargin = 1500.f;
    CarpetTile = 320.f;
    CarpetMinCell = 40.f;
    CatchMargin = 8000.f;
    bClearLot = true;
    bOnAtStart = true;
    bStartWithoutParkRuin = true;
    Bay = 600.f;
    Storey = 500.f;
    Columns = 4;
    WallInset = 50.f;
    PillarInset = 40.f;
    PillarInsetEdge = 160.f;
    FloorLetter = TEXT("F");
    RoofLetter = TEXT("F");
    PillarLetter = TEXT("P");
    bPillarsOnOutline = true;
    bActorPerModule = false;

    auto Kind = [this](const TCHAR* Letter, const TCHAR* Name, const TCHAR* Tag, const TCHAR* Mesh, float Turn = 0.f, float Lift = 0.f)
    {
        FPalmBlockKind& Row = Kinds.AddDefaulted_GetRef();
        Row.Letter = Letter;
        Row.Name = Name;
        Row.Tag = Tag;
        Row.Mesh = Mesh;
        Row.Turn = Turn;
        Row.Lift = Lift;
    };
    Kind(TEXT("G"), TEXT("Ground"), TEXT("Ground00"), TEXT("/Game/ConcreteCity/StaticMeshes/Wall/SM_Wall6x6_Ground_Shell_00A.SM_Wall6x6_Ground_Shell_00A"));
    Kind(TEXT("E"), TEXT("Entrance"), TEXT("Entrance00"), TEXT("/Game/ConcreteCity/StaticMeshes/Wall/SM_Wall6x6_Entrance_00A.SM_Wall6x6_Entrance_00A"));
    Kind(TEXT("W"), TEXT("Window"), TEXT("WindowGlass00"), TEXT("/Game/ConcreteCity/StaticMeshes/Window/SM_Wall6x6_Window_00A.SM_Wall6x6_Window_00A"));
    Kind(TEXT("S"), TEXT("Solid"), TEXT("Solid00"), TEXT("/Game/ConcreteCity/StaticMeshes/Wall/SM_Wall6x6_Solid_00A.SM_Wall6x6_Solid_00A"));
    Kind(TEXT("A"), TEXT("Shell0"), TEXT("Shell00"), TEXT("/Game/ConcreteCity/StaticMeshes/Wall/SM_Wall6x6_Shell_00A.SM_Wall6x6_Shell_00A"));
    Kind(TEXT("B"), TEXT("Shell1"), TEXT("Shell01"), TEXT("/Game/ConcreteCity/StaticMeshes/Wall/SM_Wall6x6_Shell_01A.SM_Wall6x6_Shell_01A"));
    Kind(TEXT("F"), TEXT("Floor"), TEXT("Floor00"), TEXT("/Game/ConcreteCity/StaticMeshes/Floor/SM_Floor6x6_00A.SM_Floor6x6_00A"));
    Kind(TEXT("R"), TEXT("FloorBare"), TEXT("FloorBare00"), TEXT("/Game/ConcreteCity/StaticMeshes/Floor/SM_Floor_Bare_00A.SM_Floor_Bare_00A"));
    Kind(TEXT("P"), TEXT("Pillar"), TEXT("PillarShell00"), TEXT("/Game/ConcreteCity/StaticMeshes/ConcretePillar/SM_ConcretePillar6x6_Shell_00A.SM_ConcretePillar6x6_Shell_00A"));

    FPalmBlockVolume& Main = Volumes.AddDefaulted_GetRef();
    Main.Name = TEXT("Main");
    Main.Cols = 4;
    Main.Rows = 5;
    Main.Storeys = 4;
    Main.bOwnFloor = true;

    Main.Front = {TEXT("WEWW"), TEXT("WWWW")};
    Main.Back = {TEXT("WWWW")};
    Main.Left = {TEXT("WWWWW")};
    Main.Right = {TEXT("WWWWW")};
    FPalmBlockVolume& Tier = Volumes.AddDefaulted_GetRef();
    Tier.Name = TEXT("Tier");
    Tier.Row = 1;
    Tier.Cols = 3;
    Tier.Rows = 4;
    Tier.Base = 4;
    Tier.Front = {TEXT("WWW")};
    Tier.Back = {TEXT("WWW")};
    Tier.Left = {TEXT("WWWW")};
    Tier.Right = {TEXT("WWWW")};
    FPalmBlockVolume& Tower = Volumes.AddDefaulted_GetRef();
    Tower.Name = TEXT("Tower");
    Tower.Col = 3;
    Tower.Base = 4;
    Tower.Storeys = 2;
    Tower.Front = {TEXT("W")};
    Tower.Back = {TEXT("W")};
    Tower.Left = {TEXT("W")};
    Tower.Right = {TEXT("W")};

    Dressing = TEXT("look");
    GlowBehind = 28.f;

    bSkin = true;
    SkinOut = 9.5f;
    SkinDepth = 30.f;
    SkinLap = 3.f;
    WindowSill = -100.f;
    WindowHead = 50.f;
    DoorHalf = 95.f;
    DoorTop = 98.f;
    BandOut = 13.f;
    BandHigh = 100.f;
    RoofBandUp = 45.f;
    PierOut = 16.f;
    bSkinShadows = true;
    CardWide = 600.f;
    CardHigh = 156.f;
    CardLift = -25.f;
    GlowLooks = 6;
    GlowDarkShare = .34f;
    bGlowBack = true;
    StreetRubbleSeconds = 25.f;
    StreetSinkSeconds = 1.5f;
    bWarmInView = false;
    WarmAt = FVector(12200., 2900., 3000.);
    WarmFrames = 45;
    bWarmCapture = true;

    bCollapse = true;
    CollapseDelay = .4f;
    CollapseDelayTop = 1.2f;
    CollapsePerSecond = 6.f;
    HangSweep = 60;
    HangSweepFrom = 120.f;
    HangGap = 60.f;
    bHangKeepsBody = true;
    bHangThenGoes = true;
    HangMargin = 120.f;
    bSinkUntilUnder = true;
    StreetSinkDepth = 150.f;
    StreetSinkMaxSeconds = 12.f;
    RoadSeconds = 3.f;
    RoadSecondsSeen = 7.f;
    RoadViewAngle = 60.f;
    RoadViewFar = 12000.f;
    {

        FPalmBlockRoad Ocean, Palm;
        Ocean.Name = TEXT("OceanDrive"); Ocean.Min = FVector2D(-19600., -550.); Ocean.Max = FVector2D(19600., 575.);
        Palm.Name = TEXT("PalmStreet"); Palm.Min = FVector2D(-400., -16400.); Palm.Max = FVector2D(400., -550.);
        Roadways.Add(Ocean);
        Roadways.Add(Palm);
    }
    bClockSubsteps = true;
    CrumbsPerRubble = 4;
    MaxCrumbs = 600;
    CrumbSizeMin = 45.f;
    CrumbSizeMax = 120.f;
    CrumbReach = 140.f;
    CrumbLow = 160.f;
    CrumbSink = .12f;
    bCrumbsOnLotOnly = true;
    bCrumbShadows = true;
    for (int32 Index = 0; Index < 12; ++Index)
        CrumbMeshes.Add(FString::Printf(TEXT("/Game/ConcreteCity/StaticMeshes/Debris/SM_Wall6x6_Debris_%02dA.SM_Wall6x6_Debris_%02dA"), Index, Index));
    RoadGoing = 0;
    RoadGoSeconds = 1.2f;
    RoadGoDelay = .15f;
    RoadDustSystem = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Smoke/P_Smoke_C.P_Smoke_C");
    RoadDustScale = .3f;
    RoadDustScaleMin = .4f;
    RoadDustAge = .4f;
    RoadDustSeconds = .45f;
    RoadDustLife = 4.f;
    RoadDustMost = 12;
    bRoadDustWarm = true;
    RoadCrumbs = 2;
    RoadCrumbsMost = 160;
    RoadCrumbSize = .6f;
    RoadCrumbSeconds = 6.f;
    RoadCrumbSecondsSeen = 14.f;
    bWarmGlassBurst = true;
    WarmGlassScale = .002f;
    WarmGlassAhead = 150.f;
    WarmGlassTick = 20;

    MaxLivePieces = 600;
    MaxKeptPieces = 6000;
    MaxSolidPieces = 1800;
    FreezeMinAge = 2.5f;
    FreezeMaxAge = 6.f;
    FreezeForcedAge = 2.f;
    FreezeClock = 1;
    FreezeForcedFall = 8.f;
    bFallWhenRoom = true;
    FreezeMode = 1;
    BreakBy = 1;
    KickSpeed = 700.f;
    KickReach = 1.3f;
    FieldFrames = 10;
    bGlassBurst = true;
    bBreakGroundFloor = false;
    bWarmSpawn = true;
    bInsteadOfRuin = true;
    LotMin = FVector2D(700., -4560.);
    LotMax = FVector2D(3400., -1000.);
}

bool UPalmPackBlock::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPalmPackBlock::PostInitialize()
{
    Super::PostInitialize();
    StartValues();
}

void UPalmPackBlock::StartValues()
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    IConsoleVariable* Self = CVarPalmHotelBlock.AsVariable();
    int32 Switch = 0;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelBlock="), Switch)) Self->Set(Switch != 0 ? 1 : 0, ECVF_SetByCommandline);
    else if (Settings->bOnAtStart && (Self->GetFlags() & ECVF_SetByMask) == ECVF_SetByConstructor)
    {
        Self->Set(1, ECVF_SetByProjectSetting);
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK start palm.HotelBlock=1 by=ini (Config/DefaultPalmHotelBlock.ini bOnAtStart=True; the start switch -PalmHotelBlock=0|1 and the console win)"));
    }
    if (Self->GetInt() == 0 || !Settings->bStartWithoutParkRuin) return;
    IConsoleVariable* Ruin = IConsoleManager::Get().FindConsoleVariable(TEXT("palm.HotelPack"));
    if (!Ruin || Ruin->GetInt() == 0) return;
    const uint32 By = uint32(Ruin->GetFlags()) & uint32(ECVF_SetByMask);
    static bool bSaid = false;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelPack="), Switch))
    {
        if (!bSaid) UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK start palm.HotelPack is left to its start switch -PalmHotelPack=%d"), Switch);
        bSaid = true;
    }
    else if (By >= uint32(ECVF_SetByCommandline))
    {
        if (!bSaid) UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK start palm.HotelPack=%d is left as it is: set by the console or by code"), Ruin->GetInt());
        bSaid = true;
    }
    else
    {
        const int32 Was = Ruin->GetInt();
        Ruin->Set(0, ECVF_SetByCode);
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK start palm.HotelPack=0 was=%d by=H3 (the block is on at the start and nobody set palm.HotelPack: the ruin in the park is not placed; palm.HotelPack 1 typed later shows it; ini bStartWithoutParkRuin=False leaves it)"), Was);
    }
}

void UPalmPackBlock::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    StartValues();
    bBegun = true;
    Apply();
}

void UPalmPackBlock::Apply()
{
    if (!bBegun) return;
    const bool bWant = CVarPalmHotelBlock.GetValueOnGameThread() != 0;

    if (bWant && !bPlaced && !PalmMap::Of(GetWorld()).bBlock && !UPalmMapBeachLot::Is(GetWorld()))

    {

        static bool bSaidNoLot = false;
        if (!bSaidNoLot) UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK state=off reason=map_has_no_lot map=%s (the map's record: PalmMap.cpp)"), GetWorld() ? *GetWorld()->GetMapName() : TEXT("?"));
        bSaidNoLot = true;
        return;
    }

    if (bWant && !bPlaced && !UPalmMapBeachLot::Ready(GetWorld())) return;

    if (bWant && !bPlaced)
    {
        const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
        FVector At = Settings->Origin;
        float Turn = Settings->Yaw;
        bool bOnGround = Settings->bFloorOnGround;
        FString Text;
        if (FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelBlockAt="), Text, false))
        {
            TArray<FString> Parts;
            Text.ParseIntoArray(Parts, TEXT(","));
            if (Parts.Num() >= 3)
            {
                At.X = FCString::Atod(*Parts[0]);
                At.Y = FCString::Atod(*Parts[1]);
                bOnGround = Parts.Num() == 3;
                if (!bOnGround) At.Z = FCString::Atod(*Parts[2]);
                Turn = FCString::Atof(*Parts.Last());
            }
        }
        PlaceBlock(At, Turn, bOnGround);
    }
    else if (!bWant && bPlaced) RemoveBlock(TEXT("variable"));
}

bool UPalmPackBlock::Standing(const UObject* WorldContext)
{
    const UPalmPackBlock* Stage = StageOf(WorldContext);
    return Stage && Stage->bPlaced;
}

FString UPalmPackBlock::Blast(UObject* WorldContext, FVector Where, float Radius, bool bField)
{
    UPalmPackBlock* Stage = StageOf(WorldContext);
    if (!Stage || !Stage->bPlaced) return TEXT("the block is not placed");
    return Stage->BlastHere(Where, Radius, bField);
}

FString UPalmPackBlock::Place(UObject* WorldContext, FVector InOrigin, float InYaw)
{
    UPalmPackBlock* Stage = StageOf(WorldContext);
    if (!Stage) return TEXT("no stage");
    if (Stage->bPlaced) Stage->RemoveBlock(TEXT("placed again"));
    return Stage->PlaceBlock(InOrigin, InYaw, false);
}

FString UPalmPackBlock::Remove(UObject* WorldContext)
{
    UPalmPackBlock* Stage = StageOf(WorldContext);
    return Stage ? Stage->RemoveBlock(TEXT("asked")) : FString(TEXT("no stage"));
}

bool UPalmPackBlock::LoadKinds(FString& OutWhy)
{
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    Kinds.Reset();
    KindOfTag.Reset();
    Classes.Reset();
    Meshes.Reset();
    for (const FPalmBlockKind& Row : Settings->Kinds) Kinds.AddDefaulted_GetRef().Row = Row;

    TArray<FCell> Cells;
    LayOut(Cells);
    TSet<int32> Used;
    for (const FCell& Cell : Cells)
    {
        Used.Add(Cell.Kind);
        Kinds[Cell.Kind].Family = Cell.Family;
    }
    for (int32 Index = 0; Index < Kinds.Num(); ++Index)
    {
        if (!Used.Contains(Index)) continue;
        FKind& Kind = Kinds[Index];
        if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Kind.Row.Mesh)))
        {
            OutWhy = FString::Printf(TEXT("no_content mesh=%s"), *Kind.Row.Mesh);
            return false;
        }
        Kind.Mesh = LoadObject<UStaticMesh>(nullptr, *Kind.Row.Mesh);
        if (!Kind.Mesh)
        {
            OutWhy = FString::Printf(TEXT("mesh_not_loaded mesh=%s"), *Kind.Row.Mesh);
            return false;
        }
        Meshes.Add(Kind.Mesh);
        Kind.Class = PalmPackRowClass(Kind.Row.Tag);
        if (Kind.Class) Classes.Add(Kind.Class);
        KindOfTag.Add(Kind.Row.Tag, Index);
    }
    Bomb = PalmPackRowClass(NAME_None);
    return true;
}

void UPalmPackBlock::LayOut(TArray<FCell>& Out) const
{
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const double Bay = Settings->Bay, Storey = Settings->Storey, Inset = Settings->WallInset, Y0 = -.5 * Settings->Columns * Bay;
    auto KindOfLetter = [this](TCHAR Letter) -> int32
    {
        for (int32 Index = 0; Index < Kinds.Num(); ++Index)
            if (Kinds[Index].Row.Letter.Len() == 1 && Kinds[Index].Row.Letter[0] == Letter) return Index;
        return -1;
    };
    auto Add = [&Out, this](int32 Kind, uint8 Family, const FVector& Local, float LocalYaw)
    {
        if (Kind < 0) return;
        FCell& Cell = Out.AddDefaulted_GetRef();
        Cell.Kind = Kind;
        Cell.Family = Family;
        Cell.Local = Local + FVector(0., 0., Kinds[Kind].Row.Lift);
        Cell.LocalYaw = LocalYaw + (Family == 0 ? Kinds[Kind].Row.Turn : 0.f);
    };
    const int32 Floor = Settings->FloorLetter.Len() == 1 ? KindOfLetter(Settings->FloorLetter[0]) : -1;
    const int32 Roof = Settings->RoofLetter.Len() == 1 ? KindOfLetter(Settings->RoofLetter[0]) : -1;
    const int32 Pillar = Settings->PillarLetter.Len() == 1 ? KindOfLetter(Settings->PillarLetter[0]) : -1;
    TSet<FIntVector> FloorsLaid, PillarsSet;
    for (const FPalmBlockVolume& Volume : Settings->Volumes)
    {
        const double FrontX = -Volume.Row * Bay, BackX = -(Volume.Row + Volume.Rows) * Bay;
        const double LeftY = Y0 + Volume.Col * Bay, RightY = Y0 + (Volume.Col + Volume.Cols) * Bay;
        for (int32 Up = 0; Up < Volume.Storeys; ++Up)
        {

            const double Z = (Volume.Base + Up) * Storey + 200.;
            for (int32 Col = 0; Col < Volume.Cols; ++Col)
            {
                const double Y = LeftY + (Col + .5) * Bay;
                Add(KindOfLetter(PatternAt(Volume.Front, Up, Col)), 0, FVector(FrontX - Inset, Y, Z), -90.f);
                Add(KindOfLetter(PatternAt(Volume.Back, Up, Col)), 0, FVector(BackX + Inset, Y, Z), 90.f);
            }
            for (int32 Row = 0; Row < Volume.Rows; ++Row)
            {
                const double X = FrontX - (Row + .5) * Bay;
                Add(KindOfLetter(PatternAt(Volume.Left, Up, Row)), 0, FVector(X, LeftY + Inset, Z), 180.f);
                Add(KindOfLetter(PatternAt(Volume.Right, Up, Row)), 0, FVector(X, RightY - Inset, Z), 0.f);
            }

            for (int32 NodeY = 0; NodeY <= Volume.Cols && Pillar >= 0; ++NodeY)
                for (int32 NodeX = 0; NodeX <= Volume.Rows; ++NodeX)
                {
                    const bool bEdgeY = NodeY == 0 || NodeY == Volume.Cols, bEdgeX = NodeX == 0 || NodeX == Volume.Rows;
                    if (!Settings->bPillarsOnOutline && (bEdgeX != bEdgeY)) continue;
                    FVector At(FrontX - NodeX * Bay, LeftY + NodeY * Bay, Z);
                    const double In = bEdgeX && bEdgeY ? Settings->PillarInset : Settings->PillarInsetEdge;
                    if (NodeX == 0) At.X -= In;
                    if (NodeX == Volume.Rows) At.X += In;
                    if (NodeY == 0) At.Y += In;
                    if (NodeY == Volume.Cols) At.Y -= In;
                    const FIntVector Key(FMath::RoundToInt32(At.X / 10.), FMath::RoundToInt32(At.Y / 10.), Volume.Base + Up);
                    if (PillarsSet.Contains(Key)) continue;
                    PillarsSet.Add(Key);
                    Add(Pillar, 2, At, 0.f);
                    Out.Last().bCorner = bEdgeX && bEdgeY;
                }
        }

        for (int32 Level = Volume.bOwnFloor ? 0 : 1; Level <= Volume.Storeys; ++Level)
        {
            const int32 Kind = Level == Volume.Storeys ? Roof : Floor;
            if (Kind < 0) continue;
            const double Top = Kinds[Kind].Mesh ? Kinds[Kind].Mesh->GetBoundingBox().Max.Z : 50.;
            for (int32 Col = 0; Col < Volume.Cols; ++Col)
                for (int32 Row = 0; Row < Volume.Rows; ++Row)
                {
                    const FIntVector Key(Volume.Col + Col, Volume.Row + Row, Volume.Base + Level);
                    if (FloorsLaid.Contains(Key)) continue;
                    FloorsLaid.Add(Key);
                    Add(Kind, 1, FVector(FrontX - (Row + .5) * Bay, LeftY + (Col + .5) * Bay, (Volume.Base + Level) * Storey - Top), 90.f);
                    Out.Last().bRoof = Level == Volume.Storeys;
                    Out.Last().Level = Volume.Base + Level;
                    Out.Last().Edges = uint8((Row == 0 ? 1 : 0) | (Row == Volume.Rows - 1 ? 2 : 0) | (Col == 0 ? 4 : 0) | (Col == Volume.Cols - 1 ? 8 : 0));
                }
        }
    }
}

FBox UPalmPackBlock::OuterBox(const TArray<FCell>& Cells, const FTransform& ToWorld) const
{
    FBox Outer(ForceInit);
    for (const FCell& Cell : Cells)
        if (const UStaticMesh* Mesh = Kinds[Cell.Kind].Mesh)
            Outer += Mesh->GetBoundingBox().TransformBy(FTransform(FRotator(0., Cell.LocalYaw, 0.), Cell.Local) * ToWorld);
    return Outer;
}

FString UPalmPackBlock::Box(UObject* WorldContext, FVector InOrigin, float InYaw)
{
    UPalmPackBlock* Stage = StageOf(WorldContext);
    if (!Stage) return TEXT("no stage");
    FString Why;
    if (Stage->Kinds.Num() == 0 && !Stage->LoadKinds(Why)) return Why;
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    TArray<FCell> Cells;
    Stage->LayOut(Cells);
    const FBox Outer = Stage->OuterBox(Cells, FTransform(FRotator(0., InYaw, 0.), InOrigin));

    const FString Result = FString::Printf(TEXT("at=(%.0f,%.0f,%.1f) yaw=%.0f cells=%d x0=%.1f x1=%.1f y0=%.1f y1=%.1f z0=%.1f z1=%.1f size=(%.1f,%.1f,%.1f) lot_x0=%.0f lot_x1=%.0f lot_y0=%.0f lot_y1=%.0f free_x0=%.1f free_x1=%.1f free_y0=%.1f free_y1=%.1f"),
        InOrigin.X, InOrigin.Y, InOrigin.Z, InYaw, Cells.Num(), Outer.Min.X, Outer.Max.X, Outer.Min.Y, Outer.Max.Y, Outer.Min.Z, Outer.Max.Z,
        Outer.GetSize().X, Outer.GetSize().Y, Outer.GetSize().Z, Settings->LotMin.X, Settings->LotMax.X, Settings->LotMin.Y, Settings->LotMax.Y,
        Outer.Min.X - Settings->LotMin.X, Settings->LotMax.X - Outer.Max.X, Outer.Min.Y - Settings->LotMin.Y, Settings->LotMax.Y - Outer.Max.Y);
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK box %s"), *Result);
    return Result;
}

FVector UPalmPackBlock::Cell(UObject* WorldContext, int32 Storey, float Column, float Row, float Out)
{
    const UPalmPackBlock* Stage = StageOf(WorldContext);
    if (!Stage) return FVector::ZeroVector;
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const FVector Local(Out - Row * Settings->Bay, (Column + .5 - .5 * Settings->Columns) * Settings->Bay, Storey * Settings->Storey + 200.);
    return FTransform(FRotator(0., Stage->Yaw, 0.), Stage->Origin).TransformPosition(Local);
}

FString UPalmPackBlock::PlaceBlock(FVector InOrigin, float InYaw, bool bOnGround)
{
    UWorld* World = GetWorld();
    if (!World) return TEXT("no world");
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const double Start = FPlatformTime::Seconds();
    FString Why;
    if (!LoadKinds(Why))
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK state=off reason=%s"), *Why);
        return Why;
    }
    PreloadMs = (FPlatformTime::Seconds() - Start) * 1000.;
    TArray<FCell> Cells;
    LayOut(Cells);
    const FTransform Flat(FRotator(0., InYaw, 0.), FVector(InOrigin.X, InOrigin.Y, 0.));
    const FBox Foot = OuterBox(Cells, FTransform::Identity);
    const FBox Stand = OuterBox(Cells, Flat);

    const bool bOwnLot = UPalmMapBeachLot::Is(World);
    const FBox2D Lot = bOwnLot ? FBox2D(Settings->LotMin, Settings->LotMax) : UPalmHotel::LotRect();
    bOnLot = !bOwnLot && Stand.Max.X > Lot.Min.X && Stand.Min.X < Lot.Max.X && Stand.Max.Y > Lot.Min.Y && Stand.Min.Y < Lot.Max.Y;

    double ClearMs = 0.;
    bool bLotClear = false;
    if (bOnLot && Settings->bClearLot)
    {
        const double ClearStart = FPlatformTime::Seconds();
        const bool bWasClear = UPalmHotel::IsLotClear(World);
        if (!UPalmHotel::EnsureLotCleared(World, true))
        {
            UE_LOG(LogTemp, Error, TEXT("PALM_HOTELBLOCK state=off reason=lot_not_cleared (the hotel stands as built; %s)"), *UPalmHotel::GetLotSummary(World));
            bOnLot = false;
            return TEXT("lot_not_cleared");
        }
        bLotClear = true;
        ClearMs = (FPlatformTime::Seconds() - ClearStart) * 1000.;
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK lot cleared=1 was_clear_before=%d clear_ms=%.1f"), bWasClear ? 1 : 0, ClearMs);
    }

    if (Settings->bInsteadOfRuin)
        if (IConsoleVariable* Ruin = IConsoleManager::Get().FindConsoleVariable(TEXT("palm.HotelPack")))
        {
            const int32 Value = Ruin->GetInt();
            if ((Value >= 2 && bOnLot) || (Value == 1 && !bOnLot))
            {
                Ruin->Set(0, ECVF_SetByConsole);
                UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK palm.HotelPack was %d and is set to 0: THE BLOCK WINS (it stands where the shipped ruin would stand: %s)"),
                    Value, bOnLot ? TEXT("the hotel's lot") : TEXT("the park"));
            }
            else if (Value != 0)
                UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK palm.HotelPack=%d is left as it is: that ruin does not stand where the block stands"), Value);
        }
    FString Text;
    DressingNow = Settings->Dressing;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmHotelBlockDressing="), Text, false)) DressingNow = FName(*Text);

    const double TraceTop = bOnGround ? 3000. : InOrigin.Z + 150.;
    int32 Traces = 0;
    auto GroundAt = [World, &Flat, TraceTop, &Traces](double LocalX, double LocalY, double& OutZ)
    {
        const FVector P = Flat.TransformPosition(FVector(LocalX, LocalY, 0.));
        FHitResult Hit;
        ++Traces;
        if (!World->LineTraceSingleByObjectType(Hit, FVector(P.X, P.Y, TraceTop), FVector(P.X, P.Y, -500.),
                FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(PalmHotelBlockGround), true)))
            return false;
        OutZ = Hit.ImpactPoint.Z;
        return true;
    };

    const double Margin = FMath::Max(0.f, Settings->SlabMargin);
    const double Tile = FMath::Max(40.f, Settings->CarpetTile);
    int32 Levels = 0;
    while (Levels < 5 && Tile / double(1 << (Levels + 1)) >= FMath::Max(10.f, Settings->CarpetMinCell) - .01) ++Levels;
    const int32 Fine = 1 << Levels;
    const double Unit = Tile / Fine;
    const double SlabX0 = Foot.Min.X - Margin, SlabY0 = Foot.Min.Y - Margin;
    const int32 CountX = FMath::CeilToInt32((Foot.Max.X + Margin - SlabX0) / Tile), CountY = FMath::CeilToInt32((Foot.Max.Y + Margin - SlabY0) / Tile);
    TMap<int64, double> HeightAt;
    auto Height = [&HeightAt, &GroundAt, SlabX0, SlabY0, Unit](int32 Ix, int32 Iy) -> double
    {
        const int64 Key = (int64(Ix) << 32) | int64(uint32(Iy));
        if (const double* Found = HeightAt.Find(Key)) return *Found;
        double Z = 1.e9;
        if (!GroundAt(SlabX0 + Ix * Unit, SlabY0 + Iy * Unit, Z)) Z = 1.e9;
        HeightAt.Add(Key, Z);
        return Z;
    };
    TArray<double> Under;
    double SlabMin = 1.e9;
    for (int32 Ix = 0; Ix <= CountX; ++Ix)
        for (int32 Iy = 0; Iy <= CountY; ++Iy)
        {
            const double Z = Height(Ix * Fine, Iy * Fine);
            if (Z > 1.e8) continue;
            SlabMin = FMath::Min(SlabMin, Z);
            const double Lx = SlabX0 + Ix * Tile, Ly = SlabY0 + Iy * Tile;
            if (Lx >= Foot.Min.X && Lx <= Foot.Max.X && Ly >= Foot.Min.Y && Ly <= Foot.Max.Y) Under.Add(Z);
        }
    Under.Sort();
    double GroundLow = 0., GroundMid = 0., GroundHigh = 0., EntranceGround = 0.;
    if (Under.Num() > 0)
    {
        GroundLow = Under[0];
        GroundMid = Under[Under.Num() / 2];
        GroundHigh = Under[FMath::Min(Under.Num() - 1, Under.Num() * 9 / 10)];
        GroundHigh = FMath::Min(GroundHigh, GroundMid + 60.);
    }
    if (SlabMin > 1.e8) SlabMin = Under.Num() > 0 ? GroundLow : InOrigin.Z;
    Origin = InOrigin;
    Yaw = InYaw;
    if (bOnGround && Under.Num() > 0)
    {

        double Front = 0.;
        int32 Found = 0;
        for (double Ly = Foot.Min.Y + 150.; Ly < Foot.Max.Y; Ly += 300.)
        {
            double Z = 0.;
            if (GroundAt(60., Ly, Z)) { Front += Z; ++Found; }
        }
        EntranceGround = Found ? Front / Found : GroundMid;
        Origin.Z = FMath::Min(GroundHigh, EntranceGround + 30.) + 2.;
    }
    const FTransform ToWorld(FRotator(0., Yaw, 0.), Origin);

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    struct FPatch { int32 Ix, Iy, Size; double Top; };
    TArray<FPatch> Patches;
    int32 Split = 0, OnLotSkipped = 0, InsideSkipped = 0;
    double CarpetLow = 1.e9, CarpetHigh = -1.e9;
    if (Margin > 0.)
    {
        TFunction<void(int32, int32, int32)> Lay = [&](int32 Ix, int32 Iy, int32 Size)
        {
            double Low = 1.e9, High = -1.e9;
            bool bAllOnLot = bLotClear;
            for (int32 Corner = 0; Corner < 4; ++Corner)
            {
                const int32 Cx = Ix + (Corner & 1) * Size, Cy = Iy + (Corner >> 1) * Size;
                double Z = Height(Cx, Cy);
                if (Z > 1.e8) Z = SlabMin;
                Z = FMath::Min(Z, SlabMin + 60.);
                Low = FMath::Min(Low, Z);
                High = FMath::Max(High, Z);
                bAllOnLot = bAllOnLot && UPalmHotel::IsOnLot(Flat.TransformPosition(FVector(SlabX0 + Cx * Unit, SlabY0 + Cy * Unit, 0.)));
            }
            if (bAllOnLot) { ++OnLotSkipped; return; }

            if (!bOnGround && Low > SlabMin + 59.) { ++InsideSkipped; return; }
            const double Step = High - Low;

            if (Step > 4. && Size > (Step < 45. ? 1 : FMath::Max(1, Fine / 4)))
            {
                const int32 Half = Size / 2;
                ++Split;
                Lay(Ix, Iy, Half);
                Lay(Ix + Half, Iy, Half);
                Lay(Ix, Iy + Half, Half);
                Lay(Ix + Half, Iy + Half, Half);
                return;
            }
            Patches.Add({Ix, Iy, Size, Low - 1.});
            CarpetLow = FMath::Min(CarpetLow, Low - 1.);
            CarpetHigh = FMath::Max(CarpetHigh, Low - 1.);
        };
        for (int32 Ix = 0; Ix < CountX; ++Ix)
            for (int32 Iy = 0; Iy < CountY; ++Iy) Lay(Ix * Fine, Iy * Fine, Fine);
    }
    CarpetTiles = 0;
    if (Patches.Num() > 0)
    {
        Slab = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator(0., Yaw, 0.), FVector(Origin.X, Origin.Y, SlabMin - 202.)), Params);
        if (Slab) Slab->Tags.Add(CarpetTag);
        for (const FPatch& Patch : Patches)
        {
            if (!Slab) break;
            const double Side = Patch.Size * Unit;
            FVector Centre = Flat.TransformPosition(FVector(SlabX0 + Patch.Ix * Unit + .5 * Side, SlabY0 + Patch.Iy * Unit + .5 * Side, 0.));
            Centre.Z = Patch.Top - 200.;
            UBoxComponent* Piece = NewObject<UBoxComponent>(Slab);
            Piece->SetMobility(EComponentMobility::Static);
            Piece->SetBoxExtent(FVector(Side * .5, Side * .5, 200.));
            Piece->SetCollisionObjectType(ECC_WorldStatic);
            Piece->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
            Piece->SetCollisionResponseToAllChannels(ECR_Block);
            Piece->SetGenerateOverlapEvents(false);
            Piece->SetCanEverAffectNavigation(false);
            if (CarpetTiles == 0) Slab->SetRootComponent(Piece);
            Piece->SetWorldLocationAndRotation(Centre, FRotator(0., Yaw, 0.));
            Piece->RegisterComponent();
            ++CarpetTiles;
        }
        if (Slab && Settings->CatchMargin > 0.f)
        {

            UBoxComponent* Plate = NewObject<UBoxComponent>(Slab);
            Plate->SetMobility(EComponentMobility::Static);
            Plate->SetBoxExtent(FVector(Foot.GetExtent().X + Settings->CatchMargin, Foot.GetExtent().Y + Settings->CatchMargin, 100.));
            Plate->SetCollisionObjectType(ECC_WorldStatic);
            Plate->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
            Plate->SetCollisionResponseToAllChannels(ECR_Block);
            Plate->SetGenerateOverlapEvents(false);
            Plate->SetCanEverAffectNavigation(false);
            FVector Centre = Flat.TransformPosition(FVector(Foot.GetCenter().X, Foot.GetCenter().Y, 0.));
            Centre.Z = SlabMin - 350.;
            Plate->SetWorldLocationAndRotation(Centre, FRotator(0., Yaw, 0.));
            Plate->RegisterComponent();
        }
    }
    const int32 Tiles = CarpetTiles;
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK carpet tiles=%d split=%d on_lot_skipped=%d inside_what_stands_skipped=%d cell_min=%.0f tile=%.0f reach=%.0f traces=%d ground_lowest=%.1f top_min=%.1f top_max=%.1f on_lot=%d"),
        Tiles, Split, OnLotSkipped, InsideSkipped, Unit, Tile, Margin, Traces, SlabMin, Tiles ? CarpetLow : 0., Tiles ? CarpetHigh : 0., bOnLot ? 1 : 0);

    Block = World->SpawnActor<AActor>(AActor::StaticClass(), ToWorld, Params);
    if (!Block)
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK state=off reason=no_actor"));
        return TEXT("no actor");
    }
    Block->Tags.Add(BlockTag);
    USceneComponent* Root = NewObject<USceneComponent>(Block, TEXT("BlockRoot"));
    Root->SetMobility(EComponentMobility::Static);
    Block->SetRootComponent(Root);
    Root->SetWorldTransform(ToWorld);
    Root->RegisterComponent();
    Walls = Floors = Pillars = 0;

    if (UPalmHotelNew::Wanted())
        if (UPalmHotelNew* New = UPalmHotelNew::Of(World))
        {
            const FString Made = New->Build(ToWorld);
            bPlaced = New->Stands();
            PlacedTick = Ticks;
            WarmBurstRounds = 0;
            return Made;
        }

    int32 Cards = 0;

    UStaticMesh* GlowMesh = Settings->GlowBehind > 0.f ? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")) : nullptr;

    UStaticMesh* CubeMesh = (Settings->bSkin || Settings->bGlowBack) ? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")) : nullptr;
    int32 Boxes = 0, Dark = 0;
    auto AddBox = [&](UStaticMeshComponent* Parent, const FTransform& Relative, FName Role, bool bShadow) -> bool
    {

        if (!CubeMesh || !Parent) return false;
        UStaticMeshComponent* Box = NewObject<UStaticMeshComponent>(Parent->GetOwner());
        Box->SetMobility(EComponentMobility::Static);
        Box->SetStaticMesh(CubeMesh);
        Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(false);
        Box->SetCastShadow(bShadow);
        Box->bAffectDynamicIndirectLighting = false;
        Box->bAffectDistanceFieldLighting = false;
        Box->SetVisibleInRayTracing(false);
        Box->SetupAttachment(Parent);
        Box->SetRelativeTransform(FTransform(Relative.GetRotation(), Relative.GetLocation(), Relative.GetScale3D() / 100.));
        Dress(Box, Role, DressingNow);

        UMaterialInterface* Worn = Box->GetMaterial(0);
        UMaterialInterface* Plain = CubeMesh->GetMaterial(0);
        const UMaterial* Base = Worn ? Worn->GetBaseMaterial() : nullptr;
        if (!Base || (Plain && Base == Plain->GetBaseMaterial())) { Box->DestroyComponent(); return false; }
        Box->RegisterComponent();
        return true;
    };
    FString GlowFacts;
    for (FKind& Kind : Kinds) Kind.Standing = 0;
    int32 CellIndex = -1;
    TArray<UStaticMeshComponent*> Placed;
    Placed.Init(nullptr, Cells.Num());
    for (const FCell& Cell : Cells)
    {
        ++CellIndex;
        FKind& Kind = Kinds[Cell.Kind];
        AActor* Holder = Block;
        if (Settings->bActorPerModule)
        {
            Holder = World->SpawnActor<AActor>(AActor::StaticClass(), ToWorld, Params);
            if (!Holder) continue;
            Holder->Tags.Add(BlockTag);
            ModuleActors.Add(Holder);
        }
        UStaticMeshComponent* Module = NewObject<UStaticMeshComponent>(Holder);
        Placed[CellIndex] = Module;
        Module->SetMobility(EComponentMobility::Static);
        Module->SetStaticMesh(Kind.Mesh);
        Module->SetCollisionProfileName(TEXT("BlockAll"));
        Module->SetGenerateOverlapEvents(false);
        Module->ComponentTags.Add(Kind.Row.Tag);
        Module->ComponentTags.Add(Kind.Row.Name);
        if (Settings->bActorPerModule)
        {
            Holder->SetRootComponent(Module);
            Module->SetWorldTransform(FTransform(FRotator(0., Cell.LocalYaw, 0.), Cell.Local) * ToWorld);
        }
        else
        {
            Module->SetupAttachment(Root);
            Module->SetRelativeLocationAndRotation(Cell.Local, FRotator(0., Cell.LocalYaw, 0.));
        }
        Dress(Module, Cell.Family == 0 ? RoleWall : Cell.Family == 2 ? RolePillar : Cell.bRoof ? RoleRoof : RoleFloor, DressingNow);
        Module->RegisterComponent();
        if (Settings->bSkin && CubeMesh)
        {
            const double Bay = Settings->Bay;
            if (Cell.Family == 0)
            {

                const double Front = 50. + Settings->SkinOut, MidY = Front - .5 * Settings->SkinDepth, Lap = Settings->SkinLap;
                auto Panel = [&](double X0, double X1, double Z0, double Z1)
                {
                    if (X1 - X0 < 1. || Z1 - Z0 < 1.) return;
                    if (AddBox(Module, FTransform(FQuat::Identity, FVector(.5 * (X0 + X1), MidY, .5 * (Z0 + Z1)), FVector(X1 - X0, Settings->SkinDepth, Z1 - Z0)), RoleSkin, Settings->bSkinShadows)) ++Boxes;
                };
                if (Kind.Row.Tag == WindowTag)
                {
                    Panel(-.5 * Bay, .5 * Bay, -200., Settings->WindowSill + Lap);
                    Panel(-.5 * Bay, .5 * Bay, Settings->WindowHead - Lap, 200.);
                }
                else if (Kind.Row.Name == EntranceName)
                {
                    const double Half = Settings->DoorHalf - Lap;
                    Panel(-.5 * Bay, -Half, -200., 200.);
                    Panel(Half, .5 * Bay, -200., 200.);
                    Panel(-Half, Half, Settings->DoorTop - Lap, 200.);
                }
                else Panel(-.5 * Bay, .5 * Bay, -200., 200.);
            }
            else if (Cell.Family == 2 && Cell.bCorner && Settings->PierOut > 0.f)
            {

                const double Side = 2. * (Settings->PillarInset + Settings->PierOut);
                if (AddBox(Module, FTransform(FQuat::Identity, FVector(0., 0., .5 * Settings->Storey - 200.), FVector(Side, Side, Settings->Storey)), RolePier, Settings->bSkinShadows)) ++Boxes;
            }
            else if (Cell.Family == 1 && Cell.Level > 0 && Cell.Edges != 0 && Settings->BandOut > 0.f)
            {

                const FTransform TileFrame(FRotator(0., Cell.LocalYaw, 0.), Cell.Local);
                const double Top = Cell.Level * Settings->Storey + (Cell.bRoof ? Settings->RoofBandUp : 0.f), Bottom = Cell.Level * Settings->Storey - Settings->BandHigh;
                const double Thick = Settings->BandOut + 20., Off = .5 * Bay + .5 * Settings->BandOut - 10.;
                for (int32 Edge = 0; Edge < 4; ++Edge)
                {
                    if (!(Cell.Edges & (1 << Edge))) continue;
                    const bool bAlongY = Edge < 2;
                    const FVector Centre(Cell.Local.X + (Edge == 0 ? Off : Edge == 1 ? -Off : 0.), Cell.Local.Y + (Edge == 2 ? -Off : Edge == 3 ? Off : 0.), .5 * (Top + Bottom));
                    const FVector Size(bAlongY ? Thick : Bay, bAlongY ? Bay : Thick, Top - Bottom);
                    if (AddBox(Module, FTransform(FQuat::Identity, Centre, Size).GetRelativeTransform(TileFrame), RoleBand, Settings->bSkinShadows)) ++Boxes;
                }
            }
        }
        if (Kind.Row.Tag == WindowTag && Settings->GlowBehind > 0.f && GlowMesh)
        {

            const uint32 Hash = (uint32(CellIndex) + 17u) * 2654435761u;
            const bool bDark = Settings->GlowLooks > 0 && float((Hash >> 9) % 1000u) < Settings->GlowDarkShare * 1000.f;
            const FName CardRole = Settings->GlowLooks <= 0 ? RoleGlow : bDark ? RoleGlowDark : FName(*FString::Printf(TEXT("Glow%d"), int32((Hash >> 19) % uint32(Settings->GlowLooks))));
            auto AddCard = [&](FName Role) -> UStaticMeshComponent*
            {
                UStaticMeshComponent* Card = NewObject<UStaticMeshComponent>(Holder);
                Card->SetMobility(EComponentMobility::Static);
                Card->SetStaticMesh(GlowMesh);
                Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Card->SetGenerateOverlapEvents(false);
                Card->SetCastShadow(false);
                Card->bAffectDynamicIndirectLighting = false;
                Card->bAffectDistanceFieldLighting = false;
                Card->SetupAttachment(Module);

                Card->SetRelativeTransform(FTransform(FRotator(0., 0., 90.), FVector(0., -Settings->GlowBehind, Settings->CardLift), FVector(Settings->CardWide / 100., Settings->CardHigh / 100., 1.)));
                Dress(Card, Role, DressingNow);
                UMaterialInterface* Worn = Card->GetMaterial(0);
                UMaterialInterface* Plain = GlowMesh->GetMaterial(0);
                const UMaterial* Base = Worn ? Worn->GetBaseMaterial() : nullptr;
                if (!Base || (Plain && Base == Plain->GetBaseMaterial())) { Card->DestroyComponent(); return nullptr; }
                Card->RegisterComponent();
                return Card;
            };
            UStaticMeshComponent* Card = AddCard(CardRole);
            if (!Card && CardRole != RoleGlow) Card = AddCard(RoleGlow);
            if (Card)
            {
                ++Cards;
                if (bDark) ++Dark;
                if (Settings->bGlowBack && CubeMesh)
                    AddBox(Module, FTransform(FQuat::Identity, FVector(0., -Settings->GlowBehind - 2.5, Settings->CardLift), FVector(Settings->CardWide, 3., Settings->CardHigh)), RoleGlowBack, false);
                if (GlowFacts.IsEmpty())
                    if (UMaterialInterface* Worn = Card->GetMaterial(0))
                    {

                        GlowFacts = FString::Printf(TEXT("material=%s base=%s"), *Worn->GetName(), Worn->GetBaseMaterial() ? *Worn->GetBaseMaterial()->GetName() : TEXT("?"));
                        TMap<FMaterialParameterInfo, FMaterialParameterMetadata> Found;
                        Worn->GetAllParametersOfType(EMaterialParameterType::Scalar, Found);
                        for (const TPair<FMaterialParameterInfo, FMaterialParameterMetadata>& Pair : Found) GlowFacts += FString::Printf(TEXT(" S:%s=%.4g"), *Pair.Key.Name.ToString(), Pair.Value.Value.Float[0]);
                        Found.Reset();
                        Worn->GetAllParametersOfType(EMaterialParameterType::Vector, Found);
                        for (const TPair<FMaterialParameterInfo, FMaterialParameterMetadata>& Pair : Found)
                            GlowFacts += FString::Printf(TEXT(" V:%s=(%.4g,%.4g,%.4g,%.4g)"), *Pair.Key.Name.ToString(), Pair.Value.Value.Float[0], Pair.Value.Value.Float[1], Pair.Value.Value.Float[2], Pair.Value.Value.Float[3]);
                        Found.Reset();
                        Worn->GetAllParametersOfType(EMaterialParameterType::Texture, Found);
                        for (const TPair<FMaterialParameterInfo, FMaterialParameterMetadata>& Pair : Found)
                            GlowFacts += FString::Printf(TEXT(" T:%s=%s"), *Pair.Key.Name.ToString(), Pair.Value.Value.Texture ? *Pair.Value.Value.Texture->GetName() : TEXT("none"));
                    }
            }
        }
        ++Kind.Standing;
        ++(Cell.Family == 0 ? Walls : Cell.Family == 1 ? Floors : Pillars);
    }
    bPlaced = true;
    Swapped = Capped = Blasts = 0;
    FrozenByForce = PassedOver = WaitedPieces = FellLater = 0;
    StreetSunk = StreetGone = 0;
    RoadPieces = RoadRubble = RoadSeen = 0;
    BuildSupport(Cells, Placed);
    HangCursor = HangWokenPieces = HangWokenRubble = HangNoRoom = HangKept = 0;
    HangForGood = 0;
    PlacedTick = Ticks;
    WarmBurstRounds = 0;
    SkinBoxes = Boxes;
    DarkCards = Dark;
    if (!GlowFacts.IsEmpty()) UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK room card %s"), *GlowFacts);
    const FBox Outer = OuterBox(Cells, ToWorld);

    FString Table;
    int32 SampleIndex = 0;
    for (FKind& Kind : Kinds)
    {
        if (!Kind.Mesh) continue;
        const FBox Whole = Kind.Mesh->GetBoundingBox();
        FBox Broken(ForceInit);
        int32 Parts = 0;
        Kind.Pieces = 0;
        if (Kind.Class)
        {

            const bool bInView = Settings->bWarmSpawn && Settings->bWarmInView;
            const FTransform Out(FRotator::ZeroRotator, bInView ? Settings->WarmAt + FVector(0., 800. * SampleIndex++, 0.) : FVector(Origin.X, Origin.Y, SlabMin - 3000.));
            if (AActor* Sample = World->SpawnActor(Kind.Class, &Out, Params))
            {
                TInlineComponentArray<UGeometryCollectionComponent*> Found(Sample);
                for (UGeometryCollectionComponent* Part : Found)
                {
                    ++Parts;
                    Kind.Pieces += PiecesOf(Part);
                    Broken += Part->Bounds.GetBox().ShiftBy(-Out.GetLocation());
                    Part->OnChaosBreakEvent.Clear();
                }
                if (Settings->bWarmSpawn)
                {

                    UPalmPackPaint::DressActor(Sample, DressingNow.ToString(), (Kind.Family == 2 ? RolePillar : Kind.Family == 1 ? RoleFloor : RoleWall).ToString());
                    Sample->SetActorEnableCollision(false);
                    for (UGeometryCollectionComponent* Part : Found) Part->CrumbleActiveClusters();
                    Warm.Add(Sample);
                }
                else Sample->Destroy();
            }
        }
        const FVector Off = Broken.IsValid ? Broken.GetCenter() - Whole.GetCenter() : FVector::ZeroVector;
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK kind=%s letter=%s tag=%s standing=%d mesh=%s whole_min=(%.1f,%.1f,%.1f) whole_max=(%.1f,%.1f,%.1f) class=%s collections=%d pieces=%d broken_min=(%.1f,%.1f,%.1f) broken_max=(%.1f,%.1f,%.1f) centre_off=(%.1f,%.1f,%.1f)"),
            *Kind.Row.Name.ToString(), *Kind.Row.Letter, *Kind.Row.Tag.ToString(), Kind.Standing, *Kind.Mesh->GetName(),
            Whole.Min.X, Whole.Min.Y, Whole.Min.Z, Whole.Max.X, Whole.Max.Y, Whole.Max.Z, Kind.Class ? *Kind.Class->GetName() : TEXT("NONE"), Parts, Kind.Pieces,
            Broken.IsValid ? Broken.Min.X : 0., Broken.IsValid ? Broken.Min.Y : 0., Broken.IsValid ? Broken.Min.Z : 0.,
            Broken.IsValid ? Broken.Max.X : 0., Broken.IsValid ? Broken.Max.Y : 0., Broken.IsValid ? Broken.Max.Z : 0., Off.X, Off.Y, Off.Z);
        if (Kind.Standing > 0) Table += FString::Printf(TEXT(" %s=%d"), *Kind.Row.Name.ToString(), Kind.Standing);
    }
    WarmTicks = Settings->bWarmSpawn && (Settings->bWarmInView || Settings->bWarmCapture) ? FMath::Max(10, Settings->WarmFrames) : 10;

    if (Settings->bWarmSpawn && Settings->bWarmCapture && Warm.Num() > 0)
    {
        const FVector First = Warm[0].IsValid() ? Warm[0]->GetActorLocation() : Origin;
        const FVector Middle = First + FVector(0., 400. * (Warm.Num() - 1), -400.);
        if (AActor* Eye = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator::ZeroRotator, Middle + FVector(-2600., 0., 0.)), Params))
        {
            USceneCaptureComponent2D* Capture = NewObject<USceneCaptureComponent2D>(Eye);
            Eye->SetRootComponent(Capture);
            Capture->SetWorldLocationAndRotation(Middle + FVector(-2600., 0., 0.), FRotator::ZeroRotator);
            UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Eye);
            Target->InitAutoFormat(128, 128);
            Capture->TextureTarget = Target;
            Capture->FOVAngle = 90.f;
            Capture->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
            Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
            for (const TWeakObjectPtr<AActor>& Sample : Warm)
                if (AActor* Actor = Sample.Get()) Capture->ShowOnlyActors.Add(Actor);
            Capture->bCaptureEveryFrame = true;
            Capture->bCaptureOnMovement = false;
            Capture->RegisterComponent();
            Warm.Add(Eye);
        }
    }
    PlaceMs = (FPlatformTime::Seconds() - Start) * 1000.;
    GlowCards = Cards;
    int32 RuleCarried = 0;
    for (const FStand& Each : Stands) RuleCarried += Each.Need > 0 ? 1 : 0;

    const FString Result = FString::Printf(TEXT("state=on at=(%.0f,%.0f,%.1f) yaw=%.0f on_lot=%d dressing=%s modules=%d walls=%d floors=%d pillars=%d glow_cards=%d kinds:%s bomb=%d box_x=(%.0f,%.0f) box_y=(%.0f,%.0f) box_z=(%.0f,%.0f) lot_free_south=%.0f lot_free_north=%.0f lot_free_back=%.0f lot_free_street=%.0f ground_samples=%d ground_low=%.1f ground_mid=%.1f ground_high=%.1f front_ground=%.1f slab_tiles=%d clear_ms=%.1f preload_ms=%.1f place_ms=%.1f skin_boxes=%d dark_cards=%d warm_in_view=%d warm_frames=%d street_rubble_s=%.0f warm_capture=%d collapse=%d collapse_delay_s=%.2f..%.2f collapse_per_s=%.1f carried_by_rule=%d top_storey=%d sink_until_under=%d hang_margin=%.0f hang_sweep=%d hang_keeps_body=%d road_s=%.1f..%.1f roadways=%d clock_substeps=%d crumbs_per_rubble=%d hang_then_goes=%d road_going=%d go_s=%.2f go_mounds=%d"),
        Origin.X, Origin.Y, Origin.Z, Yaw, bOnLot ? 1 : 0, *DressingNow.ToString(), Cells.Num(), Walls, Floors, Pillars, Cards, *Table, Bomb ? 1 : 0,
        Outer.Min.X, Outer.Max.X, Outer.Min.Y, Outer.Max.Y, Outer.Min.Z, Outer.Max.Z,
        Outer.Min.X - Lot.Min.X, Lot.Max.X - Outer.Max.X, Outer.Min.Y - Lot.Min.Y, Lot.Max.Y - Outer.Max.Y,
        Under.Num(), GroundLow, GroundMid, GroundHigh, EntranceGround, Tiles, ClearMs, PreloadMs, PlaceMs,
        Boxes, Dark, Settings->bWarmSpawn && Settings->bWarmInView ? 1 : 0, WarmTicks, Settings->StreetRubbleSeconds, Settings->bWarmSpawn && Settings->bWarmCapture ? 1 : 0,
        Settings->bCollapse ? 1 : 0, Settings->CollapseDelay, Settings->CollapseDelayTop, Settings->CollapsePerSecond, RuleCarried, TopStorey, Settings->bSinkUntilUnder ? 1 : 0,
        Settings->bCollapse ? Settings->HangMargin : 0.f, Settings->bCollapse ? Settings->HangSweep : 0, Settings->bCollapse && Settings->HangSweep > 0 && Settings->bHangKeepsBody ? 1 : 0,
        Settings->StreetRubbleSeconds > 0.f && Settings->Roadways.Num() > 0 ? Settings->RoadSeconds : 0.f, Settings->RoadSecondsSeen, Settings->Roadways.Num(), Settings->bClockSubsteps ? 1 : 0, Settings->CrumbsPerRubble, Settings->bCollapse && Settings->HangSweep > 0 && Settings->bHangThenGoes ? 1 : 0,
        Settings->RoadGoing, Settings->RoadGoDelay + Settings->RoadGoSeconds, Settings->RoadCrumbs);
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK %s"), *Result);
    return Result;
}

FString UPalmPackBlock::RemoveBlock(const TCHAR* Reason)
{
    if (UPalmHotelNew* New = UPalmHotelNew::Of(GetWorld())) New->Clear();
    int32 Gone = 0;
    for (const FRubble& Entry : Rubble)
        if (AActor* Actor = Entry.Actor.Get()) { Actor->Destroy(); ++Gone; }
    Rubble.Reset();
    for (const FBombField& Field : Fields)
        if (AActor* Actor = Field.Actor.Get()) Actor->Destroy();
    Fields.Reset();
    Kicks.Reset();
    Stands.Reset();
    HangCursor = 0;
    CollapseQueued = 0;
    bSupportDirty = false;
    for (const TWeakObjectPtr<AActor>& Burst : WarmBursts)
        if (AActor* Actor = Burst.Get()) Actor->Destroy();
    WarmBursts.Reset();
    for (const TWeakObjectPtr<AActor>& Sample : Warm)
        if (AActor* Actor = Sample.Get()) Actor->Destroy();
    Warm.Reset();
    for (const TWeakObjectPtr<AActor>& Module : ModuleActors)
        if (AActor* Actor = Module.Get()) Actor->Destroy();
    ModuleActors.Reset();
    if (AActor* Crumbs = CrumbHolder.Get()) Crumbs->Destroy();
    CrumbHolder.Reset();
    CrumbKinds.Reset();
    bCrumbsTried = false;
    CrumbsLaid = CrumbsLying = CrumbsNoGround = 0;
    if (AActor* Going = GoHolder.Get()) Going->Destroy();
    GoHolder.Reset();
    GoKinds.Reset();
    GoDusts.Reset();
    GoCrumbs.Reset();
    GoDustSystem = nullptr;
    bGoTried = false;
    GoMoundsLying = GoWarmRounds = 0;
    GoUnder = 0;
    GoTookMax = GoTookSum = 0.;
    if (Block) { Block->Destroy(); Block = nullptr; }
    if (Slab) { Slab->Destroy(); Slab = nullptr; }
    const bool bWasOnLot = bOnLot;
    bPlaced = bOnLot = false;
    CarpetTiles = GlowCards = SkinBoxes = DarkCards = 0;
    const FString Result = FString::Printf(TEXT("state=off reason=%s removed_rubble_actors=%d lot_stays_cleared=%d"), Reason, Gone, bWasOnLot && UPalmHotel::IsLotClear(GetWorld()) ? 1 : 0);
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK %s"), *Result);
    return Result;
}

int32 UPalmPackBlock::LivePieces() const
{
    int32 Count = 0;
    for (const FRubble& Entry : Rubble)
        if (Entry.FrozenTick < 0 && Entry.Actor.IsValid()) Count += Entry.LiveCount;
    return Count;
}

int32 UPalmPackBlock::FrozenPieces() const
{
    int32 Count = 0;
    for (const FRubble& Entry : Rubble)
        if (Entry.FrozenTick >= 0 && Entry.Actor.IsValid()) Count += FMath::Max(0, Entry.Pieces - Entry.SunkPieces);
    return Count;
}

void UPalmPackBlock::Adopt(AActor* Fractured, const UActorComponent* Module, int32 BlastIndex)
{
    FRubble& Entry = Rubble.AddDefaulted_GetRef();
    Entry.Actor = Fractured;
    Entry.Blast = BlastIndex;
    Entry.Born = RubbleClock();
    Entry.Role = RoleWall.ToString();
    if (Module)
        for (const FName& Tag : Module->ComponentTags)
            if (Tag.ToString().StartsWith(TEXT("Role."))) Entry.Role = Tag.ToString().RightChop(5);

    UPalmPackPaint::DressLike(Fractured, Module);
    TInlineComponentArray<UGeometryCollectionComponent*> Found(Fractured);
    for (UGeometryCollectionComponent* Part : Found)
    {

        Part->OnChaosBreakEvent.Clear();
        Part->SetNotifyBreaks(false);
        Entry.Parts.Add(Part);
        Entry.Pieces += PiecesOf(Part);
    }
    Entry.LiveCount = Entry.Pieces;
}

void UPalmPackBlock::SetState(const FRubble& Entry, bool bStill) const
{

    for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
        if (UGeometryCollectionComponent* Part = Weak.Get())
        {
            UUniformInteger* State = NewObject<UUniformInteger>(GetTransientPackage());
            State->SetUniformInteger(int32(bStill ? EObjectStateTypeEnum::Chaos_Object_Static : EObjectStateTypeEnum::Chaos_Object_Dynamic));
            Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, State);
        }
}

void UPalmPackBlock::Freeze(FRubble& Entry)
{
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    if (Settings->FreezeMode == 2)
    {

        for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
            if (UGeometryCollectionComponent* Part = Weak.Get()) Part->DestroyPhysicsState();
        Entry.bGhost = true;
    }
    else SetState(Entry, true);
    Entry.FrozenTick = Ticks;
    Entry.FrozenAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.;
    Entry.bStreetDone = false;
    Entry.bRoadDone = false;
    Entry.RoadSeenCounted = 0;
    ScatterCrumbs(Entry);
}

void UPalmPackBlock::ScatterCrumbs(FRubble& Entry)
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    if (Settings->CrumbsPerRubble <= 0 || Entry.bCrumbed || !bPlaced || Entry.Last.Num() == 0) return;
    UWorld* World = GetWorld();
    if (!World) return;
    Entry.bCrumbed = true;
    if (!bCrumbsTried)
    {
        bCrumbsTried = true;
        CrumbRandom.Initialize(1977);
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transient;
        AActor* Holder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
        FString Names;
        if (Holder)
        {
            USceneComponent* Root = NewObject<USceneComponent>(Holder);
            Root->SetMobility(EComponentMobility::Movable);
            Holder->SetRootComponent(Root);
            Root->RegisterComponent();
            Holder->Tags.Add(TEXT("PalmHotelBlockCrumbs"));
            for (const FString& Path : Settings->CrumbMeshes)
            {
                UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
                if (!Mesh) continue;
                const FBox Bounds = Mesh->GetBoundingBox();
                const FVector Size = Bounds.GetSize();
                const double Largest = FMath::Max3(Size.X, Size.Y, Size.Z);
                if (Largest < 1.) continue;
                UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(Holder);
                Part->SetMobility(EComponentMobility::Movable);
                Part->SetStaticMesh(Mesh);
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetGenerateOverlapEvents(false);
                Part->SetCanEverAffectNavigation(false);
                Part->SetCastShadow(Settings->bCrumbShadows);
                Part->bAffectDistanceFieldLighting = false;
                Part->SetupAttachment(Root);
                Part->RegisterComponent();
                Dress(Part, TEXT("Crumb"), DressingNow);
                FCrumbKind Kind;
                Kind.Part = Part;
                Kind.Largest = Largest;
                Kind.Bottom = Bounds.Min.Z;
                CrumbKinds.Add(Kind);
                Names += FString::Printf(TEXT(" %s=%.0fx%.0fx%.0f/%d"), *Mesh->GetName().Right(3), Size.X, Size.Y, Size.Z, Mesh->GetStaticMaterials().Num());
            }
            CrumbHolder = Holder;
        }
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_CRUMBS meshes=%d of=%d per_rubble=%d most=%d size_cm=%.0f..%.0f reach_cm=%.0f low_cm=%.0f on_lot_only=%d shadows=%d box_cm/materials:%s"),
            CrumbKinds.Num(), Settings->CrumbMeshes.Num(), Settings->CrumbsPerRubble, Settings->MaxCrumbs, Settings->CrumbSizeMin, Settings->CrumbSizeMax, Settings->CrumbReach, Settings->CrumbLow,
            Settings->bCrumbsOnLotOnly ? 1 : 0, Settings->bCrumbShadows ? 1 : 0, *Names);
    }
    if (CrumbKinds.Num() == 0) return;
    const int32 MostEach = FMath::Max(1, Settings->MaxCrumbs / CrumbKinds.Num());
    const FCollisionObjectQueryParams Ground(ECC_WorldStatic);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PalmBlockCrumb), false);
    auto OnLot = [Settings](double X, double Y) { return X >= Settings->LotMin.X && X <= Settings->LotMax.X && Y >= Settings->LotMin.Y && Y <= Settings->LotMax.Y; };
    int32 Made = 0;
    for (int32 Try = 0; Try < Settings->CrumbsPerRubble * 4 && Made < Settings->CrumbsPerRubble; ++Try)
    {
        const int32 Piece = CrumbRandom.RandRange(0, Entry.Last.Num() - 1);
        const double Turn = CrumbRandom.FRandRange(0.f, 2.f * UE_PI), Away = CrumbRandom.FRandRange(.25f, 1.f) * Settings->CrumbReach;
        const float Spin = CrumbRandom.FRandRange(0.f, 360.f), Want = CrumbRandom.FRandRange(FMath::Min(Settings->CrumbSizeMin, Settings->CrumbSizeMax), FMath::Max(Settings->CrumbSizeMin, Settings->CrumbSizeMax));
        const int32 KindIndex = CrumbRandom.RandRange(0, CrumbKinds.Num() - 1);
        const FVector Squash(CrumbRandom.FRandRange(.8f, 1.2f), CrumbRandom.FRandRange(.8f, 1.2f), CrumbRandom.FRandRange(.7f, 1.1f));
        if (Entry.Gone.IsValidIndex(Piece) && Entry.Gone[Piece]) continue;
        const FVector& Place = Entry.Last[Piece];
        if (Place.Z > Origin.Z + Settings->CrumbLow) continue;
        const double X = Place.X + FMath::Cos(Turn) * Away, Y = Place.Y + FMath::Sin(Turn) * Away;
        if (Settings->bCrumbsOnLotOnly && !(OnLot(Place.X, Place.Y) && OnLot(X, Y))) continue;
        bool bRoad = false;
        for (const FPalmBlockRoad& Road : Settings->Roadways) bRoad = bRoad || (X >= Road.Min.X && X <= Road.Max.X && Y >= Road.Min.Y && Y <= Road.Max.Y);
        if (bRoad) continue;

        FHitResult Hit;
        if (!World->LineTraceSingleByObjectType(Hit, FVector(X, Y, Origin.Z + 60.), FVector(X, Y, Origin.Z - 90.), Ground, Query) || Hit.bStartPenetrating || Hit.ImpactPoint.Z > Origin.Z + 25.)
        {
            ++CrumbsNoGround;
            continue;
        }
        FCrumbKind& Kind = CrumbKinds[KindIndex];
        UInstancedStaticMeshComponent* Part = Kind.Part.Get();
        if (!Part) continue;
        const double Scale = double(Want) / Kind.Largest;
        const FTransform Where(FRotator(0., Spin, 0.), FVector(X, Y, Hit.ImpactPoint.Z - Kind.Bottom * Scale * Squash.Z - double(Want) * Settings->CrumbSink), Squash * Scale);
        if (Kind.Count < MostEach)
        {
            Part->AddInstance(Where, true);
            ++Kind.Count;
            ++CrumbsLying;
        }
        else
        {
            Part->UpdateInstanceTransform(Kind.Cursor % Kind.Count, Where, true, true, true);
            ++Kind.Cursor;
        }
        ++Made;
        ++CrumbsLaid;
    }
}

bool UPalmPackBlock::GoInView(const FVector& Place) const
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);
    if (!Camera) return false;
    const FVector To = Place - Camera->GetCameraLocation();
    const double Far = To.Size();
    if (Far > double(Settings->RoadViewFar)) return false;
    return Far < 1. || FVector::DotProduct(To / Far, Camera->GetCameraRotation().Vector()) >= FMath::Cos(FMath::DegreesToRadians(double(FMath::Clamp(Settings->RoadViewAngle, 0.f, 180.f))));
}

bool UPalmPackBlock::GoReady()
{

    if (bGoTried) return GoHolder.IsValid();
    bGoTried = true;
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    UWorld* World = GetWorld();
    if (!World || Settings->RoadGoing <= 0) return false;
    GoRandom.Initialize(2026);
    FActorSpawnParameters Params;
    Params.ObjectFlags |= RF_Transient;
    AActor* Holder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
    if (!Holder) return false;
    USceneComponent* Root = NewObject<USceneComponent>(Holder);
    Root->SetMobility(EComponentMobility::Movable);
    Holder->SetRootComponent(Root);
    Root->RegisterComponent();
    Holder->Tags.Add(TEXT("PalmHotelBlockGoing"));
    GoDustSystem = Settings->RoadDustMost > 0 && !Settings->RoadDustSystem.IsEmpty() ? LoadObject<UParticleSystem>(nullptr, *Settings->RoadDustSystem) : nullptr;
    for (int32 Index = 0; GoDustSystem && Index < FMath::Clamp(Settings->RoadDustMost, 0, 16); ++Index)
    {
        UParticleSystemComponent* Part = NewObject<UParticleSystemComponent>(Holder);
        Part->bAutoActivate = false;
        Part->bAutoDestroy = false;
        Part->SetTemplate(GoDustSystem);

        Part->bOverrideLODMethod = true;
        Part->LODMethod = PARTICLESYSTEMLODMETHOD_DirectSet;
        Part->SetCanEverAffectNavigation(false);
        Part->CastShadow = false;
        Part->SetVisibleInRayTracing(false);
        Part->SetupAttachment(Root);
        Part->RegisterComponent();
        Part->SetLODLevel(0);
        FGoDust Dust;
        Dust.Part = Part;
        GoDusts.Add(Dust);
    }
    for (int32 Index = 0; Settings->RoadCrumbs > 0 && Index < Settings->CrumbMeshes.Num(); ++Index)
    {
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Settings->CrumbMeshes[Index]);
        if (!Mesh) continue;
        const FBox Bounds = Mesh->GetBoundingBox();
        const FVector Size = Bounds.GetSize();
        const double Largest = FMath::Max3(Size.X, Size.Y, Size.Z);
        if (Largest < 1.) continue;
        UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(Holder);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetStaticMesh(Mesh);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(Settings->bCrumbShadows);
        Part->bAffectDistanceFieldLighting = false;
        Part->SetupAttachment(Root);
        Part->RegisterComponent();
        Dress(Part, TEXT("Crumb"), DressingNow);
        FCrumbKind Kind;
        Kind.Part = Part;
        Kind.Largest = Largest;
        Kind.Bottom = Bounds.Min.Z;
        Kind.Cursor = int32(FMath::Clamp(Size.Z, 1., 100000.));
        Kind.Middle = Bounds.GetCenter();
        GoKinds.Add(Kind);
    }
    GoHolder = Holder;
    UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_GOING ready dust_system=%d dust_pool=%d mound_meshes=%d of=%d going=%d over_s=%.2f+%.2f dust_scale_per_m=%.2f dust_age_s=%.2f dust_s=%.2f mounds_per_piece=%d mound_size=%.2f mounds_lie_s=%.0f..%.0f"),
        GoDustSystem ? 1 : 0, GoDusts.Num(), GoKinds.Num(), Settings->CrumbMeshes.Num(), Settings->RoadGoing, Settings->RoadGoDelay, Settings->RoadGoSeconds, Settings->RoadDustScale,
        Settings->RoadDustAge, Settings->RoadDustSeconds, Settings->RoadCrumbs, Settings->RoadCrumbSize, Settings->RoadCrumbSeconds, Settings->RoadCrumbSecondsSeen);
    return true;
}

void UPalmPackBlock::GoTouched(UInstancedStaticMeshComponent* Part)
{

    if (!Part) return;
    Part->UpdateBounds();
    Part->MarkRenderStateDirty();
}

bool UPalmPackBlock::GoPuff(const FVector& At, float Scale, bool bWarm, double GameNow)
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    for (int32 Try = 0; Try < GoDusts.Num(); ++Try)
    {
        FGoDust& Dust = GoDusts[(GoDustCursor + Try) % GoDusts.Num()];
        UParticleSystemComponent* Part = Dust.Part.Get();
        if (!Part || GameNow < Dust.FreeAt) continue;
        GoDustCursor = (GoDustCursor + Try + 1) % GoDusts.Num();
        Part->SetWorldLocation(At);
        Part->SetWorldScale3D(FVector(double(Scale)));
        Part->ActivateSystem(true);
        Part->SetLODLevel(0);

        const float Age = bWarm ? 0.f : FMath::Clamp(Settings->RoadDustAge, 0.f, 2.f);
        if (Part->IsActive() && Part->EmitterInstances.Num() > 0)
        {
            Part->KillParticlesForced();
            if (Age > 0.f)
            {
                const bool bSaved = Part->bSkipUpdateDynamicDataDuringTick;
                Part->bSkipUpdateDynamicDataDuringTick = true;
                Part->bWarmingUp = true;
                Part->ResetBurstLists();
                for (float Played = 0.f; Played < Age; Played += .032f) Part->TickComponent(.032f, LEVELTICK_All, nullptr);
                Part->bWarmingUp = false;
                Part->bSkipUpdateDynamicDataDuringTick = bSaved;
            }
        }
        Dust.OffAt = GameNow + double(bWarm ? .2f : FMath::Max(.05f, Settings->RoadDustSeconds));
        Dust.FreeAt = Dust.OffAt + double(bWarm ? .1f : FMath::Max(0.f, Settings->RoadDustLife));
        Dust.bWarm = bWarm;
        return true;
    }
    return false;
}

int32 UPalmPackBlock::GoMounds(const FVector& Middle, double Reach, double Largest, double RoadZ, int32 Count, bool bWarm, double GameNow)
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    int32 Made = 0;
    for (int32 Each = 0; Each < Count && GoKinds.Num() > 0; ++Each)
    {
        const int32 KindIndex = bWarm ? Each % GoKinds.Num() : GoRandom.RandRange(0, GoKinds.Num() - 1);
        const double Turn = GoRandom.FRandRange(0.f, 2.f * UE_PI), Away = double(GoRandom.FRandRange(0.f, 1.f)) * Reach;
        const float Spin = GoRandom.FRandRange(0.f, 360.f);
        const double Want = bWarm ? Largest : FMath::Clamp(Largest * double(Settings->RoadCrumbSize) * double(GoRandom.FRandRange(.75f, 1.25f)), 25., 170.);
        const FVector Squash(GoRandom.FRandRange(.8f, 1.2f), GoRandom.FRandRange(.8f, 1.2f), GoRandom.FRandRange(.45f, .8f));
        FCrumbKind& Kind = GoKinds[KindIndex];
        UInstancedStaticMeshComponent* Part = Kind.Part.Get();
        if (!Part) continue;
        const double Scale = Want / Kind.Largest;
        FGoCrumb Crumb;
        Crumb.Kind = KindIndex;
        Crumb.Height = float(double(Kind.Cursor) * Scale * Squash.Z);

        const FVector Own = FRotator(0., Spin, 0.).RotateVector(FVector(Kind.Middle.X * Scale * Squash.X, Kind.Middle.Y * Scale * Squash.Y, 0.));
        Crumb.Where = FTransform(FRotator(0., Spin, 0.), FVector(Middle.X + FMath::Cos(Turn) * Away - Own.X, Middle.Y + FMath::Sin(Turn) * Away - Own.Y, bWarm ? Middle.Z : RoadZ - Kind.Bottom * Scale * Squash.Z - double(Crumb.Height) * .08), Squash * Scale);
        Crumb.Laid = GameNow;
        Crumb.bLying = true;
        Crumb.bWarm = bWarm;
        int32 Slot = INDEX_NONE;
        for (int32 Index = 0; Index < GoCrumbs.Num() && Slot == INDEX_NONE; ++Index)
            if (!GoCrumbs[Index].bLying && GoCrumbs[Index].Kind == KindIndex) Slot = Index;
        if (Slot != INDEX_NONE)
        {
            Crumb.Instance = GoCrumbs[Slot].Instance;
            Part->UpdateInstanceTransform(Crumb.Instance, Crumb.Where, true, true, true);
            GoCrumbs[Slot] = Crumb;
            GoTouched(Part);
        }
        else if (GoCrumbs.Num() < FMath::Clamp(Settings->RoadCrumbsMost, 0, 400))
        {
            Crumb.Instance = Part->AddInstance(Crumb.Where, true);
            if (Crumb.Instance == INDEX_NONE) continue;
            GoCrumbs.Add(Crumb);
            GoTouched(Part);
        }
        else
        {
            ++GoMoundsNone;
            continue;
        }
        ++GoMoundsLying;
        ++Made;
    }
    return Made;
}

void UPalmPackBlock::GoBegin(FRubble& Entry, const TArray<int32>& Going, const TArray<int32>& Seen, double Now, double GameNow)
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    UWorld* World = GetWorld();
    GoReady();
    Entry.bGoSlow = true;
    Entry.GoPieces = Going;
    Entry.GoSpeed.Reset();
    Entry.GoFrom.Reset();
    const FCollisionObjectQueryParams Ground(ECC_WorldStatic);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PalmBlockGoing), false);
    struct FSeen { FVector Middle; double Width, Narrow, RoadZ; };
    TArray<FSeen> Shown;
    float Slowest = 1.e9f, Fastest = 0.f;
    for (const int32 Piece : Going)
    {
        const FVector& Place = Entry.Last[Piece];
        const float Half = Entry.PlaceSize.IsValidIndex(Piece) ? Entry.PlaceSize[Piece] : 60.f;
        FBox Box(Place - FVector(double(Half)), Place + FVector(double(Half)));
        if (Entry.PlacePart.IsValidIndex(Piece) && Entry.PlaceBone.IsValidIndex(Piece) && Entry.Parts.IsValidIndex(Entry.PlacePart[Piece]))
            if (UGeometryCollectionComponent* Part = Entry.Parts[Entry.PlacePart[Piece]].Get())
            {
                FBox Own;
                if (PieceBox(Part, Entry.PlaceBone[Piece], Own) && Own.IsValid) Box = Own;
            }

        double RoadZ = FMath::Min(Origin.Z - 15., Box.Min.Z);
        FHitResult Hit;
        if (World && World->LineTraceSingleByObjectType(Hit, FVector(Place.X, Place.Y, Origin.Z + 60.), FVector(Place.X, Place.Y, Origin.Z - 150.), Ground, Query) && !Hit.bStartPenetrating && Hit.ImpactPoint.Z <= Origin.Z + 25.)
            RoadZ = Hit.ImpactPoint.Z;
        const double Way = FMath::Clamp(Box.Max.Z - RoadZ + 8., 20., 500.);
        const float Speed = float(Way / double(FMath::Max(.2f, Settings->RoadGoSeconds)));
        Entry.GoSpeed.Add(Speed);
        Entry.GoFrom.Add(float(Place.Z));
        Slowest = FMath::Min(Slowest, Speed);
        Fastest = FMath::Max(Fastest, Speed);
        if (Seen.Contains(Piece))
        {
            const FVector Size = Box.GetSize();
            Shown.Add({FVector(Box.GetCenter().X, Box.GetCenter().Y, RoadZ), FMath::Max(Size.X, Size.Y), FMath::Min(Size.X, Size.Y), RoadZ});
        }
    }
    Entry.GoKickAt = Now + double(FMath::Max(0.f, Settings->RoadGoDelay));
    Entry.GoKicked = -1.;
    Entry.GoKicks = 0;
    Entry.GoSent = 0;
    Entry.GoBegan = Now;
    Entry.GoBeganGame = GameNow;
    Entry.bGoUnder = false;
    Shown.Sort([](const FSeen& A, const FSeen& B) { return A.Width > B.Width; });

    int32 Puffs = 0, Mounds = 0;
    FVector Middle = FVector::ZeroVector;
    for (const FSeen& Each : Shown) Middle += Each.Middle;
    if (Shown.Num() > 0) Middle /= double(Shown.Num());
    double Spread = 0.;
    for (const FSeen& Each : Shown) Spread = FMath::Max(Spread, FVector::Dist2D(Each.Middle, Middle) + .5 * Each.Width);
    if (Shown.Num() > 0)
    {
        if (GoPuff(Middle + FVector(0., 0., 10.), FMath::Clamp(Settings->RoadDustScale * float(2. * Spread) * .01f, Settings->RoadDustScaleMin, 1.5f), false, GameNow)) ++Puffs;
        else ++GoPuffsNone;
        if (Shown.Num() >= 3 && Spread > 250.)
        {
            if (GoPuff(Shown[0].Middle + FVector(0., 0., 10.), FMath::Clamp(Settings->RoadDustScale * float(Shown[0].Width) * .01f, Settings->RoadDustScaleMin, 1.f), false, GameNow)) ++Puffs;
            else ++GoPuffsNone;
        }
    }
    for (const FSeen& Each : Shown)
        Mounds += GoMounds(Each.Middle, .3 * Each.Narrow, Each.Width, Each.RoadZ, Settings->RoadCrumbs, false, GameNow);
    GoSlowPieces += Going.Num();
    ++GoSlowRubble;
    GoLastAt = Middle;
    GoLastPuffs = Puffs;
    GoPuffs += Puffs;
    GoMoundsLaid += Mounds;
    UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_GOING pieces=%d in_his_view=%d go down at an even pace: dust=%d mounds=%d after_s=%.2f over_s=%.2f pace_cm_s=%.0f..%.0f since_placed=%d puffs=%d no_puff_free=%d mounds_lying=%d at=(%.0f,%.0f) spread_cm=%.0f"),
        Going.Num(), Seen.Num(), Puffs, Mounds, Settings->RoadGoDelay, Settings->RoadGoSeconds, Slowest, Fastest, GoSlowPieces, GoPuffs, GoPuffsNone, GoMoundsLying, Middle.X, Middle.Y, Spread);
}

void UPalmPackBlock::GoEnd(FRubble& Entry)
{
    for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
        if (UGeometryCollectionComponent* Part = Weak.Get()) Part->SetEnableGravity(true);
    Entry.bGoSlow = false;
    Entry.GoPieces.Reset();
    Entry.GoSpeed.Reset();
    Entry.GoFrom.Reset();
    Entry.GoKickAt = Entry.GoKicked = -1.;
    Entry.GoKicks = 0;
}

void UPalmPackBlock::TendGoing()
{
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    if (Settings->RoadGoing <= 0) return;
    UWorld* World = GetWorld();
    if (!World) return;
    const double GameNow = World->GetTimeSeconds();

    if (bPlaced && GoWarmRounds < 2 && Ticks - PlacedTick >= FMath::Max(1, Settings->WarmGlassTick) * (GoWarmRounds == 0 ? 1 : 4) + 2)
    {
        ++GoWarmRounds;
        const bool bHave = GoReady();
        int32 Drawn = 0;
        const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(World, 0);
        if (bHave && Settings->bRoadDustWarm && Camera)
        {
            const FVector At = Camera->GetCameraLocation() + Camera->GetCameraRotation().Vector() * Settings->WarmGlassAhead;
            if (GoPuff(At, .0004f, true, GameNow)) ++Drawn;
            Drawn += GoMounds(At, 0., .05, At.Z, GoKinds.Num(), true, GameNow);
        }
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_GOING warm round=%d drawn=%d (the dust and one mound of every mesh, too small to see, so that their pipelines exist before the first piece goes) camera=%d tick=%d"),
            GoWarmRounds, Drawn, Camera ? 1 : 0, Ticks - PlacedTick);
    }

    if (Rubble.Num() > 0)
    {
        const double Now = RubbleClock();
        for (FRubble& Entry : Rubble)
        {
            if (!Entry.bGoSlow || Entry.GoKickAt < 0. || Now < Entry.GoKickAt || Entry.FrozenTick < 0) continue;
            for (int32 Each = 0; Each < Entry.GoPieces.Num(); ++Each)
            {
                const int32 Piece = Entry.GoPieces[Each];
                if (!Entry.PlacePart.IsValidIndex(Piece) || !Entry.PlaceBone.IsValidIndex(Piece) || !Entry.Parts.IsValidIndex(Entry.PlacePart[Piece]) || !Entry.GoSpeed.IsValidIndex(Each)) continue;
                if (UGeometryCollectionComponent* Part = Entry.Parts[Entry.PlacePart[Piece]].Get())
                    Part->ApplyLinearVelocity(Entry.PlaceBone[Piece], FVector(0., 0., -double(Entry.GoSpeed[Each])));
            }
            Entry.GoKickAt = -1.;
            Entry.GoKicked = Now;
            Entry.GoKicks = 1;
            Entry.GoSent = 1;
        }

        for (FRubble& Entry : Rubble)
        {
            if (!Entry.bGoSlow || Entry.bGoUnder || Entry.GoKicks == 0 || Entry.FrozenTick < 0 || Entry.GoPieces.Num() == 0) continue;
            TArray<FVector> Places;
            for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                if (UGeometryCollectionComponent* Part = Weak.Get()) PiecePlaces(Part, Places);
            bool bAll = Places.Num() == Entry.Last.Num();
            for (int32 Each = 0; bAll && Each < Entry.GoPieces.Num(); ++Each)
                bAll = Places.IsValidIndex(Entry.GoPieces[Each]) && Entry.GoSpeed.IsValidIndex(Each) && Entry.GoFrom.IsValidIndex(Each)
                    && double(Entry.GoFrom[Each]) - Places[Entry.GoPieces[Each]].Z >= double(Entry.GoSpeed[Each]) * double(FMath::Max(.2f, Settings->RoadGoSeconds));
            if (!bAll) continue;
            Entry.bGoUnder = true;
            ++GoUnder;
            GoTookMax = FMath::Max(GoTookMax, GameNow - Entry.GoBeganGame);
            GoTookSum += GameNow - Entry.GoBeganGame;
            UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_GOING under the road: pieces=%d took_s=%.2f on_the_blocks_clock_s=%.2f wanted_s=%.2f sent=%d since_placed: rubble=%d longest_s=%.2f mean_s=%.2f"),
                Entry.GoPieces.Num(), GameNow - Entry.GoBeganGame, Now - Entry.GoBegan, Settings->RoadGoDelay + Settings->RoadGoSeconds, int32(Entry.GoSent), GoUnder, GoTookMax, GoTookSum / double(GoUnder));
        }
    }

    for (FGoDust& Dust : GoDusts)
        if (Dust.OffAt >= 0. && GameNow >= Dust.OffAt)
        {
            if (UParticleSystemComponent* Part = Dust.Part.Get())
            {
                Part->DeactivateSystem();
                if (Dust.bWarm) Part->KillParticlesForced();
            }
            Dust.OffAt = -1.;
        }

    if (GoMoundsLying > 0)
        for (FGoCrumb& Crumb : GoCrumbs)
        {
            if (!Crumb.bLying || !GoKinds.IsValidIndex(Crumb.Kind)) continue;
            UInstancedStaticMeshComponent* Part = GoKinds[Crumb.Kind].Part.Get();
            const double Age = GameNow - Crumb.Laid;
            bool bGone = !Part || (Crumb.bWarm && Age >= .5);
            if (!bGone && !Crumb.bWarm && Crumb.SinkFrom < 0. && Age >= double(Settings->RoadCrumbSeconds) && Ticks % 6 == 1)
            {
                if (!GoInView(Crumb.Where.GetLocation())) bGone = true;
                else if (Age >= double(FMath::Max(Settings->RoadCrumbSeconds, Settings->RoadCrumbSecondsSeen))) Crumb.SinkFrom = GameNow;
            }
            if (!bGone && Crumb.SinkFrom >= 0.)
            {
                const double Share = (GameNow - Crumb.SinkFrom) / 1.5;
                if (Share >= 1.) bGone = true;
                else
                {
                    FTransform Lower = Crumb.Where;
                    Lower.AddToTranslation(FVector(0., 0., -Share * (double(Crumb.Height) + 6.)));
                    Part->UpdateInstanceTransform(Crumb.Instance, Lower, true, true, true);
                    GoTouched(Part);
                }
            }
            if (bGone)
            {
                if (Part)
                {
                    Part->UpdateInstanceTransform(Crumb.Instance, FTransform(FRotator::ZeroRotator, FVector(Origin.X, Origin.Y, Origin.Z - 6000.), FVector(.001)), true, true, true);
                    GoTouched(Part);
                }
                Crumb.bLying = false;
                Crumb.SinkFrom = -1.;
                --GoMoundsLying;
            }
        }
}

double UPalmPackBlock::RubbleClock() const
{

    const UWorld* World = GetWorld();
    return GetDefault<UPalmHotelBlockSettings>()->FreezeClock == 0 && World ? World->GetTimeSeconds() : SimClock;
}

bool UPalmPackBlock::FreezeOldest(double MinAge, int32 NotOfBlast)
{
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const double Now = RubbleClock();
    for (FRubble& Entry : Rubble)
    {
        if (Entry.FrozenTick >= 0 || !Entry.Actor.IsValid() || Entry.Blast == NotOfBlast) continue;
        const double Age = Now - Entry.Born;
        if (Age < MinAge) continue;

        if (Settings->FreezeForcedFall >= 0.f && Age < Settings->FreezeMaxAge
            && (Settings->FreezeForcedFall > 0.f ? Entry.Fall > Settings->FreezeForcedFall : Entry.Quiet < 1))
        {
            ++PassedOver;
            continue;
        }
        Freeze(Entry);
        ++FrozenByForce;
        return true;
    }
    return false;
}

int32 UPalmPackBlock::WakeWaiting(FRubble& Entry)
{
    for (const FBox& Room : Entry.Waiting)
    {

        const FVector Middle(Room.GetCenter().X, Room.GetCenter().Y, Room.Max.Z - 300.);

        const UPalmHotelBlockSettings* Rule = GetDefault<UPalmHotelBlockSettings>();
        const float Reach = Rule->bCollapse && Rule->HangMargin > 0.f ? FMath::Max(470.f, float(.5 * FVector2D(Room.GetSize().X, Room.GetSize().Y).Size()) + 20.f) : 470.f;
        for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
            if (UGeometryCollectionComponent* Part = Weak.Get())
            {
                URadialIntMask* Mask = NewObject<URadialIntMask>(GetTransientPackage());
                Mask->SetRadialIntMask(Reach, Middle, int32(EObjectStateTypeEnum::Chaos_Object_Dynamic), int32(EObjectStateTypeEnum::Chaos_Object_Static),
                    ESetMaskConditionType::Field_Set_IFF_NOT_Interior);
                Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, Mask);
            }
    }
    Entry.Waiting.Reset();
    Entry.WaitPieces = 0;
    Entry.FrozenTick = -1;

    Entry.LiveCount = Entry.Pieces;
    Entry.Born = RubbleClock();
    Entry.Quiet = 0;
    Entry.Fall = 1.e9;
    if (Entry.bTickOff)
    {
        for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
            if (UGeometryCollectionComponent* Part = Weak.Get()) Part->SetComponentTickEnabled(true);
        if (AActor* Actor = Entry.Actor.Get()) Actor->SetActorTickEnabled(true);
        Entry.bTickOff = false;
    }
    Woken += Entry.Pieces;
    return Entry.Pieces;
}

bool UPalmPackBlock::BreakModule(UStaticMeshComponent* Module, int32 KindIndex, int32 BlastIndex, bool bCrumble, UPalmImpactFeedback* Feedback, int32& Glass, TArray<FBox>& FloorsGone, bool bRoomOverAnyKind)
{

    UWorld* World = GetWorld();
    if (!World || !IsValid(Module) || !Kinds.IsValidIndex(KindIndex) || !Kinds[KindIndex].Class) return false;
    const FKind& Kind = Kinds[KindIndex];
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FTransform At = Module->GetComponentTransform();
    AActor* Spawned = World->SpawnActor(Kind.Class, &At, Params);
    if (!Spawned) return false;
    Adopt(Spawned, Module, BlastIndex);
    if (bCrumble)
        for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Rubble.Last().Parts)
            if (UGeometryCollectionComponent* Part = Weak.Get()) Part->CrumbleActiveClusters();
    --Kinds[KindIndex].Standing;
    if (Feedback && Glass < 3 && Kind.Row.Tag == WindowTag)
    {
        Feedback->PropBreak(At.GetLocation(), At.GetUnitAxis(EAxis::Y), 620.f, EPalmDebrisSurface::Glass);
        ++Glass;
    }
    const FBox Tile = Module->Bounds.GetBox();
    if (Kind.Family == 1)
    {
        if (Tile.Max.Z >= Origin.Z + 30.)
            FloorsGone.Add(FBox(FVector(Tile.Min.X, Tile.Min.Y, Tile.Min.Z), FVector(Tile.Max.X, Tile.Max.Y, Tile.Max.Z + 450.)));
    }
    else if (bRoomOverAnyKind)
        FloorsGone.Add(FBox(Tile.Min, FVector(Tile.Max.X, Tile.Max.Y, Tile.Max.Z + 450.)));

    {
        const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
        const double Margin = Settings->bCollapse && bRoomOverAnyKind ? double(FMath::Max(0.f, Settings->HangMargin)) : 0.;
        if (Margin > 0. && Tile.Max.Z >= Origin.Z + 30.)
            FloorsGone.Add(FBox(FVector(Tile.Min.X - Margin, Tile.Min.Y - Margin, Tile.Max.Z - 60.), FVector(Tile.Max.X + Margin, Tile.Max.Y + Margin, Tile.Max.Z + 450.)));
    }
    AActor* Holder = Module->GetOwner();
    if (Holder && Holder != Block && Holder->GetRootComponent() == Module) Holder->Destroy();
    else
    {
        TArray<USceneComponent*> Attached;
        Module->GetChildrenComponents(true, Attached);
        for (USceneComponent* Child : Attached) Child->DestroyComponent();
        Module->DestroyComponent();
    }
    bSupportDirty = true;
    return true;
}

void UPalmPackBlock::DropOver(const TArray<FBox>& FloorsGone, int32 NotOfBlast, int32& Live, FDrop& Out)
{
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    for (int32 Index = Rubble.Num() - 1; Index >= 0 && FloorsGone.Num() > 0; --Index)
    {
        FRubble& Entry = Rubble[Index];
        if (Entry.FrozenTick < 0 || !Entry.Actor.IsValid()) continue;
        int32 Over = 0;
        TArray<int32> Rooms;
        for (const FVector& Place : Entry.Last)
            for (int32 Room = 0; Room < FloorsGone.Num(); ++Room)
                if (FloorsGone[Room].IsInsideOrOn(Place)) { ++Over; Rooms.AddUnique(Room); break; }
        if (Over == 0) continue;
        Out.Dropped += Over;
        if (Entry.bGhost)
        {
            Out.Gone += Entry.Pieces;
            RemovedPieces += Entry.Pieces;
            ++RemovedActors;
            Entry.Actor->Destroy();
            Rubble.RemoveAt(Index);
            continue;
        }
        for (const int32 Room : Rooms) Entry.Waiting.AddUnique(FloorsGone[Room]);
        Entry.WaitPieces += Over;
        while (Live + Entry.WaitPieces > Settings->MaxLivePieces && FreezeOldest(Settings->FreezeForcedAge, NotOfBlast))
        {
            ++Out.FrozenFirst;
            Live = LivePieces();
        }
        if (Live + Entry.WaitPieces > Settings->MaxLivePieces)
        {
            if (Settings->bFallWhenRoom)
            {
                Out.Waits += Over;
                WaitedPieces += Over;
            }
            else
            {
                Out.Hanging += Over;
                Entry.Waiting.Reset();
                Entry.WaitPieces = 0;
            }
            continue;
        }
        const int32 Counted = WakeWaiting(Entry);
        Live += Counted;
        Out.Fall += Counted;
    }

    if (Settings->bCollapse && FloorsGone.Num() > 0)
        for (FRubble& Entry : Rubble)
        {
            if (Entry.FrozenTick >= 0 || !Entry.Actor.IsValid()) continue;
            bool bWoken = false;
            for (const FBox& Room : FloorsGone)
            {
                const FBox Reach = Room.ExpandBy(120.);
                bool bNear = false;
                for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                    if (const UGeometryCollectionComponent* Part = Weak.Get()) bNear |= Part->Bounds.GetBox().Intersect(Reach);
                if (!bNear) continue;
                const FVector Middle(Room.GetCenter().X, Room.GetCenter().Y, Room.Max.Z - 300.);
                for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                    if (UGeometryCollectionComponent* Part = Weak.Get())
                    {
                        URadialIntMask* Mask = NewObject<URadialIntMask>(GetTransientPackage());
                        Mask->SetRadialIntMask(470.f, Middle, int32(EObjectStateTypeEnum::Chaos_Object_Dynamic), int32(EObjectStateTypeEnum::Chaos_Object_Static),
                            ESetMaskConditionType::Field_Set_IFF_NOT_Interior);
                        Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, Mask);
                    }
                bWoken = true;
            }
            if (bWoken)
            {
                Entry.Born = FMath::Max(Entry.Born, RubbleClock() - .5 * double(Settings->FreezeMinAge));
                Entry.Quiet = 0;
                Entry.Fall = 1.e9;
                ++Out.LiveWoken;
            }
        }
}

void UPalmPackBlock::BuildSupport(const TArray<FCell>& Cells, const TArray<UStaticMeshComponent*>& Modules)
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const double Bay = Settings->Bay, High = FMath::Max(1.f, Settings->Storey);
    Stands.Reset();
    Stands.SetNum(Cells.Num());
    TopStorey = 0;
    Collapsed = CollapseWaves = CollapseWaited = CollapseQueued = CollapseSerial = StreetLate = 0;
    CollapseBudget = 0.;
    CollapseClock = RubbleClock();
    bSupportDirty = false;
    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        const FCell& Cell = Cells[Index];
        FStand& Stand = Stands[Index];
        Stand.Module = Modules.IsValidIndex(Index) ? Modules[Index] : nullptr;
        Stand.Kind = Cell.Kind;
        Stand.Family = Cell.Family;
        Stand.Storey = Cell.Family == 1 ? Cell.Level : FMath::FloorToInt32((Cell.Local.Z - Kinds[Cell.Kind].Row.Lift) / High);
        Stand.At = FVector2D(Cell.Local.X, Cell.Local.Y);
        TopStorey = FMath::Max(TopStorey, Stand.Storey);
    }
    for (int32 Index = 0; Index < Stands.Num(); ++Index)
    {
        FStand& Stand = Stands[Index];
        if (Stand.Storey <= 0) continue;
        if (Stand.Family == 1)
        {
            for (int32 Other = 0; Other < Stands.Num(); ++Other)
            {
                const FStand& Low = Stands[Other];
                if (Low.Family == 1 || Low.Storey != Stand.Storey - 1) continue;
                const double Dx = FMath::Abs(Low.At.X - Stand.At.X), Dy = FMath::Abs(Low.At.Y - Stand.At.Y);
                const bool bCornerPillar = Low.Family == 2 && FMath::Abs(Dx - .5 * Bay) < 200. && FMath::Abs(Dy - .5 * Bay) < 200.;
                const bool bEdgeWall = Low.Family == 0 && ((Dx < 60. && FMath::Abs(Dy - .5 * Bay) < 120.) || (Dy < 60. && FMath::Abs(Dx - .5 * Bay) < 120.));
                if (bCornerPillar || bEdgeWall) Stand.Under.Add(Other);
            }
            Stand.Need = FMath::Min(2, Stand.Under.Num());
        }
        else
        {
            const double Reach = Stand.Family == 2 ? 250. : 60.;
            for (int32 Other = 0; Other < Stands.Num(); ++Other)
            {
                const FStand& Low = Stands[Other];
                if (Low.Family == Stand.Family && Low.Storey == Stand.Storey - 1 && FVector2D::Distance(Low.At, Stand.At) < Reach) Stand.Under.Add(Other);
            }
            if (Stand.Under.Num() == 0)
                for (int32 Other = 0; Other < Stands.Num(); ++Other)
                {
                    const FStand& Low = Stands[Other];
                    if (Low.Family == 1 && Low.Storey == Stand.Storey && FMath::Abs(Low.At.X - Stand.At.X) < .5 * Bay + 5. && FMath::Abs(Low.At.Y - Stand.At.Y) < .5 * Bay + 5.) Stand.Under.Add(Other);
                }
            Stand.Need = Stand.Under.Num() > 0 ? 1 : 0;
        }
    }
}

bool UPalmPackBlock::Carried(const FStand& Stand) const
{
    if (Stand.Need <= 0) return true;
    int32 Count = 0;
    for (const int32 Other : Stand.Under)
        if (Stands.IsValidIndex(Other) && Stands[Other].Module.IsValid() && ++Count >= Stand.Need) return true;
    return false;
}

void UPalmPackBlock::TendCollapse()
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    UWorld* World = GetWorld();
    const double Now = RubbleClock();
    const double Step = FMath::Max(0., Now - CollapseClock);
    CollapseClock = Now;
    if (!Settings->bCollapse || !bPlaced || !Block || !World || Stands.Num() == 0)
    {
        bSupportDirty = false;
        return;
    }
    if (bSupportDirty)
    {
        bSupportDirty = false;
        int32 New = 0, Lowest = TopStorey;
        for (FStand& Stand : Stands)
        {
            if (Stand.Due >= 0. || !Stand.Module.IsValid() || Carried(Stand)) continue;
            const double Share = TopStorey > 1 ? FMath::Clamp(double(Stand.Storey - 1) / double(TopStorey - 1), 0., 1.) : 0.;
            Stand.Due = Now + FMath::Max(0., FMath::Lerp(double(Settings->CollapseDelay), double(Settings->CollapseDelayTop), Share));
            Lowest = FMath::Min(Lowest, Stand.Storey);
            ++New;
        }
        if (New > 0)
        {
            ++CollapseWaves;
            CollapseQueued += New;
            UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_COLLAPSE modules=%d waiting=%d lowest_storey=%d wave=%d broken_by_themselves=%d live=%d clock=%.2f"),
                New, CollapseQueued, Lowest, CollapseWaves, Collapsed, LivePieces(), Now);
        }
    }
    CollapseBudget = FMath::Min(1., CollapseBudget + Step * FMath::Max(0.f, Settings->CollapsePerSecond));
    if (CollapseQueued <= 0) return;
    int32 Best = -1, Waiting = 0;
    for (int32 Index = 0; Index < Stands.Num(); ++Index)
    {
        FStand& Stand = Stands[Index];
        if (Stand.Due < 0.) continue;
        if (!Stand.Module.IsValid())
        {
            Stand.Due = -1.;
            continue;
        }
        ++Waiting;
        if (Stand.Due > Now) continue;
        if (Best < 0 || Stand.Storey < Stands[Best].Storey || (Stand.Storey == Stands[Best].Storey && Stand.Due < Stands[Best].Due)) Best = Index;
    }
    CollapseQueued = Waiting;
    if (Best < 0 || CollapseBudget < 1.) return;
    FStand& Stand = Stands[Best];
    UStaticMeshComponent* Module = Stand.Module.Get();
    const FKind& Kind = Kinds[Stand.Kind];
    const int32 Serial = CollapseSerial - 1;
    int32 Live = LivePieces();
    while (Live + Kind.Pieces > Settings->MaxLivePieces && FreezeOldest(Settings->FreezeForcedAge, Serial)) Live = LivePieces();
    if (Live + Kind.Pieces > Settings->MaxLivePieces)
    {
        ++CollapseWaited;
        return;
    }
    const FVector Middle = Module->Bounds.Origin;
    const FVector Outwards = Module->GetComponentTransform().GetUnitAxis(EAxis::Y);
    TArray<FBox> Rooms;
    int32 Glass = 0;
    UPalmImpactFeedback* Feedback = Settings->bGlassBurst ? World->GetSubsystem<UPalmImpactFeedback>() : nullptr;
    if (!BreakModule(Module, Stand.Kind, Serial, true, Feedback, Glass, Rooms, true))
    {
        Stand.Due = Now + 1.;
        return;
    }
    if (Feedback && Glass == 0) Feedback->PropBreak(Middle, Outwards, 300.f, EPalmDebrisSurface::Masonry);
    CollapseSerial = Serial;
    Stand.Due = -1.;
    CollapseQueued = FMath::Max(0, CollapseQueued - 1);
    CollapseBudget -= 1.;
    ++Collapsed;
    ++Swapped;
    Live += Rubble.Last().Pieces;
    FDrop Drop;
    DropOver(Rooms, Serial, Live, Drop);

    FKick& Kick = Kicks.AddDefaulted_GetRef();
    Kick.Where = Middle;
    Kick.Blast = Serial;
    Kick.bPush = false;
    if (CollapseQueued == 0)
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_COLLAPSE modules=0 waiting=0 the last module without support broke: broken_by_themselves=%d waves=%d waited_for_room=%d live=%d clock=%.2f"),
            Collapsed, CollapseWaves, CollapseWaited, Live, Now);
}

void UPalmPackBlock::TendHang()
{

    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    UWorld* World = GetWorld();
    const int32 Budget = Settings->bCollapse ? Settings->HangSweep : 0;
    if (Budget <= 0 || !World || Rubble.Num() == 0) return;
    const double From = Origin.Z + Settings->HangSweepFrom;
    const double Gap = FMath::Max(10.f, Settings->HangGap);
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PalmBlockHang), false);
    int32 Looked = 0, Pieces = 0, Woke = 0, ForGoodNow = 0;
    int32 Live = LivePieces();
    for (int32 Step = 0; Step < Rubble.Num() && Looked < Budget; ++Step)
    {
        HangCursor = (HangCursor + 1) % Rubble.Num();
        FRubble& Entry = Rubble[HangCursor];
        const bool bForGood = Entry.HangWakes >= 2;
        if (Entry.FrozenTick < 0 || Entry.bGhost || !Entry.bTickOff || !Entry.Actor.IsValid() || Entry.Waiting.Num() > 0 || Entry.SinkStart >= 0. || (bForGood && !(Settings->bHangThenGoes && Settings->StreetRubbleSeconds > 0.f))) continue;
        if (Entry.PlaceBone.Num() != Entry.Last.Num() || Entry.PlacePart.Num() != Entry.Last.Num() || Entry.PlaceSize.Num() != Entry.Last.Num()) continue;
        if (Entry.HangLook > 0 && Ticks - Entry.HangLook < 90) continue;
        Entry.HangLook = Ticks;
        TArray<int32> Loose;
        for (int32 Piece = 0; Piece < Entry.Last.Num(); ++Piece)
        {
            if (Entry.Gone.IsValidIndex(Piece) && Entry.Gone[Piece]) continue;
            const FVector Place = Entry.Last[Piece];
            if (Place.Z < From) continue;
            ++Looked;
            const double Half = FMath::Min(double(Entry.PlaceSize[Piece]), 80.);
            FHitResult Hit;
            if (World->LineTraceSingleByChannel(Hit, Place, Place - FVector(0., 0., Half + Gap), ECC_Visibility, Params)) continue;
            bool bOnDrawn = false;
            for (const FRubble& Other : Rubble)
            {
                if (!Other.bGhost || bOnDrawn) continue;
                for (int32 Under = 0; Under < Other.Last.Num(); ++Under)
                {
                    const FVector& Low = Other.Last[Under];
                    const double Reach = Half + (Other.PlaceSize.IsValidIndex(Under) ? double(Other.PlaceSize[Under]) : 60.);
                    const double Drop = Place.Z - Low.Z;
                    if (Drop > 0. && Drop < Reach + Gap && FMath::Abs(Place.X - Low.X) < Reach && FMath::Abs(Place.Y - Low.Y) < Reach) { bOnDrawn = true; break; }
                }
            }
            if (!bOnDrawn) Loose.Add(Piece);
        }
        if (Loose.Num() == 0) continue;
        if (bForGood)
        {

            if (Entry.Gone.Num() != Entry.Last.Num()) Entry.Gone.Init(0, Entry.Last.Num());
            TArray<TSet<int32>> Bodies;
            Bodies.SetNum(Entry.Parts.Num());
            int32 Going = 0;
            for (const int32 Piece : Loose)
            {
                if (!Bodies.IsValidIndex(Entry.PlacePart[Piece])) continue;
                Entry.Gone[Piece] = 1;
                Bodies[Entry.PlacePart[Piece]].Add(Entry.PlaceBone[Piece]);
                ++Going;
            }
            for (int32 PartIndex = 0; PartIndex < Entry.Parts.Num(); ++PartIndex)
                if (UGeometryCollectionComponent* Part = Entry.Parts[PartIndex].Get())
                {
                    if (Bodies[PartIndex].Num() > 0) Part->SetPerParticleCollisionProfileName(Bodies[PartIndex], NoBodyProfile);
                    Part->SetComponentTickEnabled(true);
                }
            for (const int32 Piece : Loose)
            {
                if (!Entry.Parts.IsValidIndex(Entry.PlacePart[Piece])) continue;
                if (UGeometryCollectionComponent* Part = Entry.Parts[Entry.PlacePart[Piece]].Get())
                {
                    URadialIntMask* Mask = NewObject<URadialIntMask>(GetTransientPackage());
                    Mask->SetRadialIntMask(FMath::Clamp(Entry.PlaceSize[Piece] + 15.f, 40.f, 160.f), Entry.Last[Piece],
                        int32(EObjectStateTypeEnum::Chaos_Object_Dynamic), int32(EObjectStateTypeEnum::Chaos_Object_Static), ESetMaskConditionType::Field_Set_IFF_NOT_Interior);
                    Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, Mask);
                    Part->ApplyLinearVelocity(Entry.PlaceBone[Piece], FVector(0., 0., -300.));
                }
            }
            if (Going > 0)
            {
                if (AActor* Actor = Entry.Actor.Get()) Actor->SetActorTickEnabled(true);
                Entry.bTickOff = false;
                Entry.Sinking = Going;
                Entry.SinkStart = RubbleClock();
                HangForGood += Going;
                ForGoodNow += Going;
            }
            continue;
        }
        if (Live + Entry.Pieces > Settings->MaxLivePieces)
        {
            ++HangNoRoom;
            Entry.HangLook = 0;
            continue;
        }
        for (const int32 Piece : Loose)
        {
            if (!Entry.Parts.IsValidIndex(Entry.PlacePart[Piece])) continue;
            if (UGeometryCollectionComponent* Part = Entry.Parts[Entry.PlacePart[Piece]].Get())
            {
                URadialIntMask* Mask = NewObject<URadialIntMask>(GetTransientPackage());
                Mask->SetRadialIntMask(FMath::Clamp(Entry.PlaceSize[Piece] + 15.f, 40.f, 160.f), Entry.Last[Piece],
                    int32(EObjectStateTypeEnum::Chaos_Object_Dynamic), int32(EObjectStateTypeEnum::Chaos_Object_Static), ESetMaskConditionType::Field_Set_IFF_NOT_Interior);
                Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, Mask);
                Part->ApplyLinearVelocity(Entry.PlaceBone[Piece], FVector(0., 0., -200.));
            }
        }

        Entry.FrozenTick = -1;
        Entry.LiveCount = Entry.Pieces;
        Entry.Born = RubbleClock();
        Entry.Quiet = 0;
        Entry.Fall = 1.e9;
        if (Entry.bTickOff)
        {
            for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                if (UGeometryCollectionComponent* Part = Weak.Get()) Part->SetComponentTickEnabled(true);
            if (AActor* Actor = Entry.Actor.Get()) Actor->SetActorTickEnabled(true);
            Entry.bTickOff = false;
        }
        ++Entry.HangWakes;
        Live += Entry.Pieces;
        Pieces += Loose.Num();
        ++Woke;
    }
    if (ForGoodNow > 0)
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_HANG for_good=%d pieces still had nothing under them after their rubble was let go twice: they lose their bodies and go under the ground (since placed: %d)"), ForGoodNow, HangForGood);
    if (Pieces > 0)
    {
        HangWokenPieces += Pieces;
        HangWokenRubble += Woke;
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_HANG pieces=%d of_rubble=%d had nothing under them and fall (fixed rubble looked at: %d pieces; live=%d; since placed: pieces=%d rubble=%d no_room=%d)"),
            Pieces, Woke, Looked, Live, HangWokenPieces, HangWokenRubble, HangNoRoom);
    }
}

FString UPalmPackBlock::Support(UObject* WorldContext)
{
    const UPalmPackBlock* Stage = StageOf(WorldContext);
    if (!Stage) return TEXT("no stage");
    int32 Standing = 0, Loose = 0, Waiting = 0;
    FString First;
    for (const FStand& Stand : Stage->Stands)
    {
        if (!Stand.Module.IsValid()) continue;
        ++Standing;
        if (Stand.Due >= 0.) ++Waiting;
        if (Stage->Carried(Stand)) continue;
        if (++Loose <= 12)
            First += FString::Printf(TEXT("%s@%d(%.0f,%.0f);"), Stand.Family == 0 ? TEXT("wall") : Stand.Family == 1 ? TEXT("tile") : TEXT("pillar"), Stand.Storey, Stand.At.X, Stand.At.Y);
    }
    return FString::Printf(TEXT("collapse=%d stands=%d standing=%d unsupported=%d waiting=%d collapsed=%d waves=%d waited_for_room=%d top_storey=%d first=%s"),
        GetDefault<UPalmHotelBlockSettings>()->bCollapse ? 1 : 0, Stage->Stands.Num(), Standing, Loose, Waiting, Stage->Collapsed, Stage->CollapseWaves, Stage->CollapseWaited, Stage->TopStorey,
        First.IsEmpty() ? TEXT("none") : *First);
}

FString UPalmPackBlock::BlastHere(const FVector& Where, float Radius, bool bField)
{
    UWorld* World = GetWorld();
    if (!World || !Block) return TEXT("the block is not placed");
    if (UPalmHotelLobby* Lido = UPalmHotelLobby::In(World); Lido && Lido->Reaches(Where, Radius)) { ++Blasts; return Lido->Blast(Where, Radius); }
    if (UPalmHotelNew* New = UPalmHotelNew::Of(World)) if (New->Stands()) { ++Blasts; return New->BlastAt(Where, Radius); }
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const double Start = FPlatformTime::Seconds();
    TArray<FOverlapResult> Overlaps;
    World->OverlapMultiByObjectType(Overlaps, Where, FQuat::Identity,
        FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(Radius),
        FCollisionQueryParams(SCENE_QUERY_STAT(PalmPackBlock), false));

    struct FBlockHit { UStaticMeshComponent* Component; int32 Kind; double Distance; };
    TArray<FBlockHit> Hits;
    TSet<UPrimitiveComponent*> Seen;
    int32 GroundKept = 0;
    for (const FOverlapResult& Overlap : Overlaps)
    {
        UStaticMeshComponent* Component = Cast<UStaticMeshComponent>(Overlap.GetComponent());
        if (!Component || Seen.Contains(Component)) continue;
        Seen.Add(Component);
        const AActor* Owner = Component->GetOwner();
        if (Owner != Block && !(Owner && Owner->Tags.Contains(BlockTag))) continue;
        int32 Kind = -1;
        for (const FName& Tag : Component->ComponentTags)
            if (const int32* Found = KindOfTag.Find(Tag)) { Kind = *Found; break; }
        if (Kind < 0 || !Kinds[Kind].Class) continue;
        if (Kinds[Kind].Family == 1 && !Settings->bBreakGroundFloor && Component->Bounds.GetBox().Max.Z < Origin.Z + 30.)
        {
            ++GroundKept;
            continue;
        }
        Hits.Add({Component, Kind, FMath::Sqrt(Component->Bounds.GetBox().ComputeSquaredDistanceToPoint(Where))});
    }

    Hits.Sort([](const FBlockHit& A, const FBlockHit& B) { return A.Distance < B.Distance; });
    ++Blasts;
    int32 Done = 0, Released = 0, Left = 0, FrozenFirst = 0, Glass = 0, Dropped = 0, Gone = 0, Hanging = 0, Fall = 0, Waits = 0;
    const int32 PassedBefore = PassedOver;
    TArray<FBox> FloorsGone;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    UPalmImpactFeedback* Feedback = Settings->bGlassBurst ? World->GetSubsystem<UPalmImpactFeedback>() : nullptr;
    const bool bOwnWay = Settings->BreakBy != 0;
    int32 WokenNow = 0;
    if (bField && !bOwnWay && Bomb && Hits.Num() > 0)
    {

        for (FRubble& Entry : Rubble)
        {
            if (Entry.FrozenTick < 0 || Entry.bGhost || !Entry.Actor.IsValid()) continue;
            bool bNear = false;
            for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                if (const UGeometryCollectionComponent* Part = Weak.Get()) bNear |= Part->Bounds.GetBox().ComputeSquaredDistanceToPoint(Where) < FMath::Square(double(Radius));
            if (!bNear) continue;
            Entry.FrozenTick = -1;
            Entry.LiveCount = Entry.Pieces;
            Entry.Born = RubbleClock();
            Entry.Quiet = 0;
            Entry.Fall = 1.e9;
            Entry.Waiting.Reset();
            Entry.WaitPieces = 0;
            Entry.Blast = Blasts;
            if (Entry.bTickOff)
            {
                for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                    if (UGeometryCollectionComponent* Part = Weak.Get()) Part->SetComponentTickEnabled(true);
                Entry.bTickOff = false;
            }
            WokenNow += Entry.Pieces;
        }
        Woken += WokenNow;
    }
    int32 Live = LivePieces();
    for (const FBlockHit& Hit : Hits)
    {
        if (!IsValid(Hit.Component)) continue;
        const FKind& Kind = Kinds[Hit.Kind];

        while (Live + Kind.Pieces > Settings->MaxLivePieces && FreezeOldest(Settings->FreezeForcedAge, Blasts))
        {
            ++FrozenFirst;
            Live = LivePieces();
        }
        if (Live + Kind.Pieces > Settings->MaxLivePieces && Done > 0)
        {
            ++Left;
            continue;
        }
        if (!BreakModule(Hit.Component, Hit.Kind, Blasts, bField && bOwnWay, Feedback, Glass, FloorsGone, Settings->bCollapse)) continue;
        Live += Rubble.Last().Pieces;
        Released += Rubble.Last().Pieces;
        ++Done;
    }

    {
        FDrop Drop;
        DropOver(FloorsGone, Blasts, Live, Drop);
        FrozenFirst += Drop.FrozenFirst;
        Dropped = Drop.Dropped;
        Gone = Drop.Gone;
        Hanging = Drop.Hanging;
        Fall = Drop.Fall;
        Waits = Drop.Waits;
    }
    Swapped += Done;
    Capped += Left;
    bool bSpawnedField = false;
    if (bField && bOwnWay)
    {

        if (Done > 0 || Live > 0)
        {
            FKick& Kick = Kicks.AddDefaulted_GetRef();
            Kick.Where = Where;
            Kick.Radius = Radius;
            Kick.Blast = Blasts;
        }
    }
    else if (bField && Bomb && (Done > 0 || Live > 0))
    {

        const FTransform At(Where);
        if (AActor* Field = World->SpawnActor(Bomb, &At, Params))
        {
            FBombField Entry;
            Entry.Actor = Field;
            Entry.Frames = FMath::Max(1, Settings->FieldFrames);
            Fields.Add(Entry);
            bSpawnedField = true;
        }
    }
    const FString Result = FString::Printf(TEXT("found=%d tagged=%d swapped=%d pieces=%d capped=%d ground_tiles_kept=%d frozen_first=%d woken=%d over_a_gone_floor=%d left_hanging_for_the_cap=%d drawn_only_removed=%d live=%d kept=%d glass=%d field=%d own_way=%d ms=%.2f waits_for_the_cap=%d moving_not_frozen=%d"),
        Seen.Num(), Hits.Num(), Done, Released, Left, GroundKept, FrozenFirst, WokenNow + Fall, Dropped, Hanging, Gone, Live, FrozenPieces(), Glass, bSpawnedField ? 1 : 0, bOwnWay ? 1 : 0, (FPlatformTime::Seconds() - Start) * 1000.,
        Waits, PassedOver - PassedBefore);
    UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_BLAST at=(%.0f,%.0f,%.0f) radius=%.0f %s"), Where.X, Where.Y, Where.Z, Radius, *Result);
    return Result;
}

void UPalmPackBlock::TendRubble()
{
    const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
    const double Now = RubbleClock();
    const double GameNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.;
    int32 StillWaiting = 0, StreetPieces = 0, StreetRubble = 0, StreetLateNow = 0;

    auto ReadPlaces = [](const FRubble& Entry, TArray<FVector>& Places, TArray<int32>& Bones, TArray<int8>& PartOf, TArray<float>& Sizes)
    {
        for (int32 PartIndex = 0; PartIndex < Entry.Parts.Num(); ++PartIndex)
            if (UGeometryCollectionComponent* Part = Entry.Parts[PartIndex].Get())
            {
                PiecePlaces(Part, Places, &Bones, &Sizes);
                while (PartOf.Num() < Places.Num()) PartOf.Add(int8(PartIndex));
            }
    };
    const bool bFreshPlaces = Settings->bSinkUntilUnder || Settings->bCollapse;

    const bool bRoads = Settings->RoadSeconds > 0.f && Settings->Roadways.Num() > 0;
    int32 RoadPiecesNow = 0, RoadRubbleNow = 0, RoadSeenNow = 0;
    const APlayerCameraManager* RoadCamera = bRoads ? UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0) : nullptr;
    const FVector RoadEye = RoadCamera ? RoadCamera->GetCameraLocation() : FVector::ZeroVector;
    const FVector RoadAhead = RoadCamera ? RoadCamera->GetCameraRotation().Vector() : FVector::ForwardVector;
    const double RoadCos = FMath::Cos(FMath::DegreesToRadians(double(FMath::Clamp(Settings->RoadViewAngle, 0.f, 180.f))));
    auto OnRoadway = [Settings](const FVector& Place)
    {
        for (const FPalmBlockRoad& Road : Settings->Roadways)
            if (Place.X >= Road.Min.X && Place.X <= Road.Max.X && Place.Y >= Road.Min.Y && Place.Y <= Road.Max.Y) return true;
        return false;
    };
    auto InHisView = [&](const FVector& Place)
    {
        if (!RoadCamera) return false;
        const FVector To = Place - RoadEye;
        const double Far = To.Size();
        if (Far > double(Settings->RoadViewFar)) return false;
        return Far < 1. || FVector::DotProduct(To / Far, RoadAhead) >= RoadCos;
    };
    for (int32 Index = Rubble.Num() - 1; Index >= 0; --Index)
    {
        FRubble& Entry = Rubble[Index];
        if (!Entry.Actor.IsValid())
        {
            Rubble.RemoveAt(Index);
            continue;
        }
        if (Entry.Waiting.Num() > 0) ++StillWaiting;
        if (Entry.bGoSlow && Entry.FrozenTick < 0) GoEnd(Entry);
        if (Entry.FrozenTick >= 0)
        {

            if (Settings->StreetRubbleSeconds > 0.f && !Entry.bGhost && Entry.Waiting.Num() == 0)
            {
                if (Entry.SinkStart >= 0.)
                {
                    bool bEnd = Now - Entry.SinkStart >= Settings->StreetSinkSeconds;
                    if (Entry.bGoSlow)
                    {

                        bEnd = Now - Entry.SinkStart >= double(FMath::Max(Settings->StreetSinkSeconds, Settings->RoadGoDelay + Settings->RoadGoSeconds + .1f));
                        if (!bEnd && Entry.GoKickAt < 0. && Entry.GoKicks > 0 && Entry.GoKicks < 4 && Now - Entry.GoKicked >= .3)
                        {
                            TArray<FVector> Places;
                            TArray<int32> Bones;
                            TArray<int8> PartOf;
                            TArray<float> Sizes;
                            ReadPlaces(Entry, Places, Bones, PartOf, Sizes);
                            int32 Again = 0;
                            for (int32 Each = 0; Each < Entry.GoPieces.Num(); ++Each)
                            {
                                const int32 Piece = Entry.GoPieces[Each];
                                if (!Places.IsValidIndex(Piece) || !Bones.IsValidIndex(Piece) || !PartOf.IsValidIndex(Piece) || !Entry.Parts.IsValidIndex(PartOf[Piece]) || !Entry.GoSpeed.IsValidIndex(Each) || !Entry.GoFrom.IsValidIndex(Each)) continue;
                                if (double(Entry.GoFrom[Each]) - Places[Piece].Z >= .25 * double(Entry.GoSpeed[Each]) * (Now - Entry.GoKicked)) continue;
                                if (UGeometryCollectionComponent* Part = Entry.Parts[PartOf[Piece]].Get())
                                {
                                    Part->ApplyLinearVelocity(Bones[Piece], FVector(0., 0., -double(Entry.GoSpeed[Each])));
                                    ++Again;
                                }
                            }
                            if (Again > 0)
                            {
                                ++Entry.GoKicks;
                                ++Entry.GoSent;
                                Entry.GoKicked = Now;
                                GoRekicks += Again;
                            }
                            else Entry.GoKicks = 4;
                        }
                    }
                    if (bEnd && Settings->bSinkUntilUnder)
                    {

                        TArray<FVector> Places;
                        TArray<int32> Bones;
                        TArray<int8> PartOf;
                        TArray<float> Sizes;
                        ReadPlaces(Entry, Places, Bones, PartOf, Sizes);
                        const double Under = Origin.Z - Settings->StreetSinkDepth;
                        const bool bGiveUp = Now - Entry.SinkStart >= FMath::Max(Settings->StreetSinkSeconds, Settings->StreetSinkMaxSeconds);
                        int32 Late = 0;
                        for (int32 Piece = 0; Piece < Places.Num() && Piece < Entry.Gone.Num(); ++Piece)
                        {
                            if (!Entry.Gone[Piece]) continue;
                            const float Half = Sizes.IsValidIndex(Piece) ? Sizes[Piece] : 60.f;
                            if (Places[Piece].Z + Half < Under) continue;
                            ++Late;
                            if (bGiveUp || !PartOf.IsValidIndex(Piece) || !Entry.Parts.IsValidIndex(PartOf[Piece])) continue;
                            if (UGeometryCollectionComponent* Part = Entry.Parts[PartOf[Piece]].Get())
                            {
                                URadialIntMask* Mask = NewObject<URadialIntMask>(GetTransientPackage());
                                Mask->SetRadialIntMask(FMath::Clamp(Half + 15.f, 40.f, 160.f), Places[Piece],
                                    int32(EObjectStateTypeEnum::Chaos_Object_Dynamic), int32(EObjectStateTypeEnum::Chaos_Object_Static), ESetMaskConditionType::Field_Set_IFF_NOT_Interior);
                                Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, Mask);
                                if (Bones.IsValidIndex(Piece)) Part->ApplyLinearVelocity(Bones[Piece], FVector(0., 0., -300.));
                            }
                        }
                        if (Late > 0 && !bGiveUp) bEnd = false;
                        else if (Late > 0)
                        {
                            StreetLate += Late;
                            StreetLateNow += Late;
                        }
                    }
                    if (bEnd)
                    {
                        SetState(Entry, true);
                        if (Entry.bGoSlow) GoEnd(Entry);
                        Entry.FrozenTick = Ticks;
                        Entry.SunkPieces += Entry.Sinking;
                        StreetSunk += Entry.Sinking;
                        Entry.Sinking = 0;
                        Entry.SinkStart = -1.;
                        if (Entry.SunkPieces >= Entry.Last.Num())
                        {
                            ++StreetGone;
                            Entry.Actor->Destroy();
                            Rubble.RemoveAt(Index);
                            continue;
                        }
                    }
                }
                else if (!Entry.bStreetDone && Entry.FrozenAt >= 0. && GameNow - Entry.FrozenAt >= Settings->StreetRubbleSeconds)
                {
                    Entry.bStreetDone = true;
                    if (Settings->bSinkUntilUnder)
                    {

                        TArray<FVector> Places;
                        TArray<int32> Bones;
                        TArray<int8> PartOf;
                        TArray<float> Sizes;
                        ReadPlaces(Entry, Places, Bones, PartOf, Sizes);
                        if (Places.Num() == Entry.Last.Num() && Places.Num() > 0)
                        {
                            for (int32 Piece = 0; Piece < Places.Num(); ++Piece)
                                if (!(Entry.Gone.IsValidIndex(Piece) && Entry.Gone[Piece])) Entry.Last[Piece] = Places[Piece];
                            Entry.PlaceBone = MoveTemp(Bones);
                            Entry.PlacePart = MoveTemp(PartOf);
                            Entry.PlaceSize = MoveTemp(Sizes);
                        }
                    }
                    if (Entry.Gone.Num() != Entry.Last.Num()) Entry.Gone.Init(0, Entry.Last.Num());
                    TArray<TSet<int32>> Bodies;
                    Bodies.SetNum(Entry.Parts.Num());
                    TArray<int32> Going;
                    for (int32 Piece = 0; Piece < Entry.Last.Num(); ++Piece)
                    {
                        if (Entry.Gone[Piece] || !Entry.PlaceBone.IsValidIndex(Piece) || !Entry.PlacePart.IsValidIndex(Piece) || !Bodies.IsValidIndex(Entry.PlacePart[Piece])) continue;
                        const FVector& Place = Entry.Last[Piece];
                        if (Place.X >= Settings->LotMin.X && Place.X <= Settings->LotMax.X && Place.Y >= Settings->LotMin.Y && Place.Y <= Settings->LotMax.Y) continue;
                        Entry.Gone[Piece] = 1;
                        Bodies[Entry.PlacePart[Piece]].Add(Entry.PlaceBone[Piece]);
                        Going.Add(Piece);
                    }
                    if (Going.Num() > 0)
                    {
                        for (int32 PartIndex = 0; PartIndex < Entry.Parts.Num(); ++PartIndex)
                            if (UGeometryCollectionComponent* Part = Entry.Parts[PartIndex].Get())
                            {
                                if (Bodies[PartIndex].Num() > 0) Part->SetPerParticleCollisionProfileName(Bodies[PartIndex], NoBodyProfile);
                                Part->SetComponentTickEnabled(true);
                            }
                        for (const int32 Piece : Going)
                            if (UGeometryCollectionComponent* Part = Entry.Parts[Entry.PlacePart[Piece]].Get())
                            {

                                URadialIntMask* Mask = NewObject<URadialIntMask>(GetTransientPackage());
                                Mask->SetRadialIntMask(FMath::Clamp(Entry.PlaceSize.IsValidIndex(Piece) ? Entry.PlaceSize[Piece] + 15.f : 60.f, 40.f, 160.f), Entry.Last[Piece],
                                    int32(EObjectStateTypeEnum::Chaos_Object_Dynamic), int32(EObjectStateTypeEnum::Chaos_Object_Static), ESetMaskConditionType::Field_Set_IFF_NOT_Interior);
                                Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, Mask);
                            }
                        Entry.Actor->SetActorTickEnabled(true);
                        Entry.bTickOff = false;
                        Entry.Sinking = Going.Num();
                        Entry.SinkStart = Now;
                        StreetPieces += Going.Num();
                        ++StreetRubble;
                    }
                }
                else if (bRoads && !Entry.bStreetDone && !Entry.bRoadDone && Entry.FrozenAt >= 0. && GameNow - Entry.FrozenAt >= Settings->RoadSeconds)
                {

                    TArray<FVector> Places;
                    TArray<int32> Bones;
                    TArray<int8> PartOf;
                    TArray<float> Sizes;
                    ReadPlaces(Entry, Places, Bones, PartOf, Sizes);
                    if (Places.Num() == Entry.Last.Num() && Places.Num() > 0)
                    {
                        for (int32 Piece = 0; Piece < Places.Num(); ++Piece)
                            if (!(Entry.Gone.IsValidIndex(Piece) && Entry.Gone[Piece])) Entry.Last[Piece] = Places[Piece];
                        Entry.PlaceBone = MoveTemp(Bones);
                        Entry.PlacePart = MoveTemp(PartOf);
                        Entry.PlaceSize = MoveTemp(Sizes);
                    }
                    if (Entry.Gone.Num() != Entry.Last.Num()) Entry.Gone.Init(0, Entry.Last.Num());
                    const bool bWhatever = GameNow - Entry.FrozenAt >= FMath::Max(Settings->RoadSeconds, Settings->RoadSecondsSeen);
                    TArray<TSet<int32>> Bodies;
                    Bodies.SetNum(Entry.Parts.Num());
                    TArray<int32> Going;
                    TArray<int32> GoingSeen;
                    int32 Seen = 0;
                    for (int32 Piece = 0; Piece < Entry.Last.Num(); ++Piece)
                    {
                        if (Entry.Gone[Piece] || !Entry.PlaceBone.IsValidIndex(Piece) || !Entry.PlacePart.IsValidIndex(Piece) || !Bodies.IsValidIndex(Entry.PlacePart[Piece])) continue;
                        const FVector& Place = Entry.Last[Piece];
                        if (!OnRoadway(Place)) continue;
                        if (!bWhatever && InHisView(Place)) { ++Seen; continue; }
                        Entry.Gone[Piece] = 1;
                        Bodies[Entry.PlacePart[Piece]].Add(Entry.PlaceBone[Piece]);
                        Going.Add(Piece);
                        if (Settings->RoadGoing > 0 && InHisView(Place)) GoingSeen.Add(Piece);
                    }
                    if (Seen == 0) Entry.bRoadDone = true;
                    else if (Entry.RoadSeenCounted < Seen) { RoadSeenNow += Seen - Entry.RoadSeenCounted; Entry.RoadSeenCounted = Seen; }
                    if (Going.Num() > 0)
                    {
                        for (int32 PartIndex = 0; PartIndex < Entry.Parts.Num(); ++PartIndex)
                            if (UGeometryCollectionComponent* Part = Entry.Parts[PartIndex].Get())
                            {
                                if (Bodies[PartIndex].Num() > 0) Part->SetPerParticleCollisionProfileName(Bodies[PartIndex], NoBodyProfile);
                                if (GoingSeen.Num() > 0 && Bodies[PartIndex].Num() > 0) Part->SetEnableGravity(false);
                                Part->SetComponentTickEnabled(true);
                            }
                        for (const int32 Piece : Going)
                            if (UGeometryCollectionComponent* Part = Entry.Parts[Entry.PlacePart[Piece]].Get())
                            {
                                URadialIntMask* Mask = NewObject<URadialIntMask>(GetTransientPackage());
                                Mask->SetRadialIntMask(FMath::Clamp(Entry.PlaceSize.IsValidIndex(Piece) ? Entry.PlaceSize[Piece] + 15.f : 60.f, 40.f, 160.f), Entry.Last[Piece],
                                    int32(EObjectStateTypeEnum::Chaos_Object_Dynamic), int32(EObjectStateTypeEnum::Chaos_Object_Static), ESetMaskConditionType::Field_Set_IFF_NOT_Interior);
                                Part->ApplyPhysicsField(true, EGeometryCollectionPhysicsTypeEnum::Chaos_DynamicState, nullptr, Mask);
                            }
                        Entry.Actor->SetActorTickEnabled(true);
                        Entry.bTickOff = false;
                        Entry.Sinking = Going.Num();
                        Entry.SinkStart = Now;
                        if (GoingSeen.Num() > 0) GoBegin(Entry, Going, GoingSeen, Now, GameNow);
                        RoadPiecesNow += Going.Num();
                        ++RoadRubbleNow;
                    }
                }
            }

            if (!Entry.bTickOff && Entry.SinkStart < 0. && Ticks - Entry.FrozenTick >= 12)
            {
                if (bFreshPlaces && !Entry.bGhost)
                {

                    TArray<FVector> Places;
                    TArray<int32> Bones;
                    TArray<int8> PartOf;
                    TArray<float> Sizes;
                    ReadPlaces(Entry, Places, Bones, PartOf, Sizes);
                    if (Places.Num() == Entry.Last.Num() && Places.Num() > 0)
                        for (int32 Piece = 0; Piece < Places.Num(); ++Piece)
                            if (!(Entry.Gone.IsValidIndex(Piece) && Entry.Gone[Piece])) Entry.Last[Piece] = Places[Piece];
                }
                for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                    if (UGeometryCollectionComponent* Part = Weak.Get()) Part->SetComponentTickEnabled(false);
                Entry.Actor->SetActorTickEnabled(false);
                Entry.bTickOff = true;
            }
            continue;
        }

        TArray<FVector> Places;
        TArray<int32> Bones;
        TArray<int8> PartOf;
        TArray<float> Sizes;
        for (int32 PartIndex = 0; PartIndex < Entry.Parts.Num(); ++PartIndex)
            if (UGeometryCollectionComponent* Part = Entry.Parts[PartIndex].Get())
            {
                PiecePlaces(Part, Places, &Bones, &Sizes);
                while (PartOf.Num() < Places.Num()) PartOf.Add(int8(PartIndex));
            }
        Entry.PlaceBone = MoveTemp(Bones);
        Entry.PlacePart = MoveTemp(PartOf);
        Entry.PlaceSize = MoveTemp(Sizes);
        bool bMoved = Places.Num() != Entry.Last.Num();
        double Fall = bMoved ? 1.e9 : 0.;
        for (int32 Piece = 0; Piece < Places.Num() && Piece < Entry.Last.Num(); ++Piece)
        {
            if (Entry.Gone.IsValidIndex(Piece) && Entry.Gone[Piece]) continue;
            bMoved = bMoved || FVector::DistSquared(Places[Piece], Entry.Last[Piece]) > 4.;
            Fall = FMath::Max(Fall, FMath::Abs(Places[Piece].Z - Entry.Last[Piece].Z));
        }
        Entry.Fall = Fall;
        Entry.Last = MoveTemp(Places);
        Entry.Quiet = bMoved ? 0 : Entry.Quiet + 1;
        const double Age = Now - Entry.Born;
        if ((Age >= Settings->FreezeMinAge && Entry.Quiet >= 2) || Age >= Settings->FreezeMaxAge) Freeze(Entry);
    }
    if (StreetPieces > 0)
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_STREET pieces that lie outside the lot go under the ground: pieces=%d of_rubble=%d after_s=%.0f sunk_before=%d rubble_removed_before=%d"),
            StreetPieces, StreetRubble, Settings->StreetRubbleSeconds, StreetSunk, StreetGone);
    if (RoadPiecesNow > 0 || RoadSeenNow > 0)
    {
        RoadPieces += RoadPiecesNow;
        RoadRubble += RoadRubbleNow;
        RoadSeen += RoadSeenNow;
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_ROAD pieces that lie on a roadway go under the ground first: pieces=%d of_rubble=%d after_s=%.1f in_his_view_wait=%d until_s=%.1f since_placed=%d waited_since_placed=%d"),
            RoadPiecesNow, RoadRubbleNow, Settings->RoadSeconds, RoadSeenNow, Settings->RoadSecondsSeen, RoadPieces, RoadSeen);
    }
    if (StreetLateNow > 0)
        UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_STREET late=%d pieces were not under the ground %.0f s after they were let go (counted as gone; late_since_placed=%d)"),
            StreetLateNow, Settings->StreetSinkMaxSeconds, StreetLate);

    if (StillWaiting > 0)
    {
        int32 Live = LivePieces(), Fell = 0, Left = 0;
        for (int32 Index = Rubble.Num() - 1; Index >= 0; --Index)
        {
            FRubble& Entry = Rubble[Index];
            if (Entry.Waiting.Num() == 0) continue;
            if (Entry.FrozenTick < 0 || Entry.bGhost)
            {
                Entry.Waiting.Reset();
                Entry.WaitPieces = 0;
                continue;
            }
            if (Live + Entry.WaitPieces > Settings->MaxLivePieces) { Left += Entry.WaitPieces; continue; }
            Fell += Entry.WaitPieces;
            Live += WakeWaiting(Entry);
        }
        FellLater += Fell;
        if (Fell > 0) UE_LOG(LogTemp, Display, TEXT("PALM_BLOCK_FALL pieces over a gone floor that waited for the cap fall now: pieces=%d live=%d still_waiting=%d"), Fell, Live, Left);
    }

    int32 Solid = 0;
    for (const FRubble& Entry : Rubble)
        if (Entry.FrozenTick >= 0 && !Entry.bGhost) Solid += Entry.Pieces;
    const bool bKeepHigh = Settings->bCollapse && Settings->HangSweep > 0 && Settings->bHangKeepsBody;
    int32 KeptHigh = 0;
    for (int32 Index = 0; Solid > Settings->MaxSolidPieces && Index < Rubble.Num(); ++Index)
    {
        FRubble& Entry = Rubble[Index];
        if (Entry.FrozenTick < 0 || Entry.bGhost || !Entry.bTickOff || Entry.Waiting.Num() > 0) continue;
        if (Entry.SinkStart >= 0. || (Settings->StreetRubbleSeconds > 0.f && !Entry.bStreetDone)) continue;
        if (bKeepHigh)
        {

            bool bHigh = false;
            for (int32 Piece = 0; Piece < Entry.Last.Num() && !bHigh; ++Piece)
                bHigh = !(Entry.Gone.IsValidIndex(Piece) && Entry.Gone[Piece]) && Entry.Last[Piece].Z >= Origin.Z + Settings->HangSweepFrom;
            if (bHigh) { ++KeptHigh; continue; }
        }
        for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
            if (UGeometryCollectionComponent* Part = Weak.Get()) Part->DestroyPhysicsState();
        Entry.bGhost = true;
        Solid -= Entry.Pieces;
    }
    if (bKeepHigh) HangKept = KeptHigh;

    int32 Kept = FrozenPieces();
    for (int32 Index = 0; Kept > Settings->MaxKeptPieces && Index < Rubble.Num();)
    {
        FRubble& Entry = Rubble[Index];
        if (Entry.FrozenTick < 0) { ++Index; continue; }
        Kept -= Entry.Pieces;
        RemovedPieces += Entry.Pieces;
        ++RemovedActors;
        if (AActor* Actor = Entry.Actor.Get()) Actor->Destroy();
        Rubble.RemoveAt(Index);
    }
}

void UPalmPackBlock::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!bPlaced && Rubble.Num() == 0 && Fields.Num() == 0 && Warm.Num() == 0 && Kicks.Num() == 0) return;
    ++Ticks;

    {
        const UPhysicsSettings* Physics = UPhysicsSettings::Get();
        double Most = Physics && Physics->MaxPhysicsDeltaTime > UE_SMALL_NUMBER ? double(Physics->MaxPhysicsDeltaTime) : 1. / 30.;

        if (GetDefault<UPalmHotelBlockSettings>()->bClockSubsteps && Physics && Physics->bSubstepping && Physics->MaxSubstepDeltaTime > UE_SMALL_NUMBER)
            Most = double(FMath::Max(1, Physics->MaxSubsteps)) * double(Physics->MaxSubstepDeltaTime);
        SimClock += FMath::Clamp(double(DeltaTime), 0., Most);
    }
    for (int32 Index = Fields.Num() - 1; Index >= 0; --Index)
        if (--Fields[Index].Frames <= 0)
        {
            if (AActor* Actor = Fields[Index].Actor.Get()) Actor->Destroy();
            Fields.RemoveAtSwap(Index);
            ++FieldsDestroyed;
        }
    for (int32 Index = Kicks.Num() - 1; Index >= 0; --Index)
    {
        FKick& Kick = Kicks[Index];
        ++Kick.Age;
        const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
        for (const FRubble& Entry : Rubble)
        {
            if (Entry.FrozenTick >= 0 || !Entry.Actor.IsValid()) continue;
            if (Kick.Age == 1 && Entry.Blast == Kick.Blast) SetState(Entry, false);
            if (Kick.Age == 2 && Kick.bPush)
                for (const TWeakObjectPtr<UGeometryCollectionComponent>& Weak : Entry.Parts)
                    if (UGeometryCollectionComponent* Part = Weak.Get())
                        Part->AddRadialImpulse(Kick.Where, Kick.Radius * Settings->KickReach, Settings->KickSpeed, RIF_Linear, true);
        }
        if (Kick.Age >= 2) Kicks.RemoveAtSwap(Index);
    }

    if (bPlaced && WarmBurstRounds < 2)
    {
        const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
        UWorld* World = GetWorld();
        if (World && Settings->bWarmGlassBurst && Settings->bGlassBurst && Ticks - PlacedTick >= FMath::Max(1, Settings->WarmGlassTick) * (WarmBurstRounds == 0 ? 1 : 4))
        {
            ++WarmBurstRounds;
            UStaticMesh* Chip = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/PalmHeat/Destruction/SM_ImpactChip.SM_ImpactChip"));
            UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/PalmHeat/Destruction/M_ImpactGlass.M_ImpactGlass"));
            UMaterialInterface* Plain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/PalmHeat/Destruction/M_ImpactChip.M_ImpactChip"));
            const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(World, 0);
            const FVector At = Camera ? Camera->GetCameraLocation() + Camera->GetCameraRotation().Vector() * Settings->WarmGlassAhead : Settings->WarmAt;
            FActorSpawnParameters Params;
            Params.ObjectFlags |= RF_Transient;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            int32 Launched = 0;
            for (int32 Which = 0; Which < 2 && Chip; ++Which)
            {
                UMaterialInterface* Surface = Which == 0 ? Glass : Plain;
                if (!Surface) continue;
                if (APalmImpactFragments* Burst = World->SpawnActor<APalmImpactFragments>(At, FRotator::ZeroRotator, Params))
                {
                    Burst->Launch(Chip, Surface, Which == 0 ? EPalmDebrisSurface::Glass : EPalmDebrisSurface::Masonry, FVector::UpVector, 620.f, 7 + Which);
                    Burst->SetActorScale3D(FVector(FMath::Clamp(Settings->WarmGlassScale, .0001f, 1.f)));
                    WarmBursts.Add(Burst);
                    ++Launched;
                }
            }
            UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK warm chips round=%d launched=%d (the game's own glass and plain chips, drawn once so that their pipelines exist before the first hit) scale=%.4f ahead_cm=%.0f camera=%d tick=%d"),
                WarmBurstRounds, Launched, Settings->WarmGlassScale, Settings->WarmGlassAhead, Camera ? 1 : 0, Ticks - PlacedTick);
        }
    }
    if (WarmBursts.Num() > 0)
    {
        const UPalmHotelBlockSettings* Settings = GetDefault<UPalmHotelBlockSettings>();
        const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);
        for (int32 Index = WarmBursts.Num() - 1; Index >= 0; --Index)
        {
            AActor* Burst = WarmBursts[Index].Get();
            if (!Burst) { WarmBursts.RemoveAtSwap(Index); continue; }
            if (Camera) Burst->SetActorLocation(Camera->GetCameraLocation() + Camera->GetCameraRotation().Vector() * Settings->WarmGlassAhead);
        }
    }
    if (Warm.Num() > 0 && --WarmTicks <= 0)
    {
        for (const TWeakObjectPtr<AActor>& Sample : Warm)
            if (AActor* Actor = Sample.Get()) Actor->Destroy();
        Warm.Reset();
    }
    if (Ticks % 6 == 0 && Rubble.Num() > 0) TendRubble();
    TendCollapse();
    if (Ticks % 6 == 3) TendHang();
    TendGoing();
}

FString UPalmPackBlock::Status(UObject* WorldContext)
{
    const UPalmPackBlock* Stage = StageOf(WorldContext);
    if (!Stage) return TEXT("no stage");
    int32 Standing = 0, Actors = 0, FrozenActors = 0, Ghost = 0, Waiting = 0, GoingNow = 0;
    for (const FKind& Kind : Stage->Kinds) Standing += Kind.Standing;
    for (const FRubble& Entry : Stage->Rubble)
        if (Entry.Actor.IsValid())
        {
            ++Actors;
            if (Entry.bGoSlow) GoingNow += Entry.GoPieces.Num();
            Waiting += Entry.WaitPieces;
            if (Entry.FrozenTick >= 0) ++FrozenActors;
            if (Entry.bGhost) Ghost += Entry.Pieces;
        }
    return FString::Printf(TEXT("variable=%d placed=%d on_lot=%d lot_clear=%d carpet=%d glow_cards=%d modules=%d walls=%d floors=%d pillars=%d swapped=%d rubble=%d live_pieces=%d frozen_pieces=%d drawn_only_pieces=%d frozen_actors=%d frozen_by_force=%d woken=%d removed_pieces=%d removed_actors=%d fields=%d fields_destroyed=%d blasts=%d capped=%d at=(%.0f,%.0f,%.1f) yaw=%.0f dressing=%s place_ms=%.1f preload_ms=%.1f waiting_pieces=%d waited=%d fell_later=%d moving_not_frozen=%d clock=%.2f game_clock=%.2f skin_boxes=%d dark_cards=%d street_sunk=%d street_removed=%d collapsed=%d collapse_waiting=%d collapse_waves=%d street_late=%d hang_pieces=%d hang_rubble=%d hang_no_room=%d hang_kept_body=%d road_pieces=%d road_rubble=%d road_seen=%d crumbs_laid=%d crumbs_lying=%d crumbs_no_ground=%d hang_for_good=%d going_pieces=%d going_rubble=%d going_now=%d going_puffs=%d going_no_puff=%d going_mounds=%d going_mounds_lying=%d going_sent_again=%d going_last_x=%.0f going_last_y=%.0f going_last_puffs=%d going_under=%d going_took_longest=%.2f going_took_mean=%.2f"),
        CVarPalmHotelBlock.GetValueOnGameThread(), Stage->bPlaced ? 1 : 0, Stage->bOnLot ? 1 : 0, UPalmHotel::IsLotClear(Stage->GetWorld()) ? 1 : 0, Stage->CarpetTiles, Stage->GlowCards,
        Stage->bPlaced ? Standing : 0, Stage->Walls, Stage->Floors, Stage->Pillars, Stage->Swapped,
        Actors, Stage->LivePieces(), Stage->FrozenPieces(), Ghost, FrozenActors, Stage->FrozenByForce, Stage->Woken, Stage->RemovedPieces, Stage->RemovedActors, Stage->Fields.Num(),
        Stage->FieldsDestroyed, Stage->Blasts, Stage->Capped, Stage->Origin.X, Stage->Origin.Y, Stage->Origin.Z, Stage->Yaw, *Stage->DressingNow.ToString(),
        Stage->PlaceMs, Stage->PreloadMs, Waiting, Stage->WaitedPieces, Stage->FellLater, Stage->PassedOver, Stage->SimClock, Stage->GetWorld() ? Stage->GetWorld()->GetTimeSeconds() : 0.,
        Stage->SkinBoxes, Stage->DarkCards, Stage->StreetSunk, Stage->StreetGone, Stage->Collapsed, Stage->CollapseQueued, Stage->CollapseWaves, Stage->StreetLate,
        Stage->HangWokenPieces, Stage->HangWokenRubble, Stage->HangNoRoom, Stage->HangKept, Stage->RoadPieces, Stage->RoadRubble, Stage->RoadSeen, Stage->CrumbsLaid, Stage->CrumbsLying, Stage->CrumbsNoGround, Stage->HangForGood,
        Stage->GoSlowPieces, Stage->GoSlowRubble, GoingNow, Stage->GoPuffs, Stage->GoPuffsNone, Stage->GoMoundsLaid, Stage->GoMoundsLying, Stage->GoRekicks,
        Stage->GoLastAt.X, Stage->GoLastAt.Y, Stage->GoLastPuffs, Stage->GoUnder, Stage->GoTookMax, Stage->GoUnder > 0 ? Stage->GoTookSum / double(Stage->GoUnder) : 0.);
}

int32 UPalmPackBlock::Dress(UPrimitiveComponent* Component, FName Role, FName Dressing)
{
    if (!Component) return 0;
    if (Dressing.IsNone()) Dressing = GetDefault<UPalmHotelBlockSettings>()->Dressing;
    return UPalmPackPaint::Dress(Component, Dressing.ToString(), Role.ToString());
}

void UPalmPackBlock::DressAll(FName Dressing)
{
    DressingNow = Dressing;
    int32 Count = 0;
    TArray<AActor*> Holders;
    if (Block) Holders.Add(Block);
    for (const TWeakObjectPtr<AActor>& Module : ModuleActors)
        if (AActor* Actor = Module.Get()) Holders.Add(Actor);
    for (AActor* Holder : Holders)
    {
        TInlineComponentArray<UStaticMeshComponent*> Modules(Holder);
        for (UStaticMeshComponent* Module : Modules)
        {

            FName Role = NAME_None;
            for (const FName& Tag : Module->ComponentTags)
                if (Tag.ToString().StartsWith(TEXT("Role."))) Role = FName(*Tag.ToString().RightChop(5));
            if (Role.IsNone()) continue;
            Dress(Module, Role, Dressing);
            ++Count;

            const UStaticMesh* Shape = Module->GetStaticMesh();
            if (Shape && Shape->GetPathName().StartsWith(TEXT("/Engine/BasicShapes/")))
            {
                UMaterialInterface* Worn = Module->GetMaterial(0);
                UMaterialInterface* Plain = Shape->GetMaterial(0);
                Module->SetVisibility(Worn && Plain && Worn->GetBaseMaterial() != Plain->GetBaseMaterial());
            }
        }
    }
    for (const FRubble& Entry : Rubble)
        if (AActor* Actor = Entry.Actor.Get()) { UPalmPackPaint::DressActor(Actor, Dressing.ToString(), Entry.Role); ++Count; }
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTELBLOCK dressing=%s dressed=%d"), *Dressing.ToString(), Count);
}
