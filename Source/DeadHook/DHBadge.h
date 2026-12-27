#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DHBadge.generated.h"
class ADHNick; class ADHPerson; class ADHCar; class ADHStory; class ADHCity; class UDHState;
/** Who has the desk tonight, and the word on the radio. Both change every sitting. */
struct FDHBadge { static FString Sergeant(); static FString Word(); static bool Knows(const TCHAR* What); static void Learn(const TCHAR* What); static FString Say(bool bLie); static FString Quiz(bool bWord, int32 Not); };

/** Going about in somebody else's uniform: how well it holds, who gets pulled over, and who comes along. */
UCLASS()
class ADHBadge : public AActor
{
	GENERATED_BODY()
public:
	ADHBadge(); static ADHBadge* Get(const UObject* On); virtual void Tick(float Dt) override; void Offers(ADHNick* N, TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F);
	/** Small things look different when a policeman does them. True when nobody minds. */
	bool Covers(float Much); bool Owned() const; bool Works() const; void Wonder(float By); void Pull(ADHCar* C, const FString& Kind = TEXT("")); void Choose(const FString& What); void Menu(); float Bar() const { return Doubt; } bool Stopped() const { return Held.IsValid(); } FString Sort; void Quiz(ADHPerson* P);
private:
	ADHNick* N() const; ADHCity* C() const; ADHStory* Y() const; UDHState* St() const; ADHCar* Wheels() const; void Blow(); void Let(bool bRun); void After(float T, TFunction<void()> Do); void Speak(const TCHAR* K); FString Any(const TCHAR* A, const TCHAR* B) const; static TSharedPtr<class FJsonObject> Book();
	float Doubt = 0.f, Radio = 0.f, AskCd = 20.f, Burnt = 0.f, Look = 0.f, FootCd = 0.f, SendCd = 0.f; TWeakObjectPtr<ADHCar> Held; TWeakObjectPtr<ADHPerson> Man; TSet<FString> Seen; int32 Step = 0; TArray<TPair<float, TFunction<void()>>> Later; TSet<uint32> Asked, Quizzed; UPROPERTY() TArray<TObjectPtr<ADHPerson>> Taken;
};
