#include "DHFolk.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHStory.h"
#include "DHState.h"
#include "DHGarage.h"
#include "DHDanny.h"
#include "DHTown.h"
#include "DHThing.h"
#include "DHCar.h"
#include "DHGrab.h"
#include "DHNet.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	struct FStop { float H; const TCHAR* To; }; struct FReg { const TCHAR* Name; const TCHAR* Look; const TCHAR* Kind; double X, Z; const TCHAR* Does; TArray<int32> Friends; TArray<FStop> Night; bool bDrive; };
	const TArray<FReg>& All() { static const TArray<FReg> L = {
		{ TEXT("Leonard Fitch"), TEXT("coat"), TEXT("clerk"), -150, 31.4, TEXT("does the books for half the block"), { 4, 11 }, { { 20.0f, TEXT("home") }, { 20.6f, TEXT("diner") }, { 22.5f, TEXT("checks") }, { 24.2f, TEXT("diner") }, { 26.5f, TEXT("home") } }, false },
		{ TEXT("Doris Kemp"), TEXT("woman"), TEXT("nurse"), 150, 31.4, TEXT("works nights at the clinic"), { 2, 13 }, { { 20.0f, TEXT("home") }, { 21.4f, TEXT("guns") }, { 23.0f, TEXT("diner") }, { 24.0f, TEXT("subway") }, { 27.5f, TEXT("home") } }, false },
		{ TEXT("Otis Rainey"), TEXT("denim"), TEXT("musician"), 110, -31.4, TEXT("plays wherever they let him"), { 1, 6 }, { { 20.0f, TEXT("home") }, { 21.0f, TEXT("bar") }, { 23.4f, TEXT("alley") }, { 24.0f, TEXT("bar") }, { 26.8f, TEXT("diner") }, { 27.8f, TEXT("home") } }, false },
		{ TEXT("Sam Bellows"), TEXT("worker"), TEXT("cabbie"), -110, 48.6, TEXT("drives a cab, not tonight"), { 5, 9 }, { { 20.0f, TEXT("diner") }, { 21.8f, TEXT("corner") }, { 23.0f, TEXT("deli") }, { 24.4f, TEXT("diner") }, { 27.0f, TEXT("home") } }, true },
		{ TEXT("Iris Dunmore"), TEXT("woman2"), TEXT("landlord"), -20, -48.6, TEXT("owns three buildings and one heater"), { 0, 8 }, { { 20.0f, TEXT("home") }, { 20.8f, TEXT("checks") }, { 22.0f, TEXT("clothes") }, { 23.5f, TEXT("home") }, { 25.0f, TEXT("wall") }, { 25.8f, TEXT("home") } }, false },
		{ TEXT("Benny Orlov"), TEXT("jacket"), TEXT("bookie"), 90, 48.6, TEXT("takes bets in the Rookery"), { 3, 7 }, { { 20.0f, TEXT("home") }, { 20.9f, TEXT("bar") }, { 23.8f, TEXT("alley") }, { 24.3f, TEXT("bar") }, { 28.0f, TEXT("home") } }, false },
		{ TEXT("June Castile"), TEXT("woman2"), TEXT("student"), -160, -31.4, TEXT("films everything"), { 2, 16 }, { { 20.0f, TEXT("subway") }, { 21.0f, TEXT("alley") }, { 22.2f, TEXT("diner") }, { 24.5f, TEXT("news") }, { 25.5f, TEXT("home") } }, false },
		{ TEXT("Moe Tarkin"), TEXT("brown"), TEXT("dealer"), 30, -48.6, TEXT("sells watches on the corner"), { 5, 17 }, { { 20.0f, TEXT("corner") }, { 22.0f, TEXT("pawn") }, { 22.6f, TEXT("corner") }, { 24.8f, TEXT("bar") }, { 27.4f, TEXT("home") } }, false },
		{ TEXT("Harold Voss"), TEXT("coat"), TEXT("banker"), 170, -31.4, TEXT("has a second apartment nobody knows about"), { 4 }, { { 20.0f, TEXT("home") }, { 21.2f, TEXT("wall") }, { 23.6f, TEXT("bar") }, { 25.0f, TEXT("home") } }, true },
		{ TEXT("Patty Sorensen"), TEXT("woman"), TEXT("cabbie"), -90, -48.6, TEXT("drives the day shift, and can't sleep"), { 3, 12 }, { { 20.0f, TEXT("home") }, { 22.0f, TEXT("guns") }, { 23.4f, TEXT("deli") }, { 24.0f, TEXT("diner") }, { 26.0f, TEXT("home") } }, true },
		{ TEXT("Father Quill"), TEXT("coat"), TEXT("priest"), 20, 111.4, TEXT("walks when he can't sleep"), { 15, 14 }, { { 20.0f, TEXT("home") }, { 21.0f, TEXT("subway") }, { 22.0f, TEXT("deli") }, { 23.0f, TEXT("bar") }, { 24.0f, TEXT("home") } }, false },
		{ TEXT("Gil Pomerantz"), TEXT("brown"), TEXT("dentist"), -40, 111.4, TEXT("has an office over the pawnshop"), { 0, 18 }, { { 20.0f, TEXT("alley") }, { 21.3f, TEXT("diner") }, { 22.8f, TEXT("clothes") }, { 23.6f, TEXT("wall") }, { 24.6f, TEXT("home") } }, false },
		{ TEXT("Big Teddy Ames"), TEXT("worker"), TEXT("mover"), 120, 31.4, TEXT("carries pianos, badly"), { 9, 19 }, { { 20.0f, TEXT("deli") }, { 21.0f, TEXT("bar") }, { 25.0f, TEXT("diner") }, { 26.8f, TEXT("home") } }, false },
		{ TEXT("Nadia Frost"), TEXT("woman2"), TEXT("banker"), -120, -31.4, TEXT("moves other people's money"), { 1, 20 }, { { 20.0f, TEXT("home") }, { 21.6f, TEXT("diner") }, { 23.0f, TEXT("corner") }, { 23.8f, TEXT("home") } }, true },
		{ TEXT("Eli Trask"), TEXT("denim"), TEXT("gambler"), 50, 111.4, TEXT("is good for it by Friday"), { 10, 5 }, { { 20.0f, TEXT("checks") }, { 21.0f, TEXT("pawn") }, { 22.0f, TEXT("bar") }, { 25.5f, TEXT("subway") }, { 27.0f, TEXT("home") } }, false },
		{ TEXT("Ruthanne Cole"), TEXT("woman"), TEXT("talker"), -55, -111.4, TEXT("knows everybody's cousin"), { 10, 11 }, { { 20.0f, TEXT("guns") }, { 22.4f, TEXT("deli") }, { 23.2f, TEXT("diner") }, { 26.0f, TEXT("home") } }, false },
		{ TEXT("Denny Marr"), TEXT("jacket"), TEXT("undercover"), 140, -48.6, TEXT("is in plumbing, he says"), { 6 }, { { 20.0f, TEXT("diner") }, { 21.6f, TEXT("bar") }, { 23.4f, TEXT("corner") }, { 24.6f, TEXT("news") }, { 26.0f, TEXT("home") } }, true },
		{ TEXT("Lucille Banks"), TEXT("woman2"), TEXT("dealer"), -170, 31.4, TEXT("sells umbrellas when it rains"), { 7, 15 }, { { 20.0f, TEXT("subway") }, { 22.2f, TEXT("news") }, { 23.6f, TEXT("guns") }, { 25.0f, TEXT("home") } }, false },
		{ TEXT("Arthur Penn"), TEXT("coat"), TEXT("landlord"), 45, -111.4, TEXT("collects on the first, and the second"), { 11, 13 }, { { 20.0f, TEXT("home") }, { 21.0f, TEXT("checks") }, { 22.2f, TEXT("alley") }, { 23.0f, TEXT("home") } }, true },
		{ TEXT("Vic Lomax"), TEXT("jacket"), TEXT("costa"), 100, 31.4, TEXT("works for a man who works for Costa"), { 12 }, { { 20.0f, TEXT("bar") }, { 22.5f, TEXT("wall") }, { 23.2f, TEXT("bar") }, { 26.0f, TEXT("alley") }, { 26.6f, TEXT("home") } }, false },
		{ TEXT("Maxine Holt"), TEXT("woman"), TEXT("bookie"), -100, 48.6, TEXT("never wrote a number down"), { 13, 8 }, { { 20.0f, TEXT("home") }, { 21.0f, TEXT("news") }, { 22.0f, TEXT("bar") }, { 24.6f, TEXT("diner") }, { 26.4f, TEXT("home") } }, false } }; return L; }
	struct FSpot { const TCHAR* Id; double X, Z; const TCHAR* Name; }; const FSpot Spots[] = { { TEXT("diner"), -45.2, 31.5, TEXT("the Blue Comet") }, { TEXT("bar"), 27.2, 31.5, TEXT("the Rookery") }, { TEXT("pawn"), -5.2, 31.5, TEXT("the pawnshop") }, { TEXT("clothes"), -42.8, 31.5, TEXT("the clothing store") }, { TEXT("guns"), 47.2, 31.5, TEXT("the laundromat") }, { TEXT("deli"), 11.0, 31.4, TEXT("Orlo's deli") }, { TEXT("news"), 48.0, -31.4, TEXT("the newsstand") }, { TEXT("checks"), -38.0, -31.4, TEXT("the check-cashing place") }, { TEXT("subway"), 26.0, 47.2, TEXT("the subway stairs") }, { TEXT("alley"), -0.5, 31.2, TEXT("the alley behind the pawnshop") }, { TEXT("corner"), 57.4, -12.0, TEXT("the corner by the newsstand") }, { TEXT("wall"), -57.4, -8.0, TEXT("the dark side of the block") } };
	const FSpot* SpotOf(const FString& P) { for (const FSpot& Q : Spots) if (P == Q.Id) return &Q; return nullptr; }
	constexpr float HourLong = 180.f, FromH = 20.f, TillH = 29.f; constexpr double WalkV = 1.45, DriveV = 9., NearM = 72.; const TCHAR* Shops[] = { TEXT("diner"), TEXT("clothes"), TEXT("pawn"), TEXT("bar"), TEXT("guns") };
	bool IsShop(const FString& P) { for (const TCHAR* Q : Shops) if (P == Q) return true; return false; }
	FVector Stand(int32 I, const FString& P) { if (const FSpot* Q = SpotOf(P)) return FVector(Q->X, Q->Z, .15) * 100.; return FVector(All()[I].X, All()[I].Z, .15) * 100.; }
	FString Called1(const FString& P) { const FSpot* Q = SpotOf(P); return Q ? FString(Q->Name) : FString(TEXT("home")); }
	FString First(int32 I) { FString A = All()[I].Name; A.Split(TEXT(" "), &A, nullptr); return A; }
	FString Clock(float H) { const int32 M = FMath::RoundToInt(H * 60.f) % 1440; return FString::Printf(TEXT("%d:%02d %s"), (M / 60 + 11) % 12 + 1, M % 60, M >= 720 ? TEXT("PM") : TEXT("AM")); }
	FString Any(std::initializer_list<const TCHAR*> L) { return FString(*(L.begin() + FMath::RandRange(0, int32(L.size()) - 1))); }
	constexpr float Awakes = 260.f, LoseAfter = 40.f; constexpr double FarOff = 18500.; constexpr int32 MostMarks = 12;
	struct FJunk { const TCHAR* Id; const TCHAR* Name; FVector Size; float Mass, Hurt; const TCHAR* Snd; float Db, Pitch; }; // width, depth, height in cm
	const FJunk Kinds[] = { { TEXT("trashbag"), TEXT("trash bag"), FVector(52, 46, 57), 7, 9, TEXT("bodyfall_1"), -9, 1.5f }, { TEXT("can"), TEXT("trash can"), FVector(62, 56, 95), 11, 30, TEXT("clank"), -3, .85f }, { TEXT("cardboard_street"), TEXT("box"), FVector(38, 52, 35), 3, 4, TEXT("block_1"), -9, .8f }, { TEXT("plastic"), TEXT("crate"), FVector(30, 40, 26), 3, 14, TEXT("block_0"), -5, 1.3f }, { TEXT("wooden"), TEXT("crate"), FVector(82, 41, 35), 10, 28, TEXT("block_2"), -2, .8f }, { TEXT("old_tyre"), TEXT("tire"), FVector(60, 60, 16), 9, 20, TEXT("bodyfall_0"), -7, 1.3f } };
	/** Which kind a street mesh is, and whether it is the main part (0) or belongs to one. */
	bool Junky(const FString& M, int32& Kind, int32& Part) { static const TMap<FString, FIntPoint> L = { { TEXT("C_0077"), FIntPoint(0, 0) }, { TEXT("C_0082"), FIntPoint(1, 0) }, { TEXT("C_0083"), FIntPoint(1, 1) }, { TEXT("C_0084"), FIntPoint(1, 2) }, { TEXT("C_0085"), FIntPoint(1, 3) }, { TEXT("C_0080"), FIntPoint(1, 0) }, { TEXT("C_0078"), FIntPoint(1, 1) }, { TEXT("C_0081"), FIntPoint(1, 2) }, { TEXT("C_0079"), FIntPoint(1, 3) }, { TEXT("C_0089"), FIntPoint(2, 0) }, { TEXT("C_0091"), FIntPoint(3, 0) }, { TEXT("C_0086"), FIntPoint(4, 0) }, { TEXT("C_0087"), FIntPoint(4, 1) }, { TEXT("C_0088"), FIntPoint(4, 2) }, { TEXT("C_0090"), FIntPoint(5, 0) } }; const FIntPoint* P = L.Find(M); if (!P) return false; Kind = P->X; Part = P->Y; return true; }
	const FJunk* KindOfThing(const ADHThing* T) { for (const FJunk& K : Kinds) if (T && T->Id == K.Id) return &K; return nullptr; }
}
UDHFolk* UDHFolk::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHFolk>() : nullptr; }
ADHCity* UDHFolk::C() const { return ADHCity::Get(this); } ADHNick* UDHFolk::N() const { ADHCity* Q = C(); return Q ? Q->Nick() : nullptr; } ADHStory* UDHFolk::Y() const { return ADHStory::Get(this); } UDHState* UDHFolk::S() const { return UDHState::Get(this); }
void UDHFolk::Tell(const FString& T) { Y()->Tell(T); UE_LOG(LogTemp, Display, TEXT("FOLK %s"), *T); }
void UDHFolk::Shout(ADHPerson* P, const FString& T) { const int32 I = Who(P); Y()->Say(I >= 0 ? First(I).ToUpper() : FString(TEXT("STRANGER")), T); }
bool UDHFolk::Clear(const FVector& A, const FVector& B, const AActor* Not) const { FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHFolkSee), false, Not); return !GetWorld()->LineTraceSingleByObjectType(H, A, B, FCollisionObjectQueryParams(ECC_WorldStatic), Q); }
/** Whether it could be on the screen. */
bool UDHFolk::Seeing(const FVector& P) const { const APlayerController* PC = Cast<APlayerController>(N()->GetController()); if (!PC) return false; FVector E; FRotator R; PC->GetPlayerViewPoint(E, R); const FVector D = P + FVector(0, 0, 100.) - E; return (D.GetSafeNormal() | R.Vector()) > .55 && Clear(E, E + D, nullptr); }
int32 UDHFolk::Many() { return All().Num(); } FString UDHFolk::NameOf(int32 I) { return All()[I].Name; } FString UDHFolk::KindOf(int32 I) { return All()[I].Kind; } int32 UDHFolk::LookOf(int32 I) { return ADHPerson::LookOf(All()[I].Look); }
int32 UDHFolk::Who(const ADHPerson* P) { if (P) for (const FName& T : P->Tags) { const FString Q = T.ToString(); if (Q.StartsWith(TEXT("reg_"))) return FCString::Atoi(*Q.Mid(4)); } return -1; }
void UDHFolk::Tag(ADHPerson* P, int32 I) { P->Tags.Add(FName(*FString::Printf(TEXT("reg_%d"), I))); }
float UDHFolk::Hour() const { const float* H = S()->Times.Find(TEXT("hour")); return H ? *H : FromH + .8f; }
bool UDHFolk::Missing(int32 I) const { return S()->Guests.ContainsByPredicate([I](const FDHGuest& G) { return G.Name == All()[I].Name; }); }

void UDHFolk::Tick(float Dt)
{
	ADHTown* T = ADHTown::Get(this); if (!T || !T->Ready() || !C() || !N() || !S() || !Y() || Y()->Phase == ADHStory::Off || Dt <= 0.f) return; Dt = FMath::Min(Dt, .05f); Fly(Dt); Scan -= Dt; if (Scan <= 0.f) { Scan = .25f; Search(); }
	if (Y()->Night > 0) { if (bWatch) Leave(); if (Live.Num()) { TArray<int32> K; Live.GetKeys(K); for (int32 I : K) Forget(I); } return; }
	People(Dt); if (bWatch) { const ADHNick* Nk = N(); Since += Dt; if (Nk->Hp < WasHp - .5f || Nk->Car || C()->Caught > .05f || !Built()) Leave(); else { WasHp = Nk->Hp; if (const APlayerController* PC = Cast<APlayerController>(Nk->GetController())) { const float Z = PC->IsInputKeyDown(EKeys::S) - PC->IsInputKeyDown(EKeys::W) - PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY); Fov = FMath::Clamp(Fov * FMath::Exp(Z * Dt * 1.6f) * (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) ? .86f : PC->WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1.16f : 1.f), 4.2f, 24.f); } } }
	Look -= Dt; if (Look <= 0.f) { Look = .12f; if (bWatch) Name(); Follow(.12f); Danny(.12f); }
}

// ---- the timetable -----------------------------------------------------------------------------------------------------------
UDHFolk::FWhere UDHFolk::Where(int32 I, float H)
{
	const FReg& R = All()[I]; int32 Row = 0; for (int32 K = 0; K < R.Night.Num(); K++) if (H >= R.Night[K].H) Row = K; FWhere W; W.To = R.Night[Row].To; if (Row == 0) { W.Place = W.To; W.At = Stand(I, W.To); return W; }
	W.From = R.Night[Row - 1].To; const TArray<FVector>& P = Way(Stand(I, W.From), Stand(I, W.To), R.bDrive); double Gone = (H - R.Night[Row].H) * HourLong * (R.bDrive ? DriveV : WalkV) * 100.;
	for (int32 K = 1; K < P.Num(); K++) { const double Leg = FVector::Dist(P[K - 1], P[K]); if (Gone < Leg) { W.At = FMath::Lerp(P[K - 1], P[K], Gone / FMath::Max(Leg, 1.)); for (int32 J = K; J < P.Num(); J++) W.Left.Add(P[J]); return W; } Gone -= Leg; } W.Place = W.To; W.At = Stand(I, W.To); return W;
}
/** Along the pavements by the corners, or from crossing to crossing. */
const TArray<FVector>& UDHFolk::Way(const FVector& A, const FVector& Z, bool bCar)
{
	const FString Key = FString::Printf(TEXT("%.0f,%.0f>%.0f,%.0f|%d"), A.X, A.Y, Z.X, Z.Y, bCar); if (const TArray<FVector>* Q = Ways.Find(Key)) return *Q; TArray<FVector> Out; auto Av = [](double X) { return (66. + FMath::RoundToDouble((X * .01 - 66.) / 132.) * 132.) * 100.; }; auto Sr = [](double Y1) { return (40. + FMath::RoundToDouble((Y1 * .01 - 40.) / 80.) * 80.) * 100.; };
	if (bCar) { const FVector P(Av(A.X), Sr(A.Y), 0.), Q(Av(Z.X), Sr(Z.Y), 0.); Out.Add(FVector(A.X, P.Y, 0.)); if (P.Y != Q.Y) { Out.Add(P); Out.Add(FVector(Q.X, P.Y, 0.)); Out.Add(Q); } Out.Add(FVector(Z.X, Q.Y, 0.)); return Ways.Add(Key, Out); }
	auto Ends = [](const FVector& P, FIntVector* E) { const FIntPoint Q = ADHTown::CellOf(P); const double X = P.X * .01 - Q.X * 132., Y1 = P.Y * .01 - Q.Y * 80.; if (FMath::Abs(X) > 55. && FMath::Abs(Y1) < 30.) { const int32 K = X > 0. ? 1 : 0; E[0] = FIntVector(Q.X, Q.Y, K); E[1] = FIntVector(Q.X, Q.Y, K | 2); } else { const int32 K = Y1 > 0. ? 2 : 0; E[0] = FIntVector(Q.X, Q.Y, K); E[1] = FIntVector(Q.X, Q.Y, K | 1); } }; auto Pos = [](const FIntVector& K) { const FVector2D P = ADHPerson::Corner(K); return FVector(P.X, P.Y, .15) * 100.; };
	FIntVector F[2], G[2]; Ends(A, F); Ends(Z, G); if (F[0] == G[0] && F[1] == G[1]) return Ways.Add(Key, TArray<FVector>{ A, Z });
	TMap<FIntVector, double> Cost; TMap<FIntVector, FIntVector> Back; TArray<FIntVector> Open; TSet<FIntVector> Done; for (const FIntVector& K : F) { Cost.Add(K, FVector::Dist(Pos(K), A)); Open.Add(K); }
	while (Open.Num() && Done.Num() < 400) { int32 B = 0; for (int32 I = 1; I < Open.Num(); I++) if (Cost[Open[I]] < Cost[Open[B]]) B = I; const FIntVector K = Open[B]; Open.RemoveAtSwap(B); if (Done.Contains(K)) continue; Done.Add(K); if (K == G[0] || K == G[1]) { Out.Add(Z); FIntVector Q = K; Out.Add(Pos(Q)); while (const FIntVector* P = Back.Find(Q)) { Q = *P; Out.Add(Pos(Q)); } Out.Add(A); Algo::Reverse(Out); break; } TArray<FIntVector> L; C()->Links(K, L); for (const FIntVector& Q : L) { const double D = Cost[K] + FVector::Dist(Pos(K), Pos(Q)); if (const double* Had = Cost.Find(Q)) if (D >= *Had) continue; Cost.Add(Q, D); Back.Add(Q, K); Open.Add(Q); } }
	if (Out.Num() < 2) Out = { A, Z }; return Ways.Add(Key, Out);
}
TArray<int32> UDHFolk::At(const FString& P) { TArray<int32> L; if (Y() && Y()->Night <= 0) for (int32 I = 0; I < Many(); I++) if (!Missing(I) && !(Live.Contains(I) && Live[I].IsValid()) && Where(I, Hour()).Place == P) L.Add(I); return L; }

// ---- close by ----------------------------------------------------------------------------------------------------------------
void UDHFolk::People(float Dt)
{
	if (const UDHNet* Nt = UDHNet::Get(this)) if (Nt->bOn) return; float& H = S()->Times.FindOrAdd(TEXT("hour"), FromH + .8f); H += Dt / HourLong; if (H >= TillH) H = FromH; Watch(Dt); Beat -= Dt; if (Beat > 0.f) return; Beat = .5f; Asking();
	for (const FDHGuest& G : S()->Guests) for (int32 I = 0; I < Many(); I++) if (G.Name == All()[I].Name) { Mood.Add(I, G.Mood); S()->Prep.Add(FString::Printf(TEXT("reg_away_%d"), I), 1); }
	for (int32 I = 0; I < Many(); I++) if (S()->Prep.FindRef(FString::Printf(TEXT("reg_away_%d"), I)) && !Missing(I)) { S()->Prep.Remove(FString::Printf(TEXT("reg_away_%d"), I)); S()->Prep.Add(FString::Printf(TEXT("reg_grudge_%d"), I), Mood.FindRef(I) >= .6f ? 1 : -1); UE_LOG(LogTemp, Display, TEXT("FOLK %s is back, %s"), All()[I].Name, Mood.FindRef(I) >= .6f ? TEXT("quiet") : TEXT("with a grudge")); }
	TArray<int32> K; Live.GetKeys(K); for (int32 I : K) { ADHPerson* P = Live[I].Get(); if (!P) { Live.Remove(I); Trips.Remove(I); continue; } if (P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed || P->Mood == ADHPerson::Grabbed || P->bTied || P->Mood == ADHPerson::Fight || P->Mood == ADHPerson::Flee || P->Mood == ADHPerson::Walk) { P->bKeep = false; if (P->Mood == ADHPerson::Walk && FVector::Dist(P->GetActorLocation(), N()->Where()) > NearM * 125.) Forget(I); continue; } Mind(I, P); }
	const FVector Me = N()->Where(); if (Me.Z < -200.) return;
	for (int32 I = 0; I < Many(); I++)
	{
		if (Live.Contains(I) || Missing(I)) continue; const FWhere W = Where(I, Hour()); if (const FString* Q = In.Find(I)) { if (W.Place.IsEmpty() && *Q == W.To) continue; In.Remove(I); } const double Gap = FVector::Dist2D(Me, W.At) * .01; if (Gap > NearM || IsShop(W.Place) || W.Place == TEXT("home") || W.Place == TEXT("subway")) continue; if (Gap < 42. && Seeing(W.At)) continue; if (!ADHTown::Get(this)->Loaded(W.At)) continue; bool bSits = false; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (Who(*It) == I) { bSits = true; break; } if (bSits) continue;
		if (All()[I].bDrive && W.Place.IsEmpty()) { Wheel(I, W); continue; } ADHPerson* P = ADHPerson::Make(this, W.At, FMath::FRandRange(0.f, 360.f), LookOf(I)); Tag(P, I); Send(I, P, W); UE_LOG(LogTemp, Display, TEXT("FOLK %s, %s, to %s"), All()[I].Name, W.Place.IsEmpty() ? TEXT("on the way") : *W.Place, *W.To); break;
	}
}
void UDHFolk::Send(int32 I, ADHPerson* P, const FWhere& W) { P->bKeep = true; FTrip& T = Trips.Add(I); T.Way = W.Left; T.To = W.To; if (T.Way.Num()) P->GoTo(T.Way[0], WalkV); else P->Mood = ADHPerson::Wait; Live.Add(I, P); }
void UDHFolk::Forget(int32 I) { if (ADHPerson* P = Live.FindRef(I).Get()) if (P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed && P->Mood != ADHPerson::Grabbed && P->Mood != ADHPerson::Down) { ADHCar* V = P->Car; if (V && V->bPlayer) V = nullptr; if (V) { C()->Drivers.RemoveAll([V](const FDHDriver& D) { return D.Car == V; }); V->SetSitter(nullptr); } C()->People.Remove(P); P->Destroy(); if (V) V->Destroy(); } Live.Remove(I); Trips.Remove(I); Wary.Remove(I); }
/** Whether somebody who is close has arrived, is due somewhere else, or has been left behind. */
void UDHFolk::Mind(int32 I, ADHPerson* P)
{
	FTrip* T = Trips.Find(I); if (!T || P->Mood == ADHPerson::Fight) return; const double Gap = FVector::Dist(P->GetActorLocation(), N()->Where()) * .01; if (P->Mood == ADHPerson::Ride) { const FDHDriver* D = C()->Drivers.FindByPredicate([P](const FDHDriver& X) { return X.Car == P->Car; }); if (!P->Car || !D || P->Car->bPlayer) { P->bKeep = false; Live.Remove(I); Trips.Remove(I); return; } if (Gap > 210. || (D->bArrived && Gap > 40. && !Seeing(P->Car->GetActorLocation()))) Forget(I); return; }
	if (Gap > NearM + 25.) { Forget(I); return; } if (T->Way.Num() && P->There(120.f)) { T->Way.RemoveAt(0); if (T->Way.Num()) { P->GoTo(T->Way[0], WalkV); return; } P->Mood = ADHPerson::Wait; } if (T->Way.Num()) { if (P->Mood == ADHPerson::Wait) P->GoTo(T->Way[0], WalkV); return; }
	const bool bSee = Seeing(P->GetActorLocation()); T->Wait += .5f; if (T->To == TEXT("home") || T->To == TEXT("subway")) { if (!bSee || Gap > 35.) { In.Add(I, T->To); Forget(I); } return; } if (IsShop(T->To)) { if (!bSee || Gap > 30.) { In.Add(I, T->To); Forget(I); return; } if (T->Wait > 5.f && T->Wait < 5.6f) P->GoTo(Stand(I, T->To) - FVector(0, 380., 0.), WalkV); else if (T->Wait > 11.f) { In.Add(I, T->To); Forget(I); } return; }
	const FWhere W = Where(I, Hour()); if (W.To != T->To) Send(I, P, W);
}
void UDHFolk::Wheel(int32 I, const FWhere& W)
{
	FVector To = (W.Left[0] - W.At) * FVector(1, 1, 0); if (To.Size() < 1400.) return; for (const FDHDriver& D : C()->Drivers) if (D.Car.IsValid() && FVector::Dist2D(D.Car->GetActorLocation(), W.At) < 900.) return; for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (FVector::Dist2D(It->GetActorLocation(), W.At) < 700.) return; const FVector2D H = FMath::Abs(To.X) > FMath::Abs(To.Y) ? FVector2D(FMath::Sign(To.X), 0) : FVector2D(0, FMath::Sign(To.Y)); const FVector2D P = FVector2D(W.At) * .01 + FVector2D(-H.Y, H.X) * 2.; static const TCHAR* Kd[] = { TEXT("sedan"), TEXT("coupe"), TEXT("wagon"), TEXT("luxury") }; static const FLinearColor Cl[] = { FLinearColor(.07f, .004f, .004f), FLinearColor(.007f, .013f, .033f), FLinearColor(.1f, .09f, .06f), FLinearColor(.004f, .005f, .005f), FLinearColor(.017f, .033f, .02f) };
	ADHCar* V = C()->Spawn(Kd[I % 4], P, H, false, Cl[I % 5]); if (!V) return; V->bLocked = false; V->bLightsOn = true; ADHPerson* M = ADHPerson::Make(this, V->GetActorLocation(), 0.f, LookOf(I)); Tag(M, I); M->Sit(V); FDHDriver& D = C()->Drivers.AddDefaulted_GetRef(); D.Car = V; D.H = H; D.Cruise = DriveV; D.bKeep = true; for (const FVector& Q : W.Left) D.Route.Add(FVector2D(Q) * .01); FTrip& T = Trips.Add(I); T.To = W.To; Live.Add(I, M); UE_LOG(LogTemp, Display, TEXT("FOLK %s drives to %s"), All()[I].Name, *W.To);
}
/** Sat beside them, or stood in their light. */
void UDHFolk::Met(ADHPerson* P) { const int32 I = Who(P); if (I < 0 || Said.Contains(I)) return; Said.Add(I); float& K = S()->Times.FindOrAdd(FString::Printf(TEXT("reg_seen_%d"), I)); K = FMath::Max(K, 5.f); const int32 G = S()->Prep.FindRef(FString::Printf(TEXT("reg_grudge_%d"), I)); Shout(P, G < 0 ? Any({ TEXT("You! Stay away from me!"), TEXT("I remember the rope!"), TEXT("I'm not getting in anything with wheels!") }) : G > 0 ? Any({ TEXT("The eggs weren't bad."), TEXT("I didn't tell anybody. Yet.") }) : Any({ TEXT("Evening."), TEXT("Same rain, different night."), TEXT("You're the tow guy.") })); }
/** Behind somebody long enough, one learns where they go, and who is there. Too close, and they notice. */
void UDHFolk::Watch(float Dt)
{
	const ADHNick* Nk = N(); const bool bHigh = Nk->Where().Z > 700.; Kept -= Dt; TArray<int32> K; Live.GetKeys(K);
	for (int32 I : K)
	{
		ADHPerson* P = Live[I].Get(); if (!P || (P->Mood != ADHPerson::Go && P->Mood != ADHPerson::Ride && P->Mood != ADHPerson::Wait)) continue; const AActor* A = P->Car ? static_cast<const AActor*>(P->Car.Get()) : P; const double Gap = FVector::Dist(A->GetActorLocation(), Nk->Where()) * .01; if (P->Mood == ADHPerson::Wait) { if (Gap < 2.2 && !Nk->Car) Met(P); continue; }
		const bool bGlass = bWatch && (Seen == P || (P->Car && Seen == P->Car)); if (!bGlass && (Gap > (P->Car ? 60. : bHigh ? 40. : 28.) || !Seeing(A->GetActorLocation()))) continue; float& Sn = S()->Times.FindOrAdd(FString::Printf(TEXT("reg_seen_%d"), I)); const float Was = Sn; Sn += Dt; const FString Nm = All()[I].Name;
		if (FMath::Fmod(Sn, 12.f) < Dt) { const FWhere W = Where(I, Hour()); const FString Leg = FString::Printf(TEXT("reg_leg_%d_%s"), I, *W.To); if (W.Place.IsEmpty() && !S()->Prep.Contains(Leg)) { S()->Prep.Add(Leg, 1); Tell(FString::Printf(TEXT("%s is on the way to %s. It goes on the planning wall"), *Nm, *Called1(W.To))); S()->Keep(); } }
		if (Was < 8.f && Sn >= 8.f) Tell(FString::Printf(TEXT("%s. %s %s"), *Nm, P->Woman() ? TEXT("She") : TEXT("He"), All()[I].Does)); if (Was < 45.f && Sn >= 45.f) { Tell(FString::Printf(TEXT("You know enough about %s now"), *Nm)); S()->Keep(); } if (P->Car) continue; float& Wr = Wary.FindOrAdd(I);
		if (Gap < 6. && !bGlass && !Nk->Car && !bHigh) { Wr += Dt; const bool bG = S()->Prep.FindRef(FString::Printf(TEXT("reg_grudge_%d"), I)) < 0; if (bG ? Wr > 1.f : Wr > 11.f) { Wr = 0.f; Shout(P, bG ? Any({ TEXT("You! Stay away from me!"), TEXT("I remember the rope!"), TEXT("I'm not getting in anything with wheels!") }) : Any({ TEXT("Who's back there?"), TEXT("Are you following me?"), TEXT("I've got a whistle!") })); P->bKeep = false; P->Scare(Nk->Where(), 7.f); } } else Wr = FMath::Max(0.f, Wr - Dt * .5f);
	}
}
/** Friends of somebody who is gone, out where the player can hear them. */
void UDHFolk::Asking()
{
	AskCd -= .5f; if (AskCd > 0.f) return; for (const auto& Q : Live) { ADHPerson* P = Q.Value.Get(); if (!P || (P->Mood != ADHPerson::Go && P->Mood != ADHPerson::Wait) || FVector::Dist(P->GetActorLocation(), N()->Where()) > 1200.) continue; for (int32 F : All()[Q.Key].Friends) if (Missing(F)) { AskCd = 70.f; const FString Nm = First(F); Shout(P, FMath::RandRange(0, 2) == 0 ? FString::Printf(TEXT("You seen %s? The stool's been empty."), *Nm) : FMath::RandBool() ? FString::Printf(TEXT("%s didn't come in tonight. That's not like them."), *Nm) : FString::Printf(TEXT("Has anybody seen %s?"), *Nm)); S()->Trouble = FMath::Min(1.f, S()->Trouble + .02f); return; } }
}
int32 UDHFolk::Cards() const { int32 K = 0; for (int32 I = 0; I < Many(); I++) K += S()->Times.FindRef(FString::Printf(TEXT("reg_seen_%d"), I)) >= 8.f; return K; }
/** For the planning wall: what he has seen of each. */
void UDHFolk::Wall(TFunction<void()> Back)
{
	FDHSheet Q; Q.Title = TEXT("People you know"); Q.Foot = FString::Printf(TEXT("It is %s. Follow somebody to learn where they go"), *Clock(Hour())); 
	for (int32 I = 0; I < Many(); I++) { const float Sn = S()->Times.FindRef(FString::Printf(TEXT("reg_seen_%d"), I)); if (Sn < 8.f) continue; const FReg& R = All()[I]; TArray<FString> L; int32 Pl = 0; TSet<FString> Had; for (const FStop& X : R.Night) if (S()->Prep.Contains(FString::Printf(TEXT("reg_leg_%d_%s"), I, X.To))) { const FString To = X.To; L.Add(Clock(X.H) + TEXT(": ") + Called1(To) + (To == TEXT("alley") || To == TEXT("wall") || To == TEXT("corner") || To == TEXT("home") ? TEXT(", alone") : TEXT(""))); if (!Had.Contains(To)) { Had.Add(To); Pl++; } } if (Sn >= 45.f) { TArray<FString> Fr; for (int32 F : R.Friends) Fr.Add(All()[F].Name); L.Add(TEXT("Friends: ") + FString::Join(Fr, TEXT(", "))); } else L.Add(TEXT("To learn more, keep following them")); const bool bW = !FCString::Strncmp(R.Look, TEXT("woman"), 5); Q.Rows.Add({ R.Name, Missing(I) ? FString(TEXT("upstairs")) : FString::Printf(TEXT("%d place%s"), Pl, Pl == 1 ? TEXT("") : TEXT("s")), FString::Printf(TEXT("%s %s. "), bW ? TEXT("She") : TEXT("He"), R.Does) + FString::Join(L, TEXT(". ")), false, nullptr }); }
	if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("Nobody yet"), TEXT(""), TEXT(""), false, nullptr }); if (Back) { Q.Rows.Add({ TEXT("Back"), TEXT(""), TEXT(""), true, Back }); Q.Cancel = Back; } else Q.Cancel = [] {}; Y()->Ask(Q);
}

// ---- the lookout on the roof -------------------------------------------------------------------------------------------------
FVector UDHFolk::Eye() { return UDHGarage::At(36.40, .30, 8.10) + FVector(0, 0, 162.); }
bool UDHFolk::Built() const { return S() && S()->bOwn && S()->Level(TEXT("lookout")) > 0; }
bool UDHFolk::Posted() const { return Built() && S()->Prep.FindRef(TEXT("lookout_danny")) > 0; } bool UDHFolk::Asleep() const { return Posted() && Awake >= Awakes; }
void UDHFolk::Begin() { ADHNick* Nk = N(); bWatch = true; Since = 0.f; WasHp = Nk->Hp; const FRotator R = Nk->Looking().Rotation(); Yaw = R.Yaw; Pitch = FMath::Clamp(R.Pitch, -34.f, 17.f); Fov = 14.f; Nk->GetCharacterMovement()->StopMovementImmediately(); C()->Sound(TEXT("ui"), Nk->Where(), .3f, .8f); }
void UDHFolk::Leave() { if (!bWatch) return; bWatch = false; Seen = nullptr; SeenAs.Reset(); if (ADHNick* Nk = N()) { Nk->Face(Yaw, Pitch); C()->Sound(TEXT("ui"), Nk->Where(), .2f, .7f); } }
void UDHFolk::Name()
{
	const FVector From = Eye(), F = FRotator(Pitch, Yaw, 0.).Vector(); double Bst = 1e9; Seen = nullptr; SeenAs.Reset(); auto Try = [&](AActor* A, bool bMan) { const FVector At1 = A->GetActorLocation() + FVector(0, 0, bMan ? 0. : 20.), To = At1 - From; const double Gap = To.Size(); if (Gap > FarOff || Gap < 300. || A->IsHidden()) return; const double Off = FMath::Acos(FMath::Clamp(F | To.GetSafeNormal(), -1., 1.)), Room = FMath::DegreesToRadians(Fov) * .1 + FMath::Atan((bMan ? 50. : 200.) / Gap); if (Off > Room) return; const double Sc = Off / Room + (bMan ? 0. : .25); if (Sc < Bst && Clear(From, At1, A)) { Bst = Sc; Seen = A; SeenAt = At1; } };
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) Try(*It, false); for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (!It->Car && It->Mood != ADHPerson::Held && It->Mood != ADHPerson::Stowed) Try(*It, true); AActor* A = Seen.Get(); if (!A) return;
	if (const ADHCar* V = Cast<ADHCar>(A)) { if (V->bPolice) { SeenAs = TEXT("Police car"); SeenAs += FMath::Abs(V->Speed) < .6f ? TEXT(", parked") : C()->Wanted == 0 ? TEXT(", on patrol") : TEXT(", in a hurry"); return; } const FString Nm = V->Title.IsEmpty() ? ADHCar::NameOf(V->Kind) : V->Title; const int32 I = Who(V->Sitter); SeenAs = I >= 0 ? FString::Printf(TEXT("%s in a %s"), All()[I].Name, *Nm) : Nm + (V->Sitter ? TEXT("") : TEXT(", parked")); return; }
	const ADHPerson* P = Cast<ADHPerson>(A); const int32 I = Who(P); if (I >= 0) SeenAs = P->Mood == ADHPerson::Go ? FString::Printf(TEXT("%s, %s"), All()[I].Name, All()[I].Does) : FString(All()[I].Name); else if (P->Who == TEXT("danny")) SeenAs = TEXT("Danny"); else { SeenAs = P->bCop ? TEXT("Police officer") : P->Woman() ? TEXT("Woman") : TEXT("Man"); SeenAs += P->Mood == ADHPerson::Down ? TEXT(", lying down") : P->Mood == ADHPerson::Flee ? TEXT(", running") : TEXT(""); }
}
/** Whoever moves is lost once nobody has seen him for a while; a parked car stays where it is. */
void UDHFolk::Follow(float Dt)
{
	if (!Marks.Num()) return; FVector E = Eye(); if (!bWatch) if (const APlayerController* PC = Cast<APlayerController>(N()->GetController())) { FRotator R; PC->GetPlayerViewPoint(E, R); }
	for (int32 I = Marks.Num() - 1; I >= 0; I--) { FMark& M = Marks[I]; const AActor* A = M.A.Get(); if (A) { const FVector P = A->GetActorLocation() + FVector(0, 0, 40.); const ADHCar* V = Cast<ADHCar>(A); if ((V && !V->Sitter && !V->bDriven) || (FVector::Dist(E, P) < FarOff && Clear(E, P, A)) || (Posted() && !Asleep() && FVector::Dist(Eye(), P) < 12000. && Clear(Eye(), P, A))) { M.At = A->GetActorLocation(); M.Lost = 0.f; continue; } M.Lost += Dt; if (M.Lost < LoseAfter) continue; } Tell(TEXT("Lost sight of the mark: ") + M.Name); Marks.RemoveAt(I); }
}
/** Sends Danny up to keep watch, or calls him down. */
void UDHFolk::Post(bool bOn) { const bool bWoke = bOn && Asleep(); S()->Prep.Add(TEXT("lookout_danny"), bOn ? 1 : 0); Awake = 0.f; Going = 0.f; if (bOn && !bWoke) bThere = false; S()->Keep(); if (bWoke) Y()->Say(TEXT("DANNY"), Any({ TEXT("I wasn't asleep. I was listening to my eyelids."), TEXT("What? Who? I saw everything."), TEXT("Five minutes. Or two hours. I had a dream I was tall.") })); }
void UDHFolk::Danny(float Dt)
{
	UDHGarage* G = UDHGarage::Get(this); ADHPerson* D = G ? G->Danny.Get() : nullptr; const FVector Up = UDHGarage::At(35.3, 2.2, 8.10) + FVector(0, 0, 92.); if (!Posted()) { if (bThere && IsValid(D) && D->GetActorLocation().Z > 700.) { D->SetActorLocation(FVector(2600., -230., 97.), false, nullptr, ETeleportType::TeleportPhysics); D->bSitting = false; D->Mood = ADHPerson::Wait; } bThere = false; return; } if (!IsValid(D) || D->Mood == ADHPerson::Down || D->Mood == ADHPerson::Fight) { bThere = false; return; }
	if (!bThere) { Going += Dt; if (Going > 1.5f && (!Seeing(D->GetActorLocation()) || Going > 14.f)) { D->SetActorLocation(Up, false, nullptr, ETeleportType::TeleportPhysics); D->SetActorRotation(FRotator(0., -90., 0.)); D->Mood = ADHPerson::Wait; bThere = true; } return; } if (Awake >= Awakes) return; Awake += Dt; if (Awake >= Awakes) { Tell(TEXT("It's quiet up at the lookout. Too quiet for Danny")); return; }
	const float T = GetWorld()->GetTimeSeconds(); for (const FDHDriver& Q : C()->Drivers) { ADHCar* V = Q.Car.Get(); if (!Q.bUnit || !V) continue; const FVector P = V->GetActorLocation() + FVector(0, 0, 40.); const float* Was = Called.Find(V); if (FVector::Dist(Eye(), P) > 11500. || (Was && T - *Was < 45.f) || !Clear(Eye(), P, V)) continue; Called.Add(V, T); const FVector Sd = P - UDHGarage::At(20., 9., 0.);
		if (FVector::Dist(N()->Where(), D->GetActorLocation()) < 2600.) Y()->Say(TEXT("DANNY"), Any({ TEXT("Police car! On the street! It's got the hat on and everything!"), TEXT("Boss! Blue and white, going slow, looking at us!"), TEXT("Cops! One car! He's eating something!"), TEXT("Patrol! Everybody look poor!") })); Tell(FString::Printf(TEXT("Danny sees a police car to the %s, %d m away"), FMath::Abs(Sd.X) > FMath::Abs(Sd.Y) ? Sd.X > 0. ? TEXT("east") : TEXT("west") : Sd.Y > 0. ? TEXT("south") : TEXT("north"), int32(FMath::RoundToInt(Sd.Size() * .01)))); if (Marks.Num() < MostMarks && !Marked(V)) Marks.Add({ V, TEXT("Police car"), true, V->GetActorLocation(), 0.f }); break; }
}

// ---- rubbish -----------------------------------------------------------------------------------------------------------------
/** The loose things of the street round Nick, out of the baked pieces; what he has taken is kept away when a piece is laid again. */
void UDHFolk::Search()
{
	const FVector Me = N()->Where(); Bits.Reset(); Taken.RemoveAll([&](const FVector& P) { return FVector::Dist2D(P, Me) > 40000.; }); Loose.RemoveAll([](const TWeakObjectPtr<ADHThing>& T) { return !T.IsValid(); }); if (N()->Car && !Taken.Num()) return; TArray<ADHPiece*> L; ADHTown::Get(this)->Around(Me, L);
	for (ADHPiece* P : L) for (UStaticMeshComponent* M : P->Meshes)
	{
		if (!IsValid(M) || !M->GetStaticMesh()) continue; int32 Kd = 0, Pt = 0; if (!Junky(M->GetStaticMesh()->GetName(), Kd, Pt)) continue; auto Add = [&](int32 I, const FTransform& X) { const FVector A = X.GetLocation(); if (A.Z < -5000. || X.GetScale3D().X * X.GetScale3D().X < .0001) return; if (Taken.ContainsByPredicate([&](const FVector& Q) { return Q.Equals(A, 2.); })) { FBit B; B.M = M; B.Index = I; B.X = X; Hide(B); return; } if (FVector::Dist2D(A, Me) < 400. && FMath::Abs(A.Z - Me.Z) < 300.) { FBit& B = Bits.AddDefaulted_GetRef(); B.M = M; B.Index = I; B.Kind = Kd; B.Part = Pt; B.X = X; } };
		if (UInstancedStaticMeshComponent* K = Cast<UInstancedStaticMeshComponent>(M)) { for (int32 I = 0; I < K->GetInstanceCount(); I++) { FTransform X; K->GetInstanceTransform(I, X, true); Add(I, X); } } else if (M->IsVisible()) Add(-1, M->GetComponentTransform());
	}
}
void UDHFolk::Hide(const FBit& B) { UStaticMeshComponent* M = B.M.Get(); if (!M) return; if (UInstancedStaticMeshComponent* K = Cast<UInstancedStaticMeshComponent>(M)) { FTransform X = B.X; X.SetScale3D(FVector(.0001)); X.SetLocation(FVector(B.X.GetLocation().X, B.X.GetLocation().Y, -9000.)); K->UpdateInstanceTransform(B.Index, X, true, true, true); } else M->SetVisibility(false); }
int32 UDHFolk::Find(const FVector& Me) const
{
	const ADHNick* Nk = N(); const FVector F = Nk->GetActorForwardVector(); int32 Bst = -1; double Sc = .55; for (int32 I = 0; I < Bits.Num(); I++) { const FBit& B = Bits[I]; if (B.Part || !B.M.IsValid()) continue; const FVector D = (B.X.GetLocation() - Me) * FVector(1, 1, 0); if (D.Size() > 170. || FMath::Abs(B.X.GetLocation().Z - Me.Z + 50.) > 140.) continue; const double Q = D.Size() < 25. ? .95 : (D.GetSafeNormal() | F) - D.Size() * .0006; if (Q > Sc) { Sc = Q; Bst = I; } } return Bst;
}
ADHThing* UDHFolk::Lift(const FVector& Me, FString* What, bool bOnly)
{
	const int32 I = Find(Me); if (I < 0) return nullptr; const FBit Main = Bits[I]; const FJunk& K = Kinds[Main.Kind]; if (What) *What = K.Name; if (bOnly) return nullptr; const FVector At1 = Main.X.GetLocation(); const double Sc = FMath::Abs(Main.X.GetScale3D().X); TArray<FBit> Mine = { Main };
	for (int32 P = 1; P < 4; P++) { int32 Bst = -1; double Bd = P == 3 ? 95. : 60.; for (int32 J = 0; J < Bits.Num(); J++) { const FBit& B = Bits[J]; if (B.Kind != Main.Kind || B.Part != P || !B.M.IsValid()) continue; const double D = FVector::Dist(B.X.GetLocation(), At1); if (D < Bd) { Bd = D; Bst = J; } } if (Bst >= 0) Mine.Add(Bits[Bst]); }
	const FVector Sz = K.Size * Sc; const FVector Mid = At1 + FVector(0, 0, Main.Kind == 5 ? 0. : Sz.Z * .5); ADHThing* T = ADHThing::Make(this, K.Id, K.Name, Mid); T->Mesh->SetSimulatePhysics(false); T->Mesh->EmptyOverrideMaterials(); T->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Main.Kind == 1 || Main.Kind == 5 ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder") : TEXT("/Engine/BasicShapes/Cube.Cube"))); const FQuat Up = FRotator(0., Main.X.Rotator().Yaw, 0.).Quaternion(); T->SetActorTransform(FTransform(Up, Mid, Sz * .0094)); T->Mesh->SetVisibility(false);
	for (const FBit& B : Mine) { UStaticMeshComponent* V = NewObject<UStaticMeshComponent>(T); V->SetStaticMesh(B.M->GetStaticMesh()); for (int32 J = 0; J < B.M->GetNumMaterials(); J++) V->SetMaterial(J, B.M->GetMaterial(J)); V->SetCollisionEnabled(ECollisionEnabled::NoCollision); V->SetMobility(EComponentMobility::Movable); V->RegisterComponent(); ADHTown::Along(V); FTransform X = B.X; if (B.Part == 3) { X = FTransform(Main.X.GetRotation(), At1 + FVector(0, 0, 88. * Sc), Main.X.GetScale3D()); } V->SetWorldTransform(X); V->AttachToComponent(T->Mesh, FAttachmentTransformRules::KeepWorldTransform); Hide(B); Taken.Add(B.X.GetLocation()); }
	T->Mesh->SetSimulatePhysics(true); T->Mesh->SetMassOverrideInKg(NAME_None, K.Mass); T->Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); Loose.Add(T); while (Loose.Num() > 40) { ADHThing* Old = Loose[0].Get(); if (Old && (Old == N()->Thing || Old->LiesIn)) { Loose.Swap(0, Loose.Num() - 1); if (Loose[0] == Loose.Last()) break; Old = Loose[0].Get(); if (Old && (Old == N()->Thing || Old->LiesIn)) break; } if (Old) Old->Destroy(); Loose.RemoveAt(0); } Scan = 0.f; return T;
}
bool UDHFolk::Is(const ADHThing* T) { return KindOfThing(T) != nullptr; }
void UDHFolk::Threw(ADHThing* T) { if (KindOfThing(T)) { FThrown Q; Q.T = T; Q.For = 2.5f; Flying.Add(Q); } }
/** In the air it hurts whoever it meets, and dents what it hits. */
void UDHFolk::Fly(float Dt)
{
	for (int32 I = Flying.Num() - 1; I >= 0; I--)
	{
		FThrown& Q = Flying[I]; ADHThing* T = Q.T.Get(); const FJunk* K = KindOfThing(T); Q.For -= Dt; if (!K || Q.For <= 0.f || T->bHeld || T->LiesIn) { Flying.RemoveAt(I); continue; } const FVector V = T->Mesh->GetPhysicsLinearVelocity() * .01, P = T->GetActorLocation(); const double Vs = V.Size(); bool bOver = false;
		if (Vs > 3.5) for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { if (It->Mood == ADHPerson::Down || It->Mood == ADHPerson::Ride || It->Mood == ADHPerson::Held || It->Mood == ADHPerson::Stowed) continue; const FVector D = It->GetActorLocation() - P; if (D.Size2D() > 38. + K->Size.X * .4 || FMath::Abs(D.Z) > 100.) continue; const FVector W = V.GetSafeNormal2D(); const bool bLaw = It->bCop, bFoe = It->bFoe; It->Hurt(V.Z < -9. ? 300.f : K->Hurt * FMath::Clamp(float(Vs) / 11.f, .5f, 1.2f), W); It->Take(TEXT("shove"), W, K->Hurt > 20.f); C()->Sound(*FString::Printf(TEXT("punch_%d"), FMath::RandRange(0, 9)), P, .7f, .8f); if (bLaw) C()->Crime(1.f, P, TEXT("You hit an officer")); else if (!bFoe) C()->Crime(.35f, P, TEXT("They saw that")); T->Mesh->SetPhysicsLinearVelocity(V * -15.); bOver = true; break; }
		if (!bOver && !Q.V.IsZero() && (V - Q.V).Size() > 3.) { C()->Sound(K->Snd, P, FMath::Pow(10.f, K->Db / 20.f), K->Pitch * FMath::FRandRange(.95f, 1.05f)); FHitResult H; FCollisionQueryParams Pr(SCENE_QUERY_STAT(DHJunk), false, T); TArray<FOverlapResult> L; GetWorld()->OverlapMultiByObjectType(L, P, FQuat::Identity, FCollisionObjectQueryParams(ECC_PhysicsBody), FCollisionShape::MakeSphere(70.f), Pr); for (const FOverlapResult& O : L) if (ADHCar* Cr = Cast<ADHCar>(O.GetActor())) { if (K->Hurt > 12.f) N()->Batter(Cr, P, Q.V.GetSafeNormal(), K->Hurt > 18.f, false); break; } bOver = (V - Q.V).Size() > 6. || Vs < 3.; }
		Q.V = V; if (bOver) Flying.RemoveAt(I);
	}
}

// ---- what the keys say -------------------------------------------------------------------------------------------------------
bool UDHFolk::Offers(ADHNick* Nk, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	if (!Y() || !S() || !ADHTown::Get(this)) return false;
	if (bWatch) { E.Reset(); F.Reset(); E.Add({ TEXT("Stop looking"), 0.f, 0., [this] { Leave(); } }); if (AActor* A = Seen.Get()) { const TWeakObjectPtr<AActor> W = A; F.Add({ Marked(A) ? TEXT("Take the mark off") : TEXT("Mark it on the map"), 0.f, 0., [this, W] { AActor* X = W.Get(); if (!X) return; if (Marks.RemoveAll([X](const FMark& M) { return M.A == X; })) { C()->Sound(TEXT("ui"), N()->Where(), .3f, .8f); return; } if (Marks.Num() >= MostMarks) { Tell(FString::Printf(TEXT("The map has room for %d marks"), MostMarks)); return; } FString Nm = SeenAs; int32 Cm = 0; if (Nm.FindChar(',', Cm)) Nm.LeftInline(Cm); const ADHCar* V = Cast<ADHCar>(X); const ADHPerson* P = Cast<ADHPerson>(X); Marks.Add({ X, Nm, (V && V->bPolice) || (P && P->bCop), X->GetActorLocation(), 0.f }); C()->Sound(TEXT("ui"), N()->Where(), .3f, 1.3f); } }); } return true; }
	if (Nk->Car) return false; const FVector Me = Nk->GetActorLocation(); const bool bRoam = Y()->Night <= 0 && Y()->Phase == ADHStory::Play;
	if (bRoam && Built() && !Nk->Carrying() && FVector::Dist(Me - FVector(0, 0, 91.), FDHOffer::To(UDHGarage::At(36.35, .80, 8.10))) < 160.) E.Add({ TEXT("Look through the binoculars"), 0.f, -1., [this] { Begin(); } });
	if (bRoam && bThere && Asleep()) if (UDHGarage* G = UDHGarage::Get(this)) if (IsValid(G->Danny) && FVector::Dist(FDHOffer::To(G->Danny->GetActorLocation()), Me) < 180.) E.Add({ TEXT("Wake Danny"), 0.f, -1., [this] { Post(true); } });
	if (bRoam && Nk->Thing && FVector::Dist2D(Me, FDHOffer::Flat(FVector(-900., 2550., 0.))) < 260. && FMath::Abs(Me.Z) < 400.) { ADHThing* T = Nk->Thing; if (T->Worth > 0) E.Add({ FString::Printf(TEXT("Sell the %s. $%d"), *T->Title, T->Worth), 0.f, -1., [this, Nk] { if (ADHThing* X = Nk->Thing) { Nk->Thing = nullptr; S()->Earn(X->Worth); C()->Sound(TEXT("under_chime"), Nk->Where(), .35f, 1.2f); X->Destroy(); } } }); else E.Add({ FString::Printf(TEXT("He's looking at the %s, and then at you"), *T->Title), 0.f, -1., [] {} }); }
	FString What; if (!Nk->Carrying() && Me.Z > -200.) { Lift(Me, &What, true); if (!What.IsEmpty()) E.Add({ TEXT("Pick up the ") + What, 0.f, 6., [this, Nk] { if (ADHThing* T = Lift(Nk->GetActorLocation())) { T->Hold(Nk->GetRootComponent()); Nk->Thing = T; C()->Sound(TEXT("whoosh"), Nk->Where(), .15f, .8f); } } }); } return false;
}
