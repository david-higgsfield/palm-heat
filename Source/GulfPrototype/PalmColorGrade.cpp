#include "PalmColorGrade.h"
#include "Engine/Level.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"

namespace
{
struct FMiamiLook
{
    float MinEV, MaxEV, Compensation, WhiteBalance, Saturation, Contrast, Bloom, Vignette, LocalShadowContrast;
    FVector4 ShadowGain, MidtoneGain, HighlightGain;
};

const FMiamiLook Looks[] = {
    {11.0f, 14.3f, -.05f, 6350.f, .98f, 1.035f, .20f, .12f, .91f,
        FVector4(.965, 1.008, 1.031, 1.), FVector4(1.015, 1.001, .982, 1.), FVector4(1.022, 1.003, .973, 1.)},
    {7.3f, 11.5f, .40f, 6100.f, 1.02f, 1.020f, .24f, .12f, .70f,
        FVector4(.967, .987, 1.075, 1.), FVector4(1.028, .985, .994, 1.), FVector4(1.052, .987, .992, 1.)},
    {.8f, 4.8f, -.57f, 5700.f, .89f, 1.022f, .37f, .15f, .76f,
        FVector4(.943, .999, 1.055, 1.), FVector4(.992, 1.008, 1.012, 1.), FVector4(1.037, 1.002, .973, 1.)}
};

APostProcessVolume* GradeVolume(UWorld* World)
{
    static const FName Name(TEXT("PalmMiamiFilmGrade"));
    if (auto* Existing = FindObjectFast<APostProcessVolume>(World->PersistentLevel, Name))
        return Existing;

    FActorSpawnParameters Spawn;
    Spawn.Name = Name;
    Spawn.OverrideLevel = World->PersistentLevel;
    Spawn.ObjectFlags = RF_Transient;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Volume = World->SpawnActor<APostProcessVolume>(Spawn);
    if (!Volume) return nullptr;
    Volume->bUnbound = true;
    Volume->Priority = 20.f;
    FPostProcessSettings& S = Volume->Settings;
    S.bOverride_AutoExposureMethod = true;
    S.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
    S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
    S.bOverride_AutoExposureBias = S.bOverride_AutoExposureLowPercent = S.bOverride_AutoExposureHighPercent = true;
    S.AutoExposureLowPercent = 48.f;
    S.AutoExposureHighPercent = 85.f;
    S.bOverride_HistogramLogMin = S.bOverride_HistogramLogMax = true;
    S.HistogramLogMin = -8.f;
    S.HistogramLogMax = 17.f;
    S.bOverride_AutoExposureSpeedUp = S.bOverride_AutoExposureSpeedDown = true;
    S.AutoExposureSpeedUp = 3.5f;
    S.AutoExposureSpeedDown = 2.f;
    S.bOverride_LocalExposureHighlightContrastScale = S.bOverride_LocalExposureShadowContrastScale = true;
    S.bOverride_FilmSlope = S.bOverride_FilmToe = S.bOverride_FilmShoulder = true;
    S.FilmSlope = .87f;
    S.FilmToe = .51f;
    S.FilmShoulder = .30f;
    S.bOverride_WhiteTemp = S.bOverride_ColorContrast = S.bOverride_ColorSaturation = true;
    S.bOverride_ColorGainShadows = S.bOverride_ColorGainMidtones = S.bOverride_ColorGainHighlights = true;
    S.bOverride_BloomIntensity = S.bOverride_VignetteIntensity = true;
    return Volume;
}
}

void ApplyPalmGrade(UWorld* World, int32 FromPhase, int32 ToPhase, float Progress)
{
    if (!World || !World->PersistentLevel || !PalmMap::Of(World).bGrade) return;
    APostProcessVolume* Volume = GradeVolume(World);
    if (!Volume) return;
    const FMiamiLook& A = Looks[FMath::Clamp(FromPhase, 0, 2)];
    const FMiamiLook& B = Looks[FMath::Clamp(ToPhase, 0, 2)];
    const float T = FMath::Clamp(Progress, 0.f, 1.f);
    FPostProcessSettings& S = Volume->Settings;
    S.AutoExposureMinBrightness = FMath::Lerp(A.MinEV, B.MinEV, T);
    S.AutoExposureMaxBrightness = FMath::Lerp(A.MaxEV, B.MaxEV, T);
    S.AutoExposureBias = FMath::Lerp(A.Compensation, B.Compensation, T);
    S.LocalExposureShadowContrastScale = FMath::Lerp(A.LocalShadowContrast, B.LocalShadowContrast, T);
    const float DuskWeight = FMath::Lerp(FromPhase == 1 ? 1.f : 0.f, ToPhase == 1 ? 1.f : 0.f, T);
    S.LocalExposureHighlightContrastScale = FMath::Lerp(.88f, .83f, DuskWeight);
    S.bOverride_LumenSceneDetail = S.bOverride_LumenReflectionQuality = DuskWeight > 0.f;
    S.LumenSceneDetail = FMath::Lerp(1.f, 1.45f, DuskWeight);
    S.LumenReflectionQuality = FMath::Lerp(1.f, 1.5f, DuskWeight);
    S.WhiteTemp = FMath::Lerp(A.WhiteBalance, B.WhiteBalance, T);
    S.ColorSaturation = FVector4(1., 1., 1., FMath::Lerp(A.Saturation, B.Saturation, T));
    S.ColorContrast = FVector4(1., 1., 1., FMath::Lerp(A.Contrast, B.Contrast, T));
    S.ColorGainShadows = FMath::Lerp(A.ShadowGain, B.ShadowGain, T);
    S.ColorGainMidtones = FMath::Lerp(A.MidtoneGain, B.MidtoneGain, T);
    S.ColorGainHighlights = FMath::Lerp(A.HighlightGain, B.HighlightGain, T);
    S.BloomIntensity = FMath::Lerp(A.Bloom, B.Bloom, T);
    S.VignetteIntensity = FMath::Lerp(A.Vignette, B.Vignette, T);
}
