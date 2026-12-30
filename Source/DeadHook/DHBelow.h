#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHBelow.generated.h"
class ADHPerson; class ADHNick; class ADHPiece;

/** The people below: the one in the booth, whoever waits, whoever rides, a man on two buckets, a preacher, a chess player, a hand in the wrong pocket, and those who live where no train stops. */
UCLASS()
class UDHBelow : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHBelow* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHBelow, STATGROUP_Tickables); }
	struct FOne { TWeakObjectPtr<ADHPerson> P; FString Role; int32 St = -1, Train = -1, Car = 0, Id = 0, Mark = 0; float Speed = 1.4f, T = 0.f, Scare = 0.f, Work = 0.f, Slow = 0.f, Slide = -1.f; TArray<FVector> Path; bool bOff = false, bGate = false, bIn = false, bRobbed = false; FVector A = FVector(0), B = FVector(0), Was = FVector(0); };
	TArray<TSharedPtr<FOne>> All; void Offers(ADHNick* N, TArray<struct FDHOffer>& E); FString Count() const; int32 Came = 0, Went = 0, GotIn = 0, GotOut = 0; /** Where the briefcase goes; -1: nobody has it. */ int32 CaseTo = -1; void TakeCase();
	/** A place in a station: along the track, up, towards the wall; metres. */
	static FVector Spot(int32 St, double X, double Y, double Z); static float Yaw(int32 St, double Turn);
private:
	typedef TSharedPtr<FOne> FRef; FRef Put(int32 Look, const FVector& Feet, float Yw, const FString& Role, int32 St, const TCHAR* Pose = TEXT("")); void Pose(FOne& E, const TCHAR* W); void Settle(int32 St); void People(int32 St); void Leave(int32 St); void Gone(FRef E); void Riders(int32 No); void Empty(int32 No); void Arrive(int32 St); void Up(FRef E, int32 St); void One(FRef E, float Dt); void There(FRef E); void Boarding(); void Dip(float Dt); void Off(FRef E); void DipPage(FRef E); void Chess(); void Hold(FOne& E, int32 No, int32 Car, const FVector& L, float Yw); void Say(const FOne& E, const TCHAR* What); int32 Station(const FVector& P) const;
	TArray<TFunction<void()>> Todo; TMap<int32, TWeakObjectPtr<AActor>> Props; bool bRides[3] = { false, false, false }; int32 At[3] = { -1, -1, -1 }; float Fill = 6.f, Talk = 5.f, DipT = 40.f, CaseRest = 0.f, Drum = 0.f; int32 CaseIn = -1, Looks = 0, Ids = 0; UPROPERTY() TObjectPtr<AActor> Case;
};
