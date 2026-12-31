#include "DHKeep.h"
#include "DHFolk.h"
#include "DHPaper.h"
#include "DHDog.h"
#include "DHBadge.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHGarage.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHStory.h"
#include "DHTown.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DHDanny.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static FVector H(double U, double V, double Z = 4.56) { return UDHGarage::At(U, V, Z); }
static FVector2D UvOf(const FVector& P) { return FVector2D(42.2 - P.X * .01, P.Y * .01 + 4.); }
static const FVector Pickup(2360., -950., 5.), DoorOut(2730., -560., 5.);
static constexpr float PATROL = .45f, WARNING = .70f; static constexpr int32 CAB = 40;
static const TCHAR* Danny = TEXT("Danny");

ADHKeep::ADHKeep() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
ADHKeep* ADHKeep::Get(const UObject* On) { static TWeakObjectPtr<ADHKeep> Last; UWorld* W = On ? On->GetWorld() : nullptr; if (!W) return nullptr; if (Last.IsValid() && Last->GetWorld() == W) return Last.Get(); for (TActorIterator<ADHKeep> It(W); It; ++It) { Last = *It; return *It; } return nullptr; }
UDHState* ADHKeep::St() const { return UDHState::Get(this); } ADHStory* ADHKeep::Y() const { return ADHStory::Get(this); } ADHCity* ADHKeep::C() const { return ADHCity::Get(this); } ADHNick* ADHKeep::N() const { return C()->Nick(); }
TSharedPtr<FJsonObject> ADHKeep::Folks() { static TSharedPtr<FJsonObject> B; if (!B) { FString T; FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Data/folks.json"))); FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), B); if (!B) { UE_LOG(LogTemp, Error, TEXT("No folks.json")); B = MakeShared<FJsonObject>(); } } return B; }
TSharedPtr<FJsonObject> ADHKeep::KindOf(const FString& K) { const auto All = Folks()->GetObjectField(TEXT("kinds")); return All->HasField(K) ? All->GetObjectField(K) : All->GetObjectField(TEXT("clerk")); }
static FString Any(const TArray<TSharedPtr<FJsonValue>>& L) { return L.Num() ? L[FMath::RandRange(0, L.Num() - 1)]->AsString() : FString(); }
FString ADHKeep::Line(const FDHGuest& G, const TCHAR* What) { const auto K = KindOf(G.Kind); if (K->HasField(What)) return Any(K->GetArrayField(What)); const auto A = Folks()->GetObjectField(TEXT("all")); return A->HasField(What) ? Any(A->GetArrayField(What)) : FString(); }
FString ADHKeep::First(const FDHGuest& G) { FString A, B; return G.Name.Split(TEXT(" "), &A, &B) ? A : G.Name; }
FString ADHKeep::MoodOf(const FDHGuest& G) { return G.Fed < .3f ? TEXT("Hungry and loud") : G.Mood < .2f ? TEXT("Scared stiff") : G.Mood < .45f ? TEXT("Nervous") : G.Mood < .7f ? TEXT("Bored") : TEXT("Almost comfortable"); }
FBox2D ADHKeep::Rect(int32 I) { return I < 5 ? FBox2D(FVector2D(8.2 + I * 3.9, 20.5), FVector2D(12. + I * 3.9, 25.7)) : FBox2D(FVector2D(2.3 + (I - 5) * 2.95, 13.5), FVector2D(5.15 + (I - 5) * 2.95, 17.4)); }
FVector ADHKeep::Mid(int32 I) { if (I >= Chair) return H(4.2, 23.2); const FVector2D M = Rect(I).GetCenter(); return H(M.X, M.Y); }
FVector ADHKeep::DoorOf(int32 I) { const FBox2D R = Rect(I); return H(R.GetCenter().X, I < 5 ? R.Min.Y : R.Max.Y); }
FVector ADHKeep::Lever() { return H(5.35, 9.875) + FVector(0, 0, 140.); }
bool ADHKeep::InHouse(const FVector& P) { const FVector2D Q = UvOf(P); return Q.X > -12. && Q.X < 28. && Q.Y > 0. && Q.Y < 26. && P.Z < 800. && P.Z > -100.; }
bool ADHKeep::High(const FVector& P) { return InHouse(P) && P.Z > 370.; }
FDHGuest* ADHKeep::Guest(int32 Id) const { if (Id == -1) return const_cast<FDHGuest*>(&TaleGuest); UDHState* S = St(); return S ? S->Guests.FindByPredicate([Id](const FDHGuest& G) { return G.Id == Id; }) : nullptr; }
FDHGuest* ADHKeep::In(int32 R) const { return St()->Guests.FindByPredicate([R](const FDHGuest& G) { return G.Room == R; }); }
ADHPerson* ADHKeep::Body(int32 Id) const { if (Id == -1) return TaleWho.Get(); const TObjectPtr<ADHPerson>* P = There.Find(Id); return P && IsValid(*P) ? P->Get() : nullptr; }
int32 ADHKeep::Free() const { for (int32 I = 0; I < Chair; I++) if (!In(I)) return I; return -1; }
int32 ADHKeep::Count() const { return St()->Guests.Num(); }
float ADHKeep::Quiet() const { return FMath::Pow(.62f, float(St()->Level(TEXT("walls")))); }
void ADHKeep::Say(const FDHGuest& G, const FString& T) { if (!T.IsEmpty()) Y()->Say(First(G).ToUpper(), T); }
void ADHKeep::After(float T, TFunction<void()> Do) { Later.Emplace(T, Do); }
FString ADHKeep::Where(const FVector& P) const { const int32 X = FMath::RoundToInt((P.X * .01 - 20.) / 132.), V = FMath::RoundToInt((P.Y * .01 + 10.) / 80.); FString A = V ? FString::Printf(TEXT("%d block%s %s"), FMath::Abs(V), FMath::Abs(V) == 1 ? TEXT("") : TEXT("s"), V < 0 ? TEXT("north") : TEXT("south")) : FString(); if (X) A += FString::Printf(TEXT("%s%d block%s %s"), V ? TEXT(" and ") : TEXT(""), FMath::Abs(X), FMath::Abs(X) == 1 ? TEXT("") : TEXT("s"), X < 0 ? TEXT("west") : TEXT("east")); return A.IsEmpty() ? FString(TEXT("the corner next door")) : TEXT("the corner ") + A; }
void ADHKeep::Point(const FVector& P) { ADHStory* Q = Y(); if (Q->Night > 0 || !Q->JobName.IsEmpty()) { bPointed = false; return; } if (P.IsZero()) { if (bPointed) Q->bMarker = false; bPointed = false; return; } Q->bMarker = bPointed = true; Q->Marker = P + FVector(0, 0, 150.); }

/** Everything there is to know about somebody, made up the first time it matters. */
FDHGuest ADHKeep::File(ADHPerson* P, const FString& Want) const
{
	const int32 Rn = UDHFolk::Who(P); FString K = Rn >= 0 ? UDHFolk::KindOf(Rn) : Want; const auto All = Folks()->GetObjectField(TEXT("kinds")); if (K.IsEmpty() && P->bCop) K = TEXT("officer"); if (K.IsEmpty()) { TArray<FString> L; for (const auto& X : All->Values) { const auto D = X.Value->AsObject(); if ((D->HasField(TEXT("cop")) && FMath::FRand() < .55f) || (D->HasField(TEXT("costa")) && FMath::RandBool())) continue; for (const auto& V : D->GetArrayField(TEXT("looks"))) if (int32(V->AsNumber()) == P->Skin) { L.Add(FString(X.Key)); break; } } K = L.Num() ? L[FMath::RandRange(0, L.Num() - 1)] : P->Woman() ? FString(TEXT("nurse")) : FString(TEXT("mover")); }
	const auto D = KindOf(K); auto Rng = [&](const TCHAR* F) { const auto& A = D->GetArrayField(F); return FMath::FRandRange(float(A[0]->AsNumber()), float(A[1]->AsNumber())); }; FDHGuest G; G.Id = St()->Number++; G.Kind = K; G.Look = P->bCop ? -1 : P->Skin; G.bWoman = P->Woman(); G.Nerve = Rng(TEXT("nerve")); G.Money = FMath::RoundToInt(Rng(TEXT("money")) / 5.f) * 5; G.Secret = Any(D->GetArrayField(TEXT("secrets"))); G.bLiar = FMath::FRand() < (K == TEXT("priest") ? 0.f : K == TEXT("gambler") ? .75f : .28f);
	const auto& Nm = Folks()->GetArrayField(G.bWoman ? TEXT("women") : TEXT("men")); for (int32 I = 0; I < 30; I++) { G.Name = Any(Nm); if (!St()->Guests.ContainsByPredicate([&](const FDHGuest& X) { return X.Name == G.Name; })) break; } if (Rn >= 0) { G.Name = UDHFolk::NameOf(Rn); const auto& Mn = D->GetArrayField(TEXT("money")); const int32 Lo = int32(Mn[0]->AsNumber()), Hi = int32(Mn[1]->AsNumber()); G.Money = Lo + (Rn * 37) % FMath::Max(1, Hi - Lo); } return G;
}
static FString Tag(int32 Id) { return FString::Printf(TEXT("guest%d"), Id); }
static int32 IdOf(const ADHPerson* P) { for (const FName& T : P->Tags) { const FString S = T.ToString(); if (S.StartsWith(TEXT("guest"))) return FCString::Atoi(*S.Mid(5)); } return 0; }

/** From here on the room decides what they do. */
void ADHKeep::Settle(ADHPerson* P, const FDHGuest& G)
{
	if (P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed) P->WakeUp(Mid(FMath::Max(0, G.Room))); P->Tags.Reset(); if (G.Id > 0) P->Tags.Add(*Tag(G.Id)); P->bKeep = true; P->bFoe = P->bArmed = false; P->bCop = false; P->Foe = nullptr; P->Mood = ADHPerson::Wait; P->bSitting = G.Room >= Chair; P->bTied = P->bSitting; P->SetActorLocationAndRotation(Mid(FMath::Max(0, G.Room)) + FVector(0, 0, P->bSitting ? 78. : 95.), FRotator(0., P->bSitting ? -90. : FMath::FRandRange(0., 360.), 0.), false, nullptr, ETeleportType::TeleportPhysics);
	if (P->bSitting) { P->GetCharacterMovement()->DisableMovement(); P->SetActorEnableCollision(false); } else { P->SetActorEnableCollision(true); P->GetCharacterMovement()->SetMovementMode(MOVE_Falling); } if (G.Id > 0) { There.Add(G.Id, P); Lives.FindOrAdd(G.Id) = FLife(); }
}
bool ADHKeep::Put(ADHPerson* P, int32 Room, bool bHush)
{
	if (!IsValid(P) || P->bDeadNow || In(Room)) return false; ADHNick* Nk = N(); if (Nk->Body == P) Nk->Body = nullptr; const int32 Id = IdOf(P); FDHGuest* G = Id ? Guest(Id) : nullptr; const bool bNew = !G; if (!G) G = &St()->Guests.Add_GetRef(File(P)); G->Room = Room; const FDHGuest Copy = *G; Settle(P, Copy); if (!bHush) { C()->Sound(*FString::Printf(TEXT("bodyfall_%d"), FMath::RandRange(0, 2)), P->GetActorLocation(), .5f); if (bNew) Say(Copy, Line(Copy, TEXT("arrive"))); if (ADHDoor* Dr = [&]() -> ADHDoor* { for (ADHDoor* D : ADHTown::Get(this)->Doors) if (D && D->Title == FString::Printf(TEXT("cell%d"), Room)) return D; return nullptr; }()) Dr->Want = 0.f; } St()->Keep(); UE_LOG(LogTemp, Display, TEXT("KEEP %s, %s, in %d"), *Copy.Name, *Copy.Kind, Room); return true;
}
/** Out of the room or off the chair, over the shoulder. */
void ADHKeep::Fetch(int32 Id) { FDHGuest* G = Guest(Id); ADHPerson* P = Body(Id); ADHNick* Nk = N(); if (!G || !P || Nk->Carrying()) return; G->Room = -1; P->bSitting = false; P->Mood = ADHPerson::Wait; P->SetActorEnableCollision(true); P->Pick(Nk->GetRootComponent()); Nk->Body = P; Lives.Remove(Id); St()->Keep(); }
ADHPerson* ADHKeep::Test(int32 L) { const int32 R = Free(); if (R < 0) return nullptr; ADHPerson* P = ADHPerson::Make(this, Mid(R), 0.f, L); P->KnockDown(FVector(0), false); Put(P, R); return P; }

// ------------------------------------------------------------------ living there
void ADHKeep::Live(float Dt)
{
	UDHState* S = St(); const bool bFree = Y()->Night <= 0; const bool bNear = bFree && FVector::Dist2D(N()->Where(), H(10., 14.)) < 6500.;
	for (auto It = There.CreateIterator(); It; ++It) { if (!IsValid(It->Value)) { It.RemoveCurrent(); continue; } FDHGuest* G = Guest(It->Key); if (!G || (!bNear && G->Room >= 0 && G->Room != ADHBus::Room)) { if (!G || G->Room >= 0) It->Value->Destroy(); Lives.Remove(It->Key); It.RemoveCurrent(); } } if (!bFree) return;
	for (FDHGuest& G : S->Guests)
	{
		G.Fed = FMath::Max(0.f, G.Fed - Dt / 1500.f); if (!bNear || G.Room == ADHBus::Room) continue; ADHPerson* P = Body(G.Id); if (!P) { if (G.Room < 0) G.Room = FMath::Max(0, Free()); P = ADHPerson::Make(this, Mid(G.Room), 0.f, FMath::Max(0, G.Look), G.Look < 0); Settle(P, G); continue; }
		if (G.Room < 0 || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed) continue; if (P->Mood == ADHPerson::Down) { if (P->DownFor > 6.f && !P->bDeadNow) Settle(P, G); continue; } if (G.Room >= Chair) continue; const FBox2D R = Rect(G.Room); const FVector2D Q = UvOf(P->GetActorLocation());
		if (Q.X < R.Min.X - .4 || Q.X > R.Max.X + .4 || Q.Y < R.Min.Y - .4 || Q.Y > R.Max.Y + .4 || P->GetActorLocation().Z < 420.) { P->SetActorLocation(Mid(G.Room) + FVector(0, 0, 95.), false, nullptr, ETeleportType::TeleportPhysics); P->Mood = ADHPerson::Wait; } if (P->Mood == ADHPerson::Flee || P->Mood == ADHPerson::Walk || P->Mood == ADHPerson::Fight) P->Mood = ADHPerson::Wait;
		auto Spot = [&] { return H(FMath::FRandRange(R.Min.X + .7, R.Max.X - .7), G.Room < 5 ? FMath::FRandRange(R.Min.Y + .7, R.Max.Y - 2.) : FMath::FRandRange(R.Min.Y + 1.9, R.Max.Y - .7)); }; FLife& L = Lives.FindOrAdd(G.Id); L.T -= Dt; L.Late += Dt;
		if (L.T <= 0.f)
		{
			static const TCHAR* Usual[] = { TEXT("pace"), TEXT("pace"), TEXT("sit"), TEXT("stand"), TEXT("stand"), TEXT("knock") }; static const TCHAR* Hungry[] = { TEXT("pace"), TEXT("knock"), TEXT("knock"), TEXT("stand") }; L.Do = G.Fed < .3f ? Hungry[FMath::RandRange(0, 3)] : Usual[FMath::RandRange(0, 5)]; L.T = FMath::FRandRange(9.f, 20.f); L.Late = 0.f; P->bSitting = false; P->Mood = ADHPerson::Wait;
			if (L.Do == TEXT("knock")) { L.T = FMath::FRandRange(4.f, 7.f); const FVector D = DoorOf(G.Room); P->GoTo(D + FVector(0, G.Room < 5 ? 75. : -75., 0), 1.3f); for (int32 I = 0; I < 3; I++) After(1.6f + I * .24f, [this, D, I] { C()->Sound(*FString::Printf(TEXT("block_%d"), I), D + FVector(0, 0, 130.), .5f, .7f); }); }
			if (NoiseCd <= 0.f && (L.Do == TEXT("knock") || (L.Do == TEXT("stand") && FMath::RandBool())) && !Talking() && !RaidT && Y()->JobName.IsEmpty() && FVector::Dist(P->GetActorLocation(), N()->Where()) < 1300. && High(N()->Where())) { NoiseCd = FMath::FRandRange(9.f, 16.f); Say(G, Line(G, G.Fed < .3f ? TEXT("hungry") : L.Do == TEXT("knock") || FMath::RandBool() ? TEXT("knock") : TEXT("wall"))); }
		}
		if (L.Do == TEXT("pace") && (P->Mood == ADHPerson::Wait || L.Late > 5.f)) { L.Late = 0.f; P->GoTo(Spot(), .85f); }
	}
}
/** Another night in here: hungrier, and a bit more used to it. */
FString ADHKeep::Heard() { if (St()->Tips.Num() >= 6) return FString(); FDHGuest G; G.Kind = TEXT("gambler"); G.Name = TEXT("Somebody on the street"); const FDHTip T = Make(G, FMath::FRand() < .15f); Pin(T); St()->Keep(); return T.Text; }
void ADHKeep::Slept() { UDHState* S = St(); S->Prep.FindOrAdd(TEXT("night"))++; const int32 Many = S->Guests.Num(); for (FDHGuest& G : S->Guests) { G.Nights++; G.bTired = false; G.Fed = FMath::Max(0.f, G.Fed - .45f); G.Mood = FMath::Clamp(G.Mood + (G.Fed > .4f ? .05f : -.15f), 0.f, 1.f); } S->Trouble = FMath::Clamp(S->Trouble + Many * .018f * (.5f + Quiet() * .5f) - (Many < 3 ? .12f : 0.f), 0.f, 1.f); }

// ------------------------------------------------------------------ giving them back
int32 ADHKeep::Price(const FDHGuest& G, bool bYard) const { static const TMap<FString, int32> B = { { TEXT("banker"), 1260 }, { TEXT("landlord"), 1140 }, { TEXT("dentist"), 1020 }, { TEXT("costa"), 1380 }, { TEXT("bookie"), 900 }, { TEXT("undercover"), 780 }, { TEXT("talker"), 120 }, { TEXT("gambler"), 180 }, { TEXT("priest"), 480 } }; const int32* P = B.Find(G.Kind); return FMath::RoundToInt((P ? *P : 450) * (G.bPayer ? 1.7f : 1.f) * (G.Mood > .6f ? 1.25f : G.Mood < .25f ? .8f : 1.f) * (bYard ? .7f : 1.f) / 10.f) * 10; }
bool ADHKeep::LetGo(int32 Id, bool bFar)
{
	FDHGuest* G = Guest(Id); if (!G || Id <= 0) return true; const bool bBad = G->Kind == TEXT("undercover") || G->Kind == TEXT("costa"); const bool bKept = FMath::FRand() < .2f + (bFar ? .35f : 0.f) + G->Mood * .35f + (G->Fed > .5f ? .15f : -.15f) - (bBad ? .35f : 0.f); if (!bKept) St()->Trouble = FMath::Min(1.f, St()->Trouble + (bFar ? .06f : .16f)); if (Deal.Id == Id) CallOff(); if (ADHPerson* P = Body(Id)) { if (N()->Body == P) N()->Body = nullptr; P->Destroy(); } There.Remove(Id); Lives.Remove(Id); St()->Guests.RemoveAll([Id](const FDHGuest& X) { return X.Id == Id; }); St()->Keep(); return bKept;
}
void ADHKeep::CallOff() { if (Deal.Ride.Car.IsValid()) Off(nullptr); else if (Deal.Man.IsValid()) Deal.Man->bKeep = false, Deal.Man->Mood = ADHPerson::Walk, C()->Nearest(Deal.Man.Get()); Deal = FMeet(); Point(FVector(0)); }
void ADHKeep::Arrange(int32 Id, bool bYard)
{
	FDHGuest* G = Guest(Id); if (!G) return; if (Deal.Id) CallOff(); C()->Sound(TEXT("phone_pick"), N()->Where(), .6f); Deal.Id = Id; Deal.bYard = bYard; Deal.Pay = Price(*G, bYard); ADHBus* Bs = ADHBus::Get(this); const bool bBus = bYard && G->Room == ADHBus::Room && Bs && Bs->Own(); if (bBus && Stay.Ride.Car.IsValid() && Stay.Man.IsValid()) { Deal.bBus = Deal.bWalks = Deal.bSent = true; Deal.Ride = Stay.Ride; Deal.Man = Stay.Man; Deal.At = Stay.At; Deal.Out = Stay.Out; Deal.Bus = Stay.Bus; Deal.T = .1f; Stay = FMeet(); return; }
	if (bBus)
	{
		TArray<FVector> W; if (!IsValid(Bs->Car) || FMath::Abs(Bs->Car->Speed) > 1.5f || !Bs->Come(W)) { Deal = FMeet(); Y()->Tell(TEXT("No car can pull up here. Park the bus where there is room behind it"), 6.f); return; } static const TCHAR* L[] = { TEXT("Which bus? The one that isn't in service. Funny."), TEXT("I see it. I'm pulling up behind you."), TEXT("Two minutes. Keep the door shut till I'm there.") };
		Deal.bBus = Deal.bWalks = true; Deal.Ride.Way = W; Deal.Bus = Bs->Car->GetActorLocation(); Deal.At = W.Last(); Deal.T = 2.f; if (const UDHDanny* Dn = UDHDanny::Get(this)) Deal.bSent = Dn->ByBus(); /* he sees to it, whether the player stays or not */ Y()->Say(TEXT("BUYER"), L[FMath::RandRange(0, 2)]); return;
	}
	if (bYard) { static const TCHAR* L[] = { TEXT("I'm in your yard. It smells of tires."), TEXT("Outside. Don't make me honk."), TEXT("By your small door. Bring them down.") }; Deal.At = Pickup; Deal.Out = FVector2D(0, 1); Deal.bSent = St()->Level(TEXT("hand")) > 0; Deal.T = 6.f; Deal.Ride.Way = { FVector(-6200., -3810., 2.), FVector(900., -3810., 2.), FVector(1500., -3640., 2.), FVector(1790., -3150., 5.), FVector(2130., -2500., 5.), FVector(2230., -1560., 5.) }; Y()->Say(TEXT("BUYER"), L[FMath::RandRange(0, 2)]); if (Deal.bSent) Y()->Tell(FString::Printf(TEXT("%s brings %s down"), Danny, *First(*G))); return; }
	static const TCHAR* L[] = { TEXT("Bring them. In one piece. Then we'll see."), TEXT("By the shop. You'll see a man looking at nothing."), TEXT("Fine. But I'm counting fingers.") }; FIntVector K; do { K = FIntVector(FMath::RandRange(-2, 3), FMath::RandRange(-3, 3), FMath::RandRange(0, 3)); } while (FMath::Abs(K.X) + FMath::Abs(K.Y) < 2); const FVector2D P = ADHPerson::Corner(K) * 100.; Deal.At = FVector(P.X, P.Y, 15.); Deal.Out = FVector2D(0, K.Z & 2 ? -1 : 1); Deal.bCops = G->Kind == TEXT("undercover") || G->Kind == TEXT("officer"); Deal.bTrap = FMath::FRand() < (G->Kind == TEXT("costa") ? .6f : G->Kind == TEXT("undercover") ? .45f : .22f + St()->Trouble * .15f); Y()->Say(TEXT("BUYER"), L[FMath::RandRange(0, 2)]);
}
void ADHKeep::Gang(const FVector& At, int32 Many) { for (int32 I = 0; I < Many; I++) { const double A = 2. * PI * I / Many + .6; ADHPerson* P = ADHPerson::Make(this, At + FVector(FMath::Cos(A) * 700., FMath::Sin(A) * 200., 0.), 0.f, 4 + I % 2); P->bFoe = true; P->bKeep = false; if (!I && Many > 1) P->bArmed = true; P->Attack(N()); } }
void ADHKeep::Paid(ADHPerson* Who)
{
	FDHGuest* G = Guest(Deal.Id); if (!G) { CallOff(); return; } const FString Nm = First(*G); const int32 Id = Deal.Id; St()->Earn(Deal.Pay); if (UDHPaper* Pp = UDHPaper::Get(this)) { Pp->Freed++; Pp->Note(TEXT("payoff"), Deal.Pay); } C()->Sound(TEXT("under_chime"), N()->Where(), .7f); Say(*G, Line(*G, TEXT("thanks"))); St()->Trouble = FMath::Max(0.f, St()->Trouble - .05f); Y()->Tell(FString::Printf(TEXT("%s is free. $%s for them"), *Nm, *UDHState::Money(Deal.Pay)));
	if (Who) { if (N()->Body == Who) N()->Body = nullptr; if (Who->Mood == ADHPerson::Down || Who->Mood == ADHPerson::Held || Who->Mood == ADHPerson::Stowed) Who->WakeUp(FVector(Deal.At.X, Deal.At.Y, Deal.At.Z) + FVector(Deal.Out.X, Deal.Out.Y, 0.) * 160.); Who->Tags.Reset(); Who->bKeep = Who->bTied = false; if (ADHCar* V = Deal.Ride.Car.Get()) { const UDHDanny* Dn = UDHDanny::Get(this); if (Deal.bBus && Deal.bSent && V->Riders.Num() < 3 && Deal.Man.IsValid() && Deal.Man->Mood != ADHPerson::Down && Dn && Dn->MoreFromBus()) { Who->SitIn(V, 1 + V->Riders.Num()); C()->Sound(TEXT("door_close"), V->GetActorLocation(), .7f); Stay = Deal; StayT = 5.f; Deal.Ride.Car = nullptr; Deal.Man = nullptr; } else Off(Who); } else { Who->Mood = ADHPerson::Walk; C()->Nearest(Who); Who->Scare(N()->Where(), 6.f); } } There.Remove(Id); Lives.Remove(Id); St()->Guests.RemoveAll([Id](const FDHGuest& X) { return X.Id == Id; }); St()->Keep(); UE_LOG(LogTemp, Display, TEXT("KEEP paid %d for %s"), Deal.Pay, *Nm); CallOff();
}
/** The buyer's car leaves, with whoever paid for whom in it. */
void ADHKeep::Off(ADHPerson* With)
{
	ADHCar* V = Deal.Ride.Car.Get(); ADHPerson* M = Deal.Man.Get(); if (!V) return; if (M && M->Mood != ADHPerson::Down) M->Sit(V); else { V->bStill = false; V->bKeep = false; V->Freeze(false); Deal.Ride.Car = nullptr; if (With) { With->Mood = ADHPerson::Walk; C()->Nearest(With); } return; }
	if (With) With->SitIn(V, FMath::Min(3, 1 + V->Riders.Num())); C()->Sound(TEXT("door_close"), V->GetActorLocation(), .7f); FGone G; G.Ride = Deal.Ride; G.Ride.bOver = false; G.Ride.V = 0.; G.Ride.Held = 0.f; if (Deal.bYard && !Deal.bBus) { G.Turn = 6400.; G.On = { G.Ride.At(6400.), FVector(3000., -3810., 2.), FVector(9500., -3810., 2.) }; } Leaving.Add(G); Deal.Ride.Car = nullptr; Deal.Man = nullptr;
}
void ADHKeep::Drives(float Dt)
{
	if (Stay.Ride.Car.IsValid() && (StayT -= Dt) <= 0.f) { const FMeet Sv = Deal; Deal = Stay; Off(nullptr); Deal = Sv; Stay = FMeet(); }
	for (int32 I = Leaving.Num() - 1; I >= 0; I--)
	{
		FGone& G = Leaving[I]; ADHCar* V = G.Ride.Car.Get(); if (!V || !V->Sitter) { if (V) { V->bStill = V->bKeep = false; V->Freeze(false); } Leaving.RemoveAt(I); continue; } const bool bEnd = G.Ride.Go(Dt, G.bOn ? 11. : 8., !G.bOn); if (!G.bOn && G.Turn > 0. && G.Ride.S <= G.Turn) { G.Ride.Set(V, G.On); G.bOn = true; continue; }
		if (bEnd || FVector::Dist(V->GetActorLocation(), N()->Where()) > 7000.) { TArray<ADHPerson*> L; L.Add(V->Sitter); for (ADHPerson* P : V->Riders) L.Add(P); V->Sitter = nullptr; V->Riders.Reset(); for (ADHPerson* P : L) if (IsValid(P)) P->Destroy(); V->Destroy(); Leaving.RemoveAt(I); }
	}
}
bool ADHKeep::DriveUp()
{
	static const TCHAR* Kd[] = { TEXT("luxury"), TEXT("exec"), TEXT("sedan"), TEXT("midsize") }; static const FLinearColor Pt[] = { FLinearColor(.006f, .006f, .008f), FLinearColor(.02f, .02f, .025f), FLinearColor(.03f, .006f, .006f), FLinearColor(.008f, .014f, .03f) }; const TArray<FVector> W = Deal.Ride.Way; if (W.Num() < 2) return false; const FVector D = (W[1] - W[0]).GetSafeNormal2D(); ADHCar* V = C()->Spawn(Kd[Deal.Id % 4], FVector2D(W[0]) * .01, FVector2D(D), false, Pt[(Deal.Id / 4) % 4]); if (!V) return false;
	V->bKeep = V->bStolen = true; V->bLightsOn = true; ADHPerson* M = ADHPerson::Make(this, W[0] + FVector(0, 0, 200.), 0.f, 1); M->bKeep = true; M->Sit(V); Deal.Man = M; Deal.Ride.Set(V, W); UE_LOG(LogTemp, Display, TEXT("KEEP a buyer drives up, %.0f m"), Deal.Ride.Long * .01); return true;
}
/** Somebody pulls up, in the yard or by the bus; whoever they pay for is walked out to them. */
void ADHKeep::Curb(float Dt, double Gap)
{
	FDHGuest* G = Guest(Deal.Id); ADHBus* Bs = ADHBus::Get(this); UDHGarage* Gr = UDHGarage::Get(this); ADHPerson* D = Gr && IsValid(Gr->Danny) && Gr->Danny->Mood != ADHPerson::Down ? Gr->Danny.Get() : nullptr; if (Deal.bBus && (!Bs || !IsValid(Bs->Car) || FVector::Dist2D(Bs->Car->GetActorLocation(), Deal.Bus) > 900.)) { CallOff(); Y()->Tell(TEXT("You drove off. The buyer went home")); return; }
	if (!Deal.Ride.Car.IsValid()) { Deal.T -= Dt; if (Deal.T > 0.f) return; if (Gap > 7500.) { if (Deal.bSent && Deal.T < -25.f) Paid(Body(Deal.Id)); return; } if (!DriveUp()) CallOff(); return; }
	ADHCar* V = Deal.Ride.Car.Get(); ADHPerson* M = Deal.Man.Get(); if (!M || M->Mood == ADHPerson::Down) { Y()->Tell(TEXT("Nobody is going to pay you now")); G->bPaid = true; V->bStill = V->bKeep = false; V->Freeze(false); Deal = FMeet(); Point(FVector(0)); return; }
	if (!Deal.Ride.bOver) { if (Deal.Ride.Go(Dt, Deal.bYard && !Deal.bBus && Deal.Ride.S < 6300. ? 9. : Deal.bBus ? 10. : 5.)) { M->StepOut(-1.); M->bKeep = true; M->Mood = ADHPerson::Wait; C()->Sound(TEXT("door_open"), V->GetActorLocation(), .8f); Deal.At = M->GetActorLocation() - FVector(0, 0, 90.); Deal.T = Deal.bBus ? .5f : 1.8f; const FVector To = (Deal.bBus ? Bs->Door() : DoorOut) - Deal.At; Deal.Out = FVector2D(To.GetSafeNormal2D()); M->SetActorRotation(FRotator(0., To.Rotation().Yaw, 0.)); } return; }
	Deal.T -= Dt; if (Deal.T > 0.f) return; ADHNick* Nk = N(); const bool bD = D && (Deal.bBus ? !Bs->Away() && !Bs->Busy() && (D->Car == Bs->Car || FVector::Dist(D->GetActorLocation(), Bs->Car->GetActorLocation()) < 1500.) : Deal.bSent); if (Deal.bBus && !Deal.Who.IsValid()) Deal.bSent = bD; if (!Deal.Who.IsValid() && !bD) return; /* Nick brings them himself */
	ADHPerson* P = Body(Deal.Id); const FVector From = Deal.bBus ? Bs->Door(.7) : DoorOut; if (!Deal.Who.IsValid())
	{
		if (P && P == Nk->Body) return; if (P) P->Destroy(); P = ADHPerson::Make(this, From, 0.f, FMath::Max(0, G->Look), G->Look < 0); P->bCop = false; P->bKeep = true; P->Mood = ADHPerson::Wait; P->Tags.Add(*Tag(G->Id)); G->Room = -1; There.Add(G->Id, P); Lives.Remove(G->Id); Deal.Who = P; Deal.T = 0.f; C()->Sound(TEXT("door_open"), From, .7f, .8f);
		if (D && !Deal.Ride.Car->Riders.Num()) { if (D->Mood == ADHPerson::Ride) D->StepOut(1.); D->SetActorLocation(From + (From - Deal.At).GetSafeNormal2D() * 95. + FVector(0, 0, 95.), false, nullptr, ETeleportType::TeleportPhysics); D->GoTo(Deal.At + (From - Deal.At).GetSafeNormal2D() * 190., Deal.bBus ? 3.2f : 1.5f); } P->GoTo(Deal.At, Deal.bBus ? 3.2f : 1.5f); After(16.f, [this, Id = Deal.Id] { if (Deal.Id == Id && Deal.Who.IsValid()) Paid(Deal.Who.Get()); }); return;
	}
	if (P && FVector::Dist2D(P->GetActorLocation(), Deal.At) < 190.) Paid(P); else if (P && P->Mood == ADHPerson::Wait) P->GoTo(Deal.At, Deal.bBus ? 3.2f : 1.5f);
}
void ADHKeep::Meet(float Dt)
{
	Drives(Dt); if (!Deal.Id) return; FDHGuest* G = Guest(Deal.Id); if (!G) { CallOff(); return; } ADHNick* Nk = N(); if (!Deal.bSent) Point(Deal.At); const double Gap = FVector::Dist2D(Nk->Where(), Deal.At); if (Deal.bYard || Deal.bBus) { Curb(Dt, Gap); return; } if (Gap < 7500. && !Deal.Man.IsValid() && Deal.T >= 0.f) { ADHPerson* M = ADHPerson::Make(this, Deal.At + FVector(Deal.Out.X, Deal.Out.Y, 0.) * 80., 0.f, 1); M->SetActorRotation(FRotator(0., FMath::RadiansToDegrees(FMath::Atan2(Deal.Out.Y, Deal.Out.X)), 0.)); Deal.Man = M; }
	if (Deal.Man.IsValid() && Deal.Man->Mood == ADHPerson::Down) { Y()->Tell(TEXT("Nobody is going to pay you now")); G->bPaid = true; Deal = FMeet(); Point(FVector(0)); return; }
	if (Deal.bSent) { Deal.T = FMath::Max(0.f, Deal.T - Dt); if (Deal.T > 0.f) return; ADHPerson* P = Body(Deal.Id); if (!P || Gap > 7000.) { Paid(P); return; } if (!Deal.Who.IsValid()) { if (P == Nk->Body) return; Settle(P, *G); P->bSitting = P->bTied = false; G->Room = -1; P->SetActorEnableCollision(true); P->GetCharacterMovement()->SetMovementMode(MOVE_Falling); P->SetActorLocation(DoorOut + FVector(0, 0, 95.), false, nullptr, ETeleportType::TeleportPhysics); Deal.Who = P; Deal.T = 0.f; if (UDHGarage* Gr = UDHGarage::Get(this)) if (IsValid(Gr->Danny) && Gr->Danny->Mood == ADHPerson::Wait) { Gr->Danny->SetActorLocation(DoorOut + FVector(90., 60., 95.), false, nullptr, ETeleportType::TeleportPhysics); Gr->Danny->GoTo(Pickup + FVector(140., 60., 0.), 1.5f); } P->GoTo(Pickup, 1.5f); After(14.f, [this, Id = Deal.Id] { if (Deal.Id == Id && Deal.Who.IsValid()) Paid(Deal.Who.Get()); }); return; } if (FVector::Dist2D(P->GetActorLocation(), Deal.At) < 190.) Paid(P); else if (P->Mood == ADHPerson::Wait) P->GoTo(Pickup, 1.5f); }
}

// ------------------------------------------------------------------ what they said
FDHTip ADHKeep::Make(FDHGuest& G, bool bLie)
{
	FDHTip T; T.Id = St()->Number++; T.Sort = G.Secret; T.From = First(G); T.bLie = bLie; if (T.Sort == TEXT("car") || T.Sort == TEXT("stash")) { FIntVector K; do { K = FIntVector(FMath::RandRange(-2, 3), FMath::RandRange(-3, 3), FMath::RandRange(0, 3)); } while (FMath::Abs(K.X) + FMath::Abs(K.Y) < 2); const FVector2D P = ADHPerson::Corner(K) * 100.; T.At = FVector(P.X, P.Y, 15.); }
	auto One = [](std::initializer_list<const TCHAR*> L) { return FString(*(L.begin() + FMath::RandRange(0, int32(L.size()) - 1))); }; auto Fill = [](const FString& F, std::initializer_list<FString> A) { FString O = F; for (const FString& X : A) { const int32 I = O.Find(TEXT("%s")); if (I >= 0) O = O.Left(I) + X + O.Mid(I + 2); } return O; };
	if (T.Sort == TEXT("car")) { T.Kind = One({ TEXT("luxury"), TEXT("sports"), TEXT("suv") }); T.Text = Fill(One({ TEXT("There's a %s parked by %s with the key on the tire."), TEXT("Somebody leaves a %s by %s all week. It's paid for.") }), { ADHCar::NameOf(T.Kind), Where(T.At) }); }
	else if (T.Sort == TEXT("stash")) { T.Worth = FMath::RandRange(40, 90) * 10; T.Text = Fill(One({ TEXT("There's a box behind a loose board by %s."), TEXT("He keeps it in a toolbox by %s. Nobody looks at toolboxes.") }), { Where(T.At) }); }
	else if (T.Sort == TEXT("payer")) { G.bPayer = !bLie; T.Who = G.Id; T.Text = Fill(One({ TEXT("Somebody would pay to get %s back. Use the phone."), TEXT("%s has a cousin with money and no patience. Use the phone.") }), { First(G) }); }
	else if (T.Sort == TEXT("badge")) T.Text = FDHBadge::Say(bLie);
	else { static const TCHAR* K[] = { TEXT("rip"), TEXT("hijack"), TEXT("getaway"), TEXT("insurance"), TEXT("armored"), TEXT("protection") }; static const TCHAR* Nm[] = { TEXT("Rip and run"), TEXT("Truck hijacking"), TEXT("Getaway driver"), TEXT("Insurance job"), TEXT("Armored car"), TEXT("Protection") }; const int32 I = FMath::RandRange(0, 5); T.Sort = TEXT("crime"); T.Kind = K[I]; T.Text = Fill(One({ TEXT("%s: they change shifts at midnight, and nobody tells anybody."), TEXT("%s: the man who should be watching goes for a sandwich.") }), { FString(Nm[I]) }); }
	return T;
}
void ADHKeep::Pin(const FDHTip& T) { if (T.Sort == TEXT("badge")) return; UDHState* S = St(); S->Tips.Add(T); while (S->Tips.Num() > 14) S->Tips.RemoveAt(0); S->Keep(); }
float ADHKeep::Boost(const FString& K, bool& bLie) { UDHState* S = St(); const int32 I = S->Tips.IndexOfByPredicate([&](const FDHTip& T) { return T.Id == S->Plan && T.Sort == TEXT("crime") && T.Kind == K; }); if (I < 0) return 1.f; bLie = S->Tips[I].bLie; S->Tips.RemoveAt(I); S->Plan = 0; return bLie ? .7f : 1.6f; }
void ADHKeep::Nothing(const FDHTip T) { UDHState* S = St(); S->Tips.RemoveAll([&](const FDHTip& X) { return X.Id == T.Id; }); S->Plan = 0; S->Keep(); Point(FVector(0)); if (FMath::FRand() < .6f) { Y()->Tell(T.From + TEXT(" lied. And somebody knew you'd come")); Gang(T.At, 2); } else Y()->Tell(TEXT("There's nothing here. ") + T.From + TEXT(" lied")); }
void ADHKeep::Pinned(float Dt)
{
	UDHState* S = St(); const FDHTip* T = S->Tips.FindByPredicate([S](const FDHTip& X) { return X.Id == S->Plan; }); if (Deal.Id && !Deal.bSent) return; if (!T || (T->Sort != TEXT("car") && T->Sort != TEXT("stash"))) { if (bPointed && !Deal.Id) Point(FVector(0)); if (Toolbox) Toolbox->SetVisibility(false); return; } Point(T->At); const double Gap = FVector::Dist2D(N()->Where(), T->At);
	if (T->Sort == TEXT("car")) { if (T->bLie && Gap < 1400.) { Nothing(*T); return; } if (!T->bLie && !IsValid(TipCar) && Gap < 13000. && Gap > 3000.) { const FVector2D Kerb = FVector2D(T->At) * .01 + FVector2D(0., FMath::Fmod(FMath::Abs(T->At.Y), 8000.) > 4000. ? 0. : 0.); const double Rx = T->At.X * .01, Road = 66. + 132. * FMath::RoundToDouble((Rx - 66.) / 132.); TipCar = C()->Spawn(T->Kind, FVector2D(Road + (Rx < Road ? -5.6 : 5.6), Kerb.Y + (FMath::RandBool() ? 4. : -4.)), FVector2D(0, Rx < Road ? 1 : -1), false, FLinearColor(.02f, .02f, .025f)); if (TipCar) { TipCar->bLocked = false; TipCar->bKeep = true; } } if (IsValid(TipCar)) { Point(TipCar->GetActorLocation()); if (N()->Car == TipCar) { TipCar->bKeep = false; TipCar = nullptr; Y()->Tell(T->From + TEXT(" told the truth")); const int32 Id = T->Id; S->Tips.RemoveAll([Id](const FDHTip& X) { return X.Id == Id; }); S->Plan = 0; S->Keep(); Point(FVector(0)); } } return; }
	if (!Toolbox) { Toolbox = NewObject<UStaticMeshComponent>(this); Toolbox->SetupAttachment(RootComponent); Toolbox->RegisterComponent(); Toolbox->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); Toolbox->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/I/K293.K293"))); Toolbox->SetUsingAbsoluteLocation(true); Toolbox->SetUsingAbsoluteScale(true); Toolbox->SetWorldScale3D(FVector(.54, .28, .26)); Toolbox->SetCollisionEnabled(ECollisionEnabled::NoCollision); } Toolbox->SetVisibility(true); Toolbox->SetWorldLocation(T->At + FVector(0, 0, 13.));
}

// ------------------------------------------------------------------ the pages
static FString Worth(const FDHGuest& G) { FString A; if (G.Money > 0 && !G.bCash) A = G.Money > 200 ? TEXT("cash") : TEXT("pocket money"); if (!G.bTold) A += (A.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(TEXT("something they aren't saying")); return A.IsEmpty() ? FString(TEXT("nothing more")) : A; }
static FString Big(FString T) { if (T.Len()) T[0] = FChar::ToUpper(T[0]); return T; }
void ADHKeep::Rooms(const FString& News)
{
	UDHState* S = St(); FDHSheet Q; Q.Title = TEXT("The rooms"); int32 Sum = 0, Used = 0; for (const FDHGuest& G : S->Guests) { if (!G.bPaid) Sum += Price(G); if (G.Room >= 0 && G.Room < Chair) Used++; } TArray<const FDHGuest*> L; for (const FDHGuest& G : S->Guests) L.Add(&G); L.Sort([](const FDHGuest& A, const FDHGuest& B) { return A.Room < B.Room; });
	for (const FDHGuest* G : L) { const int32 Id = G->Id; Q.Rows.Add({ (G->Room < 0 ? FString(TEXT("Garage")) : G->Room == ADHBus::Room ? FString(TEXT("Bus")) : G->Room >= Chair ? FString(TEXT("Chair")) : FString::Printf(TEXT("%d"), G->Room + 1)) + TEXT("   ") + G->Name, G->bPaid ? FString(TEXT("nobody pays any more")) : FString::Printf(TEXT("$%s"), *UDHState::Money(Price(*G))), FString(MoodOf(*G)) + TEXT(". Still worth: ") + Worth(*G), true, [this, Id] { Page(Id); } }); } if (L.Num()) Q.Rows.Add({ TEXT("Let people go"), TEXT(""), TEXT("A cab each, blindfolded. You pay $40"), true, [this] { FreePage(); } }); else Q.Rows.Add({ TEXT("Nobody lives here"), TEXT(""), TEXT("Knock somebody out, put them in a trunk, and carry them up"), true, [] {} });
	Q.Foot = (News.IsEmpty() ? FString() : News + TEXT(". ")) + FString::Printf(TEXT("%d %s, worth up to $%s. %d of %d rooms empty. %s"), L.Num(), L.Num() == 1 ? TEXT("person") : TEXT("people"), *UDHState::Money(Sum), Chair - Used, Chair, S->Trouble < PATROL ? TEXT("Nobody is looking at this place") : S->Trouble < WARNING ? TEXT("Patrol cars pass more often than they used to") : TEXT("They are about to come in. Empty the rooms, or be gone")); Q.Cancel = [] {}; Y()->Ask(Q);
}
void ADHKeep::FreePage(const FString& News) { FDHSheet Q; Q.Title = TEXT("Let people go"); Q.Foot = News.IsEmpty() ? FString(TEXT("Sent home in a cab. Some of them will describe you")) : News; for (const FDHGuest& G : St()->Guests) { const int32 Id = G.Id; Q.Rows.Add({ G.Name, FString::Printf(TEXT("$%d"), CAB), MoodOf(G), true, [this, Id] { if (UDHPaper* Pp = UDHPaper::Get(this)) Pp->Freed++; const FString Nm = First(*Guest(Id)); St()->Pay(FMath::Min(CAB, St()->Cash)); FreePage(TEXT("Gone home. ") + Nm + (LetGo(Id, true) ? TEXT(" won't tell anybody") : TEXT(" will describe you"))); } }); } if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("Nobody is left"), TEXT(""), TEXT(""), true, [] {} }); Q.Cancel = [this] { Rooms(); }; Y()->Ask(Q); }
void ADHKeep::Page(int32 Id)
{
	const FDHGuest* G = Guest(Id); if (!G) return; const FString F = First(*G); FDHSheet Q; Q.Title = G->Name; Q.Foot = Big(KindOf(G->Kind)->GetStringField(TEXT("about"))) + TEXT(". ") + MoodOf(*G) + TEXT(". Told so far: ") + (G->bCash ? G->bTold ? TEXT("cash, what they knew") : TEXT("cash") : G->bTold ? TEXT("what they knew") : TEXT("nothing")) + TEXT(". Still worth: ") + Worth(*G); const bool bHand = St()->Level(TEXT("hand")) > 0;
	if (Deal.Id == Id) { Q.Rows.Add({ Deal.bSent ? FString::Printf(TEXT("%s has them with him"), Danny) : FString::Printf(TEXT("A man waits %s with $%d"), Deal.bBus ? TEXT("by the bus") : Deal.bYard ? TEXT("in the yard") : *(TEXT("by ") + Where(Deal.At)), Deal.Pay), TEXT(""), TEXT("Take them there"), false, nullptr }); Q.Rows.Add({ TEXT("Call it off"), TEXT(""), TEXT(""), true, [this, Id] { CallOff(); Page(Id); } }); }
	else if (G->bPaid) Q.Rows.Add({ TEXT("Their friends stopped answering"), TEXT(""), TEXT(""), false, nullptr });
	else if (G->Room == ADHBus::Room) { const ADHBus* Bs = ADHBus::Get(this); const UDHDanny* Dn = UDHDanny::Get(this); Q.Rows.Add({ Dn && Dn->ByBus() ? FString::Printf(TEXT("%s walks them out to whoever picks them up"), Danny) : FString(TEXT("Somebody picks them up at the bus")), FString::Printf(TEXT("$%s"), *UDHState::Money(Price(*G, true))), TEXT("It's safe. Keep the bus where it is"), true, [this, Id] { Arrange(Id, true); } }); Q.Rows.Add({ TEXT("Take them across town"), FString::Printf(TEXT("$%s"), *UDHState::Money(Price(*G))), TEXT("It may be a trap"), true, [this, Id] { Arrange(Id, false); } }); if (Bs && Bs->bIn && Body(Id) && !N()->Carrying()) Q.Rows.Add({ TEXT("Take them out of there"), TEXT(""), TEXT("Over your shoulder"), true, [this, Id] { Fetch(Id); } }); }
	else { Q.Rows.Add({ bHand ? FString::Printf(TEXT("%s brings them down to your yard"), Danny) : FString(TEXT("Somebody picks them up in your yard")), FString::Printf(TEXT("$%s"), *UDHState::Money(Price(*G, true))), TEXT("It's safe"), true, [this, Id] { Arrange(Id, true); } }); Q.Rows.Add({ TEXT("Take them across town"), FString::Printf(TEXT("$%s"), *UDHState::Money(Price(*G))), TEXT("It may be a trap"), true, [this, Id] { Arrange(Id, false); } }); }
	Q.Rows.Add({ TEXT("Send them home in a cab, blindfolded"), FString::Printf(TEXT("-$%d"), CAB), TEXT("No work"), true, [this, Id, F] { St()->Pay(FMath::Min(CAB, St()->Cash)); Rooms(TEXT("Gone home. ") + F + (LetGo(Id, true) ? TEXT(" won't tell anybody") : TEXT(" will describe you"))); } }); if (G->Fed < .6f) Q.Rows.Add({ TEXT("Feed them"), FString::Printf(TEXT("%d plates"), St()->Food), TEXT("Cook in the kitchen for more"), St()->Food > 0, [this, Id] { if (FDHGuest* X = Guest(Id)) { St()->Food--; X->Fed = 1.f; X->Mood = FMath::Min(1.f, X->Mood + .12f); Say(*X, Line(*X, TEXT("food_in"))); St()->Keep(); } Page(Id); } });
	Q.Rows.Add({ TEXT("All the rooms"), TEXT(""), TEXT(""), true, [this] { Rooms(); } }); Q.Cancel = [] {}; Y()->Ask(Q);
}
void ADHKeep::Tips() { UDHState* S = St(); FDHSheet Q; Q.Title = TEXT("What people have said"); Q.Foot = TEXT("Pick one to do next. Any of it may be a lie"); for (const FDHTip& T : S->Tips) { const int32 Id = T.Id; Q.Rows.Add({ T.Text, S->Plan == Id ? TEXT("next") : T.Sort == TEXT("crime") ? TEXT("+60%") : TEXT(""), T.From + (T.Sort == TEXT("crime") ? TEXT(" said so. If it's a lie, the job pays 30% less") : TEXT(" said so")), T.Sort != TEXT("payer"), [this, S, Id] { S->Plan = S->Plan == Id ? 0 : Id; S->Keep(); Tips(); } }); } if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("Nothing yet"), TEXT(""), TEXT("Sit somebody on the chair in the back room and ask"), true, [] {} }); Q.Cancel = [] {}; Y()->Ask(Q); }
void ADHKeep::Phone() { FDHSheet Q; Q.Title = TEXT("Hand somebody back"); Q.Foot = TEXT("It still works. Nobody knows who pays the bill"); for (const FDHGuest& G : St()->Guests) { const int32 Id = G.Id; Q.Rows.Add({ G.bPaid ? G.Name + TEXT(": they stopped answering") : TEXT("Call about ") + G.Name, G.bPaid ? FString() : FString::Printf(TEXT("up to $%s"), *UDHState::Money(Price(G))), TEXT(""), !G.bPaid, [this, Id] { Page(Id); } }); } if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("There is nobody upstairs"), TEXT(""), TEXT(""), true, [] {} }); Q.Cancel = [] {}; Y()->Ask(Q); }

// ------------------------------------------------------------------ what Nick can do
void ADHKeep::Offers(ADHNick* Nk, TArray<FDHOffer>& E, TArray<FDHOffer>& F, bool bCarrying)
{
	UDHState* S = St(); ADHStory* Q = Y(); if (!S || !Q || Nk->Car || Talking()) return; const FVector Me = Nk->Where();
	if (TaleWho.IsValid() && !Talking() && !Q->Sheet.Rows.Num() && FVector::Dist(Me, FDHOffer::To(Mid(Chair) + FVector(0, 0, 90.))) < 300.) E.Add({ TEXT("Sit down across from him"), 0.f, -5., [this] { TaleGo(); } });
	if (Q->Night > 0 || Q->Phase != ADHStory::Play) return;
	if (IsValid(Visitor) && VisitT > 0.f && FVector::Dist(FDHOffer::To(Visitor->GetActorLocation()), Me) < 260. && !bCarrying) E.Add({ TEXT("Say you haven't seen them"), 0.f, -4., [this] { VisitT = -1.f; if (FMath::FRand() < .7f) Y()->Tell(TEXT("They believed you. Or they were tired")); else { St()->Trouble = FMath::Min(1.f, St()->Trouble + .05f); Y()->Tell(TEXT("They didn't believe you")); } } });
	if (Deal.Id && Deal.Man.IsValid() && !Deal.bSent && FVector::Dist2D(Me, FDHOffer::Any(Deal.At)) < 900. && C()->Wanted == 0) if (FDHGuest* G = Guest(Deal.Id))
	{
		ADHPerson* W = Body(Deal.Id); const bool bHere = W && (W == Nk->Body || ((W->Mood == ADHPerson::Stowed || W->Mood == ADHPerson::Down) && FVector::Dist2D(W->Mood == ADHPerson::Stowed && W->LiesIn ? W->LiesIn->GetActorLocation() : W->Lying(), Me) < 1400.)); if (!bHere) F.Add({ TEXT("He's waiting for ") + G->Name, 0.f, 3., [] {} });
		else F.Add({ FString::Printf(TEXT("Hand %s over for $%d"), *First(*G), Deal.Pay), 0.f, -6., [this, W, G] { if (!Deal.bTrap) { Paid(W); return; } G->bPaid = true; Y()->Tell(TEXT("It's a trap")); Y()->Say(TEXT("BUYER"), TEXT("He came. I told you he'd come.")); if (Deal.bCops) Y()->Wanted(2); else { Gang(Deal.At, 3); if (Deal.Man.IsValid()) { Deal.Man->bFoe = true; Deal.Man->bKeep = false; Deal.Man->Attack(N()); } } Deal = FMeet(); Point(FVector(0)); } });
	}
	if (const FDHTip* T = S->Tips.FindByPredicate([S](const FDHTip& X) { return X.Id == S->Plan && X.Sort == TEXT("stash"); })) if (!bCarrying && FVector::Dist2D(Me, FDHOffer::Flat(T->At)) < 200.) F.Add({ TEXT("Look inside the box"), 2.4f, -3., [this, Tp = *T] { if (Tp.bLie) { Nothing(Tp); return; } St()->Earn(Tp.Worth); C()->Sound(TEXT("under_chime"), N()->Where(), .7f); Y()->Tell(FString::Printf(TEXT("$%d, and a sandwich from August"), Tp.Worth)); St()->Tips.RemoveAll([&](const FDHTip& X) { return X.Id == Tp.Id; }); St()->Plan = 0; St()->Keep(); Point(FVector(0)); } });
	if (!S->bOwn || !High(Me)) return; const FVector Low = Me - FVector(0, 0, 90.);
	if (bCarrying)
	{
		ADHPerson* P = Nk->Body; if (!P || P->bDeadNow || P == (UDHGarage::Get(this) ? UDHGarage::Get(this)->Danny.Get() : nullptr)) return; for (int32 I = 0; I < Chair; I++) if (!In(I) && FMath::Min(FVector::Dist2D(Low, DoorOf(I)), FVector::Dist2D(Low, FDHOffer::Any(Mid(I)))) < 165.) { E.Add({ FString::Printf(TEXT("Leave them in room %d"), I + 1), 0.f, -5. - (Rect(I).IsInside(UvOf(Me)) ? 1. : 0.), [this, P, I] { Put(P, I); } }); break; } if (!In(Chair) && FVector::Dist2D(Low, FDHOffer::Flat(Mid(Chair))) < 230.) E.Add({ TEXT("Sit them on the chair"), 0.f, -5., [this, P] { Put(P, Chair); } }); return;
	}
	for (FDHGuest& G : S->Guests) { ADHPerson* P = Body(G.Id); if (!P || G.Room < 0 || G.Room == ADHBus::Room || FVector::Dist(FDHOffer::To(P->GetActorLocation()), Me) > 170.) continue; const int32 Id = G.Id; const FString Nm = First(G); if (G.Room == Chair) { E.Add({ TEXT("Sit down across from ") + Nm, 0.f, -5., [this, Id] { Begin(Id); } }); F.Add({ TEXT("Pick ") + Nm + TEXT(" up"), .4f, -5., [this, Id] { Fetch(Id); } }); } else { E.Add({ TEXT("Pick ") + Nm + TEXT(" up"), .4f, -2., [this, Id] { Fetch(Id); } }); const bool bFeed = G.Fed < .6f && S->Food > 0; F.Add({ bFeed ? TEXT("Feed them") : TEXT("Give ") + Nm + TEXT(" back, or see how they are"), 0.f, -2., [this, Id, bFeed] { if (!bFeed) { Page(Id); return; } if (FDHGuest* X = Guest(Id)) { St()->Food--; X->Fed = 1.f; X->Mood = FMath::Min(1.f, X->Mood + .12f); Say(*X, Line(*X, TEXT("food_in"))); St()->Keep(); } } }); } return; }
	if (FVector::Dist2D(Low, FDHOffer::Flat(H(1.4, 14.65))) < 170.) F.Add({ TEXT("Look at the rooms"), 0.f, .5, [this] { Rooms(); } }); if (FVector::Dist2D(Low, FDHOffer::Flat(H(9., 1.5))) < 170.) F.Add({ TEXT("Hand somebody back"), 0.f, .5, [this] { Phone(); } }); if (FVector::Dist2D(Low, FDHOffer::Flat(H(1.1, 2.3))) < 190. && S->Tips.Num()) F.Add({ TEXT("What people have said"), 0.f, .5, [this] { Tips(); } });
}

// ------------------------------------------------------------------ across a small table
float ADHKeep::Past() const { const FDHGuest* G = Guest(AskId); if (!G) return 0.f; const UDHState* S = St(); return Press - (G->Nerve * (1.f - .34f * G->Trust) - .05f * S->Level(TEXT("coffee")) - .035f * S->Level(TEXT("heat")) + .05f); }
void ADHKeep::Begin(int32 Id)
{
	FDHGuest* G = Guest(Id); ADHPerson* P = Body(Id); if (!G || !P || Talking()) return; AskId = Id; bGrowled = false; Turn = Smashed = Bluffed = Scared = Got = 0; bRambled = false; Press = .12f + .05f * G->Nights; ADHNick* Nk = N(); Nk->DropIt(); Nk->Put(H(3.62, 21.95) + FVector(0, 0, 95.), 86.f); UE_LOG(LogTemp, Display, TEXT("KEEP asking %s, %s"), *G->Name, *G->Kind);
	if (G->bTired || G->Fed < .2f) { Say(*G, Line(*G, G->bTired ? TEXT("shut") : TEXT("hungry"))); After(1.8f, [this] { Out(); }); return; } Say(*G, Line(*G, G->Nights || G->bCash || G->bTold ? TEXT("stall") : TEXT("arrive"))); After(1.6f, [this] { Ask(); });
}
void ADHKeep::Ask()
{
	const FDHGuest* G = Guest(AskId); if (!G || !Talking()) return; static const TCHAR* M[][3] = { { TEXT("talk"), TEXT("Talk"), TEXT("Takes time, and they start to trust you") }, { TEXT("bluff"), TEXT("Bluff"), TEXT("The same trick wears thin") }, { TEXT("threaten"), TEXT("Threaten"), TEXT("It's only frightening the first time") }, { TEXT("wait"), TEXT("Say nothing"), TEXT("The rain does the rest") }, { TEXT("smash"), TEXT("Smash something"), TEXT("Three things to smash") }, { TEXT("food"), TEXT("Offer food and a deal"), TEXT("They calm down") }, { TEXT("stop"), TEXT("Stop for tonight"), TEXT("") } }; FDHSheet Q; if (AskId > 0 && Smashed < 9 && !bGrowled) if (ADHDog* Dg = ADHDog::Get(this)) if (Dg->Home() && !Dg->bOutside && !Dg->Sulks()) Q.Rows.Add({ TEXT("Let ") + Dg->Called() + TEXT(" have a look"), TEXT(""), TEXT("He stands by the chair and shows his teeth"), true, [this] { ADHDog* Dg1 = ADHDog::Get(this); FDHGuest* G1 = Guest(AskId); if (!G1 || !Dg1) return; bGrowled = true; Turn++; Dg1->Growl(G1->Nerve); if (G1->Nerve < .34f) { G1->Trust = FMath::Max(0.f, G1->Trust - .1f); Press += .02f; Y()->Tell(Dg1->Called() + TEXT(" growls. They pull their feet up and forget what they were going to say")); } else { Press += .12f; Y()->Tell(Dg1->Called() + TEXT(" growls at them, low, without moving. They would like to get this over with")); } After(2.2f, [this] { React(TEXT("growl")); }); } }); Q.Title = G->Name + TEXT(", ") + KindOf(G->Kind)->GetStringField(TEXT("about")); const float O = Past(); Q.Foot = FString::Printf(TEXT("%s. Question %d of 10"), O > -.08f ? TEXT("Their hands are shaking") : O > -.2f ? TEXT("They keep looking at the door") : TEXT("They sit very still"), Turn + 1); for (const auto& X : M) { const FString W = X[0]; Q.Rows.Add({ X[1], TEXT(""), X[2], W != TEXT("smash") || Smashed < 3, [this, W] { Choose(W); } }); } Q.bTalk = true; Q.Pick = FMath::RandRange(0, 3); Y()->Ask(Q);
}
void ADHKeep::Choose(const FString& W)
{
	FDHGuest* G = Guest(AskId); if (!G) { Out(); return; } if (W == TEXT("stop")) { G->bTired = AskId > 0; Say(*G, Line(*G, TEXT("shut"))); After(1.6f, [this] { Out(); }); return; } Turn++; const auto K = KindOf(G->Kind); const bool bSoft = K->GetStringField(TEXT("soft")) == W, bHard = K->GetStringField(TEXT("hard")) == W;
	if (W == TEXT("wait")) Y()->Tell(TEXT("You look at them. The rain does the rest"), 1.8f); else { FDHGuest Any1; Any1.Kind = TEXT("x"); const auto A = Folks()->GetObjectField(TEXT("all")); Y()->Say(TEXT("NICK"), Any(A->GetArrayField(W))); }
	if (W == TEXT("talk")) { Press += .02f; G->Trust += .13f; } else if (W == TEXT("bluff")) { Bluffed++; if (FMath::FRand() < .8f - .17f * (Bluffed - 1) + (bSoft ? .15f : 0.f)) Press += .17f; else { Press -= .08f; G->Trust -= .1f; Y()->Tell(TEXT("They don't buy it"), 1.8f); } } else if (W == TEXT("threaten")) { Press += FMath::Max(.05f, .23f - .06f * Scared); Scared++; G->Trust -= .09f; } else if (W == TEXT("wait")) Press += FMath::Clamp(-Past() * .35f, .05f, .14f); else if (W == TEXT("smash")) { Press += .3f; G->Trust -= .05f; Smashed++; C()->Sound(*FString::Printf(TEXT("glass_%d"), FMath::RandRange(0, 1)), H(6.3, 24.3, 5.3), 1.f); N()->Shake = .4f; } else if (W == TEXT("food")) { Press -= .1f; G->Trust += .24f; G->Fed = 1.f; G->Mood = FMath::Min(1.f, G->Mood + .1f); }
	if (bSoft) { G->Trust += .12f; Press += .05f; } if (bHard) { G->Trust -= .12f; Press += W == TEXT("threaten") || W == TEXT("smash") ? .1f : -.06f; } G->Trust = FMath::Clamp(G->Trust, 0.f, 1.f); Press = FMath::Max(0.f, Press); After(1.7f, [this, W] { React(W); });
}
void ADHKeep::React(const FString& W)
{
	FDHGuest* G = Guest(AskId); if (!G) { Out(); return; } const float P = Past(); if (KindOf(G->Kind)->HasField(TEXT("talker")) && Turn >= 2 && !bRambled) { bRambled = true; Say(*G, Line(*G, TEXT("scared"))); Y()->Tell(TEXT("They talk for eleven minutes. You learn about a dog, two boats and a cousin")); After(2.6f, [this] { Ask(); }); return; }
	if (P < -.16f) Say(*G, Line(*G, W == TEXT("wait") ? TEXT("quiet") : TEXT("stall"))); else if (P < 0.f) Say(*G, Line(*G, TEXT("near"))); else if (P < .24f) { Give(false); return; } else if (P < .42f) { G->Mood = FMath::Max(0.f, G->Mood - .15f); Give(true); return; } else { G->Mood = FMath::Max(0.f, G->Mood - .25f); G->bTired = AskId > 0; Say(*G, Line(*G, TEXT("faint"))); Y()->Tell(First(*G) + TEXT(" has fainted. That's enough for one night")); After(2.4f, [this] { Out(); }); return; }
	if (Turn >= 10) { G->bTired = AskId > 0; Say(*G, Line(*G, TEXT("shut"))); After(1.8f, [this] { Out(); }); } else After(1.8f, [this] { Ask(); });
}
/** The next thing they have: money first, then what they know. Scared: past the point where it means anything. */
void ADHKeep::Give(bool bScared)
{
	FDHGuest* G = Guest(AskId); Press -= .24f; auto On = [this](float T) { After(T, [this] { if (Turn >= 10) Out(); else Ask(); }); };
	if (!G->bCash) { G->bCash = true; if (G->Money <= 0) { Say(*G, Line(*G, TEXT("broke"))); On(1.8f); return; } Got |= 1; St()->Earn(G->Money); Say(*G, Line(*G, TEXT("give"))); Y()->Tell(FString::Printf(TEXT("$%d%s"), G->Money, G->Money < 100 ? TEXT(" in a shoe") : TEXT(", folded small"))); G->Money = 0; C()->Sound(TEXT("under_chime"), N()->Where(), .6f); On(2.4f); return; }
	if (G->bTold) { Say(*G, Line(*G, bScared ? TEXT("scared") : TEXT("shut"))); if (bScared) On(1.8f); else { Y()->Tell(TEXT("There is nothing left to get")); After(2.f, [this] { Out(); }); } return; }
	G->bTold = true; Got |= 2; if (AskId == -1) { Say(*G, TaleText.IsEmpty() ? Line(*G, TEXT("give")) : TaleText); After(3.2f, [this] { Out(); }); return; } const bool bLie = bScared || (G->bLiar && G->Trust < .45f); Say(*G, Line(*G, bLie ? TEXT("lie") : TEXT("give"))); const FDHTip T = Make(*G, bLie); Pin(T); Y()->Tell(T.Text + (bLie ? TEXT("  ") + First(*G) + TEXT(" ") + KindOf(G->Kind)->GetStringField(TEXT("tell")) : FString()), 8.f); UE_LOG(LogTemp, Display, TEXT("KEEP tip %s%s: %s"), *T.Sort, bLie ? TEXT(" (lie)") : TEXT(""), *T.Text); St()->Keep(); On(4.f);
}
void ADHKeep::Out()
{
	const int32 Id = AskId; AskId = 0; St()->Keep(); if (Id == -1) { if (Got & 2) { if (ADHPerson* P = TaleWho.Get()) P->Tags.Add(TEXT("told")); TaleWho = nullptr; Y()->Next(); } return; } Y()->Tell(Got & 2 ? TEXT("It's on the planning wall") : Got & 1 ? TEXT("Good for tonight") : TEXT("Nothing. Maybe tomorrow"));
}
void ADHKeep::Tale(ADHPerson* P, const FString& Text)
{
	if (TaleWho == P || Talking()) return; TaleWho = P; TaleText = Text; TaleGuest = File(P, TEXT("costa")); TaleGuest.Id = -1; TaleGuest.Name = TEXT("Costa's man"); TaleGuest.Nerve = .5f; TaleGuest.bLiar = false; TaleGuest.bCash = true; TaleGuest.Room = Chair; if (P->Car) P->StepOut(1.); if (N()->Body == P) N()->Body = nullptr; Settle(P, TaleGuest);
}
void ADHKeep::TaleWork(float) { ADHStory* Q = Y(); const bool bUp1 = High(N()->Where()); Q->Objective = Talking() ? TEXT("Find out where the vault is") : bUp1 ? TEXT("He's on the chair") : TEXT("Go upstairs. The stairs are through the back of the garage"); Q->bMarker = !Talking(); Q->Marker = bUp1 ? Mid(Chair) + FVector(0, 0, 100.) : H(1.1, 4.2, 1.); }
bool ADHKeep::TaleGo() { if (!TaleWho.IsValid() || Talking() || Y()->Sheet.Rows.Num()) return false; Later.Reset(); Begin(-1); return true; }
void ADHKeep::TaleStop() { if (AskId) { AskId = 0; Later.Reset(); } TaleWho = nullptr; }

// ------------------------------------------------------------------ who comes looking
void ADHKeep::Trouble(float Dt)
{
	UDHState* S = St(); int32 Many = 0; float Loud = 0.f; for (const FDHGuest& G : S->Guests) if (G.Room != ADHBus::Room) Many++; for (const FDHGuest& G : S->Guests) if (G.Room != ADHBus::Room) Loud += (G.Fed < .3f ? 2.4f : .8f) * (G.Room < 0 ? .3f : 1.f); S->Trouble = FMath::Clamp(S->Trouble + Dt * ((Loud * Quiet() + FMath::Max(0, Many - 2) * .5f) / 13000.f - (Many < 3 ? 1.f / 1800.f : 0.f)), 0.f, 1.f);
	if (S->Trouble < WARNING - .1f) bWarned = false; else if (S->Trouble >= WARNING && !bWarned) { bWarned = true; Y()->Tell(TEXT("They are watching the garage. Let some people go, or the police will come in"), 8.f); } if (!Many || !Y()->JobName.IsEmpty()) return;
	const bool bHere = FVector::Dist2D(N()->Where(), H(10., 14.)) < 9000.; PatrolCd -= Dt; if (S->Trouble > PATROL && PatrolCd <= 0.f && C()->Wanted == 0 && bHere) { PatrolCd = 90.f; C()->AddDriver(true, 40., 90.); Y()->Tell(TEXT("A patrol car is passing the yard, slowly")); } if (S->Trouble >= 1.f) Raid();
}
void ADHKeep::Visitors(float Dt)
{
	if (IsValid(Visitor)) { if (VisitT > 0.f) { VisitT -= Dt; if (VisitT <= 0.f) { VisitT = -1.f; St()->Trouble = FMath::Min(1.f, St()->Trouble + .08f); Y()->Tell(TEXT("Whoever was at the door has gone to find a policeman")); } } if (VisitT < 0.f || Visitor->Mood != ADHPerson::Wait) { if (Visitor->Mood == ADHPerson::Wait) { Visitor->Mood = ADHPerson::Walk; C()->Nearest(Visitor); } Visitor->bKeep = false; Visitor = nullptr; VisitT = 0.f; } return; }
	VisitCd -= Dt; if (VisitCd > 0.f || !St()->Guests.Num() || C()->Wanted > 0 || RaidT > 0.f || !Y()->JobName.IsEmpty() || FVector::Dist2D(N()->Where(), DoorOut) > 5000.) return; VisitCd = FMath::FRandRange(170.f, 300.f); const FDHGuest& G = St()->Guests[FMath::RandRange(0, St()->Guests.Num() - 1)]; Visitor = ADHPerson::Make(this, DoorOut, 90.f, FMath::RandRange(0, 6)); VisitT = 45.f; for (int32 I = 0; I < 3; I++) After(I * .3f, [this] { C()->Sound(TEXT("block_1"), DoorOut + FVector(-100., 170., 140.), 1.f, .7f); }); Y()->Say(TEXT("VISITOR"), Line(G, TEXT("asking")).Replace(TEXT("%s"), *First(G))); Y()->Tell(TEXT("Somebody is knocking at the garage door"));
}
static const double Up1[][3] = { { 16., 2., .03 }, { 12., 2.9, .03 }, { 3.4, 2.65, .03 }, { 1.1, 2.9, .03 }, { 1.1, 5., .03 }, { 1.1, 12.4, 4.56 }, { 1.1, 19., 4.56 }, { 9., 19., 4.56 }, { 19., 19., 4.56 } };
TArray<FVector> ADHKeep::Stairs() { TArray<FVector> L; for (const auto& Q : Up1) L.Add(H(Q[0], Q[1], Q[2])); return L; }
void ADHKeep::Raid()
{
	if (RaidT > 0.f) return; if (UDHPaper* Pp = UDHPaper::Get(this)) { Pp->Raids++; Pp->Snap(TEXT("raid")); } RaidT = .001f; bIn = bUpstairs = false; RamAt = 0.f; Squad.Reset(); Marches.Reset(); const FVector Me = N()->Where(); const bool bHere = FVector::Dist2D(Me, H(10., 14.)) < 9000.; if (InHouse(Me)) { Y()->Say(TEXT("RADIO"), TEXT("Units at the tow yard on Mercer. Going in.")); Y()->Tell(TEXT("A raid. They are at the yard door. Get out over the roof, or stop them on the stairs"), 9.f); } else Y()->Tell(bHere ? TEXT("The police are going into the garage") : TEXT("The police went through the garage")); UE_LOG(LogTemp, Display, TEXT("KEEP raid, %d inside"), Count());
	if (bHere) { for (int32 I = 0; I < 4; I++) { ADHPerson* P = ADHPerson::Make(this, FVector(2620. + (I % 2) * 80. - 40., -475. - I * 62., 8.), 90.f, 0, true); P->Hp = 80.f; Squad.Add(P); } struct FC2 { double X, V; }; for (const FC2& Q : { FC2{ 17., -36.2 }, FC2{ 27., -36. } }) if (ADHCar* V = C()->Spawn(TEXT("interceptor"), FVector2D(Q.X, Q.V), FVector2D(1, 0), true, FLinearColor::White)) { V->bKeep = true; V->bSiren = true; V->bLocked = true; Outside.Add(V); } }
}
void ADHKeep::RaidWork(float Dt)
{
	if (RaidT <= 0.f) return; UDHState* S = St(); const UDHPaper* Pp = UDHPaper::Get(this); const bool bOff = Pp && Pp->IsDown(), bDark = bOff || !ADHTown::Get(this)->bPower; const float Need = 16.f + 11.f * S->Level(TEXT("locks")) + 8.f * S->Level(TEXT("floods")) + (bOff ? 25.f : bDark ? 20.f : 0.f); RaidT += Dt; const FVector Door(2620., -390., 120.); ADHNick* Nk = N();
	if (RaidT < Need) { RamAt -= Dt; if (RamAt <= 0.f) { RamAt = 1.6f; C()->Sound(*FString::Printf(TEXT("crash_%d"), FMath::RandRange(0, 3)), Door, .7f, .6f); } }
	else if (!bIn) { bIn = true; for (ADHDoor* D : ADHTown::Get(this)->Doors) if (D && FVector::Dist2D(D->Middle(), Door) < 200.) { D->Locked.Reset(); D->Push(Door - FVector(0, 200., 0), 60.f); } int32 I = 0; for (const auto& W : Squad) if (ADHPerson* P = W.Get()) { FMarch& M = Marches.Add(P); M.Wait = I * .7f; for (const auto& Q : Up1) M.Way.Add(H(Q[0], Q[1], Q[2])); if (I % 2) { M.Way.SetNum(7); M.Way.Add(H(6.9, 11.7)); M.Way.Add(H(6.2, 7.4)); } I++; } if (InHouse(Nk->Where())) Y()->Wanted(FMath::Max(2, C()->Wanted)); }
	int32 Stand = 0, Hands = 0; for (const auto& W : Squad) if (ADHPerson* P = W.Get()) if (P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed) { Stand++; if (P->Mood == ADHPerson::Fight || P->Mood == ADHPerson::Chase) Hands++; }
	if (!bUpstairs && Squad.Num() && !Stand) { S->Trouble = FMath::Min(S->Trouble, .5f); Y()->Tell(Count() ? TEXT("That was all of them. Everybody stays where they are") : TEXT("That was all of them")); UE_LOG(LogTemp, Display, TEXT("KEEP raid beaten")); EndRaid(); return; }
	const float More = bDark ? 15.f : 0.f; if (!bUpstairs && RaidT > Need + 14.f + More && (RaidT > Need + 60.f + More || !Squad.Num() || Hands < Stand)) { bUpstairs = true; FreeAll(); } if (bUpstairs && (RaidT > Need + 40.f + More || !Squad.Num())) EndRaid();
}
void ADHKeep::March(float Dt)
{
	for (auto& K : Marches) { ADHPerson* P = K.Key.Get(); FMarch& M = K.Value; if (!P || P->Mood == ADHPerson::Down) continue; if (M.Wait > 0.f) { M.Wait -= Dt; continue; } const FVector Me = N()->Where(), At = P->GetActorLocation(); for (ADHDoor* D : ADHTown::Get(this)->Doors) if (D && D->Want < .5f && FVector::Dist(D->Middle(), At) < 170.) D->Push(At, 3.f);
		if (C()->Wanted > 0 && !N()->Car && FVector::Dist2D(Me, At) < 900. && FMath::Abs(Me.Z - At.Z) < 120.) { if (P->Mood != ADHPerson::Fight) { P->bCop = false; P->bFoe = true; P->Attack(N()); } continue; } if (P->Mood == ADHPerson::Fight && FVector::Dist(Me, At) > 1600.) P->Mood = ADHPerson::Wait; if (P->Mood == ADHPerson::Chase || P->Mood == ADHPerson::Walk) P->Mood = ADHPerson::Wait; if (!M.Way.Num() || P->Mood == ADHPerson::Fight) continue;
		M.Late += Dt; if (FVector::Dist2D(At, M.Way[0]) < 70.) { M.Way.RemoveAt(0); M.Late = 0.f; P->Mood = ADHPerson::Wait; if (!M.Way.Num()) continue; } if (M.Late > 6.f) { P->SetActorLocation(M.Way[0] + FVector(0, 0, 95.), false, nullptr, ETeleportType::TeleportPhysics); M.Late = 0.f; continue; } if (P->Mood == ADHPerson::Wait || !P->Goal.Equals(M.Way[0], 1.)) P->GoTo(M.Way[0], 3.6f); }
}
void ADHKeep::FreeAll()
{
	UDHState* S = St(); TArray<FString> L; for (const FDHGuest& G : S->Guests) { if (G.Room == ADHBus::Room) continue; L.Add(First(G)); if (ADHPerson* P = Body(G.Id)) { if (N()->Body == P) N()->Body = nullptr; P->Destroy(); } } for (const FDHGuest& G : S->Guests) if (G.Room != ADHBus::Room) { There.Remove(G.Id); if (Deal.Id == G.Id) CallOff(); } S->Guests.RemoveAll([](const FDHGuest& G) { return G.Room != ADHBus::Room; }); Lives.Reset(); S->Trouble = .15f; S->Keep(); if (L.Num()) Y()->Tell(TEXT("The police freed ") + (L.Num() > 3 ? FString::Printf(TEXT("%d people"), L.Num()) : FString::Join(L, TEXT(" and "))) + TEXT(". Everything else is still here"), 7.f); UE_LOG(LogTemp, Display, TEXT("KEEP raid freed %d"), L.Num());
}
void ADHKeep::EndRaid() { RaidT = 0.f; for (const auto& W : Squad) if (ADHPerson* P = W.Get()) { P->bKeep = false; if (P->Mood == ADHPerson::Wait || P->Mood == ADHPerson::Go) P->Destroy(); } Squad.Reset(); Marches.Reset(); for (ADHCar* V : Outside) if (IsValid(V)) { V->bKeep = false; V->bSiren = false; } Outside.Reset(); UDHGarage::Get(this)->Dress(); }

void ADHKeep::Tick(float Dt)
{
	Super::Tick(Dt); if (!Y() || !C() || !C()->Nick() || !St()) return; NoiseCd -= Dt; for (int32 I = 0; I < Later.Num(); I++) if ((Later[I].Key -= Dt) <= 0.f) { const TFunction<void()> Do = Later[I].Value; Later.RemoveAt(I--); Do(); if (I >= Later.Num()) break; }
	if (Talking()) if (ADHPerson* P = Body(AskId)) { const float Nr = FMath::Clamp(1.f - FMath::Abs(Past()) * 3.f, 0.f, 1.f); P->SetActorRotation(FRotator(0., -90. + FMath::Sin(GetWorld()->TimeSeconds * (1. + Nr * 9.)) * (2. + Nr * 2.), 0.)); }
	Live(Dt); if (Y()->Night > 0 || Y()->Phase != ADHStory::Play) return; RaidWork(Dt); March(Dt); if (!St()->bOwn) return; Trouble(Dt); Visitors(Dt); Meet(Dt); Pinned(Dt);
}
