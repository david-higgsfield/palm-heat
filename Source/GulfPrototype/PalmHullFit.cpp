#include "PalmHullFit.h"
#include "PalmVehicle.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace
{
    TAutoConsoleVariable<int32> CVarPalmHullFit(TEXT("palm.HullFit"), 0,
        TEXT("0: every vehicle's colliding box is 0.86 of its drawn body (the build without this part). ")
        TEXT("1: a car's box is its drawn body: the length nose to tail, the width without the mirrors."),
        ECVF_Default);
    bool GHullFitRead = false;
    const TCHAR* GHullFitFrom = TEXT("code");
    int32 GHullFitValue = 0;
    float GHullFitLength = .5f, GHullFitWidth = .5f, GHullFitSkin = 0.f;

    void HullFitReadStart()
    {
        GHullFitRead = true;
        int32 Value = 0;
        FConfigFile Ini;
        Ini.Read(FPaths::ProjectConfigDir() / TEXT("DefaultPalmHullFit.ini"));
        int32 FromIni = 0;
        if (Ini.GetInt(TEXT("PalmHullFit"), TEXT("HullFit"), FromIni)) { Value = FromIni; GHullFitFrom = TEXT("config"); }
        float Number = 0.f;
        if (Ini.GetFloat(TEXT("PalmHullFit"), TEXT("Length"), Number)) GHullFitLength = FMath::Clamp(Number, .43f, .55f);
        if (Ini.GetFloat(TEXT("PalmHullFit"), TEXT("Width"), Number)) GHullFitWidth = FMath::Clamp(Number, .43f, .55f);
        if (Ini.GetFloat(TEXT("PalmHullFit"), TEXT("Skin"), Number)) GHullFitSkin = FMath::Clamp(Number, 0.f, 10.f);
        int32 FromLine = 0;
        const bool bLine = FParse::Value(FCommandLine::Get(), TEXT("-PalmHullFit="), FromLine);
        if (bLine) { Value = FromLine; GHullFitFrom = TEXT("command-line"); }
        IConsoleVariable* Variable = CVarPalmHullFit.AsVariable();
        const EConsoleVariableFlags How = bLine ? ECVF_SetByCommandline : ECVF_SetByProjectSetting;
        if ((Variable->GetFlags() & ECVF_SetByMask) <= How) Variable->Set(Value != 0 ? 1 : 0, How);
        else GHullFitFrom = TEXT("console");
        GHullFitValue = Variable->GetInt() != 0 ? 1 : 0;
        Variable->OnChangedDelegate().AddLambda([](IConsoleVariable*) { FPalmHullFit::Changed(); });
    }

    FVector HullFitExtent(const FVector& Old, const FVector& Dimensions)
    {
        FVector Fit = Old;
        Fit.X = FMath::Max(Old.X, Dimensions.X * double(GHullFitLength) - double(GHullFitSkin));
        Fit.Y = FMath::Max(Old.Y, Dimensions.Y * double(GHullFitWidth) - double(GHullFitSkin));
        return Fit;
    }

    void HullFitLine(const TCHAR* Word, int32 Fitted, int32 Kept, int32 Others)
    {
        UE_LOG(LogTemp, Display, TEXT("PALM_HULLFIT %s value=%d from=%s length=%.3f width=%.3f skin_cm=%.1f cars_fitted=%d kept_old=%d other_kinds_old=%d"),
            Word, GHullFitValue, GHullFitFrom, GHullFitLength, GHullFitWidth, GHullFitSkin, Fitted, Kept, Others);
    }
}

int32 FPalmHullFit::Value()
{
    if (!GHullFitRead) HullFitReadStart();
    return GHullFitValue;
}

FVector FPalmHullFit::Extent(APalmVehicle& Vehicle)
{
    if (!GHullFitRead) HullFitReadStart();
    Vehicle.bHullFitted = GHullFitValue != 0 && Vehicle.Kind == EPalmVehicleKind::Car;
    return Vehicle.bHullFitted ? HullFitExtent(Vehicle.HullExtentOld, Vehicle.Dimensions) : Vehicle.HullExtentOld;
}

bool FPalmHullFit::Free(const APalmVehicle& Vehicle, const FVector& Wanted, FString& OutBlocker)
{
    UWorld* World = Vehicle.GetWorld();
    if (!World || !Vehicle.Hull) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PalmHullFit), false, &Vehicle);
    if (Vehicle.Driver) Query.AddIgnoredActor(Vehicle.Driver.Get());
    const FCollisionResponseParams Responses(Vehicle.Hull->GetCollisionResponseToChannels());
    const ECollisionChannel Type = Vehicle.Hull->GetCollisionObjectType();
    const FVector At = Vehicle.Hull->GetComponentLocation();
    const FQuat Turn = Vehicle.Hull->GetComponentQuat();
    TArray<FOverlapResult> New, Old;
    World->OverlapMultiByChannel(New, At, Turn, Type, FCollisionShape::MakeBox(Wanted), Query, Responses);
    World->OverlapMultiByChannel(Old, At, Turn, Type, FCollisionShape::MakeBox(Vehicle.HullExtentOld), Query, Responses);
    for (const FOverlapResult& Hit : New)
    {
        if (!Hit.bBlockingHit) continue;
        const UPrimitiveComponent* Thing = Hit.GetComponent();
        if (Old.ContainsByPredicate([Thing](const FOverlapResult& Was) { return Was.bBlockingHit && Was.GetComponent() == Thing; })) continue;
        OutBlocker = FString::Printf(TEXT("%s.%s"), Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("none"), Thing ? *Thing->GetName() : TEXT("none"));
        return false;
    }
    return true;
}

void FPalmHullFit::ApplyAll(UWorld* World, int32& Fitted, int32& Kept, int32& Others)
{
    if (!World) return;
    for (TActorIterator<APalmVehicle> It(World); It; ++It)
    {
        APalmVehicle& Vehicle = **It;
        if (!Vehicle.Hull || Vehicle.ModelId.IsEmpty()) continue;
        if (Vehicle.Kind != EPalmVehicleKind::Car) { ++Others; continue; }
        const FVector Now = Vehicle.Hull->GetUnscaledBoxExtent();
        FVector Wanted = Vehicle.HullExtentOld;
        bool bFit = false;
        if (GHullFitValue != 0)
        {
            Wanted = HullFitExtent(Vehicle.HullExtentOld, Vehicle.Dimensions);
            FString Blocker;
            bFit = Free(Vehicle, Wanted, Blocker);
            if (!bFit)
            {
                const FVector At = Vehicle.GetActorLocation();
                UE_LOG(LogTemp, Display, TEXT("PALM_HULLFIT kept_old id=%s at=(%.0f,%.0f,%.0f) blocker=%s"), *Vehicle.ModelId, At.X, At.Y, At.Z, *Blocker);
                Wanted = Vehicle.HullExtentOld;
                ++Kept;
            }
            else ++Fitted;
        }
        Vehicle.bHullFitted = bFit;
        if (!Now.Equals(Wanted, 0.)) Vehicle.Hull->SetBoxExtent(Wanted);
    }
}

void FPalmHullFit::FleetSpawned(UWorld* World)
{
    if (!GHullFitRead) HullFitReadStart();
    int32 Fitted = 0, Kept = 0, Others = 0;
    ApplyAll(World, Fitted, Kept, Others);
    HullFitLine(TEXT("start"), Fitted, Kept, Others);
}

void FPalmHullFit::Changed()
{
    const int32 Now = CVarPalmHullFit.GetValueOnAnyThread() != 0 ? 1 : 0;
    if (Now == GHullFitValue || !GEngine) return;
    GHullFitValue = Now;
    GHullFitFrom = TEXT("console");
    int32 Fitted = 0, Kept = 0, Others = 0;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
        if (UWorld* World = Context.World()) if (World->IsGameWorld()) ApplyAll(World, Fitted, Kept, Others);
    HullFitLine(TEXT("state"), Fitted, Kept, Others);
}
