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
};
