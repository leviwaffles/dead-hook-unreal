#pragma once
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "DHTown.generated.h"
class UStaticMesh; class UBodySetup; class UMaterialInstanceDynamic; class ULocalLightComponent;

/** Many solid boxes as one thing nobody sees. */
UCLASS()
class UDHBoxes : public UPrimitiveComponent
{
	GENERATED_BODY()
public:
	UDHBoxes(); virtual UBodySetup* GetBodySetup() override { return Setup; } virtual FBoxSphereBounds CalcBounds(const FTransform& T) const override;
	/** Hangs a set of boxes on something, in its own space. */ static UDHBoxes* Hang(AActor* On, const TArray<TPair<FTransform, FVector>>& Boxes);
	UPROPERTY() TObjectPtr<UBodySetup> Setup; FBox Around = FBox(ForceInit);
};

struct FDHPart { FString Name; TWeakObjectPtr<UStaticMesh> Mesh; TArray<FTransform> At; TArray<float> Custom; int32 Per = 0; float Big = 0.f; };
struct FDHLight { FTransform At; FLinearColor Colour; float Bright = 0.f, Reach = 0.f, Angle = 0.f; bool bSpot = false, bShadow = false; };
struct FDHDecal { FTransform At; FVector Size; FString Name; FLinearColor Tint; };
struct FDHSign { FTransform At; FString Text; float High = 0.f; FLinearColor Colour; };
/** One set of scenery as it came out of the old game: a block, a room, a station. */
struct FDHSet { FString Name; TArray<FDHPart> Parts; TArray<FDHLight> Lights; TArray<FDHDecal> Decals; TArray<FDHSign> Signs; TArray<TPair<FTransform, FVector>> Boxes; TArray<FTransform> Parking; TStrongObjectPtr<UBodySetup> Solid; bool bAsked = false; TSharedPtr<struct FStreamableHandle> Handle; };
struct FDHDoorPlan { FString Set, Mesh, Kind, Title; FTransform At; float Wide = 1.f, Tall = 2.f; };

/** A set that stands somewhere. It is put up a little at a time. */
UCLASS()
class ADHPiece : public AActor
{
	GENERATED_BODY()
public:
	ADHPiece(); TSharedPtr<FDHSet> Set; int32 Part = 0, Light = 0, Decal = 0; bool bFar = false, bSolid = false, bDone = false, bLit = true;
	/** Goes on until the time is up; true when all of it is there. */
	bool Work(double Until); void SetFar(bool bOn); void SetLit(bool bOn); void Show(bool bOn);
	UPROPERTY() TArray<TObjectPtr<ULocalLightComponent>> Lamps; UPROPERTY() TArray<TObjectPtr<UActorComponent>> Small; UPROPERTY() TObjectPtr<UDHBoxes> Solid;
	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Meshes; TArray<float> Dim;
};

/** A door, a shutter: hangs on its hinge or rolls up. */
UCLASS()
class ADHDoor : public AActor
{
	GENERATED_BODY()
public:
	ADHDoor(); virtual void Tick(float Dt) override; void Setup(const FDHDoorPlan& P);
	UPROPERTY() TObjectPtr<USceneComponent> Leaf; UPROPERTY() TObjectPtr<class UBoxComponent> Solid; FString Title, Kind; float Open = 0.f, Want = 0.f, Wide = 1.f, Tall = 2.f, Way = 1.f, Hold = 0.f, Look = 0.f; bool bFixed = false; FString Locked; FVector Middle() const; void Push(const FVector& From, float Long = 3.f);
};

/** The city: thirteen by thirteen blocks that are put up round the player and taken away behind him, and everything that stands in one place. */
UCLASS()
class ADHTown : public AActor
{
	GENERATED_BODY()
public:
	ADHTown(); static ADHTown* Get(const UObject* On); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	static FTransform Xf(const TArray<TSharedPtr<class FJsonValue>>& A, int32 I = 0); static int32 KindAt(FIntPoint C); static bool Turned(FIntPoint C); static FIntPoint CellOf(const FVector& P); static FVector CellAt(FIntPoint C) { return FVector(C.X * 13200., C.Y * 8000., 0.); }
	static constexpr int32 Edge = 6; static constexpr double EX = 858., EZ = 520.;
	TSharedPtr<FDHSet> Find(const FString& Name) const { const TSharedPtr<FDHSet>* S = Sets.Find(Name); return S ? *S : nullptr; }
	/** Puts a set down for good, or finds the one that stands already. */
	ADHPiece* Put(const FString& Name, const FTransform& At = FTransform::Identity, bool bNow = false); void Take(const FString& Name); ADHPiece* Standing(const FString& Name) const; void Each(TFunctionRef<void(const FString&, ADHPiece*)> Do) const { for (const auto& F : Fixed) if (IsValid(F.Value)) Do(F.Key, F.Value); }
	/** Loaded, and with something under it: below the street the rooms come later than the block above them, and go earlier. */ bool Carries(const FVector& P, const AActor* Not = nullptr) const;
	/** The same with a texture that goes along: for whatever moves, all its walls and steel. */ static void Along(class UMeshComponent* M);
	/** Every piece that stands round that place. */ void Around(const FVector& P, TArray<ADHPiece*>& Out) const { const FIntPoint Q = CellOf(P); for (const auto* L : { &Blocks, &Tiles }) for (const auto& B : *L) if (IsValid(B.Value) && FMath::Abs(B.Key.X - Q.X) < 2 && FMath::Abs(B.Key.Y - Q.Y) < 2) Out.Add(B.Value); for (const auto& B : Fixed) if (IsValid(B.Value)) Out.Add(B.Value); }
	/** All that is near is there. */
	bool Ready() const { return bReady; } bool Settled() const { return bSettled; } int32 Frames = 0; void Parks(FIntPoint C, TArray<FTransform>& Out) const; void Fill(const FVector& P, double Seconds); bool Loaded(const FVector& P) const;
	bool Fetch(FDHSet& S) { return Ask(S, false); } FTransform Frame(FIntPoint C) const { return CellFrame(C); } /** A parking garage stands in that block. */ bool Garage(FIntPoint C) const { return KindAt(C) == 4 && FMath::Abs(C.X) <= Edge && FMath::Abs(C.Y) <= Edge && !(C.X == 0 && FMath::Abs(C.Y) <= 1) && !Sets.Contains(FString::Printf(TEXT("cell_%d_%d"), C.X, C.Y)); } const TArray<TArray<FVector>>& Climbs(FIntPoint C); /** Which way each of them is climbed; Z is 1 for a fire escape. */ const TArray<FVector>& Faces(FIntPoint C); void Power(bool bOn); bool bPower = true, bBelow = false; UMaterialInterface* Lamp(int32 I) const;
	UPROPERTY() TArray<TObjectPtr<ADHDoor>> Doors; UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Lamps; TArray<FString> LampNames; TArray<FDHDoorPlan> DoorPlans; TArray<FBox2D> Holes;
	/** Everything else in the book: nights, prices, places. */
	TSharedPtr<class FJsonObject> Book;
private:
	TMap<FString, TArray<TArray<FVector>>> Ways; TMap<FString, TArray<FVector>> Looks; void Load(); bool Ask(FDHSet& S, bool bNow); void Lay(FIntPoint C); void Cover(FIntPoint C); FTransform CellFrame(FIntPoint C) const;
	TMap<FString, TSharedPtr<FDHSet>> Sets; UPROPERTY() TMap<FString, TObjectPtr<ADHPiece>> Fixed; UPROPERTY() TMap<FIntPoint, TObjectPtr<ADHPiece>> Blocks; UPROPERTY() TMap<FIntPoint, TObjectPtr<ADHPiece>> Tiles; UPROPERTY() TMap<FIntPoint, TObjectPtr<UDHBoxes>> Floors; UPROPERTY() TArray<TObjectPtr<ADHPiece>> Closures;
	FIntPoint Here = FIntPoint(9999, 9999); bool bReady = false, bSettled = false; float Look = 0.f;
};
