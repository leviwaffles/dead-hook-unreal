#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DHRoofs.generated.h"
class ADHNick; class ADHPerson;

/** Up on the roofs: who is there at night, the rope over the edge, and the police who take the stairs. */
UCLASS()
class ADHRoofs : public AActor
{
	GENERATED_BODY()
public:
	ADHRoofs(); static ADHRoofs* Get(const UObject* On); virtual void Tick(float Dt) override; void Offers(ADHNick* N, TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F);
	/** On a roof, a fire escape or a ladder, and not at home. */
	bool High() const; FVector Top(bool bFar = false) const; int32 Waves = 0; bool Lowering() const { return Down.IsValid(); }
	/** A bare bulb on a pipe, so that one sees who is up there. */ void Bulb(const FVector& Foot); UPROPERTY() TArray<TObjectPtr<class USceneComponent>> Bulbs;
	UPROPERTY() TArray<TObjectPtr<ADHPerson>> Folk; UPROPERTY() TArray<TObjectPtr<ADHPerson>> Cops;
private:
	struct FWho { FString Kind; FVector At; float Said = 0.f; bool bHeld = false; }; TMap<TWeakObjectPtr<ADHPerson>, FWho> Who; FIntPoint Cell = FIntPoint(9999, 9999); float Look = 0.f, Hunted = 0.f, Every = 0.f, SaidCd = 0.f, T = 0.f, Long = 1.f; bool Edge(FVector& Over, FVector& Low) const; void Put(ADHNick* N); void Clear(); bool Flat(const FVector& Near, FVector& Out) const; void Folks();
	TWeakObjectPtr<ADHPerson> Down; FVector A = FVector(0), Z = FVector(0); UPROPERTY() TObjectPtr<class UStaticMeshComponent> Rope;
};
