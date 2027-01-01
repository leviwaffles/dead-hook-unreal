#pragma once
#include "GameFramework/Actor.h"
#include "DHCity.generated.h"
class ADHCar; class ADHPerson; class ADHNick; class UAudioComponent; class USoundAttenuation; class USoundWave;

/** One driver who isn't the player. Places are in metres on the ground: X east, Y south. */
struct FDHDriver
{
	TWeakObjectPtr<ADHCar> Car; FVector2D H = FVector2D(1, 0), Turn = FVector2D(0), Planned = FVector2D(1e9, 0); TArray<FVector2D> Path; double Cruise = 9.; float Halt = 0.f, Stuck = 0.f, Panic = 0.f, Honk = 0.f, Back = 0.f, Bail = 0.f, Lost = 0.f; bool bUnit = false, bHunter = false, bKeep = false, bLoop = false, bRush = false, bArrived = false; TArray<FVector2D> Route;
};

/** Everything alive on the streets: the lights, traffic, people, the police, and what Nick has earned. */
UCLASS()
class ADHCity : public AActor
{
	GENERATED_BODY()
public:
	ADHCity();
	static ADHCity* Get(const UObject* On);
	virtual void BeginPlay() override;
	/** A parked car the computer named, by the number of its place. */ struct FFound { uint32 Id = 0; FString Kind; FVector At = FVector(0); }; TMap<uint32, FFound> Found; TArray<FFound> Find(const FString& Kind); bool MarkCar(const FFound& F, bool bOn); void Finder(TFunction<void()> Back = nullptr); void FinderKind(const FString& Kind, TFunction<void()> Back); FString Street(const FVector& P) const;
private:
	void Places(FIntPoint K, TArray<TPair<FTransform, uint32>>& Out); FString KindAt(const TPair<FTransform, uint32>& S) const; void MindMarks(); TArray<TPair<FTransform, uint32>> All; int32 AllAt = -99; bool bMarksBack = false;
public:
	virtual void Tick(float Dt) override;
	/** 0 red, 1 amber, 2 green. */
	int32 Signal(bool bAvenue) const;
	ADHNick* Nick() const; ADHCar* Spawn(const FString& Kind, const FVector2D& At, const FVector2D& Way, bool bLaw, FLinearColor Colour);
	void Links(const FIntVector& K, TArray<FIntVector>& Out) const; void Nearest(ADHPerson* P);
	/** They are after him from now on, at least this much. */ void Alert(float H, const FVector& At) { Heat = FMath::Max(Heat, H); Unseen = 0.f; LastSeen = At; }	void Crime(float Much, const FVector& Where, const FString& Say); void Struck(ADHPerson* P, ADHCar* By, float Speed); void Crashed(ADHCar* C, float Hard); void Dropped(ADHCar* C); void Grabbing(float Dt); void Mount(ADHCar* C); void Took(ADHCar* C); void Tell(const FString& What, float Long = 4.f);
	void Sound(const TCHAR* Name, const FVector& At, float Loud, float Pitch = 1.f); UAudioComponent* Loop(const TCHAR* Name, USceneComponent* On, float Far);
	bool Sees(const FVector& From, double Reach) const;
	float Heat = 0.f, Caught = 0.f, Fade = 0.f; int32 Night = 0, Wanted = 0, Delivered = 0; int32 Cash() const; bool bHospital = false; /** Beaten and not arrested; what it cost, until the page has said so. */ bool bBeaten = false; int32 Fined = -1; /** Picked on the map: arrows lead there. */ FVector Picked = FVector(0); float Lost() const { return Unseen; } bool bSeen = false; FVector LastSeen = FVector(0); FString Message; float MessageFor = 0.f;
	/** By cell and number: who stands there, and where. */ TMap<FIntVector, TPair<TWeakObjectPtr<ADHPerson>, FVector>> Posts;
	TArray<FDHDriver> Drivers; UPROPERTY() TArray<TObjectPtr<ADHPerson>> People; UPROPERTY() TObjectPtr<ADHCar> Truck;
	static const FVector2D Yard; static const double CX, CZ; static FVector2D Crossing(int32 A, int32 B); bool AddDriver(bool bLaw, double Near, double Far); bool bDry = false; float Bolt = 0.f; void Busted(bool bHospital = false);
	/** The car parked in a place with this number, taken off the list. */ ADHCar* Stood(uint32 Id);
private:
	bool bParking = false; friend class UDHNet; void Drive(FDHDriver& D, float Dt); void Plan(FDHDriver& D, const FVector2D& C, const FVector2D* Goal); void Turn(FDHDriver& D, const FVector2D& C); FVector2D Lane(const FVector2D& P, const FVector2D& H) const; bool Inside(const FVector2D& P) const; FVector2D Cross(const FVector2D& P, const FVector2D& H) const;
	bool Hidden(const FVector& P, double Near) const; void AddPerson(double Near, double Far); /** Who stands about in the yards inside the blocks. */ int32 HangAbout(bool bFirst); void Law(float Dt); void Parked(bool bAll); FIntPoint ParkCell = FIntPoint(9999, 9999); TArray<TPair<FTransform, uint32>> Spots; TMap<uint32, TWeakObjectPtr<ADHCar>> Stand; TMap<uint32, FString> BikeAt; TMap<uint32, double> Gone; int32 Swept = 0; /** What stands at a parking place, out of what was common then. */ static FString Common(uint32 Pick, double Longest); public: static bool InWay(const ADHCar* O, const FVector& P, const FVector& F, double Long); private: int32 ParkAt = 0; void Remove(ADHCar* C); USoundWave* Wave(const TCHAR* Name);
	double Clock = 0.; float Tidy = 0.f, Look = 0.f, Dispatch = 0.f, Unseen = 0.f; int32 Looks = 0, Cars = 10, Folk = 18; bool bOwnCars = false, bOwnFolk = false; /** How many walk about, and are not on a post, a guest, a policeman or somebody in the story. */ public: int32 Walkers() const; private:
	UPROPERTY() TMap<FString, TObjectPtr<USoundWave>> Waves; UPROPERTY() TMap<int32, TObjectPtr<USoundAttenuation>> Falls; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Beds;
};
