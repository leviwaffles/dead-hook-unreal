#pragma once
#include "GameFramework/Actor.h"
#include "DHStory.h"
#include "DHDocks.generated.h"
class ADHCar; class ADHCity; class ADHNick; class ADHPerson; class UBoxComponent; class UCameraComponent; class UDHState; class UStaticMeshComponent;

/** A container with doors at one end, towards the gate. Rack: for how many cars. */
UCLASS()
class ADHBox : public AActor
{
	GENERATED_BODY()
public:
	ADHBox(); static ADHBox* Make(const UObject* On, int32 Cars, const FVector& At, int32 Paint, float ShutNow); virtual void Tick(float Dt) override;
	int32 Rack = 3; /** Length, width, height, in metres. */ FVector Size = FVector(17.8, 3.7, 4.5); float Now = 0.f, Want = 0.f, Fall = 0.f; bool bLifted = false;
	/** In front of the doors, that many metres out. */
	FVector Mouth(double Out = 1.5) const { return GetActorLocation() + FVector(0, -(Size.X * .5 + Out) * 100., 0.); } FVector2D In(const FVector& P) const { const FVector D = (P - GetActorLocation()) * .01; return FVector2D(D.X, D.Y); } bool Holds(const FVector& P) const { const FVector2D Q = In(P); return FMath::Abs(Q.X) < Size.Y * .5 && FMath::Abs(Q.Y) < Size.X * .5 && FMath::Abs(P.Z - GetActorLocation().Z) < Size.Z * 100.; }
	void Swing(bool bShut); void ShowCars(const TArray<struct FDHOwned>& L);
private:
	void Pose(); UPROPERTY() TObjectPtr<USceneComponent> Leaf[2]; UPROPERTY() TObjectPtr<UBoxComponent> Bar; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shown;
};

/** The closed pier: the gate and its watchman, the crane, the ship, and the cars that go over the sea. */
UCLASS()
class ADHDocks : public AActor
{
	GENERATED_BODY()
public:
	ADHDocks(); static ADHDocks* Get(const UObject* On); virtual void Tick(float Dt) override;
	static FVector Desk() { return FVector(9000., 55340., 15.); } static FVector Pad() { return FVector(-3000., 56600., 0.); } FVector Deck() const { return FVector(ShipX * 100., 60950., 332.); }
	/** The crane man does it: up, over, down. */
	void Order(ADHBox* B, const FVector& To, TFunction<void()> Then); bool Working() const { return Job.IsValid() || bSeated; } bool bSeated = false; void Sit(); void Leave(); void Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F);
	/** From the keys: along the quay, across it, up. */
	void Steer(float X, float Z, float Up) { Ask = FVector(X, Z, Up); } FVector SeatAt() const { return FVector(CraneX * 100. - 540., 55460., 1345.); }
	void Office(); bool Allowed() const; void Lend(bool bOn) { bLent = bOn; } void Horn(); bool InPort() const; void Restack() { if (IsValid(Rented)) Stacked(); } void Stacked(); int32 Total(FString& Why) const; float ShipX = -30.f;
private:
	friend class ADHNick; void Build(); void Pose(); void Crane(float Dt); bool Grab(ADHBox* B); void LetGo(); float Lowest(const FVector& P) const; void Gate(float Dt); void Rounds(float Dt); void Mine(float Dt); void Clock(float Dt); void People(bool bOn); int32 Value(const FString& Kind, float Hp) const; void Shout(ADHPerson* P, const TCHAR* Who, const FString& L); TArray<FString> Wants() const; void Stand(); int32 K(const TCHAR* W) const; void Set(const TCHAR* W, int32 V); void Sail(); FString Ship() const; ADHPerson* Man(int32 Look, const FVector& At, float Yaw, bool bLaw = false); void Unload(); bool Empty(ADHBox* B) const;
	ADHCity* C() const; UDHState* S() const; bool bBuilt = false, bLent = false, bHere = false, bOpenArm = false; float CraneX = 52.f, Tick2 = 0.f, Arm = 0.f, Warned = 0.f, Trespass = 0.f, Theft = 0.f; FVector Hook = FVector(5200., 56600., 1340.), V = FVector(0), Ask = FVector(0), JobTo = FVector(0); TWeakObjectPtr<ADHBox> Job, Held; TFunction<void()> JobThen; int32 JobStage = 0; TSet<FString> Told; int32 At[2] = { 1, 1 };
	UPROPERTY() TObjectPtr<USceneComponent> Legs; UPROPERTY() TObjectPtr<USceneComponent> Trolley; UPROPERTY() TObjectPtr<USceneComponent> Claw; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cables; UPROPERTY() TObjectPtr<USceneComponent> Hull; UPROPERTY() TObjectPtr<USceneComponent> ArmAt; UPROPERTY() TObjectPtr<UBoxComponent> ArmBox; UPROPERTY() TObjectPtr<UCameraComponent> Eye; UPROPERTY() TObjectPtr<ADHBox> Rented; UPROPERTY() TArray<TObjectPtr<ADHBox>> Freight; UPROPERTY() TObjectPtr<ADHPerson> Watchman; UPROPERTY() TObjectPtr<ADHPerson> Clerk; UPROPERTY() TArray<TObjectPtr<ADHPerson>> Cops; UPROPERTY() TArray<TObjectPtr<ADHPerson>> Bad; UPROPERTY() TObjectPtr<ADHPerson> Inspector;
};
