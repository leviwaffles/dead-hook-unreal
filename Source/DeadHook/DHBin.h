#pragma once
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "DHBin.generated.h"
class ADHNick; class ADHPerson; class ADHPiece; class ADHThing; class UBoxComponent; class UStaticMeshComponent; struct FDHOffer;

/** What people can be thrown into that isn't a car: a dumpster with two lids, or the flat wagon of the garage, which is a dumpster without lids that he can pull. In its own space X is ahead, Y to the right. */
UCLASS()
class ADHBin : public AActor
{
	GENERATED_BODY()
public:
	ADHBin(); virtual void Tick(float Dt) override; bool bWagon = false, bOpen = true, /** One lid is open until somebody touches them. */ bTouched = false; float Up[2] = { 0.f, 1.f };
	TArray<ADHPerson*> In() const; TArray<ADHThing*> Things() const; int32 Load() const { return In().Num(); } /** Whether anyone could see what lies in it. */ bool Shown() const { return bWagon || Up[0] + Up[1] > .02f; } void Swing(bool bOn);
	/** A dumpster goes with the piece of the city it stands in, and with whoever is in it. */ TWeakObjectPtr<ADHPiece> Of; void Lids(ADHPiece* P); void Empty();
	// the wagon
	void Build(); void Take(const ADHNick* N); void LetGo(); void GoHome(); bool bHeld = false; double Front = 1.; static constexpr double Hw = .75, Hl = .86, Deck = .44; /** How far from its edge, in metres; and which end of it that is. */ double Gap(const FVector& P, double* End = nullptr) const;
private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flaps; void Pose(); UPROPERTY() TObjectPtr<UBoxComponent> Solid; UPROPERTY() TArray<TObjectPtr<USceneComponent>> Wheels; UPROPERTY() TObjectPtr<USceneComponent> Tongue; float Stuck = 0.f, Rolled = 0.f; bool bPast = false;
	bool Free(const FTransform& T) const; void Follow(ADHNick* N, float Dt); void Settle(float Dt);
};

/** Puts lids on the dumpsters round Nick, keeps the wagon, and says what the keys do with them. */
UCLASS()
class UDHBins : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHBins* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHBins, STATGROUP_Tickables); }
	UPROPERTY() TArray<TObjectPtr<ADHBin>> All; UPROPERTY() TObjectPtr<ADHBin> Wagon; bool Pulling() const { return IsValid(Wagon) && Wagon->bHeld; } /** How fast he walks with it. */ float Slow() const;
	ADHBin* Near(const FVector& P, double Within, const FVector* Ahead = nullptr) const; void Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F); /** Somebody thrown came down in an open one. */ bool Caught(ADHPerson* P, const FVector& At, const FVector& V);
private:
	float Look = 0.f;
};
