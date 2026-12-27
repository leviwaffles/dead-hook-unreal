#pragma once
#include "Subsystems/GameInstanceSubsystem.h"
#include "DHState.generated.h"

/** A car that is Nick's: in the garage, in the yard. */
struct FDHOwned { FString Kind; FLinearColor Colour; float Hp = 100.f; int32 Slot = -1; bool bYard = false; FVector2D At = FVector2D(0); float Yaw = 0.f; };

/** What is kept between sittings, and the settings. Lives in Saved/DeadHook/progress.json; tests keep nothing unless -Save= names a file. */
UCLASS()
class UDHState : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	static UDHState* Get(const UObject* On); virtual void Initialize(FSubsystemCollectionBase& C) override;
	int32 Reached = 1, Cash = 0, LastPay = 0, Ammo = 0, Beaten = 0; TMap<FString, int32> Fix, Truck, Goods, Arms; TMap<FString, float> Heat; TMap<FString, int32> Blocks; TArray<FDHOwned> Garage; bool bOwn = false; int32 Safe = 0; float SafeFor = 0.f; FString Hand;
	// settings
	int32 Quality = 1; float Volume = .8f, Music = .35f, Speech = 1.f, Turn = 1.f, Fov = 74.f; bool bInvert = false, bSubtitles = true, bRain = true, bWindow = false, bNames = true; FString Name = TEXT("NICK"), LastHost;
	/** Which night the next world starts with: -1 the menu, 0 Free Roam. */
	int32 Start = -1, Checkpoint = 0; FString JoinTo; bool bHost = false;
	void Keep(); void Fetch(); void Earn(int32 N); bool Pay(int32 N); int32 Level(const FString& What) const { const int32* N = Fix.Find(What); return N ? *N : 0; } int32 Has(const FString& What) const { const int32* N = Truck.Find(What); return N ? *N : 0; }
	void Apply(); float Warm(const FString& Kind) const { const float* H = Heat.Find(Kind); return H ? *H : 0.f; } float Worth(const FString& Kind) const { return 1.f - .65f * Warm(Kind); } void Stir(const FString& Kind, float By = .4f);
	bool bTest = false; static FString Money(int32 N);
private:
	FString Path() const; FString File;
};
