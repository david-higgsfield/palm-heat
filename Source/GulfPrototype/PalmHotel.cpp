#include "PalmHotel.h"
#include "PalmMap.h"
#include "PalmWorldInstances.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/ObjectLibrary.h"
#include "Engine/RectLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "StaticMeshResources.h"

namespace
{
TAutoConsoleVariable<int32> CVarHotelLot(TEXT("palm.HotelLot"), 0,
    TEXT("THE SOLSTICE off its lot, read once when the world begins play (start switch -PalmHotelLot=0|1). 0: as built. 1: the hotel is gone, its lot is a flat, walkable building site."));
TAutoConsoleVariable<int32> CVarHotelCarved(TEXT("palm.HotelCarved"), 0,
    TEXT("THE SOLSTICE out of its map tile, read once when the world begins play. 0: as built. 1: the carved tile and the hotel's part meshes. 2: the carved tile and the hotel as one mesh. 3: as 1, the parts kept out of the Lumen scene (no mesh cards of their own). Ignored when palm.HotelLot is 1."));
TAutoConsoleVariable<int32> CVarHotelFloat(TEXT("palm.HotelFloat"), 1,
    TEXT("With palm.HotelLot 1 only, read when the lot is cleared (start switch -PalmHotelFloat=0|1). 1: the level's instances that nothing drawn carries (plants over towers the map does not draw) go with the hotel. 0: they are counted and stay (for a comparison)."));

const TCHAR* const HotelRoot = TEXT("/Game/PalmHeat/Hotel/");
const FName TileName(TEXT("SM_T_N1_P0_0"));
const FName GroundName(TEXT("SM_C_N1_P0"));

const int32 ExpectedInstances = 62;
const int32 ExpectedGroups = 13;
const int32 ExpectedLights = 1;
const int32 ExpectedGroundLayers = 1;

const float SlabThickness = 400.f;

UStaticMesh* LoadHotelMesh(const TCHAR* Name)
{
    const FString Package = FString(HotelRoot) + Name;
    return FPackageName::DoesPackageExist(Package) ? LoadObject<UStaticMesh>(nullptr, *Package) : nullptr;
}

AStaticMeshActor* FindByMesh(UWorld& World, FName MeshName)
{
    for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
    {
        const UStaticMeshComponent* Comp = It->GetStaticMeshComponent();
        if (Comp && Comp->GetStaticMesh() && Comp->GetStaticMesh()->GetFName() == MeshName) return *It;
    }
    return nullptr;
}

int32 Triangles(const UStaticMesh* Mesh)
{
    return Mesh ? Mesh->GetNumTriangles(0) : 0;
}

bool SwapMesh(UStaticMeshComponent* Comp, UStaticMesh* Mesh)
{
    if (Comp->GetStaticMesh() == Mesh) return true;
    const UWorld* World = Comp->GetWorld();
    if (!World || !World->HasBegunPlay() || !Comp->IsRegistered()) return Comp->SetStaticMesh(Mesh);
    Comp->UnregisterComponent();
    const bool bTaken = Comp->SetStaticMesh(Mesh);
    Comp->RegisterComponent();
    return bTaken;
}

AStaticMeshActor* SpawnLike(UWorld& World, const AStaticMeshActor* Pattern, UStaticMesh* Mesh, bool bLumen)
{
    FActorSpawnParameters Params;
    Params.ObjectFlags |= RF_Transient;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AStaticMeshActor* Actor = World.SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Pattern->GetActorTransform(), Params);
    if (!Actor) return nullptr;
    const UStaticMeshComponent* From = Pattern->GetStaticMeshComponent();
    UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
    Comp->UnregisterComponent();
    Comp->SetMobility(From->Mobility);
    Comp->SetStaticMesh(Mesh);
    Comp->CastShadow = From->CastShadow;
    Comp->bCastDynamicShadow = From->bCastDynamicShadow;
    Comp->bCastStaticShadow = From->bCastStaticShadow;
    Comp->bAffectDynamicIndirectLighting = From->bAffectDynamicIndirectLighting && bLumen;
    Comp->bAffectDistanceFieldLighting = From->bAffectDistanceFieldLighting;
    Comp->bVisibleInRayTracing = From->bVisibleInRayTracing;
    Comp->bReceivesDecals = From->bReceivesDecals;
    Comp->LightingChannels = From->LightingChannels;
    Comp->bHiddenInGame = From->bHiddenInGame;
    Comp->SetVisibleFlag(From->GetVisibleFlag());
    Comp->SetCollisionProfileName(From->GetCollisionProfileName());
    Comp->SetCollisionEnabled(From->GetCollisionEnabled());
    Comp->SetGenerateOverlapEvents(From->GetGenerateOverlapEvents());
    Comp->SetCanEverAffectNavigation(From->CanEverAffectNavigation());
    Comp->RegisterComponent();
    Actor->Tags = Pattern->Tags;
    Actor->Tags.Add(TEXT("PalmHotel"));
    return Actor;
}

AStaticMeshActor* SpawnSlab(UWorld& World, UStaticMesh* Box)
{
    const FVector Size(UPalmHotel::LotMaxX - UPalmHotel::LotMinX, UPalmHotel::LotMaxY - UPalmHotel::LotMinY, SlabThickness);
    const FVector Centre = UPalmHotel::LotCentre() - FVector(0., 0., SlabThickness * .5);
    const FVector BoxSize = Box->GetBounds().BoxExtent * 2.;
    if (BoxSize.GetMin() < 1.) return nullptr;
    FActorSpawnParameters Params;
    Params.ObjectFlags |= RF_Transient;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AStaticMeshActor* Actor = World.SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),
        FTransform(FQuat::Identity, Centre - Box->GetBounds().Origin * (Size / BoxSize), Size / BoxSize), Params);
    if (!Actor) return nullptr;
    UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
    Comp->UnregisterComponent();
    Comp->SetMobility(EComponentMobility::Static);
    Comp->SetStaticMesh(Box);
    Comp->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
    Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Comp->SetGenerateOverlapEvents(false);
    Comp->SetCanEverAffectNavigation(false);
    Comp->SetCastShadow(false);
    Comp->bAffectDynamicIndirectLighting = false;
    Comp->bAffectDistanceFieldLighting = false;
    Comp->bVisibleInRayTracing = false;
    Comp->bReceivesDecals = false;
    Comp->SetHiddenInGame(true);
    Comp->RegisterComponent();
    Actor->Tags.Add(TEXT("PalmHotelLot"));
    return Actor;
}

int32 RemoveLotInstances(UWorld& World, int32& Groups, int32& WithCollision)
{
    int32 Removed = 0;
    for (TActorIterator<APalmWorldInstances> It(&World); It; ++It)
    {
        UHierarchicalInstancedStaticMeshComponent* Cluster = It->Instances;
        if (!Cluster) continue;
        TArray<int32> OnLot;
        FTransform Transform;
        for (int32 Index = 0; Index < Cluster->GetInstanceCount(); ++Index)
            if (Cluster->GetInstanceTransform(Index, Transform, true) && UPalmHotel::IsOnLot(Transform.GetLocation())) OnLot.Add(Index);
        if (OnLot.IsEmpty()) continue;
        ++Groups;
        const bool bSolid = Cluster->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
        const bool bRebuild = Cluster->bAutoRebuildTreeOnInstanceChanges;
        Cluster->bAutoRebuildTreeOnInstanceChanges = false;
        for (int32 K = OnLot.Num() - 1; K >= 0; --K)
            if (Cluster->RemoveInstance(OnLot[K]))
            {
                ++Removed;
                if (bSolid) ++WithCollision;
            }
        Cluster->bAutoRebuildTreeOnInstanceChanges = bRebuild;
        Cluster->BuildTreeIfOutdated(false, false);
    }
    return Removed;
}

const float FloatReach = 300.f;
const float FloatTouch = 30.f;
const int32 ExpectedFloating = 77;
const int32 ExpectedFloatingGroups = 27;

struct FLevelInstance
{
    UHierarchicalInstancedStaticMeshComponent* Cluster = nullptr;
    int32 Index = 0;
    FBox Box = FBox(ForceInit);
    double Under = -1.e12;
    bool bCarried = false;
    bool bChained = false;
    int32 Near = INDEX_NONE;
    double NearGap = -1.;
};

double BoxGap(const FBox& A, const FBox& B)
{
    const double X = FMath::Max3(0., A.Min.X - B.Max.X, B.Min.X - A.Max.X);
    const double Y = FMath::Max3(0., A.Min.Y - B.Max.Y, B.Min.Y - A.Max.Y);
    const double Z = FMath::Max3(0., A.Min.Z - B.Max.Z, B.Min.Z - A.Max.Z);
    return FMath::Sqrt(X * X + Y * Y + Z * Z);
}

bool TriangleTouchesBox(const FVector& A, const FVector& B, const FVector& C, const FBox& Box)
{
    const FVector Centre = Box.GetCenter(), H = Box.GetExtent();
    const FVector V[3] = { A - Centre, B - Centre, C - Centre };
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        const double Lo = FMath::Min3(V[0].Component(Axis), V[1].Component(Axis), V[2].Component(Axis));
        const double Hi = FMath::Max3(V[0].Component(Axis), V[1].Component(Axis), V[2].Component(Axis));
        if (Lo > H.Component(Axis) || Hi < -H.Component(Axis)) return false;
    }
    const FVector E[3] = { V[1] - V[0], V[2] - V[1], V[0] - V[2] };
    const FVector N = FVector::CrossProduct(E[0], E[1]);
    if (FMath::Abs(FVector::DotProduct(N, V[0])) > H.X * FMath::Abs(N.X) + H.Y * FMath::Abs(N.Y) + H.Z * FMath::Abs(N.Z)) return false;
    for (int32 I = 0; I < 3; ++I)
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            FVector U = FVector::ZeroVector;
            U.Component(Axis) = 1.;
            const FVector L = FVector::CrossProduct(U, E[I]);
            const double P0 = FVector::DotProduct(L, V[0]), P1 = FVector::DotProduct(L, V[1]), P2 = FVector::DotProduct(L, V[2]);
            const double R = H.X * FMath::Abs(L.X) + H.Y * FMath::Abs(L.Y) + H.Z * FMath::Abs(L.Z);
            if (FMath::Min3(P0, P1, P2) > R || FMath::Max3(P0, P1, P2) < -R) return false;
        }
    return true;
}

bool HeightOnTriangle(const FVector& A, const FVector& B, const FVector& C, double X, double Y, double& Z)
{
    const double D = (B.Y - C.Y) * (A.X - C.X) + (C.X - B.X) * (A.Y - C.Y);
    if (FMath::Abs(D) < 1.e-6) return false;
    const double U = ((B.Y - C.Y) * (X - C.X) + (C.X - B.X) * (Y - C.Y)) / D;
    const double V = ((C.Y - A.Y) * (X - C.X) + (A.X - C.X) * (Y - C.Y)) / D;
    if (U < 0. || V < 0. || U + V > 1.) return false;
    Z = U * A.Z + V * B.Z + (1. - U - V) * C.Z;
    return true;
}

int32 HideFloatingInstances(UWorld& World, bool bHide)
{
    const double Start = FPlatformTime::Seconds();
    TArray<FLevelInstance> Items;
    FBox All(ForceInit);
    for (TActorIterator<APalmWorldInstances> It(&World); It; ++It)
    {
        UHierarchicalInstancedStaticMeshComponent* Cluster = It->Instances;
        const UStaticMesh* Mesh = Cluster ? Cluster->GetStaticMesh() : nullptr;
        if (!Mesh || It->IsHidden() || !Cluster->IsVisible() || Cluster->bHiddenInGame) continue;
        const FBox Local = Mesh->GetBoundingBox();
        FTransform Transform;
        for (int32 Index = 0; Index < Cluster->GetInstanceCount(); ++Index)
        {
            if (!Cluster->GetInstanceTransform(Index, Transform, true)) continue;
            FLevelInstance& Item = Items.AddDefaulted_GetRef();
            Item.Cluster = Cluster;
            Item.Index = Index;
            Item.Box = Local.TransformBy(Transform);
            All += Item.Box;
        }
    }
    if (Items.IsEmpty())
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTEL_LOT floating_hidden=0 groups=0 solid=0 instances=0 (no drawn level instance)"));
        return 0;
    }
    All = All.ExpandBy(FloatReach + 1.);
    double Cell = 1000.;
    while ((All.GetSize().X / Cell + 1.) * (All.GetSize().Y / Cell + 1.) > 4.e6) Cell *= 2.;
    const int32 Nx = int32(All.GetSize().X / Cell) + 1, Ny = int32(All.GetSize().Y / Cell) + 1;
    TArray<TArray<int32>> Cells;
    Cells.SetNum(Nx * Ny);
    const auto CellRange = [&All, Cell, Nx, Ny](const FBox& B, int32& X0, int32& X1, int32& Y0, int32& Y1)
    {
        X0 = int32(FMath::Clamp((B.Min.X - All.Min.X) / Cell, 0., double(Nx - 1)));
        X1 = int32(FMath::Clamp((B.Max.X - All.Min.X) / Cell, 0., double(Nx - 1)));
        Y0 = int32(FMath::Clamp((B.Min.Y - All.Min.Y) / Cell, 0., double(Ny - 1)));
        Y1 = int32(FMath::Clamp((B.Max.Y - All.Min.Y) / Cell, 0., double(Ny - 1)));
    };
    int32 X0, X1, Y0, Y1;
    for (int32 I = 0; I < Items.Num(); ++I)
    {
        CellRange(Items[I].Box.ExpandBy(FloatReach), X0, X1, Y0, Y1);
        for (int32 Y = Y0; Y <= Y1; ++Y)
            for (int32 X = X0; X <= X1; ++X) Cells[Y * Nx + X].Add(I);
    }

    int32 Drawn = 0, Unread = 0;
    int64 Triangles = 0;
    TArray<FVector> Points;
    for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
    {
        const UStaticMeshComponent* Comp = It->GetStaticMeshComponent();
        const UStaticMesh* Mesh = Comp ? Comp->GetStaticMesh() : nullptr;
        if (!Mesh || It->IsHidden() || !Comp->IsVisible() || Comp->bHiddenInGame) continue;
        ++Drawn;
        const FStaticMeshRenderData* Data = Mesh->GetRenderData();
        const FStaticMeshLODResources* Lod = Data && Data->LODResources.Num() > 0 ? &Data->LODResources[0] : nullptr;
        const FPositionVertexBuffer* Positions = Lod ? &Lod->VertexBuffers.PositionVertexBuffer : nullptr;
        const int32 NumPoints = Positions && Positions->GetVertexData() ? int32(Positions->GetNumVertices()) : 0;
        const int32 NumIndices = NumPoints > 0 ? Lod->IndexBuffer.GetNumIndices() : 0;
        if (NumPoints == 0 || NumIndices < 3 || Lod->IndexBuffer.GetArrayView().Num() != NumIndices)
        {
            ++Unread;
            const FBox Near = Comp->Bounds.GetBox().ExpandBy(FloatReach);
            for (FLevelInstance& Item : Items)
                if (Near.Intersect(Item.Box)) Item.bCarried = true;
            continue;
        }
        const FIndexArrayView Indices = Lod->IndexBuffer.GetArrayView();
        const FTransform& ToWorld = Comp->GetComponentTransform();
        Points.SetNumUninitialized(NumPoints);
        for (int32 P = 0; P < NumPoints; ++P) Points[P] = ToWorld.TransformPosition(FVector(Positions->VertexPosition(P)));
        for (int32 T = 0; T + 2 < NumIndices; T += 3)
        {
            const int32 I0 = int32(Indices[T]), I1 = int32(Indices[T + 1]), I2 = int32(Indices[T + 2]);
            if (I0 >= NumPoints || I1 >= NumPoints || I2 >= NumPoints) continue;
            const FVector& A = Points[I0];
            const FVector& B = Points[I1];
            const FVector& C = Points[I2];
            FBox Tri(ForceInit);
            Tri += A;
            Tri += B;
            Tri += C;
            if (!Tri.Intersect(All)) continue;
            ++Triangles;
            CellRange(Tri, X0, X1, Y0, Y1);
            for (int32 Y = Y0; Y <= Y1; ++Y)
                for (int32 X = X0; X <= X1; ++X)
                    for (const int32 I : Cells[Y * Nx + X])
                    {
                        FLevelInstance& Item = Items[I];
                        const FVector Mid = Item.Box.GetCenter();
                        double Z = 0.;
                        if (Mid.X >= Tri.Min.X && Mid.X <= Tri.Max.X && Mid.Y >= Tri.Min.Y && Mid.Y <= Tri.Max.Y && Tri.Min.Z <= Mid.Z
                            && HeightOnTriangle(A, B, C, Mid.X, Mid.Y, Z) && Z <= Mid.Z && Z > Item.Under) Item.Under = Z;
                        if (Item.bCarried) continue;
                        const FBox Reach = Item.Box.ExpandBy(FloatReach);
                        if (Reach.Intersect(Tri) && TriangleTouchesBox(A, B, C, Reach)) Item.bCarried = true;
                    }
        }
    }

    TArray<int32> Queue;
    for (int32 I = 0; I < Items.Num(); ++I)
        if (Items[I].bCarried) Queue.Add(I);
    for (int32 Q = 0; Q < Queue.Num(); ++Q)
    {
        const FBox Reach = Items[Queue[Q]].Box.ExpandBy(FloatTouch);
        CellRange(Reach, X0, X1, Y0, Y1);
        for (int32 Y = Y0; Y <= Y1; ++Y)
            for (int32 X = X0; X <= X1; ++X)
                for (const int32 J : Cells[Y * Nx + X])
                {
                    FLevelInstance& Other = Items[J];
                    if (Other.bCarried || Other.bChained || !Reach.Intersect(Other.Box)) continue;
                    Other.bChained = true;
                    Queue.Add(J);
                }
    }

    for (int32 I = 0; I < Items.Num(); ++I)
    {
        FLevelInstance& Item = Items[I];
        if (Item.bCarried) continue;
        CellRange(Item.Box.ExpandBy(FloatReach), X0, X1, Y0, Y1);
        for (int32 Y = Y0; Y <= Y1; ++Y)
            for (int32 X = X0; X <= X1; ++X)
                for (const int32 J : Cells[Y * Nx + X])
                {
                    if (J == I || !(Items[J].bCarried || Items[J].bChained)) continue;
                    const double Gap = BoxGap(Item.Box, Items[J].Box);
                    if (Gap <= FloatReach && (Item.Near == INDEX_NONE || Gap < Item.NearGap))
                    {
                        Item.Near = J;
                        Item.NearGap = Gap;
                    }
                }
    }

    TMap<UHierarchicalInstancedStaticMeshComponent*, TArray<int32>> Floating;
    int32 Found = 0, Chained = 0, Hanging = 0;
    for (const FLevelInstance& Item : Items)
    {
        const bool bFloats = !Item.bCarried && !Item.bChained;
        const bool bNothingUnder = Item.Under < -1.e11;
        const double Above = bNothingUnder ? -1. : (Item.Box.Min.Z - Item.Under) / 100.;
        const bool bHangs = bNothingUnder || Above > FloatReach / 100.;
        if (bFloats)
        {
            ++Found;
            Floating.FindOrAdd(Item.Cluster).Add(Item.Index);
        }
        else if (Item.bChained) ++Chained;
        if (!bFloats && bHangs) ++Hanging;
        if (!bFloats && !bHangs) continue;

        const UStaticMesh* Mesh = Item.Cluster->GetStaticMesh();
        const UMaterialInterface* Material = Mesh->GetMaterial(0);
        const FVector Mid = Item.Box.GetCenter(), Size = Item.Box.GetSize();
        const FLevelInstance* Near = Item.Near != INDEX_NONE ? &Items[Item.Near] : nullptr;
        UE_LOG(LogTemp, Verbose, TEXT("PALM_HOTEL_FLOAT %s actor=%s index=%d mesh=%s material=%s at=(%.0f,%.0f,%.0f) size=(%.0f,%.0f,%.0f) lowest=%.0f above_m=%.1f solid=%d near_cm=%.0f near=%s"),
            bFloats ? (bHide ? TEXT("hidden") : TEXT("floating")) : Item.bChained ? TEXT("kept_chain") : TEXT("kept_carried"), *Item.Cluster->GetOwner()->GetName(), Item.Index,
            *Mesh->GetName(), Material ? *Material->GetName() : TEXT("-"), Mid.X, Mid.Y, Mid.Z, Size.X, Size.Y, Size.Z, Item.Box.Min.Z, Above,
            Item.Cluster->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0, Item.NearGap,
            Near ? *FString::Printf(TEXT("%s/%d/%s"), *Near->Cluster->GetOwner()->GetName(), Near->Index, *Near->Cluster->GetStaticMesh()->GetName()) : TEXT("-"));
    }
    int32 Hidden = 0, Solid = 0;
    for (TPair<UHierarchicalInstancedStaticMeshComponent*, TArray<int32>>& Group : Floating)
    {
        if (!bHide) break;
        UHierarchicalInstancedStaticMeshComponent* Cluster = Group.Key;
        Group.Value.Sort();
        const bool bSolid = Cluster->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
        const bool bRebuild = Cluster->bAutoRebuildTreeOnInstanceChanges;
        Cluster->bAutoRebuildTreeOnInstanceChanges = false;
        for (int32 K = Group.Value.Num() - 1; K >= 0; --K)
            if (Cluster->RemoveInstance(Group.Value[K]))
            {
                ++Hidden;
                if (bSolid) ++Solid;
            }
        Cluster->bAutoRebuildTreeOnInstanceChanges = bRebuild;
        Cluster->BuildTreeIfOutdated(false, false);
    }
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTEL_LOT floating_hidden=%d found=%d groups=%d solid=%d instances=%d drawn_actors=%d triangles=%lld unread=%d kept_by_chain=%d kept_hanging=%d reach_cm=%.0f touch_cm=%.0f ms=%.1f"),
        Hidden, Found, Floating.Num(), Solid, Items.Num(), Drawn, Triangles, Unread, Chained, Hanging, FloatReach, FloatTouch, (FPlatformTime::Seconds() - Start) * 1000.0);
    if (Found != ExpectedFloating || Floating.Num() != ExpectedFloatingGroups)
        UE_LOG(LogTemp, Warning, TEXT("PALM_HOTEL_LOT floating instances: %d in %d groups found, %d in %d expected (only instances that nothing drawn carries were touched)"),
            Found, Floating.Num(), ExpectedFloating, ExpectedFloatingGroups);
    return Hidden;
}

bool LotWanted()
{

    static bool bSwitchRead = false;
    if (!bSwitchRead)
    {
        bSwitchRead = true;
        int32 Value = 0;
        if (FParse::Value(FCommandLine::Get(), TEXT("PalmHotelLot="), Value)) CVarHotelLot->Set(Value, ECVF_SetByCommandline);
        else if (FParse::Param(FCommandLine::Get(), TEXT("PalmHotelLot"))) CVarHotelLot->Set(1, ECVF_SetByCommandline);
    }
    return CVarHotelLot.GetValueOnGameThread() == 1;
}

UPalmHotel* HotelOf(const UObject* WorldContext, UWorld** OutWorld = nullptr)
{
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
    if (OutWorld) *OutWorld = World;
    return World && PalmMap::Of(World).bHotelLot ? World->GetSubsystem<UPalmHotel>() : nullptr;
}
}

bool UPalmHotel::IsLotClear(const UObject* WorldContext)
{
    const UPalmHotel* Hotel = HotelOf(WorldContext);
    return Hotel && Hotel->bLotCleared;
}

bool UPalmHotel::EnsureLotCleared(UObject* WorldContext, bool bEvenIfOff)
{
    UWorld* World = nullptr;
    UPalmHotel* Hotel = HotelOf(WorldContext, &World);
    if (!Hotel) return false;
    if (!Hotel->bLotCleared && (bEvenIfOff || LotWanted())) Hotel->ClearLot(*World);
    return Hotel->bLotCleared;
}

FString UPalmHotel::GetLotSummary(const UObject* WorldContext)
{
    const UPalmHotel* Hotel = HotelOf(WorldContext);
    return Hotel ? Hotel->LotSummary : FString();
}

TStatId UPalmHotel::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UPalmHotel, STATGROUP_Tickables);
}

void UPalmHotel::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!PalmMap::Of(&World).bHotelLot) return;
    if (LotWanted())
    {
        ClearLot(World);
        return;
    }
    if (bLotTried) return;
    int32 Mode = CVarHotelCarved.GetValueOnGameThread();
    if (FParse::Param(FCommandLine::Get(), TEXT("PalmHotelCarved"))) Mode = 1;
    FParse::Value(FCommandLine::Get(), TEXT("PalmHotelCarved="), Mode);
    if (Mode >= 1 && Mode <= 3) Carve(World, Mode);
}

bool UPalmHotel::ClearLot(UWorld& World)
{
    if (bLotTried) return bLotCleared;
    bLotTried = true;
    const double Start = FPlatformTime::Seconds();

    AStaticMeshActor* Tile = FindByMesh(World, TileName);
    if (!Tile) Tile = FindByMesh(World, TEXT("SM_T_N1_P0_0_NoSolstice"));
    AStaticMeshActor* Ground = FindByMesh(World, GroundName);
    if (!Ground) Ground = FindByMesh(World, TEXT("SM_C_N1_P0_NoSolstice"));

    UStaticMesh* TileCarved = LoadHotelMesh(TEXT("Lot/SM_T_N1_P0_0"));
    UStaticMesh* GroundCarved = LoadHotelMesh(TEXT("Lot/SM_C_N1_P0"));
    UStaticMesh* Box = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMeshComponent* TileComp = Tile ? Tile->GetStaticMeshComponent() : nullptr;
    UStaticMeshComponent* GroundComp = Ground ? Ground->GetStaticMeshComponent() : nullptr;
    UStaticMesh* TileBuilt = TileComp ? TileComp->GetStaticMesh() : nullptr;
    UStaticMesh* GroundBuilt = GroundComp ? GroundComp->GetStaticMesh() : nullptr;

    if (!TileComp || !GroundComp || !TileCarved || !GroundCarved || !Box
        || TileCarved->GetStaticMaterials().Num() != TileBuilt->GetStaticMaterials().Num()
        || Triangles(TileCarved) > Triangles(TileBuilt) || Triangles(GroundCarved) > Triangles(GroundBuilt))
    {
        LotSummary = FString::Printf(TEXT("PALM_HOTEL_LOT refused tile_actor=%d ground_actor=%d tile=%d carved=%d slots=%d/%d ground=%d carved=%d box=%d (carved=0: the asset under %sLot is missing): as built"),
            TileComp ? 1 : 0, GroundComp ? 1 : 0, Triangles(TileBuilt), Triangles(TileCarved),
            TileCarved ? TileCarved->GetStaticMaterials().Num() : 0, TileBuilt ? TileBuilt->GetStaticMaterials().Num() : 0,
            Triangles(GroundBuilt), Triangles(GroundCarved), Box ? 1 : 0, HotelRoot);
        UE_LOG(LogTemp, Error, TEXT("%s"), *LotSummary);
        return false;
    }
    if (!SwapMesh(TileComp, TileCarved))
    {
        LotSummary = TEXT("PALM_HOTEL_LOT refused: the tile's component did not take the carved mesh: as built");
        UE_LOG(LogTemp, Error, TEXT("%s"), *LotSummary);
        return false;
    }
    if (!SwapMesh(GroundComp, GroundCarved))
    {
        SwapMesh(TileComp, TileBuilt);
        LotSummary = TEXT("PALM_HOTEL_LOT refused: the collision tile's component did not take the carved mesh: as built");
        UE_LOG(LogTemp, Error, TEXT("%s"), *LotSummary);
        return false;
    }

    for (AStaticMeshActor* Part : Parts)
        if (Part) Part->Destroy();
    Parts.Reset();
    if (Collision) Collision->Destroy();
    Collision = nullptr;
    int32 Groups = 0, Solid = 0;
    const int32 Instances = RemoveLotInstances(World, Groups, Solid);
    Slab = SpawnSlab(World, Box);
    bLotCleared = true;
    LotSummary = FString::Printf(TEXT("PALM_HOTEL_LOT cleared=1 tile=%d->%d slots=%d ground=%d->%d hotel_meshes=0 instances=%d groups=%d solid=%d slab=%d lot=(%.0f..%.0f,%.0f..%.0f,z%.0f) begun=%d ms=%.1f"),
        Triangles(TileBuilt), Triangles(TileCarved), TileComp->GetNumMaterials(), Triangles(GroundBuilt), Triangles(GroundCarved),
        Instances, Groups, Solid, Slab ? 1 : 0, LotMinX, LotMaxX, LotMinY, LotMaxY, LotGroundZ, World.HasBegunPlay() ? 1 : 0,
        (FPlatformTime::Seconds() - Start) * 1000.0);
    UE_LOG(LogTemp, Display, TEXT("%s"), *LotSummary);
    if (Instances != ExpectedInstances || Groups != ExpectedGroups)
        UE_LOG(LogTemp, Warning, TEXT("PALM_HOTEL_LOT instances on the lot: %d in %d groups removed, %d in %d expected (nothing outside the lot was touched)"),
            Instances, Groups, ExpectedInstances, ExpectedGroups);
    if (!Slab) UE_LOG(LogTemp, Warning, TEXT("PALM_HOTEL_LOT no slab could be laid: simulated bodies sink to the street's level on the lot"));

    int32 Float = CVarHotelFloat.GetValueOnGameThread();
    FParse::Value(FCommandLine::Get(), TEXT("PalmHotelFloat="), Float);
    HideFloatingInstances(World, Float != 0);

    if (World.HasBegunPlay()) KeepLotClear(World);
    else World.OnWorldBeginPlay.AddUObject(this, &UPalmHotel::AfterBeginPlay);
    return true;
}

void UPalmHotel::AfterBeginPlay()
{
    if (UWorld* World = GetWorld()) KeepLotClear(*World);
}

void UPalmHotel::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (UWorld* World = GetWorld(); World && bLotCleared && World->HasBegunPlay()) KeepLotClear(*World);
}

void UPalmHotel::KeepLotClear(UWorld& World)
{

    if (!bLightDone)
    {
        int32 Rig = 0, Hidden = 0;
        for (TActorIterator<ARectLight> It(&World); It; ++It)
        {
            if (!It->GetName().StartsWith(TEXT("PalmLobbyLight_"))) continue;
            ++Rig;
            if (!IsOnLot(It->GetActorLocation())) continue;
            It->SetActorHiddenInGame(true);
            ++Hidden;
        }
        if (Rig > 0 || ++LightLooks > 900)
        {
            bLightDone = true;
            LotSummary += FString::Printf(TEXT(" lights=%d/%d"), Hidden, Rig);
            UE_LOG(LogTemp, Display, TEXT("PALM_HOTEL_LOT lights of the rig=%d hidden_on_the_lot=%d"), Rig, Hidden);
            if (Hidden != ExpectedLights)
                UE_LOG(LogTemp, Warning, TEXT("PALM_HOTEL_LOT lights on the lot: %d hidden, %d expected (nothing outside the lot was touched)"), Hidden, ExpectedLights);
        }
    }

    AActor* Layers = GroundLayers.Get();
    if (!Layers)
    {
        Layers = FindObjectFast<AActor>(World.PersistentLevel, TEXT("PalmGroundLayers"));
        GroundLayers = Layers;
        GroundLayerComponents = 0;
    }
    if (Layers && Layers->GetInstanceComponents().Num() != GroundLayerComponents)
    {
        GroundLayerComponents = Layers->GetInstanceComponents().Num();
        const FBox Lot(FVector(LotMinX - 25., LotMinY - 25., -100000.), FVector(LotMaxX + 25., LotMaxY + 25., 100000.));
        int32 Hidden = 0;
        for (UActorComponent* Component : Layers->GetInstanceComponents())
            if (UStaticMeshComponent* Layer = Cast<UStaticMeshComponent>(Component); Layer && Lot.IsInside(Layer->Bounds.GetBox()))
            {
                if (!Layer->bHiddenInGame) Layer->SetHiddenInGame(true);
                ++Hidden;
            }
        LotSummary += FString::Printf(TEXT(" ground_layers=%d/%d"), Hidden, GroundLayerComponents);
        UE_LOG(LogTemp, Display, TEXT("PALM_HOTEL_LOT ground layers=%d hidden_on_the_lot=%d"), GroundLayerComponents, Hidden);
        if (Hidden != ExpectedGroundLayers)
            UE_LOG(LogTemp, Warning, TEXT("PALM_HOTEL_LOT ground layers on the lot: %d hidden, %d expected (nothing outside the lot was touched)"), Hidden, ExpectedGroundLayers);
    }
}

void UPalmHotel::Carve(UWorld& World, int32 Mode)
{
    const double Start = FPlatformTime::Seconds();
    AStaticMeshActor* Tile = FindByMesh(World, TileName);
    AStaticMeshActor* Ground = FindByMesh(World, GroundName);
    UStaticMesh* TileCarved = LoadHotelMesh(TEXT("SM_T_N1_P0_0_NoSolstice"));
    UStaticMesh* GroundCarved = LoadHotelMesh(TEXT("SM_C_N1_P0_NoSolstice"));
    UStaticMesh* OwnGround = LoadHotelMesh(TEXT("SM_Solstice_Collision"));
    TArray<UStaticMesh*> Meshes;
    if (Mode == 2)
    {
        if (UStaticMesh* One = LoadHotelMesh(TEXT("SM_Solstice"))) Meshes.Add(One);
    }
    else
    {
        UObjectLibrary* Library = UObjectLibrary::CreateLibrary(UStaticMesh::StaticClass(), false, false);
        Library->LoadAssetDataFromPath(FString(HotelRoot) + TEXT("Parts"));
        Library->LoadAssetsFromAssetData();
        Library->GetObjects<UStaticMesh>(Meshes);
        Meshes.Sort([](const UStaticMesh& A, const UStaticMesh& B) { return A.GetName() < B.GetName(); });
    }
    int32 Own = 0;
    for (const UStaticMesh* Mesh : Meshes) Own += Triangles(Mesh);
    UStaticMeshComponent* TileComp = Tile ? Tile->GetStaticMeshComponent() : nullptr;
    UStaticMeshComponent* GroundComp = Ground ? Ground->GetStaticMeshComponent() : nullptr;
    UStaticMesh* TileBuilt = TileComp ? TileComp->GetStaticMesh() : nullptr;
    UStaticMesh* GroundBuilt = GroundComp ? GroundComp->GetStaticMesh() : nullptr;

    if (!TileComp || !GroundComp || !TileCarved || !GroundCarved || !OwnGround || Meshes.IsEmpty()
        || Triangles(TileCarved) + Own != Triangles(TileBuilt) || Triangles(GroundCarved) + Triangles(OwnGround) != Triangles(GroundBuilt))
    {
        UE_LOG(LogTemp, Error, TEXT("PALM_HOTEL_CARVED refused mode=%d tile=%d carved=%d own=%d meshes=%d ground=%d carved=%d own=%d: as built"),
            Mode, Triangles(TileBuilt), Triangles(TileCarved), Own, Meshes.Num(), Triangles(GroundBuilt), Triangles(GroundCarved), Triangles(OwnGround));
        return;
    }

    if (!TileComp->SetStaticMesh(TileCarved))
    {
        UE_LOG(LogTemp, Error, TEXT("PALM_HOTEL_CARVED refused mode=%d: the tile's component did not take the carved mesh: as built"), Mode);
        return;
    }
    if (!GroundComp->SetStaticMesh(GroundCarved))
    {
        TileComp->SetStaticMesh(TileBuilt);
        UE_LOG(LogTemp, Error, TEXT("PALM_HOTEL_CARVED refused mode=%d: the collision tile's component did not take the carved mesh: as built"), Mode);
        return;
    }
    for (UStaticMesh* Mesh : Meshes)
        if (AStaticMeshActor* Part = SpawnLike(World, Tile, Mesh, Mode != 3)) Parts.Add(Part);
    Collision = SpawnLike(World, Ground, OwnGround, true);
    UE_LOG(LogTemp, Display, TEXT("PALM_HOTEL_CARVED mode=%d tile=%d->%d parts=%d part_triangles=%d ground=%d->%d own_ground=%d slots=%d ms=%.1f"),
        Mode, Triangles(TileBuilt), Triangles(TileCarved), Parts.Num(), Own, Triangles(GroundBuilt), Triangles(GroundCarved),
        Triangles(OwnGround), TileComp->GetNumMaterials(), (FPlatformTime::Seconds() - Start) * 1000.0);
}
