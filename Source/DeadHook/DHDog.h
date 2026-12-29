#pragma once
#include "GameFramework/Actor.h"
#include "DHDog.generated.h"
class ADHNick; class ADHPerson; class ADHCar; class ADHCity; class ADHStory; class UDHState; class UPoseableMeshComponent; class UAudioComponent;

/** The dog to look at: a skinned body that is posed by numbers. Ways of standing flow into each other; the feet are put where they belong afterwards. */
struct FDHDogBody
{
	enum { Y, Z, PITCH, ROLL, BEND, CHEST, NECK, NOD, TURN, TILT, JAW, EARS, TAIL, CURL, HEEL, TUCK, FX, FY, FZ, HX, HY, HZ, MANY };
	float Now[MANY] = {}, Rate = 5.f, Speed = 0.f, Slope = 0.f, Turning = 0.f, Phase = 0.f, StepW = 0.f, Wag = 0.f, ActT = 0.f, ActLong = 1.f, Clock = 0.f, Pant = 0.f; FString Pose = TEXT("stand"), Act; FVector2D Looked = FVector2D(0); FVector Look = FVector(0);
	TArray<FName> Bones; TArray<int32> Up; TArray<FVector> Rest, At; TArray<FQuat> Turned, Ref; FMatrix44d M; bool bOk = false;
	void Load(UPoseableMeshComponent* C); void Step(UPoseableMeshComponent* Skin, UPoseableMeshComponent* Band, float Dt); void Do(const TCHAR* W, float Long) { Act = W; ActT = 0.f; ActLong = Long; } FVector In(const FVector& P) const, Out(const FVector& P) const; int32 B(const TCHAR* N) const;
private:
	void Bones1(); FVector Foot(int32 I, int32 G, float W) const; void Aim(int32 Bone, int32 Child, const FVector& To), Aim2(int32 Bone, int32 Child, const FVector& To); void Fix(int32 Bone); int32 Gait() const { return FMath::Abs(Speed) > 3.6f ? 2 : FMath::Abs(Speed) > 1.5f ? 1 : 0; } void Set(int32 Bone, const FQuat& Local); TArray<FQuat> Local; TArray<FVector> Off;
};

/** The stray from the yard gate, and what becomes of him. Fed three times he moves in: he barks before anybody else has noticed anything, holds on to trousers, and goes along when asked. */
UCLASS()
class ADHDog : public AActor
{
	GENERATED_BODY()
public:
	ADHDog(); static ADHDog* Get(const UObject* On); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	void Offers(ADHNick* N, TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F); bool Home() const; bool Sulks() const; FString Called() const; void Come(); void Stay(); void Page(); void Names(bool bFirst); void Furnish(); bool Growl(float Nerve); void GrowlOver(); void Bark(int32 N = 1);
	bool bOutside = false; FString Mood = TEXT("idle"); void Put(const FVector& P, float Yaw); void Feed(); int32 Get(const TCHAR* K) const; void Set(const TCHAR* K, int32 V); void Settle(const TCHAR* Pose, float Long);
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Skin; UPROPERTY() TObjectPtr<UPoseableMeshComponent> Band; FDHDogBody Body;
private:
	UDHState* St() const; ADHStory* Y() const; ADHNick* N() const; ADHCity* C() const; void After(float T, TFunction<void()> Do); bool Go(const FVector& To, float Pace, float Dt, float Near); void WalkTo(const TArray<FVector>& Way, float Pace, TFunction<void()> Then = nullptr); void Stray(float Dt); void Live(float Dt); void AtHome(float Dt); void Along(float Dt); FString Food() const; void Eat(); void Ground(float Dt); void Sound(const TCHAR* Name, float Loud);
	/** He lives in the bus now, and is in it. */ bool bAboard = false; bool Aboard() const; void InBus(float Dt); class ADHBus* Bus() const; bool Within(const FVector& P) const;
	TArray<FVector> Going, Trail; TFunction<void()> Then; TArray<TPair<float, TFunction<void()>>> Later; float Pace = 1.4f, T = 0.f, Wait = 2.f, Stuck = 0.f, DigCd = 90.f, ChaseCd = 0.f, DannyCd = 25.f, Shaken = 0.f, Watch = 0.f, FastY = 0.f; int32 Warned = 0; bool bShown = false; FVector Was = FVector(0), Toy = FVector(0), ToyV = FVector(0), DigAt = FVector(0); int32 ToyIs = 0; TWeakObjectPtr<ADHPerson> Prey; UPROPERTY() TObjectPtr<ADHCar> Ride; UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Things; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Shoe; TSet<uint32> Seen;
};
