#pragma once
#include "DHMoves.h"
#include "GameFramework/Character.h"
#include "DHNick.generated.h"
class ADHCar; class ADHThing; class ADHPerson; class USpringArmComponent; class UCameraComponent; 

/** Nick on foot and at the wheel. W A S D and the mouse, Shift runs, E gets in and out, Space is the handbrake; a gamepad works too. */
UCLASS()
class ADHNick : public ACharacter
{
	GENERATED_BODY() friend class UDHFolk;
public:
	ADHNick(const FObjectInitializer& Oi);
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override; virtual void CalcCamera(float Dt, struct FMinimalViewInfo& Out) override; virtual void Landed(const FHitResult& H) override;
	/** 1 through his eyes, 2 from behind, 3 over the shoulder; in a car 1 behind, 2 further back, 3 at the wheel, 4 bonnet, 5 bumper, 6 front wheel. */ int32 FootShot = 1, CarShot = 1; void SetShot(int32 I); bool Outside() const; /** Radians: up, left, tilted. */ void Kick(float P, float Y, float R); /** 0..1: running and jumping cost it. */ float Stamina = 1.f;
	/** Off a motorcycle, through the air; he lies there for a moment. */
	void Thrown(const FVector& Push, float Harm); float Lies = 0.f, LiesFor = 0.f; FVector LiesAt = FVector(0), Firm = FVector(0); float FirmT = 0.f; bool bLost = false;
	void GetIn(ADHCar* C); void GetOut(bool bForce = false);
	ADHCar* Nearest(float Within) const; /** Whoever is in the way hears it, standing or walking. */ void Honk();
	UPROPERTY() TObjectPtr<ADHCar> Car;
	/** For tests: what the keys would say. */
	FString Script; double Clock = 0.;
	FString Hint, Hint2; float HoldPart = 0.f;
	float Hp = 100.f, LastHurt = 0.f, Shake = 0.f; /** Seconds: from a jar, blows hurt less; from a tin, he mends by himself. */ float Numb = 0.f, Mend = 0.f; /** Seconds: running tires him less. */ float Breath = 0.f; UPROPERTY() TObjectPtr<ADHCar> LastCar; UPROPERTY() TObjectPtr<ADHThing> Thing; UPROPERTY() TObjectPtr<ADHPerson> Body; bool bMenu = false, bAiming = false;
	void Hurt(float Much, const FVector& Way, ADHPerson* By = nullptr); /** After a blow turned aside at the last moment: the next one counts double, this long. */ float Opening = 0.f; void Freeze(float Long); /** For tests. */ int32 Parried = 0, Landed1 = 0; FString LastBlow; void Face(float Y, float P) { Yaw = Y; Pitch = P; } /** What he stands in turned. */ /** For a test: hands on the gas. */ float TryG = -1.f, TryR = 0.f; float TryB = 0.f; void SetTry(float G, float R, float Br = 0.f) { TryB = Br; TryG = G; TryR = R; } void Turn(float D) { Yaw += D; BodyYaw += D; } void Put(const FVector& At, float TurnTo); float GetVelocityNow() const; bool Carrying() const { return Thing || Body; } void DropIt(float Throw = 0.f); void Punch(int32 What, bool bHeavy = false); void Shoot(); void Reload(); bool Gun() const; /** The ring of weapons: open, what is pointed at; and what the screen says. */ bool bRing = false; FString PickArm; FVector2D Point = FVector2D(0); float ShowFor = 0.f, Loading = 0.f; void Offers(TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F); void Gather(TArray<struct FDHOffer>& E, TArray<struct FDHOffer>& F); bool Clear(const FVector& At) const; FDHMoves& Moving() { return Moves; } FVector Looking() const;
	/** Moves him from place to place, through the air if need be: ropes, ladders. */
	void Along(const TArray<FVector>& P); bool Busy() const { return Way.Num() > 0 || Climb.bOn; } /** On a ladder or a fire escape: his feet, from its foot to its top, in centimetres along it. */ struct FClimb { TArray<FVector> Path; FVector Face = FVector(0), Last = FVector(0); double D = 0., Long = 0.; float Pace = 0.f; bool bOn = false; } Climb; void StartClimb(const TArray<FVector>& P, const FVector& Face1, bool bTop); void EndClimb(); void Climbing(float Dt, float Want, bool bFast, bool bLetGo); class UDHTow* Hook(const ADHCar* C) const; /** In somebody else's uniform. */ void Dress(bool bPolice); bool bBlue = false;
	/** Where he is, in the car or out of it. */
	FVector Where() const;
private:
	FTransform FromFeet(float Dt, float& Want); FTransform FromCar(float Dt, float& Want); FVector Clear(const FVector& From, const FVector& To, float Gap, bool bCars) const; FTransform View, BlendFrom, EyeRel; uint64 Seen = 0; FVector KickV = FVector(0), KickP = FVector(0), Bob = FVector(0), CamV = FVector(0), Grips = FVector(0); double EyeZ = -1e9, Stride = 0.; int32 LastStep = 0; float ViewFov = 74.f, FovNow = 74.f, Blend = 1.f, Eyes = 0.f, Shoulder = 0.f, Dip = 0.f, CamTilt = 0.f, CamLow = 0.f, LookX = 0.f, LookY = 0.f, YawSet = 0.f, Chase = 0.f, Surge = 0.f, SwingBy = 0.f, FarBack = 0.f, WasSpeed = 0.f, Hood = 0.f, Cargo = 0.f, Bend = 0.f, BodyYaw = 0.f, BodyBack = 13.f, Knees = 0.f, HeadOff = 0.f; bool bWasCar = false, bSeenOnce = false, bHeadless = false; FString SeenKind, LastHand = TEXT("crowbar");
	/** The blur of his own quick turns and speed, as in the old game. What moves by itself stays sharp. */ void Smearing(const FQuat& Look); UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Smear; FQuat WasLook = FQuat::Identity;
	UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<USpringArmComponent> Arm; UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<UCameraComponent> Eye; /** The flashlight: follows where he looks, a little late. */ UPROPERTY(VisibleAnywhere, Category = "Nick") TObjectPtr<class USpotLightComponent> Torch; bool bTorch = false;
	UPROPERTY() FDHMoves Moves; double ActCamp(class ADHCity* City, class ADHCar* Truck, float& F); void Act(class ADHCity* City, float& F, float& R, float& Gas, float& Stop, bool& bHand, bool& bRun); int32 Stage = 0; double StageAt = 0.; bool bOk = false; float Foot = 0.f;
	float Lift = 0.f, Shot = 0.f, Pressed = 0.f, PressedF = 0.f; bool bBlock = false; TArray<FVector> Way; int32 Fist = 0; FString Last; void Climbs(TArray<struct FDHOffer>& Out); void Swing(); void Armed(float Dt, bool bKeys, bool bHitL, bool bHeld); void Carried(float Dt); void PressArms(); float Breaking = 0.f; bool bTapE = false, bTapF = false, bTapL = false; bool bHoldE = false; /* a test holds E */ void Worked(const FVector& At); void Batter(ADHCar* C, const FVector& At, const FVector& Dir, bool bBar, bool bHeavy);
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Tool; UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Links; UPROPERTY() TObjectPtr<class UPointLightComponent> Blink; UPROPERTY() TObjectPtr<class USkeletalMesh> HandOf; FString InHand = TEXT("-"), HadArm; TArray<FVector> Rope, RopeWas; float Queued = 0.f, Charge = 0.f, HeldFor = 0.f, Chained = 0.f, Kicked = 0.f, KeyFor = 0.f, Glance = 0.f, Noticed = 0.f, Flash = 0.f;
	float BlockAge = 0.f, FreezeT = 0.f; bool bStrong = false; TWeakObjectPtr<ADHPerson> Aimed; FString NextBlow() const; ADHPerson* InFront(double Far, double Cone) const; float Yaw = 0.f, Pitch = -8.f, Quiet = 0.f, Logged = 0.f; int32 LastSee = 0, Presses = 0; TArray<float> Snaps; int32 Snapped = 0;
};
