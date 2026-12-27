#pragma once
#include "DHMoves.h"
#include "GameFramework/Character.h"
#include "DHPerson.generated.h"
class ADHCar; class ADHCity;

/** Anybody but Nick: walks the sidewalks, waits at the lights, runs from trouble, sits at a wheel, or wears a badge. */
UCLASS()
class ADHPerson : public ACharacter
{
	GENERATED_BODY()
public:
	enum EMood { Walk, Flee, Seat, Down, Chase };
	ADHPerson();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Look: which of the City's people. */
	void Setup(int32 Look, bool bLaw); void Sit(ADHCar* C); void StepOut(double Side); void Scare(const FVector& From, float Long); void KnockDown(const FVector& Push, bool bDead);
	EMood Mood = Walk; bool bCop = false, bDeadNow = false; UPROPERTY() TObjectPtr<ADHCar> Car; FIntVector From = FIntVector(0), To = FIntVector(0); float DownFor = 0.f;
	static FVector2D Corner(const FIntVector& K);
private:
	void Choose(); void Cop(float Dt); FVector2D Aside = FVector2D(0); FVector Danger = FVector(0); float Fear = 0.f, Stuck = 0.f, Pace = 1.4f, Side = 0.f, Look = 0.f; bool bWoman = false;
	UPROPERTY() FDHMoves Moves;
};
