#include "PalmMapBeachOursStart.h"

#include "PalmMap.h"
#include "PalmVehicle.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"

namespace
{

const TCHAR* const GOursStartBuiltIn =
    TEXT("[PalmBeachOursStart]\nDefault=now\n")
    TEXT("[now]\nStart=-980,6200,0\nYaw=-90\nPolice=-830,15800,0\nCars=now\n")
    TEXT("[corner]\nStart=-900,15800,0\nYaw=90\nPolice=-980,6200,0\nCars=corner\n")
    TEXT("[sunset]\nStart=-900,20125,0\nYaw=90\nCars=sunset\n")
    TEXT("[amorando]\nStart=-830,15800,0\nYaw=-90\nPolice=-980,6200,0\nCars=amorando\n");
const TCHAR* const GOursStartHead = TEXT("PalmBeachOursStart");
const TCHAR* const GOursStartSavedFile = TEXT("PalmBeachOursStart.txt");

struct FOursStartPreset
{
    FString Name;
    TArray<TPair<FString, FString>> Lines;
};

TMap<FString, FOursStartPreset>& OursStartSections()
{
    static TMap<FString, FOursStartPreset> Map;
    return Map;
}
bool GOursStartRead = false, GOursStartFromFile = false;

void OursStartParse(const FString& Text, TMap<FString, FOursStartPreset>& Out)
{
    TArray<FString> Lines;
    Text.ParseIntoArrayLines(Lines, false);
    FString Section;
    for (FString Line : Lines)
    {
        Line.TrimStartAndEndInline();
        if (Line.IsEmpty() || Line.StartsWith(TEXT(";")) || Line.StartsWith(TEXT("#"))) continue;
        if (Line.StartsWith(TEXT("[")) && Line.EndsWith(TEXT("]")))
        {
            Section = Line.Mid(1, Line.Len() - 2).TrimStartAndEnd();
            if (!Section.IsEmpty()) Out.FindOrAdd(Section).Name = Section;
            continue;
        }
        FString Key, Value;
        if (Section.IsEmpty() || !Line.Split(TEXT("="), &Key, &Value)) continue;
        int32 Note = INDEX_NONE;
        if (Value.FindChar(TEXT(';'), Note)) Value.LeftInline(Note);
        Key.TrimStartAndEndInline();
        Value.TrimStartAndEndInline();
        if (!Key.IsEmpty()) Out.FindOrAdd(Section).Lines.Emplace(Key, Value);
    }
}

void OursStartReadIni()
{
    TMap<FString, FOursStartPreset>& All = OursStartSections();
    All.Reset();
    GOursStartFromFile = false;
    const FString Path = FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("DefaultPalmBeachOursStart.ini"));
    FString Text;
    if (FFileHelper::LoadFileToString(Text, *Path))
    {
        OursStartParse(Text, All);
        GOursStartFromFile = All.Num() > 1;
    }
    if (!GOursStartFromFile)
    {
        All.Reset();
        OursStartParse(FString(GOursStartBuiltIn), All);
    }
    GOursStartRead = true;
}

const FString* OursStartText(const FOursStartPreset& Preset, const TCHAR* Key)
{
    for (int32 I = Preset.Lines.Num() - 1; I >= 0; --I)
        if (Preset.Lines[I].Key.Equals(Key, ESearchCase::IgnoreCase)) return Preset.Lines[I].Value.IsEmpty() ? nullptr : &Preset.Lines[I].Value;
    return nullptr;
}

bool OursStartPlace(const FOursStartPreset& Preset, const TCHAR* Key, FVector& Out)
{
    const FString* Text = OursStartText(Preset, Key);
    if (!Text) return false;
    TArray<FString> Parts;
    Text->ParseIntoArray(Parts, TEXT(","), true);
    if (Parts.Num() < 2) return false;
    Out = FVector(FCString::Atod(*Parts[0].TrimStartAndEnd()), FCString::Atod(*Parts[1].TrimStartAndEnd()), Parts.Num() > 2 ? FCString::Atod(*Parts[2].TrimStartAndEnd()) : 0.);
    return true;
}

const FOursStartPreset* OursStartFind(const FString& Name)
{
    if (!GOursStartRead) OursStartReadIni();
    if (Name.IsEmpty() || Name.Equals(GOursStartHead, ESearchCase::IgnoreCase)) return nullptr;
    return OursStartSections().Find(Name);
}

FString OursStartDefault()
{
    if (!GOursStartRead) OursStartReadIni();
    const FOursStartPreset* Head = OursStartSections().Find(GOursStartHead);
    const FString* Text = Head ? OursStartText(*Head, TEXT("Default")) : nullptr;
    return Text ? *Text : FString();
}

FString OursStartNames()
{
    if (!GOursStartRead) OursStartReadIni();
    FString Names;
    for (const TPair<FString, FOursStartPreset>& Section : OursStartSections())
        if (!Section.Key.Equals(GOursStartHead, ESearchCase::IgnoreCase)) Names += (Names.IsEmpty() ? TEXT("") : TEXT(",")) + Section.Value.Name;
    return Names;
}

FString OursStartSavedPath()
{
    return FPaths::Combine(FPaths::ProjectSavedDir(), GOursStartSavedFile);
}

FString OursStartSavedChoice()
{
    FString Text;
    if (!FFileHelper::LoadFileToString(Text, *OursStartSavedPath())) return FString();
    TArray<FString> Lines;
    Text.ParseIntoArrayLines(Lines, true);
    for (FString Line : Lines)
    {
        Line.TrimStartAndEndInline();
        if (!Line.IsEmpty() && !Line.StartsWith(TEXT(";")) && !Line.StartsWith(TEXT("#"))) return Line.Left(64);
    }
    return FString();
}

struct FOursStartCar
{
    const TCHAR* Table;
    int32 N;
    const TCHAR* Id;
    float X, Y, Base, Heading;
    int32 Role, Place;
};
#define PALM_OURS_START_CAR(Table, N, Id, X, Y, Base, Heading, Role, Place) {Table, N, Id, X, Y, Base, Heading, Role, Place},
const FOursStartCar GOursStartCars[] = {
#include "PalmMapBeach_OursStart.inl"
};
#undef PALM_OURS_START_CAR
const TCHAR* const GOursStartOwnTable = TEXT("now");

bool OursStartHasTable(const FString& Name)
{
    for (const FOursStartCar& Row : GOursStartCars)
        if (Name.Equals(Row.Table, ESearchCase::IgnoreCase)) return true;
    return false;
}

FString OursStartTableNames()
{
    FString Names;
    const TCHAR* Last = nullptr;
    for (const FOursStartCar& Row : GOursStartCars)
    {
        if (Last && FCString::Stricmp(Last, Row.Table) == 0) continue;
        Last = Row.Table;
        Names += (Names.IsEmpty() ? TEXT("") : TEXT(",")) + FString(Row.Table);
    }
    return Names;
}

struct FOursStartLaid
{
    bool bOwnKept = false;
    FVector OwnStart = FVector::ZeroVector, OwnPolice = FVector::ZeroVector, OwnClinic = FVector::ZeroVector;
    float OwnYaw = 0.f;
    FString Preset;
    FString Why;
    FString Cars;
};
FOursStartLaid& OursStartLaid()
{
    static FOursStartLaid State;
    return State;
}

bool OursStartSwitchGiven(const TCHAR* Key)
{
    FString Text;
    return FParse::Value(FCommandLine::Get(), Key, Text, false) && !Text.IsEmpty();
}

FString OursStartChoose(FString& OutWhy)
{
    FString Name;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmStartPreset="), Name, false) && !Name.IsEmpty())
    {
        if (OursStartFind(Name)) { OutWhy = TEXT("the start switch -PalmStartPreset"); return OursStartFind(Name)->Name; }
        UE_LOG(LogTemp, Warning, TEXT("PALM_OURS_START -PalmStartPreset=%s is no preset of the ini (%s): the saved choice or the ini's default is taken"), *Name, *OursStartNames());
    }
    Name = OursStartSavedChoice();
    if (!Name.IsEmpty())
    {
        if (OursStartFind(Name)) { OutWhy = TEXT("saved by the console line palm.Map.Ours.Start (Saved/PalmBeachOursStart.txt)"); return OursStartFind(Name)->Name; }
        UE_LOG(LogTemp, Warning, TEXT("PALM_OURS_START the saved choice \"%s\" is no preset of the ini (%s): the ini's default is taken"), *Name, *OursStartNames());
    }
    Name = OursStartDefault();
    if (OursStartFind(Name)) { OutWhy = TEXT("the ini's Default"); return OursStartFind(Name)->Name; }
    OutWhy = TEXT("no preset named");
    return FString();
}

void OursStartLayOn(FPalmMapRecord& Record, const UWorld* World)
{
    FOursStartLaid& L = OursStartLaid();
    if (!L.bOwnKept)
    {
        L.bOwnKept = true;
        L.OwnStart = Record.Start;
        L.OwnYaw = Record.StartYaw;
        L.OwnPolice = Record.Police;
        L.OwnClinic = Record.Clinic;
    }
    OursStartReadIni();
    FString Why;
    const FString Name = OursStartChoose(Why);
    const FOursStartPreset* Preset = OursStartFind(Name);
    const bool bStartSwitch = OursStartSwitchGiven(TEXT("-PalmStart=")), bPoliceSwitch = OursStartSwitchGiven(TEXT("-PalmPolice=")), bClinicSwitch = OursStartSwitchGiven(TEXT("-PalmClinic="));

    if (!bStartSwitch) { Record.Start = L.OwnStart; Record.StartYaw = L.OwnYaw; }
    if (!bPoliceSwitch) Record.Police = L.OwnPolice;
    if (!bClinicSwitch) Record.Clinic = L.OwnClinic;
    L.Preset = Preset ? Preset->Name : FString();
    L.Why = Why;
    L.Cars.Reset();
    int32 Set = 0;
    if (Preset)
    {
        FVector Place;
        if (!bStartSwitch)
        {
            if (OursStartPlace(*Preset, TEXT("Start"), Place)) { Record.Start = Place; ++Set; }
            if (const FString* Yaw = OursStartText(*Preset, TEXT("Yaw"))) { Record.StartYaw = FCString::Atof(**Yaw); ++Set; }
        }
        if (!bPoliceSwitch && OursStartPlace(*Preset, TEXT("Police"), Place)) { Record.Police = Place; ++Set; }
        if (!bClinicSwitch && OursStartPlace(*Preset, TEXT("Clinic"), Place)) { Record.Clinic = Place; ++Set; }
        const FString* Table = OursStartText(*Preset, TEXT("Cars"));
        L.Cars = Table ? *Table : (OursStartHasTable(Preset->Name) ? Preset->Name : FString(GOursStartOwnTable));
        if (!OursStartHasTable(L.Cars))
        {
            UE_LOG(LogTemp, Warning, TEXT("PALM_OURS_START preset=%s names the row table \"%s\", which PalmMapBeach_OursStart.inl does not hold (%s): the fleet's own rows stay"),
                *Preset->Name, *L.Cars, *OursStartTableNames());
            L.Cars = GOursStartOwnTable;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START lay map=%s preset=%s why=%s set=%d start=(%.0f,%.0f,%.0f) yaw=%.0f police=(%.0f,%.0f,%.0f) clinic=(%.0f,%.0f,%.0f) cars=%s kept_by_test_switch=%s ini=%s presets=%s default=%s saved=%s"),
        World ? *World->GetMapName() : TEXT("none"), L.Preset.IsEmpty() ? TEXT("none") : *L.Preset, *Why, Set, Record.Start.X, Record.Start.Y, Record.Start.Z, Record.StartYaw,
        Record.Police.X, Record.Police.Y, Record.Police.Z, Record.Clinic.X, Record.Clinic.Y, Record.Clinic.Z, L.Cars.IsEmpty() ? TEXT("none") : *L.Cars,
        *FString::Printf(TEXT("%s%s%s%s"), bStartSwitch ? TEXT("start ") : TEXT(""), bPoliceSwitch ? TEXT("police ") : TEXT(""), bClinicSwitch ? TEXT("clinic ") : TEXT(""),
            !bStartSwitch && !bPoliceSwitch && !bClinicSwitch ? TEXT("none") : TEXT("")).TrimEnd(),
        GOursStartFromFile ? TEXT("file") : TEXT("built-in"), *OursStartNames(), *OursStartDefault(), OursStartSavedChoice().IsEmpty() ? TEXT("none") : *OursStartSavedChoice());
}

bool OursStartWorld(UWorld* World, const TCHAR* What)
{
    if (World && PalmMap::Of(World).bOursStart) return true;
    UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START %s: this map has no start presets: nothing done"), What);
    return false;
}

FAutoConsoleCommandWithWorldAndArgs CmdOursStart(TEXT("palm.Map.Ours.Start"),
    TEXT("palm.Map.Ours.Start <name>: the start preset of Config/DefaultPalmBeachOursStart.ini (now, corner, sunset, amorando) the NEXT start of the game opens in (saved in Saved/PalmBeachOursStart.txt; nothing moves in the running game). ")
    TEXT("palm.Map.Ours.Start ini: the saved choice is taken away (the ini's Default again). No argument: one status line. The start switch -PalmStartPreset=<name> wins over both."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!OursStartWorld(World, TEXT("console"))) return;
        if (Args.Num() < 1) { UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START status %s"), *FPalmBeachOursStart::Status(World)); return; }
        OursStartReadIni();
        const FString Name = Args[0].TrimStartAndEnd();
        if (Name.Equals(TEXT("ini"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("default"), ESearchCase::IgnoreCase))
        {
            const bool bWas = FPaths::FileExists(OursStartSavedPath());
            const bool bGone = !bWas || IFileManager::Get().Delete(*OursStartSavedPath(), false, true, true);
            UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START next=%s why=the saved choice is %s: the ini's Default at the next start (%s)"),
                *OursStartDefault(), bGone ? (bWas ? TEXT("taken away") : TEXT("not there")) : TEXT("STILL THERE (the file could not be removed)"), *FPalmBeachOursStart::Status(World));
            return;
        }
        const FOursStartPreset* Found = OursStartFind(Name);
        if (!Found)
        {
            UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START no preset \"%s\": palm.Map.Ours.Start <one of %s> or ini (%s)"), *Name, *OursStartNames(), *FPalmBeachOursStart::Status(World));
            return;
        }
        const bool bSaved = FFileHelper::SaveStringToFile(Found->Name + TEXT("\n"), *OursStartSavedPath());
        UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START next=%s why=%s (%s)"), *Found->Name,
            bSaved ? TEXT("saved: THE NEXT START of the game opens there; nothing moves in this one") : TEXT("NOT SAVED (the file could not be written): the next start is unchanged"),
            *FPalmBeachOursStart::Status(World));
    }));

FAutoConsoleCommandWithWorldAndArgs CmdOursStartReload(TEXT("palm.Map.Ours.Start.Reload"),
    TEXT("palm.Map.Ours.Start.Reload: reads Config/DefaultPalmBeachOursStart.ini again and says what the next start will be (a start is a start: nothing moves in the running game)."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
    {
        if (!OursStartWorld(World, TEXT("reload"))) return;
        OursStartReadIni();
        FString Why;
        const FString Next = OursStartChoose(Why);
        const FOursStartPreset* Preset = OursStartFind(Next);
        FVector Start = FVector::ZeroVector;
        const bool bStart = Preset && OursStartPlace(*Preset, TEXT("Start"), Start);
        const FString* Yaw = Preset ? OursStartText(*Preset, TEXT("Yaw")) : nullptr;
        UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START reload ini=%s presets=%s next=%s why=%s next_start=%s next_yaw=%s (%s)"), GOursStartFromFile ? TEXT("file") : TEXT("built-in"), *OursStartNames(),
            Next.IsEmpty() ? TEXT("none") : *Next, *Why, bStart ? *FString::Printf(TEXT("(%.0f,%.0f,%.0f)"), Start.X, Start.Y, Start.Z) : TEXT("the record's own"),
            Yaw ? **Yaw : TEXT("the record's own"), *FPalmBeachOursStart::Status(World));
    }));
}

FString FPalmBeachOursStart::Preset()
{
    return OursStartLaid().Preset;
}

FString FPalmBeachOursStart::Status(const UWorld* World)
{
    const FOursStartLaid& L = OursStartLaid();
    const FPalmMapRecord& Map = PalmMap::Of(World);
    FString Why;
    const FString Next = OursStartChoose(Why);
    return FString::Printf(TEXT("started_in=%s why=%s start=(%.0f,%.0f,%.0f) yaw=%.0f police=(%.0f,%.0f,%.0f) cars=%s next_start=%s next_why=%s saved=%s default=%s ini=%s presets=%s tables=%s"),
        L.Preset.IsEmpty() ? TEXT("none") : *L.Preset, L.Why.IsEmpty() ? TEXT("-") : *L.Why, Map.Start.X, Map.Start.Y, Map.Start.Z, Map.StartYaw, Map.Police.X, Map.Police.Y, Map.Police.Z,
        L.Cars.IsEmpty() ? TEXT("none") : *L.Cars, Next.IsEmpty() ? TEXT("none") : *Next, *Why, OursStartSavedChoice().IsEmpty() ? TEXT("none") : *OursStartSavedChoice(), *OursStartDefault(),
        GOursStartFromFile ? TEXT("file") : TEXT("built-in"), *OursStartNames(), *OursStartTableNames());
}

bool UPalmMapBeachOursStart::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPalmMapBeachOursStart::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    const UWorld* World = GetWorld();
    if (!World) return;
    const FPalmMapRecord& Map = PalmMap::Of(World);
    if (!Map.bOursStart) return;

    OursStartLayOn(const_cast<FPalmMapRecord&>(Map), World);
    bOurs = true;
    Cars = OursStartLaid().Cars;
}

void UPalmMapBeachOursStart::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!bOurs) return;
    if (Cars.IsEmpty() || Cars.Equals(GOursStartOwnTable, ESearchCase::IgnoreCase))
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START fleet preset=%s cars=%s moved=0 (the fleet's own rows: nothing is moved)"), *OursStartLaid().Preset, Cars.IsEmpty() ? TEXT("none") : *Cars);
        return;
    }

    InWorld.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UPalmMapBeachOursStart::PutRow));
}

void UPalmMapBeachOursStart::PutRow()
{
    UWorld* World = GetWorld();
    if (!World) return;
    const double Began = FPlatformTime::Seconds();
    struct FMove { const FOursStartCar* From; const FOursStartCar* To; APalmVehicle* Vehicle; double FloorFrom, FloorTo; bool bFrom, bTo; };
    TArray<FMove> Moves;
    int32 Rows = 0, NotFound = 0, NoRow = 0;
    TArray<APalmVehicle*> All;
    for (TActorIterator<APalmVehicle> It(World); It; ++It) All.Add(*It);
    TArray<APalmVehicle*> Taken;
    for (const FOursStartCar& To : GOursStartCars)
    {
        if (!Cars.Equals(To.Table, ESearchCase::IgnoreCase)) continue;
        ++Rows;
        const FOursStartCar* From = nullptr;
        for (const FOursStartCar& Row : GOursStartCars)
            if (FCString::Stricmp(Row.Table, GOursStartOwnTable) == 0 && FCString::Stricmp(Row.Id, To.Id) == 0) { From = &Row; break; }
        if (!From)
        {
            ++NoRow;
            UE_LOG(LogTemp, Warning, TEXT("PALM_OURS_START car id=%s table=%s: the table \"now\" has no row of that id: not moved"), To.Id, To.Table);
            continue;
        }

        APalmVehicle* Found = nullptr;
        double Best = 60.;
        for (APalmVehicle* Vehicle : All)
        {
            if (Taken.Contains(Vehicle)) continue;
            const double Apart = FVector::Dist2D(Vehicle->GetActorLocation(), FVector(From->X, From->Y, 0.));
            if (Apart < Best) { Best = Apart; Found = Vehicle; }
        }
        if (!Found)
        {
            ++NotFound;
            UE_LOG(LogTemp, Warning, TEXT("PALM_OURS_START car id=%s table=%s: no vehicle stands on its row of the fleet's own table (%.1f,%.1f): not moved"), To.Id, To.Table, From->X, From->Y);
            continue;
        }
        Taken.Add(Found);
        Moves.Add(FMove{From, &To, Found, 0., 0., false, false});
    }

    FCollisionQueryParams Query(SCENE_QUERY_STAT(PalmOursStartFloor), false);
    for (APalmVehicle* Vehicle : All) Query.AddIgnoredActor(Vehicle);
    const FCollisionObjectQueryParams Static(ECC_WorldStatic);
    const auto Floor = [World, &Query, &Static](const FOursStartCar& Row, double& OutZ)
    {
        FHitResult Hit;
        const FVector At(Row.X, Row.Y, Row.Base);
        const bool bHit = World->LineTraceSingleByObjectType(Hit, At + FVector(0., 0., 130.), At - FVector(0., 0., 150.), Static, Query);
        const bool bTrusted = bHit && FMath::Abs(Hit.ImpactPoint.Z - Row.Base) <= 6.;
        OutZ = bTrusted ? Hit.ImpactPoint.Z : double(Row.Base);
        return bTrusted;
    };
    for (FMove& Move : Moves)
    {
        Move.bFrom = Floor(*Move.From, Move.FloorFrom);
        Move.bTo = Floor(*Move.To, Move.FloorTo);
    }
    int32 Moved = 0, Kept = 0;
    TArray<FVector> Was;
    for (FMove& Move : Moves)
    {
        const FVector At = Move.Vehicle->GetActorLocation();
        Was.Add(At);
        if (FMath::Abs(Move.From->X - Move.To->X) < 1.f && FMath::Abs(Move.From->Y - Move.To->Y) < 1.f && FMath::Abs(Move.From->Heading - Move.To->Heading) < .5f) { ++Kept; continue; }
        Move.Vehicle->SetActorLocationAndRotation(FVector(Move.To->X, Move.To->Y, At.Z - Move.FloorFrom + Move.FloorTo), FRotator(0.f, Move.To->Heading, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
        ++Moved;
    }

    int32 Blocked = 0;
    for (int32 I = 0; I < Moves.Num(); ++I)
    {
        const FMove& Move = Moves[I];
        FString Blocker;
        TArray<FOverlapResult> Hits;
        FCollisionQueryParams Room(SCENE_QUERY_STAT(PalmOursStartRoom), false, Move.Vehicle);
        World->OverlapMultiByChannel(Hits, FVector(Move.To->X, Move.To->Y, Move.FloorTo + 95.), FRotator(0.f, Move.To->Heading, 0.f).Quaternion(), ECC_Pawn,
            FCollisionShape::MakeBox(FVector(200., 85., 60.)), Room);
        for (const FOverlapResult& Hit : Hits)
        {
            if (!Hit.bBlockingHit) continue;
            Blocker = FString::Printf(TEXT("%s.%s"), Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("none"), Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("none"));
            ++Blocked;
            break;
        }
        const FVector Now = Move.Vehicle->GetActorLocation();
        UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START car n=%d id=%s role=%s vehicle=%s from=(%.1f,%.1f,%.1f) to=(%.1f,%.1f,%.1f) yaw=%.0f floor_from=%.1f%s floor_to=%.1f%s place=%d room=%s"),
            Move.To->N, Move.To->Id, Move.To->Role == 1 ? TEXT("his") : TEXT("by_start"), *Move.Vehicle->GetName(), Was[I].X, Was[I].Y, Was[I].Z, Now.X, Now.Y, Now.Z, Move.To->Heading,
            Move.FloorFrom, Move.bFrom ? TEXT("") : TEXT("(table)"), Move.FloorTo, Move.bTo ? TEXT("") : TEXT("(table)"), Move.To->Place, Blocker.IsEmpty() ? TEXT("free") : *Blocker);
    }
    UE_LOG(LogTemp, Display, TEXT("PALM_OURS_START fleet preset=%s cars=%s rows=%d moved=%d kept=%d not_found=%d no_row=%d blocked=%d vehicles=%d ms=%.2f t=%.2f (found at the fleet's own rows and put on the preset's: places of the fleet's own checked table)"),
        *OursStartLaid().Preset, *Cars, Rows, Moved, Kept, NotFound, NoRow, Blocked, All.Num(), (FPlatformTime::Seconds() - Began) * 1000., World->GetTimeSeconds());
}
