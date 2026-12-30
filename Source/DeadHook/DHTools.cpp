#include "DHTools.h"
#include "Animation/Skeleton.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Engine/SkeletalMesh.h"

bool UDHTools::Dress(UStaticMesh* Mesh, const TArray<UMaterialInterface*>& Materials, bool bExactCollision)
{
	if (!Mesh) return false;
	bool bChanged = false; TArray<FStaticMaterial> Slots = Mesh->GetStaticMaterials();
	for (int32 I = 0; I < Slots.Num() && I < Materials.Num(); I++) if (Slots[I].MaterialInterface != Materials[I]) { Slots[I].MaterialInterface = Materials[I]; bChanged = true; }
	if (bChanged) Mesh->SetStaticMaterials(Slots);
	UBodySetup* Body = Mesh->GetBodySetup(); const ECollisionTraceFlag Want = bExactCollision ? CTF_UseComplexAsSimple : CTF_UseDefault;
	if (Body && Body->CollisionTraceFlag != Want) { Body->CollisionTraceFlag = Want; bChanged = true; }
	if (bChanged) Mesh->MarkPackageDirty();
	return bChanged;
}

int32 UDHTools::KeepBones(USkeleton* S)
{
	int32 N = 0;
#if WITH_EDITOR
	if (!S) return 0; const FReferenceSkeleton& R = S->GetReferenceSkeleton(); N = R.GetNum();
	for (int32 I = 0; I < N; I++) { const FString B = R.GetBoneName(I).ToString(); S->SetBoneTranslationRetargetingMode(I, I == 0 || B.EndsWith(TEXT("Pelvis")) || B == TEXT("Bip01") ? EBoneTranslationRetargetingMode::AnimationScaled : EBoneTranslationRetargetingMode::Skeleton); }
	S->MarkPackageDirty();
#endif
	return N;
}

int32 UDHTools::Limber(USkeletalMesh* Mesh)
{
	int32 N = 0;
#if WITH_EDITOR
	UPhysicsAsset* A = Mesh ? Mesh->GetPhysicsAsset() : nullptr; if (!A) return 0; const FReferenceSkeleton& R = Mesh->GetRefSkeleton(); const TArray<FTransform>& L = R.GetRefBonePose(); TArray<FTransform> G; for (int32 I = 0; I < L.Num(); I++) G.Add(R.GetParentIndex(I) < 0 ? L[I] : L[I] * G[R.GetParentIndex(I)]);
	auto At = [&](const FString& B) { const int32 I = R.FindBoneIndex(*B); return I < 0 ? FTransform::Identity : G[I]; }; A->Modify();
	for (const TCHAR* S : { TEXT("Bip01-L-"), TEXT("Bip01-R-") }) // the lower arms the importer left out
	{
		const FName Fore(*(FString(S) + TEXT("Forearm"))), Hand(*(FString(S) + TEXT("Hand"))), Upper(*(FString(S) + TEXT("UpperArm"))); if (A->FindBodyIndex(Fore) != INDEX_NONE || R.FindBoneIndex(Fore) < 0) continue; const FTransform F = At(Fore.ToString()), H = At(Hand.ToString()); const FVector To = F.InverseTransformPosition(H.GetLocation());
		USkeletalBodySetup* B = NewObject<USkeletalBodySetup>(A, NAME_None, RF_Transactional); B->BoneName = Fore; B->CollisionTraceFlag = CTF_UseSimpleAsComplex; FKSphylElem E; E.Radius = 4.6f; E.Length = To.Size() - 6.; E.Center = To * .5; E.Rotation = FRotationMatrix::MakeFromZ(To).Rotator(); B->AggGeom.SphylElems.Add(E); A->SkeletalBodySetups.Add(B);
		if (const int32 Ui = A->FindBodyIndex(Upper); Ui != INDEX_NONE) { FKAggregateGeom& Ag = A->SkeletalBodySetups[Ui]->AggGeom; Ag.EmptyElements(); const FVector Tu = At(Upper.ToString()).InverseTransformPosition(F.GetLocation()); FKSphylElem U; U.Radius = 5.6f; U.Length = Tu.Size() - 6.; U.Center = Tu * .5; U.Rotation = FRotationMatrix::MakeFromZ(Tu).Rotator(); Ag.SphylElems.Add(U); }
		for (UPhysicsConstraintTemplate* C : A->ConstraintSetup) if (C && C->DefaultInstance.ConstraintBone1 == Hand) C->DefaultInstance.ConstraintBone2 = Fore; UPhysicsConstraintTemplate* C = NewObject<UPhysicsConstraintTemplate>(A, NAME_None, RF_Transactional); C->DefaultInstance.JointName = C->DefaultInstance.ConstraintBone1 = Fore; C->DefaultInstance.ConstraintBone2 = Upper; A->ConstraintSetup.Add(C);
	}
	struct FBend { const TCHAR* Bone; const TCHAR* End; /** 1: bends ahead, -1: back. */ int32 Way; float Mid, Bow, Side, Twist; };
	static const FBend Bends[] = { { TEXT("Spine"), nullptr, 1, 10, 24, 14, 10 }, { TEXT("Spine1"), nullptr, 1, 8, 20, 14, 10 }, { TEXT("Spine2"), nullptr, 1, 8, 20, 14, 12 }, { TEXT("Neck"), nullptr, 1, 5, 25, 20, 25 }, { TEXT("Head"), nullptr, 1, 5, 28, 22, 30 }, { TEXT("UpperArm"), TEXT("Forearm"), 1, 15, 88, 88, 45 }, { TEXT("Forearm"), TEXT("Hand"), 1, 66, 68, 6, 30 }, { TEXT("Hand"), nullptr, 1, 0, 45, 30, 15 }, { TEXT("Thigh"), TEXT("Calf"), 1, 42, 60, 30, 20 }, { TEXT("Calf"), TEXT("Foot"), -1, 64, 66, 5, 6 }, { TEXT("Foot"), nullptr, 1, 0, 30, 15, 12 } };
	for (UPhysicsConstraintTemplate* C : A->ConstraintSetup)
	{
		FConstraintInstance& I = C->DefaultInstance; const FString Nm = I.ConstraintBone1.ToString(); for (const FBend& B : Bends) if (Nm.EndsWith(FString(TEXT("-")) + B.Bone))
		{
			const FTransform K = At(Nm), Pr = At(I.ConstraintBone2.ToString()); FVector X = K.GetUnitAxis(EAxis::X); if (B.End) X = (At(Nm.LeftChop(FCString::Strlen(B.Bone)) + B.End).GetLocation() - K.GetLocation()).GetSafeNormal(); else if (!Nm.EndsWith(TEXT("Hand")) && !Nm.EndsWith(TEXT("Foot"))) X = FVector(0, 0, 1);
			FVector Hinge = FVector::CrossProduct(X, FVector(0, 1, 0) * B.Way); if (Hinge.Size() < .2) Hinge = FVector(-1, 0, 0) * B.Way; Hinge.Normalize(); const FQuat Q = FRotationMatrix::MakeFromXZ(X, Hinge).ToQuat(), Q2 = FQuat(Hinge, FMath::DegreesToRadians(B.Mid)) * Q; // the middle of what it can do, turned the way it bends
			I.SetRefFrame(EConstraintFrame::Frame1, FTransform(Q, K.GetLocation()).GetRelativeTransform(K)); I.SetRefFrame(EConstraintFrame::Frame2, FTransform(Q2, K.GetLocation()).GetRelativeTransform(Pr));
			I.SetAngularSwing1Limit(ACM_Limited, B.Bow); I.SetAngularSwing2Limit(ACM_Limited, B.Side); I.SetAngularTwistLimit(ACM_Limited, B.Twist); I.ProfileInstance.ConeLimit.bSoftConstraint = false; I.ProfileInstance.TwistLimit.bSoftConstraint = false; I.SetDisableCollision(true); C->SetDefaultProfile(I); N++; break;
		}
	}
	for (USkeletalBodySetup* B : A->SkeletalBodySetups) { B->DefaultInstance.AngularDamping = 1.1f; B->DefaultInstance.LinearDamping = .12f; B->InvalidatePhysicsData(); B->CreatePhysicsMeshes(); }
	A->UpdateBodySetupIndexMap(); A->UpdateBoundsBodiesArray(); A->MarkPackageDirty();
#endif
	return N;
}
