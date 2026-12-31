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
	UDHWalk() { /* the engine turns whatever pushes him out of a wall into speed, and up he goes */ MaxDepenetrationWithGeometry = 30.f; MaxDepenetrationWithGeometryAsProxy = 30.f; MaxDepenetrationWithPawn = 12.f; MaxDepenetrationWithPawnAsProxy = 12.f; bImpartBaseVelocityX = bImpartBaseVelocityY = bImpartBaseVelocityZ = bImpartBaseAngularVelocity = false; }
	int32 Caught = 0; bool bFree = false; /** Nothing but his own legs takes him up. */
	virtual void TickComponent(float Dt, ELevelTick Kind, FActorComponentTickFunction* Fn) override
	{
		const FVector Was = UpdatedComponent ? UpdatedComponent->GetComponentLocation() : FVector(0); const double Top = FMath::Max(430., FMath::Max(double(Velocity.Z), PendingLaunchVelocity.Z)); const double Legs = FMath::Min(Top, 430.); Super::TickComponent(Dt, Kind, Fn); if (!UpdatedComponent || (MovementMode != MOVE_Walking && MovementMode != MOVE_Falling)) return;
		if (Velocity.Z > Legs) { Caught++; if (bFree) return; Velocity.Z = 0.; } const FVector P = UpdatedComponent->GetComponentLocation(); if (P.Z - Was.Z > 60. + 450. * Dt) { Caught++; if (bFree) return; Velocity.Z = 0.; UpdatedComponent->SetWorldLocation(Was, false, nullptr, ETeleportType::TeleportPhysics); }
	}
	virtual void CalcVelocity(float Dt, float Friction, bool bFluid, float Braking) override
	{
		if (!UpdatedComponent || HasAnimRootMotion() || Dt < MIN_TICK_TIME) return; const FVector V = FMath::VInterpConstantTo(FVector(Velocity.X, Velocity.Y, 0.), Wish, Dt, Wish.IsNearlyZero() ? 1200.f : 900.f); Velocity.X = V.X; Velocity.Y = V.Y;
	}
};
