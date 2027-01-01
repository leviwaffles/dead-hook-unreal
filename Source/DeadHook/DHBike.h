#pragma once
#include "DHCar.h"
#include "DHBike.generated.h"

/** A motorcycle. A car to everybody who asks for one, but it has two wheels in line, is held up by its own speed, turns by leaning,
 *  and lies down on its side when it is asked for too much. Whoever sits on it comes off then. */
UCLASS()
class ADHBike : public ADHCar
{
	GENERATED_BODY()
public:
	ADHBike(); static bool Is(const FString& What); static FLinearColor PaintOf(const FString& What, uint32 Pick);
	virtual void Tick(float Dt) override; virtual void Show() override; virtual void Drive(float Dt) override; virtual void Sounds(float Dt) override; virtual void Lamps(float BrakeNow) override; virtual void PoliceKit() override; virtual void Configure(const FString& What, FLinearColor Colour, float HowOld, float HowDirty, bool bLaw) override;
	virtual float Lock() const override; virtual USceneComponent* SeatOn() const override; virtual FVector SeatAt(int32 Seat) const override; virtual bool IsBike() const override { return true; }
	/** Over it goes: 1 to the right, -1 to the left. */
	void GoDown(float Way, const FVector& Before); void PickUp(); bool bFallen = false; bool Loud() const { return Sort == TEXT("hog") || Sort == TEXT("scream"); }
	/** Radians, to the right; the front wheel in the air, 0..1; a foot on the ground, 0..1. */
	float Lean = 0.f, Lift = 0.f, Foot = 1.f, Rpm = .13f; int32 GearNow = 1; FString Sort;
	/** In the back of a truck or a van: which one, how far in, and the ways in and out. */
	UPROPERTY() TObjectPtr<ADHCar> Aboard; float Rolled = 0.f; bool Room(ADHCar* V, FTransform& At) const; ADHCar* TruckAhead() const; /** bThere: it stood in there already, so nobody opens a door for it. */ void RollIn(ADHCar* V, bool bThere = false); /** The doors at the back shut again behind it. */ void ShutBack(ADHCar* V, float After); void RollOut(); static void Offers(class ADHNick* N, TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F);
	/** Where somebody lies who was put across the back, in the space of what leans. */
	FTransform Across() const;
private:
	bool bIn = false; void Riding_(float Dt); FTransform Stood, RolledFrom; UPROPERTY() TObjectPtr<USceneComponent> Sway; UPROPERTY() TObjectPtr<USceneComponent> Rake; UPROPERTY() TObjectPtr<USceneComponent> Front; UPROPERTY() TObjectPtr<UStaticMeshComponent> Stand; UPROPERTY() TObjectPtr<UStaticMesh> BackMesh; UPROPERTY() TObjectPtr<UStaticMesh> StandMesh; UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Runs;
	void Pose(float Dt); void Riding(struct FDHMoves& M, int32 Seat); void Gearbox(float Dt, bool bOn); void Pop(float Loudly); float Hold() const; bool bBanked = false; float Slick() const; FVector Grip(float S) const;
	FVector RakeAt = FVector(0, .84, -.5), FrontAt = FVector(0, -.6, 0), Pillion = FVector(0, .8, .6), Grips = FVector(.3, 1., 0.), Pegs = FVector(.25, .35, 0.), Pegs2 = FVector(.25, .4, .4); float RakeBy = .5f, Tyre = 1.f, Quick = 5.f, Stoop = 0.f, Hurtful = 1.f;
	float Bar = 0.f, Slide = 0.f, Lose = 0.f, Alone = 0.f, SpinF = 0.f, SpinB = 0.f, Out = 1.f, Shifting = 0.f, Load = 0.f, GasWas = 0.f, PopIn = 0.f, FellAt = 0.f, FellWay = 1.f, Bobbing = 0.f, YawRate = 0.f, YawWas = 0.f; int32 PopsLeft = 0, GearWas = 1; FVector Was = FVector(0);
};
