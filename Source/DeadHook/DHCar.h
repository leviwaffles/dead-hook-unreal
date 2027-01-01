#pragma once
#include "GameFramework/Pawn.h"
#include "DHCar.generated.h"
class UBoxComponent; class UStaticMeshComponent; class USpotLightComponent; class UPointLightComponent; class UStaticMesh;

/** A car: four sprung wheels under a box. Numbers are in metres in the car's old space: x right, y up, nose to -z. */
UCLASS()
class ADHCar : public APawn
{
	GENERATED_BODY()
public:
	ADHCar();
	virtual void OnConstruction(const FTransform& T) override;
	UPROPERTY() TObjectPtr<class UTexture2D> HoleTex;
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Sets it down on the ground at a place, nose towards Forward. */
	UFUNCTION(BlueprintCallable, Category = "Car") void Place(FVector Ground, FVector Forward);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FString Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> BodyMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> SteeringMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> WheelMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TObjectPtr<UStaticMesh> TwinMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector2D Axles = FVector2D(-1.5, 1.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector2D Roof = FVector2D(-.6, .8);
	/** Length, half width, height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector Size = FVector(5., .95, 1.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector SteeringAt = FVector(0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector DriverAt = FVector(0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector HeadAt = FVector(.7, .7, -2.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector TailAt = FVector(.7, .8, 2.4);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Track = .8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float TrackBack = .8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Dual = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float WheelRadius = .33f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Belt = .95f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Rock = .24f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FLinearColor Paint = FLinearColor(.02f, .03f, .05f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Age = .35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Dirt = .5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") bool bLightsOn = false;

	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UBoxComponent> Hull;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UBoxComponent> Cabin;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<USceneComponent> Visual;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UStaticMeshComponent> Steering;
	UPROPERTY(VisibleAnywhere, Category = "Car") TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	UPROPERTY(VisibleAnywhere, Category = "Car") TArray<TObjectPtr<USpotLightComponent>> Heads;
	UPROPERTY(VisibleAnywhere, Category = "Car") TObjectPtr<UPointLightComponent> Tail;

	/** Takes everything about a kind of car from Content/Data/cars.json. */
	UFUNCTION(BlueprintCallable, Category = "Car") virtual void Configure(const FString& What, FLinearColor Colour, float HowOld, float HowDirty, bool bLaw);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") bool bPolice = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Mass = 1680.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Push = 11200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Top = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") int32 Pay = 300;
	/** The gear on its back, for the tow truck. */
	UPROPERTY() TObjectPtr<class UDHTow> Gear;
	/** Whoever sits at the wheel and isn't the player. */
	UPROPERTY() TObjectPtr<class ADHPerson> Sitter; UPROPERTY() TArray<TObjectPtr<class ADHPerson>> Riders; float Hp = 100.f, Toughness = 1.f; FString Title, Plate, StoryId; /** "Full-size sedan". */ FString Sort; float Rams = 1.f; TArray<TPair<FString, float>> Bars() const { auto K = [](float V) { return FMath::Clamp(V, .05f, 1.f); }; return { { TEXT("Speed"), K((Top - 25.f) / 72.f) }, { TEXT("Pull"), K((Push / Mass - 3.5f) / 10.5f) }, { TEXT("Handling"), K((Tires - .8f) / .62f) }, { TEXT("Ramming"), K((Rams * FMath::Sqrt(Mass / 1500.f) - .3f) / 6.f) } }; } /** For Danny: hands off, repaired or painted, pieces off it. */ bool bMarked = false, bDone = false; int32 Gone = 0; bool bLocked = true, bKeep = false, bMine = false, bHot = false, bAlarm = false; float Alarm = 0.f; int32 Room() const { return Kind == TEXT("tow") || IsBike() ? 0 : Mass > 2100.f ? 12 : 5; } FVector Trunk() const { return OnGround(FVector(0., .7, Size.X * .5 + .35)); }
	static int32 PayOf(const FString& What); static FString NameOf(const FString& What);
	/** On the network: its number, whether another PC works it out, whether it is somebody's own; and the place it was parked in. */
	uint32 Net = 0, ParkId = 0; bool bPuppet = false, bTheirs = false; FVector ParkedAt = FVector(0);
	/** For sale where it stands, in one of the lots below. */ int32 Price = 0; /** When its horn last went. */ double Honked = -100.;
	/** Seconds until he has it running without a key. */ float Wire = 0.f; /** The windscreen: low edge and high edge (back, up), half as wide below and above, and how tall in the units of the old glass. */ FVector4 Pane = FVector4(0, 0, 0, 0); FVector PaneBy = FVector(0); float Sweep = 0.f; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Blades; void Wipe(float Dt); void Wheel(struct FDHMoves& M); bool bAdrift = false; float Beaten = 1.f; bool bPlayer = false, bHitched = false, bStolen = false, bSiren = false, bPaid = false; float Knock = 0.f, KnockBy = 0.f, Tires = 1.f, Hurts = 1.f, Drift = 0.f, Beta = 0.f;
	/** A place in the car's old space, in the world. */
	FVector OnGround(const FVector& P) const { return GetActorTransform().TransformPosition(Spot(P)); }
	void SetGround(const FVector& G, const FQuat& Q, /** One smooth way on from where it was, not a jump: the picture must know, or it smears. */ bool bOn = false); void SetHitched(bool bOn); void Roll(float Angle, bool bAll, bool bBack); void BeaconGlow(float G); void SetSitter(ADHPerson* P);
	/** The most the front wheels turn at this speed. */
	virtual float Lock() const; void Freeze(bool bOn);
	/** What a motorcycle does otherwise. Laden: somebody lies across the back of it. bUpFront: the rider pulls the front wheel up. */
	virtual bool IsBike() const { return false; } virtual USceneComponent* SeatOn() const; virtual FVector SeatAt(int32 Seat) const; UPROPERTY() TObjectPtr<class ADHPerson> Laden; bool bUpFront = false; static TSharedPtr<class FJsonObject> Data(const FString& What); /** Sets somebody's real hips on the seat, and his head under the roof, whatever his size. */ void Nestle(AActor* Who, class USkeletalMeshComponent* M, int32 Seat, struct FDHMoves& Mv, float Dt) const; /** Where the hips go, in the car's old space. */ FVector HipsAt(int32 Seat) const;

	/** Moved along by hand, or stood still for somebody in the back; how well the brakes bite. */ bool bStill = false; /** Parked for good: nothing pushes it, and nothing can fall away under it. */ bool bAnchored = false; /** He jumped out of it: it rolls on in gear until it stops. */ bool bCoast = false; void Anchor(bool bOn); float Stopping = 1.f;
	float Throttle = 0.f, Brake = 0.f, Steer = 0.f; bool bHandbrake = false, bDriven = false;
	/** Forward speed in metres a second. */
	float Speed = 0.f;
	/** From the car's old space to the ground space of this actor, in centimetres. */
	/** A lid or a door, by the name it has in cars.json. The body is one mesh until somebody opens something; then the pieces hang on hinges, until all is shut again. */ void Swing(const FString& Part, bool bOpen); bool IsOpen(const FString& Part) const { return Ajar.FindRef(Part).Value > 0.f; } void ShutAll(); bool bCut = false; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cuts; UPROPERTY() TObjectPtr<UPointLightComponent> TrunkLamp; TMap<FString, TPair<float, float>> Ajar; void Hinges(float Dt);
	FVector Spot(const FVector& P) const { return FVector(-P.Z, P.X, P.Y) * 100. - FVector(0, 0, HullZ()); }
private:
public:
	double HullZ() const { return ((Belt + Rock) * .5 + .05) * 100.; }
	virtual void Show(); virtual void Lamps(float BrakeNow); virtual void Drive(float Dt); void Settle();
	bool bTellHits = false; float SteerNow = 0.f, Clock = 0.f, SirenAt = 0.f, Spin[4] = {}, Comp[4] = { .14f, .14f, .14f, .14f }, Turn[4] = {}, Path = 0.f; FVector LastV = FVector(0); int32 Idle = 0;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HeadMat; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TailMat; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BeaconMat;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> BarMats; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> BarLights; UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Motor; UPROPERTY() TObjectPtr<class UAudioComponent> Yelp; UPROPERTY() TObjectPtr<class UAudioComponent> Bell; float Revs = 0.f, Pull = 0.f, Shift = 0.f, Quiet = 0.f; int32 Cog = 1; const TCHAR* EngineSort() const; UPROPERTY() TObjectPtr<class UAudioComponent> Siren; UPROPERTY() TObjectPtr<class UAudioComponent> Skid;
	virtual void PoliceKit(); virtual void Sounds(float Dt); float Slip = 0.f;
public: // ---- what shows on it. All places here are in the car's own space, metres: x right, y up, z back
	FVector4 Dents[4] = { FVector4(0, 0, 0, 0), FVector4(0, 0, 0, 0), FVector4(0, 0, 0, 0), FVector4(0, 0, 0, 0) }, Blows[4] = { FVector4(0, 0, 0, 0), FVector4(0, 0, 0, 0), FVector4(0, 0, 0, 0), FVector4(0, 0, 0, 0) }; int32 DentI = 0; float HpSeen = 100.f, Bent[4] = {}; bool bWorn = false, LampOut[2] = {};
	FVector Own(const FVector& World) const; void Dent(const FVector& At, float Much); /** A bullet went in here, that way: the place and the way in the car's own space (metres), and how wide the hole is. */ struct FHole { FVector At = FVector(0), Way = FVector(0); float R = .012f; }; TArray<FHole> Holes; int32 HoleI = 0; void Pierce(const FVector& World, const FVector& Way, float R = .012f); /** What a shot does to it, all told. */ void Riddle(const FVector& World, const FVector& Way, bool bShot); /** True when the glass falls out. */ bool Smash(const FVector& At, float Hard); /** The glass nearest to a place on the body. */ FVector Glass(const FVector& At, double Up = -1.) const;
	/** Seconds since another car pushed against it: until then it cannot be thrown up or over. */ float Bumped = 0.f, WasUp = 0.f, Came = 0.f; bool bAloft = false; UFUNCTION() void Touched(UPrimitiveComponent* Mine, AActor* Other, UPrimitiveComponent* Its, FVector Force, const FHitResult& H); void Hold(float Dt); /** For a test: as it was without that. */ bool bNoHold = false;
	void Impact(float Hit, const FVector& Dir); void Mend(); bool Marked() const { return Dents[0].W > 0. || Blows[0].W > 0. || Holes.Num(); } FString Marks() const; void Wear(const FString& M); void Crumple(); void Watch();
};
