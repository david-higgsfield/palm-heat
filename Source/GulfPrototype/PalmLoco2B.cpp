#include "PalmLoco2B.h"
#include "PalmMotion.h"
#include "TwoBoneIK.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Animation/AnimNodeBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogPalmLoco2B, Log, All);

namespace
{
#if !__has_include("PalmLoco2A.h")

TAutoConsoleVariable<int32> CVarPalmLoco2Alone(TEXT("palm.Loco2"), 0,
    TEXT("Walking, running and the transitions, second round; a sum of bits: 1 = the straight-line half (not in this build), ")
    TEXT("2 = the turns (turn-rate limit by gait and the lean into the turn; Config/DefaultPalmLoco2Turns.ini). 0 = today's game. ")
    TEXT("Start switch -PalmLoco2=<n>."));
FDelayedAutoRegisterHelper GPalmLoco2AloneStart(EDelayedRegisterRunPhase::EndOfEngineInit, []
{
    int32 Value = 0;
    if (FParse::Value(FCommandLine::Get(), TEXT("-PalmLoco2="), Value)) CVarPalmLoco2Alone->Set(Value, ECVF_SetByCommandline);
    UE_LOG(LogPalmLoco2B, Display, TEXT("PALM_LOCO2B switch registered by the turns half alone: palm.Loco2=%d"), CVarPalmLoco2Alone.GetValueOnGameThread());
});
#endif

struct FLoco2BTrace
{
    uint64 SteerFrame = 0;
    TWeakObjectPtr<const ACharacter> Who;
    FVector Dir = FVector::ZeroVector;
    float Off = 0.f, Step = 0.f, Limit = 0.f;
    float Lean = 0.f, YawRate = 0.f;
    bool bSaid = false;
} GTrace;

float TurnRateAt(float Speed, const UPalmLoco2TurnSettings& Set)
{
    const FPalmMotionPlan& Plan = UPalmMotionLibrary::ActivePlan();
    if (Speed <= Plan.WalkSpeed || Plan.JogSpeed <= Plan.WalkSpeed) return Set.RateWalk;
    if (Speed <= Plan.JogSpeed) return FMath::Lerp(Set.RateWalk, Set.RateJog, (Speed - Plan.WalkSpeed) / (Plan.JogSpeed - Plan.WalkSpeed));
    if (Plan.SprintSpeed <= Plan.JogSpeed) return Set.RateJog;
    return FMath::Lerp(Set.RateJog, Set.RateSprint, FMath::Clamp((Speed - Plan.JogSpeed) / (Plan.SprintSpeed - Plan.JogSpeed), 0.f, 1.f));
}
}

bool FPalmLoco2B::On()
{
    static IConsoleVariable* Switch = nullptr;
    if (!Switch) Switch = IConsoleManager::Get().FindConsoleVariable(TEXT("palm.Loco2"));
    return Switch && (Switch->GetInt() & 2) != 0;
}

void FPalmLoco2B::Steer(ACharacter& Hero)
{
    if (!On()) return;
    const UPalmLoco2TurnSettings* Set = GetDefault<UPalmLoco2TurnSettings>();
    if (!GTrace.bSaid)
    {
        GTrace.bSaid = true;
        UE_LOG(LogPalmLoco2B, Display, TEXT("PALM_LOCO2B in force: arc=%d rates walk %.0f jog %.0f sprint %.0f deg/s from %.0f cm/s; lean=%d gain %.2f most %.1f deg in %.2f s spine %.2f head %.2f; onspot=%d back=%d sidestart=%d"),
            Set->Arc, Set->RateWalk, Set->RateJog, Set->RateSprint, Set->ArcFromSpeed, Set->Lean, Set->LeanGain, Set->LeanMost, Set->LeanSeconds,
            Set->LeanSpine, Set->LeanHead, Set->OnSpot, Set->Back, Set->SideStart);
    }
    if (Set->Arc <= 0) return;
    UCharacterMovementComponent* Move = Hero.GetCharacterMovement();
    const UWorld* World = Hero.GetWorld();
    if (!Move || !World || !Hero.IsPlayerControlled() || !Move->IsMovingOnGround() || Hero.bIsCrouched || Hero.bUseControllerRotationYaw) return;
    const FVector Asked = Hero.GetPendingMovementInputVector();
    const FVector Wanted = FVector(Asked.X, Asked.Y, 0.).GetSafeNormal();
    if (Wanted.IsNearlyZero()) return;
    const USkeletalMeshComponent* Mesh = Hero.GetMesh();
    const UPalmMotionAnimInstance* Instance = Mesh ? Cast<UPalmMotionAnimInstance>(Mesh->GetAnimInstance()) : nullptr;
    if (Instance && !Instance->LeadRole.IsNone()) return;
    const float Speed = float(Move->Velocity.Size2D());
    const float Dt = World->GetDeltaSeconds();
    if (Speed < Set->ArcFromSpeed || Dt <= UE_SMALL_NUMBER) return;

    const bool bGoesOn = GTrace.Who.Get() == &Hero && GTrace.SteerFrame + 1 == GFrameCounter && !GTrace.Dir.IsNearlyZero();
    const FVector Course = bGoesOn ? GTrace.Dir : FVector(Move->Velocity.X, Move->Velocity.Y, 0.).GetSafeNormal();
    const float Off = FMath::RadiansToDegrees(float(FMath::Atan2(Course.X * Wanted.Y - Course.Y * Wanted.X, FVector::DotProduct(Course, Wanted))));
    const float Limit = FMath::Max(TurnRateAt(Speed, *Set), 1.f);
    const float Step = FMath::Clamp(Off, -Limit * Dt, Limit * Dt);
    GTrace.Who = &Hero;
    GTrace.SteerFrame = GFrameCounter;
    GTrace.Off = Off;
    GTrace.Step = Step;
    GTrace.Limit = Limit;
    if (FMath::Abs(Off) < .01f)
    {
        GTrace.Dir = Course;
        return;
    }
    const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(Step));
    const FVector Next = Turn.RotateVector(Course).GetSafeNormal2D();
    GTrace.Dir = Next;
    const float Scale = FMath::Min(float(FVector(Asked.X, Asked.Y, 0.).Size()), 1.f);
    Hero.ConsumeMovementInputVector();
    Hero.AddMovementInput(Next, Scale);
    const FVector Flat = Turn.RotateVector(FVector(Move->Velocity.X, Move->Velocity.Y, 0.));
    Move->Velocity = FVector(Flat.X, Flat.Y, Move->Velocity.Z);
}

FString UPalmLoco2BLibrary::State()
{
    const UPalmLoco2TurnSettings* Set = GetDefault<UPalmLoco2TurnSettings>();
    const bool bSteered = GTrace.SteerFrame + 1 >= GFrameCounter;
    return FString::Printf(TEXT("on=%d arc=%d lean=%d steered=%d off=%.2f step=%.3f limit=%.1f lean_deg=%.3f yaw_rate=%.1f"),
        FPalmLoco2B::On() ? 1 : 0, Set->Arc, Set->Lean, bSteered ? 1 : 0, bSteered ? GTrace.Off : 0.f, bSteered ? GTrace.Step : 0.f,
        bSteered ? GTrace.Limit : 0.f, GTrace.Lean, GTrace.YawRate);
}

void FPalmLoco2BLean::PreUpdate(const ACharacter* Owner, float Dt, bool bLoop, FVector (&Ankles)[2])
{

    if (!Shift.IsZero())
    {
        Ankles[0] += Shift;
        Ankles[1] += Shift;
    }
    Stamp = GFrameCounter;
    const bool bWanted = Owner && FPalmLoco2B::On() && GetDefault<UPalmLoco2TurnSettings>()->Lean > 0;
    if (!bWanted && Degrees == 0.f)
    {
        bHasYaw = false;
        return;
    }
    const UPalmLoco2TurnSettings* Set = GetDefault<UPalmLoco2TurnSettings>();
    Spine = Set->LeanSpine;
    Head = Set->LeanHead;
    if (!Owner || Dt <= UE_SMALL_NUMBER) return;
    const float Yaw = float(Owner->GetActorRotation().Yaw);
    const float Rate = bHasYaw ? FMath::Clamp(FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / Dt, -360.f, 360.f) : 0.f;
    LastYaw = Yaw;
    bHasYaw = true;
    float Target = 0.f;
    const UCharacterMovementComponent* Move = Owner->GetCharacterMovement();
    const float Speed = float(Owner->GetVelocity().Size2D());
    if (bWanted && bLoop && Move && Move->IsMovingOnGround() && !Owner->bIsCrouched && !Owner->bUseControllerRotationYaw && Speed > 50.f)
    {
        const float Balance = FMath::RadiansToDegrees(FMath::Atan(Speed * FMath::DegreesToRadians(Rate) / 981.f));
        Target = FMath::Clamp(Set->LeanGain * Balance, -Set->LeanMost, Set->LeanMost);
    }
    Degrees += (Target - Degrees) * (1.f - FMath::Exp(-Dt / FMath::Max(Set->LeanSeconds, .01f)));
    if (Target == 0.f && FMath::Abs(Degrees) < .02f) Degrees = 0.f;
    GTrace.Lean = Degrees;
    GTrace.YawRate = Rate;
}

void FPalmLoco2BLean::FindBones(const FBoneContainer& Bones)
{
    auto Find = [&Bones](const TCHAR* Name) -> int32
    {
        const int32 InMesh = Bones.GetPoseBoneIndexForBoneName(FName(Name));
        if (InMesh == INDEX_NONE) return INDEX_NONE;
        const FCompactPoseBoneIndex Index = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(InMesh));
        return Index.IsValid() ? Index.GetInt() : INDEX_NONE;
    };
    auto ParentOf = [&Bones](int32 Bone) -> int32
    {
        if (Bone == INDEX_NONE) return INDEX_NONE;
        const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Bone));
        return Parent.IsValid() ? Parent.GetInt() : INDEX_NONE;
    };
    Pelvis = Find(TEXT("pelvis"));
    HeadBone = Find(TEXT("head"));
    SpineBones[0] = Find(TEXT("spine_01"));
    SpineBones[1] = Find(TEXT("spine_02"));
    SpineBones[2] = Find(TEXT("spine_03"));
    const TCHAR* Feet[2] = {TEXT("foot_l"), TEXT("foot_r")};
    for (int32 I = 0; I < 2; ++I)
    {
        Foot[I] = Find(Feet[I]);
        Calf[I] = ParentOf(Foot[I]);
        Thigh[I] = ParentOf(Calf[I]);
        ThighFront[I] = FVector::ZeroVector;
        if (Thigh[I] == INDEX_NONE || ParentOf(Thigh[I]) == INDEX_NONE)
        {
            Foot[I] = Calf[I] = Thigh[I] = INDEX_NONE;
            continue;
        }

        FQuat Rotation = Bones.GetRefPoseTransform(FCompactPoseBoneIndex(Thigh[I])).GetRotation();
        for (FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Thigh[I])); Parent.IsValid(); Parent = Bones.GetParentBoneIndex(Parent))
            Rotation = Bones.GetRefPoseTransform(Parent).GetRotation() * Rotation;
        ThighFront[I] = Rotation.UnrotateVector(FVector::YAxisVector);
    }
    Serial = Bones.GetSerialNumber();
    bBones = true;
}

void FPalmLoco2BLean::Evaluate(FPoseContext& Output)
{
    if (Degrees == 0.f && Shift.IsZero()) return;
    Shift = FVector::ZeroVector;
    const float Lean = Degrees;
    if (FMath::Abs(Lean) < .02f || Stamp != GFrameCounter) return;
    const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
    if (!bBones || Serial != Bones.GetSerialNumber()) FindBones(Bones);
    if (Pelvis == INDEX_NONE || Pelvis >= Output.Pose.GetNumBones()) return;

    FCSPose<FCompactPose> CS;
    CS.InitPose(Output.Pose);
    const FCompactPoseBoneIndex PelvisIndex(Pelvis);
    const FTransform PelvisWas = CS.GetComponentSpaceTransform(PelvisIndex);
    const FCompactPoseBoneIndex Below = Bones.GetParentBoneIndex(PelvisIndex);
    const FTransform Under = Below.IsValid() ? CS.GetComponentSpaceTransform(Below) : FTransform::Identity;

    const FQuat Roll(FVector::YAxisVector, -FMath::DegreesToRadians(Lean));
    const FVector Pivot(PelvisWas.GetLocation().X, PelvisWas.GetLocation().Y, 0.);
    const FTransform Tilt(Roll, Pivot - Roll.RotateVector(Pivot));
    struct FLeg { bool bValid = false; FTransform Upper, Knee, Ankle, Hip; } Legs[2];
    for (int32 I = 0; I < 2; ++I)
    {
        if (Thigh[I] == INDEX_NONE) continue;
        Legs[I].bValid = true;
        Legs[I].Upper = CS.GetComponentSpaceTransform(FCompactPoseBoneIndex(Thigh[I]));
        Legs[I].Knee = CS.GetComponentSpaceTransform(FCompactPoseBoneIndex(Calf[I]));
        Legs[I].Ankle = CS.GetComponentSpaceTransform(FCompactPoseBoneIndex(Foot[I]));
        Legs[I].Hip = CS.GetComponentSpaceTransform(Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Thigh[I])));
    }

    auto ParentRotation = [&](int32 Bone)
    {
        const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Bone));
        return Parent.IsValid() ? CS.GetComponentSpaceTransform(Parent).GetRotation() : FQuat::Identity;
    };
    FQuat SpineParent[3] = {FQuat::Identity, FQuat::Identity, FQuat::Identity}, HeadParent = FQuat::Identity;
    for (int32 I = 0; I < 3; ++I)
        if (SpineBones[I] != INDEX_NONE) SpineParent[I] = ParentRotation(SpineBones[I]);
    if (HeadBone != INDEX_NONE) HeadParent = ParentRotation(HeadBone);

    const FTransform PelvisNow = PelvisWas * Tilt;
    Output.Pose[PelvisIndex] = PelvisNow.GetRelativeTransform(Under);
    Shift = PelvisNow.GetLocation() - PelvisWas.GetLocation();

    for (int32 I = 0; I < 2; ++I)
    {
        if (!Legs[I].bValid) continue;
        FTransform Upper = Legs[I].Upper * Tilt, Knee = Legs[I].Knee * Tilt, Ankle = Legs[I].Ankle * Tilt;
        const FTransform Hip = Legs[I].Hip * Tilt;
        const FVector HipJoint = Upper.GetLocation(), Was = Ankle.GetLocation();
        const FVector Line = (Was - HipJoint).GetSafeNormal();
        FVector Bend = Knee.GetLocation() - (HipJoint + Was) * .5;
        Bend -= Line * FVector::DotProduct(Bend, Line);
        FVector Front = Upper.GetRotation().RotateVector(ThighFront[I]);
        Front = (Front - Line * FVector::DotProduct(Front, Line)).GetSafeNormal();
        const double Size = Bend.Size();
        double Trust = FMath::SmoothStep(1.5, 5., Size);
        if (Size < 5. && FVector::DotProduct(Bend, Front) < 0.) Trust = 0.;
        FVector Direction = (Bend.GetSafeNormal() * Trust + Front * (1. - Trust)).GetSafeNormal();
        if (Direction.IsNearlyZero()) Direction = Front.IsNearlyZero() ? FVector::YAxisVector : Front;
        AnimationCore::SolveTwoBoneIK(Upper, Knee, Ankle, HipJoint + Direction * 1000., Legs[I].Ankle.GetLocation(), false, 1., 1.);
        Ankle.SetRotation(Legs[I].Ankle.GetRotation());
        Output.Pose[FCompactPoseBoneIndex(Thigh[I])] = Upper.GetRelativeTransform(Hip);
        Output.Pose[FCompactPoseBoneIndex(Calf[I])] = Knee.GetRelativeTransform(Upper);
        Output.Pose[FCompactPoseBoneIndex(Foot[I])] = Ankle.GetRelativeTransform(Knee);
    }

    if (FMath::Abs(Spine) > .001f)
    {
        const FQuat More(FVector::YAxisVector, -FMath::DegreesToRadians(Lean * Spine / 3.f));
        for (int32 I = 0; I < 3; ++I)
        {
            if (SpineBones[I] == INDEX_NONE) continue;
            FTransform& Local = Output.Pose[FCompactPoseBoneIndex(SpineBones[I])];
            Local.SetRotation((SpineParent[I].Inverse() * More * SpineParent[I] * Local.GetRotation()).GetNormalized());
        }
    }
    if (HeadBone != INDEX_NONE && FMath::Abs(Head) > .001f)
    {
        const FQuat Level(FVector::YAxisVector, FMath::DegreesToRadians(Lean * (1.f + Spine) * Head));
        FTransform& Local = Output.Pose[FCompactPoseBoneIndex(HeadBone)];
        Local.SetRotation((HeadParent.Inverse() * Level * HeadParent * Local.GetRotation()).GetNormalized());
    }
}
