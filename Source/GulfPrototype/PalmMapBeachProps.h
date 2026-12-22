#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/TimerHandle.h"
#include "PalmMapBeachProps.generated.h"

class AActor;
class AStaticMeshActor;
class UBoxComponent;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UWorld;
struct FHitResult;

struct FPalmBeachPropRow
{
    FName Mesh;
    FName Label;
    int32 Class = 0;
    float Kg = 0.f;
    int32 Level = 1;
    bool bRides = false;
    bool bCanopy = false;

    int32 Start = 0;

};

struct FPalmBeachPropStanding
{
    TWeakObjectPtr<UStaticMeshComponent> Part;
    FVector Foot = FVector::ZeroVector;
    int32 Class = 0;
    float Kg = 0.f;
    FName Label;
};

UCLASS()
class GULFPROTOTYPE_API UPalmBeachPropsKeeper : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString Status(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString Loose(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Map", meta = (WorldContext = "WorldContext"))
    static FString Kinds(const UObject* WorldContext);

private:
    friend struct FPalmBeachProps;
    struct FOut
    {
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
        TArray<uint8> CollisionWas;
        FTransform Home;
        FName Label;
        double At = 0.;
    };
    struct FPiece
    {
        TWeakObjectPtr<UStaticMeshComponent> Part;
        int32 Row = 0;
    };
    const FPalmBeachPropRow* RowOf(const UStaticMesh* Mesh) const;
    void Begin();
    void FindPieces();
    void LookEarly();
    UStaticMeshComponent* CarrierOf(const UStaticMeshComponent* Part) const;
    void OnTop(const UStaticMeshComponent* Carrier, TArray<UStaticMeshComponent*>& Riders, TArray<UStaticMeshComponent*>& Standing, int32 Depth) const;
    AStaticMeshActor* Loosen(UStaticMeshComponent* Part, const FPalmBeachPropRow& Row, bool bTakeWhatStandsOnIt, TArray<AStaticMeshActor*>* Others);
    void Hide(UStaticMeshComponent* Part, FOut& Out);
    void Sweep();
    int32 GiveWay(const FHitResult& Hit, const FVector& Velocity, float ClosingSpeedCm, AActor* Vehicle);

    TMap<FName, int32> ByMesh;
    TArray<FPiece> Pieces;
    int32 PiecesLevels = -1, PiecesActors = -1;
    TMap<TWeakObjectPtr<AStaticMeshActor>, FOut> OutOfPlace;
    bool bBegun = false;
    FTimerHandle EarlyTimer;
    int32 EarlyLooks = 0, CalmLooks = 0;
    int32 Given = 0, Stayed = 0, Back = 0, Blasted = 0, RidersTaken = 0, OnTopTaken = 0, Canopies = 0;
    double LookMs = 0.;

    float LastGiveKg = 0.f;
    uint64 LastGiveFrame = 0;
    TWeakObjectPtr<const AActor> LastGiveBy;
    int32 LyingKnocked = 0, LyingPassed = 0, PacedByWeight = 0, InsideGiven = 0;
    bool bInside = false;
};

struct FPalmBeachProps
{

    static bool Record(const UWorld* World);

    static bool On(const UWorld* World);

    static int32 GiveWay(const FHitResult& Hit, const FVector& Velocity, float ClosingSpeedCm, AActor* Vehicle);

    static void StandingNear(UWorld* World, const FVector& Where, double ReachCm, TArray<FPalmBeachPropStanding>& Out, TArray<UPrimitiveComponent*>& NoShield);

    static AStaticMeshActor* Loosen(UWorld* World, const FPalmBeachPropStanding& Piece);

    static bool Owns(const AStaticMeshActor* Body);
    static bool HomeOf(const AStaticMeshActor* Body, FTransform& Home, FBoxSphereBounds& Local);
    static void PutBack(AStaticMeshActor* Body, double AfterSeconds);

    static bool Sunk(const AStaticMeshActor* Body);

    static FVector ClearLying(AActor* Vehicle, UBoxComponent* Hull, const FVector& From, const FVector& Step, const FQuat& Turn, const FVector& Velocity, float CarKg);

    static FVector PaceByWeight(const AActor* Vehicle, const FVector& N, float ClosingSpeedCm, const FVector& YieldImpulse, float CarKg);

    static bool GiveWayInside(const FHitResult& Hit, const FVector& Velocity, AActor* Vehicle, float CarKg, FVector& Lost);

    static float DentShare(const AActor* Vehicle, float CarKg, float FlatShare);
};
