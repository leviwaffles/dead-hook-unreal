#pragma once
#include "DHMoves.h"
#include "GameFramework/Character.h"
#include "DHPerson.generated.h"
class ADHBin; class ADHCar; class ADHCity;

/** Anybody but Nick: walks the sidewalks, waits at the lights, runs from trouble, sits at a wheel, or wears a badge. */
UCLASS()
class ADHPerson : public ACharacter
{
	GENERATED_BODY()
	friend struct FDHHaul;
public:
	enum EMood { Walk, Flee, Ride, Down, Chase, Wait, Go, Fight, Held, Stowed, /** By the neck. */ Grabbed };
	ADHPerson();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Look: which of the City's people. */
	void Setup(int32 Look, bool bLaw); void Sit(ADHCar* C); void StepOut(double Side); void Scare(const FVector& From, float Long); void KnockDown(const FVector& Push, bool bDead); /** Sends a limp body off: the legs go first, the head comes after, and no two parts alike, so it folds and tumbles. */ static void Sling(USkeletalMeshComponent* M, const FVector& Push);
	EMood Mood = Walk; bool bCop = false, bDeadNow = false; UPROPERTY() TObjectPtr<ADHCar> Car; FIntVector From = FIntVector(0), To = FIntVector(0); float DownFor = 0.f;
	static FVector2D Corner(const FIntVector& K);
	/** Which old look goes with which body. */
	static int32 LookOf(const FString& Name); static ADHPerson* Make(const UObject* On, const FVector& At, float Yaw, int32 Look, bool bLaw = false);
	uint32 Net = 0; bool bPuppet = false, bPlayerBody = false; void KnockLocal() { const bool b = bPuppet; bPuppet = false; KnockDown(FVector(0), bDeadNow); bPuppet = b; } void PickLocal(USceneComponent* By) { const bool b = bPuppet; bPuppet = false; Pick(By); bPuppet = b; } void StowLocal(ADHCar* C) { const bool b = bPuppet; bPuppet = false; Stow(C); bPuppet = b; }
	int32 Skin = 0; bool Woman() const { return bWoman; } float Hp = 100.f, Might = 1.f, Pause = 0.f; FString Who; bool bKeep = false, bFoe = false, bArmed = false, bTied = false, bSitting = false, bShaken = false, /** Put down by the player; by his car; has lain in a car or a room already. */ bHis = false, bRammed = false, bLoaded = false; int32 Seat = 0; /** Sits somewhere of its own, not on a seat. */ bool bPerch = false; FVector Goal = FVector(0); float GoPace = 1.5f; TWeakObjectPtr<AActor> Foe; UPROPERTY() TObjectPtr<ADHCar> LiesIn; /** Or a dumpster, or the wagon. */ UPROPERTY() TObjectPtr<ADHBin> Bin; void Dump(ADHBin* B);
	/** A blow; true when that was the last one. */
	bool Hurt(float Much, const FVector& Way, bool bDeadly = false); /** The same by hand, foot or iron: true when it went past him. */ bool Dodges(const FString& Kind, bool bHeavy, const FVector& Way, float& Much); /** Thrown and turned by that kind of blow, after Hurt. */ void Take(const FString& Blow, const FVector& Way, bool bHeavy); void SitIn(ADHCar* C, int32 Where); void Pick(USceneComponent* By); void LayDown(const FVector& At); /** Where in it: "bed", "back", "seat" or "front"; nothing: wherever there is room. */ void Stow(ADHCar* C, const FString& Where = FString()); FString LiesAt; int32 LiesNo = 0; /** Thrown: seconds left in which he can come down in a truck bed or an open trunk, or on somebody. */ float Flung = 0.f; void Fling(const FVector& From_, const FVector& V); void WakeUp(const FVector& At); FVector Lying() const; /** How close counts as there, when he goes somewhere. */ float Nigh = 60.f; void GoTo(const FVector& P, float Speed) { Goal = P; Nigh = 60.f; GoPace = Speed; Mood = Go; } bool There(float R = 90.f) const { return FVector::Dist2D(GetActorLocation(), Goal) < R; } void Attack(AActor* A) { if (Mood != Down && Mood != Held && Mood != Stowed) { Mood = Fight; Foe = A; } } /** Hit by a bare hand this time; how much it takes to scare them, 0 to 1; seconds until they have had enough. */ bool bByHand = false; float Nerve = FMath::FRand(), Cool = 0.f; void HitBack(); /** Walks through somebody who stands in the way, for a moment, when there is no way round. */ void Squeeze(AActor* By); /** A car wants to get past here. */ void MakeWay(const class ADHCar* C); /** Something in the hand; nothing: empty. */ void Give(const FString& Id); bool bGun = false; void Walk2(const FVector& G, float Speed, float Dt) { Stroll(G, Speed, Dt); } float Remote = 0.f; bool bAdrift = false; FDHMoves& Body() { return Moves; } void Voice(const TCHAR* What);
private:
	void Brawl(float Dt); bool Gunplay(class ADHNick* N, float Dt); float GunT = -1.f; int32 GunN = 0; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Tool; int32 String = 0, TakenN = 0; float BackOff = 0.f; bool bWasBlow = false; public: float Cover = 0.f; /** Sees a blow coming, sometimes. */ void Evade(const FString& What); /** His blow was turned aside: wide open for that long. */ void Stagger(float Long, const FVector& Way); private: void Stroll(const FVector& G, float Speed, float Dt); int32 Throat = 0; void Choose(); void Cop(float Dt); FVector2D Aside = FVector2D(0); FVector Danger = FVector(0); float Fear = 0.f, Stuck = 0.f, Pace = 1.4f, Side = 0.f, Look = 0.f; bool bWoman = false;
	UPROPERTY() FDHMoves Moves;
};
