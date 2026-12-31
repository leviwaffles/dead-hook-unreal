#pragma once
#include "GameFramework/Actor.h"
#include "DHStory.h"
#include "DHState.h"
#include "DHBus.generated.h"
class ADHCar; class ADHCity; class ADHKeep; class ADHNick; class ADHPerson; class ADHPiece; class ADHTown; class UBoxComponent; class UDHGarage; class UDHState; class UStaticMeshComponent; class UTextRenderComponent;

/** A car that somebody drives along a line without minding the traffic: a buyer who pulls up, Danny who rides off. Places are in centimetres on the ground. */
struct FDHRide
{
	TWeakObjectPtr<ADHCar> Car; TArray<FVector> Way; double S = 0., Long = 0., V = 0.; float Held = 0.f; bool bOver = false;
	void Set(ADHCar* C, const TArray<FVector>& W, bool bAtEnd = false); FVector At(double Q) const; void Put(double Q); /** Forward to the end, or back to the start; true when it stands there. */ bool Go(float Dt, double Top, bool bBack = false);
	/** How far a car could come along this line, towards End. */ static double Clear(const UObject* On, const FVector& End, const FVector& Dir, double Most, const TArray<AActor*>& But);
};

/** The city bus that Nick keeps: what was bought for it, inside and out, who sits in the back of it, what stands on its rack, and what Danny does for it. */
UCLASS()
class ADHBus : public AActor
{
	GENERATED_BODY()
public:
	ADHBus(); static ADHBus* Get(const UObject* On); virtual void Tick(float Dt) override;
	void Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F, bool bCarrying);
	struct FThing { const TCHAR* Id; const TCHAR* Name; const TCHAR* What; int32 Cost[3]; int32 Most; const TCHAR* Needs; int32 Page; }; static const TArray<FThing>& Things();
	UPROPERTY() TObjectPtr<ADHCar> Car; /** Nick is in the back of it. */ bool bIn = false; bool Own() const; int32 Lv(const TCHAR* W) const; bool Buy(const FString& Id); bool Dealing() const;
	static constexpr int32 Room = 100, Most = 35; int32 Packed() const; bool Take(ADHPerson* P); /** Everybody who lies in a car, into the bus at once. */ int32 Across(ADHCar* V); TArray<ADHPerson*> Lying(const ADHCar* V) const; void Enter(); /** Up from the wheel, and he stands beside the seat. */ bool Rise(); void Leave(bool bWheel); FVector L(double X, double Y, double Z) const;
	/** The street door, on the ground outside. */ FVector Door(double Out = 1.1) const; /** Patrol cars show on the map. */ bool Hears() const;
	/** The walk-in door in the right-hand wall and its steps: 0 shut and folded, 1 open and down. */ float DoorK = 0.f, StepK = 0.f; static constexpr double DoorZ = 1.55;
	/** Pages. */ void Shop(int32 Page = -1); void Desk(); void Cage(); void Locker(); void Errands();
	bool Keepable(const ADHCar* V) const; void Keep(ADHCar* V); /** Danny has been sent somewhere. */ bool Away() const; /** He is on his way, or has his hands full. */ bool Busy() const { return Grabbing || StripT > 0.f || TripIs; } void Send(int32 What); void Back(); static const TCHAR* Job(int32 I); int32 Parts() const;
	/** The bus is where the buyers come: where they stop, and along which line. */ bool Come(TArray<FVector>& Way) const;
	/** Somebody off the sidewalk, through the side door. */ ADHPerson* Prey() const; void Grab(ADHPerson* P); int32 Grabbing = 0;
	ADHCar* Wreck() const; void Strip(ADHCar* V); int32 TripIs = 0; float StripT = 0.f; TWeakObjectPtr<ADHCar> StripCar; void Load(ADHCar* B); void Unload(); UPROPERTY() TObjectPtr<ADHCar> Bike; float Up = 1.f, UpWant = 1.f; FString Sign;
	/** A hole in the street with rails under it. */ struct FHole { FVector At, Low; float Yaw = 0.f; /** The city laid the cover already. */ bool bIron = false; }; void Manholes(ADHNick* Nk, TArray<struct FDHOffer>& E, bool bCarrying); void Irons(); void HoleWork(float Dt); void Open(const FVector& At); void LidBack(); UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lid; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Rungs; int32 RungAt = -1; float LidT = 0.f, GoT = 0.f, GoYaw = 0.f; FVector GoTo_ = FVector(0); bool bGoUp = false; TArray<FHole> Holes; const FHole* Under(const FVector& P, double R) const; TMap<FString, TWeakObjectPtr<ADHPiece>> Bits; FVector2D Speedy = FVector2D(0);
	/** Cars and motorcycles that he brought along: they stand here again the next time. */ struct FMate { TWeakObjectPtr<ADHCar> Car; FDHCamp Is; }; TArray<FMate> Mates; void Camp(); void Recall(); bool bRecalled = false; ADHCar* Mate(int32 Id) const; int32 NextId = 1;
	/** The lamps outside: 0 off, 1 dim, 2 floodlights. */ int32 Lamp() const; void Switch(); static const TCHAR* LampSays(int32 Now);
private:
	FVector Kept = FVector(0); float Rest = 0.f; void Park(bool bOn); void Outside(); void Doorway(float Dt); UPROPERTY() TObjectPtr<UStaticMeshComponent> Leaf; UPROPERTY() TObjectPtr<UStaticMeshComponent> LeafIn; UPROPERTY() TObjectPtr<UStaticMeshComponent> LeafArmor; UPROPERTY() TObjectPtr<UStaticMeshComponent> StepMesh; UPROPERTY() TObjectPtr<UStaticMeshComponent> Blanket; UPROPERTY() TObjectPtr<UBoxComponent> Shut; ADHCity* C() const; ADHNick* N() const; UDHState* S() const; ADHStory* Y() const; ADHKeep* K() const; UDHGarage* G() const; int32& P(const TCHAR* W) const; float& T(const TCHAR* W) const; ADHPerson* Danny() const;
	void Stand(); void Dress(float Dt); void Solid(bool bOn); void Look(); void Lines(); void Crowd(float Dt); void Rack(float Dt); void Noise(float Dt); void Errand(float Dt); void GrabWork(float Dt); void StripWork(float Dt); void Find(); void Save(); void Hole(); void Covers(); void Doing(float Dt); void LampsOut(); UPROPERTY() TArray<TObjectPtr<class ULocalLightComponent>> Outs; UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> OutGlass; int32 WasLamp = -1;
	/** Four small screens over the seats, and what looks out for them: ahead, behind, left, right. */ void Screens(); void Watching(float Dt); UPROPERTY() TArray<TObjectPtr<class USceneCaptureComponent2D>> Cams; UPROPERTY() TArray<TObjectPtr<class UTextureRenderTarget2D>> Shown4; float CamT = 0.f; int32 CamI = 0;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> Walls; UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Words; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lids; UPROPERTY() TObjectPtr<ADHPerson> Victim; UPROPERTY() TObjectPtr<class UPointLightComponent> Glow; FString Shown; float Slow = 0.f, Keepsake = 0.f, GrabT = 0.f, NextWord = 8.f, NoiseT = 40.f, StripBeat = 0.f, RackT = 0.f; bool bSolid = false, bLoad = false; int32 Made = 0; FDHRide Trip; bool bFound = false; FVector GrabAt = FVector(0);
};
