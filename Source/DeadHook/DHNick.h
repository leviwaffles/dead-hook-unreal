#pragma once
#include "DHMoves.h"
#include "GameFramework/Character.h"
#include "DHNick.generated.h"
class ADHCar; class USpringArmComponent; class UCameraComponent; 

/** Nick on foot and at the wheel. W A S D and the mouse, Shift runs, E gets in and out, Space is the handbrake; a gamepad works too. */
UCLASS()
class ADHNick : public ACharacter
{
	GENERATED_BODY()
public:
	ADHNick();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	void GetIn(ADHCar* C); void GetOut(bool bForce = false);
	ADHCar* Nearest(float Within) const;
	UPROPERTY() TObjectPtr<ADHCar> Car;
	/** For tests: what the keys would say. */
	FString Script; double Clock = 0.;
	FString Hint;
	/** Where he is, in the car or out of it. */
	FVector Where() const;
private:
	UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<USpringArmComponent> Arm; UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<UCameraComponent> Eye;
	UPROPERTY() FDHMoves Moves; void Act(class ADHCity* City, float& F, float& R, float& Gas, float& Stop, bool& bHand, bool& bRun); int32 Stage = 0; double StageAt = 0.; bool bOk = false; float Foot = 0.f;
	float Yaw = 0.f, Pitch = -8.f, Quiet = 0.f, Logged = 0.f; TArray<float> Snaps; int32 Snapped = 0;
};
