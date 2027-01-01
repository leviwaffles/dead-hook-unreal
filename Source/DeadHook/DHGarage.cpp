#include "DHGarage.h"
#include "DHGoods.h"
#include "DHFolk.h"
#include "DHPaper.h"
#include "DHGrab.h"
#include "DHArms.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "DHBadge.h"
#include "DHBank.h"
#include "DHBus.h"
#include "DHDog.h"
#include "DHRoofs.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHDeep.h"
#include "DHDocks.h"
#include "DHKeep.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHThing.h"
#include "DHTow.h"
#include "DHTown.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"

UDHGarage* UDHGarage::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHGarage>() : nullptr; }
static double Near(const FVector& A, double X, double Y) { return FVector2D(A.X * .01 - X, A.Y * .01 - Y).Size(); }
struct FTruckThing { const TCHAR* Id; const TCHAR* Name; const TCHAR* What; int32 Cost[3]; int32 Most; };
static const FTruckThing Rig[] = { { TEXT("engine"), TEXT("Engine"), TEXT("more push up the hill, and a higher top speed"), { 900, 2000, 4000 }, 3 }, { TEXT("winch"), TEXT("Winch"), TEXT("hooks a car up faster"), { 600, 1400, 2800 }, 3 }, { TEXT("armor"), TEXT("Armor"), TEXT("steel where the paint was"), { 800, 1800, 3600 }, 3 }, { TEXT("ram"), TEXT("Ram bumper"), TEXT("what you hit gets the worst of it"), { 700, 1600, 3200 }, 3 }, { TEXT("bench"), TEXT("Workbench"), TEXT("cheaper, faster repairs"), { 900, 2200, 4800 }, 3 }, { TEXT("tools"), TEXT("Lock tools"), TEXT("opens cars without a sound, then without an alarm"), { 1100, 2600, 0 }, 2 }, { TEXT("scanner"), TEXT("Police scanner"), TEXT("patrol cars show on your map"), { 2400, 0, 0 }, 1 }, { TEXT("snatch"), TEXT("Snatch hook"), TEXT("grabs any car close by, parked or moving"), { 3500, 0, 0 }, 1 }, { TEXT("second"), TEXT("Second tow truck"), TEXT("a spare in the yard. Danny fetches cars with it"), { 6500, 0, 0 }, 1 } };

void UDHGarage::Rows(TArray<FRow>& Out, bool bTruck) const
{
	UDHState* S = UDHState::Get(this); ADHTown* T = ADHTown::Get(this); if (!S || !T) return;
	if (bTruck) { for (const FTruckThing& R : Rig) { FRow& Q = Out.AddDefaulted_GetRef(); Q.Id = R.Id; Q.Name = R.Name; Q.What = R.What; Q.Level = S->Has(R.Id); Q.Most = R.Most; Q.bTruck = true; Q.Cost = R.Cost[FMath::Min(Q.Level, R.Most - 1)]; } return; }
	const TSharedPtr<FJsonObject>* F; if (!T->Book || !T->Book->TryGetObjectField(TEXT("fix"), F)) return; for (const auto& K : (*F)->Values)
	{
		const auto O = K.Value->AsObject(); FRow& Q = Out.AddDefaulted_GetRef(); Q.Id = FString(K.Key); Q.Name = O->GetStringField(TEXT("name")); Q.What = O->GetStringField(TEXT("what")); Q.Most = O->GetIntegerField(TEXT("most")); Q.Level = S->Level(Q.Id); Q.Cost = O->GetIntegerField(TEXT("cost")) * (Q.Level + 1); FString Nd; if (O->TryGetStringField(TEXT("needs"), Nd) && !S->Level(Nd)) Q.Why = TEXT("needs the ") + (*F)->GetObjectField(Nd)->GetStringField(TEXT("name")).ToLower();
	}
	Out.Sort([](const FRow& A, const FRow& B) { return A.Cost < B.Cost; });
}
bool UDHGarage::Buy(const FRow& R)
{
	UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); if (!S || R.Level >= R.Most || !R.Why.IsEmpty() || !S->Pay(R.Cost)) return false; (R.bTruck ? S->Truck : S->Fix).Add(R.Id, R.Level + 1); S->Keep(); if (C) { C->Sound(TEXT("under_chime"), C->Nick()->Where(), .7f); Refit(C->Truck); } Dress(); return true;
}
void UDHGarage::Refit(ADHCar* T)
{
	UDHState* S = UDHState::Get(this); if (!T || !S) return; static TMap<TWeakObjectPtr<ADHCar>, FVector2D> Base; const FVector2D* B = Base.Find(T); if (!B) B = &Base.Add(T, FVector2D(T->Push, T->Top)); const int32 E = S->Has(TEXT("engine")); T->Push = B->X * (1. + .2 * E); T->Top = B->Y * (1. + .1 * E); T->Toughness = 2.5f + 1.5f * S->Has(TEXT("armor")); { const int32 Rm = S->Has(TEXT("ram")); for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != T) It->Beaten = Rm && FVector::Dist2D(It->GetActorLocation(), T->GetActorLocation()) < 900. ? 1.f + .5f * Rm : 1.f; if (Rm) T->Toughness += .7f * Rm; } if (T->Gear) T->Gear->Fast = 1.f + .45f * S->Has(TEXT("winch"));
}
/** Puts up what has been bought. */
void UDHGarage::Dress()
{
	UDHState* S = UDHState::Get(this); ADHTown* T = ADHTown::Get(this); if (!S || !T) return; bUp = true; const ADHStory* Ys = ADHStory::Get(this); const bool bHas = S->bOwn || (Ys && Ys->bHouse); const FTransform Low(FRotator(0., 180., 0.), At(0., 0., 0.) + FVector(0, 0, 456.)); auto Want = [&](const FString& N, bool b, const FTransform& At = FTransform::Identity) { if (!T->Find(N)) return; if (b == (T->Standing(N) != nullptr)) return; if (b) T->Put(N, At); else T->Take(N); };
	Want(TEXT("unowned"), !bHas); Want(TEXT("plug"), !bHas || !S->Level(TEXT("tunnel"))); Want(TEXT("liftfence"), !bHas || !S->Level(TEXT("lift")));
	Hang(); static const TCHAR* Fur[] = { TEXT("armory"), TEXT("bedroom"), TEXT("computer"), TEXT("heat"), TEXT("kitchen"), TEXT("lounge"), TEXT("office"), TEXT("shake"), TEXT("sign") }; for (const TCHAR* F : Fur) Want(FString(TEXT("fur_")) + F, bHas && S->Level(F) > 0); Want(TEXT("fur_cells"), bHas && S->Level(TEXT("cots")) > 0); Want(TEXT("fur_lights"), bHas && S->Level(TEXT("lights")) > 0); Want(TEXT("fur_lights_low"), bHas);
	for (const TCHAR* F : { TEXT("board"), TEXT("phone"), TEXT("ground"), TEXT("shelves"), TEXT("corners"), TEXT("rack"), TEXT("wall"), TEXT("extras") }) Want(FString(TEXT("fur_")) + F, bHas); Want(TEXT("fur_cup"), bHas && S->Level(TEXT("coffee")) > 0); for (const TCHAR* F : { TEXT("tunnel"), TEXT("bridges"), TEXT("lookout"), TEXT("floods"), TEXT("antenna"), TEXT("hangout"), TEXT("switch") }) Want(FString(TEXT("up_")) + F, bHas && S->Level(F) > 0);
	if (bHas && S->Level(TEXT("lift")) && !T->Standing(TEXT("lift"))) { Plate = T->Put(TEXT("lift"), Low); Lift = LiftWant = 0.f; WasLift = 0.f; if (Plate) Plate->SetActorLocation(Low.GetLocation() - FVector(0, 0, 453.)); } for (ADHDoor* D : T->Doors) if (D && D->Middle().X > 400. && D->Middle().X < 4300. && FMath::Abs(D->Middle().Y + 390.) < 60. && D->Middle().X > 2000.) D->Locked = bHas || D->Middle().X < 2400. ? FString() : FString(TEXT("Locked. Not yours"));
	// Danny, once he is hired
	ADHStory* Y = ADHStory::Get(this); (void)Y; // he comes by himself, see DHDanny
	// the cars that are his
	if (!Kept.Num() && S->Garage.Num() && Y && Y->Night <= 0) for (int32 I = 0; I < S->Garage.Num(); I++) CallCar(I);
}
static FVector Bay(int32 I) { return I < 3 ? FVector(650. + I * 330., -1100., 5.) : FVector(2500. + (I - 3) * 330., -1300., 5.); }
/** How far, and which way, the first has to go to be clear of the second; as boxes on the ground. */
static FVector2D Clear2(const ADHCar* A, const FVector2D& Pa, const ADHCar* B)
{
	const FVector2D D = Pa - FVector2D(B->GetActorLocation()); FVector2D X[2] = { FVector2D(A->GetActorForwardVector()).GetSafeNormal(), FVector2D(B->GetActorForwardVector()).GetSafeNormal() }; double Least = 1e9; FVector2D Out(0.); auto Half = [](const ADHCar* C, const FVector2D& F, const FVector2D& N) { return (FMath::Abs(FVector2D::DotProduct(F, N)) * C->Size.X * .5 + FMath::Abs(FVector2D::DotProduct(FVector2D(-F.Y, F.X), N)) * C->Size.Y) * 100.; };
	for (int32 I = 0; I < 4; I++) { const FVector2D F = X[I / 2], N = I & 1 ? FVector2D(-F.Y, F.X) : F; const double Q = FVector2D::DotProduct(D, N), In = Half(A, X[0], N) + Half(B, X[1], N) + 3. - FMath::Abs(Q); if (In <= 0.) return FVector2D(0.); if (In < Least) { Least = In; Out = N * (Q < 0. ? -In : In); } } return Out;
}
/** Two that he left in one another come back beside one another. */
void UDHGarage::Apart(ADHCar* V)
{
	const FVector2D P0(V->GetActorLocation()); FVector2D P = P0; for (int32 K = 0; K < 24; K++) { bool bHit = false; for (const ADHCar* O : Kept) if (IsValid(O) && O != V && !O->bHitched && FMath::Abs(O->GetActorLocation().Z - V->GetActorLocation().Z) < 200.) { const FVector2D M = Clear2(V, P, O); if (!M.IsZero()) { P += M; bHit = true; } } if (!bHit) break; }
	const FVector2D D = P - P0; if (D.IsNearlyZero() || D.Size() > 260.) return; const FVector A = V->GetActorLocation(); FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHApart), false, V); if (GetWorld()->SweepSingleByObjectType(H, A + FVector(0, 0, 40.), FVector(P, A.Z + 40.), V->GetActorQuat(), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeBox(FVector(V->Size.X * 48., V->Size.Y * 96., 30.)), Q)) return; V->SetActorLocation(FVector(P, A.Z), false, nullptr, ETeleportType::TeleportPhysics);
}
void UDHGarage::CallCar(int32 I) { UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); if (!S->Garage.IsValidIndex(I)) return; FDHOwned& O = S->Garage[I]; const bool bLeft = !O.At.IsZero(); /* where he left it */ const FVector P = bLeft ? FVector(O.At * 100., 5.) : Bay(I); const double Yr = FMath::DegreesToRadians(O.Yaw); ADHCar* V = C->Spawn(O.Kind, FVector2D(P.X, P.Y) * .01, bLeft ? FVector2D(FMath::Cos(Yr), FMath::Sin(Yr)) : FVector2D(0, -1), false, O.Colour); V->bMine = V->bKeep = V->bStolen = true; V->bLocked = false; V->Hp = O.Hp; V->Wear(O.Look); if (bLeft) Apart(V); Kept.SetNum(FMath::Max(Kept.Num(), I + 1)); Kept[I] = V; }
/** Everything owned and not carried hangs on the wall of the weapons room. */
void UDHGarage::Hang()
{
	for (AActor* A : Hung) if (IsValid(A)) A->Destroy(); Hung.Reset(); const UDHState* S = UDHState::Get(this); if (!S || !S->bOwn || S->Level(TEXT("armory")) < 1) return; int32 I = 0, More = 0;
	for (const FString& Id : FDHArms::All())
	{
		const FDHArm* A = FDHArms::Get(Id); if (!A || Id == TEXT("crowbar") || !S->HasArm(Id) || S->Carry.Contains(Id)) continue; const bool bChain = Id == TEXT("chain"), bLong = A->bBig && !bChain; FVector P; float Yaw = 180.f;
		if (A->Form != Id) { P = At(16.2 + More * .42, 5.2 + .14, 4.56 + (bLong ? 1.25 : 1.45)); More++; } else { P = At(20.2 - .13, 5.85 + (I % 4) * .98, 4.56 + (I < 4 ? 1.05 : 1.75) + (bLong && !A->bGun ? .1 : .35)); Yaw = A->bGun ? 180.f : 90.f; I++; }
		const FString Nm = bChain ? TEXT("link") : Id; UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Arms/arm_%s.arm_%s"), *Nm, *Nm)); for (int32 N = 0; M && N < (bChain ? 24 : 1); N++) { const double T = 2. * PI * N / 12.; AStaticMeshActor* X = GetWorld()->SpawnActor<AStaticMeshActor>(bChain ? P + FVector(1.5 * (N / 12), FMath::Cos(T) * 11., FMath::Sin(T) * 16. - 10.) : P, FRotator(0., Yaw, 0.)); if (!X) continue; X->SetMobility(EComponentMobility::Movable); X->GetStaticMeshComponent()->SetStaticMesh(M); X->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); if (bChain) X->SetActorRotation(FRotationMatrix::MakeFromZX(FVector(0, -FMath::Sin(T) * 11., FMath::Cos(T) * 16.), N & 1 ? FVector(1, 0, 0) : FVector(0, FMath::Cos(T), FMath::Sin(T))).Rotator()); Hung.Add(X); }
	}
}
void UDHGarage::KeepCar(ADHCar* V) { UDHState* S = UDHState::Get(this); if (!V || V->bMine || S->Garage.Num() >= Most) return; FDHOwned O; O.Kind = V->Kind; O.Colour = V->Paint; O.Hp = V->Hp; O.Look = V->Marks(); S->Garage.Add(O); V->bMine = V->bKeep = true; V->bLocked = false; Kept.Add(V); S->Keep(); if (ADHStory* Y = ADHStory::Get(this)) Y->Tell(TEXT("It's yours now. Sort of")); }
static int32 Price(const ADHCar* V) { return FMath::Max(20, FMath::RoundToInt(V->Pay * .35f * (.25f + .75f * V->Hp / 100.f) / 10.f) * 10); }
void UDHGarage::SellCar(int32 I) { UDHState* S = UDHState::Get(this); if (!S->Garage.IsValidIndex(I) || !Kept.IsValidIndex(I)) return; ADHCar* V = Kept[I]; const int32 P = IsValid(V) ? Price(V) : 100; if (IsValid(V)) { ADHNick* N = ADHCity::Get(this)->Nick(); if (N->Car == V) N->GetOut(true); V->Destroy(); } Kept.RemoveAt(I); S->Garage.RemoveAt(I); S->Earn(P); }

void UDHGarage::Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); ADHStory* Y = ADHStory::Get(this); if (!S || !C || !Y) return; const bool bFree = Y->Night <= 0 && Y->Phase == ADHStory::Play; const FVector Me = N->Where(); ADHCar* V = N->Car;
	if (V)
	{
		if (!bFree) return; if (V->bStolen && !V->bMine && V != C->Truck && FMath::Abs(V->Speed) < 2.f && FMath::Abs(Me.X) < 420. && FMath::Abs(Me.Y - 200.) < 600. && C->Wanted == 0) { const int32 P = Price(V); F.Add({ FString::Printf(TEXT("Sell it to Kessler  $%s"), *UDHState::Money(P)), .5f, 0., [this, V, N, S, C, P] { N->GetOut(true); V->bPaid = true; V->Destroy(); S->Earn(P); C->Sound(TEXT("under_chime"), N->Where(), .7f); } }); }
		if (S->bOwn && V != C->Truck && !V->bMine && !V->bHitched && Near(Me, 21., -14.) < 13. && C->Wanted == 0) F.Add({ TEXT("Keep this car"), .5f, 1., [this, V] { KeepCar(V); } });
		if (V->Hp < 97.f && FMath::Abs(V->Speed) < 1.f && (Near(Me, 18., -18.) < 12. || Near(Me, 12.6, -2.2) < 9.)) { const int32 B = S->Has(TEXT("bench")), P = FMath::CeilToInt((100.f - V->Hp) * (V == C->Truck ? 5.f : 3.f) * (1.f - .2f * B)); F.Add({ FString::Printf(TEXT("Repair it  $%d"), P), 2.4f - .6f * B, 2., [V, S, C, P] { if (!S->Pay(P)) { C->Tell(TEXT("Not enough money")); return; } V->Hp = 100.f; C->Sound(TEXT("clank"), V->GetActorLocation(), 1.f); } }); }
		return;
	}
	if (N->Carrying()) return;
	if (bFree)
	{
		if (Near(Me, FDHOffer::Flat(FVector(5.6, -31.2, 0.) * 100.).X * .01, -31.2) < 2.4 && Me.Z < 400. && Me.Z > -100.) { E.Add({ TEXT("Call for work"), 0.f, .5, [this] { Page = TEXT("jobs"); } }); if (C->Wanted > 0) F.Add({ TEXT("Have them look elsewhere  $400"), .6f, .5, [S, C] { if (S->Pay(400)) { C->Heat = 0.f; C->Wanted = 0; C->Tell(TEXT("They got a better call")); } else C->Tell(TEXT("Not enough money")); } }); }
		if (!S->bOwn && Near(Me, FDHOffer::Flat(FVector(25.3, -5.2, 0.) * 100.).X * .01, -5.2) < 3.) E.Add({ TEXT("Buy the warehouse  $5,000"), 1.f, .5, [this, S, C] { if (S->Pay(5000)) { S->bOwn = true; S->Keep(); Dress(); C->Tell(TEXT("It's yours. All of it leaks")); } else C->Tell(TEXT("Not enough money")); } });
		if (Near(Me, FDHOffer::Flat(FVector(12.6, -2.2, 0.) * 100.).X * .01, -2.2) < 2.6 && Me.Z < 300. && Me.Z > -100.) { E.Add({ TEXT("Work on the truck"), 0.f, .5, [this] { Page = TEXT("truck"); } }); } if (S->bOwn) { const FVector Q = Me - FVector(0, 0, 90.); const bool bHigh = Q.Z > 300. && Q.Z < 720.; auto Spot = [&](double U, double W, const TCHAR* T, const TCHAR* P, bool bUpper = true) { if ((bUpper ? bHigh : Q.Z > -100. && Q.Z < 300.) && FVector::Dist2D(Q, FDHOffer::Flat(At(U, W))) < 170.) { const FString Pg = P; E.Add({ T, 0.f, .6, [this, Pg] { Page = Pg; } }); } }; Spot(1.4, 14.65, TEXT("Upgrades and your cars"), TEXT("garage")); Spot(5.8, 7.15, TEXT("Upgrades and your cars"), TEXT("garage")); Spot(-1.1, 8.3, TEXT("Fix up the place"), TEXT("garage"), false); Spot(9., 1.5, TEXT("Call for work"), TEXT("jobs")); if (bHigh && FVector::Dist2D(Q, FDHOffer::Flat(At(2.7, 8.6))) < 150.) E.Add({ TEXT("Open the safe"), 0.f, .45, [this] { Safe(this); } });
			if (bHigh && FVector::Dist2D(Q, FDHOffer::Flat(At(4., 7.75))) < 115.) { if (S->Level(TEXT("computer"))) E.Add({ TEXT("Find a car"), 0.f, .52, [C] { C->Finder(); } }); else E.Add({ TEXT("Get a computer that finds any car"), 0.f, .52, [this] { Page = TEXT("garage"); } }); }
			if (bHigh && FVector::Dist2D(Q, FDHOffer::Flat(At(25.3, 4.6))) < 190.) E.Add({ TEXT("Sleep"), 1.f, .7, [this, N, C, S] { if (C->Wanted > 0) { C->Tell(TEXT("Not with that noise outside")); return; } N->Hp = 100.f; C->Heat = 0.f; for (auto& H : S->Heat) H.Value = FMath::Max(0.f, H.Value - .35f); if (UDHPaper* Pp = UDHPaper::Get(this)) Pp->Roam(); if (ADHKeep* K = ADHKeep::Get(this)) K->Slept(); S->Keep(); C->Tell(TEXT("Slept. It's still raining")); } }); if (bHigh && FVector::Dist2D(Q, FDHOffer::Flat(At(15.3, 3.9))) < 180. && S->Level(TEXT("kitchen"))) E.Add({ TEXT("Eat something"), .8f, .7, [N, C, S] { N->Hp = 100.f; S->Food = FMath::Min(13, S->Food + 6); S->Keep(); C->Tell(FString::Printf(TEXT("Beans and eggs. You feel better, and there are %d plates for the rooms"), S->Food)); } });
			if (bHigh && S->Level(TEXT("armory"))) { if (FVector::Dist2D(Q, FDHOffer::Flat(At(19.3, 7.5))) < 170.) E.Add({ TEXT("The rack"), 0.f, .5, [this] { FDHArms::Rack(this); } }); if (FVector::Dist2D(Q, FDHOffer::Flat(At(16.3, 8.6))) < 150.) E.Add({ TEXT("Workbench"), 0.f, .55, [this] { FDHArms::Bench(this); } }); }
			if (UDHFolk* Fo = UDHFolk::Get(this)) if (!ADHBank::Known(this) && Fo->Cards() > 0 && FVector::Dist2D(Q, FDHOffer::Flat(At(1.1, 2.3))) < 190. && bHigh) E.Add({ TEXT("Look at the planning wall"), 0.f, .5, [Fo] { Fo->Wall(); } });
			if (ADHBank::Known(this) && FVector::Dist2D(Q, FDHOffer::Flat(At(1.1, 2.3))) < 190. && bHigh) E.Add({ TEXT("Look at the planning wall"), 0.f, .5, [this] { if (ADHBank* Bk = ADHBank::Get(this)) Bk->Wall(); } });
			if (UDHPaper* Pp = UDHPaper::Get(this)) { const FVector Lv = FDHOffer::Flat(ADHKeep::Lever()) - Q; if (S->Level(TEXT("switch")) && bHigh && Lv.Size2D() < 135. && (Lv.GetSafeNormal2D() | N->GetActorForwardVector()) > .62) { const bool bOff = Pp->IsDown(); if (Pp->Cover <= 0.f) E.Add({ TEXT("Lift the cover"), 0.f, .2, [Pp, C] { Pp->Cover = 5.f; C->Sound(TEXT("clank"), ADHKeep::Lever(), .3f, 1.5f); } }); else { Pp->Cover = FMath::Max(Pp->Cover, 1.2f); E.Add({ bOff ? TEXT("Push it up: everything as it was") : TEXT("Pull it down"), 0.f, .2, [Pp, N, bOff] { Pp->Pull(!bOff); N->Shake = FMath::Max(N->Shake, .15f); } }); } } if (bHigh && FVector::Dist2D(Q, FDHOffer::Flat(At(1.4, 14.65))) < 170.) F.Add({ TEXT("Old papers"), 0.f, .6, [Pp] { Pp->Archive(); } }); } if (IsValid(Plate) && (FVector::Dist2D(Q, FDHOffer::Flat(At(-9.5, 18.4))) < 330.)) E.Add({ Lift > 2.f ? TEXT("Send the elevator down") : TEXT("Send the elevator up"), 0.f, .8, [this] { LiftWant = Lift > 2.f ? 0.f : 4.53f; } }); }
	}
	// across the counters
	struct FShop { const TCHAR* Id; double X, Y; }; static const FShop Sh[] = { { TEXT("diner"), -50., 25.5 }, { TEXT("clothes"), -39., 25.5 }, { TEXT("pawn"), -9., 25.5 }, { TEXT("bar"), 31., 26.5 }, { TEXT("guns"), 51., 25.5 } }; auto Deal = [&](const FString& T, int32 P, TFunction<void()> Do) { E.Add({ FString::Printf(TEXT("%s  $%d"), *T, P), .4f, .4 + E.Num() * .01, [S, C, P, Do] { if (S->Pay(P)) { Do(); C->Sound(TEXT("under_chime"), C->Nick()->Where(), .6f); } else C->Tell(TEXT("Not enough money")); } }); }; auto DealF = [&](const FString& T, int32 P, TFunction<void()> Do) { F.Add({ FString::Printf(TEXT("%s  $%d"), *T, P), .4f, .4, [S, C, P, Do] { if (S->Pay(P)) { Do(); C->Sound(TEXT("under_chime"), C->Nick()->Where(), .6f); } else C->Tell(TEXT("Not enough money")); } }); };
	const UDHGrab* Gb = UDHGrab::Get(this); if (!Gb || Gb->Robbing() < 0) for (const FShop& Q : Sh) if (Near(Me, FDHOffer::Flat(FVector(Q.X, Q.Y, 0.) * 100.).X * .01, Q.Y) < 3.6 && Me.Z < 400.)
	{
		if (!FCString::Strcmp(Q.Id, TEXT("diner"))) { E.Add({ TEXT("Blue Comet Diner: something to eat"), 0.f, .4, [this] { FDHGoods::Counter(this, TEXT("diner")); } }); F.Add({ TEXT("Something to take along"), 0.f, .4, [this] { FDHGoods::Counter(this, TEXT("road")); } }); } else if (!FCString::Strcmp(Q.Id, TEXT("pawn"))) { F.Add({ TEXT("A first aid kit"), 0.f, .4, [this] { FDHGoods::Counter(this, TEXT("pawn")); } }); E.Add({ TEXT("The pawnshop: things to swing"), 0.f, .4, [this] { FDHArms::Sell(this, TEXT("Things to swing"), { TEXT("pan"), TEXT("knuckles"), TEXT("club"), TEXT("hockey"), TEXT("iron"), TEXT("bat"), TEXT("stick"), TEXT("shovel"), TEXT("wrench"), TEXT("chain"), TEXT("sledge"), TEXT("metal") }); } }); }
		else if (!FCString::Strcmp(Q.Id, TEXT("guns"))) { F.Add({ TEXT("The machine by the dryers"), 0.f, .4, [this] { FDHGoods::Counter(this, TEXT("machine")); } }); E.Add({ TEXT("Talk to Wayne, by the dryers"), 0.f, .4, [this] { FDHArms::Sell(this, TEXT("Wayne. Nothing here was ever here"), { TEXT("revolver"), TEXT("pump"), TEXT("beanbag") }); } }); }
		else if (!FCString::Strcmp(Q.Id, TEXT("bar"))) { E.Add({ TEXT("The Rookery: something to drink"), 0.f, .4, [this] { FDHGoods::Counter(this, TEXT("bar")); } }); if (bFree) DealF(TEXT("Dice: under seven or over?  Bet"), 50, [this, S, C] { const int32 A = FMath::RandRange(1, 6), B = FMath::RandRange(1, 6), D = FMath::RandRange(1, 6), G = FMath::RandRange(1, 6); C->Sound(TEXT("block"), C->Nick()->Where(), .5f, 1.6f); if (A + B > D + G) { S->Earn(100); C->Tell(FString::Printf(TEXT("You %d, him %d. You win $100"), A + B, D + G)); } else if (A + B == D + G) { S->Earn(50); C->Tell(FString::Printf(TEXT("%d each. Your money back"), A + B)); } else C->Tell(FString::Printf(TEXT("You %d, him %d. His"), A + B, D + G)); }); }
		else { Deal(TEXT("A dry coat. They won't know you"), 90, [C] { C->Heat = 0.f; C->Wanted = 0; }); F.Add({ TEXT("Shoes, and what goes underneath"), 0.f, .4, [this] { FDHGoods::Counter(this, TEXT("clothes")); } }); }
	}
}

void UDHGarage::NewClerk(int32 I)
{
	struct FC { double X, Y; int32 L; }; static const FC Q[5] = { { -50., 22.6, 6 }, { -39., 22.4, 1 }, { -9., 22.6, 1 }, { 31., 25., 6 }, { 51., 20.6, 3 } }; if (I < 0 || I > 4) return; while (Clerks.Num() <= I) Clerks.Add(nullptr); ADHPerson* O = Clerks[I]; if (IsValid(O) && O->Mood == ADHPerson::Wait && FVector::Dist2D(O->GetActorLocation(), FVector(Q[I].X * 100., Q[I].Y * 100., 0.)) < 90.) { O->Body().Fix = 0.f; return; } if (IsValid(O) && O->Mood != ADHPerson::Down && O->Mood != ADHPerson::Held && O->Mood != ADHPerson::Stowed && O->Mood != ADHPerson::Grabbed) { if (ADHCity* C = ADHCity::Get(this)) C->People.Remove(O); O->Destroy(); } ADHPerson* P = ADHPerson::Make(this, FVector(Q[I].X * 100., Q[I].Y * 100., 30.), 90.f, Q[I].L); P->Mood = ADHPerson::Wait; Clerks[I] = P;
}
/** The doors of the five shops one can walk into: which, and where the hinge is. */
static const struct { const TCHAR* Id; double X; } ShopDoors[] = { { TEXT("diner"), -45.80 }, { TEXT("clothes"), -43.35 }, { TEXT("pawn"), -5.80 }, { TEXT("bar"), 26.65 }, { TEXT("guns"), 46.65 } };

void UDHGarage::Tick(float Dt)
{
	if (ADHTown* Tw = ADHTown::Get(this)) if (const ADHCity* Cw = ADHCity::Get(this)) if (const ADHNick* Nw = Cw->Nick()) for (const auto& R : ShopDoors) // each swings in, out of the way of whoever comes near it, and back
	{
		ADHPiece* D = Tw->Standing(FString(TEXT("roomdoor_")) + R.Id); if (!D) continue; const FVector M(R.X * 100. + 57., 2987., 100.); if (FVector::Dist2D(M, Nw->Where()) > 6000.) continue; bool bNear = !Nw->Car && FVector::Dist(M, Nw->GetActorLocation()) < 190.; if (!bNear) for (const ADHPerson* Q : Cw->People) if (IsValid(Q) && !Q->Car && FVector::Dist(M, Q->GetActorLocation()) < 150.) { bNear = true; break; }
		const float Was = -D->GetActorRotation().Yaw, Now = FMath::FInterpConstantTo(Was, bNear ? 100.f : 0.f, Dt, bNear ? 344.f : 126.f); if (Now == Was) continue; D->SetActorRotation(FRotator(0., -Now, 0.)); if (Was < .5f && bNear) if (ADHCity* Cs = ADHCity::Get(this)) Cs->Sound(TEXT("door_open"), M, .16f, 1.4f);
	}
	ADHTown* T = ADHTown::Get(this); ADHCity* C = ADHCity::Get(this); UDHState* S = UDHState::Get(this); ADHStory* Y = ADHStory::Get(this); if (!T || !T->Ready() || !C || !C->Nick() || !S || !Y || Y->Phase == ADHStory::Off) return; if (!bUp && C->Truck) { Dress(); Refit(C->Truck); for (const auto& R : ShopDoors) { T->Put(FString(TEXT("room_")) + R.Id); T->Put(FString(TEXT("roomdoor_")) + R.Id, FTransform(FVector(R.X * 100., 2987., 16.))); } GetWorld()->SpawnActor<ADHBank>(); GetWorld()->SpawnActor<ADHDocks>(); GetWorld()->SpawnActor<ADHDeep>(); GetWorld()->SpawnActor<ADHKeep>(); GetWorld()->SpawnActor<ADHBus>(); GetWorld()->SpawnActor<ADHBadge>(); GetWorld()->SpawnActor<ADHRoofs>(); GetWorld()->SpawnActor<ADHDog>(); for (int32 I = 0; I < 5; I++) NewClerk(I); }
	if (IsValid(Plate) && Lift != LiftWant) { Lift = FMath::FInterpConstantTo(Lift, LiftWant, Dt, 1.1f); Plate->SetActorLocation(At(0., 0., 0.) + FVector(0, 0, 3. + Lift * 100.)); }
	Slow -= Dt; if (Slow > 0.f) return; const float D = .5f; Slow = D; for (auto& H : S->Heat) H.Value = FMath::Max(0.f, H.Value - D / 2100.f); for (int32 I = 0; I < Kept.Num() && I < S->Garage.Num(); I++) if (IsValid(Kept[I])) { FDHOwned& O = S->Garage[I]; const ADHCar* V = Kept[I]; O.Hp = V->Hp; O.Look = V->Marks(); if (V->IsHidden()) continue; const FVector P = V->GetActorLocation() * .01; if (V != ADHCity::Get(this)->Nick()->Car && !V->bHitched && FMath::Abs(V->Speed) < .3f && P.X > 1. && P.X < 56. && P.Y > -33. && P.Y < 23. && P.Z > -1. && P.Z < 3. && V->GetActorUpVector().Z > .8) { O.At = FVector2D(P); O.Yaw = V->GetActorForwardVector().Rotation().Yaw; } } Earn += D; if (Earn > 60.f) { Earn = 0.f; S->Keep(); }
}
void UDHGarage::Safe(const UObject* On)
{
	UDHState* S = UDHState::Get(On); ADHStory* Y = ADHStory::Get(On); ADHCity* C = ADHCity::Get(On); if (!S || !Y || !C) return; TWeakObjectPtr<const UObject> W = On; FDHSheet Q; Q.Title = TEXT("The safe"); auto Row = [&](const FString& T, int32 M, bool bCan) { Q.Rows.Add({ T, TEXT(""), TEXT(""), bCan, [W, S, C, M] { if (!W.IsValid()) return; const int32 K = FMath::Clamp(M, -S->Safe, S->Cash); S->Safe += K; S->Cash -= K; S->Keep(); C->Sound(TEXT("clank"), C->Nick()->Where(), .3f, 1.5f); Safe(W.Get()); } }); };
	for (int32 M : { 500, 2500 }) Row(FString::Printf(TEXT("Put $%s in"), *UDHState::Money(M)), M, S->Cash >= M); Row(TEXT("Put everything in"), S->Cash, S->Cash > 0); for (int32 M : { 500, 2500 }) Row(FString::Printf(TEXT("Take $%s out"), *UDHState::Money(M)), -M, S->Safe >= M); Row(TEXT("Take everything out"), -S->Safe, S->Safe > 0);
	Q.Foot = FString::Printf(TEXT("$%s in here, $%s in your pocket. What's in here stays here when you get arrested"), *UDHState::Money(S->Safe), *UDHState::Money(S->Cash)); Q.Cancel = [] {}; Y->Ask(Q);
}
