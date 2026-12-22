#pragma once

#include "CoreMinimal.h"
#include "PalmHotelNew.h"
#include "PalmHotelLobby.generated.h"

class APalmVehicle;
class UBoxComponent;

UCLASS()
class UPalmHotelLobby : public UPalmHotelNew
{
    GENERATED_BODY()
public:
    static bool Asked();
    static UPalmHotelLobby* In(const UObject* WorldContext);

    static bool Around(const FVector& P);

    static bool Holds(const APalmVehicle& V);
    void Ghost(const FVector2D& From, const FVector2D& To, double Kmh, double Second);

    bool Reaches(const FVector& Where, float Radius) const;
    FString Blast(const FVector& Where, float Radius);
    static void Grenade(const UObject* WorldContext, const FVector& At);
    static void LetCarsPass(UWorld& World);
    static bool MayStand(const APawn& His);
    static uint8 Lets(const APalmVehicle& Car);
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPalmHotelLobby, STATGROUP_Tickables); }
    virtual void Deinitialize() override;
    virtual void Clear() override;

protected:
    virtual void Design() override;
    virtual FString SlotPath(int32 Slot) const override;
    virtual bool OpenToCars() const override { return true; }
    virtual FName HolderTag() const override { return TEXT("PalmHotelLobby"); }
    virtual void LoseCorners() override;

private:
    struct FRammer
    {
        TWeakObjectPtr<APalmVehicle> Car;
        TWeakObjectPtr<UBoxComponent> Stand;
        FVector Half = FVector::ZeroVector, At = FVector::ZeroVector, V = FVector::ZeroVector;
        FQuat Q = FQuat::Identity;
        bool bSeen = false, bGhost = false;
        FVector GhostTo = FVector::ZeroVector;
        double LastTouch = -10., LastBig = -10., LastDust = -10.;
        int32 Walls = 0;
        bool bLeft = false;
        double Paid = 0.; int32 PaidAt = 0;
    };
    void Place();
    int32 HideThings();
    void Turn(int32 Piece, int32 Part, const FTransform& By);
    void Furnish();
    void Unjoin(int32 Piece, TArray<int32>& Out);
    void Ram(FRammer& R, float Dt, double Now);
    void LoseBay(const FVector& Mid, const FVector& Way);
    void Harden();
    void SlideOff(UWorld& World);
    bool bHard = false;
    TMap<const APalmVehicle*, FVector> Stood;

    TArray<FRammer> Rammers;
    TSet<TWeakObjectPtr<AActor>> Hidden;
    double Floor = 78., SettleAt = 0., LastWeigh = 0., LastSteam = -10.;
    bool bPending = false, bGrass = false, bLose = false, bLost = false;
    double OutX = 1280., LoseAt = 1.e9;
    FVector LastHit = FVector::ZeroVector;
    int32 Torn = 0, Cuts = 0, Tries = 0;
};
