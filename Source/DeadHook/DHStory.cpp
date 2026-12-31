#include "DHStory.h"
#include "DHBin.h"
#include "DHPaper.h"
#include "DHNet.h"
#include "DHBank.h"
#include "DHKeep.h"
#include "DHGarage.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHThing.h"
#include "DHTow.h"
#include "DHTown.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWave.h"

using FArr = TArray<TSharedPtr<FJsonValue>>;
static double Gap(const FVector& A, const FVector& B) { return FVector::Dist2D(A, B) * .01; }
static const FArr* List(const FDHJson& O, const TCHAR* K) { const FArr* A = nullptr; if (O) O->TryGetArrayField(K, A); return A; }
static FDHJson Obj(const FDHJson& O, const TCHAR* K) { const FDHJson* A = nullptr; return O && O->TryGetObjectField(K, A) ? *A : nullptr; }
static FLinearColor Tone(const FDHJson& O, const TCHAR* K, FLinearColor Else) { const FDHJson C = Obj(O, K); const FArr* A = List(C, TEXT("c")); return A ? FLinearColor::FromSRGBColor(FLinearColor((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber()).ToFColor(false)) : Else; }
FVector ADHStory::Spot(const FDHJson& O, const TCHAR* K) { const TSharedPtr<FJsonValue> V = O ? O->TryGetField(FString(K)) : nullptr; return ADHStory::Vec(V); }
FVector ADHStory::Vec(const TSharedPtr<FJsonValue>& V) { const FDHJson* O; const FArr* A = nullptr; if (V && V->TryGetObject(O)) A = List(*O, TEXT("v")); return A ? FVector((*A)[0]->AsNumber(), (*A)[2]->AsNumber(), (*A)[1]->AsNumber()) * 100. : FVector(0); }
FDHJson ADHStory::Js(const FString& T) { FDHJson O; if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), O)) UE_LOG(LogTemp, Error, TEXT("Bad step: %s"), *T); return O; }
double ADHStory::Num(const FDHJson& O, const TCHAR* K, double Else) { double V = Else; if (O) O->TryGetNumberField(K, V); return V; }
FString ADHStory::Str(const FDHJson& O, const TCHAR* K) { FString V; if (O) O->TryGetStringField(K, V); return V; }
bool ADHStory::Yes(const FDHJson& O, const TCHAR* K) { bool V = false; return O && O->TryGetBoolField(K, V) && V; }
TArray<FString> ADHStory::Names(const FDHJson& O, const TCHAR* K) { TArray<FString> R; if (const FArr* A = List(O, K)) { for (const auto& V : *A) { FString T; if (V->TryGetString(T)) R.Add(T); } } else { const FString T = Str(O, K); if (!T.IsEmpty()) R.Add(T); } return R; }

ADHStory::ADHStory() { PrimaryActorTick.bCanEverTick = true; }
ADHStory* ADHStory::Get(const UObject* On) { for (TActorIterator<ADHStory> It(On->GetWorld()); It; ++It) return *It; return nullptr; }
FString ADHStory::Doing() const { return S ? Str(S, TEXT("do")) : FString(); }
ADHPerson* ADHStory::Man(const FString& Id) { const auto* P = Folk.Find(Id); return P && IsValid(*P) ? P->Get() : nullptr; }
ADHCar* ADHStory::CarOf(const FString& Id) { ADHCity* C = ADHCity::Get(this); if (Id == TEXT("tow")) return C->Truck; if (Id == TEXT("any")) return C->Nick()->Car; const auto* P = Cars.Find(Id); return P && IsValid(*P) ? P->Get() : nullptr; }
ADHCar* ADHStory::Mine() const { return ADHCity::Get(this)->Nick()->Car; }
void ADHStory::Wanted(int32 N) { ADHCity* C = ADHCity::Get(this); C->Heat = N <= 0 ? 0.f : FMath::Max(C->Heat, N == 1 ? .95f : N == 2 ? 1.9f : 2.9f); if (N <= 0) C->Wanted = 0; else C->LastSeen = C->Nick()->Where(); }

// ---- words -----------------------------------------------------------------------------------------------------------
void ADHStory::Say(const FString& Who, const FString& Text) { Lines.Add({ Who, Text }); }
void ADHStory::Say(const FDHJson& From, const TCHAR* Field)
{
	const FArr* A = List(From, Field); if (!A) return; const FArr* First; if (A->Num() == 2 && !(*A)[0]->TryGetArray(First)) { Say((*A)[0]->AsString(), (*A)[1]->AsString()); return; } // one line alone
	for (const auto& V : *A) { const FArr* L; if (V->TryGetArray(L) && L->Num() > 1) Say((*L)[0]->AsString(), (*L)[1]->AsString()); }
}
void ADHStory::Speak(float Dt)
{
	LineFor -= Dt; if (LineFor > 0.f) return; if (!Lines.Num()) { Now = FDHLine(); return; } Now = Lines[0]; Lines.RemoveAt(0); LineFor = 1.1f + Now.Text.Len() * .052f; if (bAuto) { LineFor = .02f; return; }
	const FString Key = Now.Who + TEXT("|") + Now.Text; const FTCHARToUTF8 U(*Key); const FString H = FMD5::HashBytes(reinterpret_cast<const uint8*>(U.Get()), U.Length()).Left(12); UDHState* Q = UDHState::Get(this);
	if (USoundWave* W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Voice/V_%s.V_%s"), *H, *H), nullptr, LOAD_NoWarn | LOAD_Quiet)) { if (Voice) Voice->Stop(); Voice = UGameplayStatics::SpawnSound2D(this, W, Q ? Q->Speech : 1.f); LineFor = W->GetDuration() + .28f; }
}

// ---- a night begins --------------------------------------------------------------------------------------------------
void ADHStory::Foe(const FString& Id, const FVector& At, const FDHJson& O)
{
	static const TCHAR* L[] = { TEXT("jacket"), TEXT("brown"), TEXT("coat"), TEXT("denim"), TEXT("worker") }; const FString Lk = Id == TEXT("danny") || Id == TEXT("dan") ? FString(TEXT("denim")) : List(O, TEXT("look")) ? (*List(O, TEXT("look")))[0]->AsString() : FString(L[FMath::Abs(int32(GetTypeHash(Id))) % 5]); ADHPerson* P = ADHPerson::Make(this, At + FVector(0, 0, 5.), 0.f, ADHPerson::LookOf(Lk)); P->bFoe = true; P->Hp = Num(O, TEXT("hp"), 70.); P->Might = Num(O, TEXT("might"), .8); P->bArmed = Yes(O, TEXT("armed")); P->Who = Id; Folk.Add(Id, P); Foes.Add(P);
}
void ADHStory::Setup(const FDHJson& N)
{
	ADHCity* City = ADHCity::Get(this); if (const FDHJson C = Obj(N, TEXT("cars"))) for (const auto& K : C->Values)
	{
		const FDHJson Q = K.Value->AsObject(), Op = Obj(Q, TEXT("opts")), T = Obj(Q, TEXT("at")); const FArr* A = List(T, TEXT("t")); if (!A) continue; const FVector P = FVector((*A)[9]->AsNumber(), (*A)[11]->AsNumber(), 0.); const FVector2D Way(-(*A)[2]->AsNumber() * 0. - (*A)[6]->AsNumber(), -(*A)[8]->AsNumber());
		for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != City->Truck && !It->Sitter && FVector::Dist2D(It->GetActorLocation(), P * 100.) < 560.) It->Destroy();
		const FLinearColor Col = Tone(Q, TEXT("color"), FLinearColor(.05f, .05f, .06f)); ADHCar* V = City->Spawn(Str(Q, TEXT("kind")), FVector2D(P.X, P.Y), Way.GetSafeNormal(), Yes(Op, TEXT("police")), Col); V->bKeep = true; V->StoryId = FString(K.Key); V->bLocked = !Yes(Op, TEXT("open")); V->bAlarm = Yes(Op, TEXT("alarm")); Cars.Add(FString(K.Key), V);
		if (const FArr* D = List(Q, TEXT("driver"))) { ADHPerson* O = ADHPerson::Make(this, P * 100., 0.f, ADHPerson::LookOf((*D)[0]->AsString())); O->Who = FString(K.Key); O->Sit(V); Folk.Add(TEXT("driver:") + FString(K.Key), O); }
	}
	if (Night == 1) { ADHCar* V = City->Spawn(TEXT("coupe"), FVector2D(-29., 35.25), FVector2D(-1, 0), false, FLinearColor(.13f, .008f, .012f)); V->bKeep = V->bAlarm = true; V->StoryId = TEXT("mark"); Cars.Add(TEXT("mark"), V); }
	if (const FDHJson C = Obj(N, TEXT("people"))) for (const auto& K : C->Values)
	{
		const FDHJson Q = K.Value->AsObject(); const FArr* L = List(Q, TEXT("look")); const FString Lk = L ? (*L)[0]->AsString() : Yes(Q, TEXT("woman")) ? FString(TEXT("woman")) : FString(TEXT("denim")); FVector P = Spot(Q); ADHPerson* O = ADHPerson::Make(this, P, 90.f - FMath::RadiansToDegrees(Num(Q, TEXT("yaw"))) - 180.f, ADHPerson::LookOf(Lk)); O->Who = FString(K.Key); Folk.Add(FString(K.Key), O); const TArray<FString> In3 = Names(Q, TEXT("in")); const FString In2 = In3.Num() ? In3[0] : FString();
		if (!In2.IsEmpty()) if (ADHCar* V = CarOf(In2)) { O->Pick(V->GetRootComponent()); O->Stow(V); O->bDeadNow = false; } if (Yes(Q, TEXT("out"))) { O->Mood = ADHPerson::Wait; O->KnockDown(FVector(0), false); }
	}
	if (const FDHJson C = Obj(N, TEXT("goods"))) for (const auto& K : C->Values)
	{
		const FDHJson Q = K.Value->AsObject(); const int32 M = FMath::Max(1, int32(Num(Q, TEXT("n"), 1.))); const FArr* Ats = List(Q, TEXT("ats")); const TArray<FString> In3 = Names(Q, TEXT("in")); const FString In2 = In3.Num() ? In3[0] : FString(); const TArray<FString> Many = Names(Q, TEXT("names"));
		for (int32 I = 0; I < M; I++)
		{
			FVector P = Ats && Ats->IsValidIndex(I) ? Vec((*Ats)[I]) : Spot(Q) + FVector((I % 3) * 62., (I / 3) * 62., 0.); ADHThing* T = ADHThing::Make(this, Str(Q, TEXT("id")), Many.IsValidIndex(I) ? Many[I] : Str(Q, TEXT("name")), P + FVector(0, 0, 25.)); T->Goods = FString(K.Key); Goods.Add(M == 1 ? FString(K.Key) : FString::Printf(TEXT("%s#%d"), *FString(K.Key), I), T); if (!In2.IsEmpty()) if (ADHCar* V = CarOf(In2)) T->Stow(V);
		}
	}
}
void ADHStory::Begin(int32 Which, int32 From)
{
	ADHTown* Town = ADHTown::Get(this); ADHCity* City = ADHCity::Get(this); Night = Which; bAuto = FParse::Param(FCommandLine::Get(), TEXT("Auto")); Steps.Reset(); S = nullptr; City->Night = Night; Objective.Reset(); bMarker = false; if (Which <= 0) { Phase = Play; Title = TEXT("Free Roam"); FString J; if (FParse::Value(FCommandLine::Get(), TEXT("Job="), J)) JobAsk = J; return; }
	const FArr* N = List(Town->Book, TEXT("nights")); if (!N || !N->IsValidIndex(Which - 1)) { Phase = Play; return; } Book = (*N)[Which - 1]->AsObject(); Setup(Book); for (const auto& V : Book->GetArrayField(TEXT("steps"))) { const FDHJson O = V->AsObject(); if (Str(O, TEXT("do")) == TEXT("crime")) Expand(O, Steps); else Steps.Add(O); }
	const FDHJson L = Obj(Book, TEXT("list")); Title = Str(L, TEXT("title")); bHouse = Yes(L, TEXT("house")); Phase = Card; PhaseFor = bAuto ? .1f : 5.f; Index = -1; const FString We = Str(L, TEXT("weather")); City->bDry = We == TEXT("after") || We == TEXT("dry"); if (From > 0 && Steps.IsValidIndex(From)) { Restore(Steps[From]); Enter(From); } else { City->Nick()->Put(FVector(560., -2800., 100.), 90.f); Enter(0); }
}
/** Back to the last good moment: Nick, his car and what was in it. */
void ADHStory::Restore(const FDHJson& St)
{
	ADHCity* City = ADHCity::Get(this); ADHNick* N = City->Nick(); const FDHJson C = Obj(St, TEXT("cp")); FVector P(560., -2800., 100.); double Yaw = 90.; if (C) { if (C->HasField(TEXT("at"))) P = Spot(C) + FVector(0, 0, 100.); if (C->HasField(TEXT("yaw"))) Yaw = 270. - FMath::RadiansToDegrees(Num(C, TEXT("yaw"))); } N->Put(P, Yaw);
	const FString In2 = Str(C, TEXT("in")), Near = Str(C, TEXT("near")); ADHCar* V = CarOf(In2.IsEmpty() ? Near : In2); if (V) { V->bStolen = true; V->bLocked = false; if (const FArr* To = List(C, TEXT("to"))) { const FVector G = Vec((*To)[0]); static const FVector W[] = { FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0) }; V->Place(FVector(G.X, G.Y, 5.), W[int32((*To)[1]->AsNumber()) & 3]); } if (!In2.IsEmpty()) N->GetIn(V); }
	const FString Hk = Str(C, TEXT("hooked")); if (!Hk.IsEmpty() && City->Truck && City->Truck->Gear) if (ADHCar* L = CarOf(Hk)) { if (N->Car != City->Truck) { if (N->Car) N->GetOut(true); N->GetIn(City->Truck); } const FVector B = City->Truck->GetActorLocation() - City->Truck->GetActorForwardVector() * 750.; L->Place(FVector(B.X, B.Y, 5.), City->Truck->GetActorForwardVector()); City->Truck->Gear->Attach(L, -1.f); }
	for (const FString& X : Names(C, TEXT("folk"))) if (ADHPerson* F = Man(X)) F->SetActorLocation(P + FVector(130., 60., 0.)); Wanted(int32(Num(C, TEXT("wanted")))); if (N->Car && Yes(C, TEXT("danny"))) if (ADHPerson* D = Man(TEXT("danny"))) { D->SitIn(N->Car, 1); Mate = D; }
}

// ---- one step --------------------------------------------------------------------------------------------------------
TArray<FVector2D> ADHStory::Stops(const FDHJson& St) const { TArray<FVector2D> R; if (const FArr* A = List(St, TEXT("stops")) ? List(St, TEXT("stops")) : List(St, TEXT("gates"))) for (const auto& V : *A) { const FArr& C = V->AsArray(); R.Add(ADHCity::Crossing(int32(C[0]->AsNumber()), int32(C[1]->AsNumber()))); } return R; }
void ADHStory::Runner(ADHCar* C, const TArray<FVector2D>& Route, float Top, bool bLoop, bool bRush)
{
	if (!C) return; ADHCity* City = ADHCity::Get(this); if (!C->Sitter) { ADHPerson* P = ADHPerson::Make(this, C->GetActorLocation(), 0.f, 4); P->Sit(C); Folk.Add(TEXT("driver:") + C->StoryId, P); } City->Drivers.RemoveAll([&](const FDHDriver& D) { return D.Car == C; });
	FDHDriver& D = City->Drivers.AddDefaulted_GetRef(); D.Car = C; const FVector F = C->GetActorForwardVector(); D.H = FMath::Abs(F.X) > FMath::Abs(F.Y) ? FVector2D(FMath::Sign(F.X), 0) : FVector2D(0, FMath::Sign(F.Y)); D.Cruise = Top; D.Route = Route; D.bLoop = bLoop; D.bRush = bRush; D.bKeep = true;
}
void ADHStory::Crew(const FString& Kind, FLinearColor Colour, const FString& Who, const FString& Text)
{
	ADHCity* City = ADHCity::Get(this); if (!City->AddDriver(false, 45., 110.)) return; FDHDriver& D = City->Drivers.Last(); ADHCar* C = D.Car.Get(); C->Paint = Colour; D.bHunter = true; D.bKeep = true; if (ADHPerson* P = C->Sitter) { P->bFoe = P->bKeep = true; P->Hp = 65.f; P->Might = .8f; } if (!Text.IsEmpty()) Say(Who, Text); City->Sound(TEXT("horn"), C->GetActorLocation(), .8f);
}
void ADHStory::Enter(int32 I)
{
	Index = I; if (!Steps.IsValidIndex(I)) { Finish(); return; } S = Steps[I]; UE_LOG(LogTemp, Display, TEXT("STORY night %d step %d of %d %s %s"), Night, I, Steps.Num(), *Doing(), *Str(S, TEXT("text"))); ADHCity* City = ADHCity::Get(this); ADHNick* N = City->Nick(); In = 0.; Gone = 0.f; WasAt = N->Where(); Fired.Reset(); Every.Init(0.f, 16); Trouble = Held = HeldFor = 0.f; bHalf = bWarned = false; Bar = -1.f; BarName.Reset(); Wave = 0; Foes.Reset(); AutoWait = 0.f; AutoAt = 0; GateAt = 0; RivalAt = 0; PlateFrom.Reset(); Extra.Reset();
	const FString K = Doing(), T = Str(S, TEXT("text")); if (!T.IsEmpty() || K == TEXT("lose")) Objective = T.IsEmpty() ? FString(TEXT("Lose the police")) : T; Tip = Str(S, TEXT("tip")); if (Tip.IsEmpty()) Tip = Str(S, TEXT("hint")); if (S->HasField(TEXT("clock"))) Clock = Num(S, TEXT("clock")); else if (K != TEXT("load")) Clock = -1.f; if (S->HasField(TEXT("wanted")) && K != TEXT("steal")) Wanted(int32(Num(S, TEXT("wanted")))); Say(S, TEXT("begin")); if (UDHState* Q = UDHState::Get(this)) if (S->HasField(TEXT("cp")) || I == 0) Q->Checkpoint = I;
	if (S->HasField(TEXT("prize")) && !Cars.Contains(TEXT("prize"))) { const FVector P = Spot(S, TEXT("prize_at")); ADHCar* V = City->Spawn(Str(S, TEXT("prize")), FVector2D(P.X, P.Y) * .01, FVector2D(1, 0), false, Tone(S, TEXT("color"), FLinearColor(.09f, .1f, .11f))); V->bKeep = true; V->StoryId = TEXT("prize"); Cars.Add(TEXT("prize"), V); }
	if (const FArr* Sc = List(S, TEXT("scam"))) for (int32 J = 0; J < Sc->Num(); J++) { const FArr& Q = (*Sc)[J]->AsArray(); const FArr* A = List(Q[0]->AsObject(), TEXT("t")); if (!A) continue; FDHJson X = MakeShared<FJsonObject>(); X->SetField(TEXT("c"), Q[2]); ADHCar* V = City->Spawn(Q[1]->AsString(), FVector2D((*A)[9]->AsNumber(), (*A)[11]->AsNumber()), FVector2D(-(*A)[6]->AsNumber(), -(*A)[8]->AsNumber()), false, Tone(X, TEXT("c"), FLinearColor(.1f, .1f, .1f))); V->bKeep = true; Cars.Add(FString::Printf(TEXT("scam%d"), J), V); }
	for (int32 J = 0; J < int32(Num(S, TEXT("make_bags"))); J++) { ADHThing* Bg = ADHThing::Make(this, TEXT("bag"), TEXT("bag of money"), FVector(38000. + (J % 3 - 1) * 130., -1900. + (J / 3) * 110., 60.)); Bg->Goods = TEXT("money"); Goods.Add(FString::Printf(TEXT("money#%d"), J), Bg); }
	ADHCar* C = CarOf(Str(S, TEXT("car")));
	if (K == TEXT("call")) { Objective = TEXT("Answer the payphone"); Ring = City->Loop(TEXT("phone_ring"), City->GetRootComponent(), 9000.f); if (Ring) { Ring->SetUsingAbsoluteLocation(true); Ring->SetWorldLocation(FVector(560., -3120., 140.)); } }
	else if (K == TEXT("end")) { Objective.Reset(); bMarker = false; Phase = Ending; Say(S, TEXT("lines")); }
	else if (K == TEXT("talk")) Say(S, TEXT("lines"));
	else if (K == TEXT("beat")) { if (const FArr* A = List(S, TEXT("who"))) for (const auto& V : *A) { const FArr& Q = V->AsArray(); const FDHJson* Oq = nullptr; if (Q.Num() > 1) Q[1]->TryGetObject(Oq); const FDHJson O = Oq ? *Oq : FDHJson(MakeShared<FJsonObject>()); FVector P = Vec(Q[0]); if (S->HasField(TEXT("near_me")) || P.IsZero()) P = N->Where() + FVector(FMath::FRandRange(300., 600.) * (FMath::RandBool() ? 1. : -1.), FMath::FRandRange(-400., 400.), -90.); { FString Nm = Str(O, TEXT("name")); if (Nm.IsEmpty()) Nm = FString::Printf(TEXT("thug%d"), Foes.Num()); Foe(Nm, P, O); } } }
	else if (K == TEXT("tail") || K == TEXT("snatch")) Runner(C, Stops(S), Num(S, TEXT("top"), 9.), K == TEXT("snatch"), K == TEXT("snatch"));
	else if (K == TEXT("race")) Runner(C, Stops(S), Num(S, TEXT("top"), 16.) * .82, false, true);
	else if (K == TEXT("ram") || K == TEXT("catch")) { if (C) { TArray<FVector2D> R; const FVector2D A = FVector2D(C->GetActorLocation()) * .01; for (int32 J = 0; J < 9; J++) R.Add(ADHCity::Crossing(FMath::RoundToInt(A.X / 132.) + (J * 2) % 5 - 2, FMath::RoundToInt(A.Y / 80.) + (J * 3) % 5 - 2)); Runner(C, R, Num(S, TEXT("top"), 14.) * .85, true, true); } else { const FString Wh = Str(S, TEXT("who")); if (const TObjectPtr<ADHCar>* Hs = Cars.Find(Wh)) if (IsValid(*Hs) && (*Hs)->Sitter) { ADHPerson* Dr = (*Hs)->Sitter; if (TObjectPtr<ADHPerson>* Od = Folk.Find(Wh)) if (IsValid(*Od) && *Od != Dr) (*Od)->Destroy(); Dr->Who = Wh; Dr->bKeep = true; Folk.Add(Wh, Dr); } if (ADHPerson* P = Man(Wh)) { if (P->Car) P->StepOut(-1.); P->GoTo(P->GetActorLocation() + (P->GetActorLocation() - N->Where()).GetSafeNormal2D() * 4000., 4.2f); } } }
	else if (K == TEXT("convoy")) { const TArray<FVector2D> R = Stops(S); Runner(CarOf(Str(S, TEXT("lead"))), R, Num(S, TEXT("top"), 10.), true, true); for (const FString& X : Names(S, TEXT("cars"))) Runner(CarOf(X), R, Num(S, TEXT("top"), 10.), true, true); }
	else if (K == TEXT("board")) { Mate = Man(Str(S, TEXT("who"))); if (Mate && Mate->Mood == ADHPerson::Down) Mate->WakeUp(Mate->Lying()); }
	else if (K == TEXT("follow")) { if (ADHPerson* P = Man(Str(S, TEXT("who")))) if (P->Car) P->StepOut(-1.); }
	else if (K == TEXT("escort")) { Bar = 1.f; BarName = Str(S, TEXT("bar")); }
	else if (K == TEXT("defend")) { Bar = 1.f; BarName = Str(S, TEXT("bar")); }
	else if (K == TEXT("price")) Price();
	else if (K == TEXT("work")) { const FString Sp = Str(S, TEXT("start")); if (!Sp.IsEmpty()) Special(Sp, S); }
	if (K == TEXT("bank")) if (ADHBank* Bk = ADHBank::Get(this)) Bk->Start(Str(S, TEXT("part")));
	for (const FString& B : Names(S, TEXT("bring"))) if (ADHPerson* P = Man(B)) { const FVector At = S->HasField(TEXT("at")) ? Spot(S) : N->Where(); if (Gap(P->GetActorLocation(), At) > 40.) { if (P->Car) P->StepOut(1.); if (P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Stowed) P->WakeUp(At + FVector(220., 160., 0.)); else P->SetActorLocation(At + FVector(220., 160., 100.)); P->Mood = ADHPerson::Wait; } }
}
void ADHStory::Next() { if (!S) return; Say(S, TEXT("end")); Clock = -1.f; if (Ring) { Ring->Stop(); Ring = nullptr; } const FString Ev = Str(S, TEXT("event")); if (!Ev.IsEmpty()) Special(Ev, S); if (int32 P = Num(S, TEXT("pay"))) Paid(P, Str(S, TEXT("name"))); if (S) Enter(Index + 1); }
void ADHStory::Lose(const FString& Why) { if (Phase != Play) return; UE_LOG(LogTemp, Display, TEXT("STORY FAILED night %d step %d %s: %s"), Night, Index, *Doing(), *Why); Fail = Why; Lines.Reset(); if (Night <= 0) { Quit(Why); return; } Phase = Failed; PhaseFor = 5.f; }
void ADHStory::Paid(int32 M, const FString& For) { if (Night <= 0 && Steps.Num()) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Cut(M, For); if (UDHState* Q = UDHState::Get(this)) Q->Earn(M); ADHCity* C = ADHCity::Get(this); C->Sound(TEXT("under_chime"), C->Nick()->Where(), .8f); Tell(FString::Printf(TEXT("$%s%s%s"), *UDHState::Money(M), For.IsEmpty() ? TEXT("") : TEXT("  for "), *For)); }
void ADHStory::Quit(const FString& Why) { if (Steps.Num()) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Over(Why); if (ADHKeep* Kp = ADHKeep::Get(this)) Kp->TaleStop(); if (ADHBank* Bk = ADHBank::Get(this)) if (Bk->bOn) Bk->Stop(); Sheet = FDHSheet(); Steps.Reset(); S = nullptr; JobName.Reset(); Objective.Reset(); Tip.Reset(); bMarker = false; Bar = Clock = -1.f; if (Ring) { Ring->Stop(); Ring = nullptr; } if (!Why.IsEmpty()) Tell(Why); for (auto& C : Cars) if (IsValid(C.Value)) C.Value->bKeep = false; for (auto& P : Folk) if (IsValid(P.Value)) P.Value->bKeep = false; Cars.Reset(); Folk.Reset(); Goods.Reset(); Mate = nullptr; }
/** After the last step. */
void ADHStory::Finish()
{
	UDHState* Q = UDHState::Get(this); if (Night <= 0) { const FString W = JobName; if (ADHKeep* Kp = ADHKeep::Get(this)) { bool bLie = false; const float B = Kp->Boost(W, bLie); if (B != 1.f) { Reward = FMath::RoundToInt(Reward * B / 10.f) * 10; Tell(bLie ? TEXT("The tip was a lie. That cost you") : TEXT("The tip was good. That paid better")); } } if (UDHPaper* Pp = UDHPaper::Get(this)) Pp->Note(TEXT("crime:") + W); if (Reward) Paid(Reward, W); if (bAuto) FPlatformMisc::RequestExit(false); if (Q) Q->Stir(W); Reward = 0; UE_LOG(LogTemp, Display, TEXT("STORY job %s done"), *W); Quit(TEXT("")); return; }
	const FDHJson L = Obj(Book, TEXT("list")); OverText = Str(L, TEXT("over")); Reward = 0; if (Q && Night >= Q->Reached) { Reward = Num(L, TEXT("pay")); Q->Reached = Night + 1; Q->Earn(Reward); } if (Q) { Q->Checkpoint = 0; Q->Keep(); } UE_LOG(LogTemp, Display, TEXT("STORY night %d done, pay %d"), Night, Reward); Phase = Over; PhaseFor = 0.f; S = nullptr; Steps.Reset(); bMarker = false;
}
bool ADHStory::Arrived(ADHCar* C, const FVector& At, float R) const { if (!C) return false; const FVector P = C->GetActorLocation() * .01, Q = At * .01; if (FMath::Abs(Q.X) < 1. && FMath::Abs(Q.Y - 2.) < 1.) return FMath::Abs(P.X) < 4. && FMath::Abs(P.Y - 2.) < 5.; return FVector::Dist2D(P, Q) < R; }
bool ADHStory::Loaded(const FString& W, bool bBody) const
{
	const FString Where = Str(S, TEXT("in")); const auto Good = [&](ADHCar* C) { if (!C) return false; if (Where.IsEmpty() || Where == TEXT("any")) return true; if (Where == TEXT("tow")) return C == ADHCity::Get(this)->Truck; const auto* P = Cars.Find(Where); return !P || P->Get() == C; };
	const bool bBin = Where.IsEmpty() || Where == TEXT("any") || Where == TEXT("dumpster"); if (bBody) { const auto* P = Folk.Find(W); return P && IsValid(*P) && (((*P)->Mood == ADHPerson::Stowed && (Good((*P)->LiesIn) || ((*P)->Bin && bBin))) || (*P)->Mood == ADHPerson::Held && false); } int32 Want = 0, Have = 0; for (const auto& G : Goods) if (IsValid(G.Value) && G.Value->Goods == W) { Want++; if ((G.Value->LiesIn && Good(G.Value->LiesIn)) || (G.Value->Bin && bBin)) Have++; } return Have > 0 && Have >= Want;
}

void ADHStory::Work(float Dt)
{
	ADHCity* City = ADHCity::Get(this); ADHNick* N = City->Nick(); const FVector Me = N->Where(); const FString K = Doing(); ADHCar* C = CarOf(Str(S, TEXT("car"))); ADHCar* My = N->Car; UDHTow* G = City->Truck ? City->Truck->Gear.Get() : nullptr; const FVector At = Spot(S); const double Far = Gap(Me, At); bMarker = false; auto Mark = [&](const FVector& P) { bMarker = true; Marker = P; };
	if (K == TEXT("shake")) { if (ADHKeep* Kp = ADHKeep::Get(this)) { if (ADHPerson* W = Man(Str(S, TEXT("who")))) { Kp->Tale(W, Str(S, TEXT("line"))); Kp->TaleWork(Dt); } } return; }
	if (K == TEXT("bank")) { if (ADHBank* Bk = ADHBank::Get(this)) { if (!Bk->bOn) Bk->Start(Str(S, TEXT("part"))); else Bk->Work(Dt); } return; }
	if (Clock > 0.f) { Clock -= Dt; if (Clock <= 0.f) { const FString L = Str(S, TEXT("late")); Lose(L.IsEmpty() ? FString(TEXT("TOO LATE")) : L); return; } }
	if (C && K != TEXT("ram") && K != TEXT("enter") && K != TEXT("race") && (C->Hp <= 0.f || C->GetActorLocation().Z < -600.)) { Lose(TEXT("THE CAR IS SCRAP")); return; } if (S->HasField(TEXT("min_hp")) && C && C->Hp < Num(S, TEXT("min_hp"))) { Lose(TEXT("TOO MANY DENTS")); return; }
	for (const FString& X : Names(S, TEXT("safe"))) if (ADHPerson* P = Man(X)) if (P->Mood == ADHPerson::Down) { Lose(X.ToUpper() + TEXT(" IS DOWN")); return; }
	if (K == TEXT("call")) { const FVector P(560., -3120., 100.); Mark(P); Offered(TEXT("Pick up the phone"), P, 2.4f, 0.f, [this] { Lines.Reset(); Say(S, TEXT("lines")); Next(); }); }
	else if (K == TEXT("talk")) { if (!Lines.Num() && LineFor <= 0.f) Next(); }
	else if (K == TEXT("goto"))
	{
		const FString Ca = Str(S, TEXT("car_at")); ADHCar* A = Ca.IsEmpty() ? nullptr : CarOf(Ca); const FVector To = A ? A->GetActorLocation() : At; Mark(To); const bool bStop = Yes(S, TEXT("stop")); const FString Need = Str(S, TEXT("need")); if (Need == TEXT("any") && !My) { Tip = TEXT("You need a car for this"); return; } if (!Need.IsEmpty() && Need != TEXT("any") && My != CarOf(Need)) return;
		if (C && Num(S, TEXT("keep")) == 0. && FVector::Dist2D(C->GetActorLocation(), Me) > 9000. && In > 20.) Tip = TEXT("Go back for the car");
		if (Yes(S, TEXT("dark")) && My && My->bLightsOn && !bWarned && In > 9.) { bWarned = true; City->AddDriver(true, 45., 120.); Wanted(1); Say(TEXT("NICK"), TEXT("Lights off. Lights off.")); }
		if (Gap(Me, To) < Num(S, TEXT("r"), 12.) && (!bStop || N->GetVelocityNow() < 2.5f)) { if (bStop && City->Wanted > 0) Tip = TEXT("Not with the police behind you"); else Next(); }
	}
	else if (K == TEXT("enter")) { if (C && C != My) Mark(C->GetActorLocation()); const FString W = Str(S, TEXT("car")); if (W.IsEmpty() && My == City->Truck && Yes(S, TEXT("not_tow"))) Tip = Str(S, TEXT("no_tow")).IsEmpty() ? FString(TEXT("Not in the truck. He knows the truck")) : Str(S, TEXT("no_tow")); else if (My && (W.IsEmpty() || My == C)) Next(); }
	else if (K == TEXT("steal")) { if (!C) { Lose(TEXT("THE CAR IS GONE")); return; } Mark(C->GetActorLocation()); if (My == C) { C->bStolen = true; if (S->HasField(TEXT("wanted"))) Wanted(int32(Num(S, TEXT("wanted")))); Next(); } }
	else if (K == TEXT("hook")) { if (!C) { Lose(TEXT("THE CAR IS GONE")); return; } Mark(C->GetActorLocation()); if (G && G->Load == C && !G->Busy()) Next(); }
	else if (K == TEXT("lose")) { if (In > 1.5 && City->Wanted == 0 && City->Heat < .45f && (!C || My == C)) Next(); }
	else if (K == TEXT("deliver")) { if (My != C) { if (C) Mark(C->GetActorLocation()); } else { Mark(At); if (Arrived(C, At, 9.f) && FMath::Abs(C->Speed) < 2.5f) { if (City->Wanted > 0) Tip = TEXT("Not with the police behind you"); else { if (Yes(S, TEXT("leave"))) { N->GetOut(true); C->bKeep = false; C->bLocked = true; } Next(); } } } }
	else if (K == TEXT("drop")) { if (G && G->Load != C && !G->Busy() && C) Mark(C->GetActorLocation()); else { Mark(At); if (My == City->Truck && G && G->Load == C && C && Far < Num(S, TEXT("r"), 9.) + 2. && FMath::Abs(My->Speed) < 2.f) { if (City->Wanted > 0 && !Yes(S, TEXT("hot"))) Tip = TEXT("Not with the police behind you"); else { G->Release(); Next(); } } } }
	else if (K == TEXT("beat")) { int32 Up = 0; for (ADHPerson* P : Foes) if (IsValid(P) && P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed) { Up++; Mark(P->GetActorLocation()); if (P->Mood == ADHPerson::Wait && FVector::Dist(P->GetActorLocation(), Me) < 1600.) P->Attack(N); } if (!Up && In > .2) Next(); }
	else if (K == TEXT("load"))
	{
		int32 Left = 0, All = 0; for (const FString& W : Names(S, TEXT("who"))) { All++; if (!Loaded(W, true)) { Left++; if (ADHPerson* P = Man(W)) if (P->Mood != ADHPerson::Held) Mark(P->Lying()); } } for (const FString& W : Names(S, TEXT("what"))) { All++; if (!Loaded(W, false)) { Left++; for (const auto& Q : Goods) if (IsValid(Q.Value) && Q.Value->Goods == W && !Q.Value->LiesIn && !Q.Value->Bin && !Q.Value->bHeld) { Mark(Q.Value->GetActorLocation()); break; } } }
		if (!All || !Left) Next(); else if (N->Carrying() && In > 1.) { if (ADHCar* V = CarOf(Str(S, TEXT("in")))) Mark(V->Trunk()); else if (Str(S, TEXT("in")) == TEXT("any")) if (const UDHBins* Bn = UDHBins::Get(this)) if (const ADHBin* B = Bn->Near(N->GetActorLocation(), 40.)) Mark(B->GetActorLocation()); }
	}
	else if (K == TEXT("unload") || K == TEXT("take"))
	{
		const bool bTake = K == TEXT("take"); int32 Left = 0; const float R = Num(S, TEXT("r"), 8.) + 2.; TArray<FString> W = Names(S, TEXT("what")), P = Names(S, TEXT("who")); if (!bTake) Mark(At);
		for (const FString& X : W) for (const auto& Q : Goods) if (IsValid(Q.Value) && Q.Value->Goods == X) { if (bTake) { if (Q.Value->LiesIn) { Left++; Mark(Q.Value->LiesIn->Trunk()); } } else if (Q.Value->LiesIn || Q.Value->bHeld || Gap(Q.Value->GetActorLocation(), At) > R) Left++; }
		for (const FString& X : P) if (ADHPerson* M = Man(X)) if (M->Mood == ADHPerson::Stowed || M->Mood == ADHPerson::Held || (!bTake && Gap(M->Lying(), At) > R)) Left++;
		if (S->HasField(TEXT("skip")) && Gone > Num(S, TEXT("skip"))) { Say(S, TEXT("skip_say")); Next(); return; } if (!Left) Next();
	}
	else if (K == TEXT("board")) { if (!Mate || Mate->Mood == ADHPerson::Down) { Lose(TEXT("THEY'RE DOWN")); return; } if (Mate->Mood == ADHPerson::Ride && Mate->Car == C) { Next(); return; } Mark(My == C || !C ? Mate->GetActorLocation() : C->GetActorLocation()); if (C && My == C && FMath::Abs(C->Speed) < 2.5f) { const FVector D = C->OnGround(FVector(C->Size.Y + .5, 0., C->DriverAt.Z)); const double Q = Gap(D, Mate->GetActorLocation()); if (Q < 1.6 || (Trouble > 9.f && Q < 8.)) { Mate->SitIn(C, 1); City->Sound(TEXT("door_close"), C->GetActorLocation(), .7f); Next(); } else if (Q < 34.) { Trouble += Dt; Mate->GoTo(D, 4.f); } } else if (Mate->Mood == ADHPerson::Go) Mate->Mood = ADHPerson::Wait; }
	else if (K == TEXT("hide")) { const FVector2D Q = FVector2D(Me) * .01, X(FMath::Abs(FMath::Fmod(FMath::Abs(Q.X - ADHCity::CX) + 66., 132.) - 66.), FMath::Abs(FMath::Fmod(FMath::Abs(Q.Y - ADHCity::CZ) + 40., 80.) - 40.)); const bool bOff = X.X > 8.5 && X.Y > 8.5, bStill = N->GetVelocityNow() < .6f, bDark = !My || !My->bLightsOn; Tip = !bOff ? TEXT("Get off the street") : !bStill ? TEXT("Stand still") : !bDark ? TEXT("Lights off:  L") : City->bSeen ? TEXT("They can see you") : TEXT("Wait"); if (bOff && bStill && bDark && !City->bSeen) Held += Dt; else Held = FMath::Max(0.f, Held - Dt * .6f); Bar = Held / Num(S, TEXT("t"), 10.); BarName = TEXT("Hidden"); if (Bar >= 1.f) { Wanted(0); Next(); } }
	else if (K == TEXT("tail"))
	{
		if (!C) { Next(); return; } Mark(C->GetActorLocation()); const double Q = Gap(Me, C->GetActorLocation()); if (Q < 11. && FMath::Abs(C->Speed) > 1.f) Trouble += Dt * 1.2f; else if (Q > 130.) Trouble += Dt; else Trouble = FMath::Max(0.f, Trouble - Dt); Tip = Q < 18. ? TEXT("Too close") : Q > 95. ? TEXT("You're losing him") : TEXT(""); if (Trouble > 5.f) { Lose(Q < 40. ? TEXT("HE SAW YOU") : TEXT("YOU LOST HIM")); return; } for (const FDHDriver& D : City->Drivers) if (D.Car == C && D.bArrived && Q < 130.) { Next(); return; }
	}
	else if (K == TEXT("ram") || (K == TEXT("catch") && C)) { if (!C) { Next(); return; } Mark(C->GetActorLocation()); const double Q = Gap(Me, C->GetActorLocation()); Trouble = Q > 210. ? Trouble + Dt : 0.f; if (Trouble > 6.f) { Lose(TEXT("HE GOT AWAY")); return; } if (K == TEXT("ram")) { Bar = FMath::Clamp(C->Hp / 100.f, 0.f, 1.f); BarName = TEXT("His car"); if (C->Hp < 35.f || (C->GetActorUpVector().Z < .3)) { C->Hp = 20.f; ADHPerson* P = C->Sitter; City->Drivers.RemoveAll([&](const FDHDriver& D) { return D.Car == C; }); if (P) { P->StepOut(-1.); P->bFoe = P->bKeep = true; P->Hp = 60.f; const FString W = Str(S, TEXT("who")); if (!W.IsEmpty()) { P->Who = W; Folk.Add(W, P); } P->Attack(N); } Next(); } } else { Held = Q < 26. ? Held + Dt : FMath::Max(0.f, Held - Dt * .4f); Bar = Held / 16.f; BarName = TEXT("He's giving up"); if (Bar > .5f && !bHalf) { bHalf = true; Say(S, TEXT("half")); } if (Bar >= 1.f) { City->Drivers.RemoveAll([&](const FDHDriver& D) { return D.Car == C; }); C->Throttle = 0.f; C->Brake = 1.f; C->bHandbrake = true; Next(); } } }
	else if (K == TEXT("catch")) { ADHPerson* P = Man(Str(S, TEXT("who"))); if (!P) { Next(); return; } Mark(P->GetActorLocation()); if (P->Mood == ADHPerson::Down) { Lose(TEXT("YOU HURT HIM")); return; } if (P->Mood != ADHPerson::Go) P->GoTo(P->GetActorLocation() + FVector(FMath::FRandRange(-1., 1.), FMath::FRandRange(-1., 1.), 0.).GetSafeNormal() * 3000., 4.2f); if (In > 25.) P->GoPace = 3.2f; if (Gap(P->GetActorLocation(), Me) < 1.8) { P->Mood = ADHPerson::Wait; Next(); } else if (Gap(P->GetActorLocation(), Me) > 120.) Lose(TEXT("HE GOT AWAY")); }
	else if (K == TEXT("follow")) { ADHPerson* P = Man(Str(S, TEXT("who"))); const FArr* Way = List(S, TEXT("path")); if (!P || !Way) { Next(); return; } Mark(P->GetActorLocation()); const double Q = Gap(P->GetActorLocation(), Me); if (P->Mood == ADHPerson::Wait) { if (GateAt >= Way->Num()) { if (Q < 30.) Next(); return; } P->GoTo(Vec((*Way)[GateAt++]), 1.5f); } Trouble = FMath::Max(0.f, Q < 5. ? Trouble + Dt * 2.f : Q > 45. ? Trouble + Dt : Trouble - Dt); Tip = Q < 8. ? TEXT("Too close") : TEXT(""); if (Trouble > 5.f) Lose(Q < 20. ? TEXT("DANNY SAW YOU") : TEXT("YOU LOST HIM")); }
	else if (K == TEXT("snatch")) { if (!C) { Lose(TEXT("THE CAR IS GONE")); return; } Mark(C->GetActorLocation()); if (G && G->Load == C && !G->Busy()) { Next(); return; } if (G && !G->Load && !G->Busy() && My == City->Truck) { const FVector D = City->Truck->GetActorTransform().InverseTransformPosition(C->GetActorLocation()) * .01; const double L = -D.X - (City->Truck->Size.X + C->Size.X) * .5; const float Dv = FMath::Abs(C->Speed - My->Speed); if (L > -1.5 && L < 5. && FMath::Abs(D.Y) < 1.9 && Dv < 4.f) { Held += Dt; Tip = TEXT("Hold it there"); } else { Held = FMath::Max(0.f, Held - Dt); Tip = Str(S, TEXT("tip")).IsEmpty() ? FString(TEXT("Get right in front of it at its speed. The hook does the rest")) : Str(S, TEXT("tip")); } Bar = Held / 1.6f; BarName = TEXT("The hook"); if (Held > 1.6f) { City->Drivers.RemoveAll([&](const FDHDriver& X) { return X.Car == C; }); G->Attach(C, FVector::DotProduct(C->GetActorForwardVector(), My->GetActorForwardVector()) > 0. ? -1.f : 1.f); City->Sound(TEXT("clank"), C->GetActorLocation(), 1.f); if (S->HasField(TEXT("wanted"))) Wanted(int32(Num(S, TEXT("wanted")))); } } if (Gap(Me, C->GetActorLocation()) > 420.) Tip = TEXT("It goes round and round. Cut it off"); }
	else if (K == TEXT("plates"))
	{
		if (!C) { if (K == TEXT("plates") && Str(S, TEXT("car")) == TEXT("any")) C = N->LastCar; if (!C) return; } if (PlateFrom.IsEmpty())
		{
			if (Yes(S, TEXT("any"))) { double B = 1e9; for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != C && !It->Sitter && *It != City->Truck && !It->bKeep) { const double Q = Gap(It->GetActorLocation(), Me); if (Q < B) { B = Q; Marker = It->Trunk(); bMarker = true; } } for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != C && !It->Sitter) { ADHCar* V = *It; Offered(TEXT("Take the plates"), V->Trunk(), 2.2f, 1.6f, [this, V] { PlateFrom = V->Kind; Tell(TEXT("Now fit them to the back of the car")); }); } }
			else if (ADHCar* V = CarOf(Str(S, TEXT("from")))) { Mark(V->Trunk()); Offered(TEXT("Take the plates"), V->Trunk(), 1.8f, 1.6f, [this, V] { PlateFrom = V->Kind; Tell(TEXT("Now fit them to the other car")); }); }
		}
		else { Mark(C->Trunk()); Offered(TEXT("Fit the plates"), C->Trunk(), 2.2f, 1.6f, [this, C] { C->bHot = false; Next(); }); }
	}
	else if (K == TEXT("search")) { const FString Right = Str(S, TEXT("right")); for (const FString& X : Names(S, TEXT("cars"))) if (!Smashed.Contains(X)) if (ADHCar* V = CarOf(X)) { if (!bMarker) Mark(V->Trunk()); Offered(TEXT("Open the trunk"), V->Trunk(), 1.8f, 1.2f, [this, X, Right] { Smashed.Add(X); if (ADHCity* Q = ADHCity::Get(this)) Q->Sound(TEXT("door_open"), Q->Nick()->Where(), .8f); if (X == Right) { Next(); return; } const FArr* W = List(S, TEXT("wrong")); if (W && W->Num()) { const FArr* L; const auto& Q = (*W)[FMath::Min(Smashed.Num() - 1, W->Num() - 1)]; if (Q->TryGetArray(L)) { const FArr* L2; if (L->Num() == 2 && !(*L)[0]->TryGetArray(L2)) Say((*L)[0]->AsString(), (*L)[1]->AsString()); } } }); } }
	else if (K == TEXT("escort"))
	{
		Mark(At); if (!My) return; const float Hard = FMath::Max(0.f, FMath::Abs(My->Speed) - float(Num(S, TEXT("top"), 16.))) * .035f + FMath::Max(0.f, FMath::Abs(My->Steer) * FMath::Abs(My->Speed) - 9.f) * .012f; Bar -= Hard * Dt; if (My->Knock > .5f && !bWarned) { Bar -= .16f; bWarned = true; } if (My->Knock <= 0.f) bWarned = false; Bar = FMath::Min(1.f, Bar + Dt * .006f); if (Bar < .5f && !bHalf) { bHalf = true; Say(S, TEXT("half")); } if (Bar <= 0.f) { Lose(Str(S, TEXT("fail"))); return; } if (Far < Num(S, TEXT("r"), 11.) && FMath::Abs(My->Speed) < 2.5f) { if (City->Wanted > 0) Tip = TEXT("Not with the police behind you"); else Next(); }
	}
	else if (K == TEXT("race")) { const TArray<FVector2D> R = Stops(S); if (!R.IsValidIndex(GateAt)) { Next(); return; } Mark(FVector(R[GateAt].X, R[GateAt].Y, 1.) * 100.); if ((FVector2D(Me) * .01 - R[GateAt]).Size() < 16.) { GateAt++; City->Sound(TEXT("ui"), Me, .8f); if (GateAt >= R.Num()) { Next(); return; } } for (const FDHDriver& D : City->Drivers) if (D.Car == C) RivalAt = R.Num() - D.Route.Num(); Tip = FString::Printf(TEXT("%d of %d. %s"), GateAt, R.Num(), RivalAt > GateAt ? TEXT("He's ahead") : TEXT("You're ahead")); for (const FDHDriver& D : City->Drivers) if (D.Car == C && D.bArrived) { Lose(TEXT("HE WAS FASTER")); return; } }
	else if (K == TEXT("convoy")) { int32 Left = 0; const TArray<FString> W = Names(S, TEXT("cars")); for (const FString& X : W) { ADHCar* V = CarOf(X); if (V && V->Hp > 45.f && V->GetActorUpVector().Z > .3) { Left++; Mark(V->GetActorLocation()); } else if (V && !Smashed.Contains(X)) { const FArr* E = List(S, TEXT("each")); const int32 I = Smashed.Num(); Smashed.Add(X); if (E && E->IsValidIndex(I)) { FDHJson T = MakeShared<FJsonObject>(); T->SetField(TEXT("x"), (*E)[I]); Say(T, TEXT("x")); } City->Drivers.RemoveAll([&](const FDHDriver& D) { return D.Car == V; }); V->Throttle = 0.f; V->bHandbrake = true; } } BarName = TEXT("Cars left"); Bar = float(Left) / FMath::Max(1, W.Num()); if (!Left) Next(); }
	else if (K == TEXT("defend"))
	{
		Mark(At); const FArr* W = List(S, TEXT("waves")); const FArr* From = List(S, TEXT("from")); int32 Up = 0; for (ADHPerson* P : Foes) if (IsValid(P) && P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed) { Up++; const double Q = Gap(P->GetActorLocation(), At); if (FVector::Dist(P->GetActorLocation(), Me) < 700.) P->Attack(N); else if (P->Mood == ADHPerson::Wait && Q > 4.) P->GoTo(At, 3.2f); if (Q < 5.) Bar -= Dt * .012f; }
		if (Bar <= 0.f) { Lose(TEXT("THEY GOT IN")); return; } if (!Up && In > 2.) { if (!W || Wave >= W->Num()) { Next(); return; } if (const FArr* Sy = List(S, TEXT("waves_say"))) if (Sy->IsValidIndex(Wave)) { FDHJson Tq = MakeShared<FJsonObject>(); Tq->SetField(TEXT("x"), (*Sy)[Wave]); Say(Tq, TEXT("x")); } const int32 M = (*W)[Wave]->AsNumber(); for (int32 I = 0; I < M; I++) Foe(FString::Printf(TEXT("raider%d"), Folk.Num() ? Wave * 2 + I - (Wave ? 0 : 0) : I), From ? Vec((*From)[I % From->Num()]) + FVector(I * 40., 0, 0) : At + FVector(1400., I * 150., 0.), Js(I == 2 ? TEXT("{\"armed\":true,\"hp\":65,\"might\":0.7}") : TEXT("{\"hp\":60,\"might\":0.7}"))); Wave++; In = 0.; }
	}
	else if (K == TEXT("work"))
	{
		FVector P = At; const FString Nc = Str(S, TEXT("near_car")); if (!Nc.IsEmpty()) { ADHCar* V = CarOf(Nc); if (!V) { Next(); return; } P = Str(S, TEXT("side")) == TEXT("front") ? V->OnGround(FVector(0., .7, -V->Size.X * .5 - .4)) : Str(S, TEXT("side")) == TEXT("door") ? V->OnGround(FVector(-V->Size.Y - .5, .7, 0.)) : V->Trunk(); } Mark(P); if (S->HasField(TEXT("foot")) && My) { Tip = TEXT("On foot"); return; }
		if (Yes(S, TEXT("drive"))) { if (My && Gap(Me, P) < Num(S, TEXT("r"), 8.)) Offered(Str(S, TEXT("verb")), Me, 99.f, Num(S, TEXT("hold")), [this] { Next(); }); } else Offered(Str(S, TEXT("verb")), P, Num(S, TEXT("r"), 2.2), Num(S, TEXT("hold")), [this] { Next(); });
	}
	else if (K == TEXT("street")) { bMarker = false; if (Me.Z > -100.) Next(); }
	else if (K == TEXT("price")) { if (Priced >= 0) Next(); }
	else if (K == TEXT("away")) { if (Gone >= Num(S, TEXT("m"), 30.)) Next(); }
	else if (K == TEXT("wreck")) { if (!C) { Lose(TEXT("THE CAR IS GONE")); return; } if (My != C) Mark(C->GetActorLocation()); else if (S->HasField(TEXT("at"))) Mark(At); Bar = FMath::Clamp((C->Hp - 30.f) / 70.f, 0.f, 1.f); BarName = TEXT("What's left of it"); if (C->Hp <= 32.f && In > .5) Next(); }
	else { UE_LOG(LogTemp, Error, TEXT("STORY no such step: %s"), *K); Next(); }
}

// ---- what happens along the way --------------------------------------------------------------------------------------
void ADHStory::Fire(const FDHJson& E)
{
	ADHCity* City = ADHCity::Get(this); ADHNick* N = City->Nick(); ADHTown* Town = ADHTown::Get(this); Say(E, TEXT("say")); if (E->HasField(TEXT("wanted"))) Wanted(int32(Num(E, TEXT("wanted")))); for (int32 I = 0; I < int32(Num(E, TEXT("patrol"))); I++) City->AddDriver(true, 50., 130.); if (E->HasField(TEXT("check"))) City->AddDriver(true, 45., 110.); if (E->HasField(TEXT("clock"))) Clock = Num(E, TEXT("clock"));
	if (E->HasField(TEXT("crew"))) { const FDHJson C = Obj(E, TEXT("crew")); Crew(C ? Str(C, TEXT("kind")) : FString(), Tone(C, TEXT("color"), FLinearColor(.02f, .02f, .025f)), Str(C, TEXT("who")), Str(C, TEXT("say"))); }
	if (E->HasField(TEXT("bang"))) if (ADHCar* C = CarOf(Str(E, TEXT("bang")))) City->Sound(TEXT("bodyfall"), C->GetActorLocation(), 1.f); const FString Wk = Str(E, TEXT("wake")); if (!Wk.IsEmpty()) if (ADHPerson* P = Man(Wk)) { if (P->LiesIn) { City->Sound(TEXT("bodyfall"), P->LiesIn->GetActorLocation(), 1.f); P->Voice(TEXT("effort")); } else if (P->Mood == ADHPerson::Down) { P->WakeUp(P->Lying()); P->Attack(N); } }
	if (E->HasField(TEXT("power"))) Town->Power(Yes(E, TEXT("power"))); if (Yes(E, TEXT("bolt"))) { City->Bolt = 1.f; City->Sound(TEXT("thunder_a"), N->Where() + FVector(4000., 2000., 3000.), 1.f); } if (E->HasField(TEXT("weather"))) City->bDry = Str(E, TEXT("weather")) == TEXT("after"); if (E->HasField(TEXT("hot"))) if (ADHCar* C = CarOf(Str(E, TEXT("hot")))) C->bHot = true;
	if (E->HasField(TEXT("gone_man"))) if (ADHPerson* P = Man(Str(E, TEXT("gone_man")))) { if (P->Car) P->StepOut(1.); P->SetActorLocation(FVector(0, 0, -4000.)); P->Mood = ADHPerson::Wait; P->SetActorHiddenInGame(true); P->SetActorEnableCollision(false); }
	if (Yes(E, TEXT("truck")) && City->Truck && N->Car != City->Truck && FVector::Dist2D(City->Truck->GetActorLocation(), N->Where()) > 6000.) { const FVector P = N->Where(); City->Truck->Place(FVector(P.X + 700., P.Y, 5.), FVector(1, 0, 0)); } if (E->HasField(TEXT("attach")) && City->Truck && City->Truck->Gear && !City->Truck->Gear->Load) if (ADHCar* C = CarOf(Str(E, TEXT("attach")))) { const FVector F = City->Truck->GetActorForwardVector(), P = City->Truck->GetActorLocation() - F * 700.; C->Place(FVector(P.X, P.Y, 5.), F); City->Truck->Gear->Attach(C, -1.f); }
	if (Yes(E, TEXT("ring")) && !Ring) { Ring = City->Loop(TEXT("phone_ring"), City->GetRootComponent(), 14000.f); if (Ring) { Ring->SetUsingAbsoluteLocation(true); Ring->SetWorldLocation(FVector(560., -3120., 140.)); } } if (Yes(E, TEXT("mate")) && N->Car) if (ADHPerson* D = Man(TEXT("danny"))) if (D->Mood != ADHPerson::Ride) { D->SitIn(N->Car, 1); Mate = D; }
}
void ADHStory::Events(float Dt)
{
	const FArr* A = List(S, TEXT("on")); if (!A) return; const FVector Me = ADHCity::Get(this)->Nick()->Where(); const FDHJson St = S; for (int32 I = 0; I < A->Num(); I++)
	{
		const FDHJson E = (*A)[I]->AsObject(); if (I < Every.Num() && Fired.Contains(I)) { if (E->HasField(TEXT("every"))) { Every[I] += Dt; if (Every[I] > Num(E, TEXT("every"))) { Every[I] = 0.f; if (ADHCar* C = CarOf(Str(E, TEXT("bang")))) ADHCity::Get(this)->Sound(TEXT("bodyfall"), C->GetActorLocation(), 1.f); } } continue; }
		int32 In2 = 0; if (E->HasField(TEXT("loaded"))) for (const auto& G : Goods) if (IsValid(G.Value) && G.Value->LiesIn) In2++; const bool bNow = E->HasField(TEXT("t")) ? In >= Num(E, TEXT("t")) : E->HasField(TEXT("gone")) ? Gone >= Num(E, TEXT("gone")) : E->HasField(TEXT("left")) ? S->HasField(TEXT("at")) && Gap(Me, Spot(S)) < Num(E, TEXT("left")) : E->HasField(TEXT("loaded")) ? In2 >= int32(Num(E, TEXT("loaded"))) : false; if (bNow) { Fired.Add(I); Fire(E); if (S != St) return; }
	}
}
void ADHStory::Offered(const FString& Text, const FVector& At, float R, float Hold, TFunction<void()> Do) { ADHNick* N = ADHCity::Get(this)->Nick(); const double D = FVector::Dist(N->Where(), At) * .01; if (R < 50.f && (D > R + .9 || N->Car)) return; Extra.Add({ Text, Hold, -5. + D * .1, Do, R < 3.5f ? At : FVector(0) }); }
void ADHStory::Offers(TArray<FDHOffer>& Out) { Out.Append(Extra); if (LentFor > 0.f) Out.Append(Lent); }
void ADHStory::Ask(const FDHSheet& Q) { Sheet = Q; AskIn = .3f; if (!bAuto) if (UDHGarage* G = UDHGarage::Get(this)) G->Page = TEXT("ask"); }

void ADHStory::Tick(float Dt)
{
	Super::Tick(Dt); ADHCity* City = ADHCity::Get(this); ADHTown* Town = ADHTown::Get(this); if (!City || !City->Nick() || !Town || !Town->Ready()) return; UDHState* Q = UDHState::Get(this); NoteFor -= Dt; if (Phase == Off) { if (Q && Q->Start >= 0) Begin(Q->Start, Q->Checkpoint); return; }
	if (!JobAsk.IsEmpty() && ADHBank::Get(this)) { const FString J = JobAsk; JobAsk.Reset(); Job(J); }
	if (bAuto && Sheet.Rows.Num() && (AskIn -= Dt) <= 0.f) { int32 I = Sheet.Pick; if (I < 0) I = Sheet.Rows.IndexOfByPredicate([](const FDHSheet::FRow& R) { return R.bOn && R.Do; }); const FDHSheet Q2 = Sheet; Sheet = FDHSheet(); if (Q2.Rows.IsValidIndex(I) && Q2.Rows[I].Do) Q2.Rows[I].Do(); }
	if (Phase == Play) { Spent += Dt; Worst = FMath::Max(Worst, City->Wanted); } LentFor -= Dt; Speak(Dt); PhaseFor -= Dt; Extra.Reset(); if (Phase == Card) { if (PhaseFor <= 0.f) Phase = Play; return; } if (Phase == Ending) { if (!Lines.Num() && LineFor <= 0.f) Finish(); return; } if (Phase == Failed || Phase == Over) { if (bAuto && ++AutoAt > 0) FPlatformMisc::RequestExit(false); return; }
	if (!S) return; In += Dt; const FVector P = City->Nick()->Where(); Gone += float(FMath::Min(bAuto ? 400. : 60., Gap(P, WasAt))); WasAt = P; if (City->Nick()->Hp <= 0.f) return; const FDHJson Was = S; Events(Dt); if (S != Was || !S || Phase != Play) return; Work(Dt); if (bAuto && S && Phase == Play) Auto(Dt);
}

// ---- the robot that plays for the tests ------------------------------------------------------------------------------
void ADHStory::Auto(float Dt)
{
	AutoWait += Dt; ADHCity* City = ADHCity::Get(this); ADHNick* N = City->Nick(); City->Heat = 0.f; City->Wanted = 0; City->bSeen = false; N->Hp = 100.f; if (In > 90.) { UE_LOG(LogTemp, Error, TEXT("STORY STUCK night %d step %d %s %s"), Night, Index, *Doing(), *Objective); In = 0.; Next(); return; } if (AutoWait < .5f) return; AutoWait = 0.f; AutoAt++; const FString K = Doing(); ADHCar* C = CarOf(Str(S, TEXT("car"))); UDHTow* G = City->Truck ? City->Truck->Gear.Get() : nullptr;
	auto Go = [&](const FVector& To) { const FVector P(To.X, To.Y, 0.); if (N->Car) { ADHCar* V = N->Car; V->Hull->SetPhysicsLinearVelocity(FVector(0)); V->Speed = 0.f; V->Place(P + FVector(0, 0, 5.), V->GetActorForwardVector()); } else N->Put(FVector(To.X, To.Y, (To.Z < -300. ? To.Z : FMath::Max(To.Z, 0.)) + 105.), 0.f); }; auto Drive = [&](ADHCar* V) { if (V && N->Car != V) { if (N->Car) N->GetOut(true); N->GetIn(V); } }; auto Take = [&] { for (const FDHOffer& O : Extra) { const FDHOffer X = O; X.Do(); return true; } return false; };
	if (K == TEXT("bank")) { if (ADHBank* Bk = ADHBank::Get(this)) Bk->Robot(); return; }
	if (K == TEXT("shake")) { if (ADHKeep* Kp = ADHKeep::Get(this)) Kp->TaleGo(); return; }
	const FVector At = Spot(S); if (AutoAt == 1) { Gone += 350.f; return; } if (AutoAt == 2) { Gone += 400.f; return; }
	if (K == TEXT("call")) { if (N->Car) N->GetOut(true); N->Put(FVector(560., -2980., 105.), 0.f); if (AutoAt > 3) Take(); }
	else if (K == TEXT("goto")) { const FString Nd = Str(S, TEXT("need")); if (Nd == TEXT("any") && !N->Car) Drive(C ? C : City->Truck.Get()); else if (!Nd.IsEmpty() && Nd != TEXT("any")) Drive(CarOf(Nd)); else if (C) Drive(C); ADHCar* A = CarOf(Str(S, TEXT("car_at"))); Go(A ? A->GetActorLocation() + FVector(0, 600., 0) : At); }
	else if (K == TEXT("enter") || K == TEXT("steal")) { if (C) Drive(C); else { for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != City->Truck && !It->Sitter && !It->bHitched && !It->bKeep) { Drive(*It); break; } } }
	else if (K == TEXT("hook") || K == TEXT("snatch")) { if (C && G && !G->Load) { City->Drivers.RemoveAll([&](const FDHDriver& D) { return D.Car == C; }); const FVector F = C->GetActorForwardVector(), P = C->GetActorLocation() + F * (C->Size.X * 50. + City->Truck->Size.X * 50. + 150.); City->Truck->Place(FVector(P.X, P.Y, 5.), F); Drive(City->Truck); G->Attach(C, -1.f); } }
	else if (K == TEXT("deliver")) { Drive(C); Go(At); } else if (K == TEXT("drop")) { Drive(City->Truck); if (G && C && G->Load != C) G->Attach(C, -1.f); else Go(At); } else if (K == TEXT("escort")) { if (!N->Car) Drive(C ? C : City->Truck.Get()); Go(At); }
	else if (K == TEXT("beat") || K == TEXT("defend")) { for (ADHPerson* P : Foes) if (IsValid(P)) P->Hurt(200.f, FVector(1, 0, 0)); }
	else if (K == TEXT("load") || K == TEXT("unload") || K == TEXT("take"))
	{
		const bool bIn = K == TEXT("load"); ADHCar* V = CarOf(Str(S, TEXT("in"))); if (!V) V = N->Car ? N->Car.Get() : N->LastCar ? N->LastCar.Get() : City->Truck.Get(); for (const FString& X : Names(S, TEXT("who"))) if (ADHPerson* P = Man(X)) { if (bIn) { if (P->Mood != ADHPerson::Stowed) { if (P->Mood != ADHPerson::Down) P->KnockDown(FVector(0), false); P->Stow(V); } } else P->LayDown((K == TEXT("take") ? N->Where() : At) + FVector(0, 0, 60.)); } else UE_LOG(LogTemp, Error, TEXT("STORY nobody called %s"), *X);
		for (const FString& X : Names(S, TEXT("what"))) { int32 M = 0; for (auto& Q : Goods) if (IsValid(Q.Value) && Q.Value->Goods == X) { M++; if (bIn) Q.Value->Stow(V); else Q.Value->Let((K == TEXT("take") ? N->Where() : At) + FVector(0, 0, 40.), FVector(0)); } if (!M) UE_LOG(LogTemp, Error, TEXT("STORY no goods called %s"), *X); }
	}
	else if (K == TEXT("board")) { Drive(C); if (Mate && C) { const FVector P = Mate->GetActorLocation(); if (AutoAt < 5) Go(P + FVector(0, 500., 0)); else Mate->SitIn(C, 1); } }
	else if (K == TEXT("hide")) { if (N->Car) N->Car->bLightsOn = false; Go(FVector(1700., -1800., 0.)); In = 0.; } else if (K == TEXT("tail")) { Trouble = 0.f; for (FDHDriver& D : City->Drivers) if (D.Car == C) { D.bArrived = true; } if (C) Go(C->GetActorLocation() + FVector(0, 4000., 0)); }
	else if (K == TEXT("ram")) { if (C) C->Hp = 10.f; } else if (K == TEXT("wreck")) { if (C) { Drive(C); C->Hp = 20.f; } } else if (K == TEXT("convoy")) { for (const FString& X : Names(S, TEXT("cars"))) if (ADHCar* V = CarOf(X)) V->Hp = 5.f; else UE_LOG(LogTemp, Error, TEXT("STORY no car called %s"), *X); }
	else if (K == TEXT("catch")) { if (C) Held = 20.f; else if (ADHPerson* P = Man(Str(S, TEXT("who")))) { if (N->Car) N->GetOut(true); N->Put(P->GetActorLocation() + FVector(120., 0, 10.), 0.f); } } else if (K == TEXT("follow")) { if (ADHPerson* P = Man(Str(S, TEXT("who")))) { if (N->Car) N->GetOut(true); Trouble = 0.f; P->SetActorLocation(P->Goal.IsZero() ? P->GetActorLocation() : P->Goal + FVector(0, 0, 100.)); N->Put(P->GetActorLocation() + FVector(1200., 0, 10.), 0.f); } }
	else if (K == TEXT("race")) { const TArray<FVector2D> R = Stops(S); if (!N->Car) Drive(City->Truck); if (R.IsValidIndex(GateAt)) Go(FVector(R[GateAt].X, R[GateAt].Y, 0.) * 100.); }
	else if (K == TEXT("street")) N->Put(FVector(560., -2800., 120.), 90.f);
	else if (K == TEXT("plates") || K == TEXT("search") || K == TEXT("work")) { if (Yes(S, TEXT("drive"))) { if (!N->Car) Drive(C ? C : City->Truck.Get()); } else if (N->Car) N->GetOut(true); if (AutoAt % 2) Take(); else if (bMarker) Go(Marker + (Marker.Z > 0. ? FVector(0, 0, -60.) : FVector(0))); }
	else if (K == TEXT("away")) Gone += 500.f;
}
