#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmMapBeachCarLamps.generated.h"

class APalmVehicle;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class USpotLightComponent;
class UStaticMeshComponent;

class ACharacter;
class ULevel;
class UPrimitiveComponent;

UCLASS()
class GULFPROTOTYPE_API UPalmCarLamps : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override { return bOn; }
    virtual TStatId GetStatId() const override;

    virtual bool IsTickableWhenPaused() const override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString Status(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString BeamStatus(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString BeamCarriers(const UObject* WorldContext);

private:
    struct FCar
    {
        TWeakObjectPtr<APalmVehicle> Vehicle;
        TWeakObjectPtr<USpotLightComponent> Beam;
        TWeakObjectPtr<UStaticMeshComponent> Card[4];
        TWeakObjectPtr<UMaterialInstanceDynamic> Glow[4];
        TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Lenses;
        TArray<float> LensesWas;
        double MovedAt = -1.e9;
        float BeamGain = 0.f, BeamShown = -1.f;
        float Front = 230.f, Rear = -230.f, Side = 62.f, Height = 62.f;
        bool bMade = false, bLit = false, bWantBeam = false;

        TWeakObjectPtr<USpotLightComponent> Dip;
        float DipGain = 0.f, DipShown = -1.f, DipUnits = 0.f;
        int32 DipMode = 0;
        bool bDipMade = false, bWantDip = false;

    };
    void Make(APalmVehicle& V, FCar& Car);
    void Light(FCar& Car, bool bLit);

    void MakeDip(APalmVehicle& V, FCar& Car);
    void DipNumbers(FCar& Car, int32 Mode);
    void MarkWorld(UWorld& World);
    bool MarkOne(UPrimitiveComponent& Piece);
    int32 MarkPeople(UWorld& World);
    void OnLevelAdded(ULevel* Level, UWorld* World);

    int32 MarkPerson(ACharacter& Who);
    void OnActorSpawned(AActor* Actor);
    FDelegateHandle ActorSpawned;
    int32 PeopleAtSpawn = 0;

    TSet<TWeakObjectPtr<ACharacter>> PeopleKnown;
    TWeakObjectPtr<APalmVehicle> LastHis;
    TArray<FString> WorldSkip;
    FDelegateHandle LevelAdded;
    int32 ModeShown = 0, DipNow = 0, WorldMarked = 0, PeopleMarked = 0;
    bool bPauseWork = false, bWorldDone = false;

    UPROPERTY(Transient) TObjectPtr<UStaticMesh> Plane;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> GlowMaterial;
    TArray<FCar> Cars;
    TSet<TWeakObjectPtr<APalmVehicle>> Known;
    bool bOn = false, bNight = false;
    int32 Ticks = 0, LitNow = 0, BeamsNow = 0, Serial = -1;
    bool bReferenceDay = false;
    float GlowOwn = 1.f;
};
