#pragma once
#include "GameFramework/Actor.h"
#include "DHInstances.generated.h"
class UInstancedStaticMeshComponent;

/** Many copies of one mesh (windows, bags, lamps), placed by the editor script. */
UCLASS()
class ADHInstances : public AActor
{
	GENERATED_BODY()
public:
	ADHInstances();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dead Hook") TObjectPtr<UInstancedStaticMeshComponent> Mesh;
	/** Custom holds PerInstance numbers for every copy, one after the other. */
	UFUNCTION(BlueprintCallable, Category = "Dead Hook") void Fill(UStaticMesh* What, const TArray<FTransform>& At, const TArray<float>& Custom, int32 PerInstance, bool bSolid, bool bShadow);
};
