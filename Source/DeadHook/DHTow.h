#pragma once
#include "Components/ActorComponent.h"
#include "DHTow.generated.h"
class ADHCar; class UStaticMeshComponent; class UPointLightComponent;

/** The gear on the back of the tow truck: hooks run out, the winch pulls the car in, the lift slides under it, shuts its claws and raises it. */
UCLASS()
class UDHTow : public UActorComponent
{
	GENERATED_BODY()
public:
	enum EStep { Rest, Reach, Pull, Grab, Lift, Held, Lower, Away };
	UDHTow();
	virtual void BeginPlay() override;
	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* F) override;
	bool Busy() const { return Step == Reach || Step == Pull || Step == Grab || Step == Lift || Step == Lower; }
	/** What the key would do now, or nothing. */
	FString Offer(); void Use(); void Attach(ADHCar* Car, float WhichEnd, bool bOnTheMove = false); void Release(); void SetDown(); /** On the hook already, raised, as it was left. */ void Hang(ADHCar* Car, float WhichEnd);
	/** The gear works and the truck has to stand still for it. */ bool Stands() const { return Busy() && !bRolling; }
	ADHCar* Puller() const { return Truck; } UPROPERTY() TObjectPtr<ADHCar> Load;
	/** Only a hitch on the back of something else: no lift, no lamp. */ bool bBare = false; float Behind = .55f;
	EStep Step = Rest; float End = -1.f, Raise = 0.f, Fast = 1.f;
private:
	bool bRolling = false, bSlack = false; FVector Own = FVector(0), RelAt = FVector(0); FQuat RelTurn = FQuat::Identity; struct FFare { TWeakObjectPtr<ADHCar> Car; float Still = 0.f; }; TArray<FFare> Fares; bool Snatches() const; ADHCar* Moving(float& WhichEnd) const; ADHCar* Pick(float& WhichEnd, bool& bSnatch) const; void Keep();
	ADHCar* Candidate(float& WhichEnd) const; FVector Hook() const; void Pose(float Up, FVector& Ground, FQuat& Turn); void Draw(float Dt);
	UStaticMeshComponent* Part(const TCHAR* Name, USceneComponent* On);
	UPROPERTY() TObjectPtr<ADHCar> Truck; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts; UPROPERTY() TObjectPtr<UPointLightComponent> Beacon;
	float Out = 0.f, Hauled = 0.f, Low = 0.f, Under = 0.f, Claw = 1.f, Haul = 1.f, Clock = 0.f; FVector Axle = FVector(0), StartAt = FVector(0), Sway = FVector(0), WasV = FVector(0); FQuat StartTurn = FQuat::Identity;
};
