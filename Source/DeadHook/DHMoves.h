#pragma once
#include "CoreMinimal.h"
#include "DHArms.h"
#include "DHMoves.generated.h"
class UAnimSequence; class USkeletalMeshComponent;

/** Stand, walk, run and sit, blended by how fast somebody goes; one more movement on top when asked for; and what the arms do. */
USTRUCT()
struct FDHMoves
{
	GENERATED_BODY()
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Anims; UPROPERTY() TObjectPtr<UAnimSequence> Extra;
	float Weight[5] = { 1.f, 0.f, 0.f, 0.f, 0.f }, At[5] = {}; FString Special, Was;
	/** A blow lands half way through: 1 left hand, 2 right hand, 3 something swung, 4 both hands. */
	int32 Blow = 0; float K = 0.f; bool bGuard = false, bAim = false, bCarry = false, bPhone = false; float Guard = 0.f, Hurt = 0.f, HurtSide = 0.f, Limp = 0.f, Up = 0.f;
	/** On a motorcycle: hands and feet where they belong, in metres from where the feet would stand: right, up, ahead. */
	bool bRide = false; float Stoop = 0.f; FVector HandL = FVector(0), HandR = FVector(0), FootL = FVector(0), FootR = FVector(0);
	/** Seen through his own eyes: the hands belong to the view (metres right, up, ahead of the eye). */
	bool bEyes = false; FTransform Eye; float Fight = 0.f; FVector EyeL = FVector(-.17, -.5, .3), EyeR = FVector(.16, -.5, .3);
	void Load(USkeletalMeshComponent* Mesh, const FString& Who, bool bWoman);
	/** True on the frame a blow lands. */
	bool Step(USkeletalMeshComponent* Mesh, float Dt, float Speed, bool bSit); void Hit(int32 What, float Fast = 2.4f) { if (Blow == 0) { Blow = What; K = Tm = 0.f; Long = 1.f / Fast; HitAt = .5f * Long; bHeavy = false; Act.Reset(); } } void Swing(const FString& What, float At1, float Long1, bool bHard) { if (Blow == 0) { Blow = 3; K = Tm = 0.f; HitAt = At1; Long = Long1; bHeavy = bHard; Act = What; } }
	/** What is in the hand, and how far into what. */ FString Arm, Act; float Tm = 0.f, HitAt = .2f, Long = .4f, Charge = 0.f, Steady = 0.f, Kicked = 0.f; bool bHeavy = false, bLoading = false; FVector Gait = FVector(0);
private:
	FDHStance Now, From; FString LastAct; float LastK = 0.f, W = 0.f, Taken = 0.f; bool bNow = false; void Hold(struct FDHPose& P, USkeletalMeshComponent* Mesh, float Dt); void Stance(float Dt, const FDHArm& A);
};
