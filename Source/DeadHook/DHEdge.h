#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHEdge.generated.h"

/** The end of the map: a brick wall in every gap between the outermost buildings, and behind their fronts something that nobody gets past, over the roofs neither. */
UCLASS()
class UDHEdge : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHEdge* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHEdge, STATGROUP_Tickables); }
	/** How far past the line a place is, in cm; below 0 inside. */ static double Past(const FVector& P); int32 Walls = 0, Looked = 0;
private:
	UPROPERTY() TObjectPtr<AActor> Rim; TSet<int32> Done; TMap<int32, float> Since; void Build(); void Look(int32 Side, int32 I);
};
