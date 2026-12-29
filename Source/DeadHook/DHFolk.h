#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHFolk.generated.h"
class ADHCar; class ADHCity; class ADHNick; class ADHPerson; class ADHStory; class ADHThing; class UDHState; class UStaticMeshComponent; struct FDHOffer; struct FMinimalViewInfo;

/** What the street is made of, as it was: rubbish that can be lifted and thrown, twenty-one people with a home and a timetable, and the binoculars on the roof. */
UCLASS()
class UDHFolk : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHFolk* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHFolk, STATGROUP_Tickables); }
	/** A thing of the street, not of the story. */ static bool Is(const ADHThing* T); /** True when nothing else may be offered. */ bool Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F);
	// the regulars
	struct FWhere { FString Place, To, From; FVector At = FVector(0); TArray<FVector> Left; }; float Hour() const; FWhere Where(int32 I, float H); static int32 Who(const ADHPerson* P); static FString NameOf(int32 I); static FString KindOf(int32 I); static int32 LookOf(int32 I); static int32 Many();
	TArray<int32> At(const FString& Place); void Tag(ADHPerson* P, int32 I); bool Missing(int32 I) const; int32 Cards() const; void Wall(TFunction<void()> Back = nullptr); TMap<int32, TWeakObjectPtr<ADHPerson>> Live; void Met(ADHPerson* P);
	// the lookout
	bool bWatch = false; float Yaw = 0.f, Pitch = 0.f, Fov = 14.f, Since = 0.f; TWeakObjectPtr<AActor> Seen; FString SeenAs; FVector SeenAt = FVector(0); struct FMark { TWeakObjectPtr<AActor> A; FString Name; bool bLaw = false; FVector At = FVector(0); float Lost = 0.f; }; TArray<FMark> Marks; static FVector Eye(); bool Marked(const AActor* A) const { return Marks.ContainsByPredicate([A](const FMark& M) { return M.A == A; }); } void Leave(); void Begin(); bool Built() const; void Post(bool bOn); bool Posted() const; bool Asleep() const;
	// the rubbish
	ADHThing* Lift(const FVector& Near, FString* What = nullptr, bool bOnly = false);
private:
	ADHCity* C() const; ADHNick* N() const; ADHStory* Y() const; UDHState* S() const; void Tell(const FString& T); void Shout(ADHPerson* P, const FString& T); bool Seeing(const FVector& P) const; bool Clear(const FVector& A, const FVector& B, const AActor* Not) const;
	TMap<FString, TArray<FVector>> Ways; const TArray<FVector>& Way(const FVector& A, const FVector& B, bool bCar); void People(float Dt); void Watch(float Dt); void Mind(int32 I, ADHPerson* P); void Send(int32 I, ADHPerson* P, const FWhere& W); void Forget(int32 I); void Wheel(int32 I, const FWhere& W); void Asking(); struct FTrip { TArray<FVector> Way; FString To; float Wait = 0.f; }; TMap<int32, FTrip> Trips; /** Went in there already, ahead of the clock. */ TMap<int32, FString> In; TMap<int32, float> Wary, Mood; TSet<int32> Said; float Beat = 0.f, AskCd = 40.f, Look = 0.f, Kept = 0.f;
	void Name(); void Follow(float Dt); void Danny(float Dt); TMap<TWeakObjectPtr<ADHCar>, float> Called; float Awake = 0.f, WasHp = 0.f; bool bThere = false; float Going = 0.f;
	struct FBit { TWeakObjectPtr<UStaticMeshComponent> M; int32 Index = -1; int32 Kind = -1, Part = 0; FTransform X; }; TArray<FBit> Bits; TArray<FVector> Taken; TArray<TWeakObjectPtr<ADHThing>> Loose; float Scan = 0.f; void Search(); void Hide(const FBit& B); struct FThrown { TWeakObjectPtr<ADHThing> T; float For = 0.f; FVector V = FVector(0); }; TArray<FThrown> Flying; void Fly(float Dt); int32 Find(const FVector& Near) const;
public:
	void Threw(ADHThing* T);
};
