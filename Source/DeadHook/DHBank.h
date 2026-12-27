#pragma once
#include "DHStory.h"
#include "GameFramework/Actor.h"
#include "DHBank.generated.h"
class ADHBox; class ADHCity; class ADHPerson; class ADHThing; class UBoxComponent; class UDHState; class USceneComponent; class UStaticMeshComponent; class UAudioComponent;

/** The Mercer Savings Bank: its doors, vault, skylight, cameras and the people in it. And everything that is done about it: the four nights before the
 *  big one, the planning, and the job itself, by the front door, the roof or the back wall. Places inside are u and w: metres from the left wall, and from the street. */
UCLASS()
class ADHBank : public AActor
{
	GENERATED_BODY()
public:
	ADHBank(); static ADHBank* Get(const UObject* On); virtual void Tick(float Dt) override;
	static FVector At(double U, double W, double Z = .16) { return FVector(392. - U, -30. + W, Z) * 100.; } static FVector2D Uv(const FVector& P) { return FVector2D(392. - P.X * .01, P.Y * .01 + 30.); }
	static FString Room(const FVector2D& Q); static FString Inside(const FVector& P);
	void Open(const FString& Id, bool bOn = true, bool bNow = false); bool Shut(const FString& Id) const; void Torn(const FString& Id);
	/** One step of the story, or the whole of it in Free Roam. */
	void Start(const FString& What); void Work(float Dt); void Robot(); void Stop(); bool bOn = false; FString Stage;
	/** The planning wall. */
	void Wall(); static bool Known(const UObject* On); FString WhyNot() const;
	static int32 Prep(const UObject* On, const TCHAR* W); static void Did(const UObject* On, const TCHAR* W, int32 N);
	/** A sack, to look at. */
	static UStaticMeshComponent* Shape(AActor* Owner, USceneComponent* On, const TCHAR* Kind, const TCHAR* Mat, const FVector& Rel, const FVector& Size, const FRotator& Turn = FRotator::ZeroRotator); static UStaticMeshComponent* Sack(AActor* Owner, USceneComponent* On, const FVector& Rel, float Turn = 0.f); int32 Bags = 0;
private:
	struct FLeaf { TWeakObjectPtr<USceneComponent> Parts[2]; float Way[2] = { 1.f, 1.f }; TWeakObjectPtr<UBoxComponent> Solid; float Now = 0.f, Turn = 1.5f, Fast = 1.6f; bool bOpen = false, bGone = false, bFlap = false; FQuat Was; }; TMap<FString, FLeaf> Leaves;
	struct FCam { TWeakObjectPtr<USceneComponent> Pivot; FVector2D Uv = FVector2D(0); float Yaw = 0.f; FVector2D Dir = FVector2D(1, 0); float Seen = 0.f; bool bWorks = true; FQuat Was; }; TArray<FCam> Cams;
	struct FRoute { TArray<FVector> Path; float Pace = 1.3f, Late = 0.f, Wait = 0.f; TArray<FVector2D> Beat; int32 I = 0; bool bAsleep = false; FVector Look = FVector(0); TFunction<void()> Then; }; TMap<TWeakObjectPtr<ADHPerson>, FRoute> Routes;
	void Build(); void Pose(FLeaf& L); bool Clear(const FVector2D& A, const FVector2D& B) const; float EyeOn(const FVector2D& From, const FVector2D& Dir, float Reach, float Wide) const; float Watched(ADHPerson*& By); ADHPerson* Person(int32 Look, double U, double W, const FVector2D& Face, bool bLaw = false); ADHPerson* Guard(double U, double W, const FVector2D& Face, const TArray<FVector2D>& Beat = {}, bool bAsleep = false); void Guards(); TArray<ADHPerson*> Up() const; static TArray<FVector2D> Path(const FVector2D& A, const FVector2D& B); void Send(ADHPerson* P, const FVector2D& To, float Pace = 1.4f, TFunction<void()> Then = nullptr); void Lead(ADHPerson* P, const TArray<FVector>& Places, float Pace = 1.4f, TFunction<void()> Then = nullptr); void Walk(float Dt); void ClearPeople(); void Public(float Dt); void Bagged(); bool Along(ADHPerson* P) const { const FRoute* R = Routes.Find(P); return R && R->Path.Num(); }
	// the job, one place to be after the other
	void Go(const FString& To, const FString& Text = TEXT(""), const FVector& Mark = FVector(0)); void Mark(const FVector& P); bool Take(const FString& T, const FVector& P, float R, float Hold, TFunction<void()> Do); void Won(); void Fail(const FString& Why); void After(float Sec, TFunction<void()> Do) { Later.Add({ Sec, Do }); } void Say(const TCHAR* Who, const FString& T); void Hurry(const TCHAR* Who, const FString& T); void Hint(const TCHAR* const (*L)[2], int32 N, float Gap, float Dt);
	void Ask(const TCHAR* Who, const FString& What, std::initializer_list<const TCHAR*> Rows, TFunction<void(int32)> Did);
	void Watch(float Dt); void Alarm(ADHPerson* By); void ClockOn(float More); void Scout(float Dt); void Blue(float Dt); void Knee(int32 I); void High(float Dt); void Follow(float Dt); void Boat(float Dt); void Plan(float Dt); void Front(float Dt); void Knock(int32 I); void SendBack(); void Roof(float Dt); void WallWay(float Dt); void Vault(float Dt); void Load(float Dt); void Run(float Dt); void Home(float Dt); void Ship(float Dt); void Steal(); void PutOn(); void Heap(); void GetOff(ADHPerson* P, const FVector& To); FVector Tail() const; void CableTo(const FVector& A, const FVector& B, bool bShow); void InPlace(); void ToNight();
	static FVector Top() { return At(12., 7.55, 7.35); }
	ADHStory* Y() const; ADHNick* N() const; ADHCity* C() const; UDHState* S() const; bool Within(const FVector& P, double R) const; ADHPerson* Danny() const; ADHPerson* Sal() const;
	FString Part, WayIn; float T = 0.f, Age = 0.f, Cover = 1.f, Stare = 0.f, LineCd = 8.f, ThrowCd = 0.f, BlockCd = 25.f, SalT = 0.f, Law = -1.f, Said = 0.f, Stay = 0.f, Halt = 0.f; int32 Wrong = 0, LineI = 0, Left = 12, GuardsN = 3, CamsN = 3, Lock = 0, More = 0, Asked = 0, Shoo = 0, Total = 12, RoboAt = 0; bool bLoud = false, bKeys = false, bHooked = false, bDark = false, bFree = false, bBuilt = false, bBack = false, bThrew = false, bReal = false, bPublic = false, bAct = false; TSet<FString> Seen; FString Look; TSet<int32> Tried; TArray<FVector> Trail; TArray<TPair<float, TFunction<void()>>> Later;
	struct FHand { TWeakObjectPtr<ADHPerson> P; int32 State = 0; float T = 0.f, Slow = 2.5f, Side = 1.f; TWeakObjectPtr<UStaticMeshComponent> Bag; }; TArray<FHand> Crew; float Scuffle = 0.f; bool bDocks = false;
	UPROPERTY() TArray<TObjectPtr<ADHPerson>> Men; UPROPERTY() TArray<TObjectPtr<ADHPerson>> Folk; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> InVault; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> OnIt; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> InBox; UPROPERTY() TObjectPtr<ADHPerson> RealOne; UPROPERTY() TObjectPtr<ADHPerson> Desk; UPROPERTY() TObjectPtr<ADHCar> Unit; UPROPERTY() TObjectPtr<UAudioComponent> Bell; UPROPERTY() TObjectPtr<ADHBox> Box; UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope; UPROPERTY() TObjectPtr<UStaticMeshComponent> Cable; UPROPERTY() TObjectPtr<ADHThing> Sacked;
};
