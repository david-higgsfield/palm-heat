#include "PalmMotionAuthoring.h"
#include "Animation/AnimBoneCompressionSettings.h"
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
const TCHAR* const AuthoringRoot = TEXT("/Game/PalmHeat/MotionGS/");

bool MayChange(const UAnimSequence* Sequence, FString& Why)
{
    if (!Sequence || !Sequence->GetSkeleton() || !Sequence->GetDataModel())
    {
        Why = TEXT("Invalid sequence, data model or skeleton");
        return false;
    }
    if (!Sequence->GetPackage()->GetName().StartsWith(AuthoringRoot))
    {
        Why = FString::Printf(TEXT("Refused: only sequences under %s may be changed"), AuthoringRoot);
        return false;
    }
    return true;
}

FString Numbers(const FTransform& T)
{
    const FVector P = T.GetTranslation(), S = T.GetScale3D();
    const FQuat Q = T.GetRotation();
    return FString::Printf(TEXT("[%.5f,%.5f,%.5f,%.7f,%.7f,%.7f,%.7f,%.5f,%.5f,%.5f]"), P.X, P.Y, P.Z, Q.X, Q.Y, Q.Z, Q.W, S.X, S.Y, S.Z);
}

FString RigJson(const FReferenceSkeleton& Rig)
{
    FString Names, Parents, Poses;
    for (int32 Index = 0; Index < Rig.GetRawBoneNum(); ++Index)
    {
        const TCHAR* Comma = Index ? TEXT(",") : TEXT("");
        Names += FString::Printf(TEXT("%s\"%s\""), Comma, *Rig.GetBoneName(Index).ToString());
        Parents += FString::Printf(TEXT("%s%d"), Comma, Rig.GetRawParentIndex(Index));
        Poses += Comma + Numbers(Rig.GetRawRefBonePose()[Index]);
    }
    return FString::Printf(TEXT("\"names\":[%s],\"parents\":[%s],\"ref\":[%s]"), *Names, *Parents, *Poses);
}
}
#endif

FString UPalmMotionAuthoring::DescribeSkeleton(USkeleton* Skeleton, USkeletalMesh* Mesh)
{
#if WITH_EDITOR
    if (!Skeleton) return TEXT("{\"error\":\"no skeleton\"}");
    const FReferenceSkeleton& Rig = Skeleton->GetReferenceSkeleton();
    FString Modes;
    for (int32 Index = 0; Index < Rig.GetRawBoneNum(); ++Index)
        Modes += FString::Printf(TEXT("%s%d"), Index ? TEXT(",") : TEXT(""), int32(Skeleton->GetBoneTranslationRetargetingMode(Index)));
    FString Out = FString::Printf(TEXT("{\"skeleton\":\"%s\",\"bones\":%d,\"virtual_bones\":%d,\"guid\":\"%s\",\"retarget_sources\":%d,%s,\"retarget_mode\":[%s]"),
        *Skeleton->GetPathName(), Rig.GetRawBoneNum(), Rig.GetNum() - Rig.GetRawBoneNum(), *Skeleton->GetGuid().ToString(),
        Skeleton->AnimRetargetSources.Num(), *RigJson(Rig), *Modes);
    if (Mesh)
    {
        const FReferenceSkeleton& MeshRig = Mesh->GetRefSkeleton();
        Out += FString::Printf(TEXT(",\"mesh\":{\"path\":\"%s\",\"skeleton\":\"%s\",\"bones\":%d,%s}"), *Mesh->GetPathName(),
            *GetPathNameSafe(Mesh->GetSkeleton()), MeshRig.GetRawBoneNum(), *RigJson(MeshRig));
    }
    return Out + TEXT("}");
#else
    return TEXT("{\"error\":\"requires editor\"}");
#endif
}

FString UPalmMotionAuthoring::DescribeSequence(UAnimSequence* Sequence)
{
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetDataModel()) return TEXT("{\"error\":\"no sequence or data model\"}");
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const USkeleton* Skeleton = Sequence->GetSkeleton();
    TArray<FName> Tracks;
    Model->GetBoneTrackNames(Tracks);
    FString Names;
    for (int32 Index = 0; Index < Tracks.Num(); ++Index)
        Names += FString::Printf(TEXT("%s\"%s\""), Index ? TEXT(",") : TEXT(""), *Tracks[Index].ToString());
    const bool bValid = Sequence->IsCompressedDataValid();
    return FString::Printf(TEXT("{\"path\":\"%s\",\"skeleton\":\"%s\",\"tracks\":%d,\"keys\":%d,\"frames\":%d,\"fps\":%.4f,\"seconds\":%.5f,")
        TEXT("\"enable_root_motion\":%d,\"force_root_lock\":%d,\"root_lock\":%d,\"retarget_source\":\"%s\",\"retarget_asset\":\"%s\",")
        TEXT("\"retarget_pose_bones\":%d,\"interpolation\":%d,\"additive\":%d,\"rate_scale\":%.4f,\"notifies\":%d,\"float_curves\":%d,")
        TEXT("\"transform_curves\":%d,\"attributes\":%d,\"bone_compression\":\"%s\",\"compressed_valid\":%d,\"compressed_bytes\":%d,")
        TEXT("\"raw_bytes\":%lld,\"sampled_keys\":%d,\"skeleton_guid_match\":%d,\"virtual_guid_match\":%d,\"track_names\":[%s]}"),
        *Sequence->GetPathName(), *GetPathNameSafe(Skeleton), Tracks.Num(), Model->GetNumberOfKeys(), Model->GetNumberOfFrames(),
        Model->GetFrameRate().AsDecimal(), Model->GetPlayLength(),
        int32(Sequence->bEnableRootMotion), int32(Sequence->bForceRootLock), int32(Sequence->RootMotionRootLock.GetValue()),
        *Sequence->RetargetSource.ToString(), *Sequence->GetRetargetSourceAsset().ToString(),
        Sequence->RetargetSourceAssetReferencePose.Num(), int32(Sequence->Interpolation), int32(Sequence->AdditiveAnimType.GetValue()),
        Sequence->RateScale, Sequence->Notifies.Num(), Model->GetNumberOfFloatCurves(), Model->GetNumberOfTransformCurves(),
        Model->GetNumberOfAttributes(), *GetNameSafe(Sequence->BoneCompressionSettings), int32(bValid),
        bValid ? Sequence->GetApproxCompressedSize() : 0, Sequence->GetApproxRawSize(), Sequence->GetNumberOfSampledKeys(),
        int32(Skeleton && Sequence->GetSkeletonGuid() == Skeleton->GetGuid()),
        int32(Skeleton && Sequence->GetSkeletonVirtualBoneGuid() == Skeleton->GetVirtualBoneGuid()), *Names);
#else
    return TEXT("{\"error\":\"requires editor\"}");
#endif
}

FString UPalmMotionAuthoring::Bind(UAnimSequence* Sequence, USkeleton* Target, USkeletalMesh* Leader, const TArray<FName>& AlsoRemove)
{
#if WITH_EDITOR
    FString Why;
    if (!MayChange(Sequence, Why)) return Why;
    if (!Target || !Leader || Leader->GetSkeleton() != Target) return TEXT("The leader mesh must use the target skeleton");
    const FReferenceSkeleton& SourceRig = Sequence->GetSkeleton()->GetReferenceSkeleton();
    const FReferenceSkeleton& TargetRig = Target->GetReferenceSkeleton();
    const FReferenceSkeleton& LeaderRig = Leader->GetRefSkeleton();
    IAnimationDataController& Controller = Sequence->GetController();

    TArray<FName> Tracks;
    Sequence->GetDataModel()->GetBoneTrackNames(Tracks);
    for (const FName Required : {FName("root"), FName("pelvis"), FName("head"), FName("foot_l"), FName("foot_r"), FName("ball_l"), FName("ball_r"), FName("hand_l"), FName("hand_r")})
        if (!Tracks.Contains(Required) || LeaderRig.FindRawBoneIndex(Required) == INDEX_NONE)
            return FString::Printf(TEXT("Missing body track or leader bone %s"), *Required.ToString());

    int32 Removed = 0;
    {
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring: remove unused bone tracks")), false);
        for (const FName Name : Tracks)
            if (LeaderRig.FindRawBoneIndex(Name) == INDEX_NONE || AlsoRemove.Contains(Name))
            {
                if (!Controller.RemoveBoneTrack(Name, false)) return FString::Printf(TEXT("Could not remove track %s"), *Name.ToString());
                ++Removed;
            }
    }
    Tracks.Reset();
    Sequence->GetDataModel()->GetBoneTrackNames(Tracks);

    bool bConvert = false;
    int32 Missing = 0;
    for (const FName Name : Tracks)
    {
        const int32 Old = SourceRig.FindRawBoneIndex(Name);
        const int32 New = TargetRig.FindRawBoneIndex(Name);
        if (Old == INDEX_NONE) return FString::Printf(TEXT("Unknown source track %s"), *Name.ToString());
        if (New == INDEX_NONE)
        {
            ++Missing;
            bConvert = true;
            continue;
        }
        const int32 OldParent = SourceRig.GetRawParentIndex(Old);
        const int32 NewParent = TargetRig.GetRawParentIndex(New);
        if ((OldParent == INDEX_NONE) != (NewParent == INDEX_NONE) ||
            (OldParent != INDEX_NONE && SourceRig.GetBoneName(OldParent) != TargetRig.GetBoneName(NewParent)))
            return FString::Printf(TEXT("Non-homologous parent for %s"), *Name.ToString());
        if (!SourceRig.GetRawRefBonePose()[Old].Equals(TargetRig.GetRawRefBonePose()[New], 0.001))
            bConvert = true;
    }
    if (Missing > 0) return FString::Printf(TEXT("%d of %d kept tracks have no bone in the target skeleton"), Missing, Tracks.Num());

    const int32 CurvesBefore = Sequence->GetDataModel()->GetNumberOfFloatCurves();
    if (Sequence->GetSkeleton() != Target)
    {

        if (bConvert) Controller.UpdateWithSkeleton(Target, false);
        if (!Sequence->ReplaceSkeleton(Target, bConvert)) return TEXT("Engine could not remap the animation");
    }
    if (Sequence->GetDataModel()->GetNumberOfFloatCurves() != CurvesBefore) return TEXT("Animation curve count changed during remap");
    Sequence->SetPreviewMesh(nullptr);
    Sequence->ClearRetargetSourceAsset();
    Sequence->RetargetSource = NAME_None;
    if (Sequence->GetSkeleton() != Target) return TEXT("Engine did not assign the target skeleton");
    Sequence->MarkPackageDirty();
    return FString::Printf(TEXT("OK tracks=%d removed=%d missing=%d convert=%d"), Tracks.Num(), Removed, Missing, int32(bConvert));
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmMotionAuthoring::RootKeys(UAnimSequence* Sequence, TArray<FTransform>& Keys, float& FramesPerSecond)
{
    Keys.Reset();
    FramesPerSecond = 0.f;
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetSkeleton() || !Sequence->GetDataModel()) return TEXT("Invalid sequence, data model or skeleton");
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const FName Root = Sequence->GetSkeleton()->GetReferenceSkeleton().GetBoneName(0);
    if (!Model->IsValidBoneTrackName(Root)) return TEXT("No root track");
    Model->GetBoneTrackTransforms(Root, Keys);
    FramesPerSecond = float(Model->GetFrameRate().AsDecimal());
    return FString::Printf(TEXT("OK keys=%d"), Keys.Num());
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmMotionAuthoring::FlattenRoot(UAnimSequence* Sequence)
{
#if WITH_EDITOR
    FString Why;
    if (!MayChange(Sequence, Why)) return Why;
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const FReferenceSkeleton& Rig = Sequence->GetSkeleton()->GetReferenceSkeleton();
    const FName RootName = Rig.GetBoneName(0);
    TArray<FTransform> Root;
    if (!Model->IsValidBoneTrackName(RootName)) return TEXT("No root track");
    Model->GetBoneTrackTransforms(RootName, Root);
    const int32 Keys = Root.Num();
    if (Keys < 3 || Keys != Model->GetNumberOfKeys()) return TEXT("Unexpected number of root keys");

    const FVector Start = Root[0].GetTranslation(), Travel = Root[Keys - 1].GetTranslation() - Start;
    const double Distance = Travel.Size();
    if (Distance < 1.) return TEXT("The root does not travel");
    const FVector Heading = Travel / Distance;
    TArray<FTransform> Line;
    Line.Reserve(Keys);
    double Lead = 0., Lag = 0., Side = 0., Yaw = 0.;
    for (int32 Key = 0; Key < Keys; ++Key)
    {
        Line.Emplace(Root[0].GetRotation(), Start + Travel * (double(Key) / (Keys - 1)), Root[0].GetScale3D());
        const FVector Offset = Root[Key].GetTranslation() - Line[Key].GetTranslation();
        const double Along = FVector::DotProduct(Offset, Heading);
        Lead = FMath::Max(Lead, Along);
        Lag = FMath::Max(Lag, -Along);
        Side = FMath::Max(Side, (Offset - Heading * Along).Size());
        Yaw = FMath::Max(Yaw, FMath::RadiansToDegrees(Root[Key].GetRotation().AngularDistance(Root[0].GetRotation())));
    }

    TArray<FName> Tracks;
    Model->GetBoneTrackNames(Tracks);
    IAnimationDataController& Controller = Sequence->GetController();
    int32 Children = 0;
    {
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring: constant-velocity root")), false);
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
    }
    Sequence->MarkPackageDirty();
    return FString::Printf(TEXT("OK keys=%d children=%d distance_cm=%.3f lead_cm=%.3f lag_cm=%.3f side_cm=%.3f yaw_deg=%.3f"),
        Keys, Children, Distance, Lead, Lag, Side, Yaw);
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmMotionAuthoring::GroundFeet(UAnimSequence* Sequence, USkeletalMesh* Leader, float FloorCm, float SoftCm, float ToeFloorCm)
{
#if WITH_EDITOR
    FString Why;
    if (!MayChange(Sequence, Why)) return Why;
    const USkeleton* Skeleton = Sequence->GetSkeleton();
    if (!Leader || Leader->GetSkeleton() != Skeleton) return TEXT("The leader mesh must use the skeleton of the sequence");
    if (!Sequence->bForceRootLock || Sequence->RootMotionRootLock != ERootMotionRootLock::RefPose)
        return TEXT("Lock the root to the reference pose first");
    const IAnimationDataModel* Model = Sequence->GetDataModel();
    const FReferenceSkeleton& Rig = Skeleton->GetReferenceSkeleton();
    const FReferenceSkeleton& MeshRig = Leader->GetRefSkeleton();
    const int32 Keys = Model->GetNumberOfKeys();
    const double Soft = FMath::Max(double(SoftCm), .01);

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

    auto Raised = [Soft](double Height, double Floor)
    {
        const double Above = Height - Floor;
        return Above >= Soft ? Height : Above <= -Soft ? Floor : Floor + FMath::Square(Above + Soft) / (4. * Soft);
    };

    auto Reference = [&MeshRig](int32 Bone)
    {
        FTransform Result = MeshRig.GetRawRefBonePose()[Bone];
        for (int32 Parent = MeshRig.GetRawParentIndex(Bone); Parent != INDEX_NONE; Parent = MeshRig.GetRawParentIndex(Parent))
            Result = Result * MeshRig.GetRawRefBonePose()[Parent];
        return Result;
    };
    auto KneeAngle = [](const FTransform& Upper, const FTransform& Knee, const FTransform& Ankle)
    {
        const FVector A = (Upper.GetLocation() - Knee.GetLocation()).GetSafeNormal(), B = (Ankle.GetLocation() - Knee.GetLocation()).GetSafeNormal();
        return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1., 1.)));
    };

    TArray<FTransform> Pelvis;
    if (!LeaderKeys(TEXT("pelvis"), Rig.GetBoneName(0), Pelvis)) return TEXT("Unexpected pelvis track");
    const FTransform RootPose = MeshRig.GetRawRefBonePose()[0];
    IAnimationDataController& Controller = Sequence->GetController();
    int32 Changed[2] = {0, 0}, Bent[2] = {0, 0};
    double MaxLift[2] = {0., 0.}, MaxBend[2] = {0., 0.}, WorstKnee = 0.;
    {
        IAnimationDataController::FScopedBracket Bracket(Controller, FText::FromString(TEXT("Palm authoring: keep the feet out of the ground")), false);
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const FString Suffix = Side == 0 ? TEXT("_l") : TEXT("_r");
            const FName Names[] = {FName(*(TEXT("thigh") + Suffix)), FName(*(TEXT("calf") + Suffix)), FName(*(TEXT("foot") + Suffix)), FName(*(TEXT("ball") + Suffix))};
            const FName IkName(*(TEXT("ik_foot") + Suffix));
            TArray<FTransform> Shown[4], Source[4];
            if (!LeaderKeys(Names[0], TEXT("pelvis"), Shown[0]) || !LeaderKeys(Names[1], Names[0], Shown[1]) ||
                !LeaderKeys(Names[2], Names[1], Shown[2]) || !LeaderKeys(Names[3], Names[2], Shown[3]))
                return FString::Printf(TEXT("Unexpected leg tracks on side %s"), *Suffix);
            for (int32 Bone = 0; Bone < 4; ++Bone) Model->GetBoneTrackTransforms(Names[Bone], Source[Bone]);

            const FTransform FootReference = Reference(MeshRig.FindRawBoneIndex(Names[2])), BallReference = Reference(MeshRig.FindRawBoneIndex(Names[3]));
            const FVector Along = FVector(BallReference.GetLocation().X - FootReference.GetLocation().X,
                BallReference.GetLocation().Y - FootReference.GetLocation().Y, 0.).GetSafeNormal();
            const FVector ToeTip = BallReference.InverseTransformPosition(
                FVector(BallReference.GetLocation().X, BallReference.GetLocation().Y, 0.) + Along * 7.);
            TArray<double> Lift;
            Lift.Init(0., Keys);
            for (int32 Key = 0; Key < Keys; ++Key)
            {
                const FTransform Hip = Pelvis[Key] * RootPose;
                FTransform Upper = Shown[0][Key] * Hip;
                FTransform Knee = Shown[1][Key] * Upper;
                FTransform Ankle = Shown[2][Key] * Knee;
                const double Height = (Shown[3][Key] * Ankle).GetLocation().Z;
                const double Wanted = Raised(Height, FloorCm);
                if (Wanted - Height >= 1e-4)
                {
                    Lift[Key] = Wanted - Height;
                    const double Before = KneeAngle(Upper, Knee, Ankle);
                    const FVector Pole = Knee.GetLocation() + (Knee.GetLocation() - (Upper.GetLocation() + Ankle.GetLocation()) * .5) * 2.;
                    AnimationCore::SolveTwoBoneIK(Upper, Knee, Ankle, Pole, Ankle.GetLocation() + FVector(0., 0., Lift[Key]), false, 1., 1.);
                    WorstKnee = FMath::Max(WorstKnee, FMath::Abs(KneeAngle(Upper, Knee, Ankle) - Before));
                    Source[0][Key].SetRotation(Upper.GetRelativeTransform(Hip).GetRotation());
                    Source[1][Key].SetRotation(Knee.GetRelativeTransform(Upper).GetRotation());
                    Source[2][Key].SetRotation(Ankle.GetRelativeTransform(Knee).GetRotation());
                    ++Changed[Side];
                    MaxLift[Side] = FMath::Max(MaxLift[Side], Lift[Key]);
                }

                FTransform Toes = Shown[3][Key] * Ankle;
                const FVector Arm = Toes.TransformPosition(ToeTip) - Toes.GetLocation();
                const double Reach = Arm.Size();
                const FVector Flat = FVector(Arm.X, Arm.Y, 0.).GetSafeNormal();
                const double TipHeight = Toes.GetLocation().Z + Arm.Z;
                const double TipWanted = Raised(TipHeight, ToeFloorCm);
                if (TipWanted - TipHeight >= 1e-4 && Reach > 1. && !Flat.IsNearlyZero())
                {
                    const double Rise = FMath::Clamp((TipWanted - Toes.GetLocation().Z) / Reach, -1., 1.);
                    const FVector Lifted = Flat * FMath::Sqrt(1. - Rise * Rise) + FVector(0., 0., Rise);
                    const FQuat Bend = FQuat::FindBetweenNormals(Arm / Reach, Lifted);
                    Toes.SetRotation(Bend * Toes.GetRotation());
                    Source[3][Key].SetRotation(Toes.GetRelativeTransform(Ankle).GetRotation());
                    ++Bent[Side];
                    MaxBend[Side] = FMath::Max(MaxBend[Side], FMath::RadiansToDegrees(Bend.GetAngle()));
                }
            }
            if (!Changed[Side] && !Bent[Side]) continue;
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
            for (int32 Bone = 0; Bone < 4; ++Bone)
                if ((Bone < 3 ? Changed[Side] : Bent[Side]) && !Store(Names[Bone], Source[Bone]))
                    return FString::Printf(TEXT("Could not write track %s"), *Names[Bone].ToString());
            if (Changed[Side] && Model->IsValidBoneTrackName(IkName))
            {
                TArray<FTransform> Ik;
                Model->GetBoneTrackTransforms(IkName, Ik);
                if (Ik.Num() == Keys)
                {
                    for (int32 Key = 0; Key < Keys; ++Key) Ik[Key].AddToTranslation(FVector(0., 0., Lift[Key]));
                    Store(IkName, Ik);
                }
            }
        }
    }
    if (Changed[0] || Changed[1] || Bent[0] || Bent[1]) Sequence->MarkPackageDirty();
    return FString::Printf(TEXT("OK left_keys=%d left_max_cm=%.3f right_keys=%d right_max_cm=%.3f knee_deg=%.2f ")
        TEXT("left_toe_keys=%d left_toe_deg=%.2f right_toe_keys=%d right_toe_deg=%.2f"),
        Changed[0], MaxLift[0], Changed[1], MaxLift[1], WorstKnee, Bent[0], MaxBend[0], Bent[1], MaxBend[1]);
#else
    return TEXT("Requires Editor");
#endif
}

FString UPalmMotionAuthoring::Compress(UAnimSequence* Sequence)
{
#if WITH_EDITOR
    if (!Sequence || !Sequence->GetSkeleton()) return TEXT("Invalid sequence");
    Sequence->CacheDerivedDataForCurrentPlatform();
    Sequence->WaitOnExistingCompression(true);
    const bool bValid = Sequence->IsCompressedDataValid();
    return FString::Printf(TEXT("%s compressed_bytes=%d raw_bytes=%lld sampled_keys=%d settings=%s"), bValid ? TEXT("OK") : TEXT("INVALID"),
        bValid ? Sequence->GetApproxCompressedSize() : 0, Sequence->GetApproxRawSize(), Sequence->GetNumberOfSampledKeys(),
        *GetNameSafe(Sequence->BoneCompressionSettings));
#else
    return TEXT("Requires Editor");
#endif
}
