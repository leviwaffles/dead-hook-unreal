#pragma once
#include "GameFramework/Character.h"
#include "DHNick.generated.h"
class ADHCar; class USpringArmComponent; class UCameraComponent; class UAnimSequence;

/** Nick on foot and at the wheel. W A S D and the mouse, Shift runs, E gets in and out, Space is the handbrake; a gamepad works too. */
UCLASS()
class ADHNick : public ACharacter
{
	GENERATED_BODY()
public:
	ADHNick();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	void GetIn(ADHCar* C); void GetOut();
	ADHCar* Nearest(float Within) const;
	UPROPERTY() TObjectPtr<ADHCar> Car;
	/** For tests: what the keys would say. */
	FString Script; double Clock = 0.;
	FString Hint;
private:
	void Animate(float Dt);
	UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<USpringArmComponent> Arm; UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<UCameraComponent> Eye;
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Anims; float Weight[4] = { 1.f, 0.f, 0.f, 0.f }, At[4] = {}; float Yaw = 0.f, Pitch = -8.f, Quiet = 0.f, Logged = 0.f; TArray<float> Snaps; int32 Snapped = 0;
};
