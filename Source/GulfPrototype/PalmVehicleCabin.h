#pragma once

#include "CoreMinimal.h"

struct FPalmSeatRow
{
    const TCHAR* Model;
    FVector Pelvis, LeftHand, RightHand, LeftFoot, RightFoot;
    float TrunkLean = 0.f;
    float StandX = 0.f;
    bool bHasStand = false;
};

struct FPalmCabinRow
{
    const TCHAR* Body;
    float FloorZ;
    float SillRise;
    float SillIn[2];
    float SillOut[2];
    float FloorEnd[2];
    bool bLegPath;
};

struct FPalmPackRow
{
    const TCHAR* Id;
    const TCHAR* Body;
    const TCHAR* MeshPrefix;
    FVector Dimensions;
    float TyreRadius;
    FVector WheelFL, WheelFR, WheelRL, WheelRR;
    FVector LeftHinge, RightHinge;
    const TCHAR* Paint;
    TArray<const TCHAR*> Extras;
    float FrontGlassX, RearGlassX;
};

namespace PalmVehicleCabin
{

bool UseOldCars();

const TCHAR* SwitchSource();

const FPalmPackRow* FindPackRow(const FString& Id);

const FPalmSeatRow* FindPackSeat(const FString& Id);

const FPalmCabinRow& ReferenceCabin();

const FPalmCabinRow& FindCabin(const FString& BodyKey);

int32 NumCabinRows();
int32 NumPackRows();
}
