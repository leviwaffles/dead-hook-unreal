#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHGrab.generated.h"
class ADHNick; class ADHPerson; class ADHCity; class ADHStory; class UDHState; struct FDHOffer;

/** Free Roam, as it was: taking somebody from behind, a hostage, tying them; holding up one of the five stores; and the police outside with a man who talks. */
UCLASS()
class UDHGrab : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHGrab* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHGrab, STATGROUP_Tickables); }
	/** Once a frame from Nick, after the offers of everything else: true when this has the keys. */
	bool Run(ADHNick* N, const TArray<FDHOffer>& E, bool bUse, bool bDown, bool bF, bool bHit, float Dt);
	enum EStage { None, Hold, Keep, Tie, Knot }; EStage Stage = None; TWeakObjectPtr<ADHPerson> Who; float Part = 0.f, Truce = 0.f;
	bool Holding() const { return Stage == Hold || Stage == Keep || Stage == Tie; } float Slow() const { return Stage == Knot ? 0.f : Stage == Keep ? 1.9f : Stage == None ? 99.f : 1.1f; }
	/** Would somebody standing there hit the hostage first? */ bool Shields(const FVector& From) const;
	/** Officers who would otherwise go for him: true, they stay where they are told. */ bool Holds(ADHPerson* Cop, float Dt); /** The first two number keys ask for something. */ bool Asking() const; void Ask(int32 What);
	/** In a store: which one, 0 diner, 1 clothes, 2 pawnshop, 3 bar, 4 laundry; -1 none. */ static int32 Inside(const FVector& P); int32 Robbing() const { return Job; } int32 Sum = 0; bool Standing() const { return bStand; } FString Deal; TArray<FString> Status() const; bool Talks() const;
	/** For tests. */ void Seize(ADHPerson* P); void Start(int32 Shop); void Police(); ADHPerson* Clerk(int32 I) const; float Clock = 32.f; bool Offers(const FVector& Me) const; int32 Guests(int32 I) const { return Seated[I].Num(); }
	void ComeOut(); float Calm = 0.f;
private:
	ADHNick* N() const; ADHCity* C() const; ADHStory* Y() const; UDHState* S() const; bool Free() const; ADHPerson* Behind() const; bool Wrestle(float Dt, bool bUse, bool bDown, bool bF, bool bHit); void Loose(); void Tied(ADHPerson* P); void Off(); void WalkFree(); void Out(); void Startle(double R); void Say(ADHPerson* P, const TCHAR* What); void Shout(ADHPerson* P, const FString& T);
	float Need = 1.f, Age = 0.f, Tug = 0.f, Watch = 0.f, HurtWas = 0.f; bool bShouted = false; int32 Faced = 0;
	// stores
	struct FLoot { FString Text; int32 Money = 0; float Long = 5.f, Done = 0.f; }; int32 Job = -1; float T = 0.f, CallIn = -1.f, Force = 0.f, Turned = 0.f, Aimed = 0.f, Pick = 0.f, Alarm = 0.f, Look = 0.f; bool bCalled = false, bLocked = false, bOut = false, bTrouble = false, bGreeted = false, bCoat = false; TArray<FLoot> Loot; TArray<FVector> Way; TSet<TWeakObjectPtr<ADHPerson>> Took; TArray<TWeakObjectPtr<ADHPerson>> Seated[5]; struct FGoing { TWeakObjectPtr<ADHPerson> P; TArray<FVector> Way; }; TArray<FGoing> Going; UPROPERTY() TObjectPtr<class ADHPiece> Bolt; UPROPERTY() TObjectPtr<class AActor> Lock;
	static FVector At(int32 I, double U, double V, double Z = 0.); static FVector Door(int32 I); void People(float Dt); void Fill(int32 I); void Rise(ADHPerson* P); void Hurry(ADHPerson* P); void Rob(float Dt); bool Take(ADHNick* N, bool bUse, bool bDown, bool bF, float Dt); void Finish(); void Unlock(bool bLoud); void Panic(int32 I); bool March(ADHPerson* P, const FVector& To, float Speed, float Dt); int32 Paid(const FLoot& L) const; void HandsUp(ADHPerson* P, bool bUp); bool Robbed(int32 I) const;
	// the man with the megaphone
	bool bStand = false, bStorm = false, bHad = false, bHello = false, bWarned = false; int32 Given = 0, Harm0 = 0, Shop = -1; int32 Fills = 0; float Crew = 0.f; float Wait = 0.f, StandFor = 0.f, Talk = 0.f, Lone = 0.f; TWeakObjectPtr<ADHPerson> Man; TMap<TWeakObjectPtr<ADHPerson>, TPair<float, int32>> Storm; void Begin(int32 AtShop); void Stand(float Dt); void Road(float Dt); void End(); void Tell(const TCHAR* K); int32 Harm() const; TArray<ADHPerson*> Law() const;
};
