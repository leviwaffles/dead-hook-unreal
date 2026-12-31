#pragma once
#include "GameFramework/Actor.h"
#include "DHStory.generated.h"
class ADHCar; class ADHCity; class ADHNick; class ADHPerson; class ADHThing; class ADHTown; class FJsonObject; class FJsonValue; class UAudioComponent;
using FDHJson = TSharedPtr<FJsonObject>;

/** Something a key would do right now. The lowest rank wins; with a hold the key has to stay down that long. */
struct FDHOffer
{
	/** What the last distance was measured to. An offer made after that is about this place, and is only good with nothing solid between it and Nick (ADHNick::Offers). */
	inline static FVector Here = FVector(0); static FVector To(const FVector& P) { return Here = P; } /** Of these only the place on the floor counts: they are as high as he is. */ static FVector Flat(const FVector& P) { Here = FVector(P.X, P.Y, 1e9); return P; } static FVector Any(const FVector& P) { Here = FVector(0); return P; } template <class T> static T* From(T* N) { Here = FVector(0); return N; }
	FString Text; float Hold = 0.f; double Rank = 0.; TFunction<void()> Do; FVector At = Here;
};
struct FDHLine { FString Who, Text; };
/** A page with a question on it: what the planning wall, a guard or a clerk wants to know. */
struct FDHSheet { struct FRow { FString Left, Right, Under; bool bOn = true; TFunction<void()> Do; }; FString Title, Foot; TArray<FRow> Rows; TFunction<void()> Cancel; /** Which one the robot takes. */ int32 Pick = -1; /** Somebody stands there and waits: the world goes on. */ bool bTalk = false; };

/** Runs the nights of the story, the crimes and the jobs of Free Roam: one list of steps at a time, all from the book. */
UCLASS()
class ADHStory : public AActor
{
	GENERATED_BODY() friend class UDHGrab;
	friend class ADHBank; friend class ADHKeep; friend class UDHNet;
public:
	FDHSheet Sheet; void Ask(const FDHSheet& Q); bool bHouse = false; float AskIn = 0.f; FString JobAsk;
	ADHStory(); static ADHStory* Get(const UObject* On); virtual void Tick(float Dt) override;
	enum EPhase { Off, Card, Play, Ending, Over, Failed };
	/** Night 0 is Free Roam. */
	void Begin(int32 Which, int32 From); void Offers(TArray<FDHOffer>& Out); void Job(const FString& Kind); void Quit(const FString& Why);
	EPhase Phase = Off; int32 Night = 0, Index = 0; float PhaseFor = 0.f; FString Objective, Tip, Title, Fail, OverText, BarName, JobName, Note; float NoteFor = 0.f; bool bMarker = false; FVector Marker = FVector(0); float Bar = -1.f, Clock = -1.f; int32 Reward = 0; /** Of this night: seconds, cars taken, people put down, how badly they wanted him. */ float Spent = 0.f; int32 Took = 0, Felled = 0, Worst = 0;
	TArray<FDHLine> Lines; float LineFor = 0.f; FDHLine Now; void Say(const FDHJson& From, const TCHAR* Field); void Say(const FString& Who, const FString& Text); void Tell(const FString& T, float Long = 5.f) { Note = T; NoteFor = Long; }
	bool Busy() const { return Steps.Num() > 0; } int32 Count() const { return Steps.Num(); } FString Doing() const; void Next(); void Lose(const FString& Why); void Paid(int32 Money, const FString& For);
	/** A piece of somebody else's work, offered here for a moment. */ void Lend(const FString& T, const FVector& At, float R, float Hold, TFunction<void()> Do) { Lent.Reset(); Offered(T, At, R, Hold, Do); Lent = Extra; Extra.Reset(); LentFor = .3f; } TArray<FDHOffer> Lent; float LentFor = 0.f; static FVector Spot(const FDHJson& O, const TCHAR* K = TEXT("at"));
	void Price(); int32 Priced = -1; /** At least this many stars. */ void Hunt(int32 Stars) { Wanted(Stars); }
	void Nobody(ADHPerson* P) {} float Gone = 0.f; double In = 0.; UPROPERTY() TMap<FString, TObjectPtr<ADHCar>> Cars; UPROPERTY() TMap<FString, TObjectPtr<ADHPerson>> Folk; UPROPERTY() TMap<FString, TObjectPtr<ADHThing>> Goods; UPROPERTY() TObjectPtr<ADHPerson> Mate; bool bAuto = false;
	static FVector Vec(const TSharedPtr<FJsonValue>& V); static FDHJson Js(const FString& T); static double Num(const FDHJson& O, const TCHAR* K, double Else = 0.); static FString Str(const FDHJson& O, const TCHAR* K); static bool Yes(const FDHJson& O, const TCHAR* K); static TArray<FString> Names(const FDHJson& O, const TCHAR* K);
private:
	void Enter(int32 I); void Work(float Dt); void Events(float Dt); void Fire(const FDHJson& E); void Setup(const FDHJson& N); void Restore(const FDHJson& S); void Auto(float Dt); void Speak(float Dt); void Finish(); void Offered(const FString& Text, const FVector& At, float R, float Hold, TFunction<void()> Do);
	ADHCar* CarOf(const FString& Id); ADHPerson* Man(const FString& Id); ADHCar* Mine() const; void Runner(ADHCar* C, const TArray<FVector2D>& Route, float Top, bool bLoop, bool bRush); void Crew(const FString& Kind, FLinearColor Colour, const FString& Who, const FString& Say); bool Arrived(ADHCar* C, const FVector& At, float R) const; bool Loaded(const FString& Who, bool bBody) const; void Wreck(const FString& Id);
	void Expand(const FDHJson& S, TArray<FDHJson>& Out); void Foe(const FString& Id, const FVector& At, const FDHJson& Opt); void Wanted(int32 N); TArray<FVector2D> Stops(const FDHJson& S) const; void Special(const FString& What, const FDHJson& S);
	TArray<FDHJson> Steps; FDHJson Book, S; TSet<int32> Fired; TArray<float> Every; FVector WasAt = FVector(0); float Trouble = 0.f, Held = 0.f, HeldFor = 0.f, Began = 0.f; bool bHalf = false, bWarned = false; int32 Wave = 0, AutoAt = 0; TArray<FDHOffer> Extra; UPROPERTY() TArray<TObjectPtr<ADHPerson>> Foes; UPROPERTY() TObjectPtr<UAudioComponent> Voice; UPROPERTY() TObjectPtr<UAudioComponent> Ring; UPROPERTY() TObjectPtr<UAudioComponent> Music; float AutoWait = 0.f; int32 GateAt = 0, RivalAt = 0; FString PlateFrom; TSet<FString> Smashed;
};
