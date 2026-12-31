#include "DHSport.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHStory.h"
#include "DHState.h"
#include "DHGarage.h"
#include "DHTown.h"
#include "DHCar.h"
#include "DHDocks.h"
#include "DHBus.h"
#include "DHNet.h"
#include "DHPaper.h"
#include "DHTow.h"
#include "Animation/AnimSequence.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/PointLight.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr double Hang = 350., Middle = 206.5, Fat = 19.; constexpr float MostLean = .38f, KeepUp = 1.7f;
	constexpr int32 Corners = 5, Grid4 = 4, Entry = 200, Fee = 100, Purse = 700, Second = 250, Dent = 40; constexpr float Idle = 30.f, Long = 300.f; constexpr double HalfX = 36., HalfZ = 19.;
	const TCHAR* Drivers[] = { TEXT("Sal"), TEXT("Dutch"), TEXT("Mickey"), TEXT("Tito"), TEXT("Big Leon"), TEXT("Cal"), TEXT("Ox"), TEXT("Jimmy"), TEXT("Stan"), TEXT("Rooster"), TEXT("Preacher"), TEXT("Vic"), TEXT("Dolores"), TEXT("Wanda") };
	const TCHAR* Places[] = { TEXT("First"), TEXT("Second"), TEXT("Third"), TEXT("Fourth"), TEXT("Fifth"), TEXT("Sixth") };
	TArray<FString> Ordinary() { return { TEXT("sedan"), TEXT("yacht"), TEXT("luxury"), TEXT("midsize"), TEXT("wagon"), TEXT("personal"), TEXT("coupe"), TEXT("van"), TEXT("pickup"), TEXT("minivan"), TEXT("muscle"), TEXT("suv"), TEXT("limo"), TEXT("hearse") }; }
	TArray<FString> Heavy() { return { TEXT("tow"), TEXT("boxtruck"), TEXT("flatbed"), TEXT("ambulance"), TEXT("dually"), TEXT("step"), TEXT("bigsuv"), TEXT("offroad") }; }
	TArray<FString> Giant() { return { TEXT("citybus"), TEXT("bus"), TEXT("garbage"), TEXT("freight"), TEXT("armored") }; }
	TArray<FString> Others() { return { TEXT("compact"), TEXT("econo"), TEXT("mini"), TEXT("hatch"), TEXT("hothatch"), TEXT("euro"), TEXT("roadster"), TEXT("sports"), TEXT("turbo"), TEXT("pony"), TEXT("gt"), TEXT("exec"), TEXT("sportsedan"), TEXT("police") }; }
	TArray<FString> Real(TArray<FString> L) { L.RemoveAll([](const FString& K) { return !ADHCar::Data(K); }); return L; }
	double Spec(const FString& K, const TCHAR* W, double Else) { const TSharedPtr<FJsonObject> D = ADHCar::Data(K); const TSharedPtr<FJsonObject>* P = nullptr; double V = Else; if (D && D->TryGetObjectField(TEXT("spec"), P)) (*P)->TryGetNumberField(W, V); return V; }
	FString SortOf(const FString& K) { const TSharedPtr<FJsonObject> D = ADHCar::Data(K); const TSharedPtr<FJsonObject>* P = nullptr; FString V; if (D && D->TryGetObjectField(TEXT("spec"), P)) (*P)->TryGetStringField(TEXT("type"), V); return V.ToLower(); }
	const FLinearColor Coats[] = { FLinearColor(.20f, .02f, .02f), FLinearColor(.02f, .05f, .14f), FLinearColor(.03f, .09f, .05f), FLinearColor(.22f, .15f, .03f), FLinearColor(.18f, .18f, .17f), FLinearColor(.02f, .02f, .022f), FLinearColor(.10f, .03f, .10f), FLinearColor(.24f, .09f, .02f) };
	template <class T> T OneOf(const TArray<T>& L) { return L[FMath::RandRange(0, L.Num() - 1)]; }
	// the harbor, in metres
	constexpr double Kerb = 526., Wall = 531., Quay = 600., Bank = 540., Water = -1.6, West = -118., East = 118.; const double Ladders[] = { -104., -52., 4., 60., 108. };
	double Ladder(double X) { double B = Ladders[0]; for (double L : Ladders) if (FMath::Abs(L - X) < FMath::Abs(B - X)) B = L; return B; }
	FVector Landing(double X, int32 No = 0) { return FVector(Ladder(X) + 1.3 * No, Quay - 1.8, .05) * 100.; }
}
UDHSport* UDHSport::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHSport>() : nullptr; }
ADHCity* UDHSport::C() const { return ADHCity::Get(this); } ADHNick* UDHSport::N() const { ADHCity* Q = C(); return Q ? Q->Nick() : nullptr; } ADHStory* UDHSport::Y() const { return ADHStory::Get(this); } UDHState* UDHSport::S() const { return UDHState::Get(this); }
void UDHSport::Say(const FString& T) { if (Y()) Y()->Tell(T); UE_LOG(LogTemp, Display, TEXT("SPORT %s"), *T); }

void UDHSport::Tick(float Dt)
{
	ADHTown* T = ADHTown::Get(this); if (!T || !T->Ready() || !C() || !N() || !S() || !Y() || Y()->Phase == ADHStory::Off || Dt <= 0.f) return; Dt = FMath::Min(Dt, .05f);
	if (bPick) { UDHGarage* G = UDHGarage::Get(this); if (!G || G->Page != TEXT("map")) { bPick = false; Route.Reset(); } }
	Bag(Dt); Swim(Dt); Sink(Dt); Drift(Dt); if (Y()->Night > 0) return; Folk(); if (Cup != None) Race(Dt); if (Derby != None) Wrecks(Dt);
}

// ---- the bag upstairs --------------------------------------------------------------------------------------------------------
void UDHSport::Bag(float Dt)
{
	if (!BagC.IsValid())
	{
		BagC = nullptr; ADHPiece* P = ADHTown::Get(this)->Standing(TEXT("fur_corners")); if (!P || !P->bDone) return; for (UStaticMeshComponent* M : P->Meshes) if (IsValid(M) && FVector::Dist(M->GetComponentLocation(), FVector(1840., 530., 806.)) < 5.) { BagC = M; BagQ = M->GetComponentQuat(); M->SetMobility(EComponentMobility::Movable); }
		for (UActorComponent* Q : P->Small) if (UTextRenderComponent* X = Cast<UTextRenderComponent>(Q)) if (X->Text.ToString().Contains(TEXT("IN A ROW"))) Board = X; if (!BagC.IsValid()) return; Chalk();
	}
	Bumped -= Dt; Since += Dt; if (Row > 0 && Since > KeepUp) { if (bBest) { bBest = false; S()->Keep(); } Row = 0; Chalk(); }
	ADHNick* Nk = N(); const FVector Hook = BagC->GetComponentLocation(), Mid = Hook + BagC->GetComponentQuat().RotateVector(BagQ.UnrotateVector(FVector(0, 0, -Middle))); const bool bBy = !Nk->Car && FMath::Abs(Nk->GetActorLocation().Z - 91. + Hang - Hook.Z) < 100.; const FVector To = (Nk->GetActorLocation() - Mid) * FVector(1, 1, 0); const FVector2D Way = FVector2D(To).GetSafeNormal();
	if (bBy && !Nk->Busy() && To.Size() < Fat + 26. && To.Size() > 1.) Nk->AddActorWorldOffset(FVector(Way, 0.) * (Fat + 26. - To.Size()), true);
	if (Lean.Size() < .0008 && Speed.Size() < .002 && FMath::Abs(Spin) < .01f && FMath::Abs(Twist) < .01f) return;
	Speed -= Lean * 5.2 * Dt; Speed *= FMath::Exp(-Dt * .75); Lean += Speed * Dt; if (Lean.Size() > MostLean) { Lean = Lean.GetSafeNormal() * MostLean; const double Out = Speed | Lean.GetSafeNormal(); if (Out > 0.) Speed -= Lean.GetSafeNormal() * Out * 1.3; }
	Spin -= Twist * 7.f * Dt; Spin *= FMath::Exp(-Dt * 1.3f); Twist += Spin * Dt;
	if (bBy && Bumped <= 0.f) if (const double Fast = (Speed | Way) * 2.; To.Size() < Fat + 42. && Fast > .55) { Bumped = .8f; Speed -= Way * (Speed | Way) * 1.4; C()->Sound(TEXT("bodyfall_1"), Mid, .4f, 1.25f); Nk->Shake = FMath::Max(Nk->Shake, .35f); Nk->Kick(.05f, FMath::FRandRange(-.03f, .03f), FMath::FRandRange(-.03f, .03f)); Nk->GetCharacterMovement()->Velocity += FVector(Way, 0.) * FMath::Min(240., 80. + Fast * 100.); }
	BagC->SetWorldRotation(FQuat::FindBetweenNormals(FVector(0, 0, -1), FVector(FMath::Tan(Lean.X), FMath::Tan(Lean.Y), -1.).GetSafeNormal()) * FQuat(FVector::ZAxisVector, Twist) * BagQ);
}
void UDHSport::Chalk() { if (Board.IsValid()) Board->SetText(FText::FromString(FString::Printf(TEXT("IN A ROW  %d\nBEST  %d"), Row, S()->Prep.FindRef(TEXT("bag"))))); }
void UDHSport::Shove(const FVector2D& V, float Turn) { Speed += V; Spin += Turn; if (BagC.IsValid()) C()->Sound(TEXT("chain"), BagC->GetComponentLocation() - FVector(0, 0, 100.), .1f + .15f * FMath::Min(1.f, float(V.Size())), FMath::FRandRange(1.1f, 1.35f)); }
bool UDHSport::Punch(ADHNick* Nk, double Far, const FString& Blow, bool bHeavy, bool bPush, float Hard)
{
	if (!BagC.IsValid()) return false; const FVector Hook = BagC->GetComponentLocation(), Me = Nk->GetActorLocation(), F = Nk->GetActorForwardVector().GetSafeNormal2D(); if (FMath::Abs(Me.Z - 91. + Hang - Hook.Z) > 120.) return false; const FVector Mid = Hook + BagC->GetComponentQuat().RotateVector(BagQ.UnrotateVector(FVector(0, 0, -Middle))), To = (Mid - Me) * FVector(1, 1, 0); if (To.Size() > Far + Fat || (To.GetSafeNormal() | F) < .55) return false;
	const bool bSide = Blow == TEXT("hook") || Blow == TEXT("round") || Blow == TEXT("elbow"); const FVector2D W(F); const double Against = FMath::Max(0., -(Speed | W)); Shove(W * (bHeavy ? 1. : bPush ? .32 : .42) * Hard * (1. + FMath::Min(.5, Against)), (bSide ? -1.f : 1.f) * (bSide ? 3.2f : .7f) * (bHeavy ? 1.6f : 1.f)); const FVector At1 = Mid - F * Fat; Nk->Shake = FMath::Max(Nk->Shake, bHeavy ? .34f : .16f);
	if (bPush) { C()->Sound(TEXT("bodyfall_0"), At1, .16f, 1.3f); return true; } C()->Sound(*FString::Printf(TEXT("punch_%d"), FMath::RandRange(0, 9)), At1, bHeavy ? 1.f : .63f, bHeavy ? FMath::FRandRange(.62f, .70f) : FMath::FRandRange(.76f, .90f)); if (bHeavy || Against > .35) C()->Sound(*FString::Printf(TEXT("bodyfall_%d"), FMath::RandRange(0, 2)), At1, .35f, 1.15f);
	Row = Since < KeepUp ? Row + 1 : 1; Since = 0.f; int32& B = S()->Prep.FindOrAdd(TEXT("bag")); if (Row > B) { B = Row; bBest = true; } Chalk(); if (Row % 10 == 0) C()->Sound(TEXT("effort_0_0"), Me, .4f); return true;
}

// ---- racing: for money, or for the cup ---------------------------------------------------------------------------------------
FString UDHSport::Words(float T) { return FString::Printf(TEXT("%d:%04.1f"), int32(T) / 60, FMath::Fmod(T, 60.f)); }
FString UDHSport::Named(FIntPoint Q)
{
	static const TCHAR* Av[] = { TEXT("Pike St"), TEXT("Orchard Av"), TEXT("Ludlow Av"), TEXT("Clinton Av"), TEXT("Bayard Av"), TEXT("Doyer Av"), TEXT("Tillary Av"), TEXT("Sutter Av"), TEXT("Ridge Av"), TEXT("Columbia Av"), TEXT("Market Av"), TEXT("Harlan Av") }; const FString St = Q.Y == 0 ? FString(TEXT("Mercer St")) : FString::Printf(TEXT("W %d St"), 93 - Q.Y); return St + TEXT(" and ") + Av[((Q.X % 12) + 12) % 12];
}
static bool InCity(const FVector2D& P) { return FMath::Abs(P.X) < ADHTown::EX - 20. && FMath::Abs(P.Y) < ADHTown::EZ - 20.; }
TArray<FIntPoint> UDHSport::Some(FIntPoint A, int32 Num) const
{
	TArray<FIntPoint> Out; FIntPoint W(FMath::RandBool() ? 1 : -1, 0), At1 = A; if (Num > Corners) W.X = Cross(A).X > 0. ? -1 : 1;
	for (int32 I = 0; I < Num; I++) { TArray<TPair<FIntPoint, FIntPoint>> Can; for (const FIntPoint& D : { W, FIntPoint(W.Y, W.X), FIntPoint(-W.Y, -W.X) }) for (int32 Far = 1; Far <= (Num > Corners ? 1 : 2); Far++) { const FIntPoint Q = At1 + D * Far; if (InCity(Cross(Q)) && !Out.Contains(Q) && Q != A) Can.Add({ D, Q }); } if (!Can.Num()) break; const auto P = OneOf(Can); W = P.Key; At1 = P.Value; Out.Add(At1); }
	return Out;
}
TArray<FVector2D> UDHSport::Line() const { TArray<FVector2D> L; if (bPick || (Cup != None && !bMoney)) { L.Add(Cross(From)); for (const FIntPoint& Q : Route) L.Add(Cross(Q)); } return L; }
bool UDHSport::Corner(FIntPoint Q)
{
	if (!bPick || !InCity(Cross(Q)) || (Route.Num() ? Route.Last() : From) == Q) return false; Route.Add(Q); C()->Sound(TEXT("ui"), N()->Where(), .5f, 1.4f); if (Route.Num() >= Corners) { bPick = false; const TArray<FIntPoint> R = Route; Begin(From, R, false); return true; } return false;
}
/** The places where people with fast cars meet: the parking lots and the hotel's court. */
bool UDHSport::Spot(const FVector& P, FVector& A) const
{
	const FIntPoint Q = ADHTown::CellOf(P); if ((Q.X == 0 && FMath::Abs(Q.Y) <= 1) || FMath::Abs(Q.X) > ADHTown::Edge || FMath::Abs(Q.Y) > ADHTown::Edge || P.Z < -200.) return false; const int32 K = ADHTown::KindAt(Q); if (K != 4 && K != 12) return false; A = ADHTown::Get(this)->Frame(Q).TransformPosition(K == 4 ? FVector(0., 1140., 15.) : FVector(600., 920., 15.)); return true;
}
void UDHSport::Folk()
{
	Look -= .02f; if (Look > 0.f) return; Look = .5f; FVector A; const FVector Me = N()->Where(); const bool bAt = Spot(Me, A) && FVector::Dist2D(A, Me) < 6500.; if (Lads.Num() && (!bAt || !A.Equals(LadsAt, 10.))) { if (FVector::Dist2D(LadsAt, Me) > 6000.) { for (auto& P : Lads) if (P.IsValid() && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed) P->Destroy(); Lads.Reset(); } }
	if (bAt && !Lads.Num()) { LadsAt = A; for (int32 I = 0; I < 3; I++) { const double R = 2.1 * I + .4; const FVector O(FMath::Cos(R) * 170., FMath::Sin(R) * 170., 0.); if (ADHPerson* P = ADHPerson::Make(this, A + O, (-O).Rotation().Yaw, 1 + (I * 2 + FMath::Abs(int32(A.X * .01))) % 6)) { P->Mood = ADHPerson::Wait; Lads.Add(P); } } }
}
void UDHSport::Page()
{
	FDHSheet Q; Q.Title = TEXT("Street race"); const int32 Held = S()->Prep.FindRef(TEXT("cup_held")); Q.Foot = Held > 0 ? FString::Printf(TEXT("The cup is yours, won %d in a row"), Held) : S()->Prep.FindRef(TEXT("cup_lost")) ? FString(TEXT("The cup is with one of them")) : FString(TEXT("The cup is nobody's yet")); auto Add = [&](const FString& L, const FString& R, TFunction<void()> Do, const FString& U = FString()) { Q.Rows.Add({ L, R, U, bool(Do), Do }); };
	Add(TEXT("For money"), FString::Printf(TEXT("$%d in, $%d for the winner"), Entry, Entry * 3), S()->Cash >= Entry ? TFunction<void()>([this] { Begin(From, Some(From, 7), true); }) : nullptr); Add(TEXT("For the cup, a route of theirs"), TEXT(""), [this] { Begin(From, Some(From, Corners), false); });
	Add(TEXT("For the cup, five corners of your own"), TEXT("on the map"), [this] { bPick = true; Route.Reset(); if (UDHGarage* G = UDHGarage::Get(this)) G->Page = TEXT("map"); });
	TArray<TPair<int32, FString>> L; const FString Mine = FString::Printf(TEXT("%d,%d;"), From.X, From.Y); for (const auto& P : S()->Prep) if (P.Key.StartsWith(TEXT("cupat|")) && P.Key.Mid(6).StartsWith(Mine)) L.Add({ P.Value, P.Key.Mid(6) }); L.Sort([](const auto& A, const auto& B) { return A.Key > B.Key; });
	for (int32 I = 0; I < FMath::Min(4, L.Num()); I++) { TArray<FString> W; L[I].Value.ParseIntoArray(W, TEXT(";")); TArray<FIntPoint> R; for (const FString& X : W) { FString A, B; if (X.Split(TEXT(","), &A, &B)) R.Add(FIntPoint(FCString::Atoi(*A), FCString::Atoi(*B))); } if (R.Num() < 3) continue; float Bst = 1e9f; for (const auto& P : S()->Times) if (P.Key.StartsWith(TEXT("cup|") + L[I].Value + TEXT("|"))) Bst = FMath::Min(Bst, P.Value); R.RemoveAt(0); Add(TEXT("Again: to ") + Named(R.Last()), Bst < 1e8f ? TEXT("best ") + Words(Bst) : FString(), [this, R] { Begin(From, R, false); }); }
	Add(TEXT("The list of best times"), TEXT(""), [this] { Times(); }); Q.Cancel = [] {}; Y()->Ask(Q);
}
void UDHSport::Times()
{
	FDHSheet Q; Q.Title = TEXT("Best times"); TArray<TPair<int32, FString>> L; for (const auto& P : S()->Prep) if (P.Key.StartsWith(TEXT("cupat|"))) L.Add({ P.Value, P.Key.Mid(6) }); L.Sort([](const auto& A, const auto& B) { return A.Key > B.Key; });
	for (const auto& R : L) { TArray<TPair<float, FString>> T; const FString K = TEXT("cup|") + R.Value + TEXT("|"); for (const auto& P : S()->Times) if (P.Key.StartsWith(K)) { FString A, Cr; P.Key.Mid(K.Len()).Split(TEXT("|"), &A, &Cr); T.Add({ P.Value, Cr }); } if (!T.Num()) continue; T.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; }); TArray<FString> W; R.Value.ParseIntoArray(W, TEXT(";")); auto Cr2 = [&](const FString& X) { FString A, B; X.Split(TEXT(","), &A, &B); return Named(FIntPoint(FCString::Atoi(*A), FCString::Atoi(*B))); }; Q.Rows.Add({ Cr2(W[0]) + TEXT(" to ") + Cr2(W.Last()), TEXT(""), TEXT(""), false, nullptr }); for (int32 I = 0; I < T.Num(); I++) Q.Rows.Add({ FString::Printf(TEXT("%d.  %s"), I + 1, *ADHCar::NameOf(T[I].Value)), Words(T[I].Key), TEXT(""), false, nullptr }); }
	if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("Nobody has finished a race for the cup yet"), TEXT(""), TEXT(""), false, nullptr }); Q.Rows.Add({ TEXT("Back"), TEXT(""), TEXT(""), true, [this] { Page(); } }); Q.Cancel = [this] { Page(); }; Y()->Ask(Q);
}
FString UDHSport::Key() const { FString K = FString::Printf(TEXT("%d,%d"), From.X, From.Y); for (const FIntPoint& Q : Route) K += FString::Printf(TEXT(";%d,%d"), Q.X, Q.Y); return K; }
void UDHSport::Begin(FIntPoint A, const TArray<FIntPoint>& R, bool bForMoney)
{
	if (Cup != None || Derby != None || R.Num() < 2 || Y()->Busy()) return; if (bForMoney && !S()->Pay(Entry)) return; From = A; Route = R; bMoney = bForMoney; Stops.Reset(); for (const FIntPoint& Q : R) Stops.Add(Cross(Q)); const FVector2D D = Stops[0] - Cross(A); Dir = FMath::Abs(D.X) > 1. ? FVector2D(FMath::Sign(D.X), 0) : FVector2D(0, FMath::Sign(D.Y)); Riders.Reset(); Riders.AddDefaulted_GetRef().Name = TEXT("Nick"); Cup = Open; Clock = Till = Lost = First = 0.f; Told = 9; Say(TEXT("Bring something fast to the line"));
}
/** Two and two, just past the crossing, the first ones furthest along. */
FVector UDHSport::Slot(int32 I) const { const FVector2D P = Cross(From) + Dir * (26. - (I / 2) * 8.5) + FVector2D(-Dir.Y, Dir.X) * (I % 2 ? -1.7 : 1.7); return FVector(P.X, P.Y, 0.) * 100.; }
double UDHSport::Worth(const FRider& R) const { return R.bOut ? -1e6 : R.Time > 0.f ? 1e6 - R.Time : R.Next * 10000. - R.Gap; }
int32 UDHSport::Place(int32 I) const { const double M = Worth(Riders[I]); int32 P = 0; for (const FRider& R : Riders) P += Worth(R) > M; return P; }
void UDHSport::Grid()
{
	static const TCHAR* Fast[] = { TEXT("turbo"), TEXT("pony"), TEXT("sportsedan"), TEXT("sports"), TEXT("muscle"), TEXT("hothatch"), TEXT("gt") }; const ADHCar* Mine = N()->Car; const float Base = FMath::Clamp(Mine ? Mine->Top * .27f : 18.f, 15.f, 24.f);
	for (int32 I = 1; I < Grid4; I++)
	{
		const FVector A = Slot(I); for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (!It->bKeep && !It->bPlayer && !It->bMine && !It->bHitched && *It != C()->Truck && FVector::Dist2D(It->GetActorLocation(), A) < 900.) { ADHCar* O = *It; C()->Drivers.RemoveAll([O](const FDHDriver& D) { return D.Car == O; }); if (IsValid(O->Sitter)) O->Sitter->Destroy(); O->Destroy(); }
		TArray<FString> K; for (const TCHAR* F : Fast) if (ADHCar::Data(F)) K.Add(F); ADHCar* V = C()->Spawn(OneOf(K), FVector2D(A) * .01, Dir, false, Coats[FMath::RandRange(0, 7)]); if (!V) continue; V->bKeep = true; V->bLocked = false; V->bLightsOn = true; ADHPerson* P = ADHPerson::Make(this, V->GetActorLocation(), 0.f, FMath::RandRange(1, 2)); P->Sit(V);
		FDHDriver& D = C()->Drivers.AddDefaulted_GetRef(); D.Car = V; D.H = Dir; D.Cruise = (Base + (I - 1) * 1.2f) * .82f; D.Route = Stops; D.bRush = true; D.bKeep = true; D.Halt = 1.f; FRider& R = Riders.AddDefaulted_GetRef(); R.V = V; R.Car = V->Kind; R.Name = Drivers[(I * 5 + int32(Clock * 7.f) + From.X + 20) % UE_ARRAY_COUNT(Drivers)];
	}
}
void UDHSport::Race(float Dt)
{
	Clock += Dt; ADHNick* Nk = N(); ADHStory* St = Y(); FRider* Me = &Riders[0]; const FVector2D P = FVector2D(Nk->Where()) * .01; if (St->Busy()) { Stop(TEXT("They raced without you")); return; } if (Nk->Hp <= 0.f) { Stop(TEXT("")); return; } if (Nk->Car) Me->Car = Nk->Car->Kind; auto Goal = [&](const FString& T, const FVector* A) { St->Objective = T; St->bMarker = A != nullptr; if (A) St->Marker = *A; };
	auto Still = [&] { if (ADHCar* V = Nk->Car) { V->Throttle = 0.f; const FVector L = V->Hull->GetPhysicsLinearVelocity(); if (V->Hull->IsSimulatingPhysics()) V->Hull->SetPhysicsLinearVelocity(FVector(0, 0, L.Z)); } };
	if (Cup == Open)
	{
		const FVector L = Slot(0); const bool bOn = Nk->Car && FVector::Dist2D(Nk->Car->GetActorLocation(), L) < 700. && FMath::Abs(Nk->Car->Speed) < 1.f; const FVector M = L + FVector(0, 0, 160.); Goal(TEXT("Take your place on the grid"), &M); if (bOn) { Grid(); Cup = Count; Till = Clock + 4.f; Told = 9; } else if (Clock > 240.f) Stop(TEXT("They went home")); return;
	}
	if (Cup == Count)
	{
		Still(); for (FDHDriver& D : C()->Drivers) for (const FRider& R : Riders) if (R.V.IsValid() && D.Car == R.V) D.Halt = .4f; Goal(TEXT("Ready"), nullptr); const int32 L = FMath::CeilToInt(Till - Clock); if (L != Told && L > 0 && L <= 3) { Told = L; C()->Sound(TEXT("ui"), Nk->Where(), .5f, .8f); Say(FString::FromInt(L)); } if (Clock >= Till) { Cup = Run; for (FDHDriver& D : C()->Drivers) for (const FRider& R : Riders) if (R.V.IsValid() && D.Car == R.V) D.Halt = 0.f; C()->Sound(TEXT("ui"), Nk->Where(), .8f, 1.6f); Say(TEXT("Go")); } return;
	}
	const float T = Clock - Till;
	for (int32 I = 1; I < Riders.Num(); I++) { FRider& R = Riders[I]; if (R.Time > 0.f || R.bOut) continue; const FDHDriver* D = C()->Drivers.FindByPredicate([&](const FDHDriver& X) { return X.Car == R.V; }); ADHCar* V = R.V.Get(); if (!V || V->Hp <= 0.f || !D || !IsValid(V->Sitter)) { R.bOut = true; continue; } R.Next = Stops.Num() - D->Route.Num(); if (D->bArrived) R.Time = T; else if (D->Route.Num()) R.Gap = (FVector2D(V->GetActorLocation()) * .01 - D->Route[0]).Size(); }
	if (Me->Time <= 0.f && !Me->bOut)
	{
		if (!Nk->Car) { Lost += Dt; if (Lost > 14.f) { Me->bOut = true; Say(TEXT("You are out of the race")); } } else Lost = 0.f; if ((P - Stops[Me->Next]).Size() < 16.) { Me->Next++; C()->Sound(TEXT("ui"), Nk->Where(), .5f, 1.5f); } if (Me->Next >= Stops.Num()) { Me->Time = T; Me->Gap = 0.; Say(TEXT("Home in ") + Words(T)); C()->Sound(TEXT("ui"), Nk->Where(), .7f, 1.4f); } else { Me->Gap = (P - Stops[Me->Next]).Size(); const FVector M(Stops[Me->Next].X * 100., Stops[Me->Next].Y * 100., 160.); Goal(FString::Printf(TEXT("%s of %d. Corner %d of %d.  %s"), Places[FMath::Min(5, Place(0))], Riders.Num(), Me->Next + 1, Stops.Num(), *Words(T)), &M); }
	}
	if (Me->bOut || Me->Time > 0.f || T > 600.f) Finish();
}
void UDHSport::Finish()
{
	const FRider Me = Riders[0]; const int32 Pl = Place(0); Won = 0; FString T = TEXT("You are out of the race");
	if (Me.Time > 0.f && bMoney) { Won = Pl == 0 ? Entry * 3 : Pl == 1 ? Entry : 0; if (Won) S()->Earn(Won); T = Pl == 0 ? FString::Printf(TEXT("First. You win $%d"), Won) : Pl == 1 ? FString::Printf(TEXT("Second. You get back $%d"), Won) : FString::Printf(TEXT("%s. They keep your $%d"), Places[FMath::Min(5, Pl)], Entry); }
	else if (Me.Time > 0.f)
	{
		const FString K = Key(); int32 No = 0; for (const auto& P : S()->Prep) if (P.Key.StartsWith(TEXT("cupat|"))) No = FMath::Max(No, P.Value); S()->Prep.Add(TEXT("cupat|") + K, No + 1); auto Drop = [&](const FString& Pre) { TArray<FString> D; for (const auto& P : S()->Times) if (P.Key.StartsWith(Pre)) D.Add(P.Key); for (const FString& X : D) S()->Times.Remove(X); };
		for (;;) { FString Old; int32 Lo = MAX_int32, Num = 0; for (const auto& P : S()->Prep) if (P.Key.StartsWith(TEXT("cupat|"))) { Num++; if (P.Value < Lo) { Lo = P.Value; Old = P.Key; } } if (Num <= 6) break; Drop(TEXT("cup|") + Old.Mid(6) + TEXT("|")); S()->Prep.Remove(Old); }
		const FString Pre = TEXT("cup|") + K + TEXT("|"); float Was = 1e9f; for (const auto& P : S()->Times) if (P.Key.StartsWith(Pre)) Was = FMath::Min(Was, P.Value); S()->Times.Add(Pre + FString::FromInt(No + 1) + TEXT("|") + Me.Car, FMath::RoundToFloat(Me.Time * 10.f) * .1f); for (;;) { FString Old; float Hi = -1.f; int32 Num = 0; for (const auto& P : S()->Times) if (P.Key.StartsWith(Pre)) { Num++; if (P.Value > Hi) { Hi = P.Value; Old = P.Key; } } if (Num <= 5) break; S()->Times.Remove(Old); }
		TArray<FRider> O = Riders; O.Sort([this](const FRider& A, const FRider& B) { return Worth(A) > Worth(B); }); FString L; for (const FRider& R : O) if (R.Time > 0.f) L += (L.IsEmpty() ? TEXT("") : TEXT(".  ")) + R.Name + TEXT(" ") + Words(R.Time); if (Me.Time < Was) L += TEXT(".  Best time so far"); if (Pl == 0) { S()->Prep.FindOrAdd(TEXT("cup_held"))++; Won = 1; T = TEXT("The cup goes to Nick.  ") + L; } else { S()->Prep.Add(TEXT("cup_held"), 0); S()->Prep.Add(TEXT("cup_lost"), 1); T = L; } Best = FMath::Min(Was, Me.Time);
	}
	S()->Keep(); Stop(T);
}
void UDHSport::Stop(const FString& Why)
{
	Cup = None; if (!Y()->Busy()) { Y()->Objective.Reset(); Y()->bMarker = false; } for (FRider& R : Riders) if (ADHCar* V = R.V.Get()) { V->bKeep = false; if (IsValid(V->Sitter)) V->Sitter->bKeep = false; for (FDHDriver& D : C()->Drivers) if (D.Car == V) { D.bKeep = D.bRush = D.bArrived = false; D.Route.Reset(); D.Path.Reset(); D.Planned = FVector2D(1e9, 0); D.Cruise = 9.; } } Riders.Reset(); Route.Reset(); if (!Why.IsEmpty()) Say(Why);
}

// ---- the muddy lot -----------------------------------------------------------------------------------------------------------
FTransform UDHSport::Mud() const { return ADHTown::Get(this)->Frame(FIntPoint(-3, 3)); }
FVector UDHSport::At(double X, double Z, double H) const { return Mud().TransformPosition(FVector(X * 100., Z * 100., H)); }
bool UDHSport::Riding() const { if (Derby != Run && Derby != Over) return false; const ADHNick* Nk = N(); return Nk && Nk->Car && List.ContainsByPredicate([&](const FWreck& W) { return W.V == Nk->Car; }); }
int32 UDHSport::Left() const { int32 K = 0; for (const FWreck& W : List) K += !W.bOut; return K; }
void UDHSport::Choose()
{
	FDHSheet Q; Q.Title = TEXT("Demolition derby"); const int32 Wn = S()->Prep.FindRef(TEXT("derby_won")), Wk = S()->Prep.FindRef(TEXT("derby_wrecks")); Q.Foot = FString::Printf(TEXT("Last one moving wins. Hit somebody every %d seconds. The others get cars of the same weight.%s"), int32(Idle), Wn + Wk ? *FString::Printf(TEXT(" Won %d, most wrecked in one go %d"), Wn, Wk) : TEXT(""));
	Q.Rows.Add({ TEXT("Whatever they give me"), TEXT(""), TEXT(""), true, [this] { TArray<FString> K = Real(Ordinary()); TArray<FString> H = Real(Heavy()); H.SetNum(FMath::Min(3, H.Num())); K.Append(H); Enter(OneOf(K)); } }); auto Group = [&](const TCHAR* W, const TArray<FString>& K) { if (!K.Num()) return; TArray<FString> T; for (const FString& X : K) { const FString So = SortOf(X); if (T.Num() < 3 && !So.IsEmpty()) T.AddUnique(So); } Q.Rows.Add({ W, TEXT(""), FString::Join(T, TEXT(", ")), true, [this, K] { Kinds(K); } }); }; Group(TEXT("Ordinary"), Real(Ordinary())); Group(TEXT("Heavy"), Real(Heavy())); Group(TEXT("Very heavy"), Real(Giant())); Group(TEXT("Everything else they have"), Real(Others())); Q.Cancel = [] {}; Y()->Ask(Q);
}
void UDHSport::Kinds(const TArray<FString>& K) { FDHSheet Q; Q.Title = TEXT("Take your pick"); Q.Foot = TEXT("They come out of the river, more or less"); for (const FString& X : K) Q.Rows.Add({ ADHCar::NameOf(X), SortOf(X), TEXT(""), true, [this, X] { Enter(X); } }); Q.Rows.Add({ TEXT("Back"), TEXT(""), TEXT(""), true, [this] { Choose(); } }); Q.Cancel = [this] { Choose(); }; Y()->Ask(Q); }
/** Alone here, so the list closes at once; the city's own drivers take the other places, in cars about as heavy. */
void UDHSport::Enter(const FString& Kind)
{
	if (Derby != None || Cup != None || Y()->Busy() || !S()->Pay(Fee)) return; ADHNick* Nk = N(); if (Nk->Carrying()) Nk->DropIt(); if (Nk->Car) Nk->GetOut(true); List.Reset(); DClock = 0.f; DTill = 5.f; DTold = 9; Leave = -1.f; bToldD = false; Won = 0;
	const double Kg = Spec(Kind, TEXT("kg"), 1600.); TArray<FString> All = Ordinary(), Pool; All.Append(Heavy()); All.Append(Giant()); All.Append(Others()); All = Real(All); for (const FString& K : All) if (K != TEXT("limo") && Spec(K, TEXT("kg"), 1600.) > Kg * .72 && Spec(K, TEXT("kg"), 1600.) < Kg * 1.5) Pool.Add(K); if (Pool.Num() < 3) { Pool = Real(Kg > 3000. ? Giant() : Ordinary()); if (Kg > 3000.) Pool.Append(Real({ TEXT("boxtruck") })); }
	TArray<int32> Sl; for (int32 I = 0; I < 8; I++) Sl.Insert(I, FMath::RandRange(0, Sl.Num())); TArray<int32> Nm; for (int32 I = 0; I < int32(UE_ARRAY_COUNT(Drivers)); I++) Nm.Insert(I, FMath::RandRange(0, Nm.Num())); const FTransform M = Mud();
	for (int32 I = 0; I < 8; I++)
	{
		FWreck& W = List.AddDefaulted_GetRef(); W.bMe = I == 0; W.Kind = I ? OneOf(Pool) : Kind; W.Name = I ? FString(Drivers[Nm[I]]) : FString(TEXT("Nick")); W.Slot = Sl[I]; W.Nerve = FMath::FRandRange(.6f, 1.f); W.Late = FMath::FRandRange(0.f, .7f); const double A = 2. * PI * (W.Slot + .5) / 8.; const FVector2D D = FVector2D(FMath::Cos(A) * 1.7, FMath::Sin(A)).GetSafeNormal(); const double E = FMath::Min((HalfX - 1.4) / FMath::Max(.01, FMath::Abs(D.X)), (HalfZ - 1.4) / FMath::Max(.01, FMath::Abs(D.Y)));
		const FVector P0 = At(0, 0), F = M.TransformVectorNoScale(FVector(-D.X, -D.Y, 0.)); ADHCar* V = C()->Spawn(W.Kind, FVector2D(P0) * .01, FVector2D(F), false, Coats[FMath::RandRange(0, 7)]); if (!V) { W.bOut = true; continue; } const FVector2D P = D * (E - V->Size.X * .5 - (FMath::Abs(D.X) > .3 && FMath::Abs(D.Y) > .3 ? 1.5 : 0.)); V->Place(At(P.X, P.Y, 25.), F); W.V = V; V->bKeep = true; V->bLocked = false; V->bStolen = true; V->bLightsOn = true; V->Hp = 100.f;
		W.Frail = FMath::Clamp(.95f / FMath::Max(.05f, float(Spec(W.Kind, TEXT("hurt"), 1.))), .55f, 12.f) * FMath::Max(1.f, FMath::Sqrt(V->Mass / 1700.f)); V->Beaten = W.Frail; if (I) { ADHPerson* Pn = ADHPerson::Make(this, V->GetActorLocation(), 0.f, FMath::RandRange(1, 6)); Pn->Sit(V); W.Man = Pn; V->bDriven = true; } else { Nk->GetIn(V); V->Wire = 0.f; }
	}
	Derby = Run; Crowd(true); Say(TEXT("Demolition derby"));
}
void UDHSport::Fail(int32 I, const FString& Why) { FWreck& W = List[I]; if (W.bOut) return; W.Place = Left(); W.bOut = true; W.Why = Why; if (List.IsValidIndex(W.By) && Why == TEXT("wrecked") && DClock - W.Struck < 25.f) List[W.By].Hits++; UE_LOG(LogTemp, Display, TEXT("DERBY %s is out: %s, place %d"), *W.Name, *Why, W.Place); }
void UDHSport::Hit(ADHCar* V, float Hard)
{
	if (Derby != Run || Hard < 2.f) return; const int32 I = List.IndexOfByPredicate([V](const FWreck& W) { return W.V == V; }); if (I < 0 || List[I].bOut) return; int32 J = -1; double B = 130.; for (int32 K = 0; K < List.Num(); K++) if (K != I && List[K].V.IsValid() && !List[K].bOut) { const ADHCar* O = List[K].V.Get(); const FVector D = O->GetActorLocation() - V->GetActorLocation(); auto Reach = [&](const ADHCar* Q) { const FVector L = Q->GetActorTransform().InverseTransformVectorNoScale(D.GetSafeNormal()); return FMath::Min(Q->Size.X * 50. / FMath::Max(.05, FMath::Abs(L.X)), Q->Size.Y * 100. / FMath::Max(.05, FMath::Abs(L.Y))); }; const double Gap = D.Size() - Reach(V) - Reach(O); if (Gap < B) { B = Gap; J = K; } }
	if (J < 0) return; for (const FIntPoint& Q : { FIntPoint(I, J), FIntPoint(J, I) }) { List[Q.X].Last = DClock; List[Q.X].By = Q.Y; List[Q.X].Struck = DClock; FWreck& W = List[Q.X]; if (!W.bMe && W.Back <= 0.f && FMath::FRand() < .65f) W.Back = FMath::FRandRange(.7f, 1.5f); }
	if (Hard > 5.f && Roar <= 0.f) { Roar = FMath::FRandRange(1.6f, 3.4f); C()->Sound(FMath::FRand() < .7f ? *FString::Printf(TEXT("crowd_cheer_%d"), FMath::RandRange(0, 2)) : *FString::Printf(TEXT("crowd_gasp_%d"), FMath::RandRange(0, 1)), At(0, -25., 300.), 1.f, FMath::FRandRange(.94f, 1.05f)); }
}
/** A man in a lent car with one idea. Backs off after a blow, comes again, and uses the back of the car when somebody is behind him. */
void UDHSport::Man(FWreck& W, float Dt)
{
	ADHCar* V = W.V.Get(); V->bDriven = true; V->bHandbrake = false; auto Hold = [&] { V->Throttle = V->Brake = V->Steer = 0.f; V->bHandbrake = true; }; if (DClock < DTill + W.Late) { Hold(); return; } W.Think -= Dt; auto Out = [&](const ADHCar* X) { return !List.ContainsByPredicate([X](const FWreck& Q) { return Q.V == X && !Q.bOut; }); };
	if (W.Think <= 0.f || !W.Foe.IsValid() || Out(W.Foe.Get())) { W.Think = FMath::FRandRange(3.f, 6.f); W.Foe = nullptr; double B = 1e9; for (const FWreck& O : List) if (&O != &W && !O.bOut && O.V.IsValid()) { int32 After = 0; for (const FWreck& X : List) After += &X != &W && !X.bMe && X.Foe == O.V; const double Q = FVector::Dist2D(O.V->GetActorLocation(), V->GetActorLocation()) * .01 + FMath::FRand() * 18. + After * 16.; if (Q < B) { B = Q; W.Foe = O.V; } } }
	ADHCar* F = W.Foe.Get(); if (!F) { Hold(); return; } const double Gap = FVector::Dist2D(V->GetActorLocation(), F->GetActorLocation()) * .01; const FVector L = V->GetActorTransform().InverseTransformPositionNoScale(F->GetActorLocation() + F->GetVelocity() * FMath::Clamp(Gap / 24., 0., .8)); const float Ang = FMath::Atan2(float(L.Y), float(L.X)); // to the right is more than nothing
	auto Rear = [&] { return FMath::Clamp(-FMath::UnwindRadians(Ang - PI) * 1.8f, -1.f, 1.f); };
	if (W.Back > 0.f) { W.Back -= Dt; V->Throttle = 0.f; V->Brake = 1.f; V->Steer = FMath::Abs(Ang) < 2.4f ? -FMath::Sign(Ang) : Rear(); W.Stuck = FMath::Abs(V->Speed) < .5f ? W.Stuck + Dt : 0.f; if (W.Stuck > .6f) W.Stuck = W.Back = 0.f; return; }
	if (FMath::Abs(Ang) > 2.3f && Gap < 15.) { V->Throttle = 0.f; V->Brake = 1.f; V->Steer = Rear(); }
	else
	{
		const FVector Q = Mud().InverseTransformPosition(V->GetActorLocation() + V->GetVelocity() * .7) * .01; const bool bWall = FMath::Abs(Q.X) > HalfX - 2.5 || FMath::Abs(Q.Y) > HalfZ - 2.5; const float Most = FMath::Lerp(9.f, 17.f, W.Nerve) * (FMath::Abs(Ang) < .5f ? 1.f : .55f); V->Steer = FMath::Clamp(Ang * 1.8f, -1.f, 1.f); if (bWall && V->Speed > 5.f && FMath::Abs(Ang) > .5f) { V->Throttle = 0.f; V->Brake = .8f; } else { V->Throttle = FMath::Clamp((Most - V->Speed) * .5f, 0.f, 1.f); V->Brake = 0.f; }
	}
	if (FMath::Abs(V->Speed) < .7f) { W.Stuck += Dt; if (W.Stuck > 1.f) { W.Stuck = 0.f; W.Back = FMath::FRandRange(.9f, 1.7f); } } else W.Stuck = FMath::Max(0.f, W.Stuck - Dt * 2.f);
}
void UDHSport::Wrecks(float Dt)
{
	DClock += Dt; Roar -= Dt; ADHNick* Nk = N(); ADHStory* St = Y(); if (St->Busy()) { Clear(); return; } FWreck& Me = List[0]; if (Riding()) { C()->Heat = 0.f; C()->Caught = 0.f; Nk->Hp = FMath::Max(Nk->Hp, 40.f); }
	for (int32 I = 0; I < List.Num(); I++)
	{
		FWreck& W = List[I]; ADHCar* V = W.V.Get(); if (Derby == Run && !W.bOut)
		{
			if (!V) { Fail(I, TEXT("gone")); continue; } if (DClock < DTill) { W.Last = DClock; const FVector L = V->Hull->GetPhysicsLinearVelocity(); if (V->Hull->IsSimulatingPhysics()) V->Hull->SetPhysicsLinearVelocity(FVector(0, 0, L.Z)); V->Hp = 100.f; } W.Stuck = W.bMe ? V->GetActorUpVector().Z < .3 ? W.Stuck + Dt : 0.f : W.Stuck; const bool bOver = V->GetActorUpVector().Z < .3 && DClock - W.Last > 5.f; V->Beaten = W.Frail * (1.f + FMath::Max(0.f, DClock - DTill - 45.f) / 45.f);
			if (V->Hp <= 0.f || bOver) Fail(I, TEXT("wrecked")); else if (DClock - W.Last > Idle) Fail(I, TEXT("idle")); else if (W.bMe && Nk->Car != V) Fail(I, TEXT("quit"));
		}
		if (V && !W.bMe) { if (Derby == Run && !W.bOut) Man(W, Dt); else { V->Throttle = V->Steer = 0.f; V->Brake = 0.f; V->bHandbrake = true; V->bDriven = false; if (W.bOut) V->Hp = 0.f; V->bLightsOn = !W.bOut; } }
	}
	if (Derby == Run)
	{
		if (Left() > 1 && DClock > DTill + Long) { int32 B = -1; for (int32 I = 0; I < List.Num(); I++) if (!List[I].bOut && (B < 0 || List[I].V->Hp > List[B].V->Hp)) B = I; for (int32 I = 0; I < List.Num(); I++) if (I != B && !List[I].bOut) Fail(I, TEXT("time")); }
		if (Left() <= 1) { for (FWreck& W : List) if (!W.bOut) W.Place = 1; Derby = Over; DTill = DClock + 9.f; }
	}
	else if (DClock > DTill) { Clear(); return; }
	if (Nk->Car && Nk->Car == Me.V.Get())
	{
		St->bMarker = false; if (Derby == Run && DClock < DTill) { Nk->Car->Throttle = 0.f; const int32 L = FMath::CeilToInt(DTill - DClock); if (L != DTold && L <= 3) { DTold = L; C()->Sound(TEXT("ui"), Nk->Where(), .5f, .8f); Say(FString::FromInt(L)); } St->Objective = TEXT("They go when the count is out"); }
		else if (Derby == Run && !Me.bOut) { if (DTold) { DTold = 0; C()->Sound(TEXT("ui"), Nk->Where(), .8f, 1.6f); Say(TEXT("Go")); } const int32 Id = FMath::CeilToInt(Idle - (DClock - FMath::Max(Me.Last, DTill))); St->Objective = FString::Printf(TEXT("%d of %d still move%s"), Left(), List.Num(), Id <= 15 ? *FString::Printf(TEXT(".  Hit somebody: %d"), Id) : Me.Hits ? *FString::Printf(TEXT("  You wrecked %d"), Me.Hits) : TEXT("")); }
	}
	if ((Me.bOut || Derby == Over) && !bToldD) { bToldD = true; Leave = Me.bOut ? 2.6f : 5.f; Result(Me); } if (Leave >= 0.f && (Leave -= Dt) < 0.f) StepOut();
	const float T = GetWorld()->GetTimeSeconds(); for (int32 I = 0; I < Fans.Num(); I++) if (IsValid(Fans[I])) { TInlineComponentArray<USkeletalMeshComponent*> L(Fans[I]); for (int32 K = 0; K < L.Num(); K++) { const float R = FMath::Frac(K * .618f), Up = FMath::Abs(FMath::Sin(T * (2.f + R * 2.5f) + R * 40.f)) * 11.f * (Roar > .4f ? 1.f : .25f) * R; FVector P = L[K]->GetRelativeLocation(); P.Z = L[K]->ComponentTags.Num() ? FCString::Atod(*L[K]->ComponentTags[0].ToString()) + Up : P.Z; L[K]->SetRelativeLocation(P); } }
}
void UDHSport::Result(FWreck& W)
{
	int32 Sum = W.Hits * Dent; const FString T = W.Place == 1 ? TEXT("You win") : W.Place == 2 ? TEXT("Second") : W.Why == TEXT("quit") ? FString(TEXT("You climbed out")) : W.Why == TEXT("idle") ? FString::Printf(TEXT("Nobody hit in %d seconds"), int32(Idle)) : FString::Printf(TEXT("%s of %d"), Places[FMath::Clamp(W.Place - 1, 0, 5)], List.Num()); Sum += W.Place == 1 ? Purse : W.Place == 2 ? Second : 0; Won = Sum; if (Sum) S()->Earn(Sum); if (W.Place == 1) S()->Prep.FindOrAdd(TEXT("derby_won"))++; int32& M = S()->Prep.FindOrAdd(TEXT("derby_wrecks")); M = FMath::Max(M, W.Hits); S()->Keep(); C()->Sound(TEXT("ui"), N()->Where(), .5f, 1.3f);
	Say(FString::Printf(TEXT("%s. %s"), *T, Sum ? *FString::Printf(TEXT("$%d for %s"), Sum, W.Place > 2 ? *FString::Printf(TEXT("%d wrecked"), W.Hits) : W.Hits ? *FString::Printf(TEXT("that and %d wrecked"), W.Hits) : TEXT("it")) : TEXT("Nothing for that")));
}
/** Off the mud, to the fence beside the desk, where one can watch the rest. */
void UDHSport::StepOut() { ADHNick* Nk = N(); if (!Y()->Busy()) { Y()->Objective.Reset(); Y()->bMarker = false; } if (Nk->Car && List.Num() && Nk->Car == List[0].V.Get()) Nk->GetOut(true); const FVector L = Mud().InverseTransformPosition(Nk->Where()) * .01; if (FMath::Abs(L.X) < HalfX + 1. && FMath::Abs(L.Y) < HalfZ + 1. && Nk->Hp > 0.f) Nk->Put(At(2.6, 25.5, 25.) + FVector(0, 0, 95.), Mud().Rotator().Yaw - 90.f); }
void UDHSport::Clear() { if (Riding()) StepOut(); Derby = None; if (!Y()->Busy()) Y()->Objective.Reset(); for (FWreck& W : List) { if (W.Man.IsValid()) W.Man->Destroy(); if (W.V.IsValid()) W.V->Destroy(); } List.Reset(); Leave = -1.f; Crowd(false); }
void UDHSport::Crowd(bool bOn)
{
	for (AActor* A : Fans) if (IsValid(A)) A->Destroy(); Fans.Reset(); if (Bed) { Bed->Stop(); Bed->DestroyComponent(); Bed = nullptr; } if (!bOn) return; AActor* A = GetWorld()->SpawnActor<AActor>(); USceneComponent* R = NewObject<USceneComponent>(A); A->SetRootComponent(R); R->SetWorldTransform(Mud()); R->RegisterComponent(); Fans.Add(A); Bed = C()->Loop(TEXT("crowd_fight"), R, 15000.f); if (Bed) { Bed->SetVolumeMultiplier(.5f); Bed->Play(); }
	static const TCHAR* Who[] = { TEXT("Male_Adult_03"), TEXT("Male_Adult_04"), TEXT("Male_Adult_07"), TEXT("Male_Adult_12"), TEXT("Female_Adult_09"), TEXT("Female_Adult_14") }; static const TCHAR* Mv[] = { TEXT("Angry"), TEXT("Around"), TEXT("Angry") }; /* "Cool" is a walk, not a way to stand */ FRandomStream Q(21); const int32 Num = S()->Quality == 0 ? 12 : S()->Quality == 1 ? 20 : 30;
	for (int32 I = 0; I < Num; I++)
	{
		const bool bNorth = I % 5 < 3; const int32 Rw = Q.RandRange(0, 3); double X = -29. + Q.FRandRange(0.f, 57.f); if (!bNorth && FMath::Abs(X) < 9.) X += X < 0. ? -10. : 10.; const double Z = bNorth ? -23.4 - Rw * 1.35 : 23.2 + Rw * 1.35, H = 15. + 42. * (Rw + 1); USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/People/%s.%s"), Who[I % 6], Who[I % 6]), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!M) continue; USkeletalMeshComponent* K = NewObject<USkeletalMeshComponent>(A); K->SetupAttachment(R); K->SetSkeletalMesh(M); K->SetRelativeLocationAndRotation(FVector(X * 100., Z * 100., H), FRotator(0., (bNorth ? 90. : -90.) - 90. + Q.FRandRange(-23.f, 23.f), 0.)); K->ComponentTags.Add(FName(*FString::Printf(TEXT("%.0f"), H)));
		K->SetCollisionEnabled(ECollisionEnabled::NoCollision); K->SetCastShadow(false); K->bEnableUpdateRateOptimizations = true; K->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; K->RegisterComponent(); if (UAnimSequence* An = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/People/%s.%s"), Mv[I % 3], Mv[I % 3]), nullptr, LOAD_NoWarn | LOAD_Quiet)) { K->PlayAnimation(An, true); K->SetPosition(Q.FRandRange(0.f, An->GetPlayLength()), false); }
	}
}

// ---- the harbor --------------------------------------------------------------------------------------------------------------
bool UDHSport::Wet(const UObject* On, const FVector& P) { const double X = P.X * .01, Q = P.Y * .01; return Q > (X > West && X < East ? Quay : Bank) + .1 && P.Z > -500.; } // below that are the tunnels and the rooms under the docks
void UDHSport::Swim(float Dt)
{
	ADHNick* Nk = N(); const FVector Me = Nk->GetActorLocation(); auto Splash = [&](const FVector& P, float L, float Pt) { C()->Sound(TEXT("splash"), FVector(P.X, P.Y, Water * 100.), L, Pt); };
	if (!bSwim) { if (Nk->Car || Nk->Busy() || Nk->Hp <= 0.f || !Wet(this, Me) || Me.Z > (Water - .7) * 100. + 91.) return; bSwim = true; Stroke = SwimT = 0.f; Splash(Me, 1.f, .9f); if (Nk->Carrying()) Nk->DropIt(); S()->Hand.Reset(); Nk->Shake = FMath::Max(Nk->Shake, .8f); Nk->GetCharacterMovement()->StopMovementImmediately(); Nk->GetCharacterMovement()->DisableMovement(); if (UDHPaper* P = UDHPaper::Get(this)) P->Hint(TEXT("water"), true); if (!Lamp) { Lamp = GetWorld()->SpawnActor<APointLight>(); Lamp->SetMobility(EComponentMobility::Movable); ULightComponent* L = Lamp->GetLightComponent(); L->SetLightColor(FLinearColor(1.f, .62f, .17f)); Cast<UPointLightComponent>(L)->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(70.f); Cast<UPointLightComponent>(L)->SetAttenuationRadius(2600.f); UPointLightComponent* Sk = NewObject<UPointLightComponent>(Lamp); Sk->ComponentTags.Add(TEXT("sky")); Sk->SetMobility(EComponentMobility::Movable); Sk->SetIntensityUnits(ELightUnits::Candelas); Sk->SetIntensity(45.f); Sk->SetLightColor(FLinearColor(.35f, .5f, .8f)); Sk->SetAttenuationRadius(2200.f); Sk->SetCastShadows(false); Sk->SetSpecularScale(.4f); Sk->SetupAttachment(L); Sk->RegisterComponent(); /* what the sky gives, over his head */ L->SetCastShadows(false); } Lamp->SetActorHiddenInGame(false); }
	if (Nk->Hp <= 0.f || Nk->Car || !Wet(this, Me)) { bSwim = false; if (Lamp) Lamp->SetActorHiddenInGame(true); if (!Nk->Car && !Nk->Busy() && Nk->Hp > 0.f) Nk->GetCharacterMovement()->SetMovementMode(MOVE_Falling); return; }
	SwimT += Dt; if (!bColder && SwimT > 1.2f) { bColder = true; Y()->Say(TEXT("NICK"), TEXT("Cold. That's cold. That isn't all water.")); } const double L = Ladder(Me.X * .01), Shore = Me.X * .01 > West && Me.X * .01 < East ? Quay : Bank; FVector To(L * 100., (Quay + .62) * 100., Me.Z); Lamp->SetActorLocation(FVector((L + .7) * 100., (Quay + .5) * 100., 160.)); if (UActorComponent* Sk = Lamp->FindComponentByTag(UPointLightComponent::StaticClass(), TEXT("sky"))) Cast<UPointLightComponent>(Sk)->SetWorldLocation(Me + FVector(0, 0, 420.)); const double Near = FVector::Dist2D(To, Me); FVector2D I(0); bool bFast = false;
	if (APlayerController* PC = Cast<APlayerController>(Nk->GetController())) if (!Nk->bMenu) { I = FVector2D(PC->IsInputKeyDown(EKeys::W) - PC->IsInputKeyDown(EKeys::S) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY), PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX)); bFast = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick); }
	const bool bKeys = I.Size() > .2; if (Shore < Quay && Me.Y < (Quay + .7) * 100.) To = FVector(Me.X, (Quay + 2.) * 100., Me.Z); /* round the end of the pier first */ FVector D = bKeys ? FRotator(0., Nk->Looking().Rotation().Yaw, 0.).RotateVector(FVector(I.X, I.Y, 0.)).GetClampedToMaxSize(1.) : ((To - Me) * .01 * FVector(1, 1, 0)).GetClampedToMaxSize(1.); FVector P = Me + D * (bFast ? 210. : 140.) * Dt * FMath::Min(1.f, SwimT * 2.f); const bool bBeside = Shore < Quay; if (bBeside && P.Y < (Quay + .45) * 100.) { P.X = Me.X < 0. ? FMath::Min(P.X, (West - .5) * 100.) : FMath::Max(P.X, (East + .5) * 100.); } P.Y = FMath::Max(P.Y, (Shore + .45) * 100.); P.Y = FMath::Min(P.Y, (Quay + 59.) * 100.); P.Z = FMath::Lerp(P.Z, (Water - 1.36) * 100. + 91. + FMath::Sin(SwimT * 2.1f) * 6., 1. - FMath::Exp(-Dt * 4.)); Nk->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics); if (Nk->GetCharacterMovement()->MovementMode != MOVE_None) Nk->GetCharacterMovement()->DisableMovement();
	Stroke += Dt; if (Stroke > 1.f) { Stroke = 0.f; Splash(P, .13f, FMath::FRandRange(1.1f, 1.4f)); } if (!bKeys && Near < 35.) { bSwim = false; Lamp->SetActorHiddenInGame(true); const FVector H(0, 0, 91.); Nk->Along({ FVector(L, Quay + .55, -1.2) * 100. + H, FVector(L, Quay + .55, .32) * 100. + H, FVector(L, Quay - .7, .34) * 100. + H, FVector(L, Quay - 1.6, .08) * 100. + H }); }
}
/** Cars float for a moment and go under slowly; whoever is in one comes up beside it. */
void UDHSport::Sink(float Dt)
{
	ADHNick* Nk = N(); static float Beat = 0.f; Beat -= Dt; const bool bNear = Nk->Where().Y > (Wall - 40.) * 100.; if (!bNear && !Sunk.Num()) return;
	if (Beat <= 0.f) { Beat = .1f; const ADHDocks* Dk = ADHDocks::Get(this); for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) { const FVector P = It->GetActorLocation(); if (P.Z > It->HullZ() + 10. - 40. || P.Z < -1200. || !Wet(this, P) || It->bHitched || It->bStill || It->bAdrift || It->bPuppet || !It->Hull->IsSimulatingPhysics() || Sunk.ContainsByPredicate([&](const FSunk& Q) { return Q.V == *It; })) continue; (void)Dk; Sunk.Add({ *It, 0.f }); C()->Sound(TEXT("splash"), P, 1.f, .7f); if (It->Gear && It->Gear->Load) It->Gear->Release(); UE_LOG(LogTemp, Display, TEXT("SPORT %s in the water"), *It->Kind); } }
	for (int32 I = Sunk.Num() - 1; I >= 0; I--)
	{
		FSunk& Q = Sunk[I]; ADHCar* V = Q.V.Get(); if (!V) { Sunk.RemoveAt(I); continue; } const float Was = Q.T; Q.T += Dt; V->Throttle = V->Brake = V->Steer = 0.f; if (Q.T > 7.f) V->bLightsOn = false; const FVector P = V->GetActorLocation(); FVector Vl = V->Hull->GetPhysicsLinearVelocity(); const double Want = Q.T < 2.2f ? FMath::Clamp(((Water + .1) * 100. - P.Z) * 1.4, -160., 80.) : -55.; Vl = FVector(Vl.X * (1. - Dt * 1.3), Vl.Y * (1. - Dt * 1.3), FMath::Lerp(Vl.Z, Want + 981. * Dt, .25)); if (V->Hull->IsSimulatingPhysics()) { V->Hull->SetPhysicsLinearVelocity(Vl); V->Hull->SetPhysicsAngularVelocityInRadians(V->Hull->GetPhysicsAngularVelocityInRadians() * (1. - Dt * 1.5) + V->GetActorRightVector() * (Q.T > 2.2f ? .05 * Dt : 0.)); }
		if (Nk->Car == V && Q.T > 3.2f) { Nk->GetOut(true); Nk->Put(FVector(P.X, FMath::Max(P.Y, ((P.X > West * 100. && P.X < East * 100. ? Quay : Bank) + 1.) * 100.), (Water - .75) * 100. + 91.), Nk->GetActorRotation().Yaw); }
		if (Was <= 1.4f && Q.T > 1.4f) for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->LiesIn == V || It->Car == V) { if (It->Car == V) It->StepOut(1.); It->KnockDown(FVector(0), false); It->LayDown(FVector(P.X, FMath::Max(P.Y, (Quay + 1.2) * 100.), (Water - .3) * 100.)); }
		if (Q.T > 11.f && Nk->Car != V) { Sunk.RemoveAt(I); Gone(V); }
	}
}
void UDHSport::Gone(ADHCar* V)
{
	const ADHBus* Bs = ADHBus::Get(this); const bool bBus = Bs && Bs->Car == V; if (V == C()->Truck || bBus) { if (Y()->Night > 0) { V->Hp = 0.f; return; } V->Hp = 45.f; V->Place(bBus ? FVector(900., -2100., 5.) : FVector(1700., -1900., 5.), FVector(0, 1, 0)); V->Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); const int32 M = FMath::Min(300, S()->Cash); S()->Pay(M); Say(FString::Printf(TEXT("A diver, a crane and $%d later, your %s is back in the yard. It drips"), M, bBus ? TEXT("bus") : TEXT("truck"))); return; }
	if (UDHGarage* G = UDHGarage::Get(this)) { const int32 I = G->Kept.IndexOfByKey(V); if (I >= 0) { G->Kept.RemoveAt(I); if (S()->Garage.IsValidIndex(I)) S()->Garage.RemoveAt(I); S()->Keep(); Say(FString::Printf(TEXT("Your %s is at the bottom of the harbor"), *V->Title)); } } if (Y()->Night > 0) return; V->Destroy();
}
/** Out cold or wide awake, people drift to the ladder and end up on the quay. */
void UDHSport::Drift(float Dt)
{
	static float Beat = 0.f; Beat -= Dt; if (N()->Where().Y < (Wall - 60.) * 100. && !Floats.Num()) return;
	if (Beat <= 0.f) { Beat = .25f; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { ADHPerson* P = *It; if (P->Mood == ADHPerson::Ride || P->Mood == ADHPerson::Stowed || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Grabbed || P->bPuppet) continue; const FVector A = P->Lying(); if (!Wet(this, A) || A.Z > 0. || Floats.ContainsByPredicate([P](const FFloat& F) { return F.P == P; })) continue; C()->Sound(TEXT("splash"), A, .7f, 1.f); if (P->Mood != ADHPerson::Down) P->KnockDown(FVector(0), false); Floats.Add({ P, Landing(A.X, Floats.Num() % 4), 0.f }); } }
	for (int32 I = Floats.Num() - 1; I >= 0; I--)
	{
		FFloat& F = Floats[I]; ADHPerson* P = F.P.Get(); if (!P) { Floats.RemoveAt(I); continue; } F.T += Dt; const FVector A = P->Lying(), To(F.To.X, (Quay + .7) * 100., 0.); if (FVector::Dist2D(A, To) > 60. && F.T < 16.f) { const FVector D = ((To - A) * FVector(1, 1, 0)).GetSafeNormal() * 170.; P->GetMesh()->SetAllPhysicsLinearVelocity(FVector(D.X, D.Y, FMath::Clamp(((Water - .15) * 100. - A.Z) * 3., -100., 160.) + 981. * Dt)); continue; }
		P->LayDown(F.To + FVector(0, 0, 40.)); P->DownFor = FMath::Max(P->DownFor, 9.f); C()->Sound(P->Woman() ? TEXT("gasp_w_0") : TEXT("moan_0"), F.To, .5f); Floats.RemoveAt(I);
	}
}

// ---- what the keys say -------------------------------------------------------------------------------------------------------
bool UDHSport::Offers(ADHNick* Nk, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	if (!Y() || !S() || !ADHTown::Get(this)) return false; if (bSwim) { E.Reset(); F.Reset(); const FVector Me = Nk->GetActorLocation(); const double L = Ladder(Me.X * .01); if (FVector::Dist2D(Me, FVector(L, Quay + .62, 0.) * 100.) < 100.) E.Add({ TEXT("Climb out"), 0.f, -5., [this, Nk, L] { bSwim = false; if (Lamp) Lamp->SetActorHiddenInGame(true); const FVector H(0, 0, 91.); Nk->Along({ FVector(L, Quay + .55, -1.2) * 100. + H, FVector(L, Quay + .55, .32) * 100. + H, FVector(L, Quay - .7, .34) * 100. + H, FVector(L, Quay - 1.6, .08) * 100. + H }); } }); return true; }
	if (Riding()) { E.Reset(); F.Reset(); E.Add({ TEXT("Climb out and give up"), 1.f, 0., [Nk] { Nk->GetOut(true); } }); return true; } if (Y()->Night > 0 || Y()->Phase != ADHStory::Play || Y()->Busy() || Nk->Carrying()) return false; const FVector Me = Nk->Where(); auto Read = [&](const TCHAR* T) { E.Add({ T, 0.f, -2., [] {} }); };
	if (FVector::Dist2D(Me, FDHOffer::Flat(At(4.6, 26.9))) < 260. && FMath::Abs(Me.Z) < 400.) { if (Nk->Car) Read(TEXT("Leave it outside. They lend you one")); else if (Derby != None) Read(TEXT("Wait till the mud settles")); else if (C()->Wanted > 0) Read(TEXT("Not with the police behind you")); else E.Add({ FString::Printf(TEXT("Demolition derby: $%d to enter, $%d to win"), Fee, Purse), 0.f, -2., [this] { if (S()->Cash < Fee) Say(TEXT("Not enough money")); else Choose(); } }); return false; }
	FVector A; if (Spot(Me, A) && FVector::Dist2D(Me, A) < 280. && FMath::Abs(Me.Z - A.Z) < 300.) { if (Cup == Count || Cup == Run) Read(TEXT("They are out on the street already")); else if (Cup == Open) F.Add({ TEXT("Never mind the race"), .5f, -2., [this] { const bool b = bMoney; Stop(TEXT("Another time")); if (b) S()->Earn(Entry); } }); else if (C()->Wanted == 0) E.Add({ TEXT("Race from here"), 0.f, -2., [this, A] { From = FIntPoint(FMath::RoundToInt((A.X * .01 - 66.) / 132.), FMath::RoundToInt((A.Y * .01 - 40.) / 80.)); if (!InCity(Cross(From))) From = FIntPoint(FMath::Clamp(From.X, -6, 5), FMath::Clamp(From.Y, -6, 5)); Page(); } }); }
	return false;
}
TArray<FString> UDHSport::Status() const { TArray<FString> L; if (Cup == Run) for (int32 I = 0; I < Riders.Num(); I++) for (int32 K = 0; K < Riders.Num(); K++) if (Place(K) == I) L.Add(FString::Printf(TEXT("%d  %s"), I + 1, *Riders[K].Name)); return L; }
FString UDHSport::Tale() const { FString T; for (const FRider& R : Riders) T += FString::Printf(TEXT("%s %d/%d %.0fs%s  "), *R.Name, R.Next, Stops.Num(), R.Time, R.bOut ? TEXT(" out") : TEXT("")); for (const FWreck& W : List) T += FString::Printf(TEXT("%s hp %.0f hits %d%s  "), *W.Name, W.V.IsValid() ? W.V->Hp : -1.f, W.Hits, W.bOut ? *(TEXT(" out ") + W.Why) : TEXT("")); return T; }
