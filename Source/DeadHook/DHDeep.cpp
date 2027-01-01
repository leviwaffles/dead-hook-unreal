#include "DHDeep.h"
#include "DHBike.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNet.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHTow.h"
#include "DHTown.h"
#include "DHUnder.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using FRow = FDHSheet::FRow; static FString M(int32 V) { return FString::Printf(TEXT("$%s"), *UDHState::Money(V)); }
ADHDeep::ADHDeep() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable); GateBox = CreateDefaultSubobject<UBoxComponent>(TEXT("Gate")); GateBox->SetupAttachment(RootComponent); GateBox->SetMobility(EComponentMobility::Movable); GateBox->SetBoxExtent(FVector(9., 440., 130.)); GateBox->SetCollisionProfileName(TEXT("BlockAll")); GateBox->SetCollisionObjectType(ECC_WorldStatic); GateBox->SetCollisionEnabled(ECollisionEnabled::NoCollision); /* until it hangs where it belongs: it stood in the home alley, and nobody saw it */ }
ADHDeep* ADHDeep::Get(const UObject* On) { UWorld* W = On ? On->GetWorld() : nullptr; if (!W) return nullptr; static TMap<TWeakObjectPtr<UWorld>, TWeakObjectPtr<ADHDeep>> All; TWeakObjectPtr<ADHDeep>& D = All.FindOrAdd(W); if (!D.IsValid()) { TActorIterator<ADHDeep> It(W); D = It ? *It : nullptr; } return D.Get(); }
ADHCity* ADHDeep::C() const { return ADHCity::Get(this); } ADHNick* ADHDeep::N() const { return C() ? C()->Nick() : nullptr; } UDHState* ADHDeep::S() const { return UDHState::Get(this); } ADHStory* ADHDeep::Y() const { return ADHStory::Get(this); }
int32 ADHDeep::K(const TCHAR* W) const { return S()->Prep.FindRef(FString(TEXT("deep_")) + W); } void ADHDeep::Set(const TCHAR* W, int32 V) { S()->Prep.Add(FString(TEXT("deep_")) + W, V); S()->Keep(); } float& ADHDeep::T(const TCHAR* W) const { return S()->Times.FindOrAdd(FString(TEXT("deep_")) + W); }
void ADHDeep::Earn(int32 V) { S()->Earn(V); S()->Keep(); if (V > 0) C()->Sound(TEXT("under_chime"), N()->Where(), .6f); }
bool ADHDeep::Been(int32 B) const { return (K(TEXT("been")) >> B) & 1; } int32 ADHDeep::Seen() const { int32 A = 0; for (int32 B = 3; B < 9; B++) A += Been(B); return A; }
ADHDeep::FPlace* ADHDeep::ById(const TCHAR* I) { return Places.FindByPredicate([&](const FPlace& P) { return P.Id == I; }); }
ADHDeep::FPlace* ADHDeep::Of(const FVector& Q) { return Places.FindByPredicate([&](const FPlace& P) { return P.Holds(Q); }); }
ADHDeep::FSoul* ADHDeep::One(FPlace& P, const TCHAR* R) { return P.Folk.FindByPredicate([&](const FSoul& Q) { return Q.Role == R && Q.P.IsValid(); }); }
int32 ADHDeep::Lot(const FVector& P) { const FVector Q = P * .01; if (Q.Z > -12.) return -1; return Q.X > 396.5 && Q.X < 456. && Q.Y > 21. && Q.Y < 89. ? 0 : Q.X > -487. && Q.X < -426.5 && Q.Y > 288. && Q.Y < 338. ? 1 : -1; }
FTransform ADHDeep::Berth(int32 L) { return L == 0 ? FTransform(FRotator(0., 180., 0.), FVector(42500., 5420., -1880.)) : FTransform(FRotator(0., 0., 0.), FVector(-46200., 32100., -1780.)); }
bool ADHDeep::Under(const FVector& P) const
{
	const FVector Q = P * .01; if (Q.Z > -3.) return false; if (Q.X > 330. && Q.X < 460. && Q.Y > 20. && Q.Y < 111.) return true; if (Q.X > -590. && Q.X < -425. && Q.Y > 285. && Q.Y < 350.) return true; for (const FPlace& X : Places) if (X.Holds(P)) return true;
	for (const FLine& L : Lines) for (int32 I = 0; I < L.At.Num(); I += 4) if (FVector::DistSquared2D(L.At[I], P) < 820. * 820. && FMath::Abs(L.At[I].Z - P.Z) < 650.) return true; return false;
}

void ADHDeep::BeginPlay() { Super::BeginPlay(); Load(); }
void ADHDeep::Load()
{
	FString Tx; FDHJson B; FFileHelper::LoadFileToString(Tx, *(FPaths::ProjectContentDir() / TEXT("Data/deep.json"))); if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Tx), B) || !B) { UE_LOG(LogTemp, Error, TEXT("No deep.json")); return; }
	struct FT { const TCHAR* Id; const TCHAR* Title; const TCHAR* Found; }; static const FT Ts[] = { { TEXT("den0"), TEXT("The Exchange"), TEXT("It isn't on any plan") }, { TEXT("den1"), TEXT("The Count"), TEXT("It isn't on any plan") }, { TEXT("den2"), TEXT("The Pit"), TEXT("It isn't on any plan") }, { TEXT("camp00"), TEXT("The Shanty"), TEXT("They sleep here") }, { TEXT("camp01"), TEXT("The Night Garage"), TEXT("Nobody has papers for anything") }, { TEXT("camp02"), TEXT("The Depot"), TEXT("Everything here fell off something") }, { TEXT("camp10"), TEXT("The Toll"), TEXT("Somebody has built a gate") }, { TEXT("camp11"), TEXT("The Still"), TEXT("It smells of pears and matches") }, { TEXT("camp12"), TEXT("The Bottom"), TEXT("This is as far as the line goes") } };
	int32 Bit = 0; for (const FT& Q : Ts)
	{
		const FDHJson* O; FPlace P; P.Bit = Bit++; if (!B->TryGetObjectField(Q.Id, O)) continue; P.Id = Q.Id; P.Title = Q.Title; P.Found = Q.Found; P.At = ADHTown::Xf((*O)->GetArrayField(TEXT("t"))); P.Low = (*O)->GetNumberField(TEXT("low")); P.Cast = (*O)->GetArrayField(TEXT("cast"));
		if (P.Bit < 3) { P.Lo = FVector(-10.9, -24.6, P.Low - 1.5); P.Hi = FVector(7.9, -8.6, P.Low + 4.5); } else { const auto& H = (*O)->GetArrayField(TEXT("half")); const double Hw = H[0]->AsNumber(), Up = H[1]->AsNumber(), Hf = H[2]->AsNumber(); P.Lo = FVector(-Hf - .5, -Hw - .3, -1.5); P.Hi = FVector(Hf + .5, Hw + .3, Up + .5); } Places.Add(P);
	}
	auto LotAt = [&](const TCHAR* Id, const TCHAR* Tl, const TCHAR* Fd, const FVector& Lo, const FVector& Hi, double Z, const TCHAR* Js) { FPlace P; P.Id = Id; P.Title = Tl; P.Found = Fd; P.Bit = Bit++; P.Low = Z; P.Lo = Lo; P.Hi = Hi; FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString(Js).Replace(TEXT("'"), TEXT("\""))), P.Cast); Places.Add(P); };
	LotAt(TEXT("lot0"), TEXT("Level E"), TEXT("Nobody was ever parked here"), FVector(397., 22., -20.), FVector(455., 89., -14.), -18.8, TEXT("[['lot_chop',['worker'],423.6,61.6,0.4,'idle'],['lot_wrench',['denim'],406.6,56.3,1.9,'Crouch'],['lot_wrench',['brown'],409.2,55.1,3.1,'idle'],['lot_wrench',['worker'],444.6,38.6,-1.4,'Crouch'],['lot_wrench',['denim'],449.3,38.2,-1.6,'idle'],['lot_wrench',['jacket'],409.4,69.5,0.1,'idle'],['lot_look',['hood'],424.4,62.6,2.2,'phone'],['lot_look',['coat'],398.6,47.2,-1.6,'look'],['lot_sell',['jacket'],445.6,64.6,-1.6,'idle']]"));
	LotAt(TEXT("lot1"), TEXT("Phase Two"), TEXT("Nobody comes through that wall by accident"), FVector(-486., 289., -19.), FVector(-427., 337., -12.), -17.8, TEXT("[['lot_chop',['brown'],-452.6,316.6,-0.3,'idle'],['lot_wrench',['worker'],-460.9,297.6,-1.5,'Crouch'],['lot_wrench',['denim'],-462.4,294.5,0.1,'idle'],['lot_wrench',['jacket'],-447.2,332.2,3.1,'idle'],['lot_wrench',['worker'],-448.6,327.6,1.2,'Crouch'],['lot_look',['coat'],-455.4,293.4,1.4,'idle'],['lot_look',['hood'],-432.4,293.9,-1.2,'look'],['lot_look',['woman2'],-441.8,331.6,-0.6,'idle'],['lot_sell',['jacket'],-474.0,325.6,0.0,'idle']]"));
	LotAt(TEXT("booth"), TEXT(""), TEXT(""), FVector(436., 94., -1.), FVector(456., 110., 4.), .15, TEXT("[['lot_booth',['brown'],442.4,98.2,3.14,'idle']]"));
	for (int32 I = 0; I < 2; I++) { const FDHJson O = B->GetObjectField(I ? TEXT("spur1") : TEXT("spur0")); Lines[I].Name = O->GetStringField(TEXT("name")); for (const auto& V : O->GetArrayField(TEXT("path"))) { const auto& A = V->AsArray(); Lines[I].At.Add(FVector(A[0]->AsNumber(), A[2]->AsNumber(), A[1]->AsNumber()) * 100.); Lines[I].Way.Add(FVector(A[3]->AsNumber(), A[4]->AsNumber(), 0.)); } }
	auto H = [&](const FString& Q, const FVector& At, float R, bool bDeep) { Holds.Add({ Q, At, R, bDeep }); }; for (const FPlace& P : Places) if (P.Bit < 9) H(P.Id, P.Mid(), 30.f, true); for (int32 I = 0; I < 2; I++) { const FLine& L = Lines[I]; H(FString::Printf(TEXT("spur%d"), I), (L.At[0] + L.At.Last()) * .5, L.At.Num() * .5f + 10.f, true); }
	H(TEXT("lot0"), FVector(42600., 4800., 0.), 40.f, false); H(TEXT("ramp0"), FVector(39500., 9400., 0.), 70.f, false); H(TEXT("lot1"), FVector(-45600., 31300., 0.), 40.f, false); H(TEXT("ramp1"), FVector(-53000., 33200., 0.), 65.f, false);
	// the rats run by themselves, not with the furniture
	if (ADHTown* Tn = ADHTown::Get(this)) if (const TSharedPtr<FDHSet> Q = Tn->Find(TEXT("camp11"))) for (int32 I = Q->Parts.Num() - 1; I >= 0; I--) if (Q->Parts[I].At.Num() == 4 && FMath::Abs(Q->Parts[I].At[0].GetLocation().X + 670.) < 3. && FMath::Abs(Q->Parts[I].At[0].GetLocation().Z) < 3.) { if (RatMesh.IsEmpty()) { RatMesh = Q->Parts[I].Name; Q->Parts.RemoveAt(I); } }
	UE_LOG(LogTemp, Display, TEXT("DEEP %d places, lines of %d and %d m, rat %s"), Places.Num(), Lines[0].At.Num(), Lines[1].At.Num(), *RatMesh);
}

/** Puts up what is near, and hides it from whoever is above. */
void ADHDeep::Stand(float Dt)
{
	ADHTown* Tn = ADHTown::Get(this); const FVector Me = N()->Where(); const bool bLow = Me.Z < -230.;
	for (FHold& H : Holds)
	{
		ADHPiece* P = Tn->Standing(H.Set); if (!P) { if ((bLow || !H.bDeep) && FVector::Dist2D(Me, H.At) < (H.R + 280.) * 100.) { P = Tn->Put(H.Set, H.Set.StartsWith(TEXT("den")) || H.Set.StartsWith(TEXT("camp")) ? ById(*H.Set)->At : FTransform::Identity); bPutAny = true; } if (!P) continue; }
		const bool bWant = H.Set.StartsWith(TEXT("ramp")) ? FVector::Dist2D(Me, H.At) < 16000. : Me.Z < -200. && FVector::Dist2D(Me, H.At) < (H.R + 260.) * 100.; if (bWant != H.bShown || P->bDone != H.bWasDone) { H.bShown = bWant; H.bWasDone = P->bDone; P->Show(bWant); }
	}
	for (int32 I = 0; I < 2; I++) if (!bLots[I]) if (ADHPiece* P = Tn->Standing(I ? TEXT("lot1") : TEXT("lot0"))) if (P->bSolid) { bLots[I] = true; Lots(-1.f - I); }
}

// ---- cars that go nowhere ----------------------------------------------------------------------------------------------
void ADHDeep::Husk(const FString& Kind, FLinearColor Colour, const FVector& G, float Yaw, bool bBare, bool bCover, bool bExtra)
{
	AActor* A = GetWorld()->SpawnActor<AActor>(); USceneComponent* Rt = NewObject<USceneComponent>(A); A->SetRootComponent(Rt); Rt->SetMobility(EComponentMobility::Movable); Rt->RegisterComponent(); A->SetActorLocationAndRotation(G, FRotator(0., Yaw, 0.)); auto Mesh = [&](UStaticMesh* Ms, const FTransform& X) { UStaticMeshComponent* Q = NewObject<UStaticMeshComponent>(A); Q->SetupAttachment(Rt); Q->SetMobility(EComponentMobility::Movable); Q->SetCollisionProfileName(TEXT("NoCollision")); Q->SetStaticMesh(Ms); Q->SetCullDistance(9000.f); Q->RegisterComponent(); Q->SetRelativeTransform(X); return Q; };
	ADHCar* V = GetWorld()->SpawnActorDeferred<ADHCar>(ADHCar::StaticClass(), FTransform(FVector(0, 0, -9000.))); V->Configure(Kind, Colour, .55f, 1.f, false); V->FinishSpawning(FTransform(FVector(0, 0, -9000.))); const FTransform Own(V->GetActorRotation(), V->GetActorLocation() - FVector(0, 0, V->HullZ())), Up(FVector(0, 0, bBare ? 7. : 0.)); const FVector Z = V->Size; ADHTown* Tn = ADHTown::Get(this);
	if (bCover) { if (const TSharedPtr<FDHSet> Q = Tn->Find(TEXT("cover"))) for (const FDHPart& P : Q->Parts) Mesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/%s.%s"), *P.Name, *P.Name)), P.At[0] * FTransform(FRotator(0., 90., 0.), FVector(0), FVector(Z.Y * 2.16, Z.X * .52, Z.Z * 1.02 / 1.02)))->SetCastShadow(true); }
	else { auto Same = [&](UStaticMeshComponent* O) { if (!O || !O->GetStaticMesh()) return; UStaticMeshComponent* Q = Mesh(O->GetStaticMesh(), O->GetComponentTransform().GetRelativeTransform(Own) * Up); for (int32 I = 0; I < O->GetNumMaterials(); I++) Q->SetMaterial(I, O->GetMaterial(I)); }; const TSharedPtr<FJsonObject> Dt = ADHCar::Data(Kind); UStaticMesh* Shell = bBare ? LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Cars/%s_shell.%s_shell"), *Kind, *Kind), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr; const TArray<TSharedPtr<FJsonValue>>* Pa = nullptr;
		if (!Shell || !Dt || !Dt->TryGetArrayField(TEXT("parts"), Pa)) { Same(V->Body); Same(V->Steering); }
		else // picked clean: doors, lids, glass, lamps, mirrors, grille and what was inside are gone, and there's a hole where the engine was
		{
			const TArray<TSharedPtr<FJsonValue>>* Hd = nullptr; double Ln = Z.X; Dt->TryGetNumberField(TEXT("length"), Ln); const double Hr = Dt->TryGetArrayField(TEXT("hood"), Hd) && Hd->Num() ? (*Hd)[0]->AsNumber() : 0., Fr = -Ln * .5, Wd = Z.Y - .25; const bool bBay = Hr - Fr > .7; const FTransform Bt = V->Body->GetComponentTransform().GetRelativeTransform(Own) * Up; UMaterialInterface* No = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_CarGone.M_CarGone"), nullptr, LOAD_NoWarn | LOAD_Quiet); UMaterialInterface* Br = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_CarPaintBare.M_CarPaintBare"), nullptr, LOAD_NoWarn | LOAD_Quiet); const bool bSeats = FMath::FRand() < .4f;
			static const TSet<FString> Off = { TEXT("glass"), TEXT("glass_f"), TEXT("lamp_head"), TEXT("lamp_tail"), TEXT("lamp_turn"), TEXT("lamp_rev"), TEXT("reflector"), TEXT("mirror"), TEXT("chrome"), TEXT("grate"), TEXT("plate"), TEXT("radio"), TEXT("gauges"), TEXT("beacon") };
			auto Bare = [&](UStaticMesh* Ms, const FTransform& X) { if (!Ms) return; UStaticMeshComponent* Q = Mesh(Ms, X); const TArray<FName> Sl = Q->GetMaterialSlotNames(); for (int32 I = 0; I < Sl.Num(); I++) { const FString Nm = Sl[I].ToString(); const int32 B = V->Body->GetMaterialIndex(Sl[I]); UMaterialInterface* M = B >= 0 ? V->Body->GetMaterial(B) : nullptr; if (No && (Off.Contains(Nm) || (Nm == TEXT("seat") && !bSeats))) { Q->SetMaterial(I, No); continue; } const UMaterial* Bs = M ? M->GetMaterial() : nullptr; if (Br && Bs && Bs->GetName().StartsWith(TEXT("M_CarPaint"))) { UMaterialInstanceDynamic* Dy = UMaterialInstanceDynamic::Create(Br, Q); Dy->K2_CopyMaterialInstanceParameters(M); Dy->SetVectorParameterValue(TEXT("bare"), bBay ? FLinearColor(Hr - .05, Z.Y - .13, -Fr - .16, 0.f) : FLinearColor(-99.f, 0.f, 0.f, 0.f)); M = Dy; } if (M) Q->SetMaterial(I, M); } };
			Bare(Shell, Bt); const int32 Left = FMath::RandRange(0, Pa->Num() * 2); bool bLies = false; for (int32 I = 0; I < Pa->Num(); I++)
			{
				const TSharedPtr<FJsonObject> P = (*Pa)[I]->AsObject(); const int32 Tg = int32(P->GetNumberField(TEXT("tag"))); const auto& Pv = P->GetArrayField(TEXT("pivot")); const bool bRight = P->GetStringField(TEXT("kind")) == TEXT("door") && Pv[0]->AsNumber() > .3; if (I != Left && (bLies || !bRight)) continue; UStaticMesh* Ms = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Cars/%s_part%d.%s_part%d"), *Kind, Tg, *Kind, Tg), nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (I == Left) Bare(Ms, Bt); else { bLies = true; Bare(Ms, FTransform(FVector(Pv[2]->AsNumber() * 100., -Pv[0]->AsNumber() * 100., 0.)) * FTransform(FQuat(FVector::XAxisVector, UE_HALF_PI)) * FTransform(FRotator(0., FMath::FRandRange(-14.f, 14.f), 0.)) * FTransform(FVector(-Pv[2]->AsNumber() * 100., Z.Y * 100. + 175., 9.))); } // one door lies beside it
			}
			if (bBay) { auto Bit = [&](const TCHAR* Sh, const TCHAR* Mt, double X0, double Y0, double Z0, const FVector& Sz, const FRotator& Rt1 = FRotator::ZeroRotator) { UStaticMeshComponent* Q = Mesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Sh, Sh)), FTransform(Rt1, FVector(-Z0, X0, Y0) * 100., Sz) * Bt); Q->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Cars/Mat/P_%s.P_%s"), Mt, Mt))); }; /* sizes: along, across, up */
				const double Md = (Hr + Fr) * .5, Lg = Hr - Fr - .24, Hi = Z.Z * .5; Bit(TEXT("Cube"), TEXT("under"), 0., .30, Md, FVector(Lg, Wd * 2., .02)); Bit(TEXT("Cube"), TEXT("under"), 0., (.30 + Hi) * .5, Hr - .06, FVector(.03, Wd * 2., Hi - .30)); for (double Sd : { -1., 1. }) Bit(TEXT("Cube"), TEXT("steel"), Sd * .40, .37, Md, FVector(Lg, .07, .11)); Bit(TEXT("Cube"), TEXT("steel"), 0., .36, Md + Lg * .12, FVector(.10, .80, .06)); Bit(TEXT("Cube"), TEXT("steel"), 0., Hi - .06, Fr + .20, FVector(.05, Wd * 2., .05));
				Bit(TEXT("Cylinder"), TEXT("rubber"), .22, .50, Hr - .28, FVector(.045, .045, .42), FRotator(62., 20., 0.)); Bit(TEXT("Cylinder"), TEXT("rubber"), -.30, .44, Hr - .34, FVector(.03, .03, .50), FRotator(74., -35., 0.)); Bit(TEXT("Cylinder"), TEXT("rubber"), .10, .42, Fr + .42, FVector(.05, .05, .34), FRotator(-58., 15., 0.)); Bit(TEXT("Cylinder"), TEXT("yellow"), -.12, .46, Hr - .24, FVector(.010, .010, .40), FRotator(50., 8., 0.)); }
		}
		if (!bBare) for (UStaticMeshComponent* W : V->Wheels) Same(W); else if (const TSharedPtr<FDHSet> Q = Tn->Find(TEXT("cinder"))) for (double Ax : { V->Axles.X + .55, V->Axles.Y - .55 }) for (double Sd : { -1., 1. }) for (const FDHPart& P : Q->Parts) Mesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/%s.%s"), *P.Name, *P.Name)), P.At[0] * FTransform(FVector(-Ax * 100., Sd * (Z.Y - .32) * 100., -8.))); }
	UBoxComponent* Bx = NewObject<UBoxComponent>(A); Bx->SetupAttachment(Rt); Bx->SetMobility(EComponentMobility::Movable); Bx->SetBoxExtent(FVector(Z.X * 50., Z.Y * 100., Z.Z * 50.)); Bx->SetCollisionProfileName(TEXT("BlockAll")); Bx->SetCollisionObjectType(ECC_WorldStatic); Bx->RegisterComponent(); Bx->SetRelativeLocation(FVector(0, 0, Z.Z * 50.)); V->Destroy();
	if (bExtra) { Wrecks.Add(A); if (Wrecks.Num() > 4) { if (IsValid(Wrecks[0])) Wrecks[0]->Destroy(); Wrecks.RemoveAt(0); } }
}
/** What stands in the lots; and later the small life of them: sparks, a bad tube, a radio. */
void ADHDeep::Lots(float Dt)
{
	if (Dt < 0.f)
	{
		const int32 L = Dt < -1.5f ? 1 : 0; const double Z = L ? -17.8 : -18.8; struct FH { const TCHAR* K; double X, Y, W; int32 St; }; static const FLinearColor Co[] = { { .20f, .015f, .012f }, { .015f, .03f, .10f }, { .03f, .05f, .035f }, { .24f, .23f, .19f }, { .012f, .012f, .013f }, { .10f, .11f, .12f }, { .13f, .07f, .025f } }; int32 I = 0;
		static const FH A[] = { { TEXT("luxury"), 403.05, 25., 90., 2 }, { TEXT("sports"), 406.15, 25.1, 90., 0 }, { TEXT("euro"), 412.3, 24.9, -90., 0 }, { TEXT("turbo"), 415.45, 25., 90., 2 }, { TEXT("wagon"), 421.6, 25.1, 90., 0 }, { TEXT("gt"), 427.8, 24.9, 90., 2 }, { TEXT("exec"), 430.95, 25., 90., 0 }, { TEXT("muscle"), 403.05, 36.3, -90., 0 }, { TEXT("roadster"), 411.4, 36.3, 90., 2 }, { TEXT("personal"), 420.9, 36.2, -90., 0 }, { TEXT("muscle"), 404.6, 58.4, 74., 1 }, { TEXT("luxury"), 443.2, 40.9, 86., 1 }, { TEXT("euro"), 406., 66.8, 8., 1 } };
		static const FH B[] = { { TEXT("gt"), -478., 298.4, 60., 1 }, { TEXT("luxury"), -471., 303., 85., 0 }, { TEXT("muscle"), -463., 299.6, 12., 1 }, { TEXT("sports"), -449.6, 295., 80., 2 }, { TEXT("wagon"), -444.8, 296., 95., 0 }, { TEXT("exec"), -430., 306., 170., 0 }, { TEXT("turbo"), -450.6, 329.6, 20., 1 }, { TEXT("roadster"), -436., 326.4, 100., 2 }, { TEXT("euro"), -474., 332., 92., 0 }, { TEXT("personal"), -457.6, 333.6, 5., 1 } };
		auto Put = [&](const FH& Q) { Husk(Q.K, Co[(I * 3 + L) % 7], FVector(Q.X, Q.Y, Z) * 100., Q.W, Q.St == 1, Q.St == 2); if (Q.St == 1) SparkAt[L].Add(FVector(Q.X, Q.Y, Z + .7) * 100.); I++; }; if (L) for (const FH& Q : B) Put(Q); else for (const FH& Q : A) Put(Q);
		for (int32 J = 0; J < 2; J++) { USceneComponent* At = NewObject<USceneComponent>(this); At->SetupAttachment(RootComponent); At->RegisterComponent(); At->SetWorldLocation(J ? FVector(L ? -45260. : 42400., L ? 31400. : 3000., Z * 100. + 350.) : FVector(L ? -46200. : 40900., L ? 29340. : 5400., Z * 100. + 110.)); if (UAudioComponent* Q = C()->Loop(J ? TEXT("under_wind") : L ? TEXT("radio_blue_1") : TEXT("radio_fuse_2"), At, J ? 5000.f : 2600.f)) { Q->SetVolumeMultiplier(J ? .3f : .34f); Hum.Add(Q); } }
		{ UPointLightComponent* Q = NewObject<UPointLightComponent>(this); Q->SetupAttachment(RootComponent); Q->SetMobility(EComponentMobility::Movable); Q->SetIntensityUnits(ELightUnits::Candelas); Q->SetLightColor(FLinearColor(1.f, .72f, .40f)); Q->SetIntensity(9.f); Q->SetAttenuationRadius(950.f); Q->SetSourceRadius(5.f); Q->SetCastShadows(false); Q->MaxDrawDistance = 6000.f; Q->RegisterComponent(); Q->SetWorldLocation(L ? FVector(-47430., 32390., -1500.) : FVector(44700., 6380., -1600.)); } // a work lamp over the man with the keys
		if (!Sparks.Num()) for (int32 J = 0; J < 2; J++) { UPointLightComponent* Q = NewObject<UPointLightComponent>(this); Q->SetupAttachment(RootComponent); Q->SetMobility(EComponentMobility::Movable); Q->SetIntensityUnits(ELightUnits::Candelas); Q->SetLightColor(FLinearColor(.62f, .80f, 1.f)); Q->SetIntensity(0.f); Q->SetAttenuationRadius(1100.f); Q->SetCastShadows(true); Q->SetVolumetricScatteringIntensity(1.f); Q->RegisterComponent(); Q->SetVisibility(false); Sparks.Add(Q); } return;
	}
	const int32 L = Lot(N()->Where()); if (L < 0 || !SparkAt[L].Num()) { for (UPointLightComponent* Q : Sparks) Q->SetVisibility(false); return; } Spark += Dt;
	for (int32 J = 0; J < Sparks.Num(); J++) { const float Ph = FMath::Fmod(Spark + J * 3.7f, J ? 9.f : 7.f); const bool bOn = Ph < 1.7f && FMath::FRand() < .7f; Sparks[J]->SetVisibility(bOn); if (Ph < Dt * 1.5f) { Sparks[J]->SetWorldLocation(SparkAt[L][FMath::RandRange(0, SparkAt[L].Num() - 1)] + FVector(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-70.f, 70.f), 0.)); C()->Sound(TEXT("chain"), Sparks[J]->GetComponentLocation(), .28f, 2.1f); } if (bOn) Sparks[J]->SetIntensity(FMath::FRandRange(12.f, 60.f)); }
	Clang -= Dt; if (Clang <= 0.f) { Clang = FMath::FRandRange(.5f, 4.f); C()->Sound(TEXT("clank"), SparkAt[L][FMath::RandRange(0, SparkAt[L].Num() - 1)], FMath::FRandRange(.12f, .34f), FMath::FRandRange(1.1f, 1.9f)); }
	if (L == 0) if (ADHPiece* P = ADHTown::Get(this)->Standing(TEXT("lot0"))) if (P->bDone && P->Lamps.Num() > 6) { Flick += Dt; for (int32 I : { 2, 5 }) { const float F = FMath::Fmod(Flick * (I == 2 ? 1.f : .7f), 6.f); const bool bOn = !(F < .9f && FMath::FRand() < .5f); if (IsValid(P->Lamps[I]) && P->Lamps[I]->IsVisible() != bOn) { P->Lamps[I]->SetVisibility(bOn); if (bOn) C()->Sound(TEXT("under_click"), P->Lamps[I]->GetComponentLocation(), .2f, 1.6f); } } }
}

// ---- the two ways in from the street ---------------------------------------------------------------------------------------
void ADHDeep::Gate(float Dt)
{
	ADHTown* Tn = ADHTown::Get(this); const FVector Me = N()->Where(), G(44000., 10400., 15.); const double D = FVector::Dist2D(Me, G); if (D > 26000.) { if (IsValid(GateBit)) { GateBit->Destroy(); GateBit = nullptr; } return; }
	if (!IsValid(GateBit)) { GateBit = GetWorld()->SpawnActor<ADHPiece>(); GateBit->Set = Tn->Find(TEXT("gate0")); } if (!GateBit->bDone && GateBit->Set && Tn->Fetch(*GateBit->Set)) GateBit->Work(FPlatformTime::Seconds() + .002);
	const bool bUp = K(TEXT("gate")) > 0 && D < (Me.X < G.X ? 2800. : 1900.) && Me.Z > -900.; if (GateOpen <= 0.f) GateWay = Me.X < G.X ? 1.f : -1.f; /* away from whoever comes */ const float Was = GateOpen; GateOpen = FMath::FInterpConstantTo(GateOpen, bUp ? 1.f : 0.f, Dt, .55f); if (Was != GateOpen && (Was == 0.f || Was == 1.f)) C()->Sound(TEXT("shutter"), G, .7f, .7f);
	const FQuat Q(FVector::ZAxisVector, 1.52 * GateWay * FMath::SmoothStep(0.f, 1.f, GateOpen)); const FTransform X(Q, FVector(44000., 10840., 15.) + Q.RotateVector(FVector(0., -440., 0.))); GateBit->SetActorTransform(X); GateBox->SetWorldTransform(FTransform(Q, X.GetLocation() + FVector(0, 0, 130.))); if (GateBox->GetCollisionEnabled() == ECollisionEnabled::NoCollision) GateBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}
void ADHDeep::Tarp(float Dt)
{
	ADHTown* Tn = ADHTown::Get(this); const FVector Me = N()->Where(), G(-56080., 34465., -445.); const double D = FVector::Dist2D(Me, G); if (D > 15000.) { if (IsValid(TarpBit)) { TarpBit->Destroy(); TarpBit = nullptr; } return; }
	if (!IsValid(TarpBit)) { TarpBit = GetWorld()->SpawnActor<ADHPiece>(); TarpBit->Set = Tn->Find(TEXT("tarp1")); } if (!TarpBit->bDone && TarpBit->Set && Tn->Fetch(*TarpBit->Set)) TarpBit->Work(FPlatformTime::Seconds() + .002);
	const double Near = FMath::Max(0., FMath::Abs(Me.X - G.X) - (N()->Car ? N()->Car->Size.X * 50. : 30.)); const bool bLine = FMath::Abs(Me.Y - G.Y) < 420. && Me.Z < -500. && Me.Z > -1100.; const float Want = bLine ? FMath::Clamp(1.f - float(Near - 40.) / (N()->Car ? 260.f : 110.f), 0.f, 1.f) * (Me.X > G.X || TarpNow > .05f ? 1.f : -1.f) : 0.f; const float Was = TarpNow; TarpNow = FMath::FInterpTo(TarpNow, Want, Dt, N()->Car ? 7.f : 4.f); if (FMath::Abs(Was) < .3f && FMath::Abs(TarpNow) >= .3f) C()->Sound(TEXT("whoosh"), G, .5f, .6f);
	TarpBit->SetActorTransform(FTransform(FQuat(FVector::YAxisVector, TarpNow * 1.35 + .02 * FMath::Sin(GetWorld()->GetTimeSeconds() * 1.3)), G));
}

// ---- who is there --------------------------------------------------------------------------------------------------------
void ADHDeep::Fill(FPlace& P)
{
	P.bFull = true; P.Angry = 0.f; P.Beaten = 0.f; for (const auto& V : P.Cast)
	{
		const auto& A = V->AsArray(); const FString Rl = A[0]->AsString(), Look = A[1]->AsArray()[0]->AsString(); const double Th = A[4]->AsNumber(); FSoul Q; Q.Role = Rl; Q.Pose = A[5]->AsString(); Q.Home = P.At.TransformPosition(FVector(A[2]->AsNumber(), A[3]->AsNumber(), P.Low) * 100.); Q.Yaw = P.At.TransformVectorNoScale(FVector(-FMath::Sin(Th), -FMath::Cos(Th), 0.)).Rotation().Yaw;
		ADHPerson* M2 = ADHPerson::Make(this, Q.Home, Q.Yaw, ADHPerson::LookOf(Look)); M2->Tags.Add(TEXT("deep")); M2->Who = Word(Rl); if (Tough(Rl)) { M2->Hp = P.Id == TEXT("camp10") ? 85.f : 95.f; M2->Might = P.Id == TEXT("camp10") ? 1.f : 1.25f; } Q.Hp = M2->Hp;
		const FString Ps = Q.Pose; M2->bSitting = Ps == TEXT("sit"); if (M2->bSitting) { M2->GetCharacterMovement()->DisableMovement(); M2->SetActorLocation(Q.Home + FVector(0, 0, 91. - 2.), false, nullptr, ETeleportType::TeleportPhysics); } M2->Body().Special = Ps == TEXT("look") ? TEXT("Around") : Ps == TEXT("phone") ? TEXT("Phone") : Ps == TEXT("crouch") || Ps == TEXT("Crouch") ? TEXT("Crouch") : Ps == TEXT("angry") ? TEXT("Angry") : P.Folk.Num() % 3 == 1 ? TEXT("Around") : TEXT(""); Q.P = M2; P.Folk.Add(Q);
	}
	UE_LOG(LogTemp, Display, TEXT("DEEP %s has %d people"), *P.Id, P.Folk.Num());
}
void ADHDeep::Leave(FPlace& P) { for (FSoul& Q : P.Folk) if (ADHPerson* X = Q.P.Get()) if (X->Mood != ADHPerson::Held && X->Mood != ADHPerson::Stowed) { C()->People.Remove(X); X->Destroy(); } P.Folk.Reset(); P.bFull = false; if (P.Id == TEXT("den2")) bBout = false; if (P.Id == TEXT("camp12")) DuelT = 0.f; }
FString ADHDeep::Word(const FString& R)
{
	static const TMap<FString, FString> W = { { TEXT("den_door"), TEXT("DOORMAN") }, { TEXT("den_guard"), TEXT("GUARD") }, { TEXT("den_guns"), TEXT("GUN MAN") }, { TEXT("den_forger"), TEXT("FORGER") }, { TEXT("den_doctor"), TEXT("DOCTOR") }, { TEXT("den_dealer"), TEXT("DEALER") }, { TEXT("den_dice"), TEXT("DICE MAN") }, { TEXT("den_printer"), TEXT("PRINTER") }, { TEXT("den_shark"), TEXT("LENDER") }, { TEXT("den_bar"), TEXT("BARMAID") }, { TEXT("den_book"), TEXT("BOOKIE") }, { TEXT("den_shout"), TEXT("ANGRY MAN") }, { TEXT("den_tied"), TEXT("TIED MAN") }, { TEXT("camp_rag"), TEXT("RAG MAN") }, { TEXT("camp_chop"), TEXT("BIKE MAN") }, { TEXT("camp_wrench"), TEXT("MECHANIC") }, { TEXT("lot_wrench"), TEXT("MECHANIC") }, { TEXT("camp_crate"), TEXT("CRATE MAN") }, { TEXT("camp_run"), TEXT("MAN IN A COAT") }, { TEXT("camp_toll"), TEXT("TOLL MAN") }, { TEXT("camp_still"), TEXT("DISTILLER") }, { TEXT("camp_rats"), TEXT("RAT MAN") }, { TEXT("camp_champ"), TEXT("CHAMPION") }, { TEXT("camp_boss"), TEXT("THE LAST MAN") }, { TEXT("camp_home"), TEXT("SOMEBODY") }, { TEXT("lot_chop"), TEXT("CREW BOSS") }, { TEXT("lot_sell"), TEXT("MAN WITH KEYS") }, { TEXT("lot_booth"), TEXT("GARAGE MAN") } }; const FString* X = W.Find(R); return X ? *X : FString(TEXT("SOMEBODY"));
}
static FString Line(const FString& R)
{
	static const TMap<FString, TArray<FString>> L = {
		{ TEXT("den_door"), { TEXT("You didn't see a cabinet. There is no cabinet"), TEXT("Hands where I can see them. Good. Go on"), TEXT("Nobody comes down here by accident twice"), TEXT("You break it, you owe for it") } }, { TEXT("den_guard"), { TEXT("Don't touch what you can't pay for"), TEXT("Keep it moving") } }, { TEXT("den_guns"), { TEXT("No numbers on any of them. Don't ask where they went"), TEXT("It works. I tried it. Don't ask on what") } }, { TEXT("den_forger"), { TEXT("Who would you like to be?"), TEXT("Nice face. Shame about the paperwork") } }, { TEXT("den_doctor"), { TEXT("I was a real one, for a while"), TEXT("Bite on this"), TEXT("Don't bleed on the cot") } },
		{ TEXT("den_dealer"), { TEXT("Cards don't care who you are"), TEXT("Sit down. Lose a little") } }, { TEXT("den_dice"), { TEXT("Come on, seven. Be nice to me"), TEXT("Again. It has to come. It has to") } }, { TEXT("den_printer"), { TEXT("Still wet. Don't fold it"), TEXT("They never look at the president's ears") } }, { TEXT("den_shark"), { TEXT("Of course I trust you. I know where you sleep"), TEXT("Money is never the problem. Time is") } }, { TEXT("den_bar"), { TEXT("It was whiskey when it came in"), TEXT("One glass. We have one glass") } }, { TEXT("den_book"), { TEXT("Money down, then names"), TEXT("The big one eats nails. The other one eats the big one") } }, { TEXT("den_shout"), { TEXT("Where is it? I can do this all night!"), TEXT("Last time I ask nicely!") } }, { TEXT("den_tied"), { TEXT("Please. I have a cat"), TEXT("I don't know any Lou!") } }, { TEXT("den_deal"), { TEXT("It's all there. Count it"), TEXT("Same time Thursday, other hole") } }, { TEXT("den_look"), { TEXT("Eyes front"), TEXT("What are you looking at"), TEXT("I was never here. You neither"), TEXT("Is that the tow guy?") } },
		{ TEXT("camp_rag"), { TEXT("Everything is worth something. Less than you think"), TEXT("I don't ask whose it was") } }, { TEXT("camp_chop"), { TEXT("Ride it in, walk out richer"), TEXT("Give me twenty minutes and its mother won't know it") } }, { TEXT("camp_wrench"), { TEXT("Hold the lamp. No, higher"), TEXT("This bolt has it in for me") } }, { TEXT("camp_crate"), { TEXT("Nobody has opened it. That's the charm"), TEXT("It rattles. That's a good sign") } }, { TEXT("camp_run"), { TEXT("Don't open it, don't drop it, don't be late"), TEXT("You have wheels? Good") } }, { TEXT("camp_toll"), { TEXT("The tunnel is free. Walking out of it isn't"), TEXT("Twenty. It was ten, but there's you") } }, { TEXT("camp_still"), { TEXT("Don't light anything near it"), TEXT("Good for the heart. Bad for the eyes") } }, { TEXT("camp_rats"), { TEXT("Number three has a cough, but he's hungry"), TEXT("They're not rats. They're athletes") } }, { TEXT("camp_champ"), { TEXT("You look like you'd make a nice sound"), TEXT("Bare hands. No crying") } }, { TEXT("camp_boss"), { TEXT("You came all the way down. Everybody who does wants something"), TEXT("Up there they have laws. Down here they have me") } }, { TEXT("camp_home"), { TEXT("Shut the door. Oh. There is no door"), TEXT("Is it still raining up there?"), TEXT("Don't go further in. They're not like us"), TEXT("I used to drive one of these") } },
		{ TEXT("lot_sell"), { TEXT("They all start. I never said they stop"), TEXT("It'll get you up the ramp. After that it's your problem"), TEXT("No refunds. No questions. No second gear, on some") } }, { TEXT("lot_chop"), { TEXT("Leave the keys. Leave the car, too"), TEXT("Twenty minutes and it was never a car"), TEXT("If it's got wheels, it's got a price") } }, { TEXT("lot_wrench"), { TEXT("Watch your eyes"), TEXT("Whose is this? No. Don't tell me"), TEXT("Nobody parks on E. That's the beauty of it") } }, { TEXT("lot_booth"), { TEXT("Lower level's closed. Flooding. Been flooding since seventy-nine"), TEXT("You want to park, there's three floors up") } }, { TEXT("lot_look"), { TEXT("You didn't come from up there, did you?"), TEXT("Kill the high beams") } }
	}; const TArray<FString>* A = L.Find(R); return A ? (*A)[FMath::RandRange(0, A->Num() - 1)] : FString();
}
void ADHDeep::Shout(const FString& R, const FString& L) { if (ADHStory* Q = Y()) if (!L.IsEmpty() && (!Q->Busy() || !Q->Lines.Num())) Q->Say(Word(R), L); }
void ADHDeep::Cheer(const FVector& At, bool bLoud) { C()->Sound(*FString::Printf(TEXT("crowd_cheer_%d"), FMath::RandRange(0, 2)), At + FVector(0, 0, 120.), bLoud ? .7f : .4f); }

/** Somebody was hit in here. No police: they see to it themselves. */
void ADHDeep::Trouble(FPlace& P)
{
	const bool bNew = P.Angry <= 0.f, bGang = P.Id == TEXT("camp10"); if (bNew)
	{
		bool bFell = false; for (const FSoul& Q : P.Folk) bFell |= Q.P.IsValid() && Q.P->Mood == ADHPerson::Down && !Q.P->bTied; if (Rank() >= 2 && !bFell && P.Calm <= 0.f && !bCaught) { P.Calm = 90.f; Trust(-20); for (FSoul& Q : P.Folk) if (Q.P.IsValid() && Q.P->Mood == ADHPerson::Wait) { Shout(Q.Role, TEXT("Easy! He's one of ours. Watch your hands, will you!")); break; } return; } Trust(bCaught ? 0 : bGang ? -15 : -45);
	}
	P.Angry = Rank() < 0 ? 70.f : Rank() >= 2 ? 25.f : 45.f; bool bSaid = !bNew; for (FSoul& Q : P.Folk) if (ADHPerson* X = Q.P.Get()) { X->Pause = 0.f; if (Tough(Q.Role) && X->Mood != ADHPerson::Down) { X->bSitting = false; X->Body().Special = TEXT(""); X->Attack(N()); if (!bSaid) { bSaid = true; Shout(Q.Role, FMath::RandBool() ? TEXT("That's it. Get him out of here!") : TEXT("Wrong place for that, friend!")); } } } if (P.Id == TEXT("den2")) bBout = false;
}
/** One of them: whoever goes for him in their place has the strong ones to deal with. */
void ADHDeep::Side(FPlace& P)
{
	ADHPerson* F = nullptr; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Mood == ADHPerson::Fight && It->Foe.Get() == N() && !It->Tags.Contains(TEXT("deep")) && FVector::Dist(It->GetActorLocation(), N()->Where()) < 1500.) { F = *It; break; } if (!F) return; for (FSoul& Q : P.Folk) if (ADHPerson* X = Q.P.Get()) if (Tough(Q.Role) && X->Mood == ADHPerson::Wait) { X->bSitting = false; X->Body().Special = TEXT(""); X->Attack(F); }
}
void ADHDeep::Folk(FPlace& P, FSoul& Q, float Dt, bool bIn)
{
	ADHPerson* X = Q.P.Get(); if (!X || X->bAdrift) return; const FVector Me = N()->Where(); if (X->Hp < Q.Hp - .5f) { if (!Fair(Q.Role) && FVector::Dist(X->GetActorLocation(), Me) < 4000.) Trouble(P); else if (Q.Role != TEXT("camp_champ") && bBout) {} } Q.Hp = X->Hp;
	if (X->Mood == ADHPerson::Down) { Q.Up += Dt; const bool bToll = P.Id == TEXT("camp10") && Tough(Q.Role); if (!Fair(Q.Role) && !X->bDeadNow && !X->bTied && Q.Up > (bToll ? 32.f : 26.f) && P.Angry <= 0.f && (bToll || Q.Up > 40.f || !bIn)) { FVector At = X->Lying(); FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, At + FVector(0, 0, 60.), At - FVector(0, 0, 250.), FCollisionObjectQueryParams(ECC_WorldStatic))) At = H.ImpactPoint; X->WakeUp(At); X->Hp = Q.Hp = 85.f; Q.Up = 0.f; } return; } Q.Up = 0.f;
	if (X->Mood == ADHPerson::Fight) { const ADHPerson* Fo = Cast<ADHPerson>(X->Foe.Get()); if (P.Angry <= 0.f && !Fair(Q.Role) && !(Fo && Fo->Mood != ADHPerson::Down)) { X->Mood = ADHPerson::Wait; X->Foe = nullptr; X->Body().bGuard = false; } return; }
	if (X->Mood != ADHPerson::Wait) return; const FVector At = X->GetActorLocation(); if (FVector::Dist2D(At, Q.Home) > (X->bSitting ? 60. : 120.) && P.Angry <= 0.f) { X->GoTo(Q.Home, 1.4f); return; }
	static const TSet<FString> Turns = { TEXT("den_door"), TEXT("den_guns"), TEXT("den_forger"), TEXT("den_shark"), TEXT("den_book"), TEXT("den_bar"), TEXT("den_doctor"), TEXT("camp_rag"), TEXT("camp_chop"), TEXT("camp_crate"), TEXT("camp_run"), TEXT("camp_toll"), TEXT("camp_still"), TEXT("camp_rats"), TEXT("lot_chop"), TEXT("lot_sell"), TEXT("lot_booth") }; const float Yw = Turns.Contains(Q.Role) && FVector::Dist(At, Me) < 400. ? (Me - At).Rotation().Yaw : Q.Yaw; X->SetActorRotation(FMath::RInterpTo(X->GetActorRotation(), FRotator(0., Yw, 0.), Dt, 4.f));
}
void ADHDeep::Work(FPlace& P, float Dt)
{
	const FVector Me = N()->Where(); const double D = FVector::Dist(Me, P.Mid()) * .01; const double R = P.Id.StartsWith(TEXT("lot")) ? 62. : 38.; const bool bIn = P.Holds(Me);
	if (!P.bFull) { if (D < R) { ADHTown* Tn = ADHTown::Get(this); const ADHPiece* Q = P.Id == TEXT("booth") ? nullptr : Tn->Standing(P.Id); if (P.Id == TEXT("booth") ? Tn->Settled() : Q && Q->bSolid) Fill(P); } return; }
	if (D > R + 32.) { Leave(P); return; } P.Folk.RemoveAll([](const FSoul& Q) { const ADHPerson* X = Q.P.Get(); return !X || X->Mood == ADHPerson::Held || X->Mood == ADHPerson::Stowed; }); P.Angry = FMath::Max(0.f, P.Angry - Dt); P.Calm = FMath::Max(0.f, P.Calm - Dt); if (Rank() >= 4 && bIn && P.Angry <= 0.f) Side(P);
	if (bIn && P.Bit < 11 && !Been(P.Bit)) { Set(TEXT("been"), K(TEXT("been")) | (1 << P.Bit)); C()->Tell(P.Title + TEXT(". ") + P.Found, 5.f); } else if (bIn && !P.bWasIn && !P.Title.IsEmpty()) C()->Tell(P.Title + TEXT(".  ") + RankName(Rank()), 3.f); P.bWasIn = bIn;
	for (FSoul& Q : P.Folk) Folk(P, Q, Dt, bIn); P.Talk -= Dt; if (P.Talk <= 0.f && bIn && P.Angry <= 0.f) { P.Talk = FMath::FRandRange(7.f, 13.f); TArray<FSoul*> L; for (FSoul& Q : P.Folk) if (Q.P.IsValid() && Q.P->Mood == ADHPerson::Wait && FVector::Dist(Q.P->GetActorLocation(), Me) < 750.) L.Add(&Q); if (L.Num() && Y()->LineFor <= 0.f) { FSoul* Q = L[FMath::RandRange(0, L.Num() - 1)]; Shout(Q->Role, Q->Role == TEXT("camp_toll") && (K(TEXT("beat")) || Rank() >= 2) ? FString(Rank() >= 2 ? TEXT("Your money's no good here. Go on through") : TEXT("Go on. Go on through")) : Line(Q->Role)); } }
	if (P.Id == TEXT("den2")) Pit(P, Dt, bIn); else if (P.Id == TEXT("camp10")) Toll(P, Dt, bIn); else if (P.Id == TEXT("camp11")) Rats(P, Dt); else if (P.Id == TEXT("camp12")) Duel(P, Dt, bIn);
}

/** Whoever goes further in without paying hears about it. Once all three are down the way is free, for a good while; nobody else down there minds. */
void ADHDeep::Toll(FPlace& P, float Dt, bool bIn)
{
	const double X = P.At.InverseTransformPosition(N()->Where()).X * .01; TArray<ADHPerson*> G; for (FSoul& Q : P.Folk) if (Tough(Q.Role) && Q.P.IsValid()) G.Add(Q.P.Get()); const bool bPaid = T(TEXT("toll")) > 0.f || Rank() >= 2;
	if (P.Beaten <= 0.f) { bool bAll = G.Num() > 0; for (ADHPerson* Q : G) bAll &= Q->Mood == ADHPerson::Down; if (bAll) { P.Beaten = .01f; P.Angry = 0.f; T(TEXT("toll")) = 1500.f; Set(TEXT("beat"), 1); C()->Tell(TEXT("Nobody left to pay. The way is free")); return; } }
	else { P.Beaten += Dt; P.Angry = 0.f; bool bUp = P.Beaten > 34.f; for (ADHPerson* Q : G) bUp &= Q->Mood != ADHPerson::Down; if (bUp) P.Beaten = 0.f; return; }
	static bool bFrom = false; if (!bIn) bFrom = X > 0.; if (bIn && !bPaid && !bFrom && P.Angry <= 0.f && X > 3.2 && G.Num()) { bCaught = true; Trouble(P); bCaught = false; C()->Tell(TEXT("You didn't pay")); }
}
void ADHDeep::Pit(FPlace& P, float Dt, bool bIn)
{
	FSoul* A = One(P, TEXT("den_f0")); FSoul* B = One(P, TEXT("den_f1")); if (!A || !B) return; ADHPerson* X[2] = { A->P.Get(), B->P.Get() }; const FVector Mid = P.At.TransformPosition(FVector(-1.5, -18.2, P.Low) * 100.);
	if (!bBout) { Rest -= Dt; for (ADHPerson* Q : X) if (Q->Mood != ADHPerson::Wait) { if (Q->Mood == ADHPerson::Down && P.Angry <= 0.f && Rest < 0.f) { Q->WakeUp(FVector(Q->Lying().X, Q->Lying().Y, Mid.Z + 5.)); Rest = 8.f; } return; } if (Rest <= 0.f && bIn && P.Angry <= 0.f) { bBout = true; BoutT = Over = 0.f; Roar = 1.f; for (int32 I = 0; I < 2; I++) { X[I]->Hp = 110.f; X[I]->Might = FMath::FRandRange(.8f, 1.3f); X[I]->Attack(X[1 - I]); } Cheer(Mid, false); } return; }
	BoutT += Dt; const bool bA = X[0]->Mood == ADHPerson::Down, bB = X[1]->Mood == ADHPerson::Down; if (!bA && !bB && Over == 0.f) { Roar -= Dt; if (Roar <= 0.f) { Roar = 2.4f; Cheer(Mid, false); } if (BoutT > 45.f) for (ADHPerson* Q : X) Q->Hp = FMath::Min(Q->Hp, 9.f); for (int32 I = 0; I < 2; I++) if (X[I]->Mood == ADHPerson::Wait) X[I]->Attack(X[1 - I]); return; }
	if (Over == 0.f) { Cheer(Mid, true); if (Bet.Who >= 0) { const bool bWon = bB == (Bet.Who == 0); if (bWon) Earn(Bet.Stake * 2); C()->Tell(bWon ? FString::Printf(TEXT("%s for the right man"), *M(Bet.Stake * 2)) : FString::Printf(TEXT("Wrong man. Your %s stays here"), *M(Bet.Stake))); Bet.Who = -1; } } Over += Dt; if (Over < 6.f) return;
	bool bBack = true; for (int32 I = 0; I < 2; I++) { ADHPerson* Q = X[I]; FSoul* Z = I ? B : A; if (Q->Mood == ADHPerson::Down) { bBack = false; const FVector L = Q->Lying(); Q->WakeUp(FVector(FMath::Clamp(L.X, Mid.X - 260., Mid.X + 260.), FMath::Clamp(L.Y, Mid.Y - 260., Mid.Y + 260.), Mid.Z + 5.)); continue; } if (Q->Mood == ADHPerson::Fight) Q->Mood = ADHPerson::Wait; Q->Foe = nullptr; Q->Body().bGuard = false; Q->Hp = 110.f; if (FVector::Dist2D(Q->GetActorLocation(), Z->Home) > 120.) { bBack = false; if (Q->Mood == ADHPerson::Wait) Q->GoTo(Z->Home, 1.4f); } } if (bBack || Over > 30.f) { bBout = false; Rest = 14.f; }
}
void ADHDeep::Duel(FPlace& P, float Dt, bool bIn)
{
	if (DuelT <= 0.f) return; DuelT += Dt; FSoul* A = One(P, TEXT("camp_champ")); if (!A) { DuelT = 0.f; return; } ADHPerson* X = A->P.Get(); if (X->Mood == ADHPerson::Down) { if (DuelT < 900.f) { DuelT = 1000.f; Earn(1200); Trust(40); Cheer(X->Lying(), true); C()->Tell(TEXT("$1,200. They step aside for you now")); } if (DuelT > 1007.f) { X->WakeUp(FVector(X->Lying().X, X->Lying().Y, A->Home.Z + 5.)); X->Hp = 130.f; A->Hp = 130.f; DuelT = 0.f; } return; }
	if (DuelT >= 1000.f) { DuelT = 0.f; return; } if (!bIn || N()->Hp <= 0.f) { C()->Tell(TEXT("He is still standing there. Your $500 isn't yours")); X->Mood = ADHPerson::Wait; X->Foe = nullptr; X->Body().bGuard = false; DuelT = 0.f; return; } if (X->Mood == ADHPerson::Wait) X->Attack(N());
}
void ADHDeep::Rats(FPlace& P, float Dt)
{
	if (!Racers.Num() && !RatMesh.IsEmpty()) for (int32 I = 0; I < 4; I++) { UStaticMeshComponent* Q = NewObject<UStaticMeshComponent>(this); Q->SetupAttachment(RootComponent); Q->SetMobility(EComponentMobility::Movable); Q->SetCollisionProfileName(TEXT("NoCollision")); Q->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/%s.%s"), *RatMesh, *RatMesh))); Q->RegisterComponent(); Racers.Add(Q); RatX[I] = -6.7f; }
	int32 First = -1; if (RaceT > -5.f) { RaceT += Dt; if (RaceT > 0.f) for (int32 I = 0; I < Racers.Num(); I++) { RatX[I] += Pace[I] * (.35f + 1.3f * FMath::Abs(FMath::Sin(RaceT * (1.1f + I * .13f) + I * 2.f))) * Dt; if (RatX[I] >= 4.5f && (First < 0 || RatX[I] > RatX[First])) First = I; } if (FMath::Fmod(RaceT + 9.f, 1.3f) < Dt) C()->Sound(TEXT("under_rat"), Racers.Num() ? Racers[0]->GetComponentLocation() : N()->Where(), .5f, FMath::FRandRange(.9f, 1.2f)); }
	for (int32 I = 0; I < Racers.Num(); I++) { const FTransform L(FRotator(0., 0., 0.), FVector(RatX[I], 4.62 + I * .42, RaceT > 0.f ? .012 * FMath::Abs(FMath::Sin(RaceT * 26. + I)) : 0.) * 100.); Racers[I]->SetWorldTransform(FTransform(FRotator(0., 90., 0.)) * L * P.At); }
	if (First >= 0) { Cheer(P.Mid(), true); const bool bWon = First == RaceOn; if (bWon) Earn(180); C()->Tell(FString::Printf(TEXT("Number %d, by a whisker. %s"), First + 1, bWon ? TEXT("$180 for you") : TEXT("Yours stopped to wash"))); RaceT = -9.f; }
}

// ---- what comes of it later -----------------------------------------------------------------------------------------------
void ADHDeep::Ledger(float Dt)
{
	float& Tl = T(TEXT("toll")); if (Tl > 0.f) { Tl -= Dt; if (Tl <= 0.f) Set(TEXT("beat"), 0); }
	for (int32 I = 0; I < 3; I++) { const FString Q = FString::Printf(TEXT("bill%d"), I); float& B = T(*Q); if (B <= 0.f) continue; B -= Dt; if (B > 0.f) continue; const int32 V = K(*Q); if (V > 0) { Earn(V); C()->Tell(FString::Printf(TEXT("Nobody looked twice. %s in real money"), *M(V))); } else { C()->Tell(TEXT("A clerk held one up to the light. The paper is gone")); if (N()->Where().Z > -200.) C()->Heat = FMath::Max(C()->Heat, .6f); } Set(*Q, 0); }
	const int32 Debt = K(TEXT("debt")); if (Debt <= 0) return; float& Due = T(TEXT("due")); Due -= Dt; const FVector Me = N()->Where(); if (Due > 0.f || N()->Car || C()->Wanted > 0 || Me.Z < 0. || Me.Z > 250. || Y()->Busy() || Y()->Night > 0 || Y()->Phase != ADHStory::Play) return;
	for (int32 I = 0; I < 12; I++) { const float A = FMath::FRand() * 360.f; const FVector G = Me + FRotator(0., A, 0.).Vector() * FMath::FRandRange(1500.f, 2400.f); FHitResult H; if (!GetWorld()->LineTraceSingleByObjectType(H, G + FVector(0, 0, 160.), G - FVector(0, 0, 260.), FCollisionObjectQueryParams(ECC_WorldStatic)) || H.ImpactPoint.Z > 40. || H.ImpactPoint.Z < -10. || GetWorld()->OverlapAnyTestByObjectType(H.ImpactPoint + FVector(0, 0, 110.), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(60.f))) continue; Due = 300.f; for (int32 J = 0; J < 2; J++) { ADHPerson* P = ADHPerson::Make(this, H.ImpactPoint + FVector(J * 90., 0, 0), A + 180.f, J ? 4 : 2); P->bFoe = true; P->bKeep = false; P->Hp = 80.f; P->Attack(N()); } C()->Tell(FString::Printf(TEXT("You owe %s. He has sent somebody"), *M(Debt))); return; }
}
/** The box for somebody on a platform. */
void ADHDeep::Run(float Dt)
{
	Sign.Reset(); float& Left = T(TEXT("run")); if (Left <= 0.f) { if (IsValid(Taker) && FVector::Dist(Taker->GetActorLocation(), N()->Where()) > 5000.) { C()->People.Remove(Taker); Taker->Destroy(); Taker = nullptr; } return; } Left -= Dt; const int32 St = FMath::Clamp(K(TEXT("run_to")), 0, 4); Sign = FString::Printf(TEXT("A box for %s   %d:%02d"), UDHUnder::Names[St], int32(Left) / 60, int32(Left) % 60);
	if (Left <= 0.f) { Set(TEXT("debt"), K(TEXT("debt")) + 400); T(TEXT("due")) = FMath::Max(T(TEXT("due")), 600.f); C()->Tell(TEXT("Too late. You owe the man with the money $400 for that box")); return; } if (IsValid(Taker)) return;
	FVector P, D; UDHUnder::Track(UDHUnder::Stations[St], P, D); const FVector In(-D.Y, D.X, 0.); const FVector At = (P + D * 6. + In * 5.) * 100. + FVector(0, 0, -905.); if (N()->Where().Z < -230. && FVector::Dist2D(N()->Where(), At) < 7000. && ADHTown::Get(this)->Standing(FString::Printf(TEXT("station%d"), St))) { Taker = ADHPerson::Make(this, At, D.Rotation().Yaw, 1); Taker->Body().Special = TEXT("Around"); Taker->Tags.Add(TEXT("deep")); }
}

void ADHDeep::Tick(float Dt)
{
	Super::Tick(Dt); ADHTown* Tn = ADHTown::Get(this); if (!Tn || !Tn->Ready() || !C() || !N() || !S() || !Y() || !Places.Num()) return; Dt = FMath::Min(Dt, .1f); Stand(Dt); Sales(Dt); Gate(Dt); Tarp(Dt); Lots(FMath::Max(Dt, .0001f)); for (FPlace& P : Places) Work(P, Dt); Ledger(Dt); Run(Dt);
	if (N()->Numb > 0.f) N()->Numb -= Dt; if (N()->Mend > 0.f) { N()->Mend -= Dt; if (N()->Hp > 0.f && N()->Hp < 100.f) N()->Hp = FMath::Min(100.f, N()->Hp + Dt * 1.6f); }
	// the cabinets: what somebody kept in there
	NextLook -= Dt; if (NextLook <= 0.f && N()->Where().Z < -500.) { NextLook = .5f; for (ADHDoor* D : Tn->Doors) if (IsValid(D) && D->Title == TEXT("Cabinet") && D->Open > .3f && FVector::Dist(D->Middle(), N()->Where()) < 350.) for (int32 I = 0; I < 3; I++) if (FVector::Dist2D(D->GetActorLocation(), Places[I].At.TransformPosition(FVector(-240., -814., 0.))) < 200. && !((K(TEXT("cab")) >> I) & 1)) { static const int32 V[] = { 22, 35, 18 }; Set(TEXT("cab"), K(TEXT("cab")) | (1 << I)); Earn(V[I]); C()->Tell(FString::Printf(TEXT("$%d in a coffee can, and no back to it"), V[I])); } }
}

// ---- business -------------------------------------------------------------------------------------------------------------
static FString Words(const FString& R)
{
	static const TMap<FString, FString> W = { { TEXT("den_guns"), TEXT("See what is on the cloth") }, { TEXT("den_forger"), TEXT("Ask about papers") }, { TEXT("den_doctor"), TEXT("Get stitched up  $30") }, { TEXT("den_dealer"), TEXT("Play twenty-one") }, { TEXT("den_dice"), TEXT("Shoot dice") }, { TEXT("den_printer"), TEXT("Ask about the wet money") }, { TEXT("den_shark"), TEXT("Talk about money") }, { TEXT("den_bar"), TEXT("Have a drink  $5") }, { TEXT("den_book"), TEXT("Bet on a fight") }, { TEXT("den_tied"), TEXT("Cut him loose") }, { TEXT("camp_rag"), TEXT("Sell something") }, { TEXT("camp_chop"), TEXT("Talk about motorcycles") }, { TEXT("camp_crate"), TEXT("Ask about the crates") }, { TEXT("camp_run"), TEXT("Ask for work") }, { TEXT("camp_toll"), TEXT("Pay the toll  $20") }, { TEXT("camp_still"), TEXT("Buy a jar") }, { TEXT("camp_rats"), TEXT("Bet on a rat") }, { TEXT("camp_champ"), TEXT("Fight him for $500") }, { TEXT("camp_boss"), TEXT("Talk to the man at the end") }, { TEXT("lot_sell"), TEXT("Buy a wreck that still drives") } }; const FString* X = W.Find(R); return X ? *X : FString();
}
void ADHDeep::Offers(ADHNick* Nk, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	if (!Places.Num() || Y()->Night > 0) return; const FVector Me = Nk->Where(); const int32 L = Lot(Me); const bool bSlow = !Nk->Car || FMath::Abs(Nk->Car->Speed) < 2.f;
	if (!K(TEXT("gate")) && FVector::Dist2D(Me, FVector(44320., 10380., 0.)) < 950. && Me.X > 43980. && Me.Z > -50. && Me.Z < 350. && bSlow) { const bool bKnown = Been(5) || Been(9); F.Add({ bKnown ? FString(TEXT("Tell him you know the people at The Depot")) : FString(TEXT("Ask about the lower level  $150")), 0.f, .2, [this, bKnown] { if (!bKnown && !Spend(150)) { C()->Tell(TEXT("Not enough money")); return; } Set(TEXT("gate"), 1); Shout(TEXT("lot_booth"), bKnown ? TEXT("Why didn't you say so? Mind your head on the way down.") : TEXT("Funny. It just stopped flooding. All the way down, and turn your lights off.")); } }); }
	if (Nk->Car) { ADHCar* V = Nk->Car; if (L >= 0 && bSlow) { if (V == C()->Truck && V->Gear && IsValid(V->Gear->Load) && !V->Gear->Load->bMine) { ADHCar* O = V->Gear->Load; F.Add({ FString::Printf(TEXT("Let them strip what you've towed  %s"), *M(StripPay(O))), .6f, .1, [this, O] { Strip(O, true); } }); } else if (V != C()->Truck && !V->bMine && !V->IsBike() && !V->bKeep) F.Add({ FString::Printf(TEXT("Let them strip it  %s"), *M(StripPay(V))), .6f, .1, [this, V] { Strip(V, false); } }); } return; }
	if (L >= 0 && !Nk->Carrying()) { ADHCar* Bv = nullptr; double Bd = 330.; for (int32 I = 0; I < 3; I++) if (ADHCar* V = Sale[L][I].Get()) if (V->Price > 0) { const FVector Q = V->GetActorTransform().InverseTransformPositionNoScale(Me); const double D = FVector2D(FMath::Max(0., FMath::Abs(Q.X) - V->Size.X * 50.), FMath::Max(0., FMath::Abs(Q.Y) - V->Size.Y * 100.)).Size(); if (D < 110. && D < Bd) { Bd = D; Bv = V; } } if (Bv) E.Add({ FString::Printf(TEXT("Buy the %s  %s"), *ADHCar::NameOf(Bv->Kind), *M(Bv->Price)), .5f, 2., [this, Bv] { if (S()->Cash < Bv->Price) C()->Tell(TEXT("Not enough money")); else Bought(Bv); } }); }
	if (Nk->Carrying()) return; if (IsValid(Taker) && T(TEXT("run")) > 0.f && FVector::Dist(FDHOffer::To(Taker->GetActorLocation()), Me) < 240.) E.Add({ TEXT("Hand over the box"), 0.f, .1, [this] { const int32 V = K(TEXT("run_pay")); T(TEXT("run")) = 0.f; Earn(V); Trust(45); static const TCHAR* Q[] = { TEXT("You never saw me"), TEXT("It's still warm. Good"), TEXT("Tell him we're square") }; Shout(TEXT("camp_run"), Q[FMath::RandRange(0, 2)]); C()->Tell(FString::Printf(TEXT("%s. Nobody signed for anything"), *M(V))); Taker->GoTo(Taker->GetActorLocation() + Taker->GetActorForwardVector() * 1200., 1.5f); } });
	FPlace* P = Of(Me); if (!P) return; FSoul* B = nullptr; double Far = 235.; for (FSoul& Q : P->Folk) { ADHPerson* X = Q.P.Get(); if (!X || X->Mood != ADHPerson::Wait || Words(Q.Role).IsEmpty()) continue; const double D = FVector::Dist(X->GetActorLocation(), Me); if (D > Far) continue; if ((Q.Role == TEXT("den_doctor") && Nk->Hp >= 99.f) || (Q.Role == TEXT("camp_toll") && (T(TEXT("toll")) > 0.f || Rank() >= 2)) || (Q.Role == TEXT("camp_rats") && RaceT > -5.f) || (Q.Role == TEXT("camp_champ") && DuelT > 0.f) || (Q.Role == TEXT("den_book") && Bet.Who >= 0)) continue; Far = D; B = &Q; } if (!B) return; FDHOffer::To(B->P->GetActorLocation());
	if (P->Angry > 0.f) return; if (Rank() < 0 && Tough(B->Role) && B->Role != TEXT("camp_toll")) return; const FString Rl = B->Role, Id = P->Id; E.Add({ Words(Rl), 0.f, .3, [this, Rl, Id] { FPlace* Z = ById(*Id); if (!Z) return; FSoul* Q = One(*Z, *Rl); if (Q) Act(*Z, *Q); } });
}
/** For tests: does what the key would do with somebody, then takes a row of the page. */
FString ADHDeep::Try(const FString& Rl, int32 Row) { for (FPlace& P : Places) if (FSoul* Q = One(P, *Rl)) { Y()->Sheet = FDHSheet(); Act(P, *Q); if (Row >= 0 && Y()->Sheet.Rows.IsValidIndex(Row) && Y()->Sheet.Rows[Row].bOn && Y()->Sheet.Rows[Row].Do) { const FString W = Y()->Sheet.Rows[Row].Left; TFunction<void()> Do = Y()->Sheet.Rows[Row].Do; Do(); return P.Id + TEXT(": ") + W; } return P.Id + TEXT(": ") + (Y()->Sheet.Title.IsEmpty() ? FString(TEXT("done")) : Y()->Sheet.Title); } return TEXT("NOBODY"); }
void ADHDeep::Act(FPlace& P, FSoul& Q)
{
	const FString R = Q.Role; if (R != TEXT("den_tied")) Shout(R, Line(R)); ADHNick* Nk = N(); auto Poor = [this] { C()->Tell(TEXT("Not enough money")); };
	if (R == TEXT("den_guns")) Guns(); else if (R == TEXT("den_forger")) Papers(); else if (R == TEXT("den_doctor")) { if (Spend(30)) { Nk->Hp = 100.f; C()->Tell(TEXT("Stitched up. Don't laugh for a week")); } else Poor(); } else if (R == TEXT("den_dealer")) Cards(); else if (R == TEXT("den_dice")) Dice(); else if (R == TEXT("den_printer")) Bills(); else if (R == TEXT("den_shark")) Loan(); else if (R == TEXT("den_bar")) { if (Spend(5)) { Nk->Hp = FMath::Min(100.f, Nk->Hp + 15.f); Nk->Numb = FMath::Max(Nk->Numb, 150.f); C()->Tell(TEXT("It burns. Blows will hurt less for a while")); } else Poor(); }
	else if (R == TEXT("den_book")) Bets(); else if (R == TEXT("den_tied")) Free(P, Q); else if (R == TEXT("camp_rag")) Sell(); else if (R == TEXT("camp_chop")) Bikes(); else if (R == TEXT("camp_crate")) Crates(); else if (R == TEXT("camp_run")) Errand(); else if (R == TEXT("camp_toll")) { if (Spend(20)) { T(TEXT("toll")) = 600.f; C()->Tell(TEXT("They look the other way")); } else Poor(); } else if (R == TEXT("camp_still")) Jars(); else if (R == TEXT("camp_rats")) RatPage(); else if (R == TEXT("camp_boss")) Boss(); else if (R == TEXT("lot_sell")) Wrecked();
	else if (R == TEXT("camp_champ")) { if (!Spend(500, true)) { C()->Tell(TEXT("$500 on the crate first")); return; } S()->Hand.Reset(); DuelT = .01f; ADHPerson* X = Q.P.Get(); X->Hp = 130.f; Q.Hp = 130.f; X->Might = 1.35f; X->Body().Special = TEXT(""); X->Attack(Nk); Cheer(P.Mid(), false); }
}
/** What they think of him down there: from money left at their places, tolls, errands and cars; blows cost it. */
int32 ADHDeep::Rank() const { const int32 V = K(TEXT("trust")); return V < 0 ? -1 : V < 60 ? 0 : V < 200 ? 1 : V < 450 ? 2 : V < 800 ? 3 : 4; }
const TCHAR* ADHDeep::RankName(int32 I) { static const TCHAR* W[] = { TEXT("Not welcome"), TEXT("Stranger"), TEXT("Familiar face"), TEXT("Regular"), TEXT("Trusted"), TEXT("One of them") }; return W[FMath::Clamp(I + 1, 0, 5)]; }
void ADHDeep::Trust(int32 By)
{
	if (!By) return; const int32 Was = Rank(); Set(TEXT("trust"), FMath::Clamp(K(TEXT("trust")) + By, -100, 1000)); const int32 Is = Rank(); if (Is == Was) return; static const TCHAR* Up[] = { TEXT("They will let you be again"), TEXT("They know your face down there now"), TEXT("You're a regular below. No more toll, and one hard word is forgiven"), TEXT("They trust you below. Things cost you less, and the crews pay you more"), TEXT("You're one of them. Whoever comes for you down there comes for all of them") }, *Dn[] = { TEXT("You're not welcome down there. Spend some money, and give it time"), TEXT("Down there you're a stranger again"), TEXT("They think less of you below"), TEXT("They think less of you below") };
	Y()->Tell(Is > Was ? Up[FMath::Clamp(Is, 0, 4)] : Dn[FMath::Clamp(Is + 1, 0, 3)], 7.f); C()->Sound(Is > Was ? TEXT("under_chime") : TEXT("block_0"), N()->Where(), .6f); UE_LOG(LogTemp, Display, TEXT("DEEP trust %d, %s"), K(TEXT("trust")), RankName(Is));
}
bool ADHDeep::Spend(int32 V, bool bGame)
{
	if (!S()->Pay(V)) return false; Trust(FMath::Clamp(2 + V / 9, 3, 70)); if (bGame || Rank() < 3) return true; const int32 Bk = V * (Rank() > 3 ? 25 : 15) / 100; if (Bk > 0) { S()->Earn(Bk); Y()->Tell(FString::Printf(TEXT("For you, less. %s back"), *M(Bk)), 3.f); } return true;
}
void ADHDeep::Ask(FDHSheet& Q) { if (!Q.Cancel) Q.Cancel = [] {}; if (Q.Foot.IsEmpty()) Q.Foot = FString::Printf(TEXT("You have %s"), *M(S()->Cash)); Q.Foot += FString(TEXT(".  Down here you are: ")) + RankName(Rank()); Y()->Ask(Q); }
void ADHDeep::Guns()
{
	FDHSheet Q; Q.Title = TEXT("What is on the cloth"); auto Row = [&](const TCHAR* L, int32 V, bool bOn, TFunction<void()> Do) { Q.Rows.Add({ L, M(V), TEXT(""), bOn && S()->Cash >= V, [this, V, Do] { if (Spend(V)) { Do(); S()->Keep(); C()->Sound(TEXT("clank"), N()->Where(), .4f, 1.7f); } Guns(); } }); };
	Row(S()->Arms.Contains(TEXT("bat")) ? TEXT("A bat. You have one") : TEXT("A bat with a history"), 35, !S()->Arms.Contains(TEXT("bat")), [this] { S()->GiveArm(TEXT("bat")); }); Row(S()->Arms.Contains(TEXT("revolver")) ? TEXT("A revolver. You have one") : TEXT("A revolver without a number, and twelve rounds"), 450, !S()->Arms.Contains(TEXT("revolver")), [this] { S()->GiveArm(TEXT("revolver")); S()->AddShots(TEXT("revolver"), 12); }); Row(TEXT("Twelve rounds"), 40, true, [this] { S()->AddShots(TEXT("revolver"), 12); }); Row(TEXT("A box of fifty"), 140, true, [this] { S()->AddShots(TEXT("revolver"), 50); }); Ask(Q);
}
void ADHDeep::Papers()
{
	FDHSheet Q; Q.Title = TEXT("Papers"); Q.Foot = TEXT("He never writes his own name"); const bool bClean = S()->Trouble <= .01f; Q.Rows.Add({ bClean ? TEXT("Nobody is asking about you just now") : TEXT("Papers for the rooms over the garage. Nobody lives there, it says"), TEXT("$300"), TEXT(""), !bClean && S()->Cash >= 300, [this] { if (Spend(300)) { S()->Trouble = 0.f; S()->Keep(); C()->Tell(TEXT("On paper, there is nobody up there")); } } });
	bool bHeat = false; for (const auto& H : S()->Heat) bHeat |= H.Value > .05f; Q.Rows.Add({ bHeat ? TEXT("New numbers for the cars you sell. They fetch their full price again") : TEXT("Your cars have nothing to hide right now"), TEXT("$200"), TEXT(""), bHeat && S()->Cash >= 200, [this] { if (Spend(200)) { S()->Heat.Reset(); S()->Keep(); C()->Tell(TEXT("Every one of them was built last week, on paper")); } } }); Ask(Q);
}
static int32 Worth(const TArray<int32>& H) { int32 A = 0, B = 0; for (int32 X : H) { A += X == 1 ? 11 : FMath::Min(X, 10); B += X == 1; } while (A > 21 && B > 0) { A -= 10; B--; } return A; }
static FString Read(const TArray<int32>& H) { TArray<FString> A; for (int32 X : H) A.Add(X == 1 ? TEXT("A") : X == 11 ? TEXT("J") : X == 12 ? TEXT("Q") : X == 13 ? TEXT("K") : FString::FromInt(X)); return FString::Join(A, TEXT(" ")); }
static int32 Card() { return FMath::RandRange(1, 13); }
void ADHDeep::Cards() { FDHSheet Q; Q.Title = TEXT("Twenty-one"); for (int32 V : { 20, 100, 500 }) Q.Rows.Add({ FString::Printf(TEXT("Put down %s"), *M(V)), TEXT(""), TEXT(""), S()->Cash >= V, [this, V] { if (!Spend(V, true)) return; Hand = { Card(), Card() }; House = { Card(), Card() }; Table(V); } }); Ask(Q); }
void ADHDeep::Table(int32 V) { if (Worth(Hand) >= 21) { Show(V); return; } FDHSheet Q; Q.Title = FString::Printf(TEXT("You hold %s, that is %d"), *Read(Hand), Worth(Hand)); Q.Foot = FString::Printf(TEXT("The dealer shows %s. %s is on the table"), *Read({ House[0] }), *M(V)); Q.Cancel = [this, V] { Show(V); }; Q.Rows.Add({ TEXT("Another card"), TEXT(""), TEXT(""), true, [this, V] { Hand.Add(Card()); Table(V); } }); Q.Rows.Add({ TEXT("Stay"), TEXT(""), TEXT(""), true, [this, V] { Show(V); } }); Ask(Q); }
void ADHDeep::Show(int32 V)
{
	const int32 A = Worth(Hand); while (A <= 21 && Worth(House) < 17) House.Add(Card()); const int32 B = Worth(House); int32 P = 0; if (A <= 21 && (B > 21 || A > B)) P = V * 2 + (A == 21 && Hand.Num() == 2 ? V / 2 : 0); else if (A <= 21 && A == B) P = V; if (P) Earn(P);
	FDHSheet Q; Q.Title = A > 21 ? FString::Printf(TEXT("Too many. %s is %d"), *Read(Hand), A) : P > V ? FString::Printf(TEXT("You win %s"), *M(P - V)) : P == V ? FString(TEXT("Nobody wins")) : FString(TEXT("The house wins")); Q.Foot = FString::Printf(TEXT("You: %s, %d. The dealer: %s, %d"), *Read(Hand), A, *Read(House), B); Q.Rows.Add({ TEXT("Play again"), TEXT(""), TEXT(""), true, [this] { Cards(); } }); Q.Rows.Add({ TEXT("Enough"), TEXT(""), TEXT(""), true, [] {} }); Ask(Q);
}
void ADHDeep::Dice() { FDHSheet Q; Q.Title = TEXT("Dice against the wall"); for (int32 V : { 20, 100, 500 }) Q.Rows.Add({ FString::Printf(TEXT("Roll for %s"), *M(V)), TEXT(""), TEXT(""), S()->Cash >= V, [this, V] { const int32 A = FMath::RandRange(1, 6) + FMath::RandRange(1, 6), B = FMath::RandRange(1, 6) + FMath::RandRange(1, 6); if (A > B) Earn(V); else if (A < B) Spend(V, true); C()->Sound(TEXT("block"), N()->Where(), .5f, 1.6f); C()->Tell(FString::Printf(TEXT("You rolled %d, they rolled %d. %s"), A, B, A > B ? *FString::Printf(TEXT("You win %s"), *M(V)) : A < B ? *FString::Printf(TEXT("You lose %s"), *M(V)) : TEXT("Nobody wins"))); } }); Ask(Q); }
void ADHDeep::Bills()
{
	int32 Slot = -1; for (int32 I = 0; I < 3; I++) if (T(*FString::Printf(TEXT("bill%d"), I)) <= 0.f) Slot = I; FDHSheet Q; Q.Title = TEXT("Wet money"); Q.Foot = Slot < 0 ? TEXT("Enough of it is out there for now") : TEXT("Two times in three nobody looks");
	for (const FIntPoint& V : { FIntPoint(200, 450), FIntPoint(1000, 2300) }) Q.Rows.Add({ FString::Printf(TEXT("%s of yours for %s of theirs"), *M(V.X), *M(V.Y)), TEXT(""), TEXT(""), Slot >= 0 && S()->Cash >= V.X, [this, V, Slot] { if (!Spend(V.X, true)) return; const FString I = FString::Printf(TEXT("bill%d"), Slot); T(*I) = FMath::FRandRange(150.f, 260.f); Set(*I, FMath::FRand() < .64f ? V.Y : -1); C()->Tell(TEXT("They go into tills all over town. You will hear how it went")); } }); Ask(Q);
}
void ADHDeep::Loan()
{
	FDHSheet Q; Q.Title = TEXT("The man with the money"); const int32 D = K(TEXT("debt")); if (D > 0) Q.Rows.Add({ TEXT("Pay it back"), M(D), TEXT(""), S()->Cash >= D, [this, D] { if (Spend(D, true)) { Set(TEXT("debt"), 0); C()->Tell(TEXT("You are even. He almost looks sorry")); } } }); else for (const FIntPoint& V : { FIntPoint(500, 650), FIntPoint(2500, 3250), FIntPoint(8000, 10400) }) Q.Rows.Add({ FString::Printf(TEXT("Take %s, bring back %s"), *M(V.X), *M(V.Y)), TEXT(""), TEXT(""), true, [this, V] { Earn(V.X); T(TEXT("due")) = 1500.f; Set(TEXT("debt"), V.Y); C()->Tell(TEXT("Twenty-five minutes. After that he sends somebody")); } }); Ask(Q);
}
void ADHDeep::Bets()
{
	if (bBout) { C()->Tell(TEXT("They are at it already. The next one")); return; } FDHSheet Q; Q.Title = TEXT("The next fight"); Q.Foot = TEXT("Pays double. No refunds"); for (int32 I = 0; I < 2; I++) for (int32 V : { 50, 250 }) Q.Rows.Add({ FString::Printf(TEXT("%s on the %s one"), *M(V), I ? TEXT("blue") : TEXT("red")), TEXT(""), TEXT(""), S()->Cash >= V, [this, I, V] { if (!Spend(V, true)) return; Bet.Who = I; Bet.Stake = V; Rest = FMath::Min(Rest, 1.5f); } }); Ask(Q);
}
/** Whoever sits there tied goes home. The others have an opinion about that. */
void ADHDeep::Free(FPlace& P, FSoul& Q) { ADHPerson* X = Q.P.Get(); Shout(Q.Role, TEXT("I owe you! Here!")); Earn(150); C()->Tell(TEXT("$150. All he had on him")); X->bSitting = false; X->bTied = false; X->GoTo(P.At.TransformPosition(FVector(-600., -1320., P.Low * 100.)), 3.6f); P.Folk.RemoveAll([&](const FSoul& Z) { return Z.P.Get() == X; }); X->SetLifeSpan(14.f); Trouble(P); }
void ADHDeep::Sell()
{
	FDHSheet Q; Q.Title = TEXT("The rag man"); struct FI { const TCHAR* Id; const TCHAR* Nm; int32 V; }; for (const FI& X : { FI{ TEXT("bat"), TEXT("Your bat"), 20 }, FI{ TEXT("revolver"), TEXT("Your revolver"), 270 } }) if (S()->Arms.Contains(X.Id)) { const FString Id = X.Id; const int32 V = X.V; Q.Rows.Add({ X.Nm, M(V), TEXT(""), true, [this, Id, V] { S()->LoseArm(Id); Earn(V); Sell(); } }); }
	if (S()->Shots.FindRef(TEXT("revolver")) + S()->Stock.FindRef(TEXT("revolver")) >= 12) Q.Rows.Add({ TEXT("Twelve rounds"), M(20), TEXT(""), true, [this] { S()->DropShots(TEXT("revolver"), 12); Earn(20); Sell(); } }); if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("You have nothing he wants"), TEXT(""), TEXT(""), false, nullptr }); Ask(Q);
}
TArray<ADHCar*> ADHDeep::Standing() { TArray<ADHCar*> L; const FPlace* P = ById(TEXT("camp01")); for (TActorIterator<ADHBike> It(GetWorld()); It; ++It) if (P && P->Holds(It->GetActorLocation()) && !It->bPlayer && !It->Sitter && !It->bKeep && !It->bHitched) L.Add(*It); return L; }
void ADHDeep::Bikes()
{
	static const TMap<FString, int32> Pays = { { TEXT("scooter"), 150 }, { TEXT("courier"), 350 }, { TEXT("cruiser"), 500 }, { TEXT("sport"), 750 }, { TEXT("policebike"), 1100 } }; FDHSheet Q; Q.Title = TEXT("The night garage"); const TArray<ADHCar*> L = Standing(); if (!L.Num()) Q.Foot = TEXT("Ride one in here and he buys it");
	for (ADHCar* V : L) { const int32 P = FMath::RoundToInt((Pays.Contains(V->Kind) ? Pays[V->Kind] : 200) * FMath::Clamp(V->Hp / 100.f, .3f, 1.f) / 10.f) * 10; TWeakObjectPtr<ADHCar> W = V; Q.Rows.Add({ FString::Printf(TEXT("The %s you came on"), V->Kind == TEXT("policebike") ? TEXT("police motorcycle") : *V->Kind), M(P), TEXT(""), true, [this, W, P] { if (W.IsValid() && !W->bPlayer) { Earn(P); W->Destroy(); C()->Tell(TEXT("They roll it into the dark, and something starts to hammer")); } } }); }
	static const TCHAR* Kn[] = { TEXT("sport"), TEXT("cruiser"), TEXT("courier") }; const FString Kind = Kn[int32(FDateTime::UtcNow().ToUnixTimestamp() / 3600) % 3]; Q.Rows.Add({ FString::Printf(TEXT("Buy a %s. No papers, new plates"), *Kind), M(900), TEXT(""), S()->Cash >= 900 && L.Num() < 4, [this, Kind] { FPlace* P = ById(TEXT("camp01")); if (!P || !Spend(900)) return; const FVector G = P->At.TransformPosition(FVector(-700., 60., 8.)); ADHCar* V = C()->Spawn(Kind, FVector2D(G) * .01, FVector2D(P->At.GetUnitAxis(EAxis::X)), false, ADHBike::PaintOf(Kind, 0)); V->Place(G, P->At.GetUnitAxis(EAxis::X)); V->bLocked = false; V->bStolen = true; C()->Tell(TEXT("It stands by the rails. It was never here")); } }); Ask(Q);
}
/** What the crew does not bother to strip: worn out, slow, one good bump from the end. Enough to get up to the street. */
struct FDHWreck { const TCHAR* K; const TCHAR* What; int32 P; };
static const FDHWreck Heaps[] = { { TEXT("econo"), TEXT("It coughs, then it goes. Mostly it coughs"), 90 }, { TEXT("wagon"), TEXT("Somebody's family wagon. Rust holds it together"), 150 }, { TEXT("mini"), TEXT("Three cylinders, and two of them agree"), 80 }, { TEXT("hatch"), TEXT("The floor is mostly there"), 110 }, { TEXT("minitruck"), TEXT("The bed fell off once. It's back on"), 130 }, { TEXT("compact"), TEXT("Don't brake hard. Don't brake at all, if you can"), 120 }, { TEXT("sedan"), TEXT("It was a taxi. Then it was three taxis"), 140 }, { TEXT("van"), TEXT("It smells of fish. It isn't the fish"), 160 } };
FTransform ADHDeep::Stall(int32 L, int32 I) { return L ? FTransform(FRotator(0., 90., 0.), FVector(-46900. + I * 330., 31020., -1775.)) : FTransform(FRotator(0., 90., 0.), FVector(45330., 7050. - I * 620., -1875.)); }
void ADHDeep::Sales(float Dt)
{
	SaleIn -= Dt; if (SaleIn > 0.f) return; SaleIn = .7f; if (Y()->Night > 0) return; const FVector Me = N()->Where();
	for (int32 L = 0; L < 2; L++)
	{
		const FVector G = Stall(L, 1).GetLocation(); const double D = FVector::Dist2D(G, Me); const int32 At = int32(FDateTime::UtcNow().ToUnixTimestamp() / 1200) + L * 4;
		if (Me.Z > -300. || D > 12000.) { for (int32 I = 0; I < 3; I++) if (ADHCar* V = Sale[L][I].Get()) if (V->Price > 0 && !V->bHitched && D > 7000.) V->Destroy(); SaleOf[L] = -1; continue; }
		if (SaleOf[L] >= 0) continue; FHitResult Fl; if (!GetWorld()->LineTraceSingleByObjectType(Fl, G + FVector(0, 0, 120.), G - FVector(0, 0, 120.), FCollisionObjectQueryParams(ECC_WorldStatic))) continue; SaleOf[L] = At; { UPointLightComponent* Q = NewObject<UPointLightComponent>(this); Q->SetupAttachment(RootComponent); Q->SetMobility(EComponentMobility::Movable); Q->SetIntensityUnits(ELightUnits::Candelas); Q->SetLightColor(FLinearColor(1.f, .80f, .52f)); Q->SetIntensity(16.f); Q->SetAttenuationRadius(1100.f); Q->SetSourceRadius(6.f); Q->SetCastShadows(false); Q->MaxDrawDistance = 6000.f; Q->RegisterComponent(); Q->SetWorldLocation(G + (L ? FVector(0., -250., 260.) : FVector(-250., 0., 260.))); } /* a lamp over the row */ UE_LOG(LogTemp, Display, TEXT("DEEP cars for sale in lot %d, floor %.0f"), L, Fl.ImpactPoint.Z);
		for (int32 I = 0; I < 3; I++)
		{
			if (Sale[L][I].IsValid() && Sale[L][I]->Price > 0) continue; const FTransform X = Stall(L, I); if (Sold.Contains(At * 8 + L * 4 + I)) continue; bool bFull = false; for (TActorIterator<ADHCar> It(GetWorld()); It && !bFull; ++It) bFull = FVector::Dist(It->GetActorLocation(), X.GetLocation()) < 300.; if (bFull) continue;
			const FDHWreck& O = Heaps[(At + I * 3) % 8]; static const FLinearColor Co[] = { { .10f, .05f, .03f }, { .09f, .10f, .08f }, { .16f, .14f, .10f }, { .05f, .07f, .10f } }; const FVector F = X.GetUnitAxis(EAxis::X); ADHCar* V = C()->Spawn(O.K, FVector2D(X.GetLocation()) * .01, FVector2D(F), false, Co[(At + I) % 4]); if (!V) continue;
			V->Place(X.GetLocation(), F); V->bLocked = true; V->bKeep = true; V->Price = O.P; V->Hp = FMath::FRandRange(18.f, 30.f); V->Top = FMath::FRandRange(15.f, 18.f); V->Push *= .5f; V->Tires *= .85f; Sale[L][I] = V;
		}
	}
}
void ADHDeep::Bought(ADHCar* V)
{
	if (!IsValid(V) || V->Price <= 0 || !Spend(V->Price)) return; for (int32 L = 0; L < 2; L++) for (int32 I = 0; I < 3; I++) if (Sale[L][I] == V) { Sold.Add(SaleOf[L] * 8 + L * 4 + I); Sale[L][I] = nullptr; } V->Price = 0; V->bKeep = false; V->bLocked = false; V->bStolen = true; C()->Sound(TEXT("clank"), V->GetActorLocation(), .6f, .8f); S()->Keep(); C()->Tell(TEXT("The keys are in it. So is some of the roof"));
}
void ADHDeep::Wrecked()
{
	const int32 L = Lot(N()->Where()); if (L < 0) return; FDHSheet Q; Q.Title = TEXT("Still drives"); Q.Foot = TEXT("They stand right there. Slow, worn out and stolen. Good for one ramp");
	for (int32 I = 0; I < 3; I++) if (ADHCar* V = Sale[L][I].Get()) if (V->Price > 0) { FString Wh; for (const FDHWreck& O : Heaps) if (V->Kind == O.K) Wh = O.What; TWeakObjectPtr<ADHCar> W = V; Q.Rows.Add({ ADHCar::NameOf(V->Kind), M(V->Price), Wh, S()->Cash >= V->Price, [this, W] { Bought(W.Get()); } }); }
	if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("All gone. Come back in a while"), TEXT(""), TEXT(""), false, nullptr }); Ask(Q);
}
void ADHDeep::Crates()
{
	FDHSheet Q; Q.Title = TEXT("A crate nobody has opened"); Q.Rows.Add({ TEXT("Take one"), M(150), TEXT(""), S()->Cash >= 150, [this] { if (!Spend(150)) return; const float X = FMath::FRand(); FString W; if (X < .22f) W = TEXT("Forty left shoes"); else if (X < .40f) W = TEXT("Straw, and a note: sorry"); else if (X < .62f) { const int32 V = FMath::RandRange(16, 34) * 10; Earn(V); W = FString::Printf(TEXT("Cigarettes. He takes them back for %s"), *M(V)); } else if (X < .78f) { S()->AddShots(TEXT("revolver"), 40); W = TEXT("Forty rounds, in oiled paper"); } else if (X < .92f) { if (!S()->Arms.Contains(TEXT("revolver"))) { S()->GiveArm(TEXT("revolver")); S()->AddShots(TEXT("revolver"), 6); W = TEXT("A revolver, in oiled paper"); } else { Earn(200); W = TEXT("Tools. $200 for the lot"); } } else { Earn(1500); W = TEXT("Watches. All of them the same second. $1,500"); } S()->Keep(); C()->Sound(TEXT("crash"), N()->Where(), .4f, 1.5f); C()->Tell(W); } }); Ask(Q);
}
void ADHDeep::Errand()
{
	FDHSheet Q; if (T(TEXT("run")) > 0.f) { Q.Title = TEXT("You have one already"); Q.Rows.Add({ FString::Printf(TEXT("It goes to the platform at %s"), UDHUnder::Names[FMath::Clamp(K(TEXT("run_to")), 0, 4)]), TEXT(""), TEXT(""), false, nullptr }); Ask(Q); return; } Q.Title = TEXT("Work"); Q.Foot = TEXT("By train, on foot or on two wheels. He doesn't mind");
	struct FJ { const TCHAR* L; int32 V; float Tm; }; for (const FJ& X : { FJ{ TEXT("A box, and no hurry"), 450, 300.f }, FJ{ TEXT("A box that ticks. You have under three minutes"), 900, 170.f } }) Q.Rows.Add({ X.L, M(X.V), TEXT(""), true, [this, X] { const int32 St = FMath::RandRange(0, 4); Set(TEXT("run_to"), St); Set(TEXT("run_pay"), X.V); T(TEXT("run")) = X.Tm; C()->Tell(FString::Printf(TEXT("To the platform at %s. Somebody in a gray coat"), UDHUnder::Names[St]), 6.f); } }); Ask(Q);
}
void ADHDeep::Jars()
{
	FDHSheet Q; Q.Title = TEXT("What drips out of it"); auto Row = [&](const TCHAR* L, int32 V, const TCHAR* W, bool bOn, TFunction<void()> Do) { const FString Wd = W; Q.Rows.Add({ L, M(V), TEXT(""), bOn && S()->Cash >= V, [this, V, Do, Wd] { if (Spend(V)) { Do(); C()->Tell(Wd); } } }); }; Row(TEXT("A jar of the clear one. Blows hurt less, for a good while"), 25, TEXT("You can't feel your teeth"), true, [this] { N()->Numb = FMath::Max(N()->Numb, 420.f); }); Row(TEXT("Pills from a mint tin. You mend by yourself for a while"), 40, TEXT("Your heart has somewhere to be"), true, [this] { N()->Mend = FMath::Max(N()->Mend, 600.f); });
	int32 Slot = -1; for (int32 I = 0; I < 3; I++) if (T(*FString::Printf(TEXT("bill%d"), I)) <= 0.f) Slot = I; Row(TEXT("A case for the bar upstairs. It sells for more, mostly"), 300, TEXT("It goes up with the morning's laundry"), Slot >= 0, [this, Slot] { const FString I = FString::Printf(TEXT("bill%d"), Slot); T(*I) = FMath::FRandRange(120.f, 220.f); Set(*I, FMath::FRand() < .72f ? 560 : -1); }); Ask(Q);
}
void ADHDeep::RatPage() { FDHSheet Q; Q.Title = TEXT("Four rats, one line"); Q.Foot = TEXT("Pays $180"); for (int32 I = 0; I < 4; I++) Q.Rows.Add({ FString::Printf(TEXT("On number %d"), I + 1), M(50), TEXT(""), S()->Cash >= 50, [this, I] { if (!Spend(50, true)) return; RaceOn = I; RaceT = -1.2f; for (int32 J = 0; J < 4; J++) { Pace[J] = FMath::FRandRange(1.55f, 1.9f); RatX[J] = -6.7f; } C()->Tell(TEXT("On your marks")); } }); Ask(Q); }
void ADHDeep::Boss()
{
	FDHSheet Q; Q.Title = TEXT("The man at the end of the line"); Q.Foot = TEXT("He was here before the water"); const int32 W = C()->Wanted, V = 150 * W; Q.Rows.Add({ W ? TEXT("Lie low until they have gone home") : TEXT("Nobody is looking for you. He finds that a little disappointing"), W ? M(V) : FString(), TEXT(""), W > 0 && S()->Cash >= V, [this, V] { if (Spend(V)) { C()->Heat = 0.f; C()->Wanted = 0; C()->Tell(TEXT("By the time you have finished your tea, they are gone")); } } });
	const int32 A = Seen(); const bool bHad = K(TEXT("gift")) > 0; Q.Rows.Add({ bHad ? FString(TEXT("He has nothing more to give you")) : A == 6 ? FString(TEXT("You have seen all of it. He respects that")) : FString::Printf(TEXT("Come back when you have seen every place down here. %d of 6"), A), !bHad && A == 6 ? M(2500) : FString(), TEXT(""), !bHad && A == 6, [this] { Set(TEXT("gift"), 1); Earn(2500); C()->Tell(TEXT("$2,500, counted twice")); } }); Ask(Q);
}
int32 ADHDeep::StripPay(const ADHCar* V) const { return FMath::RoundToInt(ADHCar::PayOf(V->Kind) * (.62f + .05f * FMath::Max(0, Rank())) * S()->Worth(V->Kind) * FMath::Clamp(V->Hp / 100.f, .25f, 1.f) / 10.f) * 10; }
/** They are quick. What is left of it stays there for a while. */
void ADHDeep::Strip(ADHCar* V, bool bTowed)
{
	if (!IsValid(V)) return; const int32 P = StripPay(V); if (bTowed && C()->Truck && C()->Truck->Gear) C()->Truck->Gear->Release(); if (N()->Car == V) N()->GetOut(true); const FVector G = V->GetActorLocation() - FVector(0, 0, V->HullZ()); const float Yw = V->GetActorRotation().Yaw; const FString Kd = V->Kind; const FLinearColor Pt = V->Paint; S()->Stir(Kd, .22f); V->bPaid = true; V->Destroy(); Husk(Kd, Pt, G, Yw, true, false, true); const int32 L = Lot(G); if (L >= 0) { while (SparkAt[L].Num() > 7) SparkAt[L].RemoveAt(4); SparkAt[L].Add(G + FVector(0, 0, 70.)); } Earn(P); Trust(25); C()->Sound(TEXT("clank"), G, .9f, 1.1f); Shout(TEXT("lot_chop"), FMath::RandBool() ? TEXT("Wheels first. Always wheels first.") : TEXT("Give me a hand with the hood. Somebody.")); C()->Tell(FString::Printf(TEXT("%s, and it was never a car"), *M(P)));
}
