#include "PalmLoco2A.h"
#include "PalmMotion.h"
#include "GulfCharacter.h"
#include "PalmWeaponCarry.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"

namespace
{
const TCHAR* const Loco2Section = TEXT("PalmLoco2");

IConsoleVariable* PalmLoco2Variable()
{
    static IConsoleVariable* Variable = nullptr;
    if (!Variable)
    {
        IConsoleManager& Manager = IConsoleManager::Get();
        Variable = Manager.FindConsoleVariable(TEXT("palm.Loco2"));
        if (!Variable)
            Variable = Manager.RegisterConsoleVariable(TEXT("palm.Loco2"), 0,
                TEXT("Walking and running, a sum of bits: 1 = the straight line (starts, stops, taps, changes of gait, the idle), ")
                TEXT("2 = the turns. 0 = today's game. Start switch -PalmLoco2=<n>; Loco2Default in Config/DefaultPalmLoco2.ini."),
                ECVF_Default);
    }
    return Variable;
}

struct FPalmLoco2Register { FPalmLoco2Register() { PalmLoco2Variable(); } } GPalmLoco2Register;

struct FLoco2AValues
{
    bool bRead = false;
    int32 Starts = 1, Stops = 1, Gaits = 1, Idle = 1;
    int32 Taps = 1;
    float StopLatency = 2.f;
    int32 StopLatencySeconds = 1;
    float GaitUp = 380.f;
    float GaitDown = 420.f;
    float GaitLeast = 60.f;
    TArray<FPalmMotionClip> Rows;
};

FLoco2AValues& Values()
{
    static FLoco2AValues V;
    if (V.bRead) return V;
    V.bRead = true;
    FString Ini;
    FConfigCacheIni::LoadGlobalIniFile(Ini, TEXT("PalmLoco2"));
    int32 Start = 0;
    TArray<FString> Lines;
    if (GConfig)
    {
        GConfig->GetInt(Loco2Section, TEXT("Loco2Default"), Start, Ini);
        GConfig->GetInt(Loco2Section, TEXT("AStarts"), V.Starts, Ini);
        GConfig->GetInt(Loco2Section, TEXT("AStops"), V.Stops, Ini);
        GConfig->GetInt(Loco2Section, TEXT("AGaits"), V.Gaits, Ini);
        GConfig->GetInt(Loco2Section, TEXT("AIdle"), V.Idle, Ini);
        GConfig->GetInt(Loco2Section, TEXT("ATaps"), V.Taps, Ini);
        GConfig->GetFloat(Loco2Section, TEXT("AStopLatency"), V.StopLatency, Ini);
        GConfig->GetInt(Loco2Section, TEXT("AStopLatencySeconds"), V.StopLatencySeconds, Ini);
        GConfig->GetFloat(Loco2Section, TEXT("AGaitUp"), V.GaitUp, Ini);
        GConfig->GetFloat(Loco2Section, TEXT("AGaitDown"), V.GaitDown, Ini);
        GConfig->GetFloat(Loco2Section, TEXT("AGaitLeast"), V.GaitLeast, Ini);
        GConfig->GetArray(Loco2Section, TEXT("ALead"), Lines, Ini);
    }
    for (const FString& Line : Lines)
    {
        FPalmMotionClip Row;
        if (FPalmMotionClip::StaticStruct()->ImportText(*Line, &Row, nullptr, PPF_None, GLog, TEXT("FPalmMotionClip")) && !Row.Key.IsNone())
            V.Rows.Add(MoveTemp(Row));
        else
            UE_LOG(LogTemp, Warning, TEXT("PALM_LOCO2A a line ALead of [PalmLoco2] could not be read: %s"), *Line);
    }
    V.GaitUp = FMath::Clamp(V.GaitUp, 50.f, 5000.f);
    V.GaitDown = FMath::Clamp(V.GaitDown, 50.f, 5000.f);
    V.StopLatency = FMath::Clamp(V.StopLatency, 0.f, 4.f);

    const bool bLine = FParse::Value(FCommandLine::Get(), TEXT("-PalmLoco2="), Start);
    PalmLoco2Variable()->Set(Start, bLine ? ECVF_SetByCommandline : ECVF_SetByProjectSetting);
    UE_LOG(LogTemp, Display, TEXT("PALM_LOCO2A palm.Loco2=%d (%s); starts %d (taps %d) stops %d (latency %.1f frames, in seconds %d) gaits %d idle %d; gait up %.0f down %.0f least %.0f; %d lead rows; ini %s"),
        PalmLoco2Variable()->GetInt(), bLine ? TEXT("start switch") : TEXT("ini"), V.Starts, V.Taps, V.Stops, V.StopLatency, V.StopLatencySeconds, V.Gaits, V.Idle, V.GaitUp, V.GaitDown, V.GaitLeast,
        V.Rows.Num(), *Ini);
    return V;
}

bool GServed = true;

bool Served(const ACharacter& Character)
{
    const AGulfCharacter* Hero = Cast<AGulfCharacter>(&Character);
    if (!Hero) return true;
    if (Hero->IsBoardWalking()) return false;
    return Hero->GetEquippedSlot() == 0 || FPalmWeaponCarry::IsLow(*Hero);
}

int32 TableKey()
{
    if (!PalmLoco2A::On() || !GServed) return 0;
    const FLoco2AValues& V = Values();
    return 1 | (V.Starts ? 2 : 0) | (V.Stops ? 4 : 0) | (V.Starts && V.Taps ? 8 : 0);
}

TMap<const void*, int32>& Made()
{
    static TMap<const void*, int32> Map;
    return Map;
}

const FName RoleStart(TEXT("Start")), RoleStop(TEXT("Stop"));
const FName SlotWalkStart(TEXT("WalkStart")), SlotJogStart(TEXT("JogStart")), SlotSprintStart(TEXT("SprintStart"));
const FName SlotWalkStopTap(TEXT("WalkStopTap")), SlotJogStopTap(TEXT("JogStopTap")), SlotSprintStopTap(TEXT("SprintStopTap"));

struct FLoco2AMomentum
{
    TWeakObjectPtr<const ACharacter> Owner;
    float Target = 0.f;
    float Shown = 0.f;
    bool bRamp = false;
};
FLoco2AMomentum GMomentum;

bool Ramps(const ACharacter& Character, const UCharacterMovementComponent& Move)
{
    return Move.IsMovingOnGround() && !Character.bIsCrouched && !Character.bUseControllerRotationYaw &&
           Character.GetVelocity().Size2D() > Values().GaitLeast;
}

const int32 UnevenSteps[] = {1, 2, 1, 3, 1, 1, 2, 3, 2, 1, 1, 3};
double GUnevenBase = 0.;
uint32 GUnevenAt = 0;
FDelegateHandle GUnevenHandle;

void UnevenChanged(IConsoleVariable* Variable)
{
    const bool bWanted = Variable->GetInt() != 0;
    if (bWanted && !GUnevenHandle.IsValid())
    {
        if (!FApp::UseFixedTimeStep())
        {
            UE_LOG(LogTemp, Warning, TEXT("PALM_LOCO2A palm.Loco2TestUneven needs -UseFixedTimeStep: nothing changed"));
            return;
        }
        GUnevenBase = FApp::GetFixedDeltaTime();
        GUnevenAt = 0;
        GUnevenHandle = FCoreDelegates::OnBeginFrame.AddLambda([]()
        {
            FApp::SetFixedDeltaTime(GUnevenBase * UnevenSteps[GUnevenAt++ % UE_ARRAY_COUNT(UnevenSteps)]);
        });
        UE_LOG(LogTemp, Display, TEXT("PALM_LOCO2A test: uneven frames ON, base step %.5f s, frames of 1, 2 and 3 steps"), GUnevenBase);
    }
    else if (!bWanted && GUnevenHandle.IsValid())
    {
        FCoreDelegates::OnBeginFrame.Remove(GUnevenHandle);
        GUnevenHandle.Reset();
        FApp::SetFixedDeltaTime(GUnevenBase);
        UE_LOG(LogTemp, Display, TEXT("PALM_LOCO2A test: uneven frames OFF, step %.5f s again"), GUnevenBase);
    }
}
FAutoConsoleVariable CVarPalmLoco2TestUneven(TEXT("palm.Loco2TestUneven"), 0,
    TEXT("For the stand's tests only (needs -UseFixedTimeStep): 1 = each frame lasts 1, 2 or 3 fixed steps in a fixed order (10 to 30 frames a second, uneven). 0 = every frame one step."),
    FConsoleVariableDelegate::CreateStatic(&UnevenChanged), ECVF_Default);
}

int32 PalmLoco2A::Bits()
{
    Values();
    return PalmLoco2Variable()->GetInt();
}

bool PalmLoco2A::On() { return (Bits() & 1) != 0; }

bool PalmLoco2A::Stale(const void* Driver)
{
    const int32* Was = Made().Find(Driver);
    return (Was ? *Was : 0) != TableKey();
}

void PalmLoco2A::Leads(const void* Driver, FName Family, const USkeleton* Skeleton, TArray<FPalmLead>& Leads)
{
    const int32 Now = TableKey();
    if (Now != 0 || Made().Contains(Driver)) Made().Add(Driver, Now);
    if (Now == 0 || Leads.IsEmpty() || !Skeleton) return;
    const FLoco2AValues& V = Values();
    const FString Prefixes[] = {TEXT("Shared."), Family.ToString() + TEXT(".")};
    TArray<FString> Keys;
    TArray<FPalmLead> Mine;
    for (const FString& Prefix : Prefixes)
        for (const FPalmMotionClip& Row : V.Rows)
        {
            const FString FullKey = Row.Key.ToString();
            if (!FullKey.StartsWith(Prefix) || Row.Sequence.IsNull()) continue;

            FString Slot = FullKey.RightChop(Prefix.Len());
            const FString Key = Slot;
            Slot.RemoveFromStart(TEXT("Lead."));
            int32 Dot = INDEX_NONE;
            if (Slot.FindLastChar(TEXT('.'), Dot)) Slot.LeftInline(Dot);

            const bool bTap = Row.Lead == RoleStop && Slot.EndsWith(TEXT("StopTap"));
            if (!((Row.Lead == RoleStart && V.Starts) || (Row.Lead == RoleStop && (bTap ? V.Starts && V.Taps : V.Stops != 0)))) continue;
            UAnimSequence* Sequence = Row.Sequence.LoadSynchronous();
            if (!Sequence || Sequence->GetSkeleton() != Skeleton || Sequence->IsValidAdditive())
            {
                UE_LOG(LogTemp, Warning, TEXT("PALM_LOCO2A needs a full-body sequence on the leader skeleton: %s"), *Row.Sequence.ToString());
                continue;
            }
            if (!Sequence->IsRooted()) Sequence->AddToRoot();
            FPalmLead Entry;
            Entry.Slot = FName(Slot);
            Entry.Role = Row.Lead;
            Entry.Sequence = Sequence;
            Entry.Length = Sequence->GetPlayLength();
            Entry.From = FMath::Clamp(Row.From, 0.f, Entry.Length);
            Entry.To = FMath::Clamp(FMath::Max(Row.To, Row.From), Entry.From, Entry.Length);
            Entry.End = Row.End < 0.f ? Entry.Length : FMath::Clamp(Row.End, Entry.From, Entry.Length);
            Entry.Rate = FMath::Clamp(Row.Rate, .25f, 4.f);
            Entry.Travel = FMath::Clamp(Row.Travel, .25f, 4.f);
            Entry.Blend = FMath::Clamp(Row.Blend, 0.f, 1.f);
            Entry.bMirror = Row.bMirror;
            Entry.Hold = Row.Hold;
            Entry.Tap = Row.Tap;
            Entry.Grace = Row.Grace;
            Entry.Fade = Row.Fade;
            Entry.bUnplant = Row.bUnplant;
            Entry.Steps = Row.Steps;
            Entry.Steps.Sort();

            const int32 Samples = FMath::Max(2, FMath::RoundToInt32(Entry.Length * 120.f) + 1);
            Entry.Path.Reserve(Samples);
            Entry.Yaw.Reserve(Samples);
            float Unwound = 0.f, Before = 0.f;
            for (int32 I = 0; I < Samples; ++I)
            {
                const FTransform Root = Sequence->ExtractRootTrackTransform(FAnimExtractContext(double(FMath::Min(I / 120.f, Entry.Length))), nullptr);
                const float Yaw = float(Root.GetRotation().Rotator().Yaw);
                Unwound = I ? Unwound + FMath::FindDeltaAngleDegrees(Before, Yaw) : Yaw;
                Before = Yaw;
                Entry.Path.Add(FVector2f(float(Root.GetTranslation().X), float(Root.GetTranslation().Y)));
                Entry.Yaw.Add(Unwound);
            }
            const int32 Same = Keys.IndexOfByKey(Key);
            if (Same != INDEX_NONE) Mine[Same] = MoveTemp(Entry);
            else
            {
                Keys.Add(Key);
                Mine.Add(MoveTemp(Entry));
            }
        }
    if (Mine.IsEmpty()) return;

    TArray<FName> Slots;
    for (const FPalmLead& L : Mine) Slots.AddUnique(L.Slot);
    const int32 Before = Leads.Num();
    Leads.RemoveAll([&Slots](const FPalmLead& L) { return Slots.Contains(L.Slot); });
    const int32 Removed = Before - Leads.Num();
    static bool bRowsSaid = false;
    for (int32 I = 0; I < Mine.Num() && !bRowsSaid; ++I)
    {
        const FPalmLead& L = Mine[I];
        const FVector2D Travelled = L.PathAt(L.Length) - L.PathAt(0.f);
        UE_LOG(LogTemp, Display, TEXT("PALM_LOCO2A lead %s %s %s: %.3f s, root %.1f cm; from %.3f to %.3f end %.3f rate %.2f travel %.3f mirror %d steps %d hold %.2f"),
            *Family.ToString(), *Keys[I], *L.Sequence->GetName(), L.Length, Travelled.Size(), L.From, L.To, L.End, L.Rate, L.Travel, L.bMirror ? 1 : 0, L.Steps.Num(), L.Hold);
    }
    bRowsSaid = true;
    Leads.Append(MoveTemp(Mine));
    UE_LOG(LogTemp, Display, TEXT("PALM_LOCO2A table %s: key %d, %d rows of the plan replaced by %d rows of [PalmLoco2]; %d leading clips in all"),
        *Family.ToString(), Now, Removed, Keys.Num(), Leads.Num());
}

float PalmLoco2A::EntryTime(const FPalmLead& Clip, float Time, float DeltaSeconds)
{
    if (!On() || !GServed || Clip.Role != RoleStop) return Time;
    const FLoco2AValues& V = Values();
    if (V.Stops == 0 || V.StopLatency <= 0.f) return Time;

    const float Latency = V.StopLatencySeconds != 0
        ? FMath::Min(V.StopLatency, 1.f) * DeltaSeconds + FMath::Max(V.StopLatency - 1.f, 0.f) / 30.f
        : V.StopLatency * DeltaSeconds;
    return FMath::Min(Time + FMath::Min(Latency, .25f) * Clip.Rate, Clip.End);
}

FName PalmLoco2A::StopAfterStart(FName StartSlot, const TArray<FPalmLead>& Leads)
{
    if (!On() || !GServed) return NAME_None;
    const FLoco2AValues& V = Values();
    if (V.Starts == 0 || V.Taps == 0) return NAME_None;
    const FName Tap = StartSlot == SlotWalkStart ? SlotWalkStopTap : StartSlot == SlotJogStart ? SlotJogStopTap : StartSlot == SlotSprintStart ? SlotSprintStopTap : FName();
    if (Tap.IsNone()) return NAME_None;
    for (const FPalmLead& L : Leads)
        if (L.Slot == Tap) return Tap;
    return NAME_None;
}

void PalmLoco2A::SpeedSet(ACharacter& Character)
{
    FLoco2AMomentum& M = GMomentum;
    UCharacterMovementComponent* Move = Character.GetCharacterMovement();
    if (!Move) return;
    if (Character.IsPlayerControlled()) GServed = Served(Character);
    if (!On() || !GServed || Values().Gaits == 0 || !Character.IsPlayerControlled())
    {
        if (M.Owner.Get() == &Character) M = FLoco2AMomentum();
        return;
    }
    if (M.Owner.Get() != &Character)
    {
        M = FLoco2AMomentum();
        M.Owner = &Character;
        M.Shown = Move->MaxWalkSpeed;
    }
    M.Target = Move->MaxWalkSpeed;

    if (Ramps(Character, *Move) && M.Shown > 1.f)
    {
        Move->MaxWalkSpeed = M.Shown;
        M.bRamp = !FMath::IsNearlyEqual(M.Shown, M.Target, .01f);
    }
    else
    {
        M.Shown = M.Target;
        M.bRamp = false;
    }
}

void PalmLoco2A::Momentum(ACharacter& Character, float DeltaSeconds)
{
    FLoco2AMomentum& M = GMomentum;
    if (Character.IsPlayerControlled()) GServed = Served(Character);
    if (M.Owner.Get() != &Character) return;
    UCharacterMovementComponent* Move = Character.GetCharacterMovement();
    if (!Move) return;
    const FLoco2AValues& V = Values();
    if (!On() || !GServed || V.Gaits == 0)
    {
        if (M.bRamp) Move->MaxWalkSpeed = M.Target;
        M = FLoco2AMomentum();
        return;
    }
    if (!Ramps(Character, *Move) || DeltaSeconds <= UE_SMALL_NUMBER || FMath::IsNearlyEqual(M.Shown, M.Target, .01f))
    {
        if (M.bRamp) Move->MaxWalkSpeed = M.Target;
        M.Shown = M.Target;
        M.bRamp = false;
        return;
    }
    M.Shown = FMath::FInterpConstantTo(M.Shown, M.Target, DeltaSeconds, M.Target > M.Shown ? V.GaitUp : V.GaitDown);
    Move->MaxWalkSpeed = M.Shown;
    M.bRamp = !FMath::IsNearlyEqual(M.Shown, M.Target, .01f);
}
