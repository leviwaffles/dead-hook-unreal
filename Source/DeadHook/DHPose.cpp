#include "DHPose.h"
#include "Animation/AnimNodeBase.h"
#include "BonePose.h"
#include "TwoBoneIK.h"

void FDHPoseProxy::PreUpdate(UAnimInstance* In, float Dt) { FAnimSequencerInstanceProxy::PreUpdate(In, Dt); Pose = CastChecked<UDHPoseAnim>(In)->Pose; }
bool FDHPoseProxy::Evaluate(FPoseContext& Out)
{
	const bool bOk = FAnimSequencerInstanceProxy::Evaluate(Out); if (Pose.Lie.IsValid()) { const FBoneContainer& Bc = Out.Pose.GetBoneContainer(); for (const FCompactPoseBoneIndex I : Out.Pose.ForEachBoneIndex()) { const int32 M = Bc.MakeMeshPoseIndex(I).GetInt(); if (Pose.Lie->IsValidIndex(M)) Out.Pose[I] = (*Pose.Lie)[M]; } return true; } if (Pose.Pin < .01f && Pose.Stand < .01f && Pose.WF < .01f && Pose.WL < .01f && Pose.WR < .01f && FMath::Abs(Pose.Twist) + FMath::Abs(Pose.Lean) + FMath::Abs(Pose.Tilt) < .01f) return bOk;
	const FBoneContainer& B = Out.Pose.GetBoneContainer(); auto Bone = [&](const TCHAR* N) { const int32 I = B.GetPoseBoneIndexForBoneName(FName(N)); return I == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : B.MakeCompactPoseIndex(FMeshPoseBoneIndex(I)); };
	FCSPose<FCompactPose> C; C.InitPose(Out.Pose); TArray<FBoneTransform> T; const FCompactPoseBoneIndex Sp = Bone(TEXT("Bip01-Spine1"));
	if (const FCompactPoseBoneIndex Pv = Bone(TEXT("Bip01-Pelvis")); Pose.Pin > .01f && Pv.IsValid()) { FTransform X = C.GetComponentSpaceTransform(Pv); FVector Q = X.GetLocation(); Q.Y *= 1. - Pose.Pin; Q.X = FMath::Lerp(Q.X, FMath::Clamp(Q.X, -4., 4.), double(Pose.Pin)); X.SetLocation(Q); T.Add(FBoneTransform(Pv, X)); C.LocalBlendCSBoneTransforms(T, 1.f); T.Reset(); } // the recorded steps go nowhere: he does that himself
	if (const FCompactPoseBoneIndex Pv = Bone(TEXT("Bip01-Pelvis")); Pose.Stand > .01f && Pv.IsValid()) { FTransform X = C.GetComponentSpaceTransform(Pv); X.AddToTranslation(FVector(-Pose.Hips.X, Pose.Hips.Z, Pose.Hips.Y) * 100. * Pose.Stand); X.SetRotation((FQuat(FVector(0, 0, 1), Pose.HipTurn * Pose.Stand) * X.GetRotation()).GetNormalized()); T.Add(FBoneTransform(Pv, X)); C.LocalBlendCSBoneTransforms(T, 1.f); T.Reset(); }
	if (Sp.IsValid()) { FTransform X = C.GetComponentSpaceTransform(Sp); X.SetRotation((FQuat(FVector(0, 0, 1), -Pose.Twist) * FQuat(FVector(-1, 0, 0), Pose.Lean) * FQuat(FVector(0, 1, 0), Pose.Tilt) * X.GetRotation()).GetNormalized()); T.Add(FBoneTransform(Sp, X)); C.LocalBlendCSBoneTransforms(T, 1.f); }
	for (int32 I = 0; I < 2; I++)
	{
		const float W = I ? Pose.WR : Pose.WL; if (W < .01f) continue; const FCompactPoseBoneIndex U = Bone(I ? TEXT("Bip01-R-UpperArm") : TEXT("Bip01-L-UpperArm")), F = Bone(I ? TEXT("Bip01-R-Forearm") : TEXT("Bip01-L-Forearm")), H = Bone(I ? TEXT("Bip01-R-Hand") : TEXT("Bip01-L-Hand")); if (!U.IsValid() || !F.IsValid() || !H.IsValid()) continue;
		FTransform A = C.GetComponentSpaceTransform(U), M = C.GetComponentSpaceTransform(F), E = C.GetComponentSpaceTransform(H); const FVector P = I ? Pose.R : Pose.L, Goal(-P.X * 100., P.Z * 100., P.Y * 100.), Pole = (A.GetLocation() + Goal) * .5 + FVector(I ? -28. : 28., -14., -34.);
		const FQuat Wrist = M.GetRotation().Inverse() * E.GetRotation(); AnimationCore::SolveTwoBoneIK(A, M, E, Pole, Goal, Pose.Reach > 1.f, 1., Pose.Reach); E.SetRotation((M.GetRotation() * Wrist).GetNormalized()); // the hand goes on in line with the arm
		if (const FVector Al = I ? Pose.AlongR : Pose.AlongL, Th = I ? Pose.ThumbR : Pose.ThumbL; !Al.IsNearlyZero()) { auto Fg = [&](int32 G) { const FCompactPoseBoneIndex X = Bone(*FString::Printf(TEXT("Bip01-%s-Finger%d"), I ? TEXT("R") : TEXT("L"), G)); return X.IsValid() ? Out.Pose[X].GetTranslation() : FVector(1, 0, 0); }; const FVector F0 = Fg(2).GetSafeNormal(), U0 = Fg(1) - Fg(4); E.SetRotation((FRotationMatrix::MakeFromXZ(Al, Th).ToQuat() * FRotationMatrix::MakeFromXZ(F0, U0).ToQuat().Inverse()).GetNormalized()); }
	 T.Reset(); T.Add(FBoneTransform(U, A)); T.Add(FBoneTransform(F, M)); T.Add(FBoneTransform(H, E)); T.Sort([](const FBoneTransform& L, const FBoneTransform& R) { return L.BoneIndex < R.BoneIndex; }); C.LocalBlendCSBoneTransforms(T, W);
	}
	if (Pose.WF > .01f) for (int32 I = 0; I < 2; I++) // legs round a motorcycle: feet on the pegs, knees out and ahead
	{
		const FCompactPoseBoneIndex U = Bone(I ? TEXT("Bip01-R-Thigh") : TEXT("Bip01-L-Thigh")), F = Bone(I ? TEXT("Bip01-R-Calf") : TEXT("Bip01-L-Calf")), H = Bone(I ? TEXT("Bip01-R-Foot") : TEXT("Bip01-L-Foot")); if (!U.IsValid() || !F.IsValid() || !H.IsValid()) continue;
		FTransform A = C.GetComponentSpaceTransform(U), M = C.GetComponentSpaceTransform(F), E = C.GetComponentSpaceTransform(H); const FVector P = I ? Pose.FR : Pose.FL, Goal(-P.X * 100., P.Z * 100., P.Y * 100.), Pole = (A.GetLocation() + Goal) * .5 + (Pose.Stand > .01f ? FVector(I ? -9. : 9., 60., 8.) : FVector(I ? -14. : 14., 60., 26.));
		AnimationCore::SolveTwoBoneIK(A, M, E, Pole, Goal, false, 1., 1.); T.Reset(); T.Add(FBoneTransform(U, A)); T.Add(FBoneTransform(F, M)); T.Add(FBoneTransform(H, E)); T.Sort([](const FBoneTransform& L, const FBoneTransform& R) { return L.BoneIndex < R.BoneIndex; }); C.LocalBlendCSBoneTransforms(T, Pose.WF);
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(C), Out.Pose);
	for (int32 I = 0; I < 2; I++) if (const float Fi = I ? Pose.FistR : Pose.FistL; Fi > .01f) for (int32 G = 0; G < 5; G++) for (int32 J = 0; J < 3; J++)
	{
		const FName Nm(*FString::Printf(TEXT("Bip01-%s-Finger%d%s"), I ? TEXT("R") : TEXT("L"), G, J == 0 ? TEXT("") : J == 1 ? TEXT("1") : TEXT("2"))); const int32 Ix = B.GetPoseBoneIndexForBoneName(Nm); if (Ix == INDEX_NONE) continue; const FCompactPoseBoneIndex Cx = B.MakeCompactPoseIndex(FMeshPoseBoneIndex(Ix)); if (!Cx.IsValid()) continue; FTransform& Xf = Out.Pose[Cx]; Xf.SetRotation((Xf.GetRotation() * FQuat(FVector(0, 0, 1), (G ? -1.25f : -.45f) * Fi)).GetNormalized());
	}
	return bOk;
}
