#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHBend.generated.h"

/** The walls of the subway in its bends: along the outer one a round bank goes up from the bed, and a motorcycle that rides up it is carried round without slowing down. */
UCLASS()
class UDHBend : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHBend* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHBend, STATGROUP_Tickables); }
	/** What the bank is like under a place: the way out of it, which way the tunnel goes, how steep (radians) and how steep at the most there, how far above it the place is (m), how far up it the wall lets one. */
	struct FHit { FVector N = FVector(0, 0, 1), T = FVector(1, 0, 0), Out = FVector(0, 1, 0); float Steep = 0.f, Most = 0.f, Gap = 0.f, Past = 0.f, Round = 40.f; };
	bool Under(const FVector& P, FHit& H); /** Where the wall is open, in a bend, and there is no bank: m of its radius, or 0. */ static float Open(const FVector& P);
	struct FAt { FVector P, T, Out; float G = 0.f; }; struct FRun { TArray<FAt> L; FBox Box = FBox(ForceInit); float Wall = 2.3f, Round = 40.f; }; TArray<FRun> Runs;
	static constexpr float Rad = 2.05f, Top = 1.396f; /** Where it begins, m from the middle. */ static float From(const FRun& R, float G) { return R.Wall - .03f - Rad * .9848f * G; }
private:
	UPROPERTY() TObjectPtr<AActor> Body; void Build();
};
