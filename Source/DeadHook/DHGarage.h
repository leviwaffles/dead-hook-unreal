#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHGarage.generated.h"
class ADHCar; class ADHNick; class ADHPerson; class ADHThing;

/** The warehouse on Mercer that Nick can buy: what is built in it, the cars that stand there, Danny; the bench at the yard; and the shops. */
UCLASS()
class UDHGarage : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	/** The safe: the same one wherever it is opened. */ static void Safe(const UObject* On); static UDHGarage* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHGarage, STATGROUP_Tickables); } virtual bool ShouldCreateSubsystem(UObject* O) const override { return Super::ShouldCreateSubsystem(O); }
	static FVector At(double U, double V, double Z = .03) { return FVector(42.2 - U, -4. + V, Z) * 100.; }
	void Offers(ADHNick* N, TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F); void Dress(); void Refit(ADHCar* Truck);
	struct FRow { FString Id, Name, What; int32 Cost = 0, Level = 0, Most = 1; bool bTruck = false; FString Why; }; void Rows(TArray<FRow>& Out, bool bTruck) const; bool Buy(const FRow& R);
	/** Which page the player asked for: upgrades, truck, cars, jobs. */
	FString Page; UPROPERTY() TArray<TObjectPtr<ADHCar>> Kept; UPROPERTY() TObjectPtr<ADHPerson> Danny; float Lift = 0.f, LiftWant = 0.f; int32 Rolls = 0; ADHPerson* Clerk(int32 I) const { return Clerks.IsValidIndex(I) ? Clerks[I].Get() : nullptr; } /** Somebody else behind that counter, when the old one is gone. */ void NewClerk(int32 I); static constexpr int32 Most = 40; void KeepCar(ADHCar* C); void Hang(); void SellCar(int32 I); void CallCar(int32 I); void Apart(ADHCar* V);
private:
	bool bUp = false; float Slow = 0.f, Earn = 0.f; UPROPERTY() TObjectPtr<class ADHPiece> Plate; UPROPERTY() TArray<TObjectPtr<ADHPerson>> Clerks; UPROPERTY() TArray<TObjectPtr<AActor>> Hung; TSet<FString> Rooms; float WasLift = 0.f;
};
