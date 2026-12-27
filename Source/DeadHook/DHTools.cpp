#include "DHTools.h"
#include "Animation/Skeleton.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "PhysicsEngine/BodySetup.h"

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
