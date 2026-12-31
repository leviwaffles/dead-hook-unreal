#pragma once
#include "GameFramework/Actor.h"
#include "DHStory.h"
#include "DHDeep.generated.h"
class ADHCar; class ADHCity; class ADHNick; class ADHPerson; class ADHPiece; class ADHTown; class UBoxComponent; class UDHState; class UPointLightComponent; class UStaticMeshComponent; class UAudioComponent;

/** What nobody has drawn on a plan: the old lines with their places, the halls behind the cabinets, the two lots at the end of the lines and the ways down to them. */
UCLASS()
class ADHDeep : public AActor
{
	GENERATED_BODY()
public:
	ADHDeep(); static ADHDeep* Get(const UObject* On); virtual void Tick(float Dt) override; virtual void BeginPlay() override;
	void Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F);
	/** Somewhere nobody calls anybody and no police come: the lines, the halls, the lots, the ramps. */
	bool Under(const FVector& P) const; /** In one of the two lots: 0, 1, or -1. */ /** The floor of the lot over or under that place, or the place itself. */ double Floor(const FVector& P) const { const FVector Q = P * .01; if (Q.X > 396.5 && Q.X < 456. && Q.Y > 21. && Q.Y < 89. && Q.Z < -18.9) return -1880.; if (Q.X > -487. && Q.X < -426.5 && Q.Y > 288. && Q.Y < 338. && Q.Z < -17.9) return -1780.; return P.Z; } static int32 Lot(const FVector& P); /** Where a long vehicle stands best in a lot. */ static FTransform Berth(int32 L);
	struct FSoul { TWeakObjectPtr<ADHPerson> P; FString Role, Pose; FVector Home = FVector(0); float Yaw = 0.f, Hp = 100.f, Up = 0.f; };
	struct FPlace { FString Id, Title, Found; FTransform At; FVector Lo, Hi; float Low = 0.f; int32 Bit = 0; TArray<TSharedPtr<FJsonValue>> Cast; TArray<FSoul> Folk; bool bFull = false; float Angry = 0.f, Calm = 0.f; bool bWasIn = false; float Talk = 3.f, Beaten = 0.f; FVector Mid() const { return At.TransformPosition((Lo + Hi) * 50.); } bool Holds(const FVector& P) const { const FVector Q = At.InverseTransformPosition(P) * .01; return Q.X > Lo.X && Q.X < Hi.X && Q.Y > Lo.Y && Q.Y < Hi.Y && Q.Z > Lo.Z && Q.Z < Hi.Z; } };
	TArray<FPlace> Places; struct FLine { FString Name; TArray<FVector> At; TArray<FVector> Way; }; FLine Lines[2]; FString Sign; bool Been(int32 Bit) const; int32 Seen() const;
	/** A car nobody will drive again: Bare: without wheels, on blocks. */
	void Husk(const FString& Kind, FLinearColor Colour, const FVector& Ground, float Yaw, bool bBare, bool bCover = false, bool bExtra = false);
	/** How far he is trusted below: -1 not welcome, 0 stranger, up to 4, one of them. */ int32 Rank() const; static const TCHAR* RankName(int32 I); void Trust(int32 By);
	FString Try(const FString& Rl, int32 Row = 0); const FString& RatName() const { return RatMesh; } int32 Souls() const { int32 N = 0; for (const FPlace& P : Places) N += P.Folk.Num(); return N; } float GateOpen = 0.f, GateWay = -1.f; float& T2(const TCHAR* W) const { return T(W); }
private:
	struct FHold { FString Set; FVector At; float R; bool bDeep; bool bShown = true, bWasDone = false; }; TArray<FHold> Holds;
	ADHCity* C() const; ADHNick* N() const; UDHState* S() const; ADHStory* Y() const; int32 K(const TCHAR* W) const; void Set(const TCHAR* W, int32 V); float& T(const TCHAR* W) const; void Earn(int32 M); bool Spend(int32 V, bool bGame = false); void Side(FPlace& P); bool bCaught = false;
	void Load(); void Stand(float Dt); void Gate(float Dt); void Tarp(float Dt); void Fill(FPlace& P); void Leave(FPlace& P); void Work(FPlace& P, float Dt); void Folk(FPlace& P, FSoul& Q, float Dt, bool bIn); void Trouble(FPlace& P); void Toll(FPlace& P, float Dt, bool bIn); void Pit(FPlace& P, float Dt, bool bIn); void Duel(FPlace& P, float Dt, bool bIn); void Rats(FPlace& P, float Dt); void Ledger(float Dt); void Run(float Dt); void Cheer(const FVector& At, bool bLoud); void Lots(float Dt);
	FSoul* One(FPlace& P, const TCHAR* Rl); FPlace* Of(const FVector& P); FPlace* ById(const TCHAR* Id); void Shout(const FString& Rl, const FString& L); static FString Word(const FString& Rl); void Act(FPlace& P, FSoul& Q); bool Fair(const FString& Rl) const { return Rl == TEXT("den_f0") || Rl == TEXT("den_f1") || (Rl == TEXT("camp_champ") && DuelT > 0.f); } static bool Tough(const FString& R) { return R == TEXT("den_door") || R == TEXT("den_guard") || R == TEXT("camp_toll"); }
	// the pages
	void Ask(FDHSheet& Q); void Guns(); void Papers(); void Cards(); void Table(int32 Bet); void Show(int32 Bet); void Dice(); void Bills(); void Loan(); void Bets(); void Sell(); void Bikes(); void Wrecked(); 
public: /** Three of them stand in each lot, with a price on the windshield. */ void Sales(float Dt); void Bought(ADHCar* V); TWeakObjectPtr<ADHCar> Sale[2][3]; TSet<int32> Sold; int32 SaleOf[2] = { -1, -1 }; float SaleIn = 0.f; static FTransform Stall(int32 L, int32 I);
private: void Crates(); void Errand(); void Jars(); void RatPage(); void Boss(); void Free(FPlace& P, FSoul& Q); TArray<ADHCar*> Standing(); void Strip(ADHCar* V, bool bTowed); int32 StripPay(const ADHCar* V) const;
	TArray<int32> Hand, House; struct FWager { int32 Who = -1, Stake = 0; }; FWager Bet; bool bBout = false; float BoutT = 0.f, Over = 0.f, Rest = 6.f, Roar = 0.f, DuelT = 0.f, RaceT = -9.f, Pace[4] = {}, RatX[4] = {}; int32 RaceOn = -1, StripAt[2] = {}; float Spark = 0.f, Flick = 0.f, Clang = 0.f, NextLook = 0.f; bool bLots[2] = {}, bPutAny = false;
	UPROPERTY() TObjectPtr<ADHPiece> GateBit; UPROPERTY() TObjectPtr<ADHPiece> TarpBit; UPROPERTY() TObjectPtr<UBoxComponent> GateBox; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Racers; UPROPERTY() TObjectPtr<ADHPerson> Taker; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Sparks; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Hum; UPROPERTY() TArray<TObjectPtr<AActor>> Wrecks; float TarpNow = 0.f; FString RatMesh; TArray<FVector> SparkAt[2];
};
