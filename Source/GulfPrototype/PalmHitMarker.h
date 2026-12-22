#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/HitResult.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmHitMarker.generated.h"

class AActor;
class AController;
class AHUD;
class IConsoleVariable;
class UCanvas;
class UDamageType;
class UPrimitiveComponent;
class UTexture2D;

UENUM()
enum class EPalmHitMarkerKind : uint8 { None, Car, Hit, Down };

UCLASS(Config=PalmHitMarker)
class UPalmHitMarkerSettings : public UObject
{
    GENERATED_BODY()
public:

    UPROPERTY(Config) int32 MarkerDefault = 0;
    UPROPERTY(Config) bool bCars = true;
    UPROPERTY(Config) bool bDown = true;
    UPROPERTY(Config) bool bBlasts = true;

    UPROPERTY(Config) float HoldHit = 0.30f;
    UPROPERTY(Config) float HoldDown = 0.50f;
    UPROPERTY(Config) float Fade = 0.15f;
    UPROPERTY(Config) float PopSeconds = 0.10f;

    UPROPERTY(Config) int32 FramesHit = 3;
    UPROPERTY(Config) int32 FramesDown = 5;

    UPROPERTY(Config) float Length = 16.f;
    UPROPERTY(Config) float Thickness = 4.f;
    UPROPERTY(Config) float Radius = 17.f;
    UPROPERTY(Config) float BlastRadius = 38.f;

    UPROPERTY(Config) float BlastDelay = 0.f;
    UPROPERTY(Config) float Rim = 2.5f;
    UPROPERTY(Config) float Pop = 1.35f;
    UPROPERTY(Config) float DownScale = 1.5f;

    UPROPERTY(Config) FColor HitColor = FColor(255, 106, 85, 255);
    UPROPERTY(Config) FColor DownColor = FColor(255, 45, 40, 255);
    UPROPERTY(Config) FColor CarColor = FColor(253, 245, 219, 255);
    UPROPERTY(Config) FColor RimColor = FColor(10, 14, 18, 235);

    UPROPERTY(Config) int32 Place = 1;
    UPROPERTY(Config) float BoxX = 0.50f;
    UPROPERTY(Config) float BoxY = 0.45f;

    UPROPERTY(Config) float ClearBody = 3.f;
    UPROPERTY(Config) float BodyHalf = 32.f;
    UPROPERTY(Config) float BodyHalfBlast = 38.f;

    UPROPERTY(Config) float BodyTight = 27.f;
    UPROPERTY(Config) float BodyNear = 300.f;

    UPROPERTY(Config) float BodyMaxMove = 160.f;

    UPROPERTY(Config) int32 DownShape = 1;
    UPROPERTY(Config) int32 DownShapeBlast = 1;
    UPROPERTY(Config) float DownInner = 0.f;

    UPROPERTY(Config) bool bDuskFill = false;
    UPROPERTY(Config) FColor HitColorDusk = FColor(255, 214, 200, 255);
};

UCLASS()
class GULFPROTOTYPE_API UPalmHitMarker : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;
    static bool Enabled();

    void Raise(EPalmHitMarkerKind NewKind, bool bBlast, const AActor* Victim, const FVector* Where = nullptr);

    UFUNCTION(BlueprintPure, Category="Palm Heat|Hit marker") FString GetStateLine() const;

    UFUNCTION(BlueprintPure, Category="Palm Heat|Hit marker", meta=(WorldContext="WorldContext")) static FString StateLine(const UObject* WorldContext);
private:
    UFUNCTION() void OnPoint(AActor* DamagedActor, float Damage, AController* InstigatedBy, FVector HitLocation,
        UPrimitiveComponent* FHitComponent, FName BoneName, FVector ShotFromDirection, const UDamageType* DamageType, AActor* DamageCauser);
    UFUNCTION() void OnRadial(AActor* DamagedActor, float Damage, const UDamageType* DamageType, FVector Origin,
        const FHitResult& HitInfo, AController* InstigatedBy, AActor* DamageCauser);
    void Bind();
    void Unbind(bool bActors);
    void OnVariable(IConsoleVariable* Variable);
    void Watch(AActor* Actor);
    bool ByPlayer(const AController* InstigatedBy, const AActor* Causer) const;
    void Hurt(AActor* Victim, bool bBlast, const FVector& Where);
    void Settle();
    void AfterActors(UWorld* World, ELevelTick TickType, float DeltaSeconds);
    void Draw(AHUD* HUD, UCanvas* DebugCanvas);
    UPROPERTY() TObjectPtr<UTexture2D> White;
    TArray<TWeakObjectPtr<AActor>> Pending;
    FDelegateHandle SpawnHandle, DrawHandle, TickHandle, VariableHandle;
    EPalmHitMarkerKind Kind = EPalmHitMarkerKind::None;
    bool bBound = false, bBlastShown = false, bPendingBlast = false, bToldWatch = false;
    double Age = 0., BoundAt = 0., Wait = 0.;
    FVector MarkAt = FVector::ZeroVector, PendingAt = FVector::ZeroVector;
    bool bAtWorld = false, bPendingWorld = false;
    int32 Side = 0, Moved = 0, LastX = 0, LastY = 0;
    float LastHalf = 0.f, LastEye = 0.f;
    int32 Frames = 0, Raised = 0, Drawn = 0, People = 0, Cars = 0, Hits = 0, Downs = 0, CarHits = 0;
};
