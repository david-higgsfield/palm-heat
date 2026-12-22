#include "PalmGroundFinish.h"
#include "PalmMap.h"
#include "GulfCharacter.h"
#include "PalmController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
enum class EPalmGroundRow : uint8
{
    Material,
    DecalLayer,
    DecalExtra,
    FloorLayer
};
struct FPalmGroundRow
{
    const TCHAR* Mesh;
    int32 Slot;
    const TCHAR* Expected;
    EPalmGroundRow Kind;
    const TCHAR* Material;
    const TCHAR* LayerMesh;
    int32 Sort;
};

#include "PalmGroundTable.inl"

TAutoConsoleVariable<int32> CVarGroundReal(TEXT("palm.Ground.Real"), 0,
    TEXT("1: in new mode the carriageway and the sidewalk wear the scanned surfaces of /Game/PalmHeat/GroundReal. 0: the G0a repair alone."),
    ECVF_Default);

enum class ERowState : uint8 { Pending, Applied, NoComponent, NoAsset, NoSlot, Unexpected, Usage };
const TCHAR* RowStateName(ERowState S)
{
    switch (S)
    {
    case ERowState::Applied: return TEXT("applied");
    case ERowState::NoComponent: return TEXT("missing_component");
    case ERowState::NoAsset: return TEXT("missing_asset");
    case ERowState::NoSlot: return TEXT("missing_slot");
    case ERowState::Unexpected: return TEXT("unexpected");
    case ERowState::Usage: return TEXT("usage");
    default: return TEXT("pending");
    }
}
const TCHAR* KindName(EPalmGroundRow K)
{
    switch (K)
    {
    case EPalmGroundRow::Material: return TEXT("material");
    case EPalmGroundRow::DecalLayer: return TEXT("decal_layer");
    case EPalmGroundRow::DecalExtra: return TEXT("decal_extra");
    default: return TEXT("floor_layer");
    }
}

struct FSlotChange
{
    TWeakObjectPtr<UStaticMeshComponent> Component;
    int32 Slot = 0;

    TWeakObjectPtr<UMaterialInterface> OldOverride;
    TWeakObjectPtr<UMaterialInterface> New;
    bool bEmpty = false;
};
struct FState
{
    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<AActor> LayerActor;
    TArray<FSlotChange> Slots;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Layers;

    TArray<TStrongObjectPtr<UObject>> Keep;
    TWeakObjectPtr<UMaterialParameterCollection> Collection;
    TArray<ERowState> RowStates;

    TArray<FSlotChange> RealSlots;
    TArray<ERowState> RealRowStates;
    bool bRealLoaded = false;
    bool bRealOn = false;
    int32 RealApplied = 0, RealMissing = 0, RealUnexpected = 0, RealUsage = 0;
    double RealCompileMs = 0.;
    FString RealSummary;
    bool bInitialized = false;
    bool bLoaded = false;
    bool bOld = true;
    bool bExcludeSet = false;
    int32 SavedExcludeDecals = 0;
    const TCHAR* SwitchSource = TEXT("default");
    int32 Applied = 0, Missing = 0, Unexpected = 0, Usage = 0, Collision = 0;
    double CompileMs = 0.;
    FString Summary;
    FDelegateHandle CleanupHandle, ExitHandle;

    void Reset()
    {
        World.Reset(); LayerActor.Reset(); Slots.Reset(); Layers.Reset(); Keep.Reset(); Collection.Reset(); RowStates.Reset();
        RealSlots.Reset(); RealRowStates.Reset(); RealSummary.Reset();
        bRealLoaded = bRealOn = false;
        RealApplied = RealMissing = RealUnexpected = RealUsage = 0;
        RealCompileMs = 0.;
        bInitialized = bLoaded = bExcludeSet = false;
        bOld = true;
        SwitchSource = TEXT("default");
        Applied = Missing = Unexpected = Usage = Collision = 0;
        CompileMs = 0.;
    }
};
FState State;

int32 OldGroundSwitch()
{
    if (FParse::Param(FCommandLine::Get(), TEXT("PalmOldGround"))) return 1;
    if (FPlatformMisc::GetEnvironmentVariable(TEXT("PALM_OLD_GROUND")).TrimStartAndEnd() == TEXT("1")) return 2;
    return 0;
}

void LogSummary()
{
    State.Summary = FString::Printf(TEXT("PALM_GROUND mode=%s rows=%d applied=%d layers=%d missing=%d unexpected=%d usage=%d collision=%d compile_ms=%.0f switch=%s loaded=%d"),
        State.bOld ? TEXT("old") : TEXT("new"), int32(UE_ARRAY_COUNT(PalmGroundRows)), State.Applied, State.Layers.Num(), State.Missing,
        State.Unexpected, State.Usage, State.Collision, State.CompileMs, State.SwitchSource, State.bLoaded ? 1 : 0);
    UE_LOG(LogTemp, Display, TEXT("%s"), *State.Summary);
}

void ExcludeDecalsFromRayTracing(bool bExclude)
{
    if (!GetDefault<UPalmGroundSettings>()->bExcludeDecalsFromRayTracing) return;
    IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.ExcludeDecals"));
    if (!Var) return;
    if (bExclude && !State.bExcludeSet)
    {
        State.SavedExcludeDecals = Var->GetInt();
        Var->Set(1, ECVF_SetByCode);
        State.bExcludeSet = true;
    }
    else if (!bExclude && State.bExcludeSet)
    {
        Var->Set(State.SavedExcludeDecals, ECVF_SetByCode);
        State.bExcludeSet = false;
    }
}

UStaticMeshComponent* AddLayer(UWorld* World, UStaticMeshComponent* Tile, UStaticMesh* Mesh, UMaterialInterface* Material, int32 Sort, bool bDecal)
{
    AActor* Owner = State.LayerActor.Get();
    if (!Owner)
    {
        FActorSpawnParameters Spawn;
        Spawn.Name = TEXT("PalmGroundLayers");
        Spawn.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
        Spawn.ObjectFlags |= RF_Transient;
        Spawn.OverrideLevel = World->PersistentLevel;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Owner = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Spawn);
        if (!Owner) return nullptr;
        Owner->SetActorEnableCollision(false);
        State.LayerActor = Owner;
    }
    UStaticMeshComponent* Layer = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
    Layer->SetMobility(EComponentMobility::Static);
    Layer->SetStaticMesh(Mesh);
    Layer->SetMaterial(0, Material);

    Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Layer->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
    Layer->SetGenerateOverlapEvents(false);
    Layer->SetCanEverAffectNavigation(false);
    Layer->SetCastShadow(false);
    Layer->SetReceivesDecals(!bDecal);
    if (bDecal)
    {

        Layer->SetVisibleInRayTracing(false);
        Layer->SetAffectDistanceFieldLighting(false);
        Layer->SetAffectDynamicIndirectLighting(false);
        Layer->SetTranslucentSortPriority(Sort);
    }
    Layer->SetWorldTransform(Tile->GetComponentTransform());
    Layer->SetVisibility(false);
    Owner->AddInstanceComponent(Layer);
    Layer->RegisterComponent();
    if (Layer->GetCollisionEnabled() != ECollisionEnabled::NoCollision) ++State.Collision;
    State.Layers.Add(Layer);
    return Layer;
}

void Load(UWorld* World)
{
    State.bLoaded = true;
    const int32 Num = UE_ARRAY_COUNT(PalmGroundRows);
    State.RowStates.Init(ERowState::Pending, Num);

    TSet<FName> Wanted;
    for (const FPalmGroundRow& Row : PalmGroundRows) Wanted.Add(FName(Row.Mesh));
    TMultiMap<FName, UStaticMeshComponent*> ByMesh;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        TInlineComponentArray<UStaticMeshComponent*> Components(*It);
        for (UStaticMeshComponent* Component : Components)
            if (const UStaticMesh* Mesh = Component->GetStaticMesh(); Mesh && Wanted.Contains(Mesh->GetFName()))
                ByMesh.Add(Mesh->GetFName(), Component);
    }

    TMap<FString, UObject*> Loaded;
    auto LoadAsset = [&Loaded](const TCHAR* Path, UClass* Class) -> UObject*
    {
        if (!Path || !*Path) return nullptr;
        if (UObject** Found = Loaded.Find(Path)) return *Found;
        UObject* Asset = StaticLoadObject(Class, nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
        if (Asset) State.Keep.Emplace(Asset);
        else UE_LOG(LogTemp, Warning, TEXT("PALM_GROUND_ASSET missing %s"), Path);
        Loaded.Add(Path, Asset);
        return Asset;
    };
    UMaterialInterface* Empty = Cast<UMaterialInterface>(LoadAsset(PalmGroundEmptySlot, UMaterialInterface::StaticClass()));
    State.Collection = Cast<UMaterialParameterCollection>(LoadAsset(PalmGroundCollection, UMaterialParameterCollection::StaticClass()));
    TArray<UMaterialInterface*> Materials;
    TArray<UStaticMesh*> Meshes;
    Materials.SetNumZeroed(Num);
    Meshes.SetNumZeroed(Num);
    for (int32 I = 0; I < Num; ++I)
    {
        Materials[I] = Cast<UMaterialInterface>(LoadAsset(PalmGroundRows[I].Material, UMaterialInterface::StaticClass()));
        Meshes[I] = Cast<UStaticMesh>(LoadAsset(PalmGroundRows[I].LayerMesh, UStaticMesh::StaticClass()));
    }

    if (FApp::CanEverRender())
    {
        const double Start = FPlatformTime::Seconds();
        for (const TStrongObjectPtr<UObject>& Object : State.Keep)
            if (UMaterialInterface* Material = Cast<UMaterialInterface>(Object.Get())) Material->EnsureIsComplete();
        State.CompileMs = (FPlatformTime::Seconds() - Start) * 1000.;
    }

    auto AddSlot = [](UStaticMeshComponent* Component, int32 Slot, UMaterialInterface* New, bool bEmpty)
    {
        for (const FSlotChange& Change : State.Slots)
            if (Change.Component == Component && Change.Slot == Slot) return;
        FSlotChange& Change = State.Slots.AddDefaulted_GetRef();
        Change.Component = Component;
        Change.Slot = Slot;
        Change.OldOverride = Component->OverrideMaterials.IsValidIndex(Slot) ? Component->OverrideMaterials[Slot].Get() : nullptr;
        Change.New = New;
        Change.bEmpty = bEmpty;
    };
    for (int32 I = 0; I < Num; ++I)
    {
        const FPalmGroundRow& Row = PalmGroundRows[I];
        const bool bLayer = Row.Kind != EPalmGroundRow::Material;
        const bool bDecal = Row.Kind == EPalmGroundRow::DecalLayer || Row.Kind == EPalmGroundRow::DecalExtra;
        ERowState Result = ERowState::Applied;
        TArray<UStaticMeshComponent*> Components;
        ByMesh.MultiFind(FName(Row.Mesh), Components);
        if (!Materials[I] || (bLayer && !Meshes[I]) || (bDecal && !Empty)) Result = ERowState::NoAsset;
        else if (Components.IsEmpty()) Result = ERowState::NoComponent;
        else
        {

            for (UStaticMeshComponent* Component : Components)
            {
                const bool bInstanced = Component->IsA<UInstancedStaticMeshComponent>();
                const UMaterialInterface* Now = Row.Slot < Component->GetNumMaterials() ? Component->GetMaterial(Row.Slot) : nullptr;
                if (Row.Slot >= Component->GetNumMaterials()) Result = ERowState::NoSlot;
                else if (!Now || Now->GetName() != Row.Expected) Result = ERowState::Unexpected;

                else if (bInstanced && (bLayer || !Materials[I]->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes))) Result = ERowState::Usage;
                if (Result != ERowState::Applied) break;
            }
        }
        if (Result == ERowState::Applied)
        {
            for (UStaticMeshComponent* Component : Components)
            {
                if (Row.Kind == EPalmGroundRow::Material) AddSlot(Component, Row.Slot, Materials[I], false);
                else
                {
                    if (bDecal) AddSlot(Component, Row.Slot, Empty, true);
                    if (!AddLayer(World, Component, Meshes[I], Materials[I], Row.Sort, bDecal)) Result = ERowState::NoAsset;
                }
            }
        }
        State.RowStates[I] = Result;
        switch (Result)
        {
        case ERowState::Applied: ++State.Applied; break;
        case ERowState::Unexpected: ++State.Unexpected; break;
        case ERowState::Usage: ++State.Usage; break;
        default: ++State.Missing; break;
        }
        if (Result != ERowState::Applied)
            UE_LOG(LogTemp, Warning, TEXT("PALM_GROUND_ROW state=%s mesh=%s slot=%d expected=%s kind=%s material=%s"),
                RowStateName(Result), Row.Mesh, Row.Slot, Row.Expected, KindName(Row.Kind), Row.Material);
    }
}

void LoadReal(UWorld* World)
{
    State.bRealLoaded = true;
    const int32 Num = UE_ARRAY_COUNT(PalmGroundRealRows);
    State.RealRowStates.Init(ERowState::Pending, Num);
    TSet<FName> Wanted;
    for (const FPalmGroundRow& Row : PalmGroundRealRows) Wanted.Add(FName(Row.Mesh));
    TMultiMap<FName, UStaticMeshComponent*> ByMesh;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        TInlineComponentArray<UStaticMeshComponent*> Components(*It);
        for (UStaticMeshComponent* Component : Components)
            if (const UStaticMesh* Mesh = Component->GetStaticMesh(); Mesh && Wanted.Contains(Mesh->GetFName()))
                ByMesh.Add(Mesh->GetFName(), Component);
    }
    TMap<FString, UMaterialInterface*> Loaded;
    TArray<UMaterialInterface*> Materials;
    Materials.SetNumZeroed(Num);
    for (int32 I = 0; I < Num; ++I)
    {
        const TCHAR* Path = PalmGroundRealRows[I].Material;
        if (UMaterialInterface** Found = Loaded.Find(Path)) { Materials[I] = *Found; continue; }
        UMaterialInterface* Asset = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet));
        if (Asset) State.Keep.Emplace(Asset);
        else UE_LOG(LogTemp, Warning, TEXT("PALM_GROUND_ASSET missing %s"), Path);
        Loaded.Add(Path, Asset);
        Materials[I] = Asset;
    }
    if (FApp::CanEverRender())
    {
        const double Start = FPlatformTime::Seconds();
        for (const TPair<FString, UMaterialInterface*>& Pair : Loaded)
            if (Pair.Value) Pair.Value->EnsureIsComplete();
        State.RealCompileMs = (FPlatformTime::Seconds() - Start) * 1000.;
    }
    for (int32 I = 0; I < Num; ++I)
    {
        const FPalmGroundRow& Row = PalmGroundRealRows[I];
        ERowState Result = ERowState::Applied;
        TArray<UStaticMeshComponent*> Components;
        ByMesh.MultiFind(FName(Row.Mesh), Components);
        if (!Materials[I]) Result = ERowState::NoAsset;
        else if (Components.IsEmpty()) Result = ERowState::NoComponent;
        else
        {
            for (UStaticMeshComponent* Component : Components)
            {
                const UMaterialInterface* Now = Row.Slot < Component->GetNumMaterials() ? Component->GetMaterial(Row.Slot) : nullptr;
                if (Row.Slot >= Component->GetNumMaterials()) Result = ERowState::NoSlot;
                else if (!Now || Now->GetName() != Row.Expected) Result = ERowState::Unexpected;
                else if (Component->IsA<UInstancedStaticMeshComponent>() && !Materials[I]->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes)) Result = ERowState::Usage;
                for (const FSlotChange& Change : State.Slots)
                    if (Change.Component == Component && Change.Slot == Row.Slot) Result = ERowState::Unexpected;
                if (Result != ERowState::Applied) break;
            }
        }
        if (Result == ERowState::Applied)
        {
            for (UStaticMeshComponent* Component : Components)
            {
                FSlotChange& Change = State.RealSlots.AddDefaulted_GetRef();
                Change.Component = Component;
                Change.Slot = Row.Slot;
                Change.OldOverride = Component->OverrideMaterials.IsValidIndex(Row.Slot) ? Component->OverrideMaterials[Row.Slot].Get() : nullptr;
                Change.New = Materials[I];
            }
        }
        State.RealRowStates[I] = Result;
        switch (Result)
        {
        case ERowState::Applied: ++State.RealApplied; break;
        case ERowState::Unexpected: ++State.RealUnexpected; break;
        case ERowState::Usage: ++State.RealUsage; break;
        default: ++State.RealMissing; break;
        }
        if (Result != ERowState::Applied)
            UE_LOG(LogTemp, Warning, TEXT("PALM_GROUND_REAL_ROW state=%s mesh=%s slot=%d expected=%s material=%s"),
                RowStateName(Result), Row.Mesh, Row.Slot, Row.Expected, Row.Material);
    }
}

void ApplyReal(UWorld* World)
{
    const bool bWant = !State.bOld && CVarGroundReal.GetValueOnGameThread() != 0;
    if (bWant && !State.bRealLoaded) LoadReal(World);
    if (!State.bRealLoaded) return;
    for (const FSlotChange& Change : State.RealSlots)
        if (UStaticMeshComponent* Component = Change.Component.Get())
            Component->SetMaterial(Change.Slot, bWant ? Change.New.Get() : Change.OldOverride.Get());
    State.bRealOn = bWant;
    State.RealSummary = FString::Printf(TEXT("PALM_GROUND_REAL on=%d rows=%d applied=%d slots=%d missing=%d unexpected=%d usage=%d compile_ms=%.0f variable=%d"),
        bWant ? 1 : 0, int32(UE_ARRAY_COUNT(PalmGroundRealRows)), State.RealApplied, State.RealSlots.Num(), State.RealMissing, State.RealUnexpected,
        State.RealUsage, State.RealCompileMs, CVarGroundReal.GetValueOnGameThread());
    UE_LOG(LogTemp, Display, TEXT("%s"), *State.RealSummary);
}

void Enter(UWorld* World, bool bOld)
{
    if (!bOld && !State.bLoaded) Load(World);
    for (const FSlotChange& Change : State.Slots)
        if (UStaticMeshComponent* Component = Change.Component.Get())
            Component->SetMaterial(Change.Slot, bOld ? Change.OldOverride.Get() : Change.New.Get());
    for (const TWeakObjectPtr<UStaticMeshComponent>& Layer : State.Layers)
        if (UStaticMeshComponent* Component = Layer.Get()) Component->SetVisibility(!bOld);
    ExcludeDecalsFromRayTracing(!bOld);
    State.bOld = bOld;
    LogSummary();
    ApplyReal(World);
}

UMaterialInstanceDynamic* Dynamic(UMaterialInterface* Material, UObject* Outer)
{
    if (UMaterialInstanceDynamic* Already = Cast<UMaterialInstanceDynamic>(Material)) return Already;
    UMaterialInstanceDynamic* Made = Material ? UMaterialInstanceDynamic::Create(Material, Outer) : nullptr;
    if (Made) State.Keep.Emplace(Made);
    return Made;
}

void ForEachDynamic(const FString& Part, TFunctionRef<void(UMaterialInstanceDynamic*)> Fn)
{
    TMap<UMaterialInterface*, UMaterialInstanceDynamic*> Made;
    auto Swap = [&](UMaterialInterface* Material, UObject* Outer) -> UMaterialInstanceDynamic*
    {
        if (!Material) return nullptr;
        const UMaterialInstanceDynamic* AsDynamic = Cast<UMaterialInstanceDynamic>(Material);
        const FString Name = AsDynamic && AsDynamic->Parent ? AsDynamic->Parent->GetName() : Material->GetName();
        if (!Name.Contains(Part)) return nullptr;
        if (UMaterialInstanceDynamic** Found = Made.Find(Material)) return *Found;
        UMaterialInstanceDynamic* Result = Dynamic(Material, Outer);
        Made.Add(Material, Result);
        if (Result) Fn(Result);
        return Result;
    };
    for (FSlotChange& Change : State.Slots)
        if (UStaticMeshComponent* Component = Change.Component.Get())
            if (UMaterialInstanceDynamic* Result = Swap(Change.New.Get(), Component))
            {
                Change.New = Result;
                if (!State.bOld) Component->SetMaterial(Change.Slot, Result);
            }
    for (const TWeakObjectPtr<UStaticMeshComponent>& Layer : State.Layers)
        if (UStaticMeshComponent* Component = Layer.Get())
            if (UMaterialInstanceDynamic* Result = Swap(Component->GetMaterial(0), Component)) Component->SetMaterial(0, Result);
    for (FSlotChange& Change : State.RealSlots)
        if (UStaticMeshComponent* Component = Change.Component.Get())
            if (UMaterialInstanceDynamic* Result = Swap(Change.New.Get(), Component))
            {
                Change.New = Result;
                if (State.bRealOn) Component->SetMaterial(Change.Slot, Result);
            }
}

#if !UE_BUILD_SHIPPING
FAutoConsoleCommandWithWorldAndArgs GroundOldCommand(TEXT("palm.Ground.Old"),
    TEXT("palm.Ground.Old <0|1>: 1 puts today's ground back, 0 applies the table of PalmGroundFinish"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (World && Args.Num() == 1) FPalmGroundFinish::SetOld(World, FCString::Atoi(*Args[0]) != 0);
    }));
FAutoConsoleCommandWithWorldAndArgs GroundScalarCommand(TEXT("palm.Ground.Scalar"),
    TEXT("palm.Ground.Scalar <part of a material name> <parameter> <value>: sets a scalar on the table's materials (test scripts)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
    {
        if (Args.Num() != 3 || !State.bLoaded) return;
        int32 Count = 0;
        ForEachDynamic(Args[0], [&](UMaterialInstanceDynamic* Material) { Material->SetScalarParameterValue(FName(*Args[1]), FCString::Atof(*Args[2])); ++Count; });
        UE_LOG(LogTemp, Display, TEXT("PALM_GROUND_SET scalar %s %s %s materials=%d"), *Args[0], *Args[1], *Args[2], Count);
    }));
FAutoConsoleCommandWithWorldAndArgs GroundVectorCommand(TEXT("palm.Ground.Vector"),
    TEXT("palm.Ground.Vector <part of a material name> <parameter> <r> <g> <b> [a]: sets a vector on the table's materials (test scripts)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
    {
        if (Args.Num() < 5 || !State.bLoaded) return;
        const FLinearColor Value(FCString::Atof(*Args[2]), FCString::Atof(*Args[3]), FCString::Atof(*Args[4]), Args.Num() > 5 ? FCString::Atof(*Args[5]) : 1.f);
        int32 Count = 0;
        ForEachDynamic(Args[0], [&](UMaterialInstanceDynamic* Material) { Material->SetVectorParameterValue(FName(*Args[1]), Value); ++Count; });
        UE_LOG(LogTemp, Display, TEXT("PALM_GROUND_SET vector %s %s %s materials=%d"), *Args[0], *Args[1], *Value.ToString(), Count);
    }));
FAutoConsoleCommandWithWorldAndArgs GroundLayersCommand(TEXT("palm.Ground.Layers"),
    TEXT("palm.Ground.Layers <part of a layer mesh name> <0|1>: hides or shows layer components in new mode (test scripts)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
    {
        if (Args.Num() != 2 || State.bOld) return;
        int32 Count = 0;
        for (const TWeakObjectPtr<UStaticMeshComponent>& Layer : State.Layers)
            if (UStaticMeshComponent* Component = Layer.Get(); Component && Component->GetStaticMesh() && Component->GetStaticMesh()->GetName().Contains(Args[0]))
            {
                Component->SetVisibility(FCString::Atoi(*Args[1]) != 0);
                ++Count;
            }
        UE_LOG(LogTemp, Display, TEXT("PALM_GROUND_SET layers %s %s components=%d"), *Args[0], *Args[1], Count);
    }));
FAutoConsoleCommandWithWorldAndArgs GroundEmptyCommand(TEXT("palm.Ground.Empty"),
    TEXT("palm.Ground.Empty <name of a material beside the table's empty slot material>: puts it on the tiles' own overlay slots (test scripts)"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
    {
        if (Args.Num() != 1 || !State.bLoaded) return;
        for (const TCHAR C : Args[0]) if (!FChar::IsAlnum(C) && C != TEXT('_')) return;
        const FString Path = FPaths::GetPath(FString(PalmGroundEmptySlot)) / (Args[0] + TEXT(".") + Args[0]);
        UMaterialInterface* Material = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet));
        int32 Count = 0;
        if (Material)
        {
            State.Keep.Emplace(Material);
            if (FApp::CanEverRender()) Material->EnsureIsComplete();
            for (FSlotChange& Change : State.Slots)
            {
                if (!Change.bEmpty) continue;
                Change.New = Material;
                if (UStaticMeshComponent* Component = Change.Component.Get(); Component && !State.bOld) Component->SetMaterial(Change.Slot, Material);
                ++Count;
            }
        }
        UE_LOG(LogTemp, Display, TEXT("PALM_GROUND_SET empty %s found=%d slots=%d"), *Path, Material ? 1 : 0, Count);
    }));
#endif
}

void FPalmGroundFinish::Initialize(UWorld* World)
{
    if (!World || !PalmMap::Of(World).bGround) return;
    if (State.bInitialized && State.World == World) return;
    State.Reset();
    State.World = World;
    State.bInitialized = true;
    if (!State.CleanupHandle.IsValid())
        State.CleanupHandle = FWorldDelegates::OnWorldCleanup.AddLambda([](UWorld* Gone, bool, bool)
        {
            if (State.World == Gone)
            {
                ExcludeDecalsFromRayTracing(false);
                State.Reset();
            }
        });
    if (!State.ExitHandle.IsValid())
        State.ExitHandle = FCoreDelegates::OnPreExit.AddLambda([]() { State.Reset(); });

    static bool bRealVariableSet = false;
    if (!bRealVariableSet)
    {
        bRealVariableSet = true;
        int32 Real = GetDefault<UPalmGroundSettings>()->RealDefault;
        const FString FromEnvironment = FPlatformMisc::GetEnvironmentVariable(TEXT("PALM_GROUND_REAL")).TrimStartAndEnd();
        int32 FromLine = 0;
        if (FParse::Value(FCommandLine::Get(), TEXT("PalmGroundReal="), FromLine)) Real = FromLine;
        else if (FromEnvironment == TEXT("0") || FromEnvironment == TEXT("1")) Real = FCString::Atoi(*FromEnvironment);
        CVarGroundReal.AsVariable()->Set(Real != 0 ? 1 : 0, ECVF_SetByCode);
        CVarGroundReal.AsVariable()->SetOnChangedCallback(FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*)
        {
            UWorld* Now = State.World.Get();
            if (Now && State.bInitialized && GetDefault<UPalmGroundSettings>()->bEnabled) ApplyReal(Now);
        }));
    }
    if (!GetDefault<UPalmGroundSettings>()->bEnabled)
    {
        State.SwitchSource = TEXT("config");
        LogSummary();
        return;
    }
    const int32 Switch = OldGroundSwitch();
    if (Switch)
    {

        State.SwitchSource = Switch == 1 ? TEXT("commandline") : TEXT("environment");
        LogSummary();
        return;
    }
    Enter(World, false);
}

void FPalmGroundFinish::Apply(UWorld* World, int32 FromPhase, int32 ToPhase, float Mix)
{
    UMaterialParameterCollection* Collection = State.Collection.Get();
    if (!World || !State.bLoaded || State.World != World || !Collection) return;
    auto Pick = [](const FPalmGroundLightValue& V, int32 Phase) { return Phase == 0 ? V.Day : Phase == 1 ? V.Sunset : V.Night; };
    for (const FPalmGroundLightValue& Value : GetDefault<UPalmGroundSettings>()->LightValues)
        UKismetMaterialLibrary::SetScalarParameterValue(World, Collection, Value.Name,
            FMath::Lerp(Pick(Value, FMath::Clamp(FromPhase, 0, 2)), Pick(Value, FMath::Clamp(ToPhase, 0, 2)), FMath::Clamp(Mix, 0.f, 1.f)));
}

void FPalmGroundFinish::SetOld(UWorld* World, bool bOld)
{
    if (!World || !State.bInitialized || State.World != World || !GetDefault<UPalmGroundSettings>()->bEnabled) return;
    if (bOld == State.bOld) return;
    Enter(World, bOld);
}

bool FPalmGroundFinish::IsOld() { return State.bOld; }

void FPalmGroundFinish::KeyPressed(APlayerController* Controller)
{
    APalmController* Palm = Cast<APalmController>(Controller);
    if (!Palm || Palm->GetScreen() != EPalmScreen::Playing || !State.bInitialized) return;
    SetOld(Palm->GetWorld(), !State.bOld);
    FString Line = HudLine();
    AGulfCharacter* Hero = Palm->GetHero();
    if (Hero && Line.RemoveFromStart(TEXT("O  ·  "))) Hero->Feedback(Line, 4.f);
}

FString FPalmGroundFinish::HudLine()
{
    if (!State.bInitialized || !GetDefault<UPalmGroundSettings>()->bEnabled) return FString();
    if (State.bLoaded && State.Applied == 0) return FString();
    return State.bOld ? TEXT("O  ·  Road and ground: classic") : TEXT("O  ·  Road and ground: new");
}

FString FPalmGroundFinish::Summary() { return State.Summary; }

FString FPalmGroundFinish::StateJson()
{
    FString Out = FString::Printf(TEXT("{\"mode\":\"%s\",\"loaded\":%s,\"switch\":\"%s\",\"rows\":%d,\"applied\":%d,\"layers\":%d,\"slots\":%d,\"missing\":%d,\"unexpected\":%d,\"usage\":%d,\"collision\":%d,\"compile_ms\":%.0f,\"empty_slot\":\"%s\",\"collection\":\"%s\",\"table\":["),
        State.bOld ? TEXT("old") : TEXT("new"), State.bLoaded ? TEXT("true") : TEXT("false"), State.SwitchSource, int32(UE_ARRAY_COUNT(PalmGroundRows)),
        State.Applied, State.Layers.Num(), State.Slots.Num(), State.Missing, State.Unexpected, State.Usage, State.Collision, State.CompileMs,
        PalmGroundEmptySlot, PalmGroundCollection);
    for (int32 I = 0; I < UE_ARRAY_COUNT(PalmGroundRows); ++I)
    {
        const FPalmGroundRow& Row = PalmGroundRows[I];
        Out += FString::Printf(TEXT("%s{\"mesh\":\"%s\",\"slot\":%d,\"expected\":\"%s\",\"kind\":\"%s\",\"material\":\"%s\",\"layer_mesh\":\"%s\",\"sort\":%d,\"state\":\"%s\"}"),
            I ? TEXT(",") : TEXT(""), Row.Mesh, Row.Slot, Row.Expected, KindName(Row.Kind), Row.Material, Row.LayerMesh ? Row.LayerMesh : TEXT(""), Row.Sort,
            RowStateName(State.RowStates.IsValidIndex(I) ? State.RowStates[I] : ERowState::Pending));
    }
    Out += TEXT("]");
    if (State.bRealLoaded)
    {

        Out += FString::Printf(TEXT(",\"real\":{\"on\":%s,\"variable\":%d,\"rows\":%d,\"applied\":%d,\"slots\":%d,\"missing\":%d,\"unexpected\":%d,\"usage\":%d,\"compile_ms\":%.0f,\"table\":["),
            State.bRealOn ? TEXT("true") : TEXT("false"), CVarGroundReal.GetValueOnGameThread(), int32(UE_ARRAY_COUNT(PalmGroundRealRows)), State.RealApplied,
            State.RealSlots.Num(), State.RealMissing, State.RealUnexpected, State.RealUsage, State.RealCompileMs);
        for (int32 I = 0; I < UE_ARRAY_COUNT(PalmGroundRealRows); ++I)
        {
            const FPalmGroundRow& Row = PalmGroundRealRows[I];
            Out += FString::Printf(TEXT("%s{\"mesh\":\"%s\",\"slot\":%d,\"expected\":\"%s\",\"material\":\"%s\",\"state\":\"%s\"}"),
                I ? TEXT(",") : TEXT(""), Row.Mesh, Row.Slot, Row.Expected, Row.Material,
                RowStateName(State.RealRowStates.IsValidIndex(I) ? State.RealRowStates[I] : ERowState::Pending));
        }
        Out += TEXT("]}");
    }
    return Out + TEXT("}");
}

void UPalmGroundLibrary::SetOldGround(UObject* WorldContext, bool bOld)
{
    FPalmGroundFinish::SetOld(GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr, bOld);
}
bool UPalmGroundLibrary::IsOldGround() { return FPalmGroundFinish::IsOld(); }
FString UPalmGroundLibrary::GetGroundSummary() { return FPalmGroundFinish::Summary(); }
FString UPalmGroundLibrary::GetGroundState() { return FPalmGroundFinish::StateJson(); }
FString UPalmGroundLibrary::GetGroundHudLine() { return FPalmGroundFinish::HudLine(); }
