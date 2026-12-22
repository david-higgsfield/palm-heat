#include "PalmImpactFeedback.h"
#include "PalmMap.h"

#include "PalmMapBeachCar.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"

void UPalmCrashCameraModifier::Impulse(FVector CameraNormal, float Strength)
{
    Pitch = FMath::Clamp((Age < .24f ? Pitch * .35f : 0.f) + Strength * (.22f + .87f * CameraNormal.X), -1.35f, 1.35f);
    Roll = FMath::Clamp((Age < .24f ? Roll * .35f : 0.f) - Strength * CameraNormal.Y, -1.2f, 1.2f);
    Age = 0.f;
    EnableModifier();
}

bool UPalmCrashCameraModifier::ModifyCamera(float Dt, FMinimalViewInfo& POV)
{
    Age += Dt;
    const float T = FMath::Clamp(Age / .24f, 0.f, 1.f);
    const float Pulse = FMath::Sin(2.8f * UE_PI * T) * FMath::Square(1.f - T);
    POV.Rotation.Pitch += Pitch * Pulse;
    POV.Rotation.Roll += Roll * Pulse;
    if (T >= 1.f) DisableModifier(true);
    return false;
}

APalmImpactFragments::APalmImpactFragments()
{
    PrimaryActorTick.bCanEverTick = true;
    Meshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Chips"));
    SetRootComponent(Meshes);
    Meshes->SetMobility(EComponentMobility::Movable);
    Meshes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Meshes->SetGenerateOverlapEvents(false);
    Meshes->SetCanEverAffectNavigation(false);
    Meshes->SetCastShadow(false);
    Meshes->SetVisibleInRayTracing(false);
    Meshes->SetAffectDistanceFieldLighting(false);
}

void APalmImpactFragments::Launch(UStaticMesh* Shape, UMaterialInterface* Surface, EPalmDebrisSurface Kind,
                                  const FVector& Normal, float Speed, int32 Seed)
{
    Meshes->SetStaticMesh(Shape);
    Meshes->SetMaterial(0, Surface);
    const FVector Origin = GetActorLocation();
    const FVector Out = Normal.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);

    FHitResult Floor;
    const FVector Start = Origin + Out * 15.f + FVector(0,0,15.f);
    if (GetWorld()->LineTraceSingleByObjectType(Floor, Start, Start - FVector(0,0,600.f),
        FCollisionObjectQueryParams(ECC_WorldStatic)) && Floor.ImpactNormal.Z > .45f)
        FloorZ = FMath::Min(0.f, float(Floor.ImpactPoint.Z - Origin.Z));

    FRandomStream Random(Seed);
    const float Strength = FMath::Clamp(Speed / 1050.f, .22f, 1.6f);
    const int32 Count = FMath::Clamp(FMath::RoundToInt((Kind == EPalmDebrisSurface::Glass ? 10.f : 5.f) * Strength), 3, 16);
    FVector Proportions(1.f, .75f, 1.f);
    if (Kind == EPalmDebrisSurface::Timber) Proportions = FVector(1.75f,.38f,.60f);
    if (Kind == EPalmDebrisSurface::Glass) Proportions = FVector(1.05f,.95f,.30f);
    for (int32 I = 0; I < Count; ++I)
    {
        FChip& Chip = Chips.AddDefaulted_GetRef();
        Chip.Offset = Random.VRand() * Random.FRandRange(1.f, 7.f) + Out * 10.f;
        Chip.Velocity = Out * Random.FRandRange(30.f, 120.f) + Random.VRand() * Random.FRandRange(55.f, 155.f);
        Chip.Velocity.Z = FMath::Abs(Chip.Velocity.Z) + Random.FRandRange(45.f, 155.f);
        Chip.Velocity *= FMath::Sqrt(Strength);
        Chip.Axis = Random.VRand();
        Chip.Rotation = FQuat(Chip.Axis, Random.FRandRange(-UE_PI, UE_PI));
        Chip.Spin = Random.FRandRange(-12.f, 12.f);
        Chip.Scale = Proportions * Random.FRandRange(.55f, 1.65f);
        Chip.Life = Random.FRandRange(1.15f, 2.15f);
        Transforms.Emplace(Chip.Rotation, Chip.Offset, Chip.Scale);
    }
    Meshes->AddInstances(Transforms, false, false, false);
    SetLifeSpan(2.18f);
}

void APalmImpactFragments::Tick(float Dt)
{
    Super::Tick(Dt);
    Age += Dt;
    const float Gravity = GetWorld()->GetGravityZ();
    for (int32 I = 0; I < Chips.Num(); ++I)
    {
        FChip& Chip = Chips[I];
        if (!Chip.bSettled)
        {
            Chip.Offset += Chip.Velocity * Dt + FVector(0,0,.5f * Gravity * Dt * Dt);
            Chip.Velocity.Z += Gravity * Dt;
            Chip.Rotation = (FQuat(Chip.Axis, Chip.Spin * Dt) * Chip.Rotation).GetNormalized();
            if (Chip.Offset.Z <= FloorZ + .4f && Chip.Velocity.Z < 0.f)
            {
                Chip.Offset.Z = FloorZ + .4f;
                Chip.Velocity = FVector(Chip.Velocity.X * .52f, Chip.Velocity.Y * .52f, -Chip.Velocity.Z * .24f);
                Chip.Spin *= .4f;
                Chip.bSettled = Chip.Velocity.Z < 22.f;
            }
        }
        const float Fade = FMath::Clamp((Chip.Life - Age) / .24f, 0.f, 1.f);
        Transforms[I] = FTransform(Chip.Rotation, Chip.Offset, Chip.Scale * Fade);
    }
    Meshes->BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
}

void UPalmImpactFeedback::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);

    bCsCarOnly = !PalmMap::Of(&InWorld).bImpact && FPalmBeachCar::CrashFeedback(&InWorld) && InWorld.GetNetMode() != NM_DedicatedServer;
    if (!bCsCarOnly)

    if (!PalmMap::Of(&InWorld).bImpact || InWorld.GetNetMode() == NM_DedicatedServer) return;
    Attenuation = NewObject<USoundAttenuation>(this);
    auto& Settings = Attenuation->Attenuation;
    Settings.bSpatialize = true;
    Settings.bAttenuate = true;
    Settings.AttenuationShapeExtents = FVector(170.f,0.f,0.f);
    Settings.FalloffDistance = 3800.f;
    Concurrency = NewObject<USoundConcurrency>(this);
    Concurrency->Concurrency.MaxCount = 12;
    Concurrency->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopFarthestThenOldest;
    const TCHAR* Names[] = { TEXT("car_crash_light"), TEXT("car_crash_light_2"), TEXT("car_crash_heavy"),
        TEXT("car_crash_heavy_2"), TEXT("car_scrape"), TEXT("metal_crunch"), TEXT("metal_crunch_2"),
        TEXT("glass_break"), TEXT("glass_break_2"), TEXT("impact_metal"), TEXT("impact_metal_2"),
        TEXT("impact_wood"), TEXT("impact_wood_2"), TEXT("impact_concrete"), TEXT("impact_concrete_2") };
    for (const TCHAR* Name : Names)
    {
        const FString Path = FString::Printf(TEXT("/Game/PalmHeat/Audio/%s.%s"),Name,Name);
        if (USoundBase* S = LoadObject<USoundBase>(nullptr,*Path)) Sounds.Add(FName(Name),S);
    }
    ChipShape = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PalmHeat/Destruction/SM_ImpactChip.SM_ImpactChip"));
    UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PalmHeat/Destruction/M_ImpactChip.M_ImpactChip"));
    UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PalmHeat/Destruction/M_ImpactGlass.M_ImpactGlass"));
    struct FSurface { FLinearColor Tint; float Roughness, Metallic; };
    const FSurface Palette[] = {
        {FLinearColor(.19,.18,.15), .39f,.78f}, {FLinearColor(.33,.18,.081),.83f,0.f},
        {FLinearColor(.36,.57,.54),.10f,.12f}, {FLinearColor(.32,.28,.22),.90f,0.f},
        {FLinearColor(.065,.069,.064),.58f,.02f} };
    for (const auto& P : Palette)
    {
        auto* Mat = Base ? UMaterialInstanceDynamic::Create(Base,this) : nullptr;
        if (Mat)
        {
            Mat->SetVectorParameterValue(TEXT("Tint"),P.Tint);
            Mat->SetScalarParameterValue(TEXT("Roughness"),P.Roughness);
            Mat->SetScalarParameterValue(TEXT("Metallic"),P.Metallic);
        }
        Surfaces.Add(Mat);
    }
    if (Glass) Surfaces[static_cast<int32>(EPalmDebrisSurface::Glass)] = Glass;
}

void UPalmImpactFeedback::Cue(FName Name, const FVector& Where, float Volume, float Pitch)
{
    if (const auto* Sound = Sounds.Find(Name))
        UGameplayStatics::PlaySoundAtLocation(this, Sound->Get(), Where, Volume, Pitch, 0.f, Attenuation, Concurrency);
}

void UPalmImpactFeedback::Fragments(const FVector& Where, const FVector& Normal, float Speed, EPalmDebrisSurface Surface)
{
    const int32 Index = static_cast<int32>(Surface);
    const auto* Cam = UGameplayStatics::GetPlayerCameraManager(this,0);
    if (!ChipShape || !Surfaces.IsValidIndex(Index) || !Surfaces[Index] || !Cam ||
        FVector::DistSquared(Where,Cam->GetCameraLocation()) > FMath::Square(4200.f)) return;
    Bursts.RemoveAll([](const auto& Item){ return !Item.IsValid(); });
    if (Bursts.Num() >= 10) return;
    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags |= RF_Transient;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (auto* Burst = GetWorld()->SpawnActor<APalmImpactFragments>(Where, FRotator::ZeroRotator, Spawn))
    {
        Burst->Launch(ChipShape, Surfaces[Index], Surface, Normal, Speed, int32(Variation));
        Bursts.Add(Burst);
    }
}

void UPalmImpactFeedback::CarImpact(const FVector& Where, const FVector& Normal, float NormalSpeed,
                                     float SlideSpeed, bool bGlassBroke, AController* Driver)
{
    if (!Attenuation) return;

    TGuardValue<bool> CsFromCar(bCsFromCar, true);
    if (bCsCarOnly)
        UE_LOG(LogTemp, Display, TEXT("PALM_CS feedback normal_kmh=%.1f slide_kmh=%.1f sound=%s crunch=%d scrape=%d glass_burst=%d camera_kick=%.2f sounds_loaded=%d"),
            NormalSpeed * .036f, SlideSpeed * .036f, NormalSpeed > 715.f ? TEXT("car_crash_heavy") : NormalSpeed > 105.f ? TEXT("car_crash_light") : TEXT("none"),
            NormalSpeed > 1000.f ? 1 : 0, SlideSpeed > 260.f && SlideSpeed > NormalSpeed * 1.3f ? 1 : 0, bGlassBroke ? 1 : 0,
            NormalSpeed < 370.f || !Cast<APlayerController>(Driver) ? 0.f : FMath::Clamp((NormalSpeed - 310.f) / 1300.f, 0.f, 1.f), Sounds.Num());

    const bool Alt = (++Variation & 1u) != 0;
    const float Pitch = 1.f + (int32(Variation % 5u) - 2) * .025f;
    if (NormalSpeed > 105.f)
    {
        const bool Heavy = NormalSpeed > 715.f;
        const FName Name = Heavy ? (Alt ? TEXT("car_crash_heavy") : TEXT("car_crash_heavy_2"))
                                 : (Alt ? TEXT("car_crash_light") : TEXT("car_crash_light_2"));
        Cue(Name, Where, FMath::Clamp(NormalSpeed / 930.f, .14f, .90f), Pitch);
        if (NormalSpeed > 1000.f)
            Cue(Alt ? TEXT("metal_crunch") : TEXT("metal_crunch_2"), Where, .36f, Pitch);
    }
    if (SlideSpeed > 260.f && SlideSpeed > NormalSpeed * 1.3f)
        Cue(TEXT("car_scrape"), Where, FMath::Clamp(SlideSpeed / 1450.f, .13f, .53f), Pitch);
    if (bGlassBroke) PropBreak(Where, Normal, FMath::Max(420.f,NormalSpeed), EPalmDebrisSurface::Glass);
    if (NormalSpeed < 370.f) return;
    auto* PC = Cast<APlayerController>(Driver);
    auto* Cam = PC && PC->IsLocalController() ? PC->PlayerCameraManager.Get() : nullptr;
    if (!Cam) return;
    auto* Modifier = Cast<UPalmCrashCameraModifier>(Cam->FindCameraModifierByClass(UPalmCrashCameraModifier::StaticClass()));
    if (!Modifier) Modifier = Cast<UPalmCrashCameraModifier>(Cam->AddNewCameraModifier(UPalmCrashCameraModifier::StaticClass()));
    if (Modifier) Modifier->Impulse(Cam->GetCameraRotation().UnrotateVector(Normal),
        FMath::Clamp((NormalSpeed - 310.f) / 1300.f, .0f, 1.f));
}

void UPalmImpactFeedback::PropBreak(const FVector& Where, const FVector& Normal, float Speed, EPalmDebrisSurface Surface)
{
    if (!Attenuation) return;

    if (bCsCarOnly && !bCsFromCar) return;

    const bool Alt = (++Variation & 1u) != 0;
    FName Name;
    switch (Surface)
    {
        case EPalmDebrisSurface::Metal: Name = Alt ? TEXT("impact_metal") : TEXT("impact_metal_2"); break;
        case EPalmDebrisSurface::Timber: Name = Alt ? TEXT("impact_wood") : TEXT("impact_wood_2"); break;
        case EPalmDebrisSurface::Glass: Name = Alt ? TEXT("glass_break") : TEXT("glass_break_2"); break;
        case EPalmDebrisSurface::Masonry: Name = Alt ? TEXT("impact_concrete") : TEXT("impact_concrete_2"); break;
        case EPalmDebrisSurface::Plastic: Name = Alt ? TEXT("car_crash_light_2") : TEXT("car_crash_light"); break;
    }
    Cue(Name, Where, FMath::Clamp(.25f + Speed / 1400.f,.28f,.82f), Alt ? .96f : 1.035f);
    Fragments(Where, Normal, Speed, Surface);
}
