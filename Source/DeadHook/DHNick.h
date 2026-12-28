#pragma once
#include "DHMoves.h"
#include "GameFramework/Character.h"
#include "DHNick.generated.h"
class ADHCar; class ADHThing; class ADHPerson; class USpringArmComponent; class UCameraComponent; 

/** Nick on foot and at the wheel. W A S D and the mouse, Shift runs, E gets in and out, Space is the handbrake; a gamepad works too. */
UCLASS()
class ADHNick : public ACharacter
{
	GENERATED_BODY()
public:
	ADHNick();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Off a motorcycle, through the air; he lies there for a moment. */
	void Thrown(const FVector& Push, float Harm); float Lies = 0.f, LiesFor = 0.f;
	void GetIn(ADHCar* C); void GetOut(bool bForce = false);
	ADHCar* Nearest(float Within) const;
	UPROPERTY() TObjectPtr<ADHCar> Car;
	/** For tests: what the keys would say. */
	FString Script; double Clock = 0.;
	FString Hint, Hint2; float HoldPart = 0.f;
	float Hp = 100.f, LastHurt = 0.f, Shake = 0.f; /** Seconds: from a jar, blows hurt less; from a tin, he mends by himself. */ float Numb = 0.f, Mend = 0.f; UPROPERTY() TObjectPtr<ADHCar> LastCar; UPROPERTY() TObjectPtr<ADHThing> Thing; UPROPERTY() TObjectPtr<ADHPerson> Body; bool bMenu = false, bAiming = false;
	void Hurt(float Much, const FVector& Way); void Face(float Y, float P) { Yaw = Y; Pitch = P; } void Put(const FVector& At, float TurnTo); float GetVelocityNow() const; bool Carrying() const { return Thing || Body; } void DropIt(float Throw = 0.f); void Punch(int32 What); void Shoot(); void Offers(TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F); FDHMoves& Moving() { return Moves; } FVector Looking() const;
	/** Moves him from place to place, through the air if need be: ropes, ladders. */
	void Along(const TArray<FVector>& P); bool Busy() const { return Way.Num() > 0; } /** In somebody else's uniform. */ void Dress(bool bPolice); bool bBlue = false;
	/** Where he is, in the car or out of it. */
	FVector Where() const;
private:
	UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<USpringArmComponent> Arm; UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<UCameraComponent> Eye;
	UPROPERTY() FDHMoves Moves; void Act(class ADHCity* City, float& F, float& R, float& Gas, float& Stop, bool& bHand, bool& bRun); int32 Stage = 0; double StageAt = 0.; bool bOk = false; float Foot = 0.f;
	float Lift = 0.f, Shot = 0.f, Pressed = 0.f, PressedF = 0.f; bool bBlock = false; TArray<FVector> Way; int32 Fist = 0; FString Last; void Climbs(TArray<struct FDHOffer>& Out); void Swing();
	float Yaw = 0.f, Pitch = -8.f, Quiet = 0.f, Logged = 0.f; int32 LastSee = 0, Presses = 0; TArray<float> Snaps; int32 Snapped = 0;
};
