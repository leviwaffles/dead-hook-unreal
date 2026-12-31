#pragma once
#include "DHState.h"
#include "DHBus.h"
#include "GameFramework/Actor.h"
#include "DHKeep.generated.h"
class ADHNick; class ADHPerson; class ADHCar; class ADHStory; class UDHGarage;

/** The rooms over the garage: who sits in them, what they eat, what they say across a small table, who pays to have them back, and who comes looking. */
UCLASS()
class ADHKeep : public AActor
{
	GENERATED_BODY()
	friend class ADHBus;
public:
	ADHKeep(); static ADHKeep* Get(const UObject* On); virtual void Tick(float Dt) override;
	void Offers(ADHNick* N, TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F, bool bCarrying);
	/** The pages: all the rooms, one person, what was said, the telephone. */
	void Rooms(const FString& News = TEXT("")); void Page(int32 Id); void Tips(); void Phone(); void FreePage(const FString& News = TEXT(""));
	/** Puts whoever Nick carries into a room; 13 is the chair. */
	bool Put(ADHPerson* P, int32 Room, bool bHush = false); void Slept();
	/** A night of the story asks one of them; Next() when it is out. */
	void Tale(ADHPerson* P, const FString& Text); void TaleWork(float Dt); bool TaleGo(); void TaleStop();
	/** What a tip adds to a job of this kind; uses the tip up. */
	float Boost(const FString& Kind, bool& bLie); void Raid(); bool Raided() const { return RaidT > 0.f; } static bool High(const FVector& P); static bool InHouse(const FVector& P); /** Where the raid switch hangs. */ static FVector Lever();
	FString Where(const FVector& P) const;
	/** For tests: brings somebody in off the street. */
	ADHPerson* Test(int32 Look); int32 Count() const; int32 Free() const; static constexpr int32 Chair = 13; TArray<TWeakObjectPtr<ADHPerson>> Squad;
	/** Something heard on the street, pinned to the wall; empty when there is nothing new. */
	FString Heard();
	/** For Danny. */ static TArray<FVector> Stairs(); static FVector Landing(int32 Room) { return DoorOf(Room) + FVector(0, Room < 5 ? -75. : 75., 0.); } static FVector Spot(int32 Room) { return Mid(Room); } int32 PriceFor(int32 Id, bool bYard) const { const FDHGuest* G = Guest(Id); return G ? Price(*G, bYard) : 0; } bool Idle() const { return Deal.Id == 0; } /** Somebody comes to the bus for one of them; true in the second when they are being walked out. */ bool AtBus() const { return Deal.Id && Deal.bBus; } bool Walked() const { return Deal.Who.IsValid(); } void Hand(int32 Id, bool bYard) { if (Id) Arrange(Id, bYard); else CallOff(); }
	void Begin(int32 Id); bool Talking() const { return AskId != 0; }
private:
	struct FLife { FString Do; float T = 0.f; float Late = 0.f; }; struct FMeet { int32 Id = 0, Pay = 0; FVector At = FVector(0); FVector2D Out = FVector2D(0, 1); bool bTrap = false, bCops = false, bYard = false, bBus = false, bSent = false, bWalks = false; float T = 0.f; TWeakObjectPtr<ADHPerson> Man, Who; FDHRide Ride; FVector Bus = FVector(0); };
	/** A buyer's car on its way out: back along its line, then on by the street. */ struct FGone { FDHRide Ride; double Turn = -1.; TArray<FVector> On; bool bOn = false; }; TArray<FGone> Leaving; /** The same car waits for the next one out of the bus. */ FMeet Stay; float StayT = 0.f; void Off(ADHPerson* With); void Drives(float Dt); bool DriveUp(); void Curb(float Dt, double Gap);
	struct FMarch { TArray<FVector> Way; float Late = 0.f, Wait = 0.f; };
	UDHState* St() const; ADHStory* Y() const; ADHNick* N() const; class ADHCity* C() const; FDHGuest* Guest(int32 Id) const; FDHGuest* In(int32 Room) const; ADHPerson* Body(int32 Id) const; float Quiet() const; void Say(const FDHGuest& G, const FString& Text); void After(float T, TFunction<void()> Do); void Shake(ADHPerson* P);
	FDHGuest File(ADHPerson* P, const FString& Kind = TEXT("")) const; static FString Line(const FDHGuest& G, const TCHAR* What); static FString First(const FDHGuest& G); static FString MoodOf(const FDHGuest& G); static TSharedPtr<class FJsonObject> Folks(); static TSharedPtr<class FJsonObject> KindOf(const FString& K); static FVector Mid(int32 Room); static FVector DoorOf(int32 Room); static FBox2D Rect(int32 Room);
	int32 Price(const FDHGuest& G, bool bYard = false) const; void Arrange(int32 Id, bool bYard); void CallOff(); bool LetGo(int32 Id, bool bFar); void Meet(float Dt); void Paid(ADHPerson* Who); void Fetch(int32 Id); void Gang(const FVector& At, int32 Many);
	void Live(float Dt); void Settle(ADHPerson* P, const FDHGuest& G); void Trouble(float Dt); void Visitors(float Dt); void RaidWork(float Dt); void FreeAll(); void EndRaid(); void March(float Dt); void Pin(const FDHTip& T); void Pinned(float Dt); void Nothing(const FDHTip T); FDHTip Make(FDHGuest& G, bool bLie);
	void Ask(); void Choose(const FString& What); void React(const FString& What); void Give(bool bScared); void Out(); float Past() const; void Point(const FVector& P);
	UPROPERTY() TMap<int32, TObjectPtr<ADHPerson>> There; TMap<int32, FLife> Lives; FMeet Deal; TArray<TPair<float, TFunction<void()>>> Later; TMap<TWeakObjectPtr<ADHPerson>, FMarch> Marches;
	float NoiseCd = 0.f, VisitCd = 150.f, VisitT = 0.f, PatrolCd = 0.f, RaidT = 0.f, RamAt = 0.f; bool bWarned = false, bUpstairs = false, bIn = false, bPointed = false; UPROPERTY() TObjectPtr<ADHPerson> Visitor; UPROPERTY() TArray<TObjectPtr<ADHCar>> Outside; UPROPERTY() TObjectPtr<ADHCar> TipCar; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Toolbox;
	// across the table
	int32 AskId = 0, Turn = 0, Smashed = 0, Bluffed = 0, Scared = 0, Got = 0; float Press = 0.f; bool bGrowled = false, bRambled = false, bTale = false; FString TaleText; TWeakObjectPtr<ADHPerson> TaleWho; FDHGuest TaleGuest;
};
