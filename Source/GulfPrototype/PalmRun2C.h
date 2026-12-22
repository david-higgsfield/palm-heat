#pragma once
#include "CoreMinimal.h"

struct FPoseContext;
class UAnimSequenceBase;

struct FPalmRun2C
{

    static bool Pose(FPoseContext& Output, const UAnimSequenceBase* Sequence, float ClipTime, bool bPlayer);
};
