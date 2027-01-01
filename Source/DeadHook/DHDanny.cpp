#include "DHDanny.h"
#include "DHFolk.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DHArms.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHDocks.h"
#include "DHDog.h"
#include "DHGarage.h"
#include "DHHaul.h"
#include "DHWay.h"
#include "DHKeep.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHTow.h"
#include "DHTown.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

static const TCHAR* DName = TEXT("Danny"); static const float Slowness = 1.8f, Paces[] = { 1.f, .9f, .8f, .7f, .62f }, Slips[] = { .16f, .12f, .08f, .05f, .02f }, Benches[] = { 1.f, .8f, .6f, .45f }; static const int32 Tiers[] = { 0, 3, 8, 16, 28 }, Dearest = 3000, PaintCost = 90, PlateCost = 25, PlateFood = 5, Many = 8;
struct FSort { const TCHAR* Id; const TCHAR* Name; }; static const FSort Sorts[] = { { TEXT("chop"), TEXT("Taking cars apart") }, { TEXT("fix"), TEXT("Repairs") }, { TEXT("paint"), TEXT("Paint, wash and plates") }, { TEXT("feed"), TEXT("Feeding people") }, { TEXT("fetch"), TEXT("Towing") }, { TEXT("ship"), TEXT("The docks") }, { TEXT("shop"), TEXT("Shopping") } };
struct FTin { const TCHAR* Name; FLinearColor C; }; static const FTin Tins[] = { { TEXT("black"), FLinearColor(.012f, .013f, .016f) }, { TEXT("dark red"), FLinearColor(.16f, .012f, .014f) }, { TEXT("blue"), FLinearColor(.02f, .05f, .20f) }, { TEXT("silver"), FLinearColor(.30f, .31f, .32f) }, { TEXT("green"), FLinearColor(.02f, .10f, .05f) }, { TEXT("white"), FLinearColor(.42f, .42f, .41f) }, { TEXT("yellow"), FLinearColor(.40f, .27f, .01f) }, { TEXT("brown"), FLinearColor(.10f, .055f, .025f) } };
/** What comes off a car, in his order: how long the player would take, whether it is carried to the bench, and where he stands. */
struct FBit { const TCHAR* Name; float Long; bool bBig; double X, Z; int32 Wheel; bool bLow; };
static const FBit Bits[] = { { TEXT("door"), 2.6f, true, 1, -.1, -1, false }, { TEXT("door"), 2.6f, true, 1, .25, -1, false }, { TEXT("mirror"), .7f, false, 1, -.3, -1, false }, { TEXT("wheel"), 2.4f, true, 1, -.62, 1, true }, { TEXT("wheel"), 2.4f, true, 1, .62, 3, true }, { TEXT("trunk"), 2.2f, true, 0, 1.12, -1, false }, { TEXT("bumper"), 1.8f, true, 0, 1.12, -1, true }, { TEXT("plate"), .5f, false, 0, 1.12, -1, true }, { TEXT("lamp"), .8f, false, 0, 1.12, -1, false }, { TEXT("wheel"), 2.4f, true, -1, .62, 2, true }, { TEXT("door"), 2.6f, true, -1, .25, -1, false }, { TEXT("door"), 2.6f, true, -1, -.1, -1, false }, { TEXT("seats"), 2.f, true, -1, 0., -1, false }, { TEXT("steering"), 1.f, false, -1, -.15, -2, false }, { TEXT("dash"), 2.2f, true, -1, -.2, -1, false }, { TEXT("radio"), .9f, false, -1, -.2, -1, false }, { TEXT("wheel"), 2.4f, true, -1, -.62, 0, true }, { TEXT("fender"), 2.f, true, -1, -.7, -1, false }, { TEXT("hood"), 2.f, true, 0, -1.12, -1, false }, { TEXT("battery"), .8f, false, 0, -1.12, -1, false }, { TEXT("radiator"), 1.6f, true, 0, -1.12, -1, false }, { TEXT("engine"), 5.f, true, 0, -1.12, -1, false }, { TEXT("gearbox"), 3.5f, true, 0, -1.12, -1, true }, { TEXT("exhaust"), 2.2f, true, 0, 1.12, -1, true } };
static FString Lines(const FString& K)
{
	static const TMap<FString, TArray<const TCHAR*>> L = {
		{ TEXT("start"), { TEXT("Okay. Gloves on."), TEXT("This one? This one. Okay."), TEXT("I watched you do it. How hard can it be?"), TEXT("Nobody lean on it.") } }, { TEXT("done"), { TEXT("That was a car. Now it's a shelf."), TEXT("All of it's on the bench. I counted twice."), TEXT("Next one. I'm warmed up.") } }, { TEXT("back"), { TEXT("Where was I? The door. I was at the door."), TEXT("Back to it."), TEXT("Okay. It didn't grow back.") } }, { TEXT("taken"), { TEXT("Hey! I was working on that!"), TEXT("Okay. So we're keeping that one.") } }, { TEXT("ask"), { TEXT("This one's worth real money. Do I cut it?") } }, { TEXT("fixed"), { TEXT("Good as new. Newer, on the left."), TEXT("The dents are out. Most of them moved.") } }, { TEXT("washed"), { TEXT("It was blue the whole time?"), TEXT("Clean. There was a sandwich in there.") } }, { TEXT("wrong"), { TEXT("That's not the color. I grabbed the wrong can."), TEXT("Okay, it looked different wet. I'll do it again.") } }, { TEXT("painted"), { TEXT("Don't touch it. I touched it. Don't touch it."), TEXT("New color. New car, legally. No. Not legally.") } }, { TEXT("plated"), { TEXT("New plates. It's from New Jersey now.") } }, { TEXT("fed"), { TEXT("Dinner! Nobody get up."), TEXT("Everybody ate. One of them wants salt.") } }, { TEXT("nofood"), { TEXT("There's nothing left to give them.") } }, { TEXT("shopping"), { TEXT("I'm going to the store. Anybody want gum?") } }, { TEXT("shopped"), { TEXT("I kept the receipt. I don't know why."), TEXT("Got it all. They were out of gum.") } }, { TEXT("tow"), { TEXT("I'll get it. I know how the hook works now.") } }, { TEXT("towed"), { TEXT("One car. No new scratches. One new scratch.") } }, { TEXT("ship"), { TEXT("Down to the docks. Easy on the clutch.") } }, { TEXT("shipped"), { TEXT("It's in the box. I strapped it down twice.") } }, { TEXT("sold"), { TEXT("The van guy took it all. He never smiles.") } }, { TEXT("better"), { TEXT("I'm getting good at this. Don't tell Sal.") } },
		{ TEXT("on"), { TEXT("There's no door on this. I like a door."), TEXT("Where do I put my hands? No. Where else?"), TEXT("My mother had one rule. One."), TEXT("Is there a belt? There's no belt.") } } };
	const TArray<const TCHAR*>* A = L.Find(K); return A ? FString((*A)[FMath::RandRange(0, A->Num() - 1)]) : FString();
}
static FString Big(const FString& T) { return T.Left(1).ToUpper() + T.Mid(1); }
/** Asked when it is needed: before the game starts there is no command line yet, and the packed game would not start at all. */
static bool Trace() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("DannyTrace")); return b; } static bool High(const FVector& P) { return ADHKeep::High(P); }
static bool InHall(const FVector& P) { return P.X > 440. && P.X < 4220. && P.Y > -390. && P.Y < 2400. && P.Z < 360. && P.Z > -100.; }
static bool InYard(const FVector& P) { return P.Z < 300. && P.Z > -100. && ((P.X > 340. && P.X < 3060. && P.Y > -3060. && P.Y <= -390.) || (P.X >= 2900. && P.X < 4060. && P.Y > -1480. && P.Y <= -390.)); }

UDHDanny* UDHDanny::Get(const UObject* On) { UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHDanny>() : nullptr; }
ADHCity* UDHDanny::C() const { return ADHCity::Get(this); } UDHState* UDHDanny::S() const { return UDHState::Get(this); } ADHStory* UDHDanny::Y() const { return ADHStory::Get(this); } ADHKeep* UDHDanny::K() const { return ADHKeep::Get(this); } UDHGarage* UDHDanny::G() const { return UDHGarage::Get(this); } ADHBus* UDHDanny::B() const { return ADHBus::Get(this); }
ADHPerson* UDHDanny::Man() const { const UDHGarage* Q = G(); return Q && IsValid(Q->Danny) ? Q->Danny.Get() : nullptr; }
int32& UDHDanny::P(const FString& W) const { return S()->Prep.FindOrAdd(TEXT("dan_") + W); } int32 UDHDanny::Num(const FString& W) const { const int32* V = S() ? S()->Prep.Find(TEXT("dan_") + W) : nullptr; return V ? *V : 0; }
bool UDHDanny::Hired() const { return S() && S()->Level(TEXT("hand")) > 0; }
bool UDHDanny::Base() const { const ADHBus* Q = B(); return Num(TEXT("base")) > 0 && Q && Q->Own(); }
bool UDHDanny::Along() const { const ADHPerson* D = Man(); return D && D->Tags.Contains(TEXT("come")); }
void UDHDanny::Shout(const FString& W) { const ADHPerson* D = Man(); if (D && !W.IsEmpty() && FVector::Dist(D->GetActorLocation(), C()->Nick()->Where()) < 3000.) Y()->Say(TEXT("DANNY"), W); }
void UDHDanny::Say(const TCHAR* W) { Shout(Lines(W)); } void UDHDanny::Tell(const FString& W) { Y()->Tell(W, 5.f); }

// ---- places ------------------------------------------------------------------------------------------------------------------
FVector UDHDanny::Post() const { const ADHBus* Q = B(); return Base() && IsValid(Q->Car) ? Q->Door(1.3) : FVector(2600., -230., 5.); }
FVector UDHDanny::Gate() const { const ADHBus* Q = B(); return Base() && IsValid(Q->Car) ? Q->Door(1.4) - Q->Car->GetActorForwardVector() * 1500. : FVector(1800., -3200., 5.); }
FVector UDHDanny::BenchAt() const { const ADHBus* Q = B(); return Base() && IsValid(Q->Car) ? Q->Door(.7) : FVector(1260., -120., 5.); }
bool UDHDanny::AtHome(const FVector& Q) const { return InHall(Q) || InYard(Q) || High(Q); }
bool UDHDanny::Here(const ADHCar* V) const { const FVector Q = V->GetActorLocation(); const ADHBus* Bs = B(); return Base() ? IsValid(Bs->Car) && FVector::Dist(Q, Bs->Car->GetActorLocation()) < 3000. : InHall(Q) || InYard(Q); }
FVector UDHDanny::Space(int32 I) { if (I < 10) return FVector(2200. + (I + .5 - 5.) * 332., 2050., 5.); const double Z = 100. + ((I - 10) % 3 + .5) * 332.; return FVector(I < 13 ? 790. : 3610., Z, 5.); }
float UDHDanny::SpaceYaw(int32 I) { return I < 10 ? 90.f : I < 13 ? 180.f : 0.f; }
int32 UDHDanny::SpaceOf(const ADHCar* V) const { for (int32 I = 0; I < 16; I++) { const FVector D = V->GetActorLocation() - Space(I); const double A = FMath::Abs(I < 10 ? D.X : D.Y), Q = FMath::Abs(I < 10 ? D.Y : D.X); if (A < 150. && Q < 260. && FMath::Abs(D.Z) < 250.) return I; } return -1; }
int32 UDHDanny::FreeSpace() const { for (int32 I = 0; I < 16; I++) { bool bFree = true; for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (FVector::Dist(It->GetActorLocation(), Space(I)) < 330.) bFree = false; if (bFree) return I; } return -1; }
FString UDHDanny::Where(const ADHCar* V) const { if (Base()) return TEXT("by the bus"); const int32 I = SpaceOf(V); return I >= 0 ? FString::Printf(TEXT("space %d"), I + 1) : InYard(V->GetActorLocation()) ? FString(TEXT("in the yard")) : FString(TEXT("in the aisle")); }
TArray<ADHCar*> UDHDanny::Cars() const { TArray<ADHCar*> L; const ADHBus* Bs = B(); for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (It->Kind != TEXT("tow") && It->Kind != TEXT("basebus") && !It->bPuppet && !It->IsHidden() && (It->bStolen || It->bMine) && !(Bs && Bs->Bike == *It) && Here(*It)) L.Add(*It); return L; }
TArray<ADHCar*> UDHDanny::Lost() const { TArray<ADHCar*> L; const ADHBus* Bs = B(); for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (It->Kind != TEXT("tow") && It->Kind != TEXT("basebus") && !It->bPuppet && !It->bPolice && !It->bPlayer && !It->Sitter && (It->bStolen || It->bMine) && !(Bs && Bs->Bike == *It) && !Here(*It)) L.Add(*It); return L; }
int32 UDHDanny::FixCost(const ADHCar* V) const { return V->Hp >= 99.f ? 0 : FMath::CeilToInt((100.f - V->Hp) * 3.f * (1.f - .2f * S()->Has(TEXT("bench")))); }
FString UDHDanny::Dear(const ADHCar* V) const { return V->bDone ? FString(TEXT("That one has been repaired or painted")) : ADHCar::PayOf(V->Kind) >= Dearest ? FString::Printf(TEXT("Whole, the garage pays $%s for that one"), *UDHState::Money(FMath::RoundToInt(ADHCar::PayOf(V->Kind) * .35f))) : FString(); }
FString UDHDanny::ShipNo(const ADHCar* V) const { if (V->Mass > 3500.f || V->IsBike()) return TEXT("That doesn't go in a container"); const ADHDocks* D = ADHDocks::Get(this); const int32 Sz = S()->Prep.FindRef(TEXT("dock_size")); if (!Sz) return TEXT("You have no container"); if (S()->Prep.FindRef(TEXT("dock_row")) >= 3) return TEXT("Your container is on the ship already"); if (!D || !D->InPort()) return TEXT("There is no ship"); if (S()->Prep.FindRef(TEXT("dock_shut"))) return TEXT("Your container is shut"); return S()->Shipment.Num() >= Sz ? FString(TEXT("Your container is full")) : FString(); }
int32 UDHDanny::Hungry() const { int32 M = 0; for (const FDHGuest& Q : S()->Guests) M += Q.Fed < .6f && Q.Room >= 0 && (Q.Room == ADHBus::Room) == Base(); return M; }
int32 UDHDanny::Basket(int32& Food, TMap<FString, int32>& Rounds) const
{
	const UDHState* Q = S(); const int32 Most = Q->Prep.Contains(TEXT("dan_shots")) ? Num(TEXT("shots")) : 40, Eat = Q->Prep.Contains(TEXT("dan_food")) ? Num(TEXT("food")) : 12; Food = FMath::Max(0, Eat - Q->Food); int32 Sum = Food * PlateFood; Rounds.Reset();
	for (const FString& Id : FDHArms::All()) if (const FDHArm* A = FDHArms::Get(Id)) if (A->bGun && Q->HasArm(Id)) { const int32 M = Most - Q->Shots.FindRef(Id) - Q->Stock.FindRef(Id); if (M > 0) { Rounds.Add(Id, M); Sum += M * FMath::Max(1, A->Shot); } } return Sum;
}

// ---- how good he is ------------------------------------------------------------------------------------------------------------
FString UDHDanny::SortOf(const FString& D) { return D == TEXT("crush") || D == TEXT("sell") ? FString(TEXT("chop")) : D == TEXT("wash") || D == TEXT("plate") ? FString(TEXT("paint")) : D; }
int32 UDHDanny::Level(const FString& Sort) const { const int32 M = Num(TEXT("xp_") + Sort); int32 L = 0; for (int32 I = 0; I < 5; I++) if (M >= Tiers[I]) L = I; return L; }
float UDHDanny::Pace(const FString& Sort) const { return Slowness * Paces[Level(Sort)] / Rush; }
void UDHDanny::Learn(const FString& Sort) { const int32 Was = Level(Sort); P(TEXT("xp_") + Sort)++; if (Level(Sort) > Was) { for (const FSort& Q : Sorts) if (Sort == Q.Id) Tell(FString::Printf(TEXT("%s is better at it now. %s: level %d of 5"), DName, Q.Name, Level(Sort) + 1)); Say(TEXT("better")); } }
FString UDHDanny::Words(const FJob& J)
{
	const FString N = J.Name.IsEmpty() ? FString(TEXT("car")) : J.Name; if (J.Do == TEXT("chop")) return TEXT("Take the ") + N + TEXT(" apart"); if (J.Do == TEXT("crush")) return TEXT("Send the rest of the ") + N + TEXT(" away"); if (J.Do == TEXT("sell")) return TEXT("Sell what's on the bench"); if (J.Do == TEXT("fix")) return TEXT("Repair the ") + N; if (J.Do == TEXT("wash")) return TEXT("Wash the ") + N; if (J.Do == TEXT("paint")) return TEXT("Paint the ") + N + TEXT(" ") + J.Tint; if (J.Do == TEXT("plate")) return TEXT("New plates for the ") + N; if (J.Do == TEXT("feed")) return TEXT("Feed the people in the rooms"); if (J.Do == TEXT("fetch")) return TEXT("Fetch the ") + N; if (J.Do == TEXT("ship")) return TEXT("Take the ") + N + TEXT(" to the docks"); return TEXT("Go shopping");
}
FString UDHDanny::Status() const
{
	if (!Hired() || !Y() || Y()->Night > 0) return FString(); if (Send.Num()) return FString::Printf(TEXT("%s is bringing %d %s down"), DName, Send.Num(), Send.Num() == 1 ? TEXT("person") : TEXT("people")); if (Now.IsEmpty() || Num(TEXT("stop")) || (Along() && !Base())) return FString(); const FJob* J = List.Num() ? &List[0] : nullptr; if (!J) return FString(); const FString N = J->Name, D = DName;
	if (Now == TEXT("chop")) return FString::Printf(TEXT("%s is taking the %s apart, %d of %d"), DName, *N, J->Car.IsValid() ? J->Car->Gone : 0, int32(UE_ARRAY_COUNT(Bits))); if (Now == TEXT("crush")) return D + TEXT(" is sending the rest of the ") + N + TEXT(" away"); if (Now == TEXT("sell")) return D + TEXT(" is selling the parts"); if (Now == TEXT("fix")) return D + TEXT(" is repairing the ") + N; if (Now == TEXT("wash")) return D + TEXT(" is washing the ") + N; if (Now == TEXT("paint")) return D + TEXT(" is painting the ") + N; if (Now == TEXT("plate")) return D + TEXT(" is changing the plates on the ") + N; if (Now == TEXT("feed")) return D + TEXT(" is feeding people"); if (Now == TEXT("fetch")) return D + TEXT(" is fetching the ") + N; if (Now == TEXT("ship")) return D + TEXT(" is taking the ") + N + TEXT(" to the docks"); return D + TEXT(" is out shopping");
}

// ---- the list ----------------------------------------------------------------------------------------------------------------
bool UDHDanny::Queued(const FString& What, const ADHCar* V) const { return List.ContainsByPredicate([&](const FJob& J) { return J.Do == What && (!V || J.Car == V); }); }
bool UDHDanny::Add(const FString& What, ADHCar* V, const FString& Tint, bool bAsk)
{
	if (Queued(What, V)) return false; if (What == TEXT("chop")) { int32 M = 0; for (const FJob& J : List) M += J.Do == What; if (M >= Many) return false; } FJob J; J.Do = What; J.Car = V; J.Tint = Tint; J.bAsk = bAsk; if (V) J.Name = V->Title.IsEmpty() ? ADHCar::NameOf(V->Kind) : V->Title; List.Add(J); Note(); return true;
}
/** Into the save: the marks and his list, as far as they are about cars that are kept. */
void UDHDanny::Note()
{
	UDHState* Q = S(); UDHGarage* Gr = G(); if (!Q || !Gr) return; for (int32 I = 0; I < Q->Garage.Num() && I < Gr->Kept.Num(); I++) if (IsValid(Gr->Kept[I])) { const ADHCar* V = Gr->Kept[I]; FDHOwned& O = Q->Garage[I]; O.bMark = V->bMarked; O.bDone = V->bDone; O.Gone = V->Gone; O.Jobs.Reset(); for (const FJob& J : List) if (J.Car == V && J.Do != TEXT("fetch")) O.Jobs += (O.Jobs.IsEmpty() ? TEXT("") : TEXT(",")) + J.Do + TEXT(":") + J.Tint; }
	for (const TCHAR* W : { TEXT("sell"), TEXT("feed"), TEXT("shop") }) P(FString(TEXT("job_")) + W) = Queued(W, nullptr); Q->Keep();
}
void UDHDanny::Restore()
{
	UDHState* Q = S(); UDHGarage* Gr = G(); for (int32 I = 0; I < Q->Garage.Num() && I < Gr->Kept.Num(); I++) if (IsValid(Gr->Kept[I])) { ADHCar* V = Gr->Kept[I]; const FDHOwned O = Q->Garage[I]; V->bMarked = O.bMark; V->bDone = O.bDone; V->Gone = O.Gone; if (V->Gone > 0) { V->bStill = true; for (int32 M = 0; M < FMath::Min(V->Gone, int32(UE_ARRAY_COUNT(Bits))); M++) if (Bits[M].Wheel >= 0 && V->Wheels.IsValidIndex(Bits[M].Wheel)) V->Wheels[Bits[M].Wheel]->SetVisibility(false, true); } TArray<FString> L; O.Jobs.ParseIntoArray(L, TEXT(",")); for (const FString& X : L) { FString A, Z; if (X.Split(TEXT(":"), &A, &Z)) { FJob J; J.Do = A; J.Tint = Z; J.Car = V; J.Name = V->Title.IsEmpty() ? ADHCar::NameOf(V->Kind) : V->Title; List.Add(J); } } }
	for (const TCHAR* W : { TEXT("sell"), TEXT("feed"), TEXT("shop") }) if (Num(FString(TEXT("job_")) + W)) { FJob J; J.Do = W; List.Add(J); }
}
/** "" when he can start, "gone" when there is nothing left to do it to. */
FString UDHDanny::WhyNot(const FJob& J) const
{
	const UDHState* Q = S(); if (J.Do == TEXT("sell")) return Bench() + (Base() && B() ? B()->Parts() : 0) > 0 ? FString() : FString(TEXT("The bench is empty")); if (J.Do == TEXT("feed")) return Q->Food <= 0 ? FString(TEXT("There is no food")) : Hungry() ? FString() : FString(TEXT("Nobody is hungry")); if (J.Do == TEXT("shop")) { int32 Fd; TMap<FString, int32> R; const int32 Sum = Basket(Fd, R); return !Sum ? FString(TEXT("Everything is at its limit")) : Q->Cash >= Sum ? FString() : FString::Printf(TEXT("That costs $%s"), *UDHState::Money(Sum)); }
	const ADHCar* V = J.Car.Get(); if (!V) return TEXT("gone"); if (V->Hp <= 0.f && J.Do != TEXT("crush") && J.Do != TEXT("chop")) return TEXT("It's a wreck"); if (J.bAsk) return TEXT("He asks first"); if (V->bPlayer || V->Sitter) return TEXT("Somebody is driving it"); if (V->bHitched) return TEXT("It hangs on a hook");
	if (J.Do == TEXT("fetch")) return Here(V) ? FString(TEXT("It is here already")) : !Q->Has(TEXT("second")) ? FString(TEXT("There is no second tow truck")) : !Base() && FreeSpace() < 0 ? FString(TEXT("There is no room for it")) : FString(); if (!Here(V)) return TEXT("It isn't here"); if ((J.Do == TEXT("chop") || J.Do == TEXT("crush")) && V->bMarked) return TEXT("It's marked keep"); if (V->Gone && J.Do != TEXT("chop") && J.Do != TEXT("crush")) return TEXT("There are pieces missing");
	const int32 Pr = J.Do == TEXT("fix") ? FixCost(V) : J.Do == TEXT("paint") && !J.bRedo ? PaintCost : J.Do == TEXT("plate") ? PlateCost : 0; if (Q->Cash < Pr) return FString::Printf(TEXT("That costs $%s"), *UDHState::Money(Pr)); return J.Do == TEXT("ship") ? ShipNo(V) : FString();
}
void UDHDanny::Orders()
{
	if (Num(TEXT("stop"))) return; if (Num(TEXT("sell")) && Bench() >= 4000) Add(TEXT("sell")); if (!Num(TEXT("auto")) || Base()) return;
	for (ADHCar* V : Cars()) { if (!V->bStolen || V->bMine || V->bDone || V->bMarked || V->Sitter || V->bPlayer || V->bHitched || V->GetVelocity().Size() > 10. || FVector::Dist(V->GetActorLocation(), C()->Nick()->Where()) < 450.) continue; const int32 I = SpaceOf(V); if (I < 0 || !Num(FString::Printf(TEXT("space%d"), I)) || List.ContainsByPredicate([V](const FJob& J) { return J.Car == V; })) continue; Add(TEXT("chop"), V, TEXT(""), !Dear(V).IsEmpty()); }
}
bool UDHDanny::Next()
{
	if (Rest > 0.f || Num(TEXT("stop"))) return false;
	for (int32 I = 0; I < List.Num(); I++)
	{
		const FJob J = List[I]; const FString No = WhyNot(J); if (No == TEXT("gone") || No == TEXT("Nobody is hungry") || No == TEXT("The bench is empty") || No == TEXT("Everything is at its limit") || No == TEXT("It is here already")) { if (No == TEXT("gone")) Tell(FString::Printf(TEXT("The %s is gone. %s took it off his list"), *J.Name, DName)); List.RemoveAt(I--); Note(); continue; }
		const FString W = Words(J); if (!No.IsEmpty()) { if (Told.FindRef(W) != No) { Told.Add(W, No); if (J.bAsk) { Say(TEXT("ask")); Tell(FString::Printf(TEXT("%s wants to know whether to cut the %s"), DName, *J.Name)); } else if (No == TEXT("There is no food")) Say(TEXT("nofood")); } continue; }
		Told.Remove(W); List.RemoveAt(I); List.Insert(J, 0); Now = J.Do; const bool bSame = NowWhat == W; NowWhat = W; Say(J.Do == TEXT("fetch") ? TEXT("tow") : J.Do == TEXT("ship") ? TEXT("ship") : J.Do == TEXT("shop") ? TEXT("shopping") : bSame || (J.Car.IsValid() && J.Car->Gone) ? TEXT("back") : TEXT("start")); Plan(List[0]); return Steps.Num() > 0;
	}
	return false;
}
void UDHDanny::End(bool bGood) { if (bGood && List.Num()) Learn(SortOf(List[0].Do)); if (List.Num()) List.RemoveAt(0); Now.Reset(); NowWhat.Reset(); Steps.Reset(); bActing = false; T = 0.f; Rest = 1.5f; if (ADHPerson* D = Man()) Low(D, false); Note(); }
/** Something more important came up: he goes back to the same car afterward. */
bool UDHDanny::SpareHere() const { return IsValid(Spare) && !Spare->bPlayer && FVector::Dist(Spare->GetActorLocation(), Gate()) < 9000.; }
void UDHDanny::Second(ADHCar* V) { if (!V || V == Spare) return; if (IsValid(Spare)) { if (Spare->bPlayer) return; Spare->Destroy(); } Spare = V; V->bKeep = V->bStolen = V->bMine = true; V->bLocked = false; }
void UDHDanny::Pause() { if (bAway) { bAway = false; if (!Man()) Put(AwayAt.IsZero() ? Post() : AwayAt, 0.f); } if (Spare) { Spare->SetActorHiddenInGame(false); Spare->SetActorEnableCollision(true); Spare->Freeze(false); } Now.Reset(); Steps.Reset(); bActing = false; T = 0.f; if (ADHPerson* D = Man()) Low(D, false); }
void UDHDanny::Forget(ADHCar* V) { UDHGarage* Gr = G(); const int32 I = Gr->Kept.Find(V); if (I != INDEX_NONE) { Gr->Kept.RemoveAt(I); if (S()->Garage.IsValidIndex(I)) S()->Garage.RemoveAt(I); } if (C()->Nick()->LastCar == V) C()->Nick()->LastCar = nullptr; }
void UDHDanny::Spray(ADHCar* V, const FLinearColor& Q) { V->Paint = Q; V->Age = .06f; for (int32 I = 0; I < V->Body->GetNumMaterials(); I++) if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(V->Body->GetMaterial(I))) { M->SetVectorParameterValue(TEXT("col"), Q); M->SetScalarParameterValue(TEXT("age"), .06f); } const int32 I = G()->Kept.Find(V); if (S()->Garage.IsValidIndex(I)) S()->Garage[I].Colour = Q; V->bDone = true; }
void UDHDanny::Pieces(FJob& J)
{
	TWeakObjectPtr<ADHCar> W = J.Car; ADHCar* V = J.Car.Get(); V->bLightsOn = false; const int32 Num2 = UE_ARRAY_COUNT(Bits); float Sum = 0.f; for (const FBit& Q : Bits) Sum += Q.Long; const float Whole = ADHCar::PayOf(V->Kind) * FMath::Clamp(V->Hp / 100.f, .3f, 1.f) * .35f * 1.6f * (1.f - S()->Warm(V->Kind) * .45f), Tm = Benches[FMath::Clamp(S()->Has(TEXT("bench")), 0, 3)] * Pace(TEXT("chop"));
	if (J.Do == TEXT("chop")) for (int32 I = V->Gone; I < Num2; I++)
	{
		const FBit& Q = Bits[I]; const FVector At = V->OnGround(FVector(Q.X * (V->Size.Y + .6), 0., Q.Z * (Q.X == 0. ? V->Size.X * .5 + .3 : V->Size.X * .5))); const int32 Pr = FMath::Max(5, FMath::RoundToInt(Whole * Q.Long / Sum / 5.f) * 5), Wh = Q.Wheel; const bool bBig = Q.bBig;
		Steps.Add({ At, Q.Long * Tm, Q.bLow, [this, W, I, Wh, Pr, bBig] { ADHCar* X = W.Get(); if (!X) return; X->Gone = I + 1; X->bStill = true; X->bLocked = true; if (Wh >= 0 && X->Wheels.IsValidIndex(Wh)) X->Wheels[Wh]->SetVisibility(false, true); if (Wh == -2) X->Steering->SetVisibility(false); C()->Sound(TEXT("clank"), X->GetActorLocation(), bBig ? .6f : .3f, bBig ? .8f : 1.5f); P(TEXT("parts")) += Pr; if (!bBig) S()->Keep(); if (S()->Has(TEXT("tools")) == 0 && !Base() && FMath::FRand() < .02f) S()->Trouble = FMath::Min(1.f, S()->Trouble + .02f); } });
		if (bBig) Steps.Add({ BenchAt() + FVector(FMath::FRandRange(-90., 90.), 0, 0), .6f, false, [this] { C()->Sound(TEXT("block_2"), BenchAt(), .3f, .8f); Note(); } });
	}
	Steps.Add({ V->OnGround(FVector(-V->Size.Y - .6, 0., 0.)), 2.f, false, [this, W] { ADHCar* X = W.Get(); if (!X) { End(false); return; } const FString N = List[0].Name; const bool bChop = List[0].Do == TEXT("chop"); S()->Stir(X->Kind, .2f); Forget(X); C()->Sound(TEXT("winch"), X->GetActorLocation(), .5f, .8f); X->Destroy(); if (bChop) { Tell(FString::Printf(TEXT("%s took the %s apart. $%s of parts on the bench"), DName, *N, *UDHState::Money(Bench()))); Say(TEXT("done")); } else Tell(FString::Printf(TEXT("What was left of the %s is gone"), *N)); End(); } });
}
/** A car he brought: into a free space, or beside the bus. */
void UDHDanny::Bring(ADHCar* V)
{
	V->SetActorHiddenInGame(false); V->SetActorEnableCollision(true); V->Freeze(false); FVector At; float Yw; const ADHBus* Bs = B(); if (Base() && IsValid(Bs->Car)) { const FVector F = Bs->Car->GetActorForwardVector(); At = Bs->Car->OnGround(FVector(0)) - F * 1150.; Yw = Bs->Car->GetActorRotation().Yaw; } else { const int32 I = FMath::Max(0, FreeSpace()); At = Space(I); Yw = SpaceYaw(I); } V->Place(At, FRotator(0., Yw, 0.).Vector()); const int32 I = G()->Kept.Find(V); if (S()->Garage.IsValidIndex(I)) { S()->Garage[I].At = FVector2D(At) * .01; S()->Garage[I].Yaw = Yw; }
}
void UDHDanny::Plan(FJob& J)
{
	Steps.Reset(); bActing = false; T = 0.f; TWeakObjectPtr<ADHCar> W = J.Car; ADHCar* V = J.Car.Get(); const FString Do = J.Do;
	if (Do == TEXT("chop") || Do == TEXT("crush")) { Pieces(J); return; }
	if (Do == TEXT("sell")) { Steps.Add({ BenchAt(), 5.f * Pace(TEXT("chop")), false, [this] { int32 Sum = Bench(); P(TEXT("parts")) = 0; if (Base() && B()) { int32& Q = S()->Prep.FindOrAdd(TEXT("bus_parts")); Sum += Q; Q = 0; } Sum = FMath::RoundToInt(Sum * .74f * .87f / 5.f) * 5; S()->Earn(Sum); C()->Sound(TEXT("under_chime"), BenchAt(), .6f); Tell(FString::Printf(TEXT("%s sold the parts for $%s"), DName, *UDHState::Money(Sum))); Say(TEXT("sold")); End(); } }); return; }
	if (Do == TEXT("feed"))
	{
		for (const FDHGuest& Q : S()->Guests) if (Q.Fed < .6f && Q.Room >= 0 && (Q.Room == ADHBus::Room) == Base()) { const int32 Id = Q.Id; const FVector At = Base() ? Post() : Q.Room >= ADHKeep::Chair ? K()->Spot(ADHKeep::Chair) : K()->Landing(Q.Room); Steps.Add({ At, 1.6f * Pace(TEXT("feed")), false, [this, Id] { FDHGuest* X = S()->Guests.FindByPredicate([Id](const FDHGuest& Z) { return Z.Id == Id; }); if (X && S()->Food > 0) { S()->Food--; X->Fed = 1.f; X->Mood = FMath::Min(1.f, X->Mood + .12f); S()->Keep(); } } }); } Steps.Add({ Post(), .2f, false, [this] { Say(Hungry() ? TEXT("nofood") : TEXT("fed")); End(); } }); return;
	}
	if (Do == TEXT("shop"))
	{
		Steps.Add({ Gate(), .1f, false, [] {} }); Steps.Add({ Gate(), 60.f * Pace(TEXT("shop")) / Slowness, false, [] {}, true }); Steps.Add({ BenchAt() + FVector(100., 0, 0), 1.5f, false, [this] { int32 Fd; TMap<FString, int32> R; const int32 Sum = Basket(Fd, R); if (Sum > 0 && S()->Pay(Sum)) { S()->Food += Fd; int32 M = 0; for (const auto& Q : R) { S()->AddShots(Q.Key, Q.Value); M += Q.Value; } Tell(FString::Printf(TEXT("%s is back: %d rounds, %d plates of food. $%s"), DName, M, Fd, *UDHState::Money(Sum))); Say(TEXT("shopped")); } End(); } }); return;
	}
	if (!V) { End(false); return; }
	const FVector Door = V->OnGround(FVector(-V->Size.Y - .6, 0., V->DriverAt.Z));
	if (Do == TEXT("ship"))
	{
		Steps.Add({ Door, .8f, false, [this, W] { if (ADHCar* X = W.Get()) { C()->Sound(TEXT("starter"), X->GetActorLocation(), .5f); X->SetActorHiddenInGame(true); X->SetActorEnableCollision(false); X->Freeze(true); } } }); Steps.Add({ Door, 70.f * Pace(TEXT("ship")) / Slowness, false, [this, W] { ADHCar* X = W.Get(); if (!X) return; const FString No = ShipNo(X); if (!No.IsEmpty()) { Tell(FString::Printf(TEXT("%s couldn't get the %s into the container. He brings it back"), DName, *List[0].Name)); Bring(X); End(false); return; } FDHOwned O; O.Kind = X->Kind; O.Colour = X->Paint; O.Hp = X->Hp; O.Look = X->Marks(); S()->Shipment.Add(O); Tell(FString::Printf(TEXT("The %s is in your container, %d of %d"), *List[0].Name, S()->Shipment.Num(), S()->Prep.FindRef(TEXT("dock_size")))); Forget(X); X->Destroy(); if (ADHDocks* Dk = ADHDocks::Get(this)) Dk->Restack(); S()->Keep(); }, true }); Steps.Add({ Gate(), 35.f * Pace(TEXT("ship")) / Slowness, false, [this] { Say(TEXT("shipped")); End(); }, true }); return;
	}
	if (Do == TEXT("fetch"))
	{
		const float Tr = FMath::Clamp(float(FVector::Dist(V->GetActorLocation(), Gate())) / 1100.f, 18.f, 110.f) * Pace(TEXT("fetch")) / Slowness; const bool bSp = SpareHere(); const FVector At = bSp ? Spare->OnGround(FVector(-Spare->Size.Y - .6, 0., Spare->DriverAt.Z)) : Gate(); auto Out = [this, bSp](bool bOut) { if (bSp && IsValid(Spare)) { Spare->SetActorHiddenInGame(bOut); Spare->SetActorEnableCollision(!bOut); Spare->Freeze(bOut); } };
		Steps.Add({ At, .6f, false, [this, Out] { if (IsValid(Spare)) C()->Sound(TEXT("starter"), Spare->GetActorLocation(), .6f); Out(true); } }); Steps.Add({ At, Tr, false, [this, W, Out] { ADHCar* X = W.Get(); if (!X || X->bPlayer || X->Sitter || X->bHitched || Here(X) || FVector::Dist(X->GetActorLocation(), C()->Nick()->Where()) < 2500.) { Out(false); Tell(FString::Printf(TEXT("%s couldn't get at the %s. He came back without it"), DName, *List[0].Name)); End(false); } }, true });
		Steps.Add({ At, Tr, false, [this, W, Out] { Out(false); if (ADHCar* X = W.Get()) { Bring(X); Tell(FString::Printf(TEXT("%s brought the %s back"), DName, *List[0].Name)); } Say(TEXT("towed")); End(); }, true }); return;
	}
	const float All = (Do == TEXT("fix") ? FMath::Clamp((100.f - V->Hp) * .35f, 8.f, 40.f) : Do == TEXT("wash") ? 9.f : Do == TEXT("paint") ? 18.f : 4.f) * Pace(SortOf(Do)) * (1.f - .1f * S()->Has(TEXT("bench"))); const bool bPlate = Do == TEXT("plate"); const int32 Rounds = bPlate ? 1 : 3; const FVector Sd[] = { V->OnGround(FVector(-V->Size.Y - .6, 0., -.6)), V->OnGround(FVector(0., 0., -V->Size.X * .5 - .6)), V->OnGround(FVector(V->Size.Y + .6, 0., .4)) }; const FVector Rear = V->OnGround(FVector(0., 0., V->Size.X * .5 + .6)); const FString Tint = J.Tint; const bool bRedo = J.bRedo;
	for (int32 I = 0; I < Rounds; I++) { const bool bLast = I == Rounds - 1; Steps.Add({ bPlate ? Rear : Sd[I], All / Rounds, I == 0 || bPlate, [this, W, bLast, Do, Tint, bRedo]
	{
		ADHCar* X = W.Get(); if (!X) return; C()->Sound(Do == TEXT("fix") ? TEXT("winch") : TEXT("lock"), X->GetActorLocation(), .25f, 1.6f); if (!bLast) return;
		if (Do == TEXT("fix")) { if (!S()->Pay(FixCost(X))) { End(false); return; } X->Hp = 100.f; X->bDone = true; Say(TEXT("fixed")); } else if (Do == TEXT("wash")) { X->Dirt = .02f; for (int32 M = 0; M < X->Body->GetNumMaterials(); M++) if (UMaterialInstanceDynamic* Q = Cast<UMaterialInstanceDynamic>(X->Body->GetMaterial(M))) Q->SetScalarParameterValue(TEXT("dirt"), .02f); Say(TEXT("washed")); }
		else if (Do == TEXT("plate")) { if (!S()->Pay(PlateCost)) { End(false); return; } X->bHot = false; Say(TEXT("plated")); }
		else { if (!bRedo && !S()->Pay(PaintCost)) { End(false); return; } FLinearColor Q = Tins[0].C; for (const FTin& Z : Tins) if (Tint == Z.Name) Q = Z.C; if (!bRedo && FMath::FRand() < Slips[Level(TEXT("paint"))]) { const FTin* O; do { O = &Tins[FMath::RandRange(0, int32(UE_ARRAY_COUNT(Tins)) - 1)]; } while (Tint == O->Name); Spray(X, O->C); List[0].bRedo = true; Say(TEXT("wrong")); Now.Reset(); Steps.Reset(); Rest = 1.f; return; } Spray(X, Q); Say(TEXT("painted")); }
		Tell(Words(List[0]) + TEXT(": done")); End();
	} }); }
}
void UDHDanny::Low(ADHPerson* D, bool bOn) { D->Body().Special = bOn ? TEXT("Crouch") : TEXT(""); }
void UDHDanny::Work(ADHPerson* D, float Dt)
{
	Rest -= Dt; if (Now.IsEmpty() && !Next()) return; if (!Steps.Num()) { Now.Reset(); return; } if (!List.Num()) { Pause(); return; }
	const FJob& J = List[0]; ADHCar* V = J.Car.Get(); const bool bCar = J.Do != TEXT("sell") && J.Do != TEXT("feed") && J.Do != TEXT("shop"); if (bCar && !Steps[0].bGone && !bAway) { const FString No = !V ? FString(TEXT("gone")) : V->bPlayer || V->Sitter ? FString(TEXT("taken")) : V->bHitched ? FString(TEXT("hook")) : V->bMarked && (J.Do == TEXT("chop") || J.Do == TEXT("crush")) ? FString(TEXT("kept")) : FString(); if (!No.IsEmpty()) { if (V) Say(TEXT("taken")); End(false); return; } }
	FStep& Q = Steps[0]; if (Q.bGone) { if (!bAway) { bAway = true; AwayAt = Q.At; if (D) { if (D->Car) D->StepOut(1.); C()->People.Remove(D); D->Destroy(); G()->Danny = nullptr; } } T += Dt; if (T < Q.Long / Rush) return; }
	else
	{
		if (!D) { Put(AwayAt, 0.f); bAway = false; return; } bAway = false; const bool bFar = FVector::Dist2D(C()->Nick()->Where(), D->GetActorLocation()) > 9000.;
		if (!bActing) { if (bFar) { T += Dt; if (T > 4.f / Rush) { bActing = true; T = 0.f; } return; } if (!Walk(D, Q.At, 2.6f, Dt)) { T += Dt; if (Rush < 2.f || T < 1.f) return; D->SetActorLocation(Q.At + FVector(0, 0, 97.), false, nullptr, ETeleportType::TeleportPhysics); Way.Reset(); } bActing = true; T = 0.f; D->Mood = ADHPerson::Wait; D->GetCharacterMovement()->StopMovementImmediately(); if (V) D->SetActorRotation(FRotator(0., (V->GetActorLocation() - D->GetActorLocation()).Rotation().Yaw, 0.)); Low(D, Q.bLow); } T += Dt; if (T < Q.Long) return; Low(D, false);
	}
	const TFunction<void()> Do = Q.Do; Steps.RemoveAt(0); bActing = false; T = 0.f; const FString Was = Now; if (Do) Do(); if (!Steps.Num() || !Steps[0].bGone) if (bAway && !Man()) { bAway = false; Put(Base() ? Gate() : AwayAt, 0.f); }
}

// ---- walking ------------------------------------------------------------------------------------------------------------------
void UDHDanny::Put(const FVector& At, float Yaw) { ADHPerson* D = ADHPerson::Make(this, At + FVector(0, 0, 10.), Yaw, ADHPerson::LookOf(TEXT("denim"))); D->Who = TEXT("danny"); D->Hp = 160.f; D->Might = 1.4f; G()->Danny = D; Way.Reset(); WayTo = FVector(1e9); }
/** From here to there past a car that stands in the way: round its corners, the shorter way. */
static void Around(const ADHCar* V, const FVector& A, const FVector& Z, TArray<FVector>& Out)
{
	if (!V) return; const FTransform Tr(FRotator(0., V->GetActorRotation().Yaw, 0.), V->GetActorLocation()); const FVector2D P(Tr.InverseTransformPositionNoScale(A)), Q(Tr.InverseTransformPositionNoScale(Z)); const double Hx = V->Size.X * 50. + 28., Hy = V->Size.Y * 100. + 28.;
	auto Clear = [&](const FVector2D& U, const FVector2D& W) { double T0 = 0., T1 = 1.; const FVector2D D = W - U; for (int32 I = 0; I < 2; I++) { const double H = I ? Hy : Hx, O = I ? U.Y : U.X, E = I ? D.Y : D.X; if (FMath::Abs(E) < .01) { if (FMath::Abs(O) >= H) return true; continue; } double L = (-H - O) / E, M = (H - O) / E; if (L > M) Swap(L, M); T0 = FMath::Max(T0, L); T1 = FMath::Min(T1, M); } return T0 >= T1; };
	if (Clear(P, Q)) return; const FVector2D K[] = { { Hx + 32., Hy + 32. }, { Hx + 32., -Hy - 32. }, { -Hx - 32., -Hy - 32. }, { -Hx - 32., Hy + 32. } }; double Best = 1e9; int32 B0 = -1, B1 = -1; for (int32 I = 0; I < 4; I++) for (int32 J = 0; J < 4; J++) { if (!Clear(P, K[I]) || !Clear(K[J], Q) || (I != J && !Clear(K[I], K[J]))) continue; const double L = (P - K[I]).Size() + (K[I] - K[J]).Size() + (K[J] - Q).Size(); if (L < Best) { Best = L; B0 = I; B1 = J; } }
	if (B0 < 0) return; for (int32 N = 0; N < (B0 == B1 ? 1 : 2); N++) { FVector W = Tr.TransformPositionNoScale(FVector(K[N ? B1 : B0], 0.)); W.Z = Z.Z; Out.Add(W); }
}
/** Round the walls of the garage by its small door and its stairs; elsewhere straight there. Where he can't get through, he is there after a while all the same. */
bool UDHDanny::Walk(ADHPerson* D, const FVector& Dest, float Speed, float Dt, double R)
{
	if (D->Mood == ADHPerson::Ride) D->StepOut(1.); const FVector A = D->GetActorLocation() - FVector(0, 0, 91.); if (FVector::Dist2D(A, Dest) < R && FMath::Abs(A.Z - Dest.Z) < 170.) { Way.Reset(); WayTo = FVector(1e9); return true; } Again -= Dt;
	if (FVector::Dist(Dest, WayTo) > 120. && Again <= 0.f)
	{
		Again = .5f; WayTo = Dest; Way.Reset(); Near = 1e9; Late = 0.f; const bool bA = High(A), bZ = High(Dest); TArray<FVector> Up = ADHKeep::Stairs(); const FVector In(2620., -250., 5.), Ex(2620., -530., 5.);
		int32 Tl = INDEX_NONE; if (Along() && (bA != bZ || InHall(A) != InHall(Dest))) { double Bd = 600.; for (int32 I = 0; I < Trail.Num(); I++) if (FMath::Abs(Trail[I].Z - A.Z) < 120.) { const double Q = FVector::Dist2D(Trail[I], A); if (Q < Bd + 60.) { Bd = FMath::Min(Bd, Q); Tl = I; } } if (Tl != INDEX_NONE && FVector::Dist2D(Trail.Last(), Dest) > 900.) Tl = INDEX_NONE; }
		if (Tl != INDEX_NONE) for (int32 I = Tl; I < Trail.Num(); I++) Way.Add(Trail[I]); else if (bA && !bZ) { int32 M = 0; double Bd = 1e9; for (int32 I = 0; I < Up.Num(); I++) if (Up[I].Z > 370.) { const double Q = FVector::Dist2D(Up[I], A); if (Q < Bd) { Bd = Q; M = I; } } for (int32 I = M; I >= 0; I--) Way.Add(Up[I]); if (!InHall(Dest)) { Way.Add(In); Way.Add(Ex); } } else if (!bA && bZ) { if (!InHall(A) && AtHome(A)) { Way.Add(Ex); Way.Add(In); } int32 M = Up.Num() - 1; double Bd = 1e9; for (int32 I = 0; I < Up.Num(); I++) if (Up[I].Z > 370.) { const double Q = FVector::Dist2D(Up[I], Dest); if (Q < Bd) { Bd = Q; M = I; } } for (int32 I = 0; I <= M; I++) Way.Add(Up[I]); }
		else if (InHall(A) && !InHall(Dest)) { Way.Add(In); Way.Add(Ex); } else if (!InHall(A) && InHall(Dest)) { Way.Add(Ex); Way.Add(In); } const ADHCar* By = !Now.IsEmpty() && List.Num() && List[0].Car.IsValid() ? List[0].Car.Get() : Along() ? Came.Get() : nullptr; if (Way.Num()) { TArray<FVector> Q0; Around(By, A, Way[0], Q0); Way.Insert(Q0, 0); } Around(By, Way.Num() ? Way.Last() : A, Dest, Way); Way.Add(Dest);
	}
	if (!Way.Num()) { WayTo = FVector(1e9); return false; } const FVector W = Way[0]; const double Q = FVector::Dist2D(A, W); if (Q < (Way.Num() > 1 ? 80. : R)) { if (Way.Num() == 1) { if (FMath::Abs(A.Z - W.Z) < 170.) { Way.Reset(); WayTo = FVector(1e9); return true; } } else { Way.RemoveAt(0); Near = 1e9; Late = 0.f; return false; } }
	const FVector G = Round.Next(D, W, Dt); if (Round.State == FDHWay::Search) { D->Mood = ADHPerson::Wait; D->Goal = FVector(1e9); return false; } if (!G.Equals(RoundTo, 60.)) { RoundTo = G; Near = 1e9; Late = 0.f; } const double Gq = FVector::Dist2D(A, G);
	if (Gq < Near - 25.) { Near = Gq; Late = 0.f; if (Gq < 100.) Tries = 0; } else Late += Dt; if (Late > 1.6f && Round.State == FDHWay::Path && Tries < 2) { Tries++; Round.Reset(); Late = 0.f; Near = 1e9; return false; } if (Late > 2.6f) { Jumps++; Tries = 0; Round.Reset(); D->SetActorLocation(G + FVector(0, 0, 97.), false, nullptr, ETeleportType::TeleportPhysics); Late = 0.f; Near = 1e9; return false; } // caught somewhere: look again, and at last past it
	if (ADHTown* Tn = ADHTown::Get(this)) for (ADHDoor* Dr : Tn->Doors) if (Dr && Dr->Kind != TEXT("roll") && Dr->Want < .5f && FVector::Dist(Dr->Middle(), D->GetActorLocation()) < 170.) Dr->Push(D->GetActorLocation(), 3.f);
	if (D->Mood != ADHPerson::Go || !D->Goal.Equals(G, 1.)) { D->GoTo(G, Speed); if (Round.State == FDHWay::Path) D->Nigh = 25.f; } D->GoPace = Speed; return false;
}

// ---- out with the player ------------------------------------------------------------------------------------------------------
void UDHDanny::Come(bool bOn)
{
	ADHPerson* D = Man(); if (!D) return; if (bOn) { Pause(); Send.Reset(); D->Tags.AddUnique(TEXT("come")); Full = NoSeat = Came = nullptr; Shout(TEXT("Okay. I'll ride with you.")); } else { Drop(); D->Tags.Remove(TEXT("come")); Rest = 3.f; if (D->Mood == ADHPerson::Ride) D->StepOut(1.); if (Base() || AtHome(D->GetActorLocation())) return; Shout(TEXT("I'll walk back.")); }
}
void UDHDanny::SetBase(bool bOn)
{
	P(TEXT("base")) = bOn; Pause(); S()->Keep(); if (bOn) { Shout(TEXT("The bus. We live in a bus now. Okay. I call the window.")); Tell(TEXT("The bus is your base. Danny works from it, and that's where you wake up when it goes wrong")); } else { Shout(TEXT("Back to the garage. I missed the smell. I didn't, but I'll say it.")); Tell(TEXT("The garage is your base again")); } UE_LOG(LogTemp, Display, TEXT("DANNY base %d"), bOn);
}
/** 0 nowhere, 1 a car, 2 the bus, 3 a room. */
int32 UDHDanny::PlaceFor(ADHPerson* X) const
{
	const FVector A = X->Lying(); const ADHBus* Bs = B(); if (S()->bOwn && AtHome(A) && !Base()) return K() && K()->Free() >= 0 ? 3 : 0;
	if (const ADHCar* Cr = Came.Get()) if (Cr->Kind != TEXT("basebus") && FVector::Dist(Cr->GetActorLocation(), A) < 3000. && Bs && IsValid(Bs->Car) && FVector::Dist(Bs->Car->GetActorLocation(), A) > 2000. && (Cr->IsBike() ? !Cr->Laden && Cr->GetActorUpVector().Z > .8 : FDHHaul::Room(Cr) > 0)) return 1; /* the car they came with stands right here: nobody is carried down the street to the bus */
	if (Bs && Bs->Own() && IsValid(Bs->Car) && Bs->Lv(TEXT("cage")) && Bs->Packed() < ADHBus::Most && (Base() || Came == Bs->Car) && FVector::Dist(Bs->Car->GetActorLocation(), A) < 10000.) return 2;
	const ADHCar* V = Came.Get(); if (!V || V->Kind == TEXT("basebus") || FVector::Dist(V->GetActorLocation(), A) > 10500. || (V->IsBike() && (V->Laden || V->GetActorUpVector().Z < .8))) return 0; return V->IsBike() || FDHHaul::Room(V) > 0 ? 1 : 0;
}
/** Somebody the player put down, who still has to be tied, or to be brought away. */
ADHPerson* UDHDanny::Target(ADHPerson* D, ADHNick* N) const
{
	const bool bOut = Along(); const ADHBus* Bs = B(); const FVector Mid = bOut ? N->Where() : Post(); ADHPerson* X = nullptr; double Bd = 1e9;
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It)
	{
		if (It->Mood != ADHPerson::Down || !It->bHis || It->bLoaded || It->bDeadNow || It->bPuppet || It->bPlayerBody || *It == D || It->Who == TEXT("danny") || It->DownFor < 1.2f || N->Body == *It) continue; const FVector A = It->Lying(); const bool bHome = S()->bOwn && AtHome(A) && !Base(); const double Gap = FVector::Dist(A, Mid); if (!(bHome || Gap < (bOut ? N->Car || It->bRammed ? 9500. : 2800. : Base() ? 3000. : 0.)) || (FMath::Abs(A.Z - (bOut ? N->Where().Z : D->GetActorLocation().Z)) > 260. && !bHome) || It->GetMesh()->GetPhysicsLinearVelocity().Size() > 70.) continue; (void)Bs;
		if (It->bTied && (PlaceFor(*It) == 0 || (bHome && Lain.FindRef(*It) < (FVector::Dist(A, N->Where()) > 300. ? 4.f : 12.f)))) continue; const double Q = FVector::Dist(A, D->GetActorLocation()) + (It->bTied ? 20000. : 0.); /* everybody is tied before the first one is carried */ if (Q < Bd) { Bd = Q; X = *It; }
	}
	return X;
}
ADHPerson* UDHDanny::Stacked(ADHPerson* D, ADHNick* N)
{
	const ADHBus* Bs = B(); if (!(Along() || Base()) || !ByBus() || D->Car || Send.Num() || !K()->Idle() || !Bs->Lv(TEXT("cage")) || FMath::Abs(Bs->Car->Speed) > 1.f) return nullptr; const FVector At = Bs->Car->GetActorLocation(); ADHCar* V = nullptr; double Bd = 1e9;
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It)
	{
		ADHCar* Q = It->LiesIn; if (It->Mood != ADHPerson::Stowed || !IsValid(Q) || Q == Bs->Car || It->bDeadNow || It->bPuppet || *It == D || Q->bPuppet || Q == N->Car || Q->Sitter || Q->GetVelocity().Size() > 60. || FVector::Dist2D(Q->GetActorLocation(), At) > 2000. || FMath::Abs(Q->GetActorLocation().Z - At.Z) > 250. || (S()->bOwn && !Base() && AtHome(Q->GetActorLocation()))) continue;
		const double G = FVector::Dist2D(Q->GetActorLocation(), D->GetActorLocation()) - (From == Q ? 5000. : 0.); if (G < Bd) { Bd = G; V = Q; }
	}
	if (!V) return nullptr; const bool bFull = Bs->Packed() >= ADHBus::Most; if (Spoke != V) { Spoke = V; Shout(bFull ? TEXT("Nobody else fits in the bus.") : TEXT("I'll get them into the bus.")); } if (bFull) return nullptr; const TArray<ADHPerson*> L = Bs->Lying(V); for (const TCHAR* W : { TEXT("bed"), TEXT("back"), TEXT("seat"), TEXT("front") }) for (int32 I = L.Num() - 1; I >= 0; I--) if (L[I]->LiesAt == W) return L[I]; return L.Num() ? L.Last() : nullptr;
}
void UDHDanny::Drop() { ADHPerson* X = Victim.Get(); ADHPerson* D = Man(); if (X && D && X->Mood == ADHPerson::Held && Stage >= 2) X->LayDown(D->GetActorLocation() + D->GetActorForwardVector() * 70.); Victim = nullptr; Stage = 0; if (D) Low(D, false); }
/** True while he has somebody to see to. */
bool UDHDanny::Haul(ADHPerson* D, ADHNick* N, float Dt)
{
	ADHPerson* X = Victim.Get(); if (!X) { Stage = 0; X = N->Body ? nullptr : Target(D, N); if (!X && !N->Body) X = Stacked(D, N); From = X && X->Mood == ADHPerson::Stowed ? X->LiesIn.Get() : nullptr; if (!X || (N->Car && FMath::Abs(N->Car->Speed) > 1.f && Along())) return false; Victim = X; Stage = 0; VicT = VicAge = 0.f; if (D->Mood == ADHPerson::Ride) D->StepOut(1.); if (!X->bTied && !From.IsValid()) Shout(TEXT("I'll get them.")); }
	VicT += Dt; VicAge += Dt; const bool bOff = From.IsValid() && Stage < 2; if (bOff && (X->LiesIn != From.Get() || N->Car == From.Get() || From->Sitter || FMath::Abs(From->Speed) > 1.f)) { if (bLid) From->ShutAll(); bLid = false; Victim = nullptr; Stage = 0; return true; } // the car is wanted
	if ((Stage < 2 && X->Mood != (bOff ? ADHPerson::Stowed : ADHPerson::Down)) || (Stage >= 2 && X->Mood != ADHPerson::Held) || N->Body == X) { Victim = nullptr; Stage = 0; Low(D, false); return true; }
	auto Tie = [&] { if (!X->bTied) { X->bTied = true; X->bShaken = false; X->bFoe = false; X->bKeep = true; C()->Sound(TEXT("lock"), X->Lying(), .5f); UE_LOG(LogTemp, Display, TEXT("DANNY tied somebody up")); } }; ADHBus* Bs = B();
	auto Load = [&] { X->bLoaded = true; if (X->Mood != ADHPerson::Held && To != 3) X->Pick(D->GetRootComponent()); const TCHAR* W = TEXT("nowhere"); if (To == 1 && Came.IsValid()) { X->Stow(Came.Get()); if (bLid) Came->ShutAll(); bLid = false; C()->Sound(TEXT("door_close"), Came->GetActorLocation(), .8f, .85f); W = TEXT("the car"); } else if (To == 2) { if (!Bs->Take(X)) X->LayDown(D->GetActorLocation()); W = TEXT("the bus"); } else if (To == 3) { const int32 R = K()->Free(); if (R >= 0) { K()->Put(X, R, true); W = TEXT("a room"); } else X->LayDown(D->GetActorLocation()); } UE_LOG(LogTemp, Display, TEXT("DANNY put them into %s"), W); Victim = nullptr; Stage = 0; Low(D, false); };
	if (From.IsValid() && Stage < 2) // out of the car, over the shoulder; from there on like anybody else
	{
		const FVector At = From->Trunk(); if (Stage == 0) { if (Walk(D, FVector(At.X, At.Y, D->GetActorLocation().Z - 91.), 4.8f, Dt, 110.) || VicT > 20.f) { Stage = 1; VicT = 0.f; D->Mood = ADHPerson::Wait; D->GetCharacterMovement()->StopMovementImmediately(); D->SetActorRotation(FRotator(0., (From->GetActorLocation() - D->GetActorLocation()).Rotation().Yaw, 0.)); if (!From->IsBike() && FDHHaul::Ready(From.Get())) { bLid = true; C()->Sound(TEXT("door_open"), At, .7f, .9f); } } }
		else if (VicT > .9f) { Tie(); X->bTied = true; X->Pick(D->GetRootComponent()); To = 2; Stage = 2; VicT = 0.f; if (!Bs->Lying(From.Get()).Num()) { if (bLid) From->ShutAll(); bLid = false; } } return true;
	}
	if (Along() && N->Car && FVector::Dist(N->Car->GetActorLocation(), D->GetActorLocation()) > 9900.) { if (To == 2 && Stage >= 2) { Load(); return true; } Tie(); To = PlaceFor(X); if (To) Load(); else { Drop(); } return true; } // the player has driven off: he gets it done and is in the car
	if (Stage == 0) { if (Walk(D, X->Lying() - FVector(0, 0, 15.), 4.8f, Dt, VicAge < 6.f ? 85. : 170.) || VicAge > 25.f) { Stage = 1; VicT = 0.f; D->Mood = ADHPerson::Wait; D->GetCharacterMovement()->StopMovementImmediately(); D->SetActorRotation(FRotator(0., (X->Lying() - D->GetActorLocation()).Rotation().Yaw, 0.)); Low(D, true); } }
	else if (Stage == 1) { if (VicT > (X->bTied ? .5f : 1.8f)) { Tie(); Low(D, false); X->bTied = true; To = PlaceFor(X); Victim = nullptr; ADHPerson* O = Target(D, N); if (O && O != X && !O->bTied) { Stage = 0; return true; } if (!To || (To == 3 && Lain.FindRef(X) < 3.f)) { if (!To && Along() && Came.IsValid() && Full != Came) { Full = Came; Shout(TEXT("The car's full.")); } Stage = 0; return true; } Victim = X; X->Pick(D->GetRootComponent()); Stage = 2; VicT = 0.f; } }
	else if (Stage == 2) { const FVector At = To == 3 ? ADHKeep::Stairs()[3] : To == 2 ? Bs->Door(1.) : Came.IsValid() ? Came->Trunk() : FVector(0); if (To == 1 && !Came.IsValid()) { Drop(); return true; } if (Walk(D, FVector(At.X, At.Y, To == 3 ? At.Z : D->GetActorLocation().Z - 91.), 3.5f, Dt, 110.) || VicT > 30.f) { Stage = 3; VicT = 0.f; D->Mood = ADHPerson::Wait; if (To == 2) C()->Sound(TEXT("door_open"), At, .8f, .75f); else if (To == 1 && Came.IsValid() && !Came->IsBike() && (bLid = FDHHaul::Ready(Came.Get()))) C()->Sound(TEXT("door_open"), At, .7f, .9f); } }
	else if (VicT > .6f) Load();
	return true;
}
void UDHDanny::Follow(ADHPerson* D, ADHNick* N, float Dt)
{
	const ADHBus* Bs = B(); ADHCar* Rd = Bs && Bs->bIn ? Bs->Car.Get() : N->Car.Get(); if (Rd && Rd->Kind != TEXT("citybus")) Came = Rd;
	if (Rd)
	{
		if (D->Mood == ADHPerson::Ride) { if (D->Car != Rd) D->StepOut(1.); return; } bool bSeat = !(Rd->IsBike() && Rd->Laden); for (const ADHPerson* R : Rd->Riders) if (IsValid(R) && R != D && R->Seat == 1) bSeat = false; if (!Rd->IsBike() && FDHHaul::In(Rd, TEXT("front")).Num()) bSeat = false; if (!bSeat) { if (NoSeat != Rd) { NoSeat = Rd; Shout(TEXT("There's no seat for me.")); } return; }
		const FVector Q = Rd->OnGround(FVector(Rd->Size.Y + .5, 0., Rd->DriverAt.Z)); const double Gap = FVector::Dist2D(Q, D->GetActorLocation()); Chase = FMath::Abs(Rd->Speed) > 3.f || Gap < 700. ? Chase + Dt * (FMath::Abs(Rd->Speed) > 3.f ? 1.f : .8f) : 0.f; if ((Gap < 120. && FMath::Abs(Rd->Speed) < 4.f) || Chase > 2.5f || Gap > 3000.) { D->SitIn(Rd, 1); Chase = 0.f; if (Rd->IsBike()) Say(TEXT("on")); else C()->Sound(TEXT("door_close"), Rd->GetActorLocation(), .7f); return; } Walk(D, FVector(Q.X, Q.Y, D->GetActorLocation().Z - 91.), 5.f, Dt, 60.); return; // nobody is left behind
	}
	Chase = 0.f; if (D->Mood == ADHPerson::Ride) D->StepOut(1.); const FVector Me = N->Where(); const double Gp = FVector::Dist(Me, D->GetActorLocation()); if (Gp > 6000.) { D->SetActorLocation(Me - N->GetActorForwardVector() * 300., false, nullptr, ETeleportType::TeleportPhysics); return; } if (Gp > 320.) Walk(D, FVector(Me.X, Me.Y, Me.Z - 93.), Gp > 900. ? 5.f : 2.4f, Dt, 260.); else if (D->Mood == ADHPerson::Go) D->Mood = ADHPerson::Wait;
}
void UDHDanny::Over() { Victim = nullptr; Stage = 0; Pause(); if (ADHPerson* D = Man()) { if (D->Car) D->StepOut(1.); C()->People.Remove(D); D->Destroy(); } G()->Danny = nullptr; }
bool UDHDanny::Home(ADHNick* N)
{
	ADHBus* Bs = B(); if (!Base() || !IsValid(Bs->Car)) return false; if (N->Car) N->GetOut(true); if (Bs->bIn) Bs->Leave(false); Bs->Car->Hull->SetPhysicsLinearVelocity(FVector(0)); Bs->Car->Hp = FMath::Max(Bs->Car->Hp, 40.f); HangAt = Bs->Door(1.6) + FVector(0, 0, 97.); Hang = 12.f; N->Put(HangAt, Bs->Car->GetActorRotation().Yaw + 90.f); UE_LOG(LogTemp, Display, TEXT("DANNY home is the bus at %s"), *HangAt.ToCompactString()); return true;
}

// ---- every tick ---------------------------------------------------------------------------------------------------------------
void UDHDanny::Tick(float Dt)
{
	ADHTown* Tn = ADHTown::Get(this); ADHCity* Ct = C(); UDHState* Q = S(); ADHStory* Yy = Y(); ADHNick* N = Ct ? Ct->Nick() : nullptr; if (!Tn || !Tn->Ready() || !N || !Q || !Yy || !G() || !K() || Yy->Phase == ADHStory::Off || Yy->Night > 0 || !Q->bOwn) return; ADHBus* Bs = B();
	if (Hang > 0.f) { Hang -= Dt; const bool bUp = Tn->Loaded(HangAt); if (!bUp) { N->SetActorLocation(HangAt, false, nullptr, ETeleportType::TeleportPhysics); N->GetCharacterMovement()->Velocity = FVector(0); } else if (Hang < 11.f) Hang = 0.f; }
	if (!bBegun && Bs && G()->Kept.Num() >= FMath::Min(1, Q->Garage.Num()) && (!Base() || IsValid(Bs->Car))) { bBegun = true; Restore(); if (Base() && FVector::Dist2D(N->Where(), FVector(1300., -1700., 0.)) < 1500. && !FParse::Param(FCommandLine::Get(), TEXT("Own"))) Home(N); }
	if (Q->Has(TEXT("second")) && !IsValid(Spare) && !Q->Camp.ContainsByPredicate([](const FDHCamp& O) { return O.Kind == TEXT("tow") && !O.bTruck && O.Own < 0; })) { Spare = Ct->Spawn(TEXT("tow"), FVector2D(8.2, -26.5), FVector2D(0, 1), false, FLinearColor(.05f, .09f, .07f)); if (Spare) { Spare->bKeep = Spare->bStolen = Spare->bMine = true; Spare->bLocked = false; } }
	for (auto It = Lain.CreateIterator(); It; ++It) if (!It->Key.IsValid() || It->Key->Mood != ADHPerson::Down) It.RemoveCurrent(); for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Mood == ADHPerson::Down && It->bTied && It->bHis) Lain.FindOrAdd(*It) += Dt;
	Slow -= Dt; if (Slow <= 0.f) { Slow = 1.f; if (Hired()) Orders(); }
	ADHPerson* D = Man(); if (Bs && (Bs->Busy() || Bs->Away())) return; if (!D) { if (!bAway) { DownT -= Dt; if (DownT <= 0.f) Put(Post(), 180.f); return; } Work(nullptr, Dt); return; }
	if (D->Mood == ADHPerson::Down) { Drop(); D->Tags.Remove(TEXT("come")); if (DownT <= 0.f) { DownT = 60.f; Pause(); Tell(FString::Printf(TEXT("%s is down. He'll be back at %s later"), DName, Base() ? TEXT("the bus") : TEXT("the garage"))); } DownT -= Dt; if (DownT < 30.f && FVector::Dist(D->Lying(), N->Where()) > 2500.) { Ct->People.Remove(D); D->Destroy(); G()->Danny = nullptr; } else if (DownT <= .1f) { D->WakeUp(D->Lying()); D->Hp = 160.f; D->Mood = ADHPerson::Wait; DownT = 0.f; } return; } DownT = 0.f; if (!Hired()) return; D->bLoaded = true;
	if (Trace()) { static float Tr = 0.f; Tr -= Dt; if (Tr < 0.f) { Tr = 1.f; UE_LOG(LogTemp, Display, TEXT("DANNY at %s mood %d speed %.1f way %d to %s, victim %d, %s"), *D->GetActorLocation().ToCompactString(), int32(D->Mood), D->GetVelocity().Size() * .01, Way.Num(), Way.Num() ? *Way[0].ToCompactString() : TEXT("-"), Victim.IsValid(), *Now); } }
	if (UDHFolk* Fo = UDHFolk::Get(this)) if (Fo->Posted()) { if (Along() || Base() || Send.Num()) Fo->Post(false); else { if (!Now.IsEmpty() && !bAway) Pause(); if (!bAway) return; } } // on the roof
	const bool bCome = Along(); { ADHPerson* Foe = nullptr; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bFoe && It->Mood == ADHPerson::Fight && FVector::Dist(It->GetActorLocation(), D->GetActorLocation()) < 1200.) Foe = *It; if (Foe && D->Mood != ADHPerson::Ride) { if (Victim.IsValid()) Drop(); Pause(); D->Attack(Foe); } if (D->Mood == ADHPerson::Fight) return; } // a fight comes before everything
	if (!N->Car && !(Bs && Bs->bIn)) { const FVector Q0 = N->Where() - FVector(0, 0, 93.); if (!Trail.Num() || FVector::Dist(Trail.Last(), Q0) > 80.) { if (Trail.Num() && FVector::Dist(Trail.Last(), Q0) > 600.) Trail.Reset(); Trail.Add(Q0); if (Trail.Num() > 90) Trail.RemoveAt(0); } }
	if (ByBus() && FMath::Abs(Bs->Car->Speed) < 1.5f) // whoever sits in the bus goes home from the bus, wherever it stands
	{
		if (K()->AtBus()) { if (!Now.IsEmpty() && !bAway) Pause(); if (!K()->Walked() && D->Mood != ADHPerson::Ride) if (Walk(D, Bs->Door(1.2), 1.6f, Dt, 110.) && D->Mood == ADHPerson::Go) D->Mood = ADHPerson::Wait; return; }
		if (Send.Num() && InBus(Send[0]) && C()->Wanted == 0) { SendT -= Dt; if (SendT <= 0.f && K()->Idle()) { SendT = 3.f; const int32 Id = Send[0]; Send.RemoveAt(0); K()->Hand(Id, true); if (Send.Num()) SendT = .3f; if (K()->Idle()) Send.Reset(); /* no car can get here */ return; } }
	}
	const bool bRides = N->Car && Bs && N->Car == Bs->Car; if (bCome || (Base() && (bRides || Bs->bIn))) { if (Bs && Bs->bIn) Came = Bs->Car; if (N->Car) Came = N->Car; if (Haul(D, N, Dt)) return; if (!bCome && !List.Num()) { Follow(D, N, Dt); return; } if (bCome || bRides) { if (!Now.IsEmpty() && !bAway) Pause(); Follow(D, N, Dt); return; } }
	if (Send.Num()) { SendT -= Dt; if (SendT <= 0.f && K()->Idle()) { SendT = 3.f; const int32 Id = Send[0]; Send.RemoveAt(0); K()->Hand(Id, true); } return; }
	if (!bAway && Haul(D, N, Dt)) { if (!Now.IsEmpty()) Pause(); return; } if (List.Num()) { Work(D, Dt); if (!Now.IsEmpty()) return; } if (bAway || !Man()) return; D = Man();
	if (N->Body || Victim.IsValid()) Helping = 20.f; else Helping -= Dt; if (Base() && Helping > 0.f && !N->Car && !(Bs && Bs->bIn) && FVector::Dist(N->Where(), D->GetActorLocation()) < 5000.) { Follow(D, N, Dt); return; } // people are being loaded: he stays with it
	if (D->Mood == ADHPerson::Ride) { if (!Base()) D->StepOut(1.); return; } const FVector Pt = Post(); const double Gp = FVector::Dist2D(D->GetActorLocation(), Pt); if (Gp > 9000. || (Gp > 2500. && FVector::Dist(D->GetActorLocation(), N->Where()) > 6000.)) { D->SetActorLocation(Pt + FVector(0, 0, 97.), false, nullptr, ETeleportType::TeleportPhysics); return; } if (Gp > 130.) Walk(D, Pt, 1.6f, Dt, 90.); else if (D->Mood == ADHPerson::Go) D->Mood = ADHPerson::Wait;
}

// ---- talking to him -----------------------------------------------------------------------------------------------------------
void UDHDanny::Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	ADHPerson* D = Man(); if (!Y() || Y()->Night > 0 || Y()->Phase != ADHStory::Play || N->Car || N->Carrying()) return; const FVector Me = N->Where(); const ADHBus* Bs = B();
	if (D && Hired() && !(Bs && Bs->bIn)) for (ADHCar* V : Cars()) { const FVector A = V->OnGround(FVector(0., 0., -V->Size.X * .5 - .5)); if (V->Gone || V->Sitter || FVector::Dist2D(FDHOffer::Any(A), Me) > 95. || FMath::Abs(A.Z + 93. - Me.Z) > 150.) continue; const TWeakObjectPtr<ADHCar> W = V; F.Add({ V->bMarked ? FString::Printf(TEXT("Marked keep. Let %s take it apart again"), DName) : FString::Printf(TEXT("Mark it keep, so %s never takes it apart"), DName), 0.f, 4., [this, W] { if (ADHCar* X = W.Get()) { X->bMarked = !X->bMarked; List.RemoveAll([X](const FJob& J) { return J.Car == X && X->bMarked && (J.Do == TEXT("chop") || J.Do == TEXT("crush")) && J.Do.Len(); }); if (!List.Num()) Pause(); C()->Sound(TEXT("ui"), X->GetActorLocation(), .5f, 1.3f); Note(); } } }); break; }
	if (!D || D->Mood == ADHPerson::Down || D->Mood == ADHPerson::Fight || Victim.IsValid() || (Bs && Bs->Busy())) return; const FVector A = D->GetActorLocation() - Me; if (A.Size() > (Bs && Bs->bIn ? 190. : 230.) || FMath::Abs(A.Z) > 120. || (D->Mood == ADHPerson::Ride && !(Bs && Bs->bIn))) return;
	FDHOffer::To(D->GetActorLocation()); if (Hired()) E.Add({ FString::Printf(TEXT("Talk to %s"), DName), 0.f, .55, [this] { Page(); } }); else E.Add({ FString::Printf(TEXT("Hire %s, $5,000"), DName), 0.f, .55, [this] { Hire(); } });
}
void UDHDanny::Hire() { TArray<UDHGarage::FRow> R; G()->Rows(R, false); for (const auto& Q : R) if (Q.Id == TEXT("hand")) { if (S()->Cash < Q.Cost) Tell(FString::Printf(TEXT("You need $%s to hire %s"), *UDHState::Money(Q.Cost), DName)); else if (G()->Buy(Q)) Shout(TEXT("Okay. Who goes home first?")); } }
void UDHDanny::Show(FDHSheet& Q, bool bBack) { if (bBack) { Q.Rows.Add({ FString::Printf(TEXT("Back to %s"), DName), TEXT(""), TEXT(""), true, [this] { Page(); } }); Q.Cancel = [this] { Page(); }; } else Q.Cancel = [] {}; Y()->Ask(Q); }
bool UDHDanny::InBus(int32 Id) const { const FDHGuest* X = S()->Guests.FindByPredicate([Id](const FDHGuest& Z) { return Z.Id == Id; }); return X && X->Room == ADHBus::Room; }
bool UDHDanny::ByBus() const { const ADHPerson* D = Man(); const ADHBus* Bs = B(); return D && Hired() && Bs && Bs->Own() && IsValid(Bs->Car) && !Bs->Away() && !Bs->Busy() && !Victim.IsValid() && D->Mood != ADHPerson::Down && D->Mood != ADHPerson::Fight && (D->Car ? D->Car == Bs->Car : FVector::Dist(D->GetActorLocation(), Bs->Car->GetActorLocation()) < 2500.); }
bool UDHDanny::MoreFromBus() const { return Send.Num() && InBus(Send[0]) && C()->Wanted == 0 && ByBus(); }
void UDHDanny::GiveBus() { Send.Reset(); Picked.Reset(); for (const FDHGuest& X : S()->Guests) if (!X.bPaid && X.Room == ADHBus::Room) Send.Add(X.Id); SendT = .5f; if (Send.Num()) Shout(TEXT("I'll walk them out.")); }
void UDHDanny::Page(const FString& News)
{
	FDHSheet Q; Q.Title = DName; const ADHBus* Bs = B(); ADHKeep* Kp = K(); UDHState* St = S(); auto Row = [&](const FString& L, TFunction<void()> Do, const FString& R = FString(), const FString& U = FString()) { Q.Rows.Add({ L, R, U, bool(Do), Do }); }; if (!News.IsEmpty()) Row(News, nullptr);
	const bool bOut = Along(); if (bOut) Row(Base() ? TEXT("Wait at the bus") : TEXT("Go back to the garage"), [this] { Come(false); }); else Row(TEXT("Come with me. You tie them up and load them"), [this] { Come(true); });
	if (Bs && Bs->Own()) { if (Base()) Row(TEXT("Let's work out of the garage again"), [this] { SetBase(false); }); else Row(TEXT("The bus is our base for a while"), [this] { SetBase(true); }, TEXT(""), TEXT("He works from the bus. If you're beaten or arrested, you come to there and not at the garage")); if (!Bs->Away() && (Base() || Bs->bIn || FVector::Dist(Bs->Car ? Bs->Car->GetActorLocation() : FVector(1e8), C()->Nick()->Where()) < 2500.)) Row(TEXT("Run an errand on the motorcycle"), [this] { B()->Errands(); }); }
	if (const ADHDog* Dg = ADHDog::Get(this)) if (Dg->Home()) Row(FString::Printf(TEXT("%s: %s"), *Dg->Called(), Dg->bOutside ? TEXT("with you") : Dg->Sulks() ? TEXT("sulking. Nobody has looked after him") : S()->Prep.FindRef(TEXT("dog_bus")) ? TEXT("in the bus, on his blanket") : TEXT("in his basket")), nullptr);
	TArray<const FDHGuest*> All; const bool bBy = ByBus(), bUp = !Base(); auto Can = [bBy, bUp](const FDHGuest& X) { return !X.bPaid && (X.Room == ADHBus::Room ? bBy : bUp); }; for (const FDHGuest& X : St->Guests) if (Can(X)) All.Add(&X); int32 Sum = 0, M = 0; const TCHAR* Dw = bUp ? TEXT("Bring down") : TEXT("Walk out"); for (const FDHGuest* X : All) if (Picked.Contains(X->Id)) { Sum += Kp->PriceFor(X->Id, true); M++; }
	if (Send.Num()) { Row(FString::Printf(TEXT("%s: %d more"), bUp ? TEXT("Bringing down") : TEXT("Walking out"), Send.Num()), nullptr); Row(TEXT("Never mind"), [this] { Send.Reset(); Page(); }); } else if (!All.Num()) Row(TEXT("There is nobody to give back"), nullptr); else
	{
		if (M) Row(FString::Printf(TEXT("%s %s"), Dw, M == 1 ? TEXT("1 person") : *FString::Printf(TEXT("%d people"), M)), [this] { Send = Picked.Array(); Picked.Reset(); SendT = .5f; Shout(TEXT("I'll get them.")); }, TEXT("$") + UDHState::Money(Sum)); else Row(TEXT("Pick who goes, then send him"), nullptr); const bool bAll = M < All.Num(); Row(bAll ? TEXT("Pick everybody") : TEXT("Pick nobody"), [this, bAll, Can] { Picked.Reset(); if (bAll) for (const FDHGuest& X : S()->Guests) if (Can(X)) Picked.Add(X.Id); Page(); });
		for (const FDHGuest* X : All) { const int32 Id = X->Id; Row((Picked.Contains(Id) ? TEXT("[ X ]   ") : TEXT("[    ]   ")) + X->Name, [this, Id] { if (!Picked.Remove(Id)) Picked.Add(Id); Page(); }, TEXT("$") + UDHState::Money(Kp->PriceFor(Id, true)), FString::Printf(TEXT("$%s if you drive"), *UDHState::Money(Kp->PriceFor(Id, false)))); } Row(TEXT("Drive somebody out yourself"), [this] { DrivePage(); });
	}
	WorkRows(Q); Q.Foot = bOut ? TEXT("He rides with you, ties up whoever you knock out and puts them in the car") : !bUp ? TEXT("Who goes back? Somebody pulls up behind the bus for each of them, he walks them out, and that's safe. Keep the bus where it is") : TEXT("Who goes back? He brings them to the yard, and that's safe. Driving them across town pays more, but it may be a trap"); Show(Q, false);
}
void UDHDanny::WorkRows(FDHSheet& Q)
{
	auto Row = [&](const FString& L, TFunction<void()> Do, const FString& R = FString()) { Q.Rows.Add({ L, R, TEXT(""), bool(Do), Do }); }; Row(TEXT("# Work"), nullptr);
	for (int32 I = 0; I < List.Num(); I++) if (List[I].bAsk && List[I].Car.IsValid()) { const TWeakObjectPtr<ADHCar> W = List[I].Car; Row(FString::Printf(TEXT("%s. %s: yes"), *Dear(W.Get()), *Words(List[I])), [this, W] { for (FJob& J : List) if (J.Car == W) J.bAsk = false; Page(); }); Row(TEXT("No, keep the ") + List[I].Name, [this, W] { if (W.IsValid()) W->bMarked = true; List.RemoveAll([W](const FJob& J) { return J.Car == W; }); Note(); Page(); }); }
	const bool bStop = Num(TEXT("stop")) > 0; if (List.Num()) { Row(FString::Printf(TEXT("His list: %d thing%s to do"), List.Num(), List.Num() == 1 ? TEXT("") : TEXT("s")), [this] { ListPage(); }); Row(bStop ? TEXT("Go on with your work") : TEXT("Stop working for now"), [this, bStop] { P(TEXT("stop")) = !bStop; if (!bStop) Pause(); S()->Keep(); Page(); }); }
	if (UDHFolk* Fo = UDHFolk::Get(this)) if (Fo->Built() && !Base()) { if (Fo->Asleep()) Row(TEXT("Asleep on the roof. Wake him"), [this, Fo] { Fo->Post(true); }); else if (Fo->Posted()) Row(TEXT("Come down from the lookout"), [this, Fo] { Fo->Post(false); Shout(TEXT("Coming down.")); }); else Row(TEXT("Keep watch on the roof, and call out patrols"), [this, Fo] { if (Along()) Come(false); Fo->Post(true); Shout(TEXT("I'll be up there.")); }); }
	Row(TEXT("Take cars apart"), [this] { ChopPage(); }); Row(TEXT("Repair, wash, paint, plates, or the docks"), [this] { CarPage(); }); Row(TEXT("Fetch a car I left somewhere"), [this] { FetchPage(); }); const int32 H = Hungry(); if (Queued(TEXT("feed"), nullptr)) Row(TEXT("He is going to feed them"), nullptr); else if (H) Row(FString::Printf(TEXT("Feed the people in the %s, %d hungry"), Base() ? TEXT("bus") : TEXT("rooms"), H), [this] { Add(TEXT("feed")); Page(); }); else Row(Base() ? TEXT("Nobody in the bus is hungry") : TEXT("Nobody upstairs is hungry"), nullptr);
	const int32 Pt = Bench() + (Base() && B() ? B()->Parts() : 0); if (Pt) { if (Queued(TEXT("sell"), nullptr)) Row(TEXT("He is going to sell the parts"), nullptr); else Row(TEXT("Sell the parts on the bench, a little cheaper than you would"), [this] { Add(TEXT("sell")); Page(); }, TEXT("$") + UDHState::Money(FMath::RoundToInt(Pt * .74f * .87f / 5.f) * 5)); } Row(TEXT("Go shopping: rounds and food"), [this] { ShopPage(); }); Row(TEXT("Standing orders"), [this] { OrdersPage(); }); Row(TEXT("How good he is"), [this] { LevelPage(); });
}
void UDHDanny::DrivePage() { FDHSheet Q; Q.Title = TEXT("Drive somebody out"); Q.Foot = TEXT("Carry them to a car and follow the arrows. One at a time"); if (!K()->Idle()) Q.Rows.Add({ TEXT("Call that off"), TEXT(""), TEXT("Somebody is expected already"), true, [this] { K()->Hand(0, false); DrivePage(); } }); else for (const FDHGuest& X : S()->Guests) if (!X.bPaid) { const int32 Id = X.Id; Q.Rows.Add({ X.Name, TEXT("$") + UDHState::Money(K()->PriceFor(Id, false)), TEXT(""), true, [this, Id] { K()->Hand(Id, false); } }); } Show(Q); }
void UDHDanny::ListPage() { FDHSheet Q; Q.Title = TEXT("His list"); Q.Foot = TEXT("From top to bottom. A fight, people you send him for and riding with you come first"); for (int32 I = 0; I < List.Num(); I++) { const FString W = Words(List[I]), No = I == 0 && !Now.IsEmpty() ? FString() : WhyNot(List[I]); Q.Rows.Add({ W + TEXT(". Take it off the list"), I == 0 && !Now.IsEmpty() ? TEXT("now") : TEXT(""), No.IsEmpty() ? FString() : TEXT("Waiting: ") + No, !(bAway && I == 0), [this, I] { if (List.IsValidIndex(I)) { if (I == 0) Pause(); List.RemoveAt(I); Note(); } ListPage(); } }); } if (!List.Num()) Q.Rows.Add({ TEXT("Nothing on it"), TEXT(""), TEXT(""), false, nullptr }); Show(Q); }
void UDHDanny::ChopPage()
{
	FDHSheet Q; Q.Title = TEXT("Take cars apart"); Q.Foot = TEXT("Up to eight in a row. The parts go on your bench, and he keeps 13% of what his bring"); for (ADHCar* V : Cars()) { const TWeakObjectPtr<ADHCar> W = V; const FString Nm = V->Title.IsEmpty() ? ADHCar::NameOf(V->Kind) : V->Title, Tx = Nm + TEXT(", ") + Where(V); if (V->bMarked) { Q.Rows.Add({ Tx + TEXT(". Marked keep"), TEXT(""), TEXT(""), false, nullptr }); continue; }
		if (Queued(TEXT("chop"), V)) Q.Rows.Add({ TEXT("[ X ]  ") + Tx, TEXT(""), TEXT(""), true, [this, W] { if (List.Num() && List[0].Car == W) Pause(); List.RemoveAll([W](const FJob& J) { return J.Car == W && J.Do == TEXT("chop"); }); Note(); ChopPage(); } }); else Q.Rows.Add({ TEXT("[    ]  ") + Tx, V->Gone ? FString::Printf(TEXT("%d pieces off"), V->Gone) : FString(), TEXT(""), true, [this, W] { if (!W.IsValid()) return; if (!Dear(W.Get()).IsEmpty()) SurePage(W); else { Add(TEXT("chop"), W.Get()); ChopPage(); } } });
		if (V->Gone && !Queued(TEXT("crush"), V)) Q.Rows.Add({ TEXT("         Only send the rest of the ") + Nm + TEXT(" away"), TEXT(""), TEXT(""), true, [this, W] { if (W.IsValid()) Add(TEXT("crush"), W.Get()); ChopPage(); } }); } if (!Q.Rows.Num()) Q.Rows.Add({ Base() ? TEXT("There is no stolen car by the bus") : TEXT("There is no car in the garage or the yard"), TEXT(""), TEXT(""), false, nullptr }); Show(Q);
}
void UDHDanny::SurePage(TWeakObjectPtr<ADHCar> W) { if (!W.IsValid()) { ChopPage(); return; } FDHSheet Q; Q.Title = TEXT("Sure?"); Q.Foot = Dear(W.Get()) + TEXT(". Once he has started, there is no way back"); Q.Rows.Add({ TEXT("Yes, take it apart"), TEXT(""), TEXT(""), true, [this, W] { if (W.IsValid()) Add(TEXT("chop"), W.Get()); ChopPage(); } }); Q.Rows.Add({ TEXT("No, leave it alone"), TEXT(""), TEXT(""), true, [this] { ChopPage(); } }); Show(Q, false); }
void UDHDanny::CarPage() { FDHSheet Q; Q.Title = TEXT("Which car?"); for (ADHCar* V : Cars()) { const TWeakObjectPtr<ADHCar> W = V; Q.Rows.Add({ (V->Title.IsEmpty() ? ADHCar::NameOf(V->Kind) : V->Title) + TEXT(", ") + Where(V), FString::Printf(TEXT("%d%% sound"), FMath::RoundToInt(V->Hp)), TEXT(""), true, [this, W] { OnePage(W); } }); } if (!Q.Rows.Num()) Q.Rows.Add({ Base() ? TEXT("There is no car of yours by the bus") : TEXT("There is no car in the garage or the yard"), TEXT(""), TEXT(""), false, nullptr }); Show(Q); }
void UDHDanny::OnePage(TWeakObjectPtr<ADHCar> W)
{
	ADHCar* V = W.Get(); if (!V) { CarPage(); return; } FDHSheet Q; Q.Title = V->Title.IsEmpty() ? ADHCar::NameOf(V->Kind) : V->Title; Q.Foot = Big(Where(V)) + FString::Printf(TEXT(", %d%% sound"), FMath::RoundToInt(V->Hp)); const int32 Pr = FixCost(V); auto Row = [&](const TCHAR* What, const FString& Tx, bool bCan) { const FString Wh = What; const bool bQ = Queued(Wh, V); Q.Rows.Add({ Tx + (bQ ? TEXT(". It's on his list") : TEXT("")), TEXT(""), TEXT(""), bCan && !bQ, [this, W, Wh] { if (W.IsValid()) Add(Wh, W.Get()); OnePage(W); } }); };
	if (V->Gone) Q.Rows.Add({ FString::Printf(TEXT("%d pieces are missing. All he can do is take the rest off"), V->Gone), TEXT(""), TEXT(""), false, nullptr }); else { Row(TEXT("fix"), Pr ? FString::Printf(TEXT("Repair it, $%s"), *UDHState::Money(Pr)) : FString(TEXT("Nothing to repair")), Pr > 0); Row(TEXT("wash"), TEXT("Wash it"), true); const bool bP = Queued(TEXT("paint"), V); Q.Rows.Add({ bP ? FString(TEXT("Paint it. It's on his list")) : FString::Printf(TEXT("Paint it, $%d"), PaintCost), TEXT(""), TEXT(""), !bP && !V->IsBike(), [this, W] { PaintPage(W); } }); Row(TEXT("plate"), FString::Printf(TEXT("Other plates, $%d"), PlateCost), true); const FString No = ShipNo(V); Row(TEXT("ship"), No.IsEmpty() ? FString(TEXT("Take it to the docks and put it in your container")) : TEXT("The docks: ") + No, No.IsEmpty()); }
	Q.Rows.Add({ V->bMarked ? TEXT("He may take it apart again") : TEXT("Mark it keep: he never takes it apart"), TEXT(""), TEXT(""), true, [this, W] { if (W.IsValid()) { W->bMarked = !W->bMarked; if (W->bMarked) List.RemoveAll([W](const FJob& J) { return J.Car == W && (J.Do == TEXT("chop") || J.Do == TEXT("crush")); }); if (!List.Num()) Pause(); Note(); } OnePage(W); } }); Q.Rows.Add({ TEXT("Another car"), TEXT(""), TEXT(""), true, [this] { CarPage(); } }); Show(Q);
}
void UDHDanny::PaintPage(TWeakObjectPtr<ADHCar> W) { FDHSheet Q; Q.Title = TEXT("Which color?"); Q.Foot = FString::Printf(TEXT("$%d for the paint, when he starts"), PaintCost); for (const FTin& X : Tins) { const FString Nm = X.Name; Q.Rows.Add({ Big(Nm), TEXT(""), TEXT(""), true, [this, W, Nm] { if (W.IsValid()) Add(TEXT("paint"), W.Get(), Nm); OnePage(W); } }); } Q.Rows.Add({ TEXT("Leave it as it is"), TEXT(""), TEXT(""), true, [this, W] { OnePage(W); } }); Show(Q, false); }
void UDHDanny::FetchPage() { FDHSheet Q; Q.Title = TEXT("Fetch a car"); Q.Foot = TEXT("He takes the second tow truck"); if (!S()->Has(TEXT("second"))) Q.Rows.Add({ TEXT("He needs the second tow truck for that. The workbench sells it"), TEXT(""), TEXT(""), false, nullptr }); else for (ADHCar* V : Lost()) { const TWeakObjectPtr<ADHCar> W = V; const bool bQ = Queued(TEXT("fetch"), V); Q.Rows.Add({ (V->Title.IsEmpty() ? ADHCar::NameOf(V->Kind) : V->Title) + TEXT(", by ") + K()->Where(V->GetActorLocation()), bQ ? TEXT("on his list") : TEXT(""), TEXT(""), !bQ, [this, W] { if (W.IsValid()) Add(TEXT("fetch"), W.Get()); FetchPage(); } }); } if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("You left no car anywhere"), TEXT(""), TEXT(""), false, nullptr }); Show(Q); }
void UDHDanny::ShopPage()
{
	FDHSheet Q; Q.Title = TEXT("Shopping"); Q.Foot = TEXT("He buys what is missing up to here, with your money"); struct FLim { const TCHAR* Id; const TCHAR* Name; int32 Def; TArray<int32> St; }; const FLim L[] = { { TEXT("shots"), TEXT("Rounds for each gun"), 40, { 0, 20, 40, 60, 100, 150 } }, { TEXT("food"), TEXT("Plates of food"), 12, { 0, 4, 8, 12, 24, 40 } } };
	for (const FLim& X : L) { const FString Id = X.Id; const int32 Is = S()->Prep.Contains(TEXT("dan_") + Id) ? Num(Id) : X.Def; const TArray<int32> St = X.St; Q.Rows.Add({ X.Name, FString::Printf(TEXT("up to %d"), Is), TEXT(""), true, [this, Id, Is, St] { P(Id) = St[(St.Find(Is) + 1) % St.Num()]; S()->Keep(); ShopPage(); } }); } int32 Fd; TMap<FString, int32> R; const int32 Sum = Basket(Fd, R); const bool bGo = Queued(TEXT("shop"), nullptr), bCan = Sum > 0 && !bGo && S()->Cash >= Sum;
	Q.Rows.Add({ bCan ? FString::Printf(TEXT("Go. It comes to $%s"), *UDHState::Money(Sum)) : bGo ? FString(TEXT("He is on his way")) : Sum ? FString::Printf(TEXT("It comes to $%s, and you have $%s"), *UDHState::Money(Sum), *UDHState::Money(S()->Cash)) : FString(TEXT("Everything is there")), TEXT(""), TEXT(""), bCan, [this] { Add(TEXT("shop")); Page(); } }); Show(Q);
}
void UDHDanny::OrdersPage()
{
	FDHSheet Q; Q.Title = TEXT("Standing orders"); Q.Foot = TEXT("He never cuts your own trucks, a car you had repaired or painted, or one marked keep. He asks before a valuable one"); auto Row = [&](const FString& Id, const FString& Tx) { const bool b = Num(Id) > 0; Q.Rows.Add({ (b ? TEXT("[ X ]  ") : TEXT("[    ]  ")) + Tx, TEXT(""), TEXT(""), true, [this, Id, b] { P(Id) = !b; S()->Keep(); OrdersPage(); } }); }; Row(TEXT("auto"), TEXT("Take apart every stolen car I leave in these spaces")); Row(TEXT("sell"), TEXT("Sell parts when there are many")); for (int32 I = 0; I < 16; I++) Row(FString::Printf(TEXT("space%d"), I), FString::Printf(TEXT("Space %d"), I + 1)); Show(Q);
}
void UDHDanny::LevelPage() { FDHSheet Q; Q.Title = TEXT("How good he is"); Q.Foot = TEXT("Faster, and fewer mistakes, the more often he does it"); for (const FSort& X : Sorts) { const int32 L = Level(X.Id); Q.Rows.Add({ X.Name, FString::Printf(TEXT("level %d of 5"), L + 1), L < 4 ? FString::Printf(TEXT("Next after %d more"), Tiers[L + 1] - Num(FString(TEXT("xp_")) + X.Id)) : FString(), false, nullptr }); } Show(Q); }
