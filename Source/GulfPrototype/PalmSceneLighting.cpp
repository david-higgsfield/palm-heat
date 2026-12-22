#include "PalmSceneLighting.h"
#include "PalmColorGrade.h"
#include "PalmGroundFinish.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/RectLight.h"
#include "Engine/Scene.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "UObject/UObjectGlobals.h"
#include "EngineUtils.h"

namespace
{
constexpr float TransitionSeconds = 1.8f;
struct FMiamiLight
{
    float Elevation, RayAzimuth, Lux, Temperature, DiscAngle, SkyGain;
    float Haze, StreetPower, LobbyPower;
    float SunBounce = 1.f;
};

const FMiamiLight Phases[] = {
    {49.f, -58.f, 42000.f, 5600.f, .57f, .88f, .0070f, 0.f, .15f},
    {5.5f, -15.f,  3200.f, 4100.f, .72f, 2.60f,.0095f, .66f, 1.06f, 1.25f},
    {32.f, 134.f,     2.5f, 8500.f, .66f, 1.06f,.0065f, 1.f, 1.f}
};

const FVector2D HotelDoors[] = {
    {-12900, -1570}, {-10150, -1520}, {-7450, -1570}, {-4750, -1480}, {-2050, -1570},
    {2050, -1570}, {4750, -1510}, {7450, -1570}, {10150, -1515}, {12900, -1570}
};

float ExposureBlend(float A, float B, float T)
{

    return FMath::Exp2(FMath::Lerp(FMath::Log2(A), FMath::Log2(B), T));
}
}

void FPalmSceneLighting::Initialize(UWorld* World)
{
    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("PalmFinish"))) continue;
        auto* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
        if (!Light) continue;
        Sun = Light;
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetUseTemperature(true);
        Light->SetLightColor(FLinearColor::White);
        Light->SetAtmosphereSunLight(true);
        Light->SetAtmosphereSunLightIndex(0);
        Light->SetCastShadows(true);
        Light->SetCastRaytracedShadows(ECastRayTracedShadow::Enabled);
        Light->SetLightSourceSoftAngle(0.f);
        Light->SetShadowBias(.38f);
        Light->SetVolumetricScatteringIntensity(.85f);
        break;
    }
    for (TActorIterator<ASkyLight> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("PalmFinish"))) continue;
        auto* Light = It->GetLightComponent();
        Sky = Light;

        Light->SetMobility(EComponentMobility::Movable);
        Light->SourceType = SLS_CapturedScene;
        Light->SetCubemap(nullptr);
        Light->SetLowerHemisphereColor(FLinearColor::Black);
        Light->SetLightColor(FLinearColor::White);
        Light->SetRealTimeCapture(true);
        Light->MarkRenderStateDirty();
        break;
    }
    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("PalmFinish"))) continue;
        auto* Layer = It->GetComponent();
        Fog = Layer;
        Layer->SetFogHeightFalloff(.24f);
        Layer->SetFogInscatteringColor(FLinearColor::Black);
        Layer->SetDirectionalInscatteringColor(FLinearColor::Black);
        Layer->SetSkyAtmosphereAmbientContributionColorScale(FLinearColor(.86f, .94f, 1.f));
        Layer->SetStartDistance(650.f);
        Layer->SetFogMaxOpacity(.52f);
        Layer->SetVolumetricFog(true);
        Layer->SetVolumetricFogDistance(10500.f);
        Layer->SetVolumetricFogScatteringDistribution(.43f);
        Layer->SetVolumetricFogExtinctionScale(.85f);
        break;
    }

    for (TActorIterator<APointLight> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("PalmLamp"))) continue;
        auto* Light = Cast<UPointLightComponent>(It->GetLightComponent());
        if (!Light) continue;

        const float Height = It->GetActorLocation().Z;
        const bool Roadway = Height > 650.f;
        const bool Deco = !Roadway && Height > 405.f;
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetUseInverseSquaredFalloff(true);
        Light->SetUseTemperature(true);
        Light->SetTemperature(Roadway ? 3350.f : Deco ? 2750.f : 3100.f);
        Light->SetLightColor(FLinearColor::White);
        Light->SetSourceRadius(Roadway ? 19.f : Deco ? 16.f : 13.f);
        Light->SetAttenuationRadius(Roadway ? 1900.f : Deco ? 1200.f : 980.f);
        Light->SetCastShadows(true);

        Light->SetCastRaytracedShadows(ECastRayTracedShadow::Disabled);
        Light->SetMaxDrawDistance(Roadway ? 9600.f : 7500.f);
        Light->SetMaxDistanceFadeRange(1800.f);
        Light->SetVolumetricScatteringIntensity(.25f);
        Practicals.Add({Light, Roadway ? 14800.f : Deco ? 3750.f : 3050.f, false});
    }
    for (int32 I = 0; I < UE_ARRAY_COUNT(HotelDoors); ++I)
    {

        const FVector Location(HotelDoors[I].X, HotelDoors[I].Y + 42.f, 255.f);
        FActorSpawnParameters Spawn;
        Spawn.ObjectFlags |= RF_Transient;
        Spawn.Name = FName(*FString::Printf(TEXT("PalmLobbyLight_%d"), I));
        Spawn.OverrideLevel = World->PersistentLevel;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        ARectLight* Actor = FindObjectFast<ARectLight>(World->PersistentLevel, Spawn.Name);
        if (!Actor) Actor = World->SpawnActor<ARectLight>(Location, FRotator(-18.f, 90.f, 0.f), Spawn);
        if (!Actor) continue;
        auto* Light = Cast<URectLightComponent>(Actor->GetLightComponent());
        if (!Light) continue;
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetSourceWidth(170.f);
        Light->SetSourceHeight(105.f);
        Light->SetAttenuationRadius(1350.f);
        Light->SetBarnDoorAngle(56.f);
        Light->SetBarnDoorLength(20.f);
        const bool CoolGlass = I == 2 || I == 6 || I == 9;
        Light->SetUseTemperature(true);
        Light->SetTemperature(CoolGlass ? 4200.f : 2900.f);
        Light->SetLightColor(CoolGlass ? FLinearColor(.62f, 1.f, .90f) : FLinearColor::White);
        Light->SetCastShadows(true);
        Light->SetCastRaytracedShadows(ECastRayTracedShadow::Disabled);
        Light->SetMaxDrawDistance(6800.f);
        Light->SetMaxDistanceFadeRange(1500.f);
        Light->SetVolumetricScatteringIntensity(.18f);
        Practicals.Add({Light, CoolGlass ? 2550.f : 3400.f, true});
    }
    UE_LOG(LogTemp, Display, TEXT("Miami lighting rig: directed key %d, captured sky %d, fog %d, %d practicals"),
        Sun.IsValid(), Sky.IsValid(), Fog.IsValid(), Practicals.Num());
    FPalmGroundFinish::Initialize(World);
    bInitialized = true;
}

void FPalmSceneLighting::Apply(UWorld* World, float Mix)
{
    const FMiamiLight& A = Phases[From];
    const FMiamiLight& B = Phases[To];
    if (auto* Light = Sun.Get())
    {
        const float Azimuth = A.RayAzimuth + FMath::FindDeltaAngleDegrees(A.RayAzimuth, B.RayAzimuth) * Mix;
        Light->GetOwner()->SetActorRotation(FRotator(-FMath::Lerp(A.Elevation, B.Elevation, Mix), Azimuth, 0.f));
        Light->SetTemperature(FMath::Lerp(A.Temperature, B.Temperature, Mix));
        Light->SetIntensity(ExposureBlend(A.Lux, B.Lux, Mix));
        Light->SetIndirectLightingIntensity(FMath::Lerp(A.SunBounce, B.SunBounce, Mix));
        Light->SetLightSourceAngle(FMath::Lerp(A.DiscAngle, B.DiscAngle, Mix));
    }
    if (auto* Light = Sky.Get())
    {
        const FLinearColor CoastalSky(.81f, .86f, 1.f);
        const FLinearColor Start = From == 1 ? CoastalSky : FLinearColor::White;
        const FLinearColor End = To == 1 ? CoastalSky : FLinearColor::White;
        Light->SetLightColor(FMath::Lerp(Start, End, Mix));
        Light->SetIntensity(FMath::Lerp(A.SkyGain, B.SkyGain, Mix));
    }
    if (auto* Layer = Fog.Get()) Layer->SetFogDensity(FMath::Lerp(A.Haze, B.Haze, Mix));
    const float Street = FMath::Lerp(A.StreetPower, B.StreetPower, Mix);
    const float Lobby = FMath::Lerp(A.LobbyPower, B.LobbyPower, Mix);
    for (const FPractical& Fixture : Practicals)
        if (auto* Light = Fixture.Light.Get())
        {
            const float Power = Fixture.bLobby ? Lobby : Street;
            Light->SetIntensity(Fixture.Lumens * Power);
            Light->SetVisibility(Power > .001f);
        }
    ApplyPalmGrade(World, From, To, Mix);
    FPalmGroundFinish::Apply(World, From, To, Mix);
}

void FPalmSceneLighting::Select(UWorld* World, int32 Phase)
{
    if (!World || !PalmMap::Of(World).bLightRig) return;
    Requested = FMath::Clamp(Phase, 0, 2);
    if (!bInitialized || World->IsPaused())
    {
        if (!bInitialized) Initialize(World);
        From = To = Requested;
        Apply(World, 1.f);
    }
    else if (From == To)
    {
        To = Requested;
        Elapsed = 0.f;
    }
}

void FPalmSceneLighting::Tick(UWorld* World, float DeltaSeconds)
{
    if (!bInitialized || From == To) return;
    Elapsed += DeltaSeconds;
    const float T = FMath::Clamp(Elapsed / TransitionSeconds, 0.f, 1.f);
    Apply(World, FMath::SmoothStep(0.f, 1.f, T));
    if (T >= 1.f)
    {
        From = To;
        To = Requested;
        Elapsed = 0.f;
    }
}
