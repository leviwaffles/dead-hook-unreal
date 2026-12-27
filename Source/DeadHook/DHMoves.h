#pragma once
#include "CoreMinimal.h"
#include "DHMoves.generated.h"
class UAnimSequence; class USkeletalMeshComponent;

/** Stand, walk, run and sit, blended by how fast somebody goes. */
USTRUCT()
struct FDHMoves
{
	GENERATED_BODY()
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Anims;
	float Weight[4] = { 1.f, 0.f, 0.f, 0.f }, At[4] = {};
	void Load(USkeletalMeshComponent* Mesh, const FString& Who, bool bWoman);
	void Step(USkeletalMeshComponent* Mesh, float Dt, float Speed, bool bSit);
};
