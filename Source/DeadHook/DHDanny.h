#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHBus.h"
#include "DHWay.h"
#include "DHDanny.generated.h"
class ADHCar; class ADHNick; class ADHPerson; struct FDHOffer; struct FDHSheet;

/** Danny in Free Roam, the way he was in the original: his page, his list of work, how good he gets at it, riding along and tying people up. New: he can work out of the bus, and then the bus is home. */
UCLASS()
class UDHDanny : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHDanny* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHDanny, STATGROUP_Tickables); }
	void Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F);
	/** Pages. */ void Page(const FString& News = TEXT("")); void Hire();
	bool Hired() const; bool Along() const; /** The bus is home for now. */ bool Base() const; void SetBase(bool bOn); void Come(bool bOn);
	/** The player was beaten or arrested: where he comes to. False: at the garage. */ bool Home(ADHNick* N); void Over();
	/** The line in the corner of the screen while he is at it. */ FString Status() const;
	struct FJob { FString Do, Name, Tint; TWeakObjectPtr<ADHCar> Car; bool bAsk = false, bRedo = false; }; TArray<FJob> List; bool Add(const FString& What, ADHCar* V = nullptr, const FString& Tint = TEXT(""), bool bAsk = false); bool Queued(const FString& What, const ADHCar* V) const;
	int32 Bench() const { return Num(TEXT("parts")); } int32& P(const FString& K) const; int32 Num(const FString& K) const; int32 Level(const FString& Sort) const; TArray<ADHCar*> Cars() const; FString WhyNot(const FJob& J) const; float Rush = 1.f; /** What is written down about his list with a car. */ void Note(); FString Doing() const { return Now; }
	friend class ADHNick;
private:
	struct FStep { FVector At = FVector(0); float Long = 1.f; bool bLow = false; TFunction<void()> Do; /** Out of the world for as long as it takes. */ bool bGone = false; };
	ADHPerson* Man() const; class ADHCity* C() const; class UDHState* S() const; class ADHStory* Y() const; class ADHKeep* K() const; class UDHGarage* G() const; ADHBus* B() const; void Say(const TCHAR* Key); void Shout(const FString& T); void Tell(const FString& T);
	FVector Post() const; FVector Gate() const; FVector BenchAt() const; bool Here(const ADHCar* V) const; bool AtHome(const FVector& P) const; int32 SpaceOf(const ADHCar* V) const; static FVector Space(int32 I); static float SpaceYaw(int32 I); int32 FreeSpace() const; FString Where(const ADHCar* V) const; FString Dear(const ADHCar* V) const; int32 FixCost(const ADHCar* V) const; FString ShipNo(const ADHCar* V) const; int32 Basket(int32& Food, TMap<FString, int32>& Rounds) const; int32 Hungry() const; TArray<ADHCar*> Lost() const; float Pace(const FString& Sort) const; void Learn(const FString& Sort); static FString Words(const FJob& J); static FString SortOf(const FString& Do);
	void Put(const FVector& At, float Yaw); bool Walk(ADHPerson* D, const FVector& To, float Speed, float Dt, double R = 75.); void Follow(ADHPerson* D, ADHNick* N, float Dt); ADHPerson* Target(ADHPerson* D, ADHNick* N) const; /** Somebody who lies in a car that stands by the bus. */ ADHPerson* Stacked(ADHPerson* D, ADHNick* N); /** The car he is emptying; the last one he said something about. */ TWeakObjectPtr<ADHCar> From, Spoke; int32 PlaceFor(ADHPerson* X) const; bool Haul(ADHPerson* D, ADHNick* N, float Dt); void Drop(); void Low(ADHPerson* D, bool bOn);
	void Work(ADHPerson* D, float Dt); bool Next(); void Plan(FJob& J); void End(bool bGood = true); void Pause(); void Orders(); void Pieces(FJob& J); void Bring(ADHCar* V); void Restore(); void Spray(ADHCar* V, const FLinearColor& Q); void Forget(ADHCar* V);
	void ListPage(); void ChopPage(); void SurePage(TWeakObjectPtr<ADHCar> V); void CarPage(); void OnePage(TWeakObjectPtr<ADHCar> V); void PaintPage(TWeakObjectPtr<ADHCar> V); void FetchPage(); void ShopPage(); void OrdersPage(); void LevelPage(); void DrivePage(); void WorkRows(FDHSheet& Q); void Show(FDHSheet& Q, bool bBack = true);
	TArray<FStep> Steps; float T = 0.f, Slow = 0.f, Rest = 4.f, DownT = 0.f; bool bActing = false, bAway = false, bPut = false; FString Now, NowWhat; FVector AwayAt = FVector(0);
	TWeakObjectPtr<ADHPerson> Victim; int32 Stage = 0, To = 0; float VicT = 0.f, VicAge = 0.f; TWeakObjectPtr<ADHCar> Came, Full, NoSeat; TMap<TWeakObjectPtr<ADHPerson>, float> Lain;
	/** Where the player has walked: through whichever door he took. */ TArray<FVector> Trail; TArray<FVector> Way; /** Round whatever stands between him and the next of those. */ FDHWay Round; FVector RoundTo = FVector(1e9); int32 Tries = 0, Jumps = 0; /** He is at the bus, on his feet or in the seat, with nothing else in his hands. */ public: bool ByBus() const; /** Everybody in the back of the bus is given back, one after the other. */ void GiveBus(); private: bool InBus(int32 Id) const; /** He opened the car himself. */ bool bLid = false; FVector WayTo = FVector(1e9); double Near = 1e9; float Late = 0.f, Chase = 0.f, Again = 0.f; TSet<int32> Picked; TArray<int32> Send; float SendT = 0.f; TMap<FString, FString> Told;
	/** People are being loaded, or were a moment ago. */ float Helping = 0.f; FVector HangAt = FVector(0); float Hang = 0.f; bool bBegun = false; UPROPERTY() TObjectPtr<ADHCar> Spare; /** Near enough to the yard for Danny to take it. */ bool SpareHere() const;
public:
	/** The second truck stands with the bus: that is the one, and no other waits at the yard. */ void Second(ADHCar* V); ADHCar* SecondTruck() const { return Spare; } /** Somebody else is walked out of the bus right after this one. */ bool MoreFromBus() const;
private:
};
