#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHBelow.h"
#include "DHLocals.generated.h"
class ADHCar; class ADHNick; class ADHPerson; class UStaticMeshComponent; struct FDHOffer;

/** Six people who sit on the same bench every night and know who comes by; what they want done once they trust him; and the rats on the tracks. */
UCLASS()
class UDHLocals : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHLocals* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHLocals, STATGROUP_Tickables); }
	/** Who sits at which station: 0 to 5. */ static int32 LookOf(int32 I); static const TCHAR* Called(int32 I); void Offers(ADHNick* N, TArray<FDHOffer>& E); TArray<FString> Status() const; void Seated(int32 I, TSharedPtr<UDHBelow::FOne> E) { Sat.Add(I, E); Greeted.Remove(I); }
	enum EJob { None, Box, Hide, Find }; EJob Job() const; void Start(int32 Who, EJob J); void End(bool bDone, const FString& Say); FVector Goal() const; ADHPerson* One() const { return Man.Get(); } ADHCar* Theirs() const { return Auto.Get(); } ADHPerson* On(int32 I) const; void Page(int32 I); FString Greeting(int32 I) const; int32 Rats(int32* Running = nullptr) const; FVector Rat(int32 I) const;
private:
	int32 K(const TCHAR* W) const; void Set(const TCHAR* W, int32 V); float& T(const TCHAR* W) const; void Say(int32 I, const FString& L); void Work(float Dt); void Company(float Dt); bool Curb(const FVector& Near, int32 From, int32 To, FTransform& Out) const; void Clear();
	TMap<int32, TWeakPtr<UDHBelow::FOne>> Sat; TSet<int32> Greeted; TWeakObjectPtr<ADHPerson> Man; TWeakObjectPtr<ADHCar> Auto; TWeakObjectPtr<ADHCar> Done; bool bMine = false, bCome = false; float Talk = 0.f, Told = 0.f, Chase = 0.f;
	// the rats
	struct FRat { double S = 0., Y = 0., To = 0., Side = 0.; float Rest = 0.f, Pace = 0.f, Yaw = 0.f, Gone = 0.f; TWeakObjectPtr<UStaticMeshComponent> M; }; struct FPack { int32 Line = 0; double S = 0.; double Z = 0.; TArray<FRat> R; bool bRun = false; float For = 0.f; }; TMap<int32, FPack> Packs; TMap<int32, float> Empty; UPROPERTY() TObjectPtr<AActor> Nest; float Look = 0.f; void Scurry(float Dt); bool Along(int32 Line, double S, double Y, FVector& P, FVector& D) const; double Long(int32 Line) const;
};
