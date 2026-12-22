#include "PalmClipAuthoring.h"
#include "Algo/Reverse.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"
#include "TwoBoneIK.h"

#if WITH_EDITOR
namespace
{
const TCHAR* const ClipAuthoringRoot = TEXT("/Game/PalmHeat/MotionGS/");

TArray<double> Averaged(const TArray<double>& In, int32 Half, bool bOdd, double StepBefore = 0., double StepAfter = 0.)
{
    const int32 Count = In.Num();
    TArray<double> Out;
    Out.SetNumUninitialized(Count);
    auto At = [&](int32 Index)
    {
        if (Index < 0)
            return !bOdd ? In[0] : StepBefore > 0. ? In[0] + Index * StepBefore : 2. * In[0] - In[FMath::Min(-Index, Count - 1)];
        if (Index >= Count)
            return !bOdd ? In[Count - 1] : StepAfter > 0. ? In[Count - 1] + (Index - Count + 1) * StepAfter
                                                          : 2. * In[Count - 1] - In[FMath::Max(2 * (Count - 1) - Index, 0)];
        return In[Index];
    };
    for (int32 Key = 0; Key < Count; ++Key)
    {
        double Sum = 0.;
        for (int32 Step = -Half; Step <= Half; ++Step) Sum += At(Key + Step);
        Out[Key] = Sum / (2 * Half + 1);
    }
    return Out;
}

void NeverFalling(TArray<double>& Values)
{
    TArray<double> Mean;
    TArray<int32> Size;
    for (const double Value : Values)
    {
        Mean.Add(Value);
        Size.Add(1);
        while (Mean.Num() > 1 && Mean[Mean.Num() - 2] > Mean.Last())
        {
            const int32 B = Mean.Num() - 1, A = B - 1;
            Mean[A] = (Mean[A] * Size[A] + Mean[B] * Size[B]) / (Size[A] + Size[B]);
            Size[A] += Size[B];
            Mean.Pop();
            Size.Pop();
        }
    }
    int32 Key = 0;
    for (int32 Block = 0; Block < Mean.Num(); ++Block)
        for (int32 Item = 0; Item < Size[Block]; ++Item) Values[Key++] = Mean[Block];
}

double PeakAcceleration(const TArray<double>& Curve, int32 Span, double SpanSeconds)
{
    double Peak = 0.;
    for (int32 Key = Span; Key + Span < Curve.Num(); ++Key)
        Peak = FMath::Max(Peak, FMath::Abs(Curve[Key + Span] - 2. * Curve[Key] + Curve[Key - Span]) / (SpanSeconds * SpanSeconds));
    return Peak;
}

double PeakSpeed(const TArray<double>& Curve, int32 Span, double SpanSeconds)
{
    double Peak = 0.;
    for (int32 Key = 0; Key + Span < Curve.Num(); ++Key) Peak = FMath::Max(Peak, FMath::Abs(Curve[Key + Span] - Curve[Key]) / SpanSeconds);
    return Peak;
}
}
#endif

FString UPalmClipAuthoring::RefitRoot(UAnimSequence* Sequence, float StepSeconds, int32 Shape, float MovingSpeed, bool bApply)
{
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetSkeleton() || !Sequence->GetDataModel()) return TEXT("Invalid sequence, data model or skeleton");
    if (!Sequence->GetPackage()->GetName().StartsWith(ClipAuthoringRoot))
        return FString::Printf(TEXT("Refused: only sequences under %s may be changed"), ClipAuthoringRoot);
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const FReferenceSkeleton& Rig = Sequence->GetSkeleton()->GetReferenceSkeleton();
    const FName RootName = Rig.GetBoneName(0);
    static const FName PelvisName(TEXT("pelvis"));
    const int32 PelvisBone = Rig.FindRawBoneIndex(PelvisName);
    if (PelvisBone == INDEX_NONE || Rig.GetRawParentIndex(PelvisBone) != 0) return TEXT("The pelvis must be a child of the root");
    if (!Model->IsValidBoneTrackName(RootName) || !Model->IsValidBoneTrackName(PelvisName)) return TEXT("No root or pelvis track");
    TArray<FTransform> Root, Pelvis;
    Model->GetBoneTrackTransforms(RootName, Root);
    Model->GetBoneTrackTransforms(PelvisName, Pelvis);
    const int32 Keys = Root.Num();
    const double Rate = Model->GetFrameRate().AsDecimal();
    if (Keys < 16 || Keys != Model->GetNumberOfKeys() || Pelvis.Num() != Keys || Rate < 1.) return TEXT("Unexpected number of root or pelvis keys");
    const double Dt = 1. / Rate;

    const FVector Start = Root[0].GetTranslation();
    FVector Travel = Root[Keys - 1].GetTranslation() - Start;
    Travel.Z = 0.;
    const double Distance = Travel.Size();
    if (Distance < 1.) return TEXT("The root does not travel");
    const FVector Heading = Travel / Distance;

    TArray<double> Along, Body;
    Along.SetNumUninitialized(Keys);
    Body.SetNumUninitialized(Keys);
    double Side = 0., Yaw = 0.;
    for (int32 Key = 0; Key < Keys; ++Key)
    {
        const FVector Offset = Root[Key].GetTranslation() - Start;
        Along[Key] = FVector::DotProduct(Offset, Heading);
        Side = FMath::Max(Side, FVector(Offset.X - Heading.X * Along[Key], Offset.Y - Heading.Y * Along[Key], 0.).Size());
        Yaw = FMath::Max(Yaw, double(FMath::RadiansToDegrees(Root[Key].GetRotation().AngularDistance(Root[0].GetRotation()))));
        Body[Key] = FVector::DotProduct((Pelvis[Key] * Root[Key]).GetTranslation() - Start, Heading);
    }
    if (Yaw > 3. || Side > 10.) return FString::Printf(TEXT("Refused: not a straight clip (yaw_deg=%.2f side_cm=%.2f)"), Yaw, Side);

    const int32 Half = FMath::Clamp(FMath::RoundToInt32(.5 * double(StepSeconds) * Rate), 1, Keys / 3);

    const double LoopStep = FMath::Max(0., double(MovingSpeed)) * Dt;
    const TArray<double> Smooth = Averaged(Body, Half, true, Shape < 0 ? LoopStep : 0., Shape > 0 ? LoopStep : 0.);
    TArray<double> Speed;
    Speed.SetNumUninitialized(Keys - 1);
    for (int32 Key = 0; Key + 1 < Keys; ++Key) Speed[Key] = FMath::Max(0., (Smooth[Key + 1] - Smooth[Key]) * Rate);
    if (Shape > 0) NeverFalling(Speed);
    else if (Shape < 0)
    {
        Algo::Reverse(Speed);
        NeverFalling(Speed);
        Algo::Reverse(Speed);
    }
    const int32 Round = FMath::Max(1, FMath::RoundToInt32(.05 * Rate));
    Speed = Averaged(Averaged(Speed, Round, false), Round, false);
    TArray<double> Fitted;
    Fitted.SetNumUninitialized(Keys);
    Fitted[0] = 0.;
    for (int32 Key = 0; Key + 1 < Keys; ++Key) Fitted[Key + 1] = Fitted[Key] + Speed[Key] * Dt;
    if (Fitted[Keys - 1] < 1.) return TEXT("The pelvis does not travel");
    const double Scale = Distance / Fitted[Keys - 1];
    for (double& Value : Fitted) Value *= Scale;

    const int32 Span = FMath::Max(1, FMath::RoundToInt32(Rate / 30.));
    const double SpanSeconds = Span * Dt;
    double Shift = 0., PelvisBefore = 0., PelvisAfter = 0.;
    for (int32 Key = 0; Key < Keys; ++Key)
    {
        Shift = FMath::Max(Shift, FMath::Abs(Fitted[Key] - Along[Key]));
        PelvisBefore = FMath::Max(PelvisBefore, FMath::Abs((Body[Key] - Along[Key]) - (Body[0] - Along[0])));
        PelvisAfter = FMath::Max(PelvisAfter, FMath::Abs((Body[Key] - Fitted[Key]) - (Body[0] - Fitted[0])));
    }

    int32 Children = 0;
    if (bApply)
    {
        TArray<FTransform> Line = Root;
        for (int32 Key = 0; Key < Keys; ++Key) Line[Key].AddToTranslation(Heading * (Fitted[Key] - Along[Key]));
        TArray<FName> Tracks;
        Model->GetBoneTrackNames(Tracks);
        IAnimationDataController& Controller = Sequence->GetController();
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring: root re-fit")), false);
        TArray<FTransform> Child;
        TArray<FVector> Positions, Scales;
        TArray<FQuat> Rotations;
        auto Store = [&](FName Name, const TArray<FTransform>& Values)
        {
            Positions.Reset(Keys);
            Rotations.Reset(Keys);
            Scales.Reset(Keys);
            for (int32 Key = 0; Key < Keys; ++Key)
            {
                FQuat Rotation = Values[Key].GetRotation().GetNormalized();
                if (Key) Rotation.EnforceShortestArcWith(Rotations[Key - 1]);
                Positions.Add(Values[Key].GetTranslation());
                Rotations.Add(Rotation);
                Scales.Add(Values[Key].GetScale3D());
            }
            return Controller.SetBoneTrackKeys(Name, Positions, Rotations, Scales, false);
        };
        for (const FName Name : Tracks)
        {
            const int32 Bone = Rig.FindRawBoneIndex(Name);
            if (Bone == INDEX_NONE || Rig.GetRawParentIndex(Bone) != 0) continue;
            Child.Reset();
            Model->GetBoneTrackTransforms(Name, Child);
            if (Child.Num() != Keys) return FString::Printf(TEXT("Track %s has %d keys, the root %d"), *Name.ToString(), Child.Num(), Keys);

            for (int32 Key = 0; Key < Keys; ++Key) Child[Key] = (Child[Key] * Root[Key]).GetRelativeTransform(Line[Key]);
            if (!Store(Name, Child)) return FString::Printf(TEXT("Could not write track %s"), *Name.ToString());
            ++Children;
        }
        if (!Store(RootName, Line)) return TEXT("Could not write the root track");
        Sequence->MarkPackageDirty();
    }
    return FString::Printf(TEXT("OK keys=%d children=%d applied=%d distance_cm=%.3f step_keys=%d acc_before=%.1f acc_after=%.1f ")
        TEXT("speed_before=%.2f speed_after=%.2f shift_cm=%.3f pelvis_before_cm=%.3f pelvis_after_cm=%.3f first_speed_cm_s=%.2f last_speed_cm_s=%.2f"),
        Keys, Children, int32(bApply), Distance, 2 * Half + 1,
        PeakAcceleration(Along, Span, SpanSeconds), PeakAcceleration(Fitted, Span, SpanSeconds),
        PeakSpeed(Along, Span, SpanSeconds), PeakSpeed(Fitted, Span, SpanSeconds), Shift, PelvisBefore, PelvisAfter,
        Speed[0] * Scale, Speed[Keys - 2] * Scale);
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmClipAuthoring::RaiseFoot(UAnimSequence* Sequence, USkeletalMesh* Leader, int32 Side, const TArray<float>& RaiseCm)
{
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetSkeleton() || !Sequence->GetDataModel()) return TEXT("Invalid sequence, data model or skeleton");
    if (!Sequence->GetPackage()->GetName().StartsWith(ClipAuthoringRoot))
        return FString::Printf(TEXT("Refused: only sequences under %s may be changed"), ClipAuthoringRoot);

    if (!Sequence->GetName().EndsWith(TEXT("_X9")) && !Sequence->GetName().EndsWith(TEXT("_Lift")))
        return TEXT("Refused: only clips named ..._X9 (the experiment) or ..._Lift (the draft's lifted steps) are changed");
    const USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!Leader || Leader->GetSkeleton() != Skeleton) return TEXT("The leader mesh must use the skeleton of the sequence");
    if (!Sequence->bForceRootLock || Sequence->RootMotionRootLock != ERootMotionRootLock::RefPose)
        return TEXT("Lock the root to the reference pose first");
    if (Side < 0 || Side > 1) return TEXT("Side: 0 left, 1 right");
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const FReferenceSkeleton& Rig = Skeleton->GetReferenceSkeleton();
    const FReferenceSkeleton& MeshRig = Leader->GetRefSkeleton();
    const int32 Keys = Model->GetNumberOfKeys();
    if (RaiseCm.Num() != Keys) return FString::Printf(TEXT("%d values for %d keys"), RaiseCm.Num(), Keys);

    auto LeaderKeys = [&](FName Bone, FName Parent, TArray<FTransform>& Out)
    {
        const int32 Index = Rig.FindRawBoneIndex(Bone), MeshIndex = MeshRig.FindRawBoneIndex(Bone);
        if (Index == INDEX_NONE || MeshIndex == INDEX_NONE || !Model->IsValidBoneTrackName(Bone)) return false;
        if (Rig.GetRawParentIndex(Index) == INDEX_NONE || Rig.GetBoneName(Rig.GetRawParentIndex(Index)) != Parent) return false;
        const auto Mode = Skeleton->GetBoneTranslationRetargetingMode(Index);
        if (Mode != EBoneTranslationRetargetingMode::Animation && Mode != EBoneTranslationRetargetingMode::Skeleton &&
            Mode != EBoneTranslationRetargetingMode::AnimationScaled) return false;
        Out.Reset();
        Model->GetBoneTrackTransforms(Bone, Out);
        if (Out.Num() != Keys) return false;
        const FVector MeshOffset = MeshRig.GetRawRefBonePose()[MeshIndex].GetTranslation();
        const float SourceLength = float(Rig.GetRawRefBonePose()[Index].GetTranslation().Size());
        for (FTransform& Key : Out)
        {
            if (Mode == EBoneTranslationRetargetingMode::Skeleton) Key.SetTranslation(MeshOffset);
            else if (Mode == EBoneTranslationRetargetingMode::AnimationScaled && SourceLength > UE_KINDA_SMALL_NUMBER)
                Key.ScaleTranslation(float(MeshOffset.Size()) / SourceLength);
        }
        return true;
    };
    auto KneeAngle = [](const FTransform& Upper, const FTransform& Knee, const FTransform& Ankle)
    {
        const FVector A = (Upper.GetLocation() - Knee.GetLocation()).GetSafeNormal(), B = (Ankle.GetLocation() - Knee.GetLocation()).GetSafeNormal();
        return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1., 1.)));
    };

    TArray<FTransform> Pelvis;
    if (!LeaderKeys(TEXT("pelvis"), Rig.GetBoneName(0), Pelvis)) return TEXT("Unexpected pelvis track");
    const FTransform RootPose = MeshRig.GetRawRefBonePose()[0];
    const FString Suffix = Side == 0 ? TEXT("_l") : TEXT("_r");
    const FName Names[] = {FName(*(TEXT("thigh") + Suffix)), FName(*(TEXT("calf") + Suffix)), FName(*(TEXT("foot") + Suffix))};
    const FName IkName(*(TEXT("ik_foot") + Suffix));
    TArray<FTransform> Shown[3], Source[3];
    if (!LeaderKeys(Names[0], TEXT("pelvis"), Shown[0]) || !LeaderKeys(Names[1], Names[0], Shown[1]) || !LeaderKeys(Names[2], Names[1], Shown[2]))
        return FString::Printf(TEXT("Unexpected leg tracks on side %s"), *Suffix);
    for (int32 Bone = 0; Bone < 3; ++Bone) Model->GetBoneTrackTransforms(Names[Bone], Source[Bone]);
    int32 Changed = 0;
    double MaxRaise = 0., WorstKnee = 0.;
    for (int32 Key = 0; Key < Keys; ++Key)
    {
        const double Raise = RaiseCm[Key];
        if (Raise < 1e-4) continue;
        const FTransform Hip = Pelvis[Key] * RootPose;
        FTransform Upper = Shown[0][Key] * Hip;
        FTransform Knee = Shown[1][Key] * Upper;
        FTransform Ankle = Shown[2][Key] * Knee;
        const double Before = KneeAngle(Upper, Knee, Ankle);
        const FVector Pole = Knee.GetLocation() + (Knee.GetLocation() - (Upper.GetLocation() + Ankle.GetLocation()) * .5) * 2.;
        AnimationCore::SolveTwoBoneIK(Upper, Knee, Ankle, Pole, Ankle.GetLocation() + FVector(0., 0., Raise), false, 1., 1.);
        WorstKnee = FMath::Max(WorstKnee, FMath::Abs(KneeAngle(Upper, Knee, Ankle) - Before));
        Source[0][Key].SetRotation(Upper.GetRelativeTransform(Hip).GetRotation());
        Source[1][Key].SetRotation(Knee.GetRelativeTransform(Upper).GetRotation());
        Source[2][Key].SetRotation(Ankle.GetRelativeTransform(Knee).GetRotation());
        ++Changed;
        MaxRaise = FMath::Max(MaxRaise, Raise);
    }
    if (Changed)
    {
        IAnimationDataController& Controller = Sequence->GetController();
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring experiment: raise a foot")), false);
        TArray<FVector> Positions, Scales;
        TArray<FQuat> Rotations;
        auto Store = [&](FName Name, const TArray<FTransform>& Values)
        {
            Positions.Reset(Keys);
            Rotations.Reset(Keys);
            Scales.Reset(Keys);
            for (int32 Key = 0; Key < Keys; ++Key)
            {
                FQuat Rotation = Values[Key].GetRotation().GetNormalized();
                if (Key) Rotation.EnforceShortestArcWith(Rotations[Key - 1]);
                Positions.Add(Values[Key].GetTranslation());
                Rotations.Add(Rotation);
                Scales.Add(Values[Key].GetScale3D());
            }
            return Controller.SetBoneTrackKeys(Name, Positions, Rotations, Scales, false);
        };
        for (int32 Bone = 0; Bone < 3; ++Bone)
            if (!Store(Names[Bone], Source[Bone])) return FString::Printf(TEXT("Could not write track %s"), *Names[Bone].ToString());
        if (Model->IsValidBoneTrackName(IkName))
        {
            TArray<FTransform> Ik;
            Model->GetBoneTrackTransforms(IkName, Ik);
            if (Ik.Num() == Keys)
            {
                for (int32 Key = 0; Key < Keys; ++Key) Ik[Key].AddToTranslation(FVector(0., 0., RaiseCm[Key]));
                Store(IkName, Ik);
            }
        }
        Sequence->MarkPackageDirty();
    }
    return FString::Printf(TEXT("OK keys=%d max_cm=%.3f knee_deg=%.2f"), Changed, MaxRaise, WorstKnee);
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmClipAuthoring::RelaxHands(UAnimSequence* Sequence, UAnimSequence* Donor, float DonorTime, const TArray<float>& Weight, bool bApply)
{
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetSkeleton() || !Sequence->GetDataModel()) return TEXT("Invalid sequence, data model or skeleton");
    if (bApply && !Sequence->GetPackage()->GetName().StartsWith(ClipAuthoringRoot))
        return FString::Printf(TEXT("Refused: only sequences under %s may be changed"), ClipAuthoringRoot);
    if (!Donor || !Donor->GetDataModel() || Donor->GetSkeleton() != Sequence->GetSkeleton())
        return TEXT("The donor must be a sequence on the same skeleton");
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const IAnimationDataModel* From = Donor->GetDataModel();
    const int32 Keys = Model->GetNumberOfKeys();
    const int32 DonorKeys = From->GetNumberOfKeys();
    if (Keys < 2 || DonorKeys < 1) return TEXT("Nothing to copy");
    if (Weight.Num() != 0 && Weight.Num() != Keys) return FString::Printf(TEXT("%d weights for %d keys"), Weight.Num(), Keys);
    const int32 DonorKey = FMath::Clamp(FMath::RoundToInt32(DonorTime * float(From->GetFrameRate().AsDecimal())), 0, DonorKeys - 1);
    static const TCHAR* const Fingers[] = {TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky")};
    struct FFingerTrack
    {
        FName Name;
        TArray<FVector> Positions, Scales;
        TArray<FQuat> Rotations;
    };
    TArray<FFingerTrack> Out;
    TArray<FName> Tracks;
    Model->GetBoneTrackNames(Tracks);
    TArray<FTransform> Mine, Theirs;
    double BeforeSum = 0., BeforeFirst = 0., BeforeLast = 0., BeforeMax = 0., AfterSum = 0., AfterFirst = 0., AfterLast = 0., Step = 0.;
    for (const FName Name : Tracks)
    {
        const FString Text = Name.ToString();
        bool bFinger = false;
        for (const TCHAR* Finger : Fingers) bFinger |= Text.StartsWith(Finger);
        if (!bFinger || !From->IsValidBoneTrackName(Name)) continue;
        Mine.Reset();
        Theirs.Reset();
        Model->GetBoneTrackTransforms(Name, Mine);
        From->GetBoneTrackTransforms(Name, Theirs);
        if (Mine.Num() != Keys || !Theirs.IsValidIndex(DonorKey)) return FString::Printf(TEXT("Unexpected keys on track %s"), *Text);
        const FQuat Pose = Theirs[DonorKey].GetRotation().GetNormalized();
        FFingerTrack& Track = Out.AddDefaulted_GetRef();
        Track.Name = Name;
        Track.Positions.Reserve(Keys);
        Track.Rotations.Reserve(Keys);
        Track.Scales.Reserve(Keys);
        for (int32 Key = 0; Key < Keys; ++Key)
        {
            const FQuat Own = Mine[Key].GetRotation().GetNormalized();
            const double Share = Weight.Num() ? FMath::Clamp(double(Weight[Key]), 0., 1.) : 1.;
            FQuat New = Share >= 1. ? Pose : Share <= 0. ? Own : FQuat::Slerp(Own, Pose, Share).GetNormalized();
            const double Before = FMath::RadiansToDegrees(double(Own.AngularDistance(Pose)));
            const double After = FMath::RadiansToDegrees(double(New.AngularDistance(Pose)));
            BeforeSum += Before;
            AfterSum += After;
            BeforeMax = FMath::Max(BeforeMax, Before);
            if (Key == 0) { BeforeFirst += Before; AfterFirst += After; }
            if (Key == Keys - 1) { BeforeLast += Before; AfterLast += After; }
            if (Key)
            {
                Step = FMath::Max(Step, FMath::RadiansToDegrees(double(New.AngularDistance(Track.Rotations.Last()))));
                New.EnforceShortestArcWith(Track.Rotations.Last());
            }
            Track.Positions.Add(Mine[Key].GetTranslation());
            Track.Rotations.Add(New);
            Track.Scales.Add(Mine[Key].GetScale3D());
        }
    }
    const int32 Changed = Out.Num();
    if (!Changed) return TEXT("No finger track that the donor has too");
    if (bApply)
    {
        IAnimationDataController& Controller = Sequence->GetController();
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring: relaxed hands")), false);
        for (const FFingerTrack& Track : Out)
            if (!Controller.SetBoneTrackKeys(Track.Name, Track.Positions, Track.Rotations, Track.Scales, false))
                return FString::Printf(TEXT("Could not write track %s"), *Track.Name.ToString());
        Sequence->MarkPackageDirty();
    }
    const double All = double(Changed) * Keys;
    return FString::Printf(TEXT("OK tracks=%d donor_key=%d applied=%d before_mean_deg=%.2f before_first_deg=%.2f before_last_deg=%.2f before_max_deg=%.2f ")
        TEXT("after_mean_deg=%.2f after_first_deg=%.2f after_last_deg=%.2f step_deg=%.2f"),
        Changed, DonorKey, int32(bApply), BeforeSum / All, BeforeFirst / Changed, BeforeLast / Changed, BeforeMax,
        AfterSum / All, AfterFirst / Changed, AfterLast / Changed, Step);
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmClipAuthoring::LiftFoot(UAnimSequence* Sequence, USkeletalMesh* Leader, bool bRight, float Cm)
{
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetSkeleton() || !Sequence->GetDataModel()) return TEXT("Invalid sequence, data model or skeleton");
    if (!Sequence->GetPackage()->GetName().StartsWith(ClipAuthoringRoot))
        return FString::Printf(TEXT("Refused: only sequences under %s may be changed"), ClipAuthoringRoot);
    if (!Sequence->GetName().EndsWith(TEXT("_Raised"))) return TEXT("Refused: only clips named ..._Raised (the second set of the pair) are changed");
    const USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!Leader || Leader->GetSkeleton() != Skeleton) return TEXT("The leader mesh must use the skeleton of the sequence");
    if (!Sequence->bForceRootLock || Sequence->RootMotionRootLock != ERootMotionRootLock::RefPose)
        return TEXT("Lock the root to the reference pose first");
    if (Cm < 0.f || Cm > 6.f) return TEXT("A lift between 0 and 6 cm is expected");
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const FReferenceSkeleton& Rig = Skeleton->GetReferenceSkeleton();
    const FReferenceSkeleton& MeshRig = Leader->GetRefSkeleton();
    const int32 Keys = Model->GetNumberOfKeys();

    auto LeaderKeys = [&](FName Bone, FName Parent, TArray<FTransform>& Out)
    {
        const int32 Index = Rig.FindRawBoneIndex(Bone), MeshIndex = MeshRig.FindRawBoneIndex(Bone);
        if (Index == INDEX_NONE || MeshIndex == INDEX_NONE || !Model->IsValidBoneTrackName(Bone)) return false;
        if (Rig.GetRawParentIndex(Index) == INDEX_NONE || Rig.GetBoneName(Rig.GetRawParentIndex(Index)) != Parent) return false;
        const auto Mode = Skeleton->GetBoneTranslationRetargetingMode(Index);
        if (Mode != EBoneTranslationRetargetingMode::Animation && Mode != EBoneTranslationRetargetingMode::Skeleton &&
            Mode != EBoneTranslationRetargetingMode::AnimationScaled) return false;
        Out.Reset();
        Model->GetBoneTrackTransforms(Bone, Out);
        if (Out.Num() != Keys) return false;
        const FVector MeshOffset = MeshRig.GetRawRefBonePose()[MeshIndex].GetTranslation();
        const float SourceLength = float(Rig.GetRawRefBonePose()[Index].GetTranslation().Size());
        for (FTransform& Key : Out)
        {
            if (Mode == EBoneTranslationRetargetingMode::Skeleton) Key.SetTranslation(MeshOffset);
            else if (Mode == EBoneTranslationRetargetingMode::AnimationScaled && SourceLength > UE_KINDA_SMALL_NUMBER)
                Key.ScaleTranslation(float(MeshOffset.Size()) / SourceLength);
        }
        return true;
    };

    const FString Suffix = bRight ? TEXT("_r") : TEXT("_l");
    const FName Names[] = {FName(*(TEXT("thigh") + Suffix)), FName(*(TEXT("calf") + Suffix)), FName(*(TEXT("foot") + Suffix))};
    const FName IkName(*(TEXT("ik_foot") + Suffix));
    TArray<FTransform> Pelvis, Shown[3], Source[3];
    if (!LeaderKeys(TEXT("pelvis"), Rig.GetBoneName(0), Pelvis)) return TEXT("Unexpected pelvis track");
    if (!LeaderKeys(Names[0], TEXT("pelvis"), Shown[0]) || !LeaderKeys(Names[1], Names[0], Shown[1]) || !LeaderKeys(Names[2], Names[1], Shown[2]))
        return FString::Printf(TEXT("Unexpected leg tracks on side %s"), *Suffix);
    for (int32 Bone = 0; Bone < 3; ++Bone) Model->GetBoneTrackTransforms(Names[Bone], Source[Bone]);
    const FTransform RootPose = MeshRig.GetRawRefBonePose()[0];
    double Shortfall = 0., WorstKnee = 0., Straightest = 0.;
    for (int32 Key = 0; Key < Keys; ++Key)
    {
        const FTransform Hip = Pelvis[Key] * RootPose;
        FTransform Upper = Shown[0][Key] * Hip;
        FTransform Knee = Shown[1][Key] * Upper;
        FTransform Ankle = Shown[2][Key] * Knee;
        const FVector Was = Ankle.GetLocation(), Wanted = Was + FVector(0., 0., Cm);
        const FVector A = (Upper.GetLocation() - Knee.GetLocation()).GetSafeNormal(), B = (Was - Knee.GetLocation()).GetSafeNormal();
        const double Before = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1., 1.)));

        const FVector Line = (Was - Upper.GetLocation()).GetSafeNormal();
        FVector Bend = Knee.GetLocation() - (Upper.GetLocation() + Was) * .5;
        Bend -= Line * FVector::DotProduct(Bend, Line);
        const FVector Pole = Bend.Size() > .05 ? Upper.GetLocation() + Bend.GetSafeNormal() * 1000.
                                               : Knee.GetLocation() + (Knee.GetLocation() - (Upper.GetLocation() + Was) * .5) * 2.;
        AnimationCore::SolveTwoBoneIK(Upper, Knee, Ankle, Pole, Wanted, false, 1., 1.);
        Shortfall = FMath::Max(Shortfall, FVector::Dist(Ankle.GetLocation(), Wanted));
        const FVector A2 = (Upper.GetLocation() - Knee.GetLocation()).GetSafeNormal(), B2 = (Ankle.GetLocation() - Knee.GetLocation()).GetSafeNormal();
        const double After = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A2, B2), -1., 1.)));
        WorstKnee = FMath::Max(WorstKnee, FMath::Abs(After - Before));
        Straightest = FMath::Max(Straightest, After);
        Source[0][Key].SetRotation(Upper.GetRelativeTransform(Hip).GetRotation());
        Source[1][Key].SetRotation(Knee.GetRelativeTransform(Upper).GetRotation());
        Source[2][Key].SetRotation(Ankle.GetRelativeTransform(Knee).GetRotation());
    }
    IAnimationDataController& Controller = Sequence->GetController();
    {
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring: lift one foot")), false);
        TArray<FVector> Positions, Scales;
        TArray<FQuat> Rotations;
        auto Store = [&](FName Name, const TArray<FTransform>& Values)
        {
            Positions.Reset(Keys);
            Rotations.Reset(Keys);
            Scales.Reset(Keys);
            for (int32 Key = 0; Key < Keys; ++Key)
            {
                FQuat Rotation = Values[Key].GetRotation().GetNormalized();
                if (Key) Rotation.EnforceShortestArcWith(Rotations[Key - 1]);
                Positions.Add(Values[Key].GetTranslation());
                Rotations.Add(Rotation);
                Scales.Add(Values[Key].GetScale3D());
            }
            return Controller.SetBoneTrackKeys(Name, Positions, Rotations, Scales, false);
        };
        for (int32 Bone = 0; Bone < 3; ++Bone)
            if (!Store(Names[Bone], Source[Bone])) return FString::Printf(TEXT("Could not write track %s"), *Names[Bone].ToString());
        if (Model->IsValidBoneTrackName(IkName))
        {
            TArray<FTransform> Ik;
            Model->GetBoneTrackTransforms(IkName, Ik);
            if (Ik.Num() == Keys)
            {
                for (FTransform& Key : Ik) Key.AddToTranslation(FVector(0., 0., Cm));
                Store(IkName, Ik);
            }
        }
    }
    Sequence->MarkPackageDirty();
    return FString::Printf(TEXT("OK keys=%d lift_cm=%.3f short_cm=%.4f knee_deg=%.2f straightest_knee_deg=%.2f"), Keys, Cm, Shortfall, WorstKnee, Straightest);
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmClipAuthoring::RetimeRoot(UAnimSequence* Sequence, int32 Shape, float RoundSeconds, float FromSeconds, float ToSeconds, bool bApply)
{
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetSkeleton() || !Sequence->GetDataModel()) return TEXT("Invalid sequence, data model or skeleton");
    if (bApply && !Sequence->GetPackage()->GetName().StartsWith(ClipAuthoringRoot))
        return FString::Printf(TEXT("Refused: only sequences under %s may be changed"), ClipAuthoringRoot);
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const FReferenceSkeleton& Rig = Sequence->GetSkeleton()->GetReferenceSkeleton();
    const FName RootName = Rig.GetBoneName(0);
    if (!Model->IsValidBoneTrackName(RootName)) return TEXT("No root track");
    TArray<FTransform> Root;
    Model->GetBoneTrackTransforms(RootName, Root);
    const int32 Keys = Root.Num();
    const double Rate = Model->GetFrameRate().AsDecimal();
    if (Keys < 16 || Keys != Model->GetNumberOfKeys() || Rate < 1.) return TEXT("Unexpected number of root keys");
    const double Dt = 1. / Rate;
    const int32 First = FMath::Clamp(FMath::RoundToInt32(double(FMath::Max(FromSeconds, 0.f)) * Rate), 0, Keys - 1);
    const int32 Last = ToSeconds <= 0.f ? Keys - 1 : FMath::Clamp(FMath::RoundToInt32(double(ToSeconds) * Rate), 0, Keys - 1);
    if (Last - First < 8) return TEXT("The window is shorter than eight keys");

    TArray<double> Along;
    Along.SetNumUninitialized(Keys);
    Along[0] = 0.;
    for (int32 Key = 1; Key < Keys; ++Key)
        Along[Key] = Along[Key - 1] + FVector::Dist2D(Root[Key].GetTranslation(), Root[Key - 1].GetTranslation());
    const double Window = Along[Last] - Along[First];
    if (Window < 1.) return TEXT("The root does not travel inside the window");

    const int32 Count = Last - First;
    TArray<double> Speed;
    Speed.SetNumUninitialized(Count);
    for (int32 Key = 0; Key < Count; ++Key) Speed[Key] = (Along[First + Key + 1] - Along[First + Key]) * Rate;
    if (Shape > 0) NeverFalling(Speed);
    else if (Shape < 0)
    {
        Algo::Reverse(Speed);
        NeverFalling(Speed);
        Algo::Reverse(Speed);
    }
    const int32 Round = FMath::Clamp(FMath::RoundToInt32(.5 * double(RoundSeconds) * Rate), 0, Count / 4);
    if (Round > 0)
    {
        auto Outside = [&](int32 Index) { return (Along[FMath::Clamp(Index + 1, 1, Keys - 1)] - Along[FMath::Clamp(Index, 0, Keys - 2)]) * Rate; };
        for (int32 Pass = 0; Pass < 2; ++Pass)
        {
            TArray<double> Mean;
            Mean.SetNumUninitialized(Count);
            for (int32 Key = 0; Key < Count; ++Key)
            {
                double Sum = 0.;
                for (int32 Step = -Round; Step <= Round; ++Step)
                {
                    const int32 At = Key + Step;
                    Sum += At < 0 ? Outside(First + At) : At >= Count ? Outside(First + At) : Speed[At];
                }
                Mean[Key] = Sum / (2 * Round + 1);
            }
            Speed = MoveTemp(Mean);
        }
    }
    TArray<double> Fitted = Along;
    for (int32 Key = 0; Key < Count; ++Key) Fitted[First + Key + 1] = Fitted[First + Key] + FMath::Max(0., Speed[Key]) * Dt;
    const double Made = Fitted[Last] - Fitted[First];
    if (Made < 1.) return TEXT("Nothing left of the way inside the window");
    for (int32 Key = First; Key <= Last; ++Key) Fitted[Key] = Along[First] + (Fitted[Key] - Along[First]) * Window / Made;
    for (int32 Key = Last + 1; Key < Keys; ++Key) Fitted[Key] = Along[Key];

    TArray<FTransform> Line = Root;
    double Shift = 0.;
    int32 Segment = 0;
    for (int32 Key = First; Key <= Last; ++Key)
    {
        const double Want = FMath::Clamp(Fitted[Key], Along[0], Along[Keys - 1]);
        while (Segment + 2 < Keys && Along[Segment + 1] < Want) ++Segment;
        while (Segment > 0 && Along[Segment] > Want) --Segment;
        const double Length = Along[Segment + 1] - Along[Segment];
        const double Share = Length > 1e-9 ? FMath::Clamp((Want - Along[Segment]) / Length, 0., 1.) : 0.;
        FVector Place = FMath::Lerp(Root[Segment].GetTranslation(), Root[Segment + 1].GetTranslation(), Share);
        Place.Z = Root[Key].GetTranslation().Z;
        Shift = FMath::Max(Shift, FVector::Dist(Place, Root[Key].GetTranslation()));
        Line[Key].SetTranslation(Place);
    }

    const int32 Span = FMath::Max(1, FMath::RoundToInt32(Rate / 30.));
    const double SpanSeconds = Span * Dt;
    auto Numbers = [&](const TArray<double>& Curve, double& Acc, double& Jerk, double& Rise, double& Fall)
    {
        Acc = Jerk = Rise = Fall = 0.;
        for (int32 Key = FMath::Max(First, Span); Key + Span <= FMath::Min(Last, Keys - 1 - Span) + Span && Key + Span < Keys; ++Key)
        {
            const double Before = (Curve[Key] - Curve[Key - Span]) / SpanSeconds, After = (Curve[Key + Span] - Curve[Key]) / SpanSeconds;
            Acc = FMath::Max(Acc, FMath::Abs(After - Before) / SpanSeconds);
            Rise = FMath::Max(Rise, After - Before);
            Fall = FMath::Max(Fall, Before - After);
            if (Key - 2 * Span >= 0)
            {
                const double Earlier = (Curve[Key - Span] - Curve[Key - 2 * Span]) / SpanSeconds;
                Jerk = FMath::Max(Jerk, FMath::Abs(After - 2. * Before + Earlier) / (SpanSeconds * SpanSeconds));
            }
        }
    };
    double AccBefore, JerkBefore, RiseBefore, FallBefore, AccAfter, JerkAfter, RiseAfter, FallAfter;
    Numbers(Along, AccBefore, JerkBefore, RiseBefore, FallBefore);
    Numbers(Fitted, AccAfter, JerkAfter, RiseAfter, FallAfter);

    int32 Children = 0;
    if (bApply)
    {
        TArray<FName> Tracks;
        Model->GetBoneTrackNames(Tracks);
        IAnimationDataController& Controller = Sequence->GetController();
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring: root re-timed along its path")), false);
        TArray<FTransform> Child;
        TArray<FVector> Positions, Scales;
        TArray<FQuat> Rotations;
        auto Store = [&](FName Name, const TArray<FTransform>& Values)
        {
            Positions.Reset(Keys);
            Rotations.Reset(Keys);
            Scales.Reset(Keys);
            for (int32 Key = 0; Key < Keys; ++Key)
            {
                FQuat Rotation = Values[Key].GetRotation().GetNormalized();
                if (Key) Rotation.EnforceShortestArcWith(Rotations[Key - 1]);
                Positions.Add(Values[Key].GetTranslation());
                Rotations.Add(Rotation);
                Scales.Add(Values[Key].GetScale3D());
            }
            return Controller.SetBoneTrackKeys(Name, Positions, Rotations, Scales, false);
        };
        for (const FName Name : Tracks)
        {
            const int32 Bone = Rig.FindRawBoneIndex(Name);
            if (Bone == INDEX_NONE || Rig.GetRawParentIndex(Bone) != 0) continue;
            Child.Reset();
            Model->GetBoneTrackTransforms(Name, Child);
            if (Child.Num() != Keys) return FString::Printf(TEXT("Track %s has %d keys, the root %d"), *Name.ToString(), Child.Num(), Keys);

            for (int32 Key = First; Key <= Last; ++Key) Child[Key] = (Child[Key] * Root[Key]).GetRelativeTransform(Line[Key]);
            if (!Store(Name, Child)) return FString::Printf(TEXT("Could not write track %s"), *Name.ToString());
            ++Children;
        }
        if (!Store(RootName, Line)) return TEXT("Could not write the root track");
        Sequence->MarkPackageDirty();
    }
    return FString::Printf(TEXT("OK keys=%d window_keys=%d-%d children=%d applied=%d path_cm=%.3f window_cm=%.3f acc_before=%.1f acc_after=%.1f ")
        TEXT("jerk_before=%.0f jerk_after=%.0f rises_before=%.2f rises_after=%.2f falls_before=%.2f falls_after=%.2f shift_cm=%.3f"),
        Keys, First, Last, Children, int32(bApply), Along[Keys - 1], Window, AccBefore, AccAfter, JerkBefore, JerkAfter,
        RiseBefore, RiseAfter, FallBefore, FallAfter, Shift);
#else
    return TEXT("Requires Editor");
#endif
}
