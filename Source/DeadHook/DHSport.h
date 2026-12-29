#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHSport.generated.h"
class ADHCar; class ADHCity; class ADHNick; class ADHPerson; class ADHStory; class UDHState; struct FDHOffer;

/** Pastimes, as they were: the bag upstairs, racing for money or for the cup, the demolition derby, and what happens to people and cars in the harbor. */
UCLASS()
class UDHSport : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHSport* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHSport, STATGROUP_Tickables); }
	/** True when nothing else may be offered. */ bool Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F); TArray<FString> Status() const;
	/** A blow of Nick's; true when it lands on the bag. */ bool Punch(ADHNick* N, double Far, const FString& Blow, bool bHeavy, bool bShove, float Hard); int32 Row = 0;
	/** The five corners somebody picks on the map, and the route that is being driven. */ bool bPick = false; TArray<FIntPoint> Route; FIntPoint From = FIntPoint(0); bool Corner(FIntPoint C); static FVector2D Cross(FIntPoint C) { return FVector2D(66. + C.X * 132., 40. + C.Y * 80.); } TArray<FVector2D> Line() const;
	/** In a lent car nothing hurts him and nobody calls the police. */ bool Riding() const; void Hit(ADHCar* C, float Hard); bool Swimming() const { return bSwim; }
	enum EPhase { None, Open, Count, Run, Over }; EPhase Cup = None, Derby = None; int32 Won = 0; float Best = 0.f;
	void Begin(FIntPoint At, const TArray<FIntPoint>& Stops, bool bForMoney); void Enter(const FString& Kind); /** For tests. */ FString Tale() const;
	static bool Wet(const UObject* On, const FVector& P);
private:
	ADHCity* C() const; ADHNick* N() const; ADHStory* Y() const; UDHState* S() const; void Say(const FString& T);
	void Bag(float Dt); void Chalk(); void Shove(const FVector2D& V, float Turn); FVector2D Lean = FVector2D(0), Speed = FVector2D(0); float Twist = 0.f, Spin = 0.f, Since = 9.f, Bumped = 0.f; TWeakObjectPtr<class UStaticMeshComponent> BagC; FQuat BagQ = FQuat::Identity; TWeakObjectPtr<class UTextRenderComponent> Board; bool bBest = false;
	struct FRider { FString Name, Car; int32 Next = 0; double Gap = 0.; float Time = 0.f; bool bOut = false; TWeakObjectPtr<ADHCar> V; }; TArray<FRider> Riders; TArray<FVector2D> Stops; FVector2D Dir = FVector2D(1, 0); bool bMoney = false; float Till = 0.f, Clock = 0.f, Lost = 0.f, First = 0.f; int32 Told = 9; TArray<TWeakObjectPtr<ADHPerson>> Lads; FVector LadsAt = FVector(0);
	void Page(); void Times(); void Race(float Dt); void Grid(); void Finish(); void Stop(const FString& Why); int32 Place(int32 I) const; double Worth(const FRider& R) const; FVector Slot(int32 I) const; bool Spot(const FVector& P, FVector& At) const; void Folk(); static FString Words(float T); FString Key() const; static FString Named(FIntPoint C); TArray<FIntPoint> Some(FIntPoint At, int32 Num) const;
	struct FWreck { FString Name, Kind, Why; TWeakObjectPtr<ADHCar> V, Foe; TWeakObjectPtr<ADHPerson> Man; int32 Slot = 0, Place = 0, Hits = 0, By = -1; bool bMe = false, bOut = false; float Last = 0.f, Struck = -99.f, Frail = 1.f, Think = 0.f, Back = 0.f, Stuck = 0.f, Nerve = .8f, Late = 0.f; }; TArray<FWreck> List; float DClock = 0.f, DTill = 0.f, Leave = -1.f, Roar = 0.f; bool bToldD = false; int32 DTold = 9; UPROPERTY() TArray<TObjectPtr<AActor>> Fans; UPROPERTY() TObjectPtr<class UAudioComponent> Bed;
	FTransform Mud() const; FVector At(double X, double Z, double H = 15.) const; void Choose(); void Kinds(const TArray<FString>& K); void Wrecks(float Dt); void Man(FWreck& W, float Dt); void Fail(int32 I, const FString& Why); int32 Left() const; void Result(FWreck& W); void StepOut(); void Clear(); void Crowd(bool bOn);
	bool bSwim = false, bColder = false; float Stroke = 0.f, SwimT = 0.f; struct FSunk { TWeakObjectPtr<ADHCar> V; float T = 0.f; }; TArray<FSunk> Sunk; struct FFloat { TWeakObjectPtr<ADHPerson> P; FVector To; float T = 0.f; }; TArray<FFloat> Floats; void Swim(float Dt); void Sink(float Dt); void Drift(float Dt); float Look = 0.f; UPROPERTY() TObjectPtr<class APointLight> Lamp; void Gone(ADHCar* V);
};
