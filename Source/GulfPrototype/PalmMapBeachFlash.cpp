#include "PalmMapBeachFlash.h"
#include "PalmMap.h"
#include "PalmMapBeachLook.h"
#include "PalmBlastFx.h"

#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace
{

struct FFlashValues
{
    float HoldSeconds = 2.f;
    float ReleaseSeconds = 1.5f;
    float HoldSpeedUp = 0.f;
    float ReleaseSpeedUp = .5f;
    float FarCm = 15000.f;
    int32 Trigger = 1;
    int32 Hold = 1;

    float SmokeGlow = -1.f;
    float BurstFire = 1.f;
    float BurstLight = 1.f;
    float BurstGlint = 1.f;
    FString Source = TEXT("built in");
    bool bRead = false;
};
FFlashValues GFlash;

TAutoConsoleVariable<int32> CVarPalmMapFlash(TEXT("palm.Map.Flash"), 1,
    TEXT("On a map whose record says so (the Beach City map): 0 = the blast effects' own numbers (build 51: a white picture at a burst, then its smoke as a black cloud), ")
    TEXT("1 = the numbers of Config/DefaultPalmBeachFlash.ini for this map's night: the smoke's glow, a burst's fire, light and flash card (PalmMapBeachFlash.cpp; start switch -PalmFlash=). Nothing on any other map."));

bool SetValue(const FString& Key, const FString& Text)
{
    const float V = FCString::Atof(*Text);
    if (Key.Equals(TEXT("HoldSeconds"), ESearchCase::IgnoreCase)) GFlash.HoldSeconds = FMath::Clamp(V, 0.f, 30.f);
    else if (Key.Equals(TEXT("ReleaseSeconds"), ESearchCase::IgnoreCase)) GFlash.ReleaseSeconds = FMath::Clamp(V, 0.f, 30.f);
    else if (Key.Equals(TEXT("HoldSpeedUp"), ESearchCase::IgnoreCase)) GFlash.HoldSpeedUp = FMath::Clamp(V, 0.f, 20.f);
    else if (Key.Equals(TEXT("ReleaseSpeedUp"), ESearchCase::IgnoreCase)) GFlash.ReleaseSpeedUp = FMath::Clamp(V, 0.f, 20.f);
    else if (Key.Equals(TEXT("FarCm"), ESearchCase::IgnoreCase)) GFlash.FarCm = FMath::Max(V, 0.f);
    else if (Key.Equals(TEXT("Trigger"), ESearchCase::IgnoreCase)) GFlash.Trigger = FMath::Clamp(FCString::Atoi(*Text), 1, 2);
    else if (Key.Equals(TEXT("Hold"), ESearchCase::IgnoreCase)) GFlash.Hold = FCString::Atoi(*Text) != 0 ? 1 : 0;
    else if (Key.Equals(TEXT("SmokeGlow"), ESearchCase::IgnoreCase)) GFlash.SmokeGlow = FMath::Min(V, 1000.f);
    else if (Key.Equals(TEXT("BurstFire"), ESearchCase::IgnoreCase)) GFlash.BurstFire = FMath::Clamp(V, 0.f, 10.f);
    else if (Key.Equals(TEXT("BurstLight"), ESearchCase::IgnoreCase)) GFlash.BurstLight = FMath::Clamp(V, 0.f, 10.f);
    else if (Key.Equals(TEXT("BurstGlint"), ESearchCase::IgnoreCase)) GFlash.BurstGlint = FMath::Clamp(V, 0.f, 10.f);
    else return false;
    return true;
}

void ReadIni(bool bAgain)
{
    if (GFlash.bRead && !bAgain) return;
    GFlash = FFlashValues();
    GFlash.bRead = true;
    const FString Path = FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("DefaultPalmBeachFlash.ini"));
    FString Text;
    if (!FFileHelper::LoadFileToString(Text, *Path))
    {
        GFlash.Source = TEXT("built in (no file)");
        return;
    }
    TArray<FString> Lines;
    Text.ParseIntoArrayLines(Lines);
    int32 Taken = 0;
    for (FString Line : Lines)
    {
        int32 Cut = INDEX_NONE;
        if (Line.FindChar(TEXT(';'), Cut)) Line.LeftInline(Cut);
        FString Key, Value;
        if (!Line.Split(TEXT("="), &Key, &Value)) continue;
        if (SetValue(Key.TrimStartAndEnd(), Value.TrimStartAndEnd())) ++Taken;
    }
    GFlash.Source = FString::Printf(TEXT("file, %d values"), Taken);
}

struct FBlastWas
{
    bool bKept = false;
    float SmokeNight = 0.f, SmokeSunset = 0.f;
    FVector BurstFire = FVector::OneVector;
    TArray<FVector2f> Lights, Glints;
};
FBlastWas GWas;

bool IsBurst(FName Effect)
{
    return Effect.ToString().EndsWith(TEXT("Burst"));
}

FString SetBlast(bool bOn, bool bRefDay = false)
{
    UPalmBlastFxSettings* S = GetMutableDefault<UPalmBlastFxSettings>();
    if (!GWas.bKept)
    {
        GWas.bKept = true;
        GWas.SmokeNight = S->SmokeGlowNight;
        GWas.SmokeSunset = S->SmokeGlowSunset;
        GWas.BurstFire = S->BurstFire;
        for (const FPalmBlastFxLight& Row : S->Lights) GWas.Lights.Add(FVector2f(Row.Night, Row.Sunset));
        for (const FPalmBlastFxGlint& Row : S->Glints) GWas.Glints.Add(FVector2f(Row.Night, Row.Sunset));
    }
    if (GWas.Lights.Num() != S->Lights.Num() || GWas.Glints.Num() != S->Glints.Num()) return TEXT("the blast's rows changed: nothing set");
    S->SmokeGlowNight = GWas.SmokeNight;
    S->SmokeGlowSunset = GWas.SmokeSunset;
    S->BurstFire = GWas.BurstFire;
    for (int32 I = 0; I < S->Lights.Num(); ++I) { S->Lights[I].Night = GWas.Lights[I].X; S->Lights[I].Sunset = GWas.Lights[I].Y; }
    for (int32 I = 0; I < S->Glints.Num(); ++I) { S->Glints[I].Night = GWas.Glints[I].X; S->Glints[I].Sunset = GWas.Glints[I].Y; }
    if (!bOn) return TEXT("the blast's own numbers");
    if (bRefDay)
    {
        S->SmokeGlowNight = S->SmokeGlowSunset = .2f;
        return TEXT("RefDay");
    }
    int32 Lights = 0, Glints = 0;
    if (GFlash.SmokeGlow >= 0.f) S->SmokeGlowNight = S->SmokeGlowSunset = GFlash.SmokeGlow;
    S->BurstFire.Y = GWas.BurstFire.Y * GFlash.BurstFire;
    S->BurstFire.Z = GWas.BurstFire.Z * GFlash.BurstFire;
    for (FPalmBlastFxLight& Row : S->Lights)
        if (IsBurst(Row.Effect)) { Row.Night *= GFlash.BurstLight; Row.Sunset *= GFlash.BurstLight; ++Lights; }
    for (FPalmBlastFxGlint& Row : S->Glints)
        if (IsBurst(Row.Effect)) { Row.Night *= GFlash.BurstGlint; Row.Sunset *= GFlash.BurstGlint; ++Glints; }
    return FString::Printf(TEXT("smoke_glow=%.3f (was night %.3f, low sun %.3f) burst_fire=x%.2f burst_light=x%.2f on %d rows burst_glint=x%.2f on %d rows"),
        GFlash.SmokeGlow, GWas.SmokeNight, GWas.SmokeSunset, GFlash.BurstFire, GFlash.BurstLight, Lights, GFlash.BurstGlint, Glints);
}

UPalmMapBeachFlash* FlashOf(UWorld* World, const TCHAR* What)
{
    UPalmMapBeachFlash* Flash = World && PalmMap::Of(World).bBeachFlash ? World->GetSubsystem<UPalmMapBeachFlash>() : nullptr;
    if (!Flash) UE_LOG(LogTemp, Display, TEXT("PALM_FLASH %s: this map sets nothing at a blast: nothing done"), What);
    return Flash;
}

FAutoConsoleCommandWithWorldAndArgs CmdFlashSet(TEXT("palm.Map.Flash.Set"),
    TEXT("palm.Map.Flash.Set <Key> <value>: one number of Config/DefaultPalmBeachFlash.ini, at once in the running game (HoldSeconds, ReleaseSeconds, HoldSpeedUp, ReleaseSpeedUp, FarCm, Trigger); no file is written."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        UPalmMapBeachFlash* Flash = FlashOf(World, TEXT("set"));
        if (!Flash) return;
        const bool bTaken = Args.Num() >= 2 && SetValue(Args[0], Args[1]);
        if (bTaken) Flash->Changed();
        UE_LOG(LogTemp, Display, TEXT("PALM_FLASH set %s: %s"), bTaken ? TEXT("taken") : TEXT("NOT TAKEN (palm.Map.Flash.Set <Key> <value>)"), *Flash->StatusLine());
    }));

FAutoConsoleCommandWithWorldAndArgs CmdFlashReload(TEXT("palm.Map.Flash.Reload"), TEXT("palm.Map.Flash.Reload: reads Config/DefaultPalmBeachFlash.ini again."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
    {
        UPalmMapBeachFlash* Flash = FlashOf(World, TEXT("reload"));
        if (!Flash) return;
        ReadIni(true);
        Flash->Changed();
        UE_LOG(LogTemp, Display, TEXT("PALM_FLASH reload: %s"), *Flash->StatusLine());
    }));

FAutoConsoleCommandWithWorldAndArgs CmdFlashStatus(TEXT("palm.Map.Flash.Status"), TEXT("palm.Map.Flash.Status: one line of the hold's state."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
    {
        if (UPalmMapBeachFlash* Flash = FlashOf(World, TEXT("status"))) UE_LOG(LogTemp, Display, TEXT("PALM_FLASH status %s"), *Flash->StatusLine());
    }));
}

bool UPalmMapBeachFlash::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPalmMapBeachFlash::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UPalmMapBeachFlash, STATGROUP_Tickables);
}

FString UPalmMapBeachFlash::StatusLine() const
{
    return FString::Printf(TEXT("switch=%d blast_set=%d smoke_glow=%.3f burst_fire=x%.2f burst_light=x%.2f burst_glint=x%.2f | hold=%d state=%d (0 off, 1 held, 2 released) bursts=%d holds=%d last_burst_m=%.1f hold_s=%.2f release_s=%.2f hold_up=%.2f release_up=%.2f far_m=%.0f trigger=%d ini=%s"),
        CVarPalmMapFlash.GetValueOnGameThread(), Applied, GFlash.SmokeGlow, GFlash.BurstFire, GFlash.BurstLight, GFlash.BurstGlint, GFlash.Hold, State, Bursts, Holds, LastAwayCm * .01f,
        GFlash.HoldSeconds, GFlash.ReleaseSeconds, GFlash.HoldSpeedUp, GFlash.ReleaseSpeedUp, GFlash.FarCm * .01f, GFlash.Trigger, *GFlash.Source);
}

void UPalmMapBeachFlash::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!PalmMap::Of(&InWorld).bBeachFlash) return;
    int32 Given = 0;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmFlash="), Given)) CVarPalmMapFlash->Set(Given, ECVF_SetByCommandline);
    ReadIni(false);
    bOn = true;

    Applied = CVarPalmMapFlash.GetValueOnGameThread() > 0 ? 1 : 0;
    if (Applied) UE_LOG(LogTemp, Display, TEXT("PALM_FLASH blast %s"), *SetBlast(true));
    ActorSpawned = InWorld.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UPalmMapBeachFlash::OnActorSpawned));
    UE_LOG(LogTemp, Display, TEXT("PALM_FLASH start %s (the blast effects' numbers for this map's night are set in memory; no light is made, nothing of the level's picture is set)"), *StatusLine());
}

void UPalmMapBeachFlash::Deinitialize()
{
    if (ActorSpawned.IsValid())
    {
        if (UWorld* World = GetWorld()) World->RemoveOnActorSpawnedHandler(ActorSpawned);
        ActorSpawned.Reset();
    }
    Fresh.Reset();
    Hold = nullptr;
    if (bOn && GWas.bKept) SetBlast(false);
    bOn = false;
    Super::Deinitialize();
}

void UPalmMapBeachFlash::OnActorSpawned(AActor* Actor)
{
    if (Actor && Actor->IsA<APalmBlastFxActor>()) Fresh.Add(Actor);
}

void UPalmMapBeachFlash::Put(UWorld& World, int32 Wanted, double Now, const TCHAR* Why)
{
    if (Wanted != 0 && !Hold)
    {
        FActorSpawnParameters Spawn;
        Spawn.OverrideLevel = World.PersistentLevel;
        Spawn.ObjectFlags = RF_Transient;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Hold = World.SpawnActor<APostProcessVolume>(Spawn);
        if (!Hold) return;
        Hold->bUnbound = true;
        Hold->Priority = 40.f;
        Hold->BlendWeight = 1.f;

        if (World.RemovePostProcessVolume(Hold)) World.AddPostProcessVolume(Hold.Get());
    }
    if (Hold)
    {
        FPostProcessSettings& S = Hold->Settings;
        S.bOverride_AutoExposureSpeedUp = Wanted != 0;
        S.AutoExposureSpeedUp = Wanted == 1 ? GFlash.HoldSpeedUp : GFlash.ReleaseSpeedUp;
        Hold->bEnabled = Wanted != 0;
    }
    if (Wanted == State) return;
    if (Wanted == 1)
    {
        HeldAt = Now;
        ++Holds;
        UE_LOG(LogTemp, Display, TEXT("PALM_FLASH hold n=%d burst_m=%.1f t=%.2f speed_up=%.2f for_s=%.2f then=%.2f for_s=%.2f why=%s"),
            Holds, LastAwayCm * .01f, Now, GFlash.HoldSpeedUp, GFlash.HoldSeconds, GFlash.ReleaseSpeedUp, GFlash.ReleaseSeconds, Why);
    }
    else if (Wanted == 0)
        UE_LOG(LogTemp, Display, TEXT("PALM_FLASH free n=%d t=%.2f held_and_released_s=%.2f bursts=%d why=%s (the level's own exposure speed again)"), Holds, Now, Now - HeldAt, Bursts, Why);
    State = Wanted;
}

void UPalmMapBeachFlash::Tick(float DeltaTime)
{
    UWorld* World = GetWorld();
    if (!World) return;
    const double Now = World->GetTimeSeconds();

    bool bBurst = false;
    for (const TWeakObjectPtr<AActor>& Weak : Fresh)
    {
        const APalmBlastFxActor* Effect = Cast<APalmBlastFxActor>(Weak.Get());
        if (!Effect) continue;
        const bool bKnows = Effect->CameraAway >= 0.f;
        if (GFlash.Trigger < 2 && !bKnows) continue;
        if (bKnows && GFlash.FarCm > 0.f && Effect->CameraAway > GFlash.FarCm) continue;
        bBurst = true;
        LastAwayCm = Effect->CameraAway;
    }
    Fresh.Reset();

    const bool bRefDay = FPalmBeachLook::IsReferenceDay(World);
    const int32 Want = CVarPalmMapFlash.GetValueOnGameThread() > 0 ? (bRefDay ? 2 : 1) : 0;
    if (Want != Applied || bChanged)
    {
        Applied = Want;
        bChanged = false;
        UE_LOG(LogTemp, Display, TEXT("PALM_FLASH blast %s (switch=%d; measured again within three ticks)"), *SetBlast(Want != 0, bRefDay), Want);
        if (Nudge == 0) Nudge = 1;
    }
    if (Nudge != 0)
        if (IConsoleVariable* Share = IConsoleManager::Get().FindConsoleVariable(TEXT("palm.Map.EffectsDay")))
        {
            if (Nudge == 1)
            {
                NudgeWas = Share->GetFloat();
                Share->Set((NudgeWas >= 0.f ? NudgeWas : FMath::Max(PalmMap::Of(World).EffectsDay, 0.f)) + .01f, ECVF_SetByConsole);
                Nudge = 2;
            }
            else if (Nudge < 4) ++Nudge;
            else
            {
                Share->Set(NudgeWas, ECVF_SetByConsole);
                Nudge = 0;
            }
        }
    if (Want == 0 || GFlash.Hold == 0)
    {
        if (State != 0) Put(*World, 0, Now, TEXT("switched off"));
        return;
    }
    if (bBurst)
    {
        ++Bursts;
        HoldUntil = Now + GFlash.HoldSeconds;
        ReleaseUntil = HoldUntil + GFlash.ReleaseSeconds;
        Put(*World, 1, Now, TEXT("a burst"));
    }
    else if (State == 1 && Now >= HoldUntil) Put(*World, GFlash.ReleaseSeconds > 0.f ? 2 : 0, Now, TEXT("the hold's time is over"));
    else if (State == 2 && Now >= ReleaseUntil) Put(*World, 0, Now, TEXT("the release's time is over"));
    else if (State != 0) Put(*World, State, Now, TEXT("kept"));
}
