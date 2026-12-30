#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHUnder.generated.h"
class ADHNick; class ADHPiece; class UAudioComponent;

/** The subway: one loop of track, six stations, three trains that keep to a timetable whether anybody looks or not. */
UCLASS()
class UDHUnder : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHUnder* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHUnder, STATGROUP_Tickables); } virtual bool ShouldCreateSubsystem(UObject* O) const override { return Super::ShouldCreateSubsystem(O); }
	static constexpr double Loop = 1683.327; static void Track(double S, FVector& P, FVector& D); static FTransform Rest(double S);
	struct FTrain { double S = 0., Speed = 0.; int32 Stop = -1, Next = 0; double Into = 0.; }; FTrain Now(int32 No) const; double Due(int32 Station) const; static const double Stations[6]; static const TCHAR* Names[6];
	void Offers(ADHNick* N, TArray<struct FDHOffer>& E); int32 Riding = -1, InCar = 0; double Clock = 0.; bool bBelow = false; FString Sign;
	ADHPiece* CarOf(int32 No, int32 K) const { return No >= 0 && No < 3 && Trains[No].Car.IsValidIndex(K) ? Trains[No].Car[K].Get() : nullptr; }
private:
	static double Round(); void Step(FTrain& T, double Time) const; struct FCars { TArray<TWeakObjectPtr<ADHPiece>> Car; int32 Stop = -1; }; FCars Trains[3]; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Hum; float Told = 0.f; bool bPut = false; float Hit = 0.f; FVector Stand = FVector(0);
};
