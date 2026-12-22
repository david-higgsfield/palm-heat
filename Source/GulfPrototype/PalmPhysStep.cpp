#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/PhysicsSettings.h"

namespace PalmPhysStep
{
    static bool GIniRead = false;
    static bool GIniSubstepping = false;
    static const TCHAR* GFrom = TEXT("config");

    static TAutoConsoleVariable<int32> CVarPalmPhysStep(TEXT("palm.PhysStep"), 1,
        TEXT("1: the engine's physics sub-steps as Config/DefaultEngine.ini sets them (real time under 30 frames a second). ")
        TEXT("0: no sub-steps (the build without this part: slow motion under 30 frames a second)."),
        ECVF_Default);

    static void Apply(const TCHAR* Word)
    {
        UPhysicsSettings* Physics = GetMutableDefault<UPhysicsSettings>();
        if (!Physics) return;
        if (!GIniRead) { GIniRead = true; GIniSubstepping = Physics->bSubstepping; }
        const int32 Value = CVarPalmPhysStep.GetValueOnAnyThread() != 0 ? 1 : 0;
        Physics->bSubstepping = Value != 0 && GIniSubstepping;
        UE_LOG(LogTemp, Display, TEXT("PALM_PHYS %s value=%d from=%s substepping=%d ini_substepping=%d max_substep_s=%.4f max_substeps=%d max_physics_s=%.4f real_time_up_to_ms=%.0f"),
            Word, Value, GFrom, Physics->bSubstepping ? 1 : 0, GIniSubstepping ? 1 : 0, Physics->MaxSubstepDeltaTime, Physics->MaxSubsteps, Physics->MaxPhysicsDeltaTime,
            1000.f * (Physics->bSubstepping ? float(FMath::Max(1, Physics->MaxSubsteps)) * Physics->MaxSubstepDeltaTime : Physics->MaxPhysicsDeltaTime));
    }

    static FDelayedAutoRegisterHelper GStart(EDelayedRegisterRunPhase::EndOfEngineInit, []
    {
        int32 Value = 1;
        if (FParse::Value(FCommandLine::Get(), TEXT("-PalmPhysStep="), Value))
        {
            GFrom = TEXT("command-line");
            CVarPalmPhysStep->Set(Value != 0 ? 1 : 0, ECVF_SetByCommandline);
        }
        Apply(TEXT("start"));
        CVarPalmPhysStep->OnChangedDelegate().AddLambda([](IConsoleVariable*) { Apply(TEXT("state")); });
    });
}
