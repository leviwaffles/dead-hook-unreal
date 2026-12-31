#include "DHBadge.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHGarage.h"
#include "DHKeep.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
static const TCHAR* Sergeants[] = { TEXT("Dooley"), TEXT("Marchetti"), TEXT("Brannigan"), TEXT("Okafor"), TEXT("Lundy"), TEXT("Pastore") };
static const TCHAR* Codes[] = { TEXT("Lantern"), TEXT("Maple"), TEXT("Harbor"), TEXT("Pigeon"), TEXT("Gravel"), TEXT("Thursday") };
static TSet<FString> Heard;
static int32 Tonight() { static const int32 N = FMath::RandRange(0, 5999); return N; }
FString FDHBadge::Sergeant() { return Sergeants[(Tonight() * 5 + 1) % 6]; }
FString FDHBadge::Word() { return Codes[(Tonight() / 6) % 6]; }
bool FDHBadge::Knows(const TCHAR* W) { return Heard.Contains(W); }
void FDHBadge::Learn(const TCHAR* W) { Heard.Add(W); }
FString FDHBadge::Say(bool bLie) { if (!bLie) { Learn(TEXT("sergeant")); Learn(TEXT("code")); } return FString::Printf(TEXT("Sergeant %s has the desk tonight, and the word is %s"), bLie ? Sergeants[FMath::RandRange(0, 5)] : *Sergeant(), bLie ? Codes[FMath::RandRange(0, 5)] : *Word()); }
FString FDHBadge::Quiz(bool bWord, int32 Not) { const FString R = bWord ? Word() : Sergeant(); TArray<FString> O; for (int32 I = 0; I < 6; I++) { const FString X = bWord ? Codes[I] : Sergeants[I]; if (X != R) O.Add(X); } return Not < 0 ? R : O[Not % O.Num()]; }

ADHBadge::ADHBadge() { PrimaryActorTick.bCanEverTick = true; }
ADHBadge* ADHBadge::Get(const UObject* On) { static TWeakObjectPtr<ADHBadge> L; UWorld* W = On ? On->GetWorld() : nullptr; if (!W) return nullptr; if (L.IsValid() && L->GetWorld() == W) return L.Get(); for (TActorIterator<ADHBadge> It(W); It; ++It) { L = *It; return *It; } return nullptr; }
ADHNick* ADHBadge::N() const { return C()->Nick(); } ADHCity* ADHBadge::C() const { return ADHCity::Get(this); } ADHStory* ADHBadge::Y() const { return ADHStory::Get(this); } UDHState* ADHBadge::St() const { return UDHState::Get(this); }
TSharedPtr<FJsonObject> ADHBadge::Book() { static TSharedPtr<FJsonObject> B; if (!B) { FString T; FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Data/badge.json"))); FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), B); if (!B) B = MakeShared<FJsonObject>(); } return B; }
FString ADHBadge::Any(const TCHAR* A, const TCHAR* K) const { const TArray<TSharedPtr<FJsonValue>>* L = nullptr; const TSharedPtr<FJsonObject>* O = nullptr; if (K ? !(Book()->TryGetObjectField(A, O) && (*O)->TryGetArrayField(K, L)) : !Book()->TryGetArrayField(A, L)) return FString(); return (*L)[FMath::RandRange(0, L->Num() - 1)]->AsString(); }
void ADHBadge::After(float T, TFunction<void()> Do) { Later.Emplace(T, Do); }
bool ADHBadge::Owned() const { const int32* V = St()->Prep.Find(TEXT("uniform")); const int32* W = St()->Prep.Find(TEXT("keepblue")); return (V && *V) || (W && *W); }
bool ADHBadge::Works() const { return N()->bBlue && Burnt <= 0.f && Y()->Night <= 0; }
ADHCar* ADHBadge::Wheels() const { ADHCar* V = N()->Car ? N()->Car.Get() : N()->LastCar.Get(); return IsValid(V) && V->bPolice ? V : nullptr; }
bool ADHBadge::Covers(float Much) { if (!Works() || C()->Wanted > 0 || Much > .62f) return false; Wonder(Much * .5f); return true; }
void ADHBadge::Wonder(float By) { Doubt = FMath::Clamp(Doubt + By, 0.f, 1.f); if (Doubt >= 1.f) Blow(); }
void ADHBadge::Blow() { if (!Works()) return; Burnt = 900.f; Doubt = 0.f; Y()->Say(TEXT("OFFICER"), Any(TEXT("cop"), TEXT("blow"))); Y()->Tell(TEXT("They know you're no cop. The uniform is no good for a while")); C()->Heat = FMath::Max(C()->Heat, 1.6f); C()->LastSeen = N()->Where(); if (Held.IsValid()) Let(false); UE_LOG(LogTemp, Display, TEXT("BADGE blown")); }
void ADHBadge::Quiz(ADHPerson* P)
{
	if (!Works() || Y()->Sheet.Rows.Num()) return; const bool bWord = FMath::RandBool(); const int32 Right = FMath::RandRange(0, 2), Off = FMath::RandRange(0, 4); int32 K = 0; const FString Qs = Any(TEXT("cop"), bWord ? TEXT("code") : TEXT("sergeant")); Y()->Say(TEXT("OFFICER"), Qs); FDHSheet Q; Q.Title = Qs; Q.bTalk = true; Q.Pick = Right; Q.Foot = FDHBadge::Knows(bWord ? TEXT("code") : TEXT("sergeant")) ? TEXT("You heard it on the radio: ") + FDHBadge::Quiz(bWord, -1) : FString(TEXT("The radio in a police car would have told you"));
	for (int32 I = 0; I < 3; I++) { const bool bR = I == Right; Q.Rows.Add({ FDHBadge::Quiz(bWord, bR ? -1 : Off + K++), TEXT(""), TEXT(""), true, [this, bR] { Y()->Say(TEXT("OFFICER"), Any(TEXT("cop"), bR ? TEXT("right") : TEXT("wrong"))); if (bR) Doubt = FMath::Max(0.f, Doubt - .25f); else Wonder(.45f); AskCd = 60.f; UE_LOG(LogTemp, Display, TEXT("BADGE quiz %s, doubt %.2f"), bR ? TEXT("right") : TEXT("wrong"), Doubt); } }); } Y()->Ask(Q); if (P) Quizzed.Add(P->GetUniqueID());
}

// ------------------------------------------------------------------ the side of the road
static TSharedPtr<FJsonObject> StopOf(const TSharedPtr<FJsonObject>& B, const FString& K) { const TSharedPtr<FJsonObject>* A = nullptr; const TSharedPtr<FJsonObject>* O = nullptr; return B->TryGetObjectField(TEXT("stops"), A) && (*A)->TryGetObjectField(K, O) ? *O : nullptr; }
void ADHBadge::Speak(const TCHAR* K) { if (const auto O = StopOf(Book(), Sort)) { FString T; if (O->TryGetStringField(K, T)) { ADHPerson* P = Man.Get(); Y()->Say(P && P->Woman() ? TEXT("DRIVER") : TEXT("DRIVER"), T); if (P) P->Voice(TEXT("talk")); } } }
void ADHBadge::Pull(ADHCar* V, const FString& Kind)
{
	ADHPerson* P = V ? V->Sitter.Get() : nullptr; if (!P || Held.IsValid()) return; Held = V; Man = P; Step = 0; Sort = Kind; if (Sort.IsEmpty()) { TArray<FString> Ks; const TSharedPtr<FJsonObject>* A = nullptr; if (Book()->TryGetObjectField(TEXT("stops"), A)) for (const auto& Q : (*A)->Values) { const FString K(Q.Key); if (!Seen.Contains(K) && Q.Value->AsObject()->GetBoolField(TEXT("w")) == P->Woman()) Ks.Add(K); } if (!Ks.Num()) { Seen.Reset(); Ks.Add(P->Woman() ? TEXT("nurse") : TEXT("late")); } Sort = Ks[FMath::RandRange(0, Ks.Num() - 1)]; } Seen.Add(Sort);
	for (FDHDriver& D : C()->Drivers) if (D.Car == V) { D.Halt = 240.f; D.bKeep = true; } if (ADHCar* W = Wheels()) { W->bLightsOn = true; W->bSiren = true; After(1.6f, [W = TWeakObjectPtr<ADHCar>(W)] { if (W.IsValid()) W->bSiren = false; }); } Y()->Tell(TEXT("They pull over. Get out and talk to the driver")); UE_LOG(LogTemp, Display, TEXT("BADGE pulls over %s, %s"), *V->Kind, *Sort);
}
void ADHBadge::Let(bool bRun) { ADHCar* V = Held.Get(); for (FDHDriver& D : C()->Drivers) if (D.Car == V) { D.Halt = 0.f; D.bKeep = false; if (bRun) { D.bRush = true; D.Panic = 40.f; D.Cruise = 19.; } } Held = nullptr; Man = nullptr; Step = 0; }
void ADHBadge::Menu()
{
	const auto O = StopOf(Book(), Sort); if (!O || !Held.IsValid()) return; if (Step == 0) { Step = 1; Speak(TEXT("say")); } FDHSheet Q; Q.Title = Held->Title.IsEmpty() ? ADHCar::NameOf(Held->Kind) : Held->Title; Q.bTalk = true; Q.Foot = Step & 2 ? O->GetStringField(TEXT("fact")) : TEXT("Both hands on the wheel. So far"); if (Step & 4) Q.Foot = TEXT("In the trunk: ") + O->GetStringField(TEXT("in")); auto Row = [&](const TCHAR* K, const TCHAR* L, const TCHAR* U, bool bOn = true) { const FString W = K; Q.Rows.Add({ L, TEXT(""), U, bOn, [this, W] { Choose(W); } }); };
	Row(TEXT("papers"), TEXT("License and registration"), TEXT(""), !(Step & 2)); Row(TEXT("trunk"), TEXT("Open the trunk"), TEXT(""), !(Step & 4)); Row(TEXT("bribe"), TEXT("\"We could forget about this\""), TEXT("They might have something on them")); Row(TEXT("go"), TEXT("Let them go"), TEXT("")); Row(TEXT("cuff"), TEXT("Take them along"), TEXT("Into the back of your car")); Q.Cancel = [this] { Choose(TEXT("go")); }; Y()->Ask(Q);
}
void ADHBadge::Choose(const FString& W)
{
	const auto O = StopOf(Book(), Sort); if (!O || !Held.IsValid()) return; const float Run = O->GetNumberField(TEXT("run")); UE_LOG(LogTemp, Display, TEXT("BADGE %s: %s"), *Sort, *W); if (W != TEXT("go") && W != TEXT("bribe") && !(Step & 8) && FMath::FRand() < Run) { Y()->Tell(TEXT("They floor it. There's something in that car worth running for")); Let(true); return; } Step |= 8; Speak(*W);
	if (W == TEXT("papers")) { Step |= 2; After(2.6f, [this] { Menu(); }); } else if (W == TEXT("trunk")) { Step |= 4; After(2.6f, [this] { Menu(); }); } else if (W == TEXT("bribe")) { const int32 P = FMath::RoundToInt(O->GetNumberField(TEXT("pay")) * (Step & 4 ? O->GetNumberField(TEXT("find")) : 1.) / 5.) * 5; if (P > 0) { St()->Earn(P); C()->Sound(TEXT("under_chime"), N()->Where(), .6f); Y()->Tell(FString::Printf(TEXT("$%d, folded into the license"), P)); St()->Keep(); } else Wonder(.12f); After(1.6f, [this] { Let(false); }); } else if (W == TEXT("go")) After(.6f, [this] { Let(false); });
	else if (W == TEXT("cuff")) { ADHPerson* P = Man.Get(); ADHCar* V = Held.Get(); ADHCar* M = Wheels(); if (!P || !V || !M || Taken.Num() >= 2) { Let(false); return; } V->Sitter = nullptr; P->Car = V; P->StepOut(-1.); P->bKeep = P->bTied = true; P->Mood = ADHPerson::Wait; Taken.Add(P); V->bLocked = false; for (int32 I = 0; I < C()->Drivers.Num(); I++) if (C()->Drivers[I].Car == V) { C()->Drivers.RemoveAt(I); break; } V->Throttle = 0.f; V->bHandbrake = true; V->bDriven = false; Held = nullptr; Man = nullptr; Step = 0; const FVector G = M->OnGround(FVector(M->Size.Y + .5, 0., .9)); P->GoTo(G, 1.7f); After(6.f, [this, P = TWeakObjectPtr<ADHPerson>(P), M = TWeakObjectPtr<ADHCar>(M)] { if (P.IsValid() && M.IsValid() && P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Held) { P->SitIn(M.Get(), 2 + FMath::Max(0, Taken.Num() - 1)); Y()->Tell(TEXT("In the back. The precinct pays by the head, or there is room at home")); UE_LOG(LogTemp, Display, TEXT("BADGE one in the back")); } }); }
}

// ------------------------------------------------------------------ every step
void ADHBadge::Offers(ADHNick* Nk, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	UDHState* S = St(); if (!S || !Y() || Y()->Night > 0 || Y()->Phase != ADHStory::Play) return; const FVector Me = Nk->Where(); const bool bFree = Y()->JobName.IsEmpty();
	if (!Nk->Car && !Nk->Carrying() && bFree) { const FVector Cl = UDHGarage::At(21.7, 1.3, 4.56); if (S->bOwn && Owned() && FVector::Dist(Me - FVector(0, 0, 90.), FDHOffer::To(Cl)) < 170.) E.Add({ Nk->bBlue ? TEXT("Hang the uniform up") : Burnt > 0.f ? TEXT("Wear the uniform. They know this one by now") : TEXT("Wear the uniform"), .5f, -.5, [this, Nk] { Nk->Dress(!Nk->bBlue); Doubt = 0.f; C()->Sound(TEXT("whoosh"), Nk->Where(), .6f); Y()->Tell(Nk->bBlue ? TEXT("It says Kowalski. In a police car nobody will look twice") : TEXT("Yourself again")); } }); const FVector La(66360., -1300., 90.); if (!Owned() && FVector::Dist2D(Me, FDHOffer::Flat(La)) < 250.) E.Add({ TEXT("Take a uniform out of the laundry"), 2.4f, -1., [this] { St()->Prep.Add(TEXT("uniform"), 1); St()->Keep(); C()->Crime(.5f, N()->Where(), TEXT("Somebody saw you at the laundry")); Y()->Tell(TEXT("It's clean. It nearly fits. It hangs in the closet upstairs")); } }); }
	if (!Works()) return; Taken.RemoveAll([](const TObjectPtr<ADHPerson>& P) { return !IsValid(P) || P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Stowed; });
	if (ADHCar* V = Nk->Car)
	{
		if (!V->bPolice) return; if (Taken.Num() && FMath::Abs(V->Speed) < 1.f) { ADHPerson* P = Taken[0]; if (FVector::Dist2D(Me, FDHOffer::Any(FVector(66000., -2000., 0.))) < 3800.) E.Add({ TEXT("Hand them over at the desk"), .8f, -3., [this, P] { const int32 M = FMath::RandRange(8, 16) * 10; Taken.Remove(P); if (P->Car) P->Car->Riders.Remove(P); P->Destroy(); St()->Earn(M); St()->Keep(); Wonder(.15f); C()->Sound(TEXT("under_chime"), N()->Where(), .6f); Y()->Tell(FString::Printf(TEXT("The desk doesn't look up. $%d for the paperwork"), M)); } }); else if (S->bOwn && FVector::Dist2D(Me, FDHOffer::Any(FVector(1800., -1200., 0.))) < 3000.) E.Add({ TEXT("Put them in a room upstairs"), 1.2f, -3., [this, P] { Taken.Remove(P); ADHKeep* K = ADHKeep::Get(this); if (P->Car) P->StepOut(1.); P->bTied = false; bool bIn = false; for (int32 I = 0; K && I < 13 && !bIn; I++) bIn = K->Put(P, I); if (!bIn) { P->Mood = ADHPerson::Walk; P->bKeep = false; Y()->Tell(TEXT("No room upstairs. They walk home")); } } }); }
		if (!Held.IsValid() && C()->Wanted == 0) { ADHCar* B = nullptr; double Bd = 2300.; for (const FDHDriver& D : C()->Drivers) if (D.Car.IsValid() && !D.bUnit && D.Car->Sitter && !D.bKeep) { const FVector O = D.Car->GetActorLocation() - V->GetActorLocation(); if ((O.GetSafeNormal() | V->GetActorForwardVector()) > .8 && O.Size() < Bd && (D.Car->GetActorForwardVector() | V->GetActorForwardVector()) > .6) { Bd = O.Size(); B = D.Car.Get(); } } if (B && Taken.Num() < 2) F.Add({ TEXT("Pull them over"), 0.f, -2., [this, B] { Pull(B); } }); } else if (C()->Wanted == 1 && SendCd <= 0.f) F.Add({ TEXT("Tell the radio it was somebody else"), .8f, -2., [this] { SendCd = 90.f; if (FMath::FRand() < .65f) { C()->Heat = 0.f; Y()->Tell(TEXT("\"Suspect is on foot, heading for the river.\" They all go to the river")); } else { Wonder(.35f); Y()->Tell(TEXT("Somebody on the radio asks who this is")); } } }); return;
	}
	if (Held.IsValid()) { if (FVector::Dist2D(Me, FDHOffer::To(Held->GetActorLocation())) < 330. && !Y()->Sheet.Rows.Num() && !Later.Num()) E.Add({ TEXT("Talk to the driver"), 0.f, -4., [this] { Menu(); } }); return; }
	if (FootCd > 0.f || Nk->Carrying()) return; for (ADHPerson* P : C()->People) if (IsValid(P) && !P->bCop && P->Mood == ADHPerson::Walk && !P->Car && FVector::Dist(FDHOffer::To(P->GetActorLocation()), Me) < 260.)
	{
		F.Add({ TEXT("Tell them to move along"), 0.f, 1.5, [this] { FootCd = 3.f; Y()->Say(TEXT("NICK"), Any(TEXT("move"), nullptr)); After(1.6f, [this] { Y()->Say(TEXT("SOMEBODY"), Any(TEXT("walk"), TEXT("leave"))); const FVector M = N()->Where(); for (ADHPerson* O : C()->People) if (IsValid(O) && !O->bCop && O->Mood == ADHPerson::Walk && FVector::Dist(O->GetActorLocation(), M) < 1200.) O->Scare(M, 3.f); }); } }); if (Asked.Contains(P->GetUniqueID())) break;
		E.Add({ TEXT("Ask them something"), 0.f, 1.5, [this, P] { FootCd = 4.f; Asked.Add(P->GetUniqueID()); P->Pause = 4.f; Y()->Say(TEXT("SOMEBODY"), Any(TEXT("walk"), TEXT("greet"))); After(2.2f, [this] { const bool bTip = FMath::FRand() < .45f; Y()->Say(TEXT("SOMEBODY"), Any(TEXT("walk"), bTip ? TEXT("spot") : TEXT("answer"))); if (bTip && ADHKeep::Get(this)) { const FString T = ADHKeep::Get(this)->Heard(); if (!T.IsEmpty()) Y()->Tell(T + TEXT("  It's on the planning wall"), 7.f); } }); } }); break;
	}
}
void ADHBadge::Tick(float Dt)
{
	Super::Tick(Dt); if (!C() || !C()->Nick() || !Y() || !St()) return; for (int32 I = 0; I < Later.Num(); I++) if ((Later[I].Key -= Dt) <= 0.f) { const TFunction<void()> Do = Later[I].Value; Later.RemoveAt(I--); Do(); } Burnt = FMath::Max(0.f, Burnt - Dt); FootCd -= Dt; SendCd -= Dt; AskCd -= Dt; ADHNick* Nk = N();
	if (Held.IsValid() && (FVector::Dist2D(Held->GetActorLocation(), Nk->Where()) > 6500. || C()->Wanted > 1)) Let(false); if (!Works()) { Doubt = 0.f; return; }
	if (Nk->Car && Nk->Car->bPolice) { Radio += Dt; if (Radio > 14.f) { Radio = -60.f; const bool bWord = FDHBadge::Knows(TEXT("sergeant")); const FString K = bWord ? FDHBadge::Word() : FDHBadge::Sergeant(); const TSharedPtr<FJsonObject>* R = nullptr; FString T; if (Book()->TryGetObjectField(TEXT("radio"), R) && (*R)->TryGetStringField(K, T)) Y()->Say(TEXT("RADIO"), T); FDHBadge::Learn(bWord ? TEXT("code") : TEXT("sergeant")); } }
	Look -= Dt; if (Look > 0.f) return; Look = .25f; ADHPerson* B = nullptr; double D = 2400.; if (C()->Wanted == 0) for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bCop && It->Mood != ADHPerson::Down && It->Mood != ADHPerson::Stowed) { const double X = FVector::Dist(It->GetActorLocation(), Nk->Where()); if (X < D && C()->Sees(It->GetActorLocation(), 24.)) { D = X; B = *It; } }
	if (!B) { Doubt = FMath::Max(0.f, Doubt - .02f * Look); return; } const float Was = Doubt; float R = D < 700. ? .030f : D < 1400. ? .011f : .003f; R *= Nk->Car ? (Nk->Car->bPolice ? .45f : 1.4f) : Nk->GetVelocityNow() > 3.f ? 2.f : 1.f; Wonder(R * Look); if (Was < .35f && Doubt >= .35f) Y()->Tell(TEXT("One of them keeps looking at you")); if (Was < .7f && Doubt >= .7f) Y()->Tell(TEXT("They don't know your face. Leave, slowly")); if (D < 520. && AskCd <= 0.f && !Quizzed.Contains(B->GetUniqueID()) && FMath::Abs(Nk->GetVelocityNow()) < 4.f && Y()->JobName.IsEmpty()) { AskCd = 45.f; if (FMath::FRand() < .5f) Quiz(B); else Y()->Say(TEXT("OFFICER"), Any(TEXT("cop"), TEXT("wave"))); }
}
