#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHUnder.generated.h"
class ADHNick; class ADHPiece; class ADHPerson; class UAudioComponent;

/** The subway: one loop of track, six stations, three trains that keep to a timetable whether anybody looks or not. */
UCLASS()
class UDHUnder : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHUnder* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHUnder, STATGROUP_Tickables); } virtual bool ShouldCreateSubsystem(UObject* O) const override { return Super::ShouldCreateSubsystem(O); }
	static constexpr double Loop = 1683.327; static void Track(double S, FVector& P, FVector& D); static FTransform Rest(double S);
	struct FTrain { double S = 0., Speed = 0.; int32 Stop = -1, Next = 0; double Into = 0.; }; FTrain Now(int32 No) const; double Due(int32 Station) const; static const double Stations[6]; static const TCHAR* Names[6];
	void Offers(ADHNick* N, TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F); int32 Riding = -1, InCar = 0; double Clock = 0.; bool bBelow = false; FString Sign;
	ADHPiece* CarOf(int32 No, int32 K) const { return No >= 0 && No < 3 && Trains[No].Car.IsValidIndex(K) ? Trains[No].Car[K].Get() : nullptr; }
	/** Where a place is on the loop: X along it, Y to the side of the platforms; metres. And how far it is from one to the other, the short way. */ static FVector2D Find(const FVector& P); static double Far(double A, double B); static constexpr double Pitch = 16.7, Floor = -9.23, Bed = -10.4;
	double CarAt(int32 No, int32 K) const; bool Money(int32 No) const { return Trains[No].bMoney; } double Loose(int32 No) const { return Trains[No].Loose; } /** Which car somebody stands in: X the train, Y the car, or -1. */ FIntPoint Holds(const FVector& Feet) const; bool OnRails(const FVector& Feet) const;
	/** The yellow car: seconds until it goes round again, what he has taken, and for tests. */ float& Rest() const; int32 Bags() const { return Heist.No >= 0 ? Heist.Took : -1; } FString Stage() const { return Heist.No >= 0 ? Heist.Stage : FString(); } void HangOn(int32 No, bool bOn); void KickIn(int32 No); void Grab(); void Pin(); float Rate(int32 No) const { return Trains[No].Rate; }
private:
	void Build(int32 No, int32 K); void Watch(int32 No, float Dt); void Knock(int32 No, double Speed); void Doors(int32 No, const FTrain& Q, float Dt); void Yellow(); void Rob(float Dt); void Over(const TCHAR* Why); bool Tunnel() const; void Bodies(TArray<AActor*>& Out) const;
	struct FHeist { int32 No = -1, Took = 0; float Age = 0.f, Roll = 0.f, Apart = 0.f; bool bSent = false; FString Stage; TSet<int32> Met; }; FHeist Heist; TArray<TWeakObjectPtr<ADHPerson>> Guards;
	static double Round(); void Step(FTrain& T, double Time) const; struct FCars { TArray<TWeakObjectPtr<ADHPiece>> Car; int32 Stop = -1; double Late = 0., Loose = -1.; float Rate = 1.f, Open = 0.f, Horn = 0.f; bool bMoney = false, bHatched = false, bLive = false, bBrakes = false; TWeakObjectPtr<class UDHBoxes> Shut[4], Hatch; TWeakObjectPtr<UStaticMeshComponent> Leaf[4][2]; }; FCars Trains[3]; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Hum; float Told = 0.f; bool bPut = false; float Hit = 0.f; FVector Stand = FVector(0);
};
