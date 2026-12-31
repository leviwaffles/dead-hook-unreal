#pragma once
#include "GameFramework/Actor.h"
#include "DHThing.generated.h"
class ADHBin; class ADHCar; class UStaticMeshComponent;

/** Something loose that Nick can carry, drop and put into a car. */
UCLASS()
class ADHThing : public AActor
{
	GENERATED_BODY()
public:
	ADHThing(); virtual void Tick(float Dt) override; static ADHThing* Make(const UObject* On, const FString& Id, const FString& Title, const FVector& At);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh; UPROPERTY() TObjectPtr<ADHCar> LiesIn; UPROPERTY() TObjectPtr<ADHBin> Bin; /** Where it lies in there: right, how high it reaches, back; half its width and length. */ FVector Lay = FVector(0); FVector2D Foot = FVector2D(0); bool bPlaced = false, bBed = false, bAcross = false; bool Dump(ADHBin* B); FString Id, Title, Goods; bool bHeld = false, bPuppet = false; uint32 Net = 0; int32 Worth = 0;
	void Hold(USceneComponent* By); void Let(const FVector& At, const FVector& V); void Stow(ADHCar* C);
};
