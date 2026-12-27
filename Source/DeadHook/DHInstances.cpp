#include "DHInstances.h"
#include "Components/InstancedStaticMeshComponent.h"

ADHInstances::ADHInstances()
{
	Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Mesh")); RootComponent = Mesh; Mesh->SetMobility(EComponentMobility::Static);
}

void ADHInstances::Fill(UStaticMesh* What, const TArray<FTransform>& At, const TArray<float>& Custom, int32 PerInstance, bool bSolid, bool bShadow)
{
	Modify(); Mesh->ClearInstances(); Mesh->SetStaticMesh(What); Mesh->SetNumCustomDataFloats(PerInstance); Mesh->SetCastShadow(bShadow);
	Mesh->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); Mesh->AddInstances(At, false, true);
	for (int32 I = 0; I < At.Num() && PerInstance > 0; I++) Mesh->SetCustomData(I, MakeArrayView(Custom.GetData() + I * PerInstance, PerInstance), false);
	Mesh->MarkRenderStateDirty();
}
