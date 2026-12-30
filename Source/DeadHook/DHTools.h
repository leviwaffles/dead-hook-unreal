#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DHTools.generated.h"
class UStaticMesh; class UMaterialInterface;

/** Helpers for the editor scripts. */
UCLASS()
class UDHTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Sets every material and the collision kind in one go. The editor's own calls rebuild the whole mesh after each change. True when something changed. */
	UFUNCTION(BlueprintCallable, Category = "Dead Hook") static bool Dress(UStaticMesh* Mesh, const TArray<UMaterialInterface*>& Materials, bool bExactCollision);
	/** Bones keep the length each person has; only the hips follow the animation, scaled. */
	UFUNCTION(BlueprintCallable, Category = "Dead Hook") static int32 KeepBones(class USkeleton* Skeleton);
	/** The joints of a body that falls: knees and elbows bend one way only, and the lower arms are there at all. */
	UFUNCTION(BlueprintCallable, Category = "Dead Hook") static int32 Limber(class USkeletalMesh* Mesh);
};
