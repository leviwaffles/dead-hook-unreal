// The crimes of the story and the jobs of Free Roam, all told in the runner's own steps.
#include "DHNet.h"
#include "DHStory.h"
#include "DHBank.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHThing.h"
#include "DHUnder.h"
#include "DHTow.h"
#include "DHTown.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

using FArr = TArray<TSharedPtr<FJsonValue>>;
static FString V(const FVector& P) { return FString::Printf(TEXT("{\"v\":[%.2f,%.2f,%.2f]}"), P.X * .01, P.Z * .01, P.Y * .01); }
static FString V(double X, double Y, double Z = 0.) { return V(FVector(X, Y, Z) * 100.); }
static FString Q(const FString& T) { return TEXT("\"") + T.Replace(TEXT("\\"), TEXT("\\\\")).Replace(TEXT("\""), TEXT("\\\"")) + TEXT("\""); }
static const FArr* L(const FDHJson& O, const TCHAR* K) { const FArr* A = nullptr; if (O) O->TryGetArrayField(FString(K), A); return A; }
static void Copy(const FDHJson& From, const TCHAR* K, const FDHJson& To, const TCHAR* As) { if (From && To) if (const TSharedPtr<FJsonValue> X = From->TryGetField(FString(K))) To->SetField(As, X); }
static FString Bank(double U, double W, double Z = .16) { return V(392. - U, -30. + W, Z); }
static FString Desk(double U, double W) { return V(650. + U, 30. - W, .16); }

void ADHStory::Expand(const FDHJson& St, TArray<FDHJson>& Out)
{
	const FString K = Str(St, TEXT("crime")); const FDHJson* Op = nullptr; St->TryGetObjectField(TEXT("opts"), Op); const FDHJson O = Op ? *Op : MakeShared<FJsonObject>(); const int32 First = Out.Num();
	auto Add = [&](const FString& T) { const FDHJson J = Js(TEXT("{") + T + TEXT("}")); if (J) Out.Add(J); return J ? J : FDHJson(MakeShared<FJsonObject>()); }; auto At = [&](const TCHAR* F) { return Vec(O->TryGetField(FString(F))); }; const FVector Yard(1700., -1900., 0.); const FString Cp = TEXT("\"cp\":true,");
	if (K == TEXT("rip") || K == TEXT("phone"))
	{
		const bool bPhone = K == TEXT("phone"); const FVector P = bPhone ? FVector(560., -3120., 0.) : At(TEXT("at")), Way = bPhone ? FVector(0, -100., 0) : At(TEXT("out")); const FString Nm = bPhone ? FString(TEXT("the payphone")) : Str(O, TEXT("name")); const FVector Hk = P + Way.GetSafeNormal() * 90.;
		Add(Cp + FString::Printf(TEXT("\"do\":\"goto\",\"need\":\"tow\",\"at\":%s,\"r\":16,\"stop\":true,\"text\":%s"), *V(Hk), *Q(TEXT("Park the tow truck by ") + Nm)));
		Add(FString::Printf(TEXT("\"do\":\"work\",\"foot\":1,\"at\":%s,\"verb\":\"Hook the cable on\",\"hold\":2,\"r\":3,\"start\":\"machine\",\"event\":\"cable\",\"text\":%s"), *V(Hk), *Q(TEXT("Hook the cable to ") + Nm))); Add(TEXT("\"do\":\"enter\",\"car\":\"tow\",\"text\":\"Get in the truck\""));
		const FDHJson T = Add(FString::Printf(TEXT("\"do\":\"away\",\"m\":%d,\"event\":\"torn\",\"pull\":%d,\"text\":\"%s\""), bPhone ? 85 : 22, int32(Num(O, TEXT("wanted"))), bPhone ? TEXT("Drive") : TEXT("Drive! Pull it out"))); Copy(O, TEXT("torn_say"), T, TEXT("end"));
		if (!bPhone) { const FVector D = O->HasField(TEXT("drag")) ? At(TEXT("drag")) : Yard; Add(FString::Printf(TEXT("\"do\":\"goto\",\"need\":\"tow\",\"at\":%s,\"r\":14,\"stop\":true,\"event\":\"drop_machine\",\"text\":%s"), *V(D), *Q(Str(O, TEXT("drag_text")).IsEmpty() ? FString(TEXT("Drag it home")) : Str(O, TEXT("drag_text"))))); }
	}
	else if (K == TEXT("insurance"))
	{
		const FString C = Str(O, TEXT("car")).IsEmpty() ? FString(TEXT("mark")) : Str(O, TEXT("car")); Add(Cp + FString::Printf(TEXT("\"do\":\"goto\",\"car\":%s,\"need\":\"any\",\"at\":%s,\"r\":20,\"text\":%s"), *Q(C), *V(At(TEXT("to"))), *Q(TEXT("Take the car to ") + (Str(O, TEXT("place")).IsEmpty() ? FString(TEXT("somewhere quiet")) : Str(O, TEXT("place"))))));
		const FDHJson T = Add(FString::Printf(TEXT("\"do\":\"wreck\",\"car\":%s,\"text\":\"Wreck it. Walls, posts, anything\""), *Q(C))); Copy(O, TEXT("wreck_say"), T, TEXT("end")); Add(TEXT("\"do\":\"work\",\"start\":\"out\",\"foot\":1,\"r\":3,\"hold\":1.5,\"verb\":\"Leave the papers on the seat\",\"side\":\"door\",\"near_car\":") + Q(C) + TEXT(",\"text\":\"Leave it to be found\""));
	}
	else if (K == TEXT("scam"))
	{
		const FArr* Sp = L(O, TEXT("spots")); const FArr* Ow = L(O, TEXT("owners")); const FArr* Ea = L(O, TEXT("each")); const FDHJson* Li = nullptr; O->TryGetObjectField(TEXT("lines"), Li); const FDHJson* Nm = nullptr; O->TryGetObjectField(TEXT("names"), Nm); const int32 N = Sp ? Sp->Num() : 0;
		for (int32 I = 0; I < N; I++) { FDHJson T = Add(FString::Printf(TEXT("%s\"do\":\"hook\",\"car\":\"scam%d\",\"start\":\"\",\"text\":%s"), *Cp, I, *Q(Str(O, TEXT("text"))))); T = Add(FString::Printf(TEXT("\"do\":\"drop\",\"car\":\"scam%d\",\"at\":%s,\"r\":12,\"text\":\"Tow it to the yard\""), I, *V(Yard))); if (Ea && Ea->IsValidIndex(I)) T->SetField(TEXT("end"), MakeShared<FJsonValueArray>(FArr{ (*Ea)[I] })); }
		for (int32 I = 0; I < N; I++) { const FString W = Ow && Ow->IsValidIndex(I) ? (*Ow)[I]->AsString() : FString(TEXT("angry")); const FDHJson T = Add(FString::Printf(TEXT("%s\"do\":\"work\",\"foot\":1,\"start\":\"owner%d\",\"near_man\":1,\"at\":%s,\"r\":3,\"hold\":0.8,\"verb\":\"%s\",\"text\":\"Somebody wants their car back\",\"event\":\"owner_pays\""), *Cp, I, *V(13., -21.), W == TEXT("broke") ? TEXT("Give it back for nothing") : TEXT("Take the money"))); if (Li && Nm) { FDHJson X = MakeShared<FJsonObject>(); T->SetField(TEXT("begin"), MakeShared<FJsonValueArray>(FArr{ MakeShared<FJsonValueArray>(FArr{ MakeShared<FJsonValueString>(Str(*Nm, *W)), MakeShared<FJsonValueString>(Str(*Li, *W)) }) })); } }
	}
	else if (K == TEXT("chop"))
	{
		static const TCHAR* Part[] = { TEXT("Take a door off"), TEXT("Take the wheels off"), TEXT("Pull the engine") }; static const TCHAR* Side[] = { TEXT("door"), TEXT("back"), TEXT("front") }; int32 I = 0; for (const FString& C : Names(O, TEXT("cars")))
		{
			const FDHJson T0 = Add(FString::Printf(TEXT("%s\"do\":\"work\",\"near_car\":%s,\"side\":\"door\",\"foot\":1,\"r\":2.6,\"hold\":2.5,\"verb\":\"%s\",\"event\":\"part\",\"text\":\"Strip the car\""), *Cp, *Q(C), Part[0])); if (const FArr* A = L(O, TEXT("arrive"))) if (A->IsValidIndex(I)) T0->SetField(TEXT("begin"), MakeShared<FJsonValueArray>(FArr{ (*A)[I] })); for (int32 J = 1; J < 3; J++) Add(FString::Printf(TEXT("\"do\":\"work\",\"near_car\":%s,\"side\":\"%s\",\"foot\":1,\"r\":2.6,\"hold\":3,\"verb\":\"%s\",\"event\":\"part\",\"text\":\"Strip the car\""), *Q(C), Side[J], Part[J]));
			if (const FArr* A = L(O, TEXT("each"))) if (A->IsValidIndex(I)) Out.Last()->SetField(TEXT("end"), MakeShared<FJsonValueArray>(FArr{ (*A)[I] })); I++;
		}
		const FString B = Str(O, TEXT("back")); if (!B.IsEmpty()) for (int32 J = 0; J < 3; J++) { const FDHJson T = Add(FString::Printf(TEXT("\"do\":\"work\",\"near_car\":%s,\"side\":\"%s\",\"foot\":1,\"r\":2.6,\"hold\":3,\"verb\":\"Put it back\",\"event\":\"part\",\"text\":%s"), *Q(B), Side[J], *Q(Str(O, TEXT("back_text"))))); if (J == 0) Copy(O, TEXT("back_say"), T, TEXT("begin")); if (J == 2) Copy(O, TEXT("whole_say"), T, TEXT("end")); }
	}
	else if (K == TEXT("protection"))
	{
		if (const FArr* Sh = L(O, TEXT("shops"))) for (const auto& X : *Sh)
		{
			const FDHJson S1 = X->AsObject(); const FVector P = Vec(S1->TryGetField(TEXT("at"))) + Vec(S1->TryGetField(TEXT("out"))).GetSafeNormal() * 110.; const FString H = Str(S1, TEXT("how")), Nm = Str(S1, TEXT("name")), Ask = Str(S1, TEXT("ask")); FDHJson T = Add(FString::Printf(TEXT("%s\"do\":\"work\",\"foot\":1,\"at\":%s,\"r\":2.6,\"hold\":0,\"verb\":%s,\"start\":\"keeper\",\"text\":%s"), *Cp, *V(P), *Q(Ask.IsEmpty() ? FString(TEXT("Ask for the money")) : Ask), *Q(TEXT("Collect from ") + Nm)));
			FArr Ls; FString W = Str(S1, TEXT("who")); if (W.IsEmpty()) W = TEXT("SHOPKEEPER"); if (const FArr* A = L(S1, TEXT("lines"))) for (const auto& Y : *A) Ls.Add(MakeShared<FJsonValueArray>(FArr{ MakeShared<FJsonValueString>(W), Y })); if (H == TEXT("refuses") || H == TEXT("brave")) { T->SetArrayField(TEXT("end"), Ls); T = Add(FString::Printf(TEXT("\"do\":\"work\",\"foot\":1,\"at\":%s,\"r\":2.8,\"hold\":1,\"verb\":\"Break the window\",\"event\":\"window\",\"text\":%s"), *V(P), *Q(Nm + TEXT(" won't pay. Show them")))); Ls.Reset(); } if (const FArr* A = L(S1, TEXT("after"))) Ls.Append(*A); T->SetArrayField(TEXT("end"), Ls);
		}
		if (const int32 R = Num(O, TEXT("rivals"))) { FString W; for (int32 I = 0; I < R; I++) W += FString::Printf(TEXT("%s[%s,{\"name\":\"rival%d\",\"hp\":70,\"might\":0.8}]"), I ? TEXT(",") : TEXT(""), *V(0, 0), I); const FDHJson T = Add(FString::Printf(TEXT("%s\"do\":\"beat\",\"near_me\":1,\"text\":\"Another crew wants this block\",\"who\":[%s]"), *Cp, *W)); Copy(O, TEXT("rival_line"), T, TEXT("begin")); }
	}
	else if (K == TEXT("hijack") || K == TEXT("armored"))
	{
		const bool bA = K == TEXT("armored"); const FString C = TEXT("prize"); Add(Cp + FString::Printf(TEXT("\"do\":\"%s\",\"start\":\"\",\"prize\":%s,\"car\":\"prize\",\"top\":%.1f,\"wanted\":%d,\"hint\":\"%s\",\"text\":%s"), bA ? TEXT("snatch") : TEXT("ram"), *Q(bA ? FString(TEXT("armored")) : Str(O, TEXT("truck")).IsEmpty() ? FString(TEXT("boxtruck")) : Str(O, TEXT("truck"))), FMath::Max(8., Num(O, TEXT("top"), 9.)), bA ? 3 : 0, bA ? TEXT("Get right in front of it and hold there. The hook does the rest") : TEXT("Hit it until it stops"), *Q(bA ? FString(TEXT("Hook the armored car while it drives its round")) : TEXT("Stop the ") + Str(O, TEXT("name")))));
		for (const TCHAR* F : { TEXT("at"), TEXT("stops"), TEXT("color") }) Copy(O, F, Out.Last(), *(FString(F) == TEXT("at") ? FString(TEXT("prize_at")) : FString(F))); Copy(O, bA ? TEXT("hooked_say") : TEXT("taken_say"), Out.Last(), TEXT("end"));
		if (bA) { Add(FString::Printf(TEXT("\"do\":\"drop\",\"car\":\"prize\",\"at\":%s,\"r\":13,\"hot\":true,\"text\":\"Tow it home before they count to seven tons\""), *V(Yard))); FDHJson T = Add(TEXT("\"do\":\"work\",\"foot\":1,\"near_car\":\"prize\",\"side\":\"back\",\"r\":2.6,\"hold\":7,\"verb\":\"Cut it open\",\"event\":\"part\",\"wanted\":0,\"text\":\"Cut the doors off\"")); if (const FArr* A = L(O, TEXT("open_say"))) T->SetArrayField(TEXT("end"), *A); Add(TEXT("\"do\":\"work\",\"foot\":1,\"near_car\":\"prize\",\"side\":\"back\",\"r\":2.6,\"hold\":2,\"verb\":\"Take the bags\",\"text\":\"Empty it\"")); }
		else { Add(TEXT("\"do\":\"enter\",\"car\":\"prize\",\"event\":\"fix_prize\",\"text\":\"Get in the truck\"")); if (Num(O, TEXT("wanted"))) Out.Last()->SetNumberField(TEXT("wanted_after"), 2); FDHJson T = Add(FString::Printf(TEXT("\"do\":\"goto\",\"need\":\"prize\",\"at\":%s,\"r\":13,\"stop\":true,\"text\":%s"), *V(O->HasField(TEXT("to")) ? At(TEXT("to")) : Yard), *Q(Str(O, TEXT("sell_text")).IsEmpty() ? FString(TEXT("Bring it in")) : Str(O, TEXT("sell_text"))))); Copy(O, TEXT("reveal"), T, TEXT("begin")); }
	}
	else if (K == TEXT("getaway"))
	{
		const FVector P = At(TEXT("at")); Add(Cp + FString::Printf(TEXT("\"do\":\"goto\",\"need\":\"any\",\"at\":%s,\"r\":13,\"stop\":true,\"text\":%s"), *V(P), *Q(TEXT("Wait outside ") + Str(O, TEXT("name"))))); FDHJson T = Add(FString::Printf(TEXT("\"do\":\"work\",\"start\":\"crew\",\"event\":\"crew_in\",\"drive\":true,\"at\":%s,\"r\":16,\"hold\":0,\"verb\":\"Open the doors\",\"text\":\"Here they come. Let them in\""), *V(P))); Copy(O, TEXT("wrong"), T, TEXT("end")); const FString Come = Str(O, TEXT("come")); if (!Come.IsEmpty()) T->SetField(TEXT("begin"), MakeShared<FJsonValueArray>(FArr{ MakeShared<FJsonValueArray>(FArr{ MakeShared<FJsonValueString>(TEXT("WALTER")), MakeShared<FJsonValueString>(Come) }) }));
		T = Add(FString::Printf(TEXT("\"do\":\"goto\",\"need\":\"any\",\"at\":%s,\"r\":14,\"stop\":true,\"wanted\":%d,\"event\":\"crew_out\",\"text\":%s"), *V(At(TEXT("to"))), FMath::Max(1, int32(Num(O, TEXT("wanted")))), *Q(Str(O, TEXT("text"))))); FArr Ons; int32 I = 0; static const TCHAR* Who[] = { TEXT("BIG STEVE"), TEXT("WALTER"), TEXT("WALTER"), TEXT("PHIL"), TEXT("WALTER"), TEXT("PHIL") }; if (const FArr* A = L(O, TEXT("lines"))) for (const auto& X : *A) { FDHJson E = MakeShared<FJsonObject>(); E->SetNumberField(TEXT("gone"), 60 + I * 130); E->SetField(TEXT("say"), MakeShared<FJsonValueArray>(FArr{ MakeShared<FJsonValueArray>(FArr{ MakeShared<FJsonValueString>(Who[I % 6]), X }) })); Ons.Add(MakeShared<FJsonValueObject>(E)); I++; } T->SetArrayField(TEXT("on"), Ons);
	}
	else if (K == TEXT("shakedown")) Add(Cp + FString::Printf(TEXT("\"do\":\"shake\",\"who\":%s,\"line\":%s"), *Q(Str(O, TEXT("who")).IsEmpty() ? FString(TEXT("three")) : Str(O, TEXT("who"))), *Q(Str(O, TEXT("text")))));
	else if (K == TEXT("scout") || K == TEXT("high") || K == TEXT("boat") || K == TEXT("plan")) Add(TEXT("\"do\":\"bank\",\"part\":\"") + K + TEXT("\""));
	else if (K == TEXT("blue")) Add(Str(O, TEXT("part")) == TEXT("desk") ? TEXT("\"do\":\"bank\",\"part\":\"desk\"") : TEXT("\"do\":\"bank\",\"part\":\"blue\""));
	else if (K == TEXT("bank")) Add(TEXT("\"do\":\"bank\",\"part\":\"") + Str(O, TEXT("part")) + TEXT("\""));
	else UE_LOG(LogTemp, Error, TEXT("STORY no such crime: %s"), *K);
	if (Out.Num() > First) { for (const TCHAR* F : { TEXT("on"), TEXT("bring"), TEXT("tip"), TEXT("cp") }) Copy(St, F, Out[First], F); if (const FArr* A = L(St, TEXT("begin"))) { FArr B = *A; if (const FArr* C = L(Out[First], TEXT("begin"))) B.Append(*C); Out[First]->SetArrayField(TEXT("begin"), B); } if (const FArr* A = L(St, TEXT("end"))) { FArr B; if (const FArr* C = L(Out.Last(), TEXT("end"))) B = *C; B.Append(*A); Out.Last()->SetArrayField(TEXT("end"), B); } }
	if (K == TEXT("scam")) if (const FArr* Sp = L(O, TEXT("spots"))) Out[First]->SetArrayField(TEXT("scam"), *Sp);
}

/** What the steps need done to the world. */
void ADHStory::Special(const FString& W, const FDHJson& St)
{
	ADHCity* City = ADHCity::Get(this); ADHNick* N = City->Nick(); const FVector At = Vec(St->TryGetField(TEXT("at"))), Me = N->Where(); auto BankIn = [&] { if (ADHTown* T = ADHTown::Get(this)) for (ADHDoor* D : T->Doors) if (D && FVector::Dist2D(D->Middle(), FVector(38000., -2300., 0.)) < 1700.) { D->Locked.Reset(); D->Hold = 1e6f; D->Push(Me, 1e6f); } };
	if (W == TEXT("machine")) { if (!Goods.Contains(TEXT("machine"))) Goods.Add(TEXT("machine"), ADHThing::Make(this, TEXT("machine"), TEXT("machine"), At + FVector(0, 0, 80.))); if (ADHThing* T = Goods[TEXT("machine")]) T->Mesh->SetSimulatePhysics(false); }
	else if (W == TEXT("cable")) City->Sound(TEXT("chain"), At, 1.f);
	else if (W == TEXT("torn")) { City->Sound(TEXT("crash"), Me, 1.f); City->Sound(TEXT("glass"), Me, .8f); const TObjectPtr<ADHThing>* T = Goods.Find(TEXT("machine")); if (T && IsValid(*T) && City->Truck) { (*T)->Mesh->SetSimulatePhysics(false); (*T)->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); (*T)->AttachToComponent(City->Truck->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform); (*T)->SetActorRelativeLocation(City->Truck->Spot(FVector(0., .55, City->Truck->Size.X * .5 + .9))); (*T)->SetActorRelativeRotation(FRotator(62., 0., 0.)); } if (int32 P = Num(St, TEXT("pull"))) Wanted(P); }
	else if (W == TEXT("drop_machine")) { const TObjectPtr<ADHThing>* T = Goods.Find(TEXT("machine")); if (T && IsValid(*T)) (*T)->Let((*T)->GetActorLocation() + FVector(0, 0, 30.), FVector(0)); }
	else if (W == TEXT("out")) {} else if (W == TEXT("part")) { City->Sound(TEXT("clank"), Me, .9f); City->Sound(TEXT("bodyfall"), Me, .5f); if (ADHCar* C = CarOf(Str(St, TEXT("near_car")))) C->Hp = FMath::Max(8.f, C->Hp - 15.f); }
	else if (W.StartsWith(TEXT("owner")) && W != TEXT("owner_pays")) { static const TCHAR* Lk[] = { TEXT("woman"), TEXT("denim"), TEXT("coat") }; ADHPerson* P = ADHPerson::Make(this, FVector(1450., -2150., 5.), 180.f, ADHPerson::LookOf(Lk[(W[5] - '0') % 3])); Folk.Add(W, P); }
	else if (W == TEXT("owner_pays")) { City->Sound(TEXT("under_chime"), Me, .7f); for (auto& F : Folk) if (F.Key.StartsWith(TEXT("owner")) && IsValid(F.Value) && F.Value->Mood == ADHPerson::Wait) { F.Value->GoTo(FVector(1700., -5200., 0.), 1.5f); F.Value->bKeep = false; } }
	else if (W == TEXT("keeper")) { static int32 I = 0; ADHPerson* P = ADHPerson::Make(this, FVector(At.X + 70., At.Y - 20., 20.), 0.f, 5 + I++ % 2); Folk.Add(FString::Printf(TEXT("keeper%d"), I), P); }
	else if (W == TEXT("seen")) { Tell(TEXT("Somebody read the marks and made a call")); Wanted(1); }
	else if (W.StartsWith(TEXT("token"))) { if (const TObjectPtr<ADHThing>* G = Goods.Find(W)) if (IsValid(*G)) (*G)->Destroy(); City->Sound(TEXT("bodyfall"), Me, .6f); if (W == TEXT("token0")) { Wanted(2); Say(TEXT("GUARD"), TEXT("Send somebody down! He's taking the bags!")); } }
	else if (W == TEXT("window")) { City->Sound(TEXT("glass"), At, 1.f); City->Crime(.5f, At, TEXT("Somebody heard the glass")); }
	else if (W == TEXT("fix_prize")) { if (ADHCar* C = CarOf(TEXT("prize"))) C->Hp = 70.f; Wanted(2); }
	else if (W == TEXT("crew")) { static const TCHAR* Lk[] = { TEXT("coat"), TEXT("denim"), TEXT("jacket") }; for (int32 I = 0; I < 3; I++) { ADHPerson* P = ADHPerson::Make(this, FVector(At.X + I * 110. - 110., At.Y - 700., 20.), 90.f, ADHPerson::LookOf(Lk[I])); P->GoTo(FVector(Me.X, Me.Y - 200., 0.), 4.6f); Folk.Add(FString::Printf(TEXT("crew%d"), I), P); } }
	else if (W == TEXT("crew_in")) { for (int32 I = 0; I < 3; I++) if (ADHPerson* P = Man(FString::Printf(TEXT("crew%d"), I))) if (N->Car) P->SitIn(N->Car, I + 1); City->Sound(TEXT("door_close"), Me, 1.f); City->Sound(TEXT("car_alarm"), At, .7f); }
	else if (W == TEXT("crew_out")) { for (int32 I = 0; I < 3; I++) if (ADHPerson* P = Man(FString::Printf(TEXT("crew%d"), I))) { P->StepOut(I & 1 ? 1. : -1.); P->GoTo(P->GetActorLocation() + FVector(FMath::FRandRange(-1500., 1500.), 1500., 0.), 3.8f); P->bKeep = false; } }
	else if (W == TEXT("chair")) { if (ADHPerson* P = Man(Str(St, TEXT("chair")))) { if (P->Mood == ADHPerson::Stowed || P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Held) P->WakeUp(At); P->SetActorLocation(At + FVector(60., 0, 100.)); P->bSitting = true; P->bFoe = false; P->Mood = ADHPerson::Wait; } }
	else if (W == TEXT("bank_open") || W == TEXT("bank_way")) BankIn(); else if (W == TEXT("bank_in")) { BankIn(); N->Put(FVector(38000., -2650., 130.), 90.f); City->Sound(TEXT("glass"), Me, 1.f); }
	else if (W == TEXT("uniform")) Tell(TEXT("A uniform. It's a little tight")); else if (W == TEXT("roof")) N->Put(FVector(38900., -1750., 850.), -90.f); else if (W == TEXT("ground")) N->Put(FVector(39100., -1380., 120.), 90.f);
	else if (W == TEXT("plan")) { for (const TCHAR* X : { TEXT("front"), TEXT("roof"), TEXT("wall") }) (void)X; }
	else if (W == TEXT("vault")) { City->Sound(TEXT("clank"), Me, 1.f); BankIn(); } else if (W == TEXT("unbag")) { for (auto& G : Goods) if (IsValid(G.Value) && G.Value->Goods == TEXT("money")) G.Value->Destroy(); }
}

/** Somebody at the window who wants his car back: what it costs him, and how he takes it. */
void ADHStory::Price()
{
	struct FSort { const TCHAR* Id; const TCHAR* Say; const TCHAR* To[3]; }; static const FSort L2[] = { { TEXT("meek"), TEXT("Oh, thank God. I thought it was stolen. How much?"), { TEXT("pay"), TEXT("pay"), TEXT("pay") } }, { TEXT("broke"), TEXT("I need it for work. I start at five. Please."), { TEXT("pay"), TEXT("beg"), TEXT("beg") } }, { TEXT("angry"), TEXT("That's a legal spot! I measured it!"), { TEXT("pay"), TEXT("fight"), TEXT("fight") } }, { TEXT("rich"), TEXT("I have a dinner. Name it."), { TEXT("pay"), TEXT("pay"), TEXT("pay") } }, { TEXT("loud"), TEXT("My cousins are gonna love this."), { TEXT("pay"), TEXT("pay"), TEXT("friends") } }, { TEXT("cop"), TEXT("Funny. No sign, no hydrant. I look at that kind of thing all day."), { TEXT("pay"), TEXT("cop"), TEXT("cop") } } };
	const FString W = Str(S, TEXT("sort")), Mn = Str(S, TEXT("man")); const FSort* So = L2; for (const FSort& X : L2) if (W == X.Id) So = &X; Priced = -1; const UDHState* St = UDHState::Get(this); const float R = St ? St->Worth(TEXT("scam")) : 1.f; int32 C[3] = { 80, 150, 360 }; if (W == TEXT("rich")) C[2] = 610; for (int32& X : C) X = FMath::RoundToInt(X * R / 5.f) * 5;
	auto Do = [this, So, Mn, C0 = C[0], C1 = C[1], C2 = C[2]](int32 I)
	{
		if (Priced >= 0) return; const FString How = So->To[I]; const int32 M = I == 2 ? C2 : I == 1 ? C1 : C0; ADHPerson* P = Man(Mn); int32 Got = 0; bool bGo = true; UE_LOG(LogTemp, Display, TEXT("STORY owner %s asked %d: %s"), So->Id, M, *How);
		if (How == TEXT("pay")) { static const TCHAR* T[] = { TEXT("Here. Take it. Crook."), TEXT("Highway robbery. Here."), TEXT("Fine. Fine! Where do I sign?") }; Say(TEXT("OWNER"), T[FMath::RandRange(0, 2)]); Got = M; } else if (How == TEXT("beg")) { Say(TEXT("OWNER"), FString::Printf(TEXT("I don't have that. I've got %d on me. That's everything."), C0)); Got = C0; }
		else if (How == TEXT("fight")) { Say(TEXT("OWNER"), TEXT("I'll give you something, all right!")); bGo = false; if (P) { P->Hp = 60.f; P->bFoe = true; Foes.Add(P); if (const FDHJson J = Js(TEXT("{\"do\":\"beat\",\"text\":\"He'd rather fight\"}"))) Steps.Insert(J, Index + 1); } }
		else if (How == TEXT("friends")) { Say(TEXT("OWNER"), TEXT("Okay. You wait right there.")); if (const FDHJson J = Js(TEXT("{\"do\":\"beat\",\"text\":\"Deal with the family\",\"who\":[[") + V(8., -30.) + TEXT(",{\"name\":\"cousin0\",\"hp\":62}],[") + V(10.5, -30.) + TEXT(",{\"name\":\"cousin1\",\"hp\":62}]]}"))) Steps.Insert(J, Index + 1); }
		else { Say(TEXT("OWNER"), TEXT("I also have a badge. Did I mention the badge?")); Wanted(2); if (const FDHJson J = Js(TEXT("{\"do\":\"lose\"}"))) Steps.Insert(J, Index + 1); }
		if (Got) { Reward += Got; Tell(FString::Printf(TEXT("$%d"), Got)); ADHCity::Get(this)->Sound(TEXT("under_chime"), ADHCity::Get(this)->Nick()->Where(), .7f); } if (P && bGo) { P->GoTo(FVector(1700., -5200., 0.), 1.5f); P->bKeep = false; } Priced = I;
	};
	Say(TEXT("OWNER"), So->Say); if (bAuto) { Do(W == TEXT("loud") ? 2 : 1); return; }
	FDHSheet Q1; Q1.Title = TEXT("Somebody wants his car back"); Q1.Foot = So->Say; Q1.bTalk = true; static const TCHAR* Nm[] = { TEXT("Low"), TEXT("Fair"), TEXT("Outrageous") }; for (int32 I = 0; I < 3; I++) Q1.Rows.Add({ Nm[I], FString::Printf(TEXT("$%d"), C[I]), TEXT(""), true, [Do, I] { Do(I); } }); Q1.Cancel = [Do] { Do(0); }; Ask(Q1);
}

// ---- the jobs of Free Roam -------------------------------------------------------------------------------------------
void ADHStory::Job(const FString& K)
{
	if (Night > 0 || Steps.Num()) return; ADHCity* City = ADHCity::Get(this); UDHState* St = UDHState::Get(this); ADHNick* N = City->Nick(); if (!St) return; Quit(TEXT("")); JobName = K; const float W = St->Worth(K); auto Pay = [&](int32 P) { Reward = FMath::RoundToInt(P * W * FMath::FRandRange(.85f, 1.2f) / 10.f) * 10; };
	if (K == TEXT("money") && !bAuto && !(UDHNet::Get(this) && UDHNet::Get(this)->bOn)) if (UDHUnder* Un = UDHUnder::Get(this)) // no list of steps: the car goes round by itself
	{
		JobName.Reset(); const float R = Un->Rest(); if (R > 0.f) { Tell(FString::Printf(TEXT("The token money was collected. Again in %d minutes"), FMath::CeilToInt(R / 60.f)), 7.f); return; } Tell(TEXT("Tonight they collect the token money. A yellow car, last on the train. Your map shows it once you are below the street"), 9.f); return;
	}
	auto Front = [](int32 X, int32 Y) { return FVector(X * 13200. + FMath::FRandRange(-3500., 3500.), Y * 8000. + 3080., 0.); }; auto Cell = [] { for (;;) { const int32 X = FMath::RandRange(-4, 4), Y = FMath::RandRange(-4, 4); if (X || Y) return FIntPoint(X, Y); } }; const FIntPoint A = Cell(), B = Cell(); const FVector P = Front(A.X, A.Y), To = Front(B.X, B.Y) + FVector(0, 500., 0.), Yard(1700., -1900., 0.); FString T; FDHJson C = MakeShared<FJsonObject>();
	auto Crime = [&](const FString& Kind, const FString& Opts) { const FDHJson J = Js(TEXT("{\"do\":\"crime\",\"crime\":\"") + Kind + TEXT("\",\"opts\":{") + Opts + TEXT("}}")); if (J) Expand(J, Steps); }; auto Step = [&](const FString& X) { const FDHJson J = Js(TEXT("{") + X + TEXT("}")); if (J) Steps.Add(J); };
	const FString Round = FString::Printf(TEXT("\"stops\":[[%d,%d],[%d,%d],[%d,%d],[%d,%d]]"), A.X, A.Y, A.X + 2, A.Y, A.X + 2, A.Y + 2, A.X, A.Y + 2);
	if (K == TEXT("tow") || K == TEXT("order") || K == TEXT("chop") || K == TEXT("insurance"))
	{
		static const TCHAR* Kinds[] = { TEXT("sedan"), TEXT("luxury"), TEXT("sports"), TEXT("muscle"), TEXT("roadster"), TEXT("exec"), TEXT("gt"), TEXT("wagon"), TEXT("turbo"), TEXT("personal") }; const FString Kind = Kinds[FMath::RandRange(0, 9)]; const FVector Pk = P + FVector(0, 430., 0.); ADHCar* V2 = City->Spawn(Kind, FVector2D(Pk.X, Pk.Y) * .01, FVector2D(1, 0), false, FLinearColor(FMath::FRandRange(.01f, .3f), FMath::FRandRange(.01f, .15f), FMath::FRandRange(.01f, .2f))); V2->bKeep = true; V2->StoryId = TEXT("mark"); Cars.Add(TEXT("mark"), V2);
		if (K == TEXT("tow")) { Step(TEXT("\"do\":\"hook\",\"car\":\"mark\",\"hint\":\"Back up to either end of the car and stop\",\"text\":\"Somebody stopped paying. Hook it up\"")); Step(TEXT("\"do\":\"drop\",\"car\":\"mark\",\"r\":12,\"text\":\"Tow it to the yard\",\"at\":") + V(Yard)); Pay(V2->Pay / 2 + 120); }
		else { Step(FString::Printf(TEXT("\"do\":\"steal\",\"car\":\"mark\",\"wanted\":%d,\"text\":%s"), K == TEXT("insurance") ? 0 : FMath::RandRange(0, 1), *Q(FString::Printf(TEXT("Get the %s"), *V2->Title)))); if (K == TEXT("order")) { Step(TEXT("\"do\":\"lose\",\"car\":\"mark\"")); Step(TEXT("\"do\":\"deliver\",\"car\":\"mark\",\"leave\":true,\"min_hp\":25,\"text\":\"Bring it to the alley\",\"at\":") + V(0., 2.)); Pay(V2->Pay + 200); } else if (K == TEXT("chop")) { Step(TEXT("\"do\":\"lose\",\"car\":\"mark\"")); Step(TEXT("\"do\":\"deliver\",\"car\":\"mark\",\"text\":\"Bring it to the yard\",\"at\":") + V(Yard)); Crime(K, TEXT("\"cars\":[\"mark\"]")); Pay(900); } else { Crime(K, TEXT("\"car\":\"mark\",\"place\":\"the building site\",\"to\":") + V(-132., 358.)); Pay(750); } }
	}
	else if (K == TEXT("rip")) { Crime(K, FString::Printf(TEXT("\"at\":%s,\"out\":%s,\"name\":\"the cash machine\",\"wanted\":2"), *V(P), *V(0, 1))); Pay(1470); }
	else if (K == TEXT("protection")) { FString Sh; static const TCHAR* Nm[] = { TEXT("the tailor"), TEXT("the shoe repair"), TEXT("the record shop"), TEXT("the plumber") }; static const TCHAR* H[] = { TEXT("pays"), TEXT("short"), TEXT("refuses"), TEXT("pays") }; static const TCHAR* Ln[] = { TEXT("Here. Same as last week. Same as every week."), TEXT("It's a little light. It's been raining since Tuesday."), TEXT("No. Not this month. Not any month."), TEXT("I had it ready. See? In the envelope.") }; for (int32 I = 0; I < 4; I++) Sh += FString::Printf(TEXT("%s{\"at\":%s,\"out\":%s,\"name\":\"%s\",\"how\":\"%s\",\"lines\":[\"%s\"]}"), I ? TEXT(",") : TEXT(""), *V(A.X * 132. - 42. + I * 27., A.Y * 80. + 30.), *V(0, 1), Nm[I], H[I], Ln[I]); Crime(K, FString::Printf(TEXT("\"shops\":[%s],\"rivals\":%d"), *Sh, FMath::RandRange(0, 2))); Step(TEXT("\"do\":\"lose\"")); Pay(600); }
	else if (K == TEXT("hijack")) { Crime(K, FString::Printf(TEXT("\"truck\":\"%s\",\"name\":\"delivery truck\",\"top\":9,\"wanted\":1,\"at\":%s,\"to\":%s,%s"), FMath::RandBool() ? TEXT("boxtruck") : TEXT("step"), *V(A.X * 132. - 20., A.Y * 80. + 40.), *V(Yard), *Round)); Pay(1760); }
	else if (K == TEXT("armored")) { Crime(K, FString::Printf(TEXT("\"at\":%s,%s"), *V(A.X * 132. - 20., A.Y * 80. + 40.), *Round)); Pay(3000); }
	else if (K == TEXT("getaway")) { Crime(K, FString::Printf(TEXT("\"at\":%s,\"to\":%s,\"name\":\"the counting house\",\"wanted\":2,\"text\":\"Drop them on the far side of town\",\"come\":\"Drive! Drive! No, wait! Phil, what have you got?\""), *V(P + FVector(0, 700., 0)), *V(To))); Step(TEXT("\"do\":\"lose\"")); Pay(1600); }
	else if (K == TEXT("bank"))
	{
		ADHBank* Bk = ADHBank::Get(this); if (!Bk) { JobName.Reset(); return; } if (St->bTest && !ADHBank::Prep(this, TEXT("set"))) for (const TCHAR* X : { TEXT("looked"), TEXT("set"), TEXT("seed") }) St->Prep.Add(X, FMath::RandRange(1, 1 << 20)); const FString Why = Bk->WhyNot(); if (!Why.IsEmpty()) { Tell(Why); JobName.Reset(); return; }
		const bool bWall = ADHBank::Prep(this, TEXT("way")) == 3; Step(FString::Printf(TEXT("\"do\":\"goto\",\"need\":\"%s\",\"r\":60,\"text\":\"%s\",\"at\":"), bWall ? TEXT("tow") : TEXT(""), bWall ? TEXT("Drive the tow truck to the Mercer Savings Bank") : TEXT("Go to the Mercer Savings Bank. You need the tow truck there sooner or later")) + V(380., -14.)); Step(TEXT("\"do\":\"bank\",\"part\":\"\""));
	}
	else if (K == TEXT("race")) { ADHCar* R = City->Spawn(TEXT("turbo"), FVector2D(-10., -41.8), FVector2D(-1, 0), false, FLinearColor(.25f, .01f, .01f)); R->bKeep = true; Cars.Add(TEXT("rival"), R); Step(TEXT("\"do\":\"enter\",\"car\":\"\",\"not_tow\":true,\"no_tow\":\"Not in the truck. He'd be asleep by the time you got there\",\"text\":\"Get in something fast\"")); Step(FString::Printf(TEXT("\"do\":\"race\",\"car\":\"rival\",\"top\":19,\"text\":\"Beat the red car\",\"gates\":[[%d,1],[%d,%d],[%d,%d],[1,1]]"), A.X, A.X, A.Y, B.X, A.Y)); Pay(700); }
	else if (K == TEXT("fight")) { FString M; for (int32 I = 0; I < 3; I++) M += FString::Printf(TEXT("%s[%s,{\"name\":\"boxer%d\",\"hp\":%d,\"might\":%.1f}]"), I ? TEXT(",") : TEXT(""), *V(P + FVector(I * 200., 250., 0)), I, 60 + I * 25, .7 + I * .15); Step(TEXT("\"do\":\"goto\",\"r\":15,\"text\":\"Three men owe Kessler. Find them\",\"at\":") + V(P)); Step(TEXT("\"do\":\"beat\",\"text\":\"Collect\",\"who\":[") + M + TEXT("]")); Pay(500); }
	else if (K == TEXT("courier")) { Goods.Add(TEXT("parcel"), ADHThing::Make(this, TEXT("cardboard_box"), TEXT("parcel"), P + FVector(0, 0, 40.))); Goods[TEXT("parcel")]->Goods = TEXT("parcel"); Step(TEXT("\"do\":\"load\",\"in\":\"any\",\"what\":\"parcel\",\"text\":\"Pick up the parcel and put it in a trunk\"")); Step(TEXT("\"do\":\"unload\",\"what\":\"parcel\",\"r\":8,\"clock\":210,\"late\":\"THE PARCEL CAME TOO LATE\",\"text\":\"Bring it to the door, and don't stop\",\"at\":") + V(To - FVector(0, 400., 0))); Pay(420); }
	else if (K == TEXT("scam"))
	{
		static const TCHAR* Kd[] = { TEXT("sedan"), TEXT("wagon"), TEXT("compact"), TEXT("coupe"), TEXT("euro"), TEXT("hatch") }; TArray<FString> So = { TEXT("meek"), TEXT("broke"), TEXT("angry"), TEXT("rich"), TEXT("loud"), TEXT("cop") }; for (int32 I = 5; I > 0; I--) So.Swap(I, FMath::RandRange(0, I)); const int32 X = FMath::RandBool() ? 1 : -1, Y = FMath::RandRange(-1, 1); FString Sp, Ow; for (int32 I = 0; I < 3; I++) { Sp += FString::Printf(TEXT("%s[{\"t\":[0,0,-1,0,1,0,1,0,0,%.2f,0,%.2f]},\"%s\",{\"c\":[%.2f,%.2f,%.2f,1]}]"), I ? TEXT(",") : TEXT(""), X * 132. - 30. + I * 14., Y * 80. + 35.25, Kd[FMath::RandRange(0, 5)], FMath::FRandRange(.02, .3), FMath::FRandRange(.02, .2), FMath::FRandRange(.02, .25)); Ow += FString::Printf(TEXT("%s\"%s\""), I ? TEXT(",") : TEXT(""), *So[I]); }
		Crime(K, FString::Printf(TEXT("\"text\":\"Tow the legally parked cars\",\"spots\":[%s],\"owners\":[%s]"), *Sp, *Ow)); for (int32 I = 0; I < Steps.Num(); I++) if (Str(Steps[I], TEXT("event")) == TEXT("owner_pays")) { const FString Mn = Str(Steps[I], TEXT("start")); Steps[I]->RemoveField(TEXT("event")); Steps[I]->SetStringField(TEXT("verb"), TEXT("Talk about the price")); const FDHJson J = Js(FString::Printf(TEXT("{\"do\":\"price\",\"text\":\"Name a price\",\"man\":\"%s\",\"sort\":\"%s\"}"), *Mn, *So[FMath::Clamp(int32(Mn[Mn.Len() - 1] - '0'), 0, 2)])); Steps.Insert(J, I + 1); I++; } Reward = 0;
	}
	else if (K == TEXT("smuggle"))
	{
		const int32 Sz = FMath::RandRange(0, 2), Num2 = Sz == 0 ? 3 : Sz == 1 ? 5 : 8; static const TCHAR* Id2[] = { TEXT("cardboard_box"), TEXT("plastic_crate"), TEXT("trashbag") }; const TCHAR* It = Id2[FMath::RandRange(0, 2)]; for (int32 I = 0; I < Num2; I++) { ADHThing* G = ADHThing::Make(this, It, TEXT("marked goods"), P + FVector((I % 4) * 85., (I / 4) * 85., 35.)); G->Goods = TEXT("marked"); Goods.Add(FString::Printf(TEXT("marked%d"), I), G); }
		Say(TEXT("LOADER"), FString::Printf(TEXT("%d pieces. Don't open them, don't lose them, don't show them to a cop."), Num2)); Step(FString::Printf(TEXT("\"do\":\"load\",\"in\":\"any\",\"what\":\"marked\",\"text\":\"Load the goods in a trunk (%d pieces)\""), Num2)); if (FMath::RandBool()) { Step(TEXT("\"do\":\"away\",\"m\":60,\"event\":\"seen\",\"text\":\"Get away from here\"")); Step(TEXT("\"do\":\"lose\"")); } Step(TEXT("\"do\":\"unload\",\"what\":\"marked\",\"r\":14,\"text\":\"Unload them on the other side of town\",\"at\":") + V(To - FVector(0, 400., 0))); Pay(330 + Num2 * 70);
	}
	else if (K == TEXT("money"))
	{
		const int32 I0 = FMath::RandRange(0, 4); FVector Tp, Dr; UDHUnder::Track(UDHUnder::Stations[I0], Tp, Dr); const FVector In2(-Dr.Y, Dr.X, 0.); auto Spot2 = [&](double Along, double In3) { FVector X = (Tp + Dr * Along + In2 * In3) * 100.; X.Z = -905.; return X; }; for (int32 I = 0; I < 6; I++) { ADHThing* G = ADHThing::Make(this, TEXT("bag"), TEXT("bag of tokens"), Spot2(-2. + (I % 3) * .8, 4.6 + (I / 3) * .7) + FVector(0, 0, 40.)); G->Goods = TEXT("token"); Goods.Add(FString::Printf(TEXT("token%d"), I), G); }
		Step(FString::Printf(TEXT("\"do\":\"goto\",\"foot\":1,\"r\":13,\"text\":\"The booth money waits for the yellow car at %s. Go down there\",\"at\":"), UDHUnder::Names[I0]) + V(Spot2(0., 4.))); Step(TEXT("\"do\":\"beat\",\"begin\":[[\"GUARD\",\"It's nickels! You're robbing nickels!\"]],\"text\":\"Deal with the guards\",\"who\":[[") + V(Spot2(-4.5, 4.4)) + TEXT(",{\"name\":\"guard0\",\"hp\":95,\"might\":1.1,\"look\":[\"worker\"]}],[") + V(Spot2(3.5, 4.8)) + TEXT(",{\"name\":\"guard1\",\"hp\":95,\"might\":1.1,\"look\":[\"coat\"]}]]"));
		for (int32 I = 0; I < 6; I++) Step(FString::Printf(TEXT("\"do\":\"work\",\"foot\":1,\"r\":3,\"hold\":1.9,\"verb\":\"Take a bag\",\"event\":\"token%d\",\"text\":\"Take the bags (%d of 6)\",\"at\":"), I, I) + V(Spot2(-2. + (I % 3) * .8, 4.6 + (I / 3) * .7))); Step(TEXT("\"do\":\"street\",\"text\":\"Up to the street with it\"")); Step(TEXT("\"do\":\"lose\",\"text\":\"Lose the police. You are carrying six bags of tokens\"")); Pay(1140);
	}
	else { JobName.Reset(); return; }
	Phase = Play; if (St->Fix.Contains(TEXT("scanner"))) Tell(TEXT("The scanner is quiet")); Enter(0); (void)N;
}
