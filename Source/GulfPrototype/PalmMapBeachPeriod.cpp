#include "PalmMapBeachPeriod.h"

#include "PalmMap.h"

#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{

struct FPeriodRow
{
    const TCHAR* Name;
    const TCHAR* Kind;
    int32 Mode;
    int32 Count;
    int32 Level;
};

struct FPeriodBox
{
    const TCHAR* Kind;
    double X0, Y0, Z0, X1, Y1, Z1;
};

const FPeriodRow GMeshRows[] = {
#define PALM_PERIOD_MESH(Name, Kind, Mode, Count, Level) {TEXT(Name), TEXT(Kind), Mode, Count, Level},
#define PALM_PERIOD_DECAL(Name, Kind, Mode, Count, Level)
#define PALM_PERIOD_BOX(Kind, X0, Y0, Z0, X1, Y1, Z1)
#include "PalmMapBeach_Period.inl"
#undef PALM_PERIOD_MESH
#undef PALM_PERIOD_DECAL
#undef PALM_PERIOD_BOX
    {nullptr, nullptr, 0, 0, 0}};

const FPeriodRow GDecalRows[] = {
#define PALM_PERIOD_MESH(Name, Kind, Mode, Count, Level)
#define PALM_PERIOD_DECAL(Name, Kind, Mode, Count, Level) {TEXT(Name), TEXT(Kind), Mode, Count, Level},
#define PALM_PERIOD_BOX(Kind, X0, Y0, Z0, X1, Y1, Z1)
#include "PalmMapBeach_Period.inl"
#undef PALM_PERIOD_MESH
#undef PALM_PERIOD_DECAL
#undef PALM_PERIOD_BOX
    {nullptr, nullptr, 0, 0, 0}};

const FPeriodBox GBoxes[] = {
#define PALM_PERIOD_MESH(Name, Kind, Mode, Count, Level)
#define PALM_PERIOD_DECAL(Name, Kind, Mode, Count, Level)
#define PALM_PERIOD_BOX(Kind, X0, Y0, Z0, X1, Y1, Z1) {TEXT(Kind), X0, Y0, Z0, X1, Y1, Z1},
#include "PalmMapBeach_Period.inl"
#undef PALM_PERIOD_MESH
#undef PALM_PERIOD_DECAL
#undef PALM_PERIOD_BOX
    {nullptr, 0., 0., 0., 0., 0., 0.}};

const int32 MeshRowCount = UE_ARRAY_COUNT(GMeshRows) - 1;
const int32 DecalRowCount = UE_ARRAY_COUNT(GDecalRows) - 1;
const int32 BoxCount = UE_ARRAY_COUNT(GBoxes) - 1;

const FPeriodRow& RowAt(int32 Row)
{
    return Row < MeshRowCount ? GMeshRows[Row] : GDecalRows[Row - MeshRowCount];
}

const TMap<FName, int32>& MeshIndex()
{
    static TMap<FName, int32> Map;
    static bool bBuilt = false;
    if (!bBuilt)
    {
        bBuilt = true;
        for (int32 I = 0; I < MeshRowCount; ++I) Map.Add(FName(GMeshRows[I].Name), I);
    }
    return Map;
}

const TMap<FName, int32>& DecalIndex()
{
    static TMap<FName, int32> Map;
    static bool bBuilt = false;
    if (!bBuilt)
    {
        bBuilt = true;
        for (int32 I = 0; I < DecalRowCount; ++I) Map.Add(FName(GDecalRows[I].Name), MeshRowCount + I);
    }
    return Map;
}

bool InBox(const TCHAR* Kind, const FVector& At)
{
    for (int32 I = 0; I < BoxCount; ++I)
    {
        const FPeriodBox& B = GBoxes[I];
        if (At.X >= B.X0 && At.X <= B.X1 && At.Y >= B.Y0 && At.Y <= B.Y1 && At.Z >= B.Z0 && At.Z <= B.Z1 && FCString::Strcmp(B.Kind, Kind) == 0) return true;
    }
    return false;
}

bool Takes(const FPeriodRow& Row, const FVector& At)
{
    if (Row.Mode == 0) return true;
    return (Row.Mode == 1) == InBox(Row.Kind, At);
}

TAutoConsoleVariable<int32> CVarPalmMapPeriod(TEXT("palm.Map.Period"), -1,
    TEXT("The period list on a map whose record has it (start switch -PalmPeriod=; followed while playing): -1 the record's own (the primary list is hidden), ")
    TEXT("0 everything is shown as the pack made it, 1 the primary list is hidden, 2 the primary list and the secondary list are hidden."),
    ECVF_Default);

int32 WantLevel()
{
    static bool bSwitchRead = false;
    if (!bSwitchRead)
    {
        bSwitchRead = true;
        int32 Value = -1;
        if (FParse::Value(FCommandLine::Get(), TEXT("-PalmPeriod="), Value)) CVarPalmMapPeriod->Set(Value, ECVF_SetByCommandline);
    }
    const int32 Value = CVarPalmMapPeriod.GetValueOnGameThread();
    return Value < 0 ? 1 : FMath::Min(Value, 2);
}

const int32 CalmTicksForSummary = 90;
}

bool UPalmMapBeachPeriod::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPalmMapBeachPeriod::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UPalmMapBeachPeriod, STATGROUP_Tickables);
}

void UPalmMapBeachPeriod::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!PalmMap::Of(&InWorld).bPeriod) return;
    bBegun = true;
    Began = FPlatformTime::Seconds();
    PerRow.SetNumZeroed(MeshRowCount + DecalRowCount);
    LevelNow = WantLevel();
    UE_LOG(LogTemp, Display, TEXT("PALM_PERIOD start map=%s switch=%d mesh_rows=%d decal_rows=%d boxes=%d (the listed things are made invisible and lose their collision while playing; no file is changed)"),
        *InWorld.GetMapName(), LevelNow, MeshRowCount, DecalRowCount, BoxCount);
    AddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &UPalmMapBeachPeriod::LevelAdded);
    for (ULevel* Level : InWorld.GetLevels()) Look(Level);
}

void UPalmMapBeachPeriod::Deinitialize()
{
    if (AddedHandle.IsValid()) FWorldDelegates::LevelAddedToWorld.Remove(AddedHandle);
    AddedHandle.Reset();
    Super::Deinitialize();
}

void UPalmMapBeachPeriod::LevelAdded(ULevel* Level, UWorld* World)
{
    if (!bBegun || !Level || World != GetWorld()) return;
    Look(Level);
}

void UPalmMapBeachPeriod::Look(ULevel* Level)
{
    if (!Level) return;
    const double From = FPlatformTime::Seconds();
    const TMap<FName, int32>& Meshes = MeshIndex();
    const TMap<FName, int32>& Decals = DecalIndex();
    TInlineComponentArray<UStaticMeshComponent*> MeshParts;
    TInlineComponentArray<UDecalComponent*> DecalParts;
    for (AActor* Actor : Level->Actors)
    {
        if (!Actor) continue;
        MeshParts.Reset();
        Actor->GetComponents(MeshParts);
        for (UStaticMeshComponent* Part : MeshParts)
        {
            const UStaticMesh* Mesh = Part ? Part->GetStaticMesh() : nullptr;
            const int32* Row = Mesh ? Meshes.Find(Mesh->GetFName()) : nullptr;
            if (!Row || Seen.Contains(FObjectKey(Part)) || !Part->IsVisible()) continue;
            const FPeriodRow& Rule = GMeshRows[*Row];
            if (Rule.Mode != 0 && Part->IsA<UInstancedStaticMeshComponent>()) { ++InstancedSkipped; continue; }
            if (!Takes(Rule, Part->Bounds.Origin)) continue;
            Seen.Add(FObjectKey(Part));
            FTaken& Piece = Taken.AddDefaulted_GetRef();
            Piece.Component = Part;
            Piece.Row = *Row;
            Piece.CollisionWas = uint8(Part->GetCollisionEnabled());
            Piece.bMesh = true;
            Piece.Level = uint8(Rule.Level);
            ++PerRow[*Row];
            if (Rule.Level <= LevelNow) Put(Piece, true);
        }
        if (DecalRowCount == 0) continue;
        DecalParts.Reset();
        Actor->GetComponents(DecalParts);
        for (UDecalComponent* Part : DecalParts)
        {
            const UMaterialInterface* Material = Part ? Part->GetDecalMaterial() : nullptr;
            const int32* Row = Material ? Decals.Find(Material->GetFName()) : nullptr;
            if (!Row || Seen.Contains(FObjectKey(Part)) || !Part->IsVisible()) continue;
            if (!Takes(RowAt(*Row), Part->GetComponentLocation())) continue;
            Seen.Add(FObjectKey(Part));
            FTaken& Piece = Taken.AddDefaulted_GetRef();
            Piece.Component = Part;
            Piece.Row = *Row;
            Piece.bMesh = false;
            Piece.Level = uint8(RowAt(*Row).Level);
            ++PerRow[*Row];
            if (Piece.Level <= LevelNow) Put(Piece, true);
        }
    }
    ++Levels;
    LookSeconds += FPlatformTime::Seconds() - From;
    bSummaryDue = true;
    Calm = 0;
}

void UPalmMapBeachPeriod::Put(FTaken& Piece, bool bHide)
{
    USceneComponent* Part = Piece.Component.Get();
    if (!Part) return;
    Part->SetVisibility(!bHide, false);
    if (!Piece.bMesh) return;
    if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Part))
        Body->SetCollisionEnabled(bHide ? ECollisionEnabled::NoCollision : ECollisionEnabled::Type(Piece.CollisionWas));
}

void UPalmMapBeachPeriod::PutAll(int32 Level)
{
    for (FTaken& Piece : Taken) Put(Piece, int32(Piece.Level) <= Level);
    LevelNow = Level;
}

int32 UPalmMapBeachPeriod::HiddenNow() const
{
    int32 Count = 0;
    for (const FTaken& Piece : Taken)
        if (int32(Piece.Level) <= LevelNow) ++Count;
    return Count;
}

FString UPalmMapBeachPeriod::Kinds() const
{

    TArray<const TCHAR*> Names;
    TArray<int32> Counts;
    for (int32 Row = 0; Row < PerRow.Num(); ++Row)
    {
        const TCHAR* Kind = RowAt(Row).Kind;
        int32 At = Names.IndexOfByPredicate([Kind](const TCHAR* Have) { return FCString::Strcmp(Have, Kind) == 0; });
        if (At == INDEX_NONE)
        {
            At = Names.Add(Kind);
            Counts.Add(0);
        }
        Counts[At] += PerRow[Row];
    }
    FString Text;
    for (int32 I = 0; I < Names.Num(); ++I) Text += FString::Printf(TEXT("%s%s:%d"), I ? TEXT(",") : TEXT(""), Names[I], Counts[I]);
    return Text.IsEmpty() ? FString(TEXT("none")) : Text;
}

void UPalmMapBeachPeriod::Summary(const TCHAR* Why)
{
    int32 Short = 0, More = 0, Want = 0, Proposed = 0;
    FString First;
    for (int32 Row = 0; Row < PerRow.Num(); ++Row)
    {
        const FPeriodRow& Rule = RowAt(Row);
        Want += Rule.Count;
        if (Rule.Level > 1) Proposed += PerRow[Row];
        if (PerRow[Row] == Rule.Count) continue;
        if (PerRow[Row] < Rule.Count) ++Short; else ++More;
        if (First.Len() < 160) First += FString::Printf(TEXT("%s%s:%d/%d"), First.IsEmpty() ? TEXT("") : TEXT(","), Rule.Name, PerRow[Row], Rule.Count);
    }
    ++Summaries;
    const bool bOff = Short > 0 || More > 0;
    const FString Line = FString::Printf(TEXT("PALM_PERIOD summary why=%s switch=%d hidden=%d taken=%d proposed=%d table=%d rows_short=%d rows_more=%d%s%s kinds=%s levels=%d instanced_skipped=%d look_ms=%.1f seconds=%.1f"),
        Why, LevelNow, HiddenNow(), Taken.Num(), Proposed, Want, Short, More, bOff ? TEXT(" off=") : TEXT(""), bOff ? *First : TEXT(""), *Kinds(), Levels, InstancedSkipped,
        LookSeconds * 1000., FPlatformTime::Seconds() - Began);
    if (bOff) { UE_LOG(LogTemp, Warning, TEXT("%s (the map does not hold what the table was generated from: generate the table again)"), *Line); }
    else { UE_LOG(LogTemp, Display, TEXT("%s"), *Line); }
}

void UPalmMapBeachPeriod::Tick(float DeltaTime)
{
    ++Ticks;
    const int32 Want = WantLevel();
    if (Want != LevelNow)
    {
        PutAll(Want);
        Summary(TEXT("switch"));
    }
    if (bSummaryDue && ++Calm >= CalmTicksForSummary)
    {
        bSummaryDue = false;
        Summary(TEXT("arrived"));
    }
}

FString UPalmMapBeachPeriod::Status(const UObject* WorldContext)
{
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
    const UPalmMapBeachPeriod* Period = World ? World->GetSubsystem<UPalmMapBeachPeriod>() : nullptr;
    if (!Period) return TEXT("no period list");
    if (!Period->bBegun) return TEXT("period list off for this map");
    return FString::Printf(TEXT("switch=%d hidden=%d taken=%d kinds=%s levels=%d ticks=%d summaries=%d instanced_skipped=%d look_ms=%.1f"),
        Period->LevelNow, Period->HiddenNow(), Period->Taken.Num(), *Period->Kinds(), Period->Levels, Period->Ticks, Period->Summaries,
        Period->InstancedSkipped, Period->LookSeconds * 1000.);
}
