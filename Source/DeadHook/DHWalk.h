#pragma once
#include "GameFramework/CharacterMovementComponent.h"
#include "DHWalk.generated.h"

/** Nick's feet: straight towards the speed he wants at a steady rate, on the ground and off it, the way he always walked. */
UCLASS()
class UDHWalk : public UCharacterMovementComponent
{
	GENERATED_BODY()
public:
	/** Where to, in centimetres a second. */ FVector Wish = FVector(0);
	virtual void CalcVelocity(float Dt, float Friction, bool bFluid, float Braking) override
	{
		if (!UpdatedComponent || HasAnimRootMotion() || Dt < MIN_TICK_TIME) return; const FVector V = FMath::VInterpConstantTo(FVector(Velocity.X, Velocity.Y, 0.), Wish, Dt, Wish.IsNearlyZero() ? 1200.f : 900.f); Velocity.X = V.X; Velocity.Y = V.Y;
	}
};
