// What is done about the bank: the prep nights, the planning wall, and the job by each of the three ways in.
#include "DHBank.h"
#include "DHFolk.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHDocks.h"
#include "DHGarage.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHThing.h"
#include "DHTown.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"


static FVector Station(double U, double W, double Z = .16) { return FVector(650. + U, 30. - W, Z) * 100.; }
bool ADHBank::Within(const FVector& P, double R) const { return FVector::Dist2D(N()->Where(), P) < R * 100.; }
void ADHBank::Mark(const FVector& P) { ADHStory* Q = Y(); Q->bMarker = !P.IsZero(); Q->Marker = P + FVector(0, 0, 100.); }
void ADHBank::Go(const FString& To, const FString& Text, const FVector& P) { Stage = To; T = 0.f; RoboAt = 0; ADHStory* Q = Y(); Q->In = 0.; Q->Objective = Text; Q->Tip.Reset(); Mark(P); UE_LOG(LogTemp, Display, TEXT("BANK %s: %s"), *Part, *To); }
bool ADHBank::Take(const FString& Text, const FVector& P, float R, float Hold, TFunction<void()> Do) { ADHNick* Nk = N(); if (Nk->Car || FMath::Abs(Nk->GetActorLocation().Z - 95. - P.Z) > 260.) return false; Y()->Offered(Text, FVector(P.X, P.Y, Nk->GetActorLocation().Z), R, Hold, Do); return true; }
void ADHBank::Say(const TCHAR* Who, const FString& L) { Y()->Say(Who, L); }
void ADHBank::Hurry(const TCHAR* Who, const FString& L) { Y()->Lines.Reset(); Y()->LineFor = 0.f; Y()->Say(Who, L); }
void ADHBank::Hint(const TCHAR* const (*L)[2], int32 Num, float Gap, float Dt) { LineCd -= Dt; if (LineCd > 0.f || LineI >= Num || Y()->Lines.Num()) return; LineCd = Gap; Say(L[LineI][0], L[LineI][1]); LineI++; }
void ADHBank::Ask(const TCHAR* Who, const FString& What, std::initializer_list<const TCHAR*> Rows, TFunction<void(int32)> Do)
{
	Hurry(Who, What); FDHSheet Q; Q.Title = What; Q.Foot = Who; Q.bTalk = true; TArray<int32> Or; for (int32 I = 0; I < int32(Rows.size()); I++) Or.Insert(I, FMath::RandRange(0, Or.Num())); for (int32 I : Or) { if (I == 0) Q.Pick = Q.Rows.Num(); const FString L = *(Rows.begin() + I); Q.Rows.Add({ L, TEXT(""), TEXT(""), true, [this, I, L, Do] { Hurry(TEXT("NICK"), L); Do(I); } }); } Y()->Ask(Q);
}
void ADHBank::Won() { const FString Was = Stage; Stage = TEXT("won"); if (!Part.IsEmpty()) { bOn = false; if (Part == TEXT("in")) { Open(TEXT("vault"), true, true); } Y()->Next(); return; } }
void ADHBank::Fail(const FString& Why) { if (!bOn) return; if (bFree) { S()->Times.Add(TEXT("bank"), 240.f); Did(this, TEXT("looked"), 0); Did(this, TEXT("set"), 0); Did(this, TEXT("seed"), FMath::RandRange(1, 1 << 20)); } Y()->Lose(Why); }
void ADHBank::PutOn() { S()->Goods.Add(TEXT("uniform"), 1); N()->Dress(true); }
void ADHBank::InPlace() { C()->Truck->Hull->SetPhysicsLinearVelocity(FVector(0)); C()->Truck->Place(At(12., 14. + 2. + C()->Truck->Size.X * .5, .05), FVector(0, 1, 0)); }
FVector ADHBank::Tail() const { ADHCar* V = C()->Truck; return V->GetActorLocation() - V->GetActorForwardVector() * (V->Size.X * 50. + 70.); }

void ADHBank::ToNight()
{
	bFree = Y()->Night <= 0; const int32 Eyes = Prep(this, TEXT("eyes")), Plans = Prep(this, TEXT("plans")), Line = Prep(this, TEXT("line")); More = 0; Lock = 0; Total = 12; bReal = true;
	if (!bFree) { GuardsN = FMath::Max(1, 3 - Eyes); CamsN = FMath::Max(0, 2 - Plans); bDark = Line > 0; return; }
	FRandomStream R(Prep(this, TEXT("seed"))); GuardsN = R.RandRange(2, 4); CamsN = R.RandRange(1, 3); More = 60 + 12 * R.RandRange(0, 3); Total = 7 + GuardsN; Lock = R.RandRange(0, 2); bReal = R.FRand() < .5f; if (Prep(this, TEXT("danny")) == 2) More += 30; if (Prep(this, TEXT("ruth")) == 1) { GuardsN--; CamsN--; } else if (Prep(this, TEXT("ruth")) == 2) More += 35;
}
void ADHBank::Start(const FString& What)
{
	Stop(); bOn = true; Part = What; ToNight(); static const TCHAR* W[] = { TEXT("front"), TEXT("roof"), TEXT("wall") }; const int32 Way = FMath::Clamp(Prep(this, TEXT("way")), 1, 3); WayIn = W[Way - 1]; T = Age = 0.f; Cover = 1.f; Stare = 0.f; LineCd = 8.f; LineI = Wrong = Asked = 0; Law = -1.f; Left = Total; bLoud = bKeys = bHooked = bThrew = bBack = bAct = false; Seen.Reset(); Tried.Reset(); Trail.Reset(); Scuffle = 0.f; Bags = 0; SalT = 0.f; Halt = 0.f; ThrowCd = 0.f; bDocks = false; BlockCd = 14.f + 7.f * Prep(this, TEXT("boat")); FParse::Value(FCommandLine::Get(), TEXT("Way="), WayIn);
	for (const TCHAR* D : { TEXT("front"), TEXT("vault"), TEXT("plate"), TEXT("staff"), TEXT("sky") }) Open(D, false, true); Open(TEXT("guard"), true, true);
	if (Part == TEXT("scout")) { WayIn.Reset(); GuardsN = 3; CamsN = 3; Guard(10., 1.6, FVector2D(12., -5.)); Guard(20., 4.4, FVector2D(12., 4.), { { 20., 4.4 }, { 4., 5.6 }, { 4., 2.4 } }); Guard(3., 12.6, FVector2D(3., 9.), {}, true); Folk.Add(Person(6, 6.6, 8.3, FVector2D(6.6, 2.))); Folk.Add(Person(1, 21., 8.9, FVector2D(18., 6.))); Open(TEXT("front")); Go(TEXT("look"), TEXT(""), At(12., 3.)); }
	else if (Part == TEXT("blue")) Go(TEXT("laundry"), TEXT("Take a uniform out of the laundry, behind the precinct"), FVector(66360., -1300., 0.));
	else if (Part == TEXT("desk")) { PutOn(); Desk = ADHPerson::Make(this, Station(11.6, 7., .34), 90.f, 0, true); Desk->bCop = false; struct FQ { double U, W; int32 L; bool b; }; for (const FQ& Q : { FQ{ 5.7, 9.6, 0, true }, FQ{ 9.2, 9.6, 1, false }, FQ{ 4.9, 3., 0, false } }) { ADHPerson* P = ADHPerson::Make(this, Station(Q.U, Q.W), 90.f, Q.L, Q.b); P->bCop = false; P->bSitting = Q.W < 5.; Folk.Add(P); } Go(TEXT("door"), TEXT("Walk in through the front door"), Station(12., 3.4)); }
	else if (Part == TEXT("high")) Go(TEXT("up"), TEXT("Get up on the roofs and cross to the bank"), At(12., 7., 7.4));
	else if (Part == TEXT("boat")) { bDocks = true; if (ADHDocks* D = ADHDocks::Get(this)) D->Lend(true); Go(TEXT("office"), TEXT("Pay for a place on the ship, at the pier office"), ADHDocks::Desk()); }
	else if (Part == TEXT("plan")) Go(TEXT("wall"), TEXT("Choose the way in, on the planning wall upstairs"), UDHGarage::At(1.1, 2.3, 4.56));
	else if (Part == TEXT("load")) { InPlace(); Open(TEXT("vault"), true, true); Open(TEXT("plate"), true, true); if (WayIn == TEXT("wall")) Torn(TEXT("plate")); Bagged(); Go(TEXT("load")); bLoud = true; ClockOn(0.f); }
	else if (Part == TEXT("run")) { Bags = 12; Left = 0; Heap(); if (ADHPerson* D = Danny()) D->SitIn(C()->Truck, 1); Go(TEXT("run"), TEXT("Three badges. Get the money to the pier"), FVector(6600., 55700., 0.)); Y()->Wanted(3); }
	else if (Part == TEXT("ship")) { Bags = Bags ? Bags : 9; Heap(); bDocks = true; if (ADHDocks* D = ADHDocks::Get(this)) D->Lend(true); if (ADHPerson* D = Danny()) if (!D->Car) D->SitIn(C()->Truck, 1); Go(TEXT("ship")); }
	else { if (bFree) { if (UDHGarage* G = UDHGarage::Get(this)) if (IsValid(G->Danny) && Prep(this, TEXT("danny")) != 2) { Y()->Folk.Add(TEXT("danny"), G->Danny); G->Danny->Tags.Remove(TEXT("come")); } } Guards(); if (WayIn == TEXT("front")) { PutOn(); Go(TEXT("box"), TEXT("Set off the alarm: the red box by the back door"), At(22.3, 14.4)); } else if (WayIn == TEXT("roof")) Go(TEXT("roof"), TEXT("Get onto the roof of the bank"), At(12., 9., 7.4)); else Go(TEXT("hook"), TEXT("Back the truck up to the steel door behind the bank"), At(12., 15.)); }
}
void ADHBank::Stop()
{
	bOn = false; Stage.Reset(); Later.Reset(); Trail.Reset(); Crew.Reset(); if (Bell) { Bell->Stop(); Bell = nullptr; } CableTo(FVector(0), FVector(0), false); if (IsValid(Rope)) Rope->SetVisibility(false); for (UStaticMeshComponent* M : InVault) if (IsValid(M)) { TArray<USceneComponent*> K; M->GetChildrenComponents(true, K); for (USceneComponent* Q : K) Q->DestroyComponent(); M->DestroyComponent(); } InVault.Reset(); ClearPeople(); Bags = FMath::Max(0, Bags);
	for (UStaticMeshComponent* M : OnIt) if (IsValid(M)) { TArray<USceneComponent*> K; M->GetChildrenComponents(true, K); for (USceneComponent* Q : K) Q->DestroyComponent(); M->DestroyComponent(); } OnIt.Reset(); if (IsValid(Box)) { Box->Destroy(); Box = nullptr; } if (IsValid(Sacked)) { if (N()->Thing == Sacked) N()->Thing = nullptr; Sacked->Destroy(); } Sacked = nullptr; if (N()->bBlue && !Prep(this, TEXT("keepblue"))) N()->Dress(false); if (bDocks) if (ADHDocks* D = ADHDocks::Get(this)) D->Lend(false); bDocks = false; if (IsValid(Unit)) Unit->bKeep = false; Unit = nullptr;
}
void ADHBank::Work(float Dt)
{
	T += Dt; Mark(FVector(0)); ADHStory* Q = Y(); if (Law > 0.f) { Law -= Dt; Q->Clock = FMath::Max(.01f, Law); if (Law <= 0.f) { Law = -1.f; Q->Clock = -1.f; Q->Wanted(bFree ? 2 : 3); Q->Tell(TEXT("They're here")); } } else Q->Clock = -1.f;
	if (Part == TEXT("scout")) Scout(Dt); else if (Part == TEXT("blue") || Part == TEXT("desk")) Blue(Dt); else if (Part == TEXT("high")) High(Dt); else if (Part == TEXT("boat")) Boat(Dt); else if (Part == TEXT("plan")) Plan(Dt); else if (Stage == TEXT("ship") || Part == TEXT("ship")) Ship(Dt); else if (Stage == TEXT("load")) Load(Dt); else if (Stage == TEXT("run")) Run(Dt); else if (Stage == TEXT("home")) Home(Dt); else if (Stage == TEXT("vault") || Stage == TEXT("keys")) Vault(Dt); else if (WayIn == TEXT("front")) Front(Dt); else if (WayIn == TEXT("roof")) Roof(Dt); else WallWay(Dt);
}

// ---- noticed, or not -------------------------------------------------------------------------------------------------
void ADHBank::ClockOn(float Extra2) { if (Law > 0.f) { Law += Extra2; return; } Law = bFree ? More + Extra2 : 95.f + 20.f * Prep(this, TEXT("line")) + 15.f * Prep(this, TEXT("plans")) + Extra2; }
void ADHBank::Alarm(ADHPerson* By)
{
	if (bLoud) return; bLoud = true; Bell = C()->Loop(TEXT("car_alarm"), RootComponent, 9000.f); if (Bell) { Bell->SetUsingAbsoluteLocation(true); Bell->SetWorldLocation(At(12., 6., 4.)); Bell->SetVolumeMultiplier(.5f); After(24.f, [this] { if (Bell) { Bell->Stop(); Bell = nullptr; } }); }
	static const TCHAR* L[] = { TEXT("Hey! There's somebody in here!"), TEXT("Hit the button! Hit the button!"), TEXT("Hands where I can... where'd he go?") }; if (Up().Num()) Hurry(TEXT("GUARD"), L[FMath::RandRange(0, 2)]); ClockOn(0.f); Y()->Tell(FString::Printf(TEXT("They hit the alarm. The police will be here in %d seconds"), FMath::RoundToInt(Law))); for (ADHPerson* P : Up()) { Routes.Remove(P); P->bSitting = false; if (FVector::Dist(P->GetActorLocation(), N()->Where()) < 1600.) P->Attack(N()); } Y()->Bar = -1.f;
}
void ADHBank::Watch(float Dt)
{
	if (bLoud) { for (ADHPerson* P : Up()) if (P->Mood == ADHPerson::Wait && !Inside(N()->Where()).IsEmpty()) { Routes.Remove(P); P->bSitting = false; P->Attack(N()); } return; }
	ADHPerson* By = nullptr; const float E = Watched(By); Cover = FMath::Min(1.f, Cover + (E > 0.f ? -E * .75f : .035f) * Dt); Y()->Bar = FMath::Max(0.f, Cover); Y()->BarName = TEXT("Unnoticed"); LineCd -= Dt; if (By && LineCd < 0.f) { LineCd = 9.f; static const TCHAR* L[] = { TEXT("Carl? Is that you?"), TEXT("Who's there? We're closed."), TEXT("Somebody there?") }; Hurry(TEXT("GUARD"), L[Asked++ % 3]); }
	bool bFight = false; for (ADHPerson* P : Up()) if (P->Mood == ADHPerson::Fight) { bFight = true; By = P; } Scuffle = bFight ? Scuffle + Dt : 0.f; if (Cover <= 0.f || Scuffle > 3.5f) Alarm(By);
}

// ---- night 41: looking round -----------------------------------------------------------------------------------------
void ADHBank::Scout(float Dt)
{
	ADHNick* Nk = N(); const FVector Me = Nk->GetActorLocation(); const FString R = Inside(Nk->Where()); int32 Gs = 0, Cs = 0; for (const FString& K : Seen) { if (K[0] == 'g') Gs++; if (K[0] == 'c') Cs++; } const bool bV = Seen.Contains(TEXT("vault")), bAll = Seen.Num() == 7; Open(TEXT("front"), true);
	Y()->Objective = bAll ? FString(TEXT("You've seen it all. Walk out")) : FString::Printf(TEXT("Look the bank over: %d of 3 guards, %d of 3 cameras, %s"), Gs, Cs, bV ? TEXT("and the vault") : TEXT("the vault")); Mark(bAll ? At(12., -4.) : R.IsEmpty() ? At(12., 3.) : FVector(0)); Y()->Bar = Cover; Y()->BarName = TEXT("Nobody minds you");
	static const TCHAR* L[][2] = { { TEXT("DANNY"), TEXT("It's nice. It's like a church, but for money.") }, { TEXT("NICK"), TEXT("Look, don't point.") }, { TEXT("DANNY"), TEXT("I wasn't pointing. I was stretching.") }, { TEXT("DANNY"), TEXT("There's one asleep in the back. I can hear him through the wall.") } }; if (!R.IsEmpty()) Hint(L, 4, 11.f, Dt);
	if (Nk->Car) return; if (!R.IsEmpty()) { Cover = FMath::Clamp(Cover + (R == TEXT("hall") ? .05f : -.16f) * Dt, 0.f, 1.f); for (ADHPerson* P : Up()) if (P->Mood == ADHPerson::Fight) Cover = 0.f; if (Cover <= 0.f) { Fail(TEXT("THEY'LL REMEMBER YOU NOW")); return; } }
	else if (Seen.Num() >= 2) { if (bAll || FVector::Dist2D(Me, At(12., -3.)) < 350.) { auto Done = [this, Gs, Cs] { const int32 K = Seen.Num(); Did(this, TEXT("eyes"), K == 7 ? 2 : K >= 4 ? 1 : 0); if (K == 7) Say(TEXT("NICK"), TEXT("Three guards, three cameras, one of each asleep.")); else { Say(TEXT("DANNY"), TEXT("How many guards was it?")); Say(TEXT("NICK"), TEXT("Some.")); } Won(); }; if (bAll) { Done(); return; } Take(TEXT("That's enough. Let's go"), At(12., -3.), 3.5f, .6f, Done); } }
	if (R.IsEmpty()) { Stare = 0.f; Look.Reset(); return; } const FVector E = Me + FVector(0, 0, 70.), V = Nk->Looking(); FString Best; double Dot = .955; FString Txt; auto Try = [&](const FString& Id, const FVector& P, double Far, const FString& Note) { if (Seen.Contains(Id)) return; const FVector D = P - E; if (D.Size() > Far * 100.) return; const double Q = D.GetSafeNormal() | V; if (Q > Dot) { Dot = Q; Best = Id; Txt = Note; } };
	for (int32 I = 0; I < Men.Num(); I++) if (IsValid(Men[I])) { const bool bZ = I == 2; if (bZ ? Uv(Me).Y > 5.4 && FVector::Dist2D(Me, Men[I]->GetActorLocation()) < 800. : Clear(Uv(Me), Uv(Men[I]->GetActorLocation()))) Try(FString::Printf(TEXT("g%d"), I), Men[I]->GetActorLocation() + FVector(0, 0, 40.), 15., FString::Printf(TEXT("A guard%s. That makes %d"), bZ ? TEXT(", asleep") : TEXT(""), Gs + 1)); }
	static const TCHAR* Cn[] = { TEXT("over the vault"), TEXT("in the corner by the street"), TEXT("behind the manager") }; for (int32 I = 0; I < Cams.Num(); I++) if (USceneComponent* P = Cams[I].Pivot.Get()) Try(FString::Printf(TEXT("c%d"), I), P->GetComponentLocation(), 15., FString::Printf(TEXT("A camera, %s. That makes %d"), Cn[I], Cs + 1)); Try(TEXT("vault"), At(12., 10.3, 1.4), 14., TEXT("The vault. 1911, and proud of it"));
	if (Best != Look) { Look = Best; Stare = 0.f; } else if (!Best.IsEmpty()) { Stare += Dt; Y()->Tip = TEXT("Keep looking"); if (Stare > 1.1f) { Seen.Add(Best); C()->Sound(TEXT("ui"), Me, .6f); Y()->Tell(Txt); Look.Reset(); Y()->Tip.Reset(); } } else Y()->Tip.Reset();
}

// ---- night 42: the uniform and the records room -----------------------------------------------------------------------
void ADHBank::Knee(int32 I)
{
	auto Right = [this] { static const TCHAR* R[] = { TEXT("That's what I said. That's exactly what I said."), TEXT("You listen. Nobody listens."), TEXT("You married? Stay married.") }; Say(TEXT("SERGEANT"), R[Asked % 3]); }; auto Bad = [this] { static const TCHAR* W[] = { TEXT("Everybody's in a hurry. Their knees work."), TEXT("Hm. Who did you say you were with?"), TEXT("You'll see. You'll get knees too.") }; Say(TEXT("SERGEANT"), W[Wrong % 3]); Wrong++; Cover -= .28f; };
	auto Then = [this, I, Right, Bad](int32 K) { K ? Bad() : Right(); Asked++; if (I < 2) After(3.6f, [this, I] { Knee(I + 1); }); else After(3.6f, [this] { Say(TEXT("SERGEANT"), TEXT("Records is through there, on the right. Take your time. I have to.")); Go(TEXT("records"), TEXT("Find the alarm plans in the records room"), Station(15.6, 12.4)); }); };
	if (I == 0) Ask(TEXT("SERGEANT"), TEXT("You're new. Sit, stand, whatever. I can't do either. You know what a knee is?"), { TEXT("Tell me about it, Sarge"), TEXT("I'm in a hurry"), TEXT("It's under the thigh") }, Then); else if (I == 1) Ask(TEXT("SERGEANT"), TEXT("The left one knows when it's going to rain. The right one lies. What do you make of that?"), { TEXT("I'd trust the left one"), TEXT("Have you tried sitting down?"), TEXT("Is there a third one?") }, Then); else Ask(TEXT("SERGEANT"), TEXT("My doctor says ice. My wife says heat. What do you say?"), { TEXT("Whatever your wife says"), TEXT("Whatever the doctor says"), TEXT("Take the elevator") }, Then);
}
void ADHBank::Blue(float Dt)
{
	ADHNick* Nk = N(); const FVector Me = Nk->Where(); const FVector2D Q(Me.X * .01 - 650., 30. - Me.Y * .01);
	if (Stage == TEXT("laundry")) { const FVector P(66360., -1300., 0.); Mark(P); Take(TEXT("Hold to find one that fits"), P, 4.f, 1.6f, [this] { PutOn(); Did(this, TEXT("keepblue"), 1); Say(TEXT("DANNY"), TEXT("It says Kowalski on it.")); Say(TEXT("NICK"), TEXT("Then I'm Kowalski.")); Say(TEXT("DANNY"), TEXT("You don't look like a Kowalski.")); Won(); }); return; }
	const bool bIn = Q.X > 0. && Q.X < 24. && Q.Y > 0. && Q.Y < 14.; if (bIn && !Y()->Sheet.Rows.Num()) { float D = .02f; if (Q.Y > 8.3 && Q.X < 13.4) D -= .12f; if (Nk->GetVelocityNow() > 4.4f) D -= .16f; if (Nk->bAiming) D -= .8f; for (ADHPerson* P : Folk) if (IsValid(P) && (P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Fight)) D = -9.f; if (IsValid(Desk) && (Desk->Mood == ADHPerson::Down || Desk->Mood == ADHPerson::Fight)) D = -9.f; Cover = FMath::Min(1.f, Cover + D * Dt); }
	Y()->Bar = FMath::Max(0.f, Cover); Y()->BarName = TEXT("Officer Kessler"); if (Cover <= 0.f) { Y()->Wanted(3); Fail(TEXT("THAT'S NOT KOWALSKI")); return; } if (bIn && Q.Y > 8.3 && Q.X < 13.4 && LineI == 0) { LineI = 1; Say(TEXT("DETECTIVE"), TEXT("You lost? Records is the other door.")); }
	if (Stage == TEXT("door")) { Mark(Station(12., 3.4)); if (bIn) Go(TEXT("desk"), TEXT("Talk to the desk sergeant")); }
	else if (Stage == TEXT("desk")) { Mark(Station(12., 5.4)); Take(TEXT("Talk to the sergeant"), Station(12., 5.4), 2.6f, 0.f, [this] { Go(TEXT("knees"), TEXT("Listen to the sergeant")); Knee(0); }); }
	else if (Stage == TEXT("records"))
	{
		static const TCHAR* D[] = { TEXT("A to D. Alibis, mostly"), TEXT("E to L. Lost gloves. Eleven hundred gloves"), TEXT("M. Mercer Street, parking complaints. All about the same tow truck"), TEXT("Alarms, Banks. This is it"), TEXT("S to Z. Somebody's lunch") }; const FVector P = Station(15.6, 12.4); Mark(P); if (!Prep(this, TEXT("seed2"))) Did(this, TEXT("seed2"), FMath::RandRange(1, 5)); for (int32 I = 0; I < 5; I++) if (!Tried.Contains(I)) { Take(FString::Printf(TEXT("Hold to look in drawer %d"), I + 1), P, 2.6f, 1.7f, [this, I] { Tried.Add(I); const int32 W = (I + Prep(this, TEXT("seed2"))) % 5; C()->Sound(TEXT("door_open"), N()->Where(), .5f, 1.4f); Y()->Tell(D[W]); if (W == 3) { Say(TEXT("SERGEANT"), TEXT("Kowalski! Come here a second. It's about the left one.")); Go(TEXT("out"), TEXT("Walk out. Don't run"), Station(12., -3.)); } }); break; }
	}
	else if (Stage == TEXT("out"))
	{
		Mark(Station(12., -3.)); if (!Seen.Contains(TEXT("rain")) && bIn && FVector2D(Q - FVector2D(12., 5.)).Size() < 4.) { Seen.Add(TEXT("rain")); Ask(TEXT("SERGEANT"), TEXT("It just moved. It never moves. Is it raining?"), { TEXT("It's raining, Sarge"), TEXT("It's always raining, Sarge") }, [this](int32) { Say(TEXT("SERGEANT"), TEXT("I knew it. Good man, Kowalski. Good man.")); }); }
		if (Q.Y < -2. && !Y()->Sheet.Rows.Num()) { Did(this, TEXT("keepblue"), 0); Did(this, TEXT("plans"), FMath::Clamp(2 - Wrong - (Cover < .4f ? 1 : 0), 0, 2)); Won(); }
	}
}

// ---- night 43: over the roofs ----------------------------------------------------------------------------------------
void ADHBank::Follow(float Dt)
{
	ADHPerson* D = Danny(); if (!D || D->Mood == ADHPerson::Down || D->Car) return; const FVector Me = N()->GetActorLocation(); if (!Trail.Num() || FVector::Dist(Trail.Last(), Me) > 70.) Trail.Add(Me); if (Trail.Num() > 400) Trail.RemoveAt(0); if (N()->Car) { Trail.Reset(); return; }
	const FVector P = D->GetActorLocation(); const double G = FVector::Dist(P, Me); if (G > 5000.) { Trail.Reset(); D->SetActorLocation(Me + FVector(90., 60., 5.)); return; } if (G < 260. || !Trail.Num()) { if (D->Mood == ADHPerson::Go) D->Mood = ADHPerson::Wait; D->Remote = 0.f; return; }
	while (Trail.Num() > 1 && FVector::Dist(Trail[0], P) < 60.) Trail.RemoveAt(0); const FVector Go2 = Trail[0] - P; const float V = G > 900. ? 460.f : G > 500. ? 300.f : 170.f; D->SetActorEnableCollision(false); D->GetCharacterMovement()->StopMovementImmediately(); D->SetActorLocation(P + Go2.GetSafeNormal() * FMath::Min(Go2.Size(), double(V * Dt)), false, nullptr, ETeleportType::TeleportPhysics); D->Remote = V * .01f; if (Go2.SizeSquared2D() > 100.) D->SetActorRotation(FMath::RInterpTo(D->GetActorRotation(), FRotator(0., Go2.Rotation().Yaw, 0.), Dt, 6.f));
}
void ADHBank::GetOff(ADHPerson* P, const FVector& To) { if (!IsValid(P)) return; if (P->Car) P->StepOut(1.); if (P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed) P->WakeUp(To); P->Remote = 0.f; P->bSitting = false; P->SetActorEnableCollision(true); P->SetActorLocation(To + FVector(0, 0, 100.), false, nullptr, ETeleportType::TeleportPhysics); P->Mood = ADHPerson::Wait; }
void ADHBank::High(float Dt)
{
	const FVector Me = N()->Where(); const double H = Me.Z * .01 - .95; const FVector2D Q = Uv(Me); const bool bRoof = H > 6.9 && H < 9.5 && Q.X > -.5 && Q.X < 24.5 && Q.Y > -.5 && Q.Y < 14.5; Follow(Dt); static const TCHAR* F[][2] = { { TEXT("DANNY"), TEXT("It's high. It's quite high, Nicky.") }, { TEXT("DANNY"), TEXT("I'm looking at my shoes. My shoes are fine.") }, { TEXT("DANNY"), TEXT("Is it supposed to move? The building. Is it supposed to move?") }, { TEXT("DANNY"), TEXT("People live up here? On purpose?") }, { TEXT("DANNY"), TEXT("Don't say jump. Say step. Say big step.") }, { TEXT("DANNY"), TEXT("I can see the garage. I miss the garage.") }, { TEXT("DANNY"), TEXT("If I fall, tell everybody I was pushed.") }, { TEXT("DANNY"), TEXT("I'm not scared. I'm holding on to this because it's nice.") } }; if (H > 4.) Hint(F, 8, 13.f, Dt);
	const FVector Sk = At(12., 7.6, 7.35), Bx = At(20.5, 12., 7.35);
	if (Stage == TEXT("up")) { Mark(At(12., 7., 7.4)); Y()->Objective = H > 4. ? TEXT("Cross the roofs to the bank") : TEXT("Get up on the roofs and cross to the bank"); if (bRoof) { Say(TEXT("NICK"), TEXT("This is it. Skylight, and the box in the corner.")); Say(TEXT("DANNY"), TEXT("Can I sit down? I'm going to sit down.")); Go(TEXT("sky"), TEXT("Mark the skylight"), Sk); } }
	else if (Stage == TEXT("sky")) { Mark(Sk); Take(TEXT("Hold to chalk a cross on the frame"), Sk, 1.8f, 1.8f, [this, Bx] { Say(TEXT("DANNY"), TEXT("Why chalk? It's the only skylight.")); Say(TEXT("NICK"), TEXT("In the dark, on a rope, it's nice to know.")); Shape(this, RootComponent, TEXT("Cube"), TEXT("K7"), At(12., 8.1, 7.62), FVector(.5, .05, .01), FRotator(0., 45., 0.)); Shape(this, RootComponent, TEXT("Cube"), TEXT("K7"), At(12., 8.1, 7.62), FVector(.5, .05, .01), FRotator(0., -45., 0.)); Go(TEXT("wire"), TEXT("Cut the alarm line. The plans say green"), Bx); }); }
	else if (Stage == TEXT("wire"))
	{
		Mark(Bx); if (Y()->Sheet.Rows.Num()) return; Take(TEXT("Open the alarm box"), Bx, 1.8f, .6f, [this] {
			if (!Seen.Contains(TEXT("box"))) { Seen.Add(TEXT("box")); Say(TEXT("DANNY"), TEXT("Green. Or it was the one that looked green. The lamp was yellow.")); } Ask(TEXT("DANNY"), TEXT("Green. Or it was the one that looked green. The lamp was yellow."), { TEXT("The green one"), TEXT("The blue one"), TEXT("The yellow one"), TEXT("The red one") }, [this](int32 K) {
				C()->Sound(TEXT("under_click"), N()->Where(), .9f); if (!K) { Hurry(TEXT("NICK"), TEXT("Green.")); Say(TEXT("DANNY"), TEXT("Nothing happened.")); Say(TEXT("NICK"), TEXT("That's what it sounds like when it works.")); Did(this, TEXT("line"), FMath::Max(0, 2 - Wrong)); Go(TEXT("down"), TEXT("Get back down to the street")); return; }
				Wrong++; Hurry(TEXT("NICK"), TEXT("That wasn't green.")); Say(TEXT("DANNY"), TEXT("It's dark! They're all sort of green!")); Say(TEXT("RADIO"), TEXT("Alarm on Mercer. Car nine, have a look. Shine the light around.")); Cover = 1.f; Go(TEXT("hide"), TEXT("Get down and wait for him to go")); }); });
	}
	else if (Stage == TEXT("hide")) { Y()->Bar = Cover; Y()->BarName = TEXT("Unnoticed"); if (Q.Y < 3. && bRoof) { Cover -= .25f * Dt; Y()->Tip = TEXT("Away from the edge. He's looking up"); } else Y()->Tip = TEXT("Wait"); if (Cover <= 0.f) { Y()->Wanted(2); Fail(TEXT("CAR NINE LOOKED UP")); return; } if (T > 9.f) { Y()->Bar = -1.f; Say(TEXT("RADIO"), TEXT("Nothing. It's the wind. It's always the wind.")); Say(TEXT("NICK"), TEXT("Now the green one.")); Go(TEXT("wire"), TEXT("Cut the alarm line. The plans say green"), Bx); } }
	else if (Stage == TEXT("down") && H < 1.5 && T > .5f) { GetOff(Danny(), Me + FVector(120., 40., -95.)); Won(); }
}

// ---- night 44: a place on the ship -----------------------------------------------------------------------------------
void ADHBank::Boat(float Dt)
{
	ADHDocks* D = ADHDocks::Get(this); if (!D) return; ADHCar* V = Y()->CarOf(TEXT("spare")); if (V && V->Hp <= 0.f) { Fail(TEXT("THE CAR IS SCRAP")); return; } const FVector B0(1000., 56600., 0.);
	if (!Box && Stage != TEXT("office")) Box = ADHBox::Make(this, 3, B0, 3, 0.f);
	if (Stage == TEXT("office"))
	{
		Mark(D->Desk()); if (Y()->Sheet.Rows.Num() || bAct) return; Take(TEXT("Ask about the ship"), D->Desk(), 2.4f, 0.f, [this] { bAct = true; Ask(TEXT("CLERK"), TEXT("One container, no papers, no questions. Six hundred."), { TEXT("Four. And you never saw it"), TEXT("Six hundred is fine"), TEXT("What if it knocks?") }, [this](int32) { After(2.8f, [this] { Ask(TEXT("CLERK"), TEXT("What's in it? I have to write something."), { TEXT("Accordions"), TEXT("Money"), TEXT("My brother, probably") }, [this](int32 K) { if (K) Wrong++; Say(TEXT("CLERK"), TEXT("Accordions. Again. Fine.")); Say(TEXT("NICK"), TEXT("There's a crane?")); Say(TEXT("CLERK"), TEXT("There's a crane. The man's asleep. The key's in it.")); Go(TEXT("crane"), TEXT("Set the container down on pad B with the crane"), FVector(5200., 55460., 0.)); }); }); }); });
	}
	else if (Stage == TEXT("crane"))
	{
		if (D->bSeated) Mark(D->Pad()); else Mark(FVector(5660., 55460., 0.)); if (D->Working() && !D->bSeated) { Y()->Tip = TEXT("Wait"); return; } Y()->Tip = D->bSeated ? TEXT("W A S D moves it, Space and Shift go up and down, F takes hold and lets go, E gets out") : TEXT("The ladder is on the crane's leg. Or wake the crane man");
		if (!D->bSeated) Take(TEXT("Let the crane man do it"), FVector(5660., 55460., 0.), 4.f, .8f, [this, D] { Wrong++; Say(TEXT("CRANE MAN"), TEXT("Sure. It's only my job.")); D->Order(Box, D->Pad(), nullptr); });
		if (IsValid(Box) && !Box->bLifted && FVector::Dist2D(Box->GetActorLocation(), D->Pad()) < 330. && Box->GetActorLocation().Z < 30.) { if (D->bSeated) D->Leave(); Say(TEXT("CRANE MAN"), TEXT("On pad B. It's nearly straight. I've seen worse.")); Go(TEXT("car"), TEXT("Drive the car into the container")); } else if (Box && Box->GetActorLocation().Z < -300.) Fail(TEXT("THAT WAS THE CONTAINER"));
	}
	else if (Stage == TEXT("car")) { if (!V) { Won(); return; } const bool bIn = Box->Holds(V->GetActorLocation()) && FMath::Abs(Box->In(V->GetActorLocation()).Y) < Box->Size.X * .5 - V->Size.X * .5 + .6; Mark(N()->Car == V ? bIn ? FVector(0) : Box->Mouth(4.) : V->GetActorLocation()); Y()->Tip = bIn ? TEXT("That's far enough. Get out") : TEXT(""); if (bIn && !N()->Car && !Box->Holds(N()->GetActorLocation())) Go(TEXT("doors"), TEXT("Get out and shut the doors"), Box->Mouth()); }
	else if (Stage == TEXT("doors")) { Mark(Box->Mouth()); Take(TEXT("Shut the doors"), Box->Mouth(), 3.f, .6f, [this, V] { Box->Swing(true); V->bKeep = true; if (V->Hp < 60.f) Wrong++; Did(this, TEXT("boat"), FMath::Clamp(2 - Wrong, 0, 2)); Go(TEXT("shut")); }); } else if (Stage == TEXT("shut") && T > 1.6f) Won();
}

// ---- the planning wall -----------------------------------------------------------------------------------------------
void ADHBank::Wall()
{
	FDHSheet Q; Q.Title = TEXT("The Mercer Savings Bank"); auto Row = [&](const FString& L, const FString& R, const FString& U, TFunction<void()> Do = nullptr) { Q.Rows.Add({ L, R, U, bool(Do), Do }); }; static const TCHAR* Wn[] = { TEXT("The front door"), TEXT("The roof"), TEXT("The back wall") }; const int32 Way = FMath::Clamp(Prep(this, TEXT("way")), 1, 3);
	if (Y()->Night > 0)
	{
		Q.Foot = TEXT("Three ways in"); auto Pick = [this](int32 K) { return [this, K] { Did(this, TEXT("way"), K); static const TCHAR* L[][4] = { { TEXT("NICK"), TEXT("The front door."), TEXT("DANNY"), TEXT("Dispatch here. Over. Was that good?") }, { TEXT("NICK"), TEXT("The roof."), TEXT("DANNY"), TEXT("Again?") }, { TEXT("NICK"), TEXT("The wall."), TEXT("DANNY"), TEXT("Finally. Something we're good at.") } }; const auto& X = L[K - 1]; Say(X[0], X[1]); Say(X[2], X[3]); Won(); }; };
		Row(TEXT("The front door: in uniform, answering an alarm you set off yourself"), TEXT(""), TEXT("Danny plays the dispatcher. He's been practicing"), Pick(1)); Row(TEXT("The roof: down through the skylight on a rope, without a sound"), TEXT(""), TEXT("Danny holds the rope. He bought it himself"), Pick(2)); Row(TEXT("The back wall: hook the truck to the steel door and pull"), TEXT(""), TEXT("Danny looks after the truck"), Pick(3));
		static const TCHAR* E[] = { TEXT("You never got a good look at the guards"), TEXT("You know about most of the guards"), TEXT("You know every guard. Fewer of them are awake") }; static const TCHAR* P[] = { TEXT("No alarm plans to speak of"), TEXT("Half the alarm plans"), TEXT("The alarm plans. The cameras are off, and there's more time") }; static const TCHAR* L[] = { TEXT("The alarm line was left the way it was"), TEXT("The alarm line is cut. Nearly"), TEXT("The alarm line is cut. They'll be slow") }; static const TCHAR* B[] = { TEXT("The ship is waiting. Probably"), TEXT("There's a place on the ship"), TEXT("The ship is paid for, and half the roadblocks look the other way") }; Row(TEXT("What you've got:"), TEXT(""), TEXT("")); Row(E[FMath::Clamp(Prep(this, TEXT("eyes")), 0, 2)], TEXT(""), TEXT("")); Row(P[FMath::Clamp(Prep(this, TEXT("plans")), 0, 2)], TEXT(""), TEXT("")); Row(L[FMath::Clamp(Prep(this, TEXT("line")), 0, 2)], TEXT(""), TEXT("")); Row(B[FMath::Clamp(Prep(this, TEXT("boat")), 0, 2)], TEXT(""), TEXT(""));
		FString Wy; if (FParse::Value(FCommandLine::Get(), TEXT("Way="), Wy)) Q.Pick = Wy == TEXT("front") ? 0 : Wy == TEXT("roof") ? 1 : 2; Q.Cancel = [] {}; Y()->Ask(Q); return;
	}
	Q.Foot = TEXT("It's on the wall. That doesn't mean it's a good idea"); Q.Cancel = [] {}; const float Rest = S()->Times.FindRef(TEXT("bank")); if (Rest > 0.f) { Row(FString::Printf(TEXT("They're still counting. Come back in %d minutes"), FMath::CeilToInt(Rest / 60.f)), TEXT(""), TEXT("")); Y()->Ask(Q); return; } if (!Prep(this, TEXT("looked"))) { Row(TEXT("Nobody has been inside since the last time. Go and look round"), TEXT(""), TEXT("")); Y()->Ask(Q); return; }
	ToNight(); auto Turn = [this](const TCHAR* W, int32 Most) { const FString K = W; return [this, K, Most] { Did(this, *K, (Prep(this, *K) + 1) % (Most + 1)); Wall(); }; }; Row(FString::Printf(TEXT("%d guards, %d cameras. The police need about %d seconds"), GuardsN, CamsN, More), TEXT(""), TEXT("")); static const TCHAR* Lk[] = { TEXT("an old lock"), TEXT("a good lock"), TEXT("a new lock") }; Row(FString::Printf(TEXT("The vault has %s. It takes a while"), Lk[Lock]), TEXT(""), TEXT("")); Row(TEXT("The way in"), Wn[Way - 1], TEXT("Press to change it"), [this, Way] { Did(this, TEXT("way"), Way % 3 + 1); Wall(); });
	if (UDHFolk* Fo = UDHFolk::Get(this)) if (Fo->Cards() > 0) Row(TEXT("People you know"), FString::Printf(TEXT("%d"), Fo->Cards()), TEXT("Where they go, and when"), [this, Fo] { Fo->Wall([this] { Wall(); }); });
	static const TCHAR* Dn[] = { TEXT("He carries bags"), TEXT("He brings the truck round to the back"), TEXT("He keeps watch, and buys you 30 seconds") }; static const TCHAR* Rn[] = { TEXT("She stays out of it"), TEXT("She gets the plans"), TEXT("She keeps the alarm company talking") }; static const TCHAR* Ru[] = { TEXT(""), TEXT("One guard and one camera less, and the lock goes quicker"), TEXT("35 seconds more before the police are there") }; if (S()->Level(TEXT("hand"))) Row(TEXT("Danny"), Dn[Prep(this, TEXT("danny")) % 3], TEXT("Press to change it"), Turn(TEXT("danny"), 2)); else Row(TEXT("Danny"), TEXT("He doesn't work here yet"), TEXT("")); Row(TEXT("Ruth"), Rn[Prep(this, TEXT("ruth")) % 3], Ru[Prep(this, TEXT("ruth")) % 3], Turn(TEXT("ruth"), 2)); Row(TEXT("That's the plan"), TEXT(""), TEXT("Then drive to the bank"), [this] { Did(this, TEXT("set"), 1); Y()->Tell(TEXT("Now it's a plan. The bank is on Mercer, three blocks east")); Y()->Job(TEXT("bank")); }); Y()->Ask(Q);
}
void ADHBank::Plan(float Dt) { const FVector P = UDHGarage::At(1.1, 2.3, 4.56); Mark(P); if (!Y()->Sheet.Rows.Num()) Take(TEXT("Look at the planning wall"), P, 2.6f, 0.f, [this] { Wall(); }); }

// ---- the front door --------------------------------------------------------------------------------------------------
void ADHBank::Knock(int32 I)
{
	auto Bad = [this] { static const TCHAR* W[] = { TEXT("Huh."), TEXT("Is that a joke? It's late for a joke."), TEXT("...Right.") }; Say(TEXT("GUARD"), W[Wrong % 3]); Wrong++; Cover -= .42f; }; auto Then = [this, I, Bad](int32 K) { if (K) Bad(); if (Cover <= 0.f) { Alarm(nullptr); Go(TEXT("fight"), TEXT("Put the guards to sleep")); return; } if (I == 0 || (I == 1 && K)) After(3.f, [this, I] { Knock(I + 1); }); else After(2.2f, [this] { SendBack(); }); };
	if (I == 0) Ask(TEXT("GUARD"), TEXT("That was quick. Who called it in?"), { TEXT("The box did. It rings at our desk too"), TEXT("I was in the neighborhood"), TEXT("Nobody. I just like banks") }, Then); else if (I == 1) Ask(TEXT("GUARD"), TEXT("You want us out here with you?"), { TEXT("In the back room, all of you. Until I say so"), TEXT("Sure. Bring the vault"), TEXT("Actually, could one of you hold the door?") }, Then); else Ask(TEXT("GUARD"), TEXT("Funny. I don't know your face."), { TEXT("It's a wet night and a long shift. Neither do I"), TEXT("I have one of those faces"), TEXT("It's not mine") }, Then);
}
void ADHBank::SendBack()
{
	if (bLoud) return; Say(TEXT("GUARD"), TEXT("You heard the officer. Carl, bring the cards.")); static const double P[][2] = { { 2.2, 11.4 }, { 3.4, 11.6 }, { 2., 12.4 }, { 3., 12.3 } }; int32 I = 0; for (ADHPerson* M : Up()) { if (FRoute* R = Routes.Find(M)) { R->Beat.Reset(); R->bAsleep = false; } M->bSitting = false; Send(M, FVector2D(P[I % 4][0], P[I % 4][1]), 1.7f); I++; } Go(TEXT("herd"), TEXT("Follow them to the back room"), At(5., 9.));
}
void ADHBank::Front(float Dt)
{
	ADHNick* Nk = N(); if (Stage != TEXT("fight") && Stage != TEXT("box") && Stage != TEXT("car") && Stage != TEXT("answer")) Watch(Dt); if (bLoud && Stage != TEXT("fight")) Go(TEXT("fight"), TEXT("Put the guards to sleep"));
	if (Stage == TEXT("box")) { const FVector P = At(22.3, 14.6); Mark(P); Take(TEXT("Hold to set off the alarm"), P, 2.2f, 1.6f, [this, P] { C()->Sound(TEXT("breaker"), P, 1.f); Bell = C()->Loop(TEXT("car_alarm"), RootComponent, 6000.f); if (Bell) { Bell->SetUsingAbsoluteLocation(true); Bell->SetWorldLocation(P + FVector(0, 0, 200.)); Bell->SetVolumeMultiplier(.35f); } After(7.f, [this] { if (Bell) { Bell->Stop(); Bell = nullptr; } }); Say(TEXT("DANNY"), TEXT("Uh, this is dispatch. This is the police dispatch. There's an alarm at the bank. One car is plenty. Over and out. Over.")); const FVector Q = At(3., 20.5); Unit = C()->Spawn(TEXT("interceptor"), FVector2D(Q) * .01, FVector2D(1, 0), true, FLinearColor(.45f, .46f, .47f)); Unit->bKeep = Unit->bStolen = true; Unit->bLocked = false; Go(TEXT("car"), TEXT("Answer it. Get in the police car"), Q); }); }
	else if (Stage == TEXT("car")) { if (!IsValid(Unit)) { Fail(TEXT("THE CAR IS GONE")); return; } Mark(Unit->GetActorLocation()); if (Nk->Car == Unit) { Nk->Car->bSiren = true; Go(TEXT("answer"), TEXT("Answer the alarm. Stop in front of the bank"), At(12., -6.)); } }
	else if (Stage == TEXT("answer")) { if (!IsValid(Unit) || Unit->Hp <= 0.f) { Fail(TEXT("THE CAR IS SCRAP")); return; } Mark(Nk->Car == Unit ? At(12., -6.) : Unit->GetActorLocation()); C()->Heat = 0.f; C()->Wanted = 0; if (Nk->Car == Unit && Within(At(12., -6.), 13.) && FMath::Abs(Unit->Speed) < 1.5f) { Unit->bSiren = false; Say(TEXT("RADIO"), TEXT("Car nine is at the bank. Car nine likes banks.")); Go(TEXT("door"), TEXT("Go to the front door"), At(12., -1.)); } }
	else if (Stage == TEXT("door")) { Mark(At(12., -1.)); if (!Nk->Car && Within(At(12., -.6), 2.4)) { Open(TEXT("front")); for (ADHPerson* M : Up()) { if (FRoute* R = Routes.Find(M)) if (!R->bAsleep) { R->Beat.Reset(); Send(M, FVector2D(12., 1.9), 2.4f); break; } } Go(TEXT("talk")); Y()->Objective = TEXT("Tell them something"); After(2.6f, [this] { Knock(0); }); } }
	else if (Stage == TEXT("herd")) { Mark(At(5., 9.)); int32 In2 = 0, All = 0; for (ADHPerson* M : Up()) { All++; if (Room(Uv(M->GetActorLocation())) == TEXT("guard")) In2++; } if (In2 >= All || T > 26.f) { for (ADHPerson* M : Up()) if (Room(Uv(M->GetActorLocation())) != TEXT("guard")) GetOff(M, At(3., 12.)); Go(TEXT("lock"), TEXT("Lock them in"), At(5., 9.6)); } }
	else if (Stage == TEXT("lock")) { Mark(At(5., 9.6)); Take(TEXT("Shut the door and turn the key"), At(5., 9.6), 2.2f, 1.f, [this] { Open(TEXT("guard"), false); C()->Sound(TEXT("lock"), At(5., 10.), 1.f); Say(TEXT("NICK"), TEXT("It's for your own safety.")); for (ADHPerson* M : Up()) Routes.Remove(M); bKeys = true; CamsN = 0; if (!bReal) { Go(TEXT("vault")); return; } RealOne = ADHPerson::Make(this, At(12., -3.5, 0.), 90.f, 0, true); RealOne->bCop = false; Lead(RealOne, { At(12., -2.5, 0.), At(12., 1.5), At(12., 3.6) }, 1.4f); Go(TEXT("real"), TEXT("That's a real one. Get rid of him")); }); }
	else if (Stage == TEXT("real"))
	{
		if (!IsValid(RealOne) || RealOne->Mood == ADHPerson::Down) { if (T > .5f) { Alarm(nullptr); Go(TEXT("vault")); } return; } Mark(RealOne->GetActorLocation() - FVector(0, 0, 95.)); if (Y()->Sheet.Rows.Num() || bAct) return; if (!Along(RealOne) && FVector::Dist2D(RealOne->GetActorLocation(), Nk->GetActorLocation()) < 420.) { bAct = true; Ask(TEXT("OFFICER"), TEXT("Dispatch says there's one car here. I'm the one car."), { TEXT("Then we're both on overtime. Go home, I'll write it up"), TEXT("There's been a mistake. It's me"), TEXT("What dispatch?") }, [this](int32 K) { if (!K) Say(TEXT("OFFICER"), TEXT("You're a prince. I never saw the inside of it.")); else { Say(TEXT("OFFICER"), TEXT("I'm going to sit in my car and make a call.")); ClockOn(15.f); Y()->Tell(FString::Printf(TEXT("He's making a call. The police will be here in %d seconds"), FMath::RoundToInt(Law))); } Lead(RealOne, { At(12., 1.5), At(12., -4., 0.), At(-14., -4., 0.) }, 1.5f, [this] { if (IsValid(RealOne)) RealOne->Destroy(); RealOne = nullptr; }); Open(TEXT("front"), true); After(6.f, [this] { Open(TEXT("front"), false); }); Go(TEXT("vault")); }); }
	}
	else if (Stage == TEXT("fight")) { Watch(Dt); if (Up().Num()) Mark(Up()[0]->GetActorLocation() - FVector(0, 0, 95.)); else { bKeys = true; Go(TEXT("vault")); } }
}

// ---- down the rope ---------------------------------------------------------------------------------------------------
void ADHBank::Roof(float Dt)
{
	const FVector Me = N()->Where(); const double H = Me.Z * .01 - .95; const FVector2D Q = Uv(Me); const bool bRoof = H > 6.9 && H < 9.5 && Q.X > -.5 && Q.X < 24.5 && Q.Y > -.5 && Q.Y < 14.5, bIn = !Inside(Me).IsEmpty(); if (!bIn) Follow(Dt); const int32 Tools = S()->Has(TEXT("tools"));
	if (Stage == TEXT("roof")) { Mark(At(12., 7., 7.4)); Y()->Tip = H < 3. ? TEXT("There are ladders and fire escapes in the yards behind the houses") : TEXT(""); if (bRoof) Go(TEXT("open"), TEXT("Open the skylight"), Top()); }
	else if (Stage == TEXT("open")) { Mark(Top()); Take(TEXT("Hold to lift the skylight out"), Top(), 2.f, FMath::Max(2.5f, bFree ? 6.5f - 1.3f * Tools : 7.f - 2.f * Prep(this, TEXT("line"))), [this] { Open(TEXT("sky")); if (!IsValid(Rope)) Rope = Shape(this, RootComponent, TEXT("Cylinder"), TEXT("K1441"), At(12., 8.75, 4.9), FVector(.035, .035, 5.1)); Rope->SetVisibility(true); if (Danny()) { Say(TEXT("DANNY"), TEXT("It's a good rope. It's most of a rope.")); } Go(TEXT("rope"), TEXT("Go down the rope. Quietly"), Top()); }); }
	else if (Stage == TEXT("rope") || Stage == TEXT("sneak"))
	{
		if (!bIn) { Mark(Top()); if (Stage == TEXT("sneak")) Y()->Objective = TEXT("Go back in. Up the wall and down the rope"); if (bRoof) Take(TEXT("Go down the rope"), Top(), 2.f, 0.f, [this] { N()->Along({ At(12., 8.45, 8.5), At(12., 8.45, 1.2) }); if (Stage == TEXT("rope")) { if (Danny()) { Say(TEXT("NICK"), TEXT("Danny. It stops at two meters.")); Say(TEXT("DANNY"), TEXT("It's a metric rope.")); } Go(TEXT("sneak")); LineCd = 7.f; } }); return; }
		Watch(Dt); Y()->Objective = bLoud ? TEXT("Put the guards to sleep") : TEXT("Take the vault keys from the guards' room. Grab people from behind"); if (bLoud && Up().Num()) Mark(Up()[0]->GetActorLocation() - FVector(0, 0, 95.)); else Mark(At(6.1, 13.)); if (!bLoud || !Up().Num()) Take(TEXT("Take the vault keys"), At(6.1, 13.), 1.8f, .4f, [this] { bKeys = true; C()->Sound(TEXT("chain"), N()->Where(), .5f, 1.6f); Go(TEXT("vault")); });
	}
}

// ---- through the wall ------------------------------------------------------------------------------------------------
void ADHBank::CableTo(const FVector& A, const FVector& B, bool bShow) { if (!bShow) { if (IsValid(Cable)) Cable->SetVisibility(false); return; } if (!IsValid(Cable)) Cable = Shape(this, RootComponent, TEXT("Cylinder"), TEXT("K163"), A, FVector(.035, .035, 1.)); const FVector D = B - A; Cable->SetVisibility(true); Cable->SetWorldLocationAndRotation((A + B) * .5, FQuat::FindBetweenNormals(FVector::UpVector, D.GetSafeNormal())); Cable->SetWorldScale3D(FVector(.035, .035, D.Size() * .01)); }
void ADHBank::WallWay(float Dt)
{
	ADHNick* Nk = N(); ADHCar* V = C()->Truck; if (!V || V->Hp <= 0.f) { Fail(TEXT("YOUR TRUCK IS DEAD")); return; } const FVector Dr = At(12., 14.2, 1.1), Hk = V->GetActorLocation() - V->GetActorForwardVector() * (V->Size.X * 50.) + FVector(0, 0, 20.); const double G = FVector::Dist2D(Hk, Dr) * .01; if (bHooked) CableTo(Dr, Hk, true);
	if (Stage == TEXT("hook"))
	{
		const bool bThere = G < 9. && FMath::Abs(V->Speed) < 1.f && (V->GetActorForwardVector() | (V->GetActorLocation() - Dr).GetSafeNormal2D()) > .5; Mark(bThere ? At(12., 14.6) : Nk->Car == V ? At(12., 19.) : V->GetActorLocation()); Y()->Tip = bThere ? TEXT("Close enough. Get out") : TEXT("Tail to the door, nose to the street"); Y()->Objective = bThere ? TEXT("Hook the cable to the door") : TEXT("Back the truck up to the steel door behind the bank");
		if (bThere) Take(TEXT("Hook the cable to the door"), At(12., 14.6), 2.f, 1.2f, [this] { bHooked = true; C()->Sound(TEXT("chain"), At(12., 14.), 1.f); C()->Truck->bHandbrake = true; if (Danny()) Say(TEXT("DANNY"), TEXT("I put the handbrake on for you. For safety.")); Go(TEXT("brake"), TEXT("Get in the truck and pull")); });
	}
	else if (Stage == TEXT("brake")) { Mark(V->GetActorLocation()); if (Nk->Car != V) { Halt = 0.f; return; } V->bHandbrake = true; V->Throttle = 0.f; if (FMath::Abs(V->Speed) > .4f) V->Hull->SetPhysicsLinearVelocity(FVector(0, 0, V->Hull->GetPhysicsLinearVelocity().Z)); Y()->Objective = TEXT("The handbrake is on. Of course it is"); Y()->Offered(TEXT("Hold to let off the handbrake"), V->GetActorLocation(), 60.f, .9f, [this] { Go(TEXT("pull"), TEXT("Pull. Straight ahead, and don't be shy")); }); }
	else if (Stage == TEXT("pull"))
	{
		Mark(Nk->Car == V ? At(12., 40., 0.) : V->GetActorLocation()); if (G > 6.) V->Hull->AddForce((Dr - Hk).GetSafeNormal() * 100. * V->Mass * FMath::Min(6., (G - 6.) * 3.)); if (G > 14.) { bHooked = false; CableTo(FVector(0), FVector(0), false); Y()->Tip = TEXT("The cable came off"); Go(TEXT("hook")); return; }
		if (G > 8.6 && Nk->Car == V) { bHooked = false; CableTo(FVector(0), FVector(0), false); Torn(TEXT("plate")); C()->Sound(TEXT("crash"), Dr, 1.5f, .6f); C()->Sound(TEXT("clank"), Dr, 1.5f, .5f); Nk->Shake = 1.f; Open(TEXT("vault"), true); Say(TEXT("GUARD"), TEXT("The wall! Somebody's got the WALL!")); bLoud = true; Law = -1.f; ClockOn(10.f); Y()->Wanted(1); Bell = C()->Loop(TEXT("car_alarm"), RootComponent, 9000.f); if (Bell) { Bell->SetUsingAbsoluteLocation(true); Bell->SetWorldLocation(At(12., 6., 4.)); Bell->SetVolumeMultiplier(.5f); After(24.f, [this] { if (Bell) { Bell->Stop(); Bell = nullptr; } }); } for (ADHPerson* P : Up()) { if (FRoute* R = Routes.Find(P)) R->Beat.Reset(); Send(P, FVector2D(11. + FMath::FRand() * 2., 11.4), 3.2f); } Go(TEXT("fight"), TEXT("Put the guards to sleep"), At(12., 11.4)); }
	}
	else if (Stage == TEXT("fight")) { for (ADHPerson* P : Up()) { Mark(P->GetActorLocation() - FVector(0, 0, 95.)); if (P->Mood == ADHPerson::Wait && FVector::Dist(P->GetActorLocation(), Nk->GetActorLocation()) < 900.) { Routes.Remove(P); P->Attack(Nk); } } if (!Up().Num()) Go(TEXT("in"), TEXT("Look in the vault"), At(12., 12.)); }
	else if (Stage == TEXT("in")) { Mark(At(12., 12.)); if (!Nk->Car && Within(At(12., 12.), 2.6)) { Say(TEXT("NICK"), TEXT("It's open. It was already open.")); if (Part.IsEmpty()) { Bagged(); Go(TEXT("load")); } else Won(); } }
}
void ADHBank::Vault(float Dt)
{
	const FVector P = At(12., 9.5); if (Stage == TEXT("vault")) Watch(Dt); Y()->Objective = TEXT("Open the vault"); if (Inside(N()->Where()).IsEmpty() && WayIn == TEXT("roof")) { Stage = TEXT("sneak"); return; } Mark(P); if (bLoud && Up().Num() && Shut(TEXT("guard")) == false) { Y()->Objective = TEXT("Put the guards to sleep"); Mark(Up()[0]->GetActorLocation() - FVector(0, 0, 95.)); return; }
	const float Hold = bFree ? FMath::Max(3.f, (5.f + 4.f * Lock + (bKeys ? 0.f : 6.f)) * (Prep(this, TEXT("ruth")) == 1 ? .7f : 1.f) - 1.5f * S()->Has(TEXT("tools"))) : 1.6f; Take(bFree ? TEXT("Hold to work the lock") : TEXT("Turn the wheel"), P, 2.f, Hold, [this] { Open(TEXT("vault")); if (bFree || !bLoud) ClockOn(0.f); Y()->Bar = -1.f; Say(TEXT("NICK"), TEXT("It's open. It was already open.")); if (Part.IsEmpty()) { Open(TEXT("plate")); Bagged(); Go(TEXT("load")); if (Prep(this, TEXT("danny")) == 1 && Danny()) InPlace(); } else Won(); });
}

// ---- the money -------------------------------------------------------------------------------------------------------
void ADHBank::Bagged()
{
	Left = Total; Bags = 0; static const double P[][3] = { { 8., 1.2, 11. }, { 8., 1.2, 11.7 }, { 8., 1.2, 12.5 }, { 16.1, 1.2, 11. }, { 16.1, 1.2, 11.7 }, { 16.1, 1.2, 12.5 }, { 8., .55, 11. }, { 8., .55, 11.8 }, { 16.1, .55, 11. }, { 16.1, .55, 11.8 }, { 12.4, 1.08, 12.6 }, { 11.6, 1.08, 12.5 } }; for (int32 I = 0; I < Left && I < 12; I++) InVault.Add(Sack(this, RootComponent, At(P[I][0], P[I][2], P[I][1] + .20), I * 47.f));
	Crew.Reset(); auto Hire = [&](ADHPerson* M, float Slow, float Side) { if (!M || M->Mood == ADHPerson::Down) return; GetOff(M, At(14.6 - Side, 16.2)); FHand H; H.P = M; H.Slow = Slow; H.Side = Side; H.T = 3.f; Crew.Add(H); }; Hire(Danny(), 2.5f, 1.f); if (!bFree) Hire(Sal(), 4.f, -1.f); LineI = 0; LineCd = 6.f;
}
void ADHBank::Steal() { if (Left <= 0) return; Left--; if (InVault.Num()) { UStaticMeshComponent* M = InVault.Pop(); if (IsValid(M)) { TArray<USceneComponent*> K; M->GetChildrenComponents(true, K); for (USceneComponent* Q : K) Q->DestroyComponent(); M->DestroyComponent(); } } }
void ADHBank::Heap()
{
	ADHCar* V = C()->Truck; if (!V) return; while (OnIt.Num() > Bags) { UStaticMeshComponent* M = OnIt.Pop(); if (IsValid(M)) { TArray<USceneComponent*> K; M->GetChildrenComponents(true, K); for (USceneComponent* Q : K) Q->DestroyComponent(); M->DestroyComponent(); } } while (OnIt.Num() < Bags) { const int32 I = OnIt.Num(); OnIt.Add(Sack(V, V->Hull, V->Spot(FVector((I % 3 - 1) * .46, 1.2 + (I / 6) * .30, 1.55 + ((I / 3) % 2) * .44)), I * 63.f)); }
}
void ADHBank::Load(float Dt)
{
	ADHNick* Nk = N(); ADHCar* V = C()->Truck; if (!V || V->Hp <= 0.f) { Fail(TEXT("YOUR TRUCK IS DEAD")); return; } const bool bHere = FVector::Dist2D(V->GetActorLocation(), At(12., 16.)) < 1300.; const bool bBag = IsValid(Sacked) && Nk->Thing == Sacked; if (IsValid(Sacked) && !bBag) { /* dropped it */ if (!Sacked->bHeld && FVector::Dist2D(Sacked->GetActorLocation(), Tail()) < 250.) { Sacked->Destroy(); Sacked = nullptr; Bags++; Heap(); } else Mark(Sacked->GetActorLocation()); }
	static const TCHAR* L[][2] = { { TEXT("SAL"), TEXT("Lift with your knees, kid. Mine are gone. I'll point.") }, { TEXT("DANNY"), TEXT("He's not carrying anything! He's just pointing!") }, { TEXT("SAL"), TEXT("I carried this place for nine years.") }, { TEXT("NICK"), TEXT("Less talk. More bags.") }, { TEXT("DANNY"), TEXT("How many is enough? Is there an enough?") } }; if (!bFree) Hint(L, 5, 13.f, Dt);
	int32 Busy = 0; for (const FHand& H : Crew) Busy += H.State == 2; Y()->Objective = !bHere ? FString(TEXT("Bring the truck round to the back")) : Left <= 0 && !bBag && !Busy ? FString(TEXT("Get in the truck. That's all of it")) : FString::Printf(TEXT("Carry the bags to the truck (%d on it, %d left)"), Bags, Left + (bBag ? 1 : 0) + Busy); if (bHere && Bags >= 3 && Nk->Car == V) Y()->Tip = Left > 0 ? TEXT("Go, or get out and take some more. Every bag slows the truck down") : TEXT("Go"); else Y()->Tip.Reset();
	if (bBag) { Mark(Tail()); Take(TEXT("Put it on the truck"), Tail(), 2.4f, 0.f, [this] { if (N()->Thing != Sacked) return; N()->Thing = nullptr; Sacked->Destroy(); Sacked = nullptr; Bags++; Heap(); C()->Sound(TEXT("bodyfall_1"), Tail(), .6f); }); }
	else if (Left > 0) { if (!IsValid(Sacked)) Mark(Nk->Car == V && !bHere ? At(12., 18.) : bHere ? At(12., 12.) : V->GetActorLocation()); static const double P[][3] = { { 8.2, 11.8, 2.2 }, { 15.8, 11.8, 2.2 }, { 12., 12.5, 1.6 } }; if (!Nk->Carrying()) for (const auto& Q : P) if (Within(At(Q[0], Q[1]), Q[2] + .9)) { Take(TEXT("Take a bag"), At(Q[0], Q[1]), Q[2], .3f, [this] { if (IsValid(Sacked)) Sacked->Destroy(); Steal(); Sacked = ADHThing::Make(this, TEXT("bag"), TEXT("bag of money"), N()->GetActorLocation()); Sacked->Goods = TEXT("money"); Sacked->Hold(N()->GetRootComponent()); N()->Thing = Sacked; }); break; } } else Mark(V->GetActorLocation());
	for (FHand& H : Crew)
	{
		ADHPerson* P = H.P.Get(); if (!P || P->Mood == ADHPerson::Down) continue; H.T -= Dt; if (Along(P)) { P->Body().bCarry = H.State == 2; continue; }
		if (H.State == 0) { if (H.T > 0.f || Left <= 0 || !bHere) continue; H.State = 1; Lead(P, { At(12. + H.Side * .5, 15.), At(12. + H.Side * .5, 13.4), At(12. - H.Side * 3.2, 11.4) }, 1.9f); }
		else if (H.State == 1) { if (Left > 0) { Steal(); H.State = 2; H.Bag = Sack(P, P->GetRootComponent(), FVector(42., 0, 18.)); Lead(P, { At(12. - H.Side * 1.9, 13.2), At(12. + H.Side * .5, 14.6), Tail() + FVector(H.Side * 40., 0, -90.) }, 1.5f); } else { H.State = 0; H.T = 1.f; } }
		else { if (UStaticMeshComponent* M = H.Bag.Get()) { TArray<USceneComponent*> K; M->GetChildrenComponents(true, K); for (USceneComponent* Q : K) Q->DestroyComponent(); M->DestroyComponent(); } P->Body().bCarry = false; Bags++; Heap(); H.State = 0; H.T = H.Slow; Lead(P, { At(12. + H.Side * 2.6, 16.2) }, 1.6f); }
	}
	if (Nk->Car == V && !bBag && FVector::Dist2D(V->GetActorLocation(), At(12., 16.)) > (Left > 0 || T > 3.f ? 1900. : 1600.) && T > 1.f)
	{
		if (Bags < 3) { Y()->Tip = FString::Printf(TEXT("Not for %d bags"), Bags); return; } for (FHand& H : Crew) { if (H.State == 2) if (UStaticMeshComponent* M = H.Bag.Get()) { TArray<USceneComponent*> K; M->GetChildrenComponents(true, K); for (USceneComponent* Q : K) Q->DestroyComponent(); M->DestroyComponent(); } if (ADHPerson* P = H.P.Get()) { P->Body().bCarry = false; Routes.Remove(P); } } Crew.Reset(); if (Law > 0.f) { Law = -1.f; Y()->Clock = -1.f; } if (ADHPerson* D = Danny()) if (D->Mood != ADHPerson::Down) D->SitIn(V, 1); if (Part.IsEmpty()) { Y()->Wanted(2); Go(TEXT("run"), TEXT("Lose the police")); } else { const int32 K = Bags; Won(); (void)K; }
	}
}
void ADHBank::Run(float Dt)
{
	ADHNick* Nk = N(); ADHCar* V = C()->Truck; if (!V || V->Hp <= 0.f) { Fail(TEXT("YOUR TRUCK IS DEAD")); return; } if (Bags <= 0) { Fail(TEXT("THERE'S NO MONEY LEFT")); return; } Y()->Bar = Bags / float(FMath::Max(1, Total)); Y()->BarName = FString::Printf(TEXT("Bags on the truck: %d"), Bags); ThrowCd -= Dt; BlockCd -= Dt;
	if (!bFree) { if (ADHPerson* Sl = Sal()) if (Sl->Car != V && Sl->Mood != ADHPerson::Down) { Sl->SitIn(V, 3); Sl->bPerch = true; Sl->SetActorRelativeLocation(V->Spot(FVector(.05, 1.40, 1.20)) + FVector(0, 0, 43.)); } }
	const float Vs = FMath::Abs(V->Speed); if (Vs > 4.f) V->Hull->AddForce(-V->GetActorForwardVector() * FMath::Sign(V->Speed) * 33000. * Bags * FMath::Clamp(Vs / 18.f, 0.f, 1.3f)); if (Nk->Car != V) { Mark(V->GetActorLocation()); Y()->Objective = TEXT("Get back in the truck"); return; } const FVector Me = V->GetActorLocation();
	static const TCHAR* L[][2] = { { TEXT("RADIO"), TEXT("It's a tow truck. It's got a man sitting on it.") }, { TEXT("SAL"), TEXT("Drive smoother! I'm sitting on eighty thousand dollars!") }, { TEXT("DANNY"), TEXT("Throw them one! Throw them a bag!") }, { TEXT("SAL"), TEXT("Don't you dare throw them a bag!") }, { TEXT("RADIO"), TEXT("They're closing the avenues. Most of the avenues.") }, { TEXT("DANNY"), TEXT("Left! No. I don't know. Is it left?") }, { TEXT("NICK"), TEXT("I've lived here all my life, Danny.") }, { TEXT("RADIO"), TEXT("Everybody except traffic. Fine. Traffic too.") }, { TEXT("DANNY"), TEXT("I can smell the water. That's the water, right?") } }; if (!bFree) Hint(L, 9, 15.f, Dt);
	if (Bags > 2 && ThrowCd <= 0.f) { FDHDriver* B = nullptr; double Bd = 4800.; for (FDHDriver& D : C()->Drivers) if (D.bUnit && D.Halt <= 0.f && D.Car.IsValid()) { const FVector O = D.Car->GetActorLocation() - Me; if ((O | V->GetActorForwardVector()) < -200. && O.Size() < Bd) { Bd = O.Size(); B = &D; } } if (B && Vs > 5.f) { TWeakObjectPtr<ADHCar> Bc = B->Car; Y()->Offered(FString::Printf(TEXT("Throw a bag out behind you (%d left)"), Bags), Me, 60.f, 0.f, [this, Bc, V] {
		if (!Bc.IsValid()) return; Bags--; Heap(); ThrowCd = 3.5f; ADHThing* G = ADHThing::Make(this, TEXT("bag"), TEXT("bag of money"), Tail() + FVector(0, 0, 90.)); G->Goods = TEXT("lost"); G->Let(Tail() + FVector(0, 0, 90.), V->GetVelocity() * .3 - V->GetActorForwardVector() * 300. + FVector(0, 0, 250.)); C()->Sound(TEXT("whoosh"), V->GetActorLocation(), 1.f); for (FDHDriver& D : C()->Drivers) if (D.bUnit && D.Car.IsValid()) { if (D.Car == Bc) D.Halt = 14.f; else if (FVector::Dist(D.Car->GetActorLocation(), Bc->GetActorLocation()) < 1600.) D.Halt = 7.f; } if (!bThrew) { bThrew = true; Hurry(TEXT("RADIO"), TEXT("There's money on the road. I repeat, there's... I'm getting out.")); } }); } }
	if (!bFree) { Y()->Objective = TEXT("Three badges. Get the money to the pier"); const FVector P(6600., 55700., 0.); Mark(P); if (C()->Wanted < 3 && Me.Y < 53600.) Y()->Wanted(3); if (BlockCd <= 0.f) { BlockCd = 26.f + 8.f * Prep(this, TEXT("boat")); C()->AddDriver(true, 60., 150.); } if (Me.Y > 53600. && FMath::Abs(Me.X - 6600.) < 4000.) { Y()->Wanted(0); Won(); } }
	else { Y()->Objective = TEXT("Lose the police"); if (T > 4.f && C()->Wanted == 0 && C()->Heat < .45f) Go(TEXT("home"), FString::Printf(TEXT("Bring the money to the yard (%d bags)"), Bags), FVector(1700., -1900., 0.)); }
}
void ADHBank::Home(float Dt)
{
	ADHCar* V = C()->Truck; const FVector P(1700., -1900., 0.); if (!V || V->Hp <= 0.f) { Fail(TEXT("YOUR TRUCK IS DEAD")); return; } Mark(N()->Car == V ? P : V->GetActorLocation()); if (C()->Wanted > 0) { Go(TEXT("run"), TEXT("Lose the police")); return; }
	if (N()->Car == V && Within(P, 13.) && FMath::Abs(V->Speed) < 2.f) { Y()->Reward = Bags * 430; UE_LOG(LogTemp, Display, TEXT("BANK home with %d bags"), Bags); S()->Times.Add(TEXT("bank"), 2700.f); Did(this, TEXT("looked"), 0); Did(this, TEXT("set"), 0); Did(this, TEXT("seed"), FMath::RandRange(1, 1 << 20)); if (ADHPerson* D = Danny()) if (D->Car) D->StepOut(1.); Bags = 0; bOn = false; Stop(); Y()->Finish(); }
}

// ---- the ship --------------------------------------------------------------------------------------------------------
void ADHBank::Ship(float Dt)
{
	ADHDocks* D = ADHDocks::Get(this); if (!D) return; ADHNick* Nk = N(); ADHCar* V = C()->Truck; ADHPerson* Sl = Sal(); if (!Box) { Box = ADHBox::Make(this, 3, D->Pad(), 3, 0.f); if (Sl && !Sl->Car && Sl->Mood != ADHPerson::Down) GetOff(Sl, V->GetActorLocation() + V->GetActorRightVector() * 220. - FVector(0, 0, 90.)); } const FVector Mo = Box->Mouth(1.), In2 = Box->GetActorLocation() + FVector(0, 250., 20.); auto Near = [&](ADHPerson* P, const FVector& Q) { if (P && P->Mood != ADHPerson::Down) { if (P->Car) P->StepOut(1.); P->SetActorEnableCollision(true); if (FVector::Dist2D(P->GetActorLocation(), Q) > 2500.) GetOff(P, Q); else Lead(P, { Q }, 1.8f); } };
	if (Stage == TEXT("ship")) { Y()->Objective = TEXT("Drive to the open container"); Mark(Mo - FVector(0, 500., 0)); if (FVector::Dist2D(V->GetActorLocation(), Mo) < 1500. && FMath::Abs(V->Speed) < 1.5f) { Say(TEXT("DANNY"), TEXT("Bags in the box. Then the box on the boat. I made a list.")); Near(Danny(), Mo + FVector(420., -320., 0)); Near(Sl, Mo + FVector(-420., -260., 0)); Go(TEXT("throw")); } }
	else if (Stage == TEXT("throw"))
	{
		Y()->Objective = FString::Printf(TEXT("Throw the bags in the container (%d left)"), Bags); const bool bClose = FVector::Dist2D(V->GetActorLocation(), Mo) < 1700.; Mark(bClose ? Mo : V->GetActorLocation()); if (bClose) Take(TEXT("Hold to throw a bag in"), Mo, 4.5f, .55f, [this] {
			Bags--; Heap(); const int32 I = InBox.Num(); InBox.Add(Sack(Box, Box->GetRootComponent(), FVector((I % 4 - 1.5) * 62., 480. - (I / 4) * 60. + 0., 38.), I * 50.f)); C()->Sound(TEXT("bodyfall_1"), Box->GetActorLocation(), .8f); if (Bags == 1) { Say(TEXT("DANNY"), TEXT("There's one left up here.")); Say(TEXT("NICK"), TEXT("Is there? I don't see one.")); Say(TEXT("SAL"), TEXT("That's far enough, boys. Stand over there. No. Over there.")); Say(TEXT("SAL"), TEXT("Nine years I waited. I'm not waiting for a list.")); Go(TEXT("wait"), TEXT("Wait")); Y()->Tip = TEXT("He's going in to count it"); } });
	}
	else if (Stage == TEXT("wait")) { Y()->Tip = TEXT("He's going in to count it"); if (!Sl) { Go(TEXT("crane"), TEXT("Signal the crane")); return; } if (T > 5.f && !bAct) { bAct = true; if (Sl->Car) Sl->StepOut(1.); Lead(Sl, { Mo, In2 }, 1.7f, [this] { Say(TEXT("SAL"), TEXT("One. Two. Don't move. Three.")); Go(TEXT("shut"), TEXT("Shut the doors on him"), Box->Mouth()); }); } if (Stage == TEXT("wait") && T > 30.f) { GetOff(Sl, In2); Go(TEXT("shut"), TEXT("Shut the doors on him"), Box->Mouth()); } }
	else if (Stage == TEXT("shut")) { Mark(Mo); if (Box->Holds(Nk->GetActorLocation())) Y()->Tip = TEXT("From outside"); else Take(TEXT("Shut the doors on him"), Mo, 3.2f, .5f, [this, Sl] { Box->Swing(true); Say(TEXT("SAL"), TEXT("Hey. Hey! Who turned off the... Nick? NICK!")); Say(TEXT("DANNY"), TEXT("He's in there. With all of it. He's got what he wanted!")); if (Sl) { Routes.Remove(Sl); Sl->Mood = ADHPerson::Wait; } Go(TEXT("crane"), TEXT("Signal the crane")); }); if (T > 16.f && Sl && Stage == TEXT("shut")) { Say(TEXT("SAL"), TEXT("They're all here. You're not. Goodbye, Nick.")); Say(TEXT("NICK"), TEXT("It isn't loaded, Sal. You sold me the bullets.")); Routes.Remove(Sl); Sl->Hp = 70.f; Sl->bFoe = true; Sl->Attack(Nk); Go(TEXT("settle"), TEXT("Settle it with Sal")); } }
	else if (Stage == TEXT("settle"))
	{
		if (!Sl) { Go(TEXT("crane"), TEXT("Signal the crane")); return; } const bool bDown = Sl->Mood == ADHPerson::Down, bHeld = Nk->Body == Sl; Mark(bHeld ? Mo : bDown ? Sl->Lying() : Sl->GetActorLocation()); Y()->Objective = bHeld ? TEXT("Roll him in with the money") : bDown ? TEXT("Pick Sal up") : TEXT("Settle it with Sal"); if (bHeld || (bDown && Box->Holds(Sl->Lying()))) { auto Done = [this, Sl, Nk, In2] { if (Nk->Body == Sl) Nk->Body = nullptr; Sl->LayDown(In2 + FVector(0, 0, 60.)); Box->Swing(true); Say(TEXT("DANNY"), TEXT("He wanted to be with the money.")); Go(TEXT("crane"), TEXT("Signal the crane")); }; Take(TEXT("Put him in with the money"), Mo, 3.2f, .5f, Done); }
	}
	else if (Stage == TEXT("crane")) { const FVector P = Box->Mouth(6.) + FVector(600., 0, 0); Mark(P); if (!D->Working() && Box->Now > .9f) Take(TEXT("Wave to the crane man"), P, 5.f, .8f, [this, D, Sl] { Say(TEXT("CRANE MAN"), TEXT("It's knocking. I do boxes. I don't do knocking. Fine.")); if (Sl) { if (Sl->Mood == ADHPerson::Down) Sl->SetActorHiddenInGame(true); else { Sl->SetActorHiddenInGame(true); Sl->SetActorEnableCollision(false); Sl->GetCharacterMovement()->Deactivate(); } } D->Order(Box, D->Deck(), nullptr); Go(TEXT("watch"), TEXT("Watch it go")); }); }
	else if (Stage == TEXT("watch")) { Mark(Box->GetActorLocation()); if (!D->Working() && T > 2.f && !bThrew) { bThrew = true; T = 0.f; D->Horn(); } if (bThrew && T > 7.f) { Box->SetLifeSpan(60.f); Box->AttachToActor(D, FAttachmentTransformRules::KeepWorldTransform); Box = nullptr; InBox.Reset(); Bags = 0; Won(); } }
}

// ---- the robot that tests it -----------------------------------------------------------------------------------------
void ADHBank::Robot()
{
	ADHStory* Q = Y(); ADHNick* Nk = N(); RoboAt++; if (Q->Sheet.Rows.Num() || Nk->Busy()) return; ADHCar* V = C()->Truck; auto Put = [&](const FVector& P) { if (Nk->Car) Nk->GetOut(true); Nk->Put(P + FVector(0, 0, 105.), 90.f); }; auto Wheel = [&](ADHCar* K, const FVector& P, const FVector& F) { if (!K) return; if (Nk->Car != K) { if (Nk->Car) Nk->GetOut(true); Nk->GetIn(K); } K->Hull->SetPhysicsLinearVelocity(FVector(0)); K->Speed = 0.f; K->Place(FVector(P.X, P.Y, 5.), F); }; auto Hit = [&] { for (const FDHOffer& O : Q->Extra) { const FDHOffer X = O; X.Do(); return true; } return false; };
	if (Stage == TEXT("look")) { static const TCHAR* K[] = { TEXT("g0"), TEXT("g1"), TEXT("g2"), TEXT("c0"), TEXT("c1"), TEXT("c2"), TEXT("vault") }; if (RoboAt < 4) { Put(At(12., 4.)); return; } if (Seen.Num() < 7) { for (const TCHAR* X : K) if (!Seen.Contains(X)) { Seen.Add(X); break; } return; } Put(At(12., -4., 0.)); return; }
	if (Stage == TEXT("up") || Stage == TEXT("roof")) { Put(At(12., 4., 7.4)); return; } if (Stage == TEXT("down")) { Put(At(12., -4., 0.)); return; } if (Stage == TEXT("out")) { Put(Station(12., Seen.Contains(TEXT("rain")) ? -3. : 5.)); return; } if (Stage == TEXT("door") && Part == TEXT("desk")) { Put(Station(12., 3.)); return; }
	if (Stage == TEXT("car") && Part == TEXT("boat")) { ADHCar* K = Q->CarOf(TEXT("spare")); if (RoboAt < 6) Wheel(K, Box->GetActorLocation() + FVector(0, 100., 0), FVector(0, 1, 0)); else Put(Box->Mouth(4.)); return; }
	if (Stage == TEXT("crane") && Part == TEXT("boat") && ADHDocks::Get(this)->Working()) return; if (Stage == TEXT("car")) { Wheel(Unit, At(3., 20.5), FVector(1, 0, 0)); return; } if (Stage == TEXT("answer")) { Wheel(Unit, At(12., -6., 0.), FVector(1, 0, 0)); return; }
	if (Stage == TEXT("hook")) { if (RoboAt < 4) { Wheel(V, At(12., 14.2 + 4. + V->Size.X * .5, 0.), FVector(0, 1, 0)); return; } } if (Stage == TEXT("brake")) { if (Nk->Car != V) Nk->GetIn(V); else Hit(); return; } if (Stage == TEXT("pull")) { Wheel(V, At(12., 14.2 + 9.5 + V->Size.X * .5, 0.), FVector(0, 1, 0)); return; }
	if (Stage == TEXT("fight") || Stage == TEXT("settle") || (Stage == TEXT("sneak") && RoboAt > 8 && bLoud)) { for (ADHPerson* P : Up()) P->Hurt(200.f, FVector(1, 0, 0)); if (Stage == TEXT("settle") && Sal() && Sal()->Mood == ADHPerson::Fight) Sal()->Hurt(200.f, FVector(1, 0, 0)); if (Stage == TEXT("settle") && Sal() && Sal()->Mood == ADHPerson::Down && RoboAt > 4) Sal()->LayDown(Box->GetActorLocation() + FVector(0, 0, 90.)); if (Stage == TEXT("sneak")) return; }
	if (Stage == TEXT("load") && RoboAt == 1 && Bags == 0) { if (Nk->Car) Nk->GetOut(true); InPlace(); return; }
	if (Stage == TEXT("load") && Bags + 1 >= Total - 1 && !Nk->Thing) { if (RoboAt % 3 == 0) Wheel(V, At(12., 44., 0.), FVector(0, 1, 0)); return; } if (Stage == TEXT("load") && T > 45.f && Bags >= 3 && !Nk->Thing) { Wheel(V, At(12., 44., 0.), FVector(0, 1, 0)); return; }
	if (Stage == TEXT("run")) { if (!bFree) { if (RoboAt > 6) Wheel(V, FVector(6600., 54200., 0.), FVector(0, 1, 0)); else Wheel(V, V->GetActorLocation(), V->GetActorForwardVector()); } else if (Nk->Car != V) Nk->GetIn(V); return; } if (Stage == TEXT("home")) { Wheel(V, FVector(1700., -1900., 0.), FVector(0, 1, 0)); return; } if (Stage == TEXT("ship")) { Wheel(V, Box ? Box->Mouth(7.) : FVector(-3000., 55000., 0.), FVector(0, -1, 0)); return; }
	if (Stage == TEXT("wait") || Stage == TEXT("watch") || Stage == TEXT("shut") && Part == TEXT("boat") || Stage == TEXT("herd") || Stage == TEXT("talk") || Stage == TEXT("knees") || Stage == TEXT("hide")) return;
	if (Hit()) return; if (Q->bMarker) Put(Q->Marker - FVector(0, 0, 100.));
}
