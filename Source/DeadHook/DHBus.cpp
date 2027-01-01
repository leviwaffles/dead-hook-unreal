#include "DHBus.h"
#include "DHDanny.h"
#include "DHArms.h"
#include "DHBank.h"
#include "DHBike.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHDeep.h"
#include "DHGarage.h"
#include "DHKeep.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHTow.h"
#include "DHTown.h"
#include "DHUnder.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

static constexpr double FLOOR = .485; static const TCHAR* BUS = TEXT("basebus");
/** From the bus's own space (x right, y up, nose to -z) to where its meshes hang. */
static FVector In(double X, double Y, double Z) { return FVector(X, Z, Y) * 100.; }

// ---- somebody drives along a line ----------------------------------------------------------------------------------------
void FDHRide::Set(ADHCar* C, const TArray<FVector>& W, bool bAtEnd) { Car = C; Way = W; Long = 0.; V = 0.; Held = 0.f; bOver = false; for (int32 I = 1; I < Way.Num(); I++) Long += FVector::Dist2D(Way[I - 1], Way[I]); S = bAtEnd ? Long : 0.; if (C) { C->bStill = true; C->Freeze(true); Put(S); } }
FVector FDHRide::At(double Q) const
{
	if (Way.Num() < 2) return Way.Num() ? Way[0] : FVector(0); if (Q < 0.) return Way[0] + (Way[0] - Way[1]).GetSafeNormal2D() * -Q; for (int32 I = 1; I < Way.Num(); I++) { const double D = FVector::Dist2D(Way[I - 1], Way[I]); if (Q <= D || I == Way.Num() - 1) return Way[I - 1] + (Way[I] - Way[I - 1]) * (D > 0. ? Q / D : 0.); Q -= D; } return Way.Last();
}
/** The front wheels are where the line has got to, the back ones follow. */
void FDHRide::Put(double Q)
{
	ADHCar* C = Car.Get(); if (!C) return; const double Fr = -C->Axles.X * 100., Bk = C->Axles.Y * 100.; auto Down = [&](FVector P) { FHitResult H; if (C->GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0, 0, 130.), P - FVector(0, 0, 320.), FCollisionObjectQueryParams(ECC_WorldStatic))) P.Z = H.ImpactPoint.Z; return P; }; const FVector A = Down(At(Q)), B = Down(At(Q - Fr - Bk)); const FVector D = (A - B).GetSafeNormal(); if (D.IsZero()) return; const FVector Was = C->GetActorLocation(); C->SetGround(A - D * Fr, FRotationMatrix::MakeFromXZ(D, FVector::UpVector).ToQuat()); const double M = (C->GetActorLocation() - Was) | D; if (FMath::Abs(M) < 200.) C->Roll(float(M * .01 / C->WheelRadius), true, false);
}
bool FDHRide::Go(float Dt, double Top, bool bBack)
{
	ADHCar* C = Car.Get(); if (!C || bOver) return true; const double Left = bBack ? S : Long - S, Want0 = FMath::Min(Top, .8 + Left * .0045); bool bPast = false; const FVector F = C->GetActorForwardVector() * (bBack ? -1. : 1.); bool bBlock = false;
	if (Held < 9.f && Left > 60.) { FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHRide), false, C); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_PhysicsBody); O.AddObjectTypesToQuery(ECC_Pawn); const FVector A = C->GetActorLocation() + F * (C->Size.X * 50. - 40.); bBlock = C->GetWorld()->SweepSingleByObjectType(H, A, A + F * (150. + V * 60.), FQuat::Identity, O, FCollisionShape::MakeSphere(62.f), Q); if (bBlock) if (ADHPerson* P = Cast<ADHPerson>(H.GetActor())) { /* a honk, and they step aside; whoever stays is squeezed past at a walk */ if (Held <= 0.f) if (ADHCity* Ct = ADHCity::Get(C)) Ct->Sound(TEXT("horn"), C->GetActorLocation(), .5f); P->MakeWay(C); if (Held > 2.f) { bBlock = false; bPast = true; } } }
	Held = bPast ? Held : bBlock ? Held + Dt : Held >= 9.f ? Held : FMath::Max(0.f, Held - Dt * .5f); V = FMath::FInterpConstantTo(float(V), bBlock ? 0.f : float(bPast ? FMath::Min(Want0, 1.8) : Want0), Dt, bBlock ? 9.f : 3.4f); S += (bBack ? -1. : 1.) * V * 100. * Dt; Put(S); C->Speed = float(bBack ? -V : V); C->Throttle = bBlock ? 0.f : .3f; C->Brake = !bBack && Left < 700. ? .6f : 0.f;
	if (bBlock && Held > 4.f && !bBack && S > Long * .55) bOver = true; if (Left < 4. || bOver) { V = 0.; C->Speed = 0.f; C->Throttle = 0.f; bOver = true; } return bOver;
}
double FDHRide::Clear(const UObject* On, const FVector& End, const FVector& Dir, double Most, const TArray<AActor*>& But)
{
	const UWorld* W = On->GetWorld(); FCollisionQueryParams Q(SCENE_QUERY_STAT(DHClear), false); Q.AddIgnoredActors(But); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_PhysicsBody); FHitResult H; const FVector A = End + FVector(0, 0, 125.), B = A - Dir * Most; double Far = Most; if (W->SweepSingleByObjectType(H, A, B, Dir.ToOrientationQuat(), O, FCollisionShape::MakeBox(FVector(40., 105., 62.)), Q)) Far = H.bStartPenetrating ? 0. : H.Distance;
	for (double X = 0.; X < Far; X += 250.) { FHitResult G; const FVector P = End - Dir * X; if (!W->LineTraceSingleByObjectType(G, P + FVector(0, 0, 100.), P - FVector(0, 0, 110.), FCollisionObjectQueryParams(ECC_WorldStatic))) return X; } return Far;
}

// ---- the bus ---------------------------------------------------------------------------------------------------------------
ADHBus::ADHBus() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostPhysics; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
ADHBus* ADHBus::Get(const UObject* On) { static TWeakObjectPtr<ADHBus> Last; UWorld* W = On ? On->GetWorld() : nullptr; if (!W) return nullptr; if (Last.IsValid() && Last->GetWorld() == W) return Last.Get(); for (TActorIterator<ADHBus> It(W); It; ++It) { Last = *It; return *It; } return nullptr; }
ADHCity* ADHBus::C() const { return ADHCity::Get(this); } ADHNick* ADHBus::N() const { return C() ? C()->Nick() : nullptr; } UDHState* ADHBus::S() const { return UDHState::Get(this); } ADHStory* ADHBus::Y() const { return ADHStory::Get(this); } ADHKeep* ADHBus::K() const { return ADHKeep::Get(this); } UDHGarage* ADHBus::G() const { return UDHGarage::Get(this); }
int32& ADHBus::P(const TCHAR* W) const { return S()->Prep.FindOrAdd(FString(TEXT("bus_")) + W); } float& ADHBus::T(const TCHAR* W) const { return S()->Times.FindOrAdd(FString(TEXT("bus_")) + W); }
ADHPerson* ADHBus::Danny() const { UDHGarage* Q = G(); return Q && IsValid(Q->Danny) && Q->Danny->Mood != ADHPerson::Down ? Q->Danny.Get() : nullptr; }
bool ADHBus::Own() const { const UDHState* Q = S(); const int32* V = Q ? Q->Prep.Find(TEXT("bus_own")) : nullptr; return V && *V; }
int32 ADHBus::Lv(const TCHAR* W) const { const UDHState* Q = S(); const int32* V = Q ? Q->Prep.Find(FString(TEXT("bus_")) + W) : nullptr; return V ? *V : 0; }
int32 ADHBus::Parts() const { return Lv(TEXT("parts")); }
FVector ADHBus::L(double X, double Yy, double Z) const { return IsValid(Car) ? Car->Visual->GetComponentTransform().TransformPosition(In(X, Yy, Z)) : FVector(0); }
FVector ADHBus::Door(double Out) const { return L(1.24 + Out, 0., -4.04); }
bool ADHBus::Hears() const { return Own() && Lv(TEXT("antenna")) && (bIn || (N() && IsValid(Car) && N()->Car == Car)); }
int32 ADHBus::Packed() const { int32 M = 0; for (const FDHGuest& Q : S()->Guests) M += Q.Room == Room; return M; }

const TArray<ADHBus::FThing>& ADHBus::Things()
{
	static const TArray<FThing> A = {
		{ TEXT("armor"), TEXT("Hidden armor"), TEXT("Steel behind the skirts and under the paint. From the outside it is a bus"), { 1500, 2800, 4500 }, 3, nullptr, 0 }, { TEXT("ram"), TEXT("Heavy front bumper"), TEXT("Looks like the old one. It isn't"), { 1400, 0, 0 }, 1, nullptr, 0 }, { TEXT("windows"), TEXT("Blacked-out windows"), TEXT("Nobody sees who is inside. Nobody sees much of what happens at the door"), { 600, 0, 0 }, 1, nullptr, 0 }, { TEXT("sign"), TEXT("NOT IN SERVICE"), TEXT("A sign, a route and clean plates. Nobody looks twice at a bus that isn't coming"), { 120, 0, 0 }, 1, nullptr, 0 },
		{ TEXT("ladder"), TEXT("Ladder to the roof"), TEXT("There is nothing up there. That's the point"), { 350, 0, 0 }, 1, nullptr, 0 }, { TEXT("rack"), TEXT("Motorcycle rack"), TEXT("On the back. It comes down, takes a motorcycle and goes up again"), { 1600, 0, 0 }, 1, nullptr, 0 }, { TEXT("hitch"), TEXT("Tow hitch"), TEXT("Under the rack. A car behind the bus, a motorcycle above it"), { 1100, 0, 0 }, 1, nullptr, 0 },
		{ TEXT("engine"), TEXT("Engine"), TEXT("More push, and a higher top speed"), { 1200, 2600, 4800 }, 3, nullptr, 1 }, { TEXT("tires"), TEXT("Run-flat tires"), TEXT("However bad it looks, it still rolls at full speed"), { 900, 0, 0 }, 1, nullptr, 1 }, { TEXT("brakes"), TEXT("Truck brakes"), TEXT("Eleven tons, and it stops when you ask"), { 800, 0, 0 }, 1, nullptr, 1 },
		{ TEXT("cage"), TEXT("Steel wall and a door"), TEXT("The back quarter, for up to 35 people who would rather be somewhere else"), { 1800, 0, 0 }, 1, nullptr, 2 }, { TEXT("sound"), TEXT("Soundproofing"), TEXT("Quilted, floor to ceiling. Nobody outside hears them"), { 900, 0, 0 }, 1, TEXT("cage"), 2 }, { TEXT("computer"), TEXT("Computer"), TEXT("Everything the one in the office does"), { 1500, 0, 0 }, 1, nullptr, 2 }, { TEXT("antenna"), TEXT("Antenna and police scanner"), TEXT("Patrol cars show on your map while you are in the bus"), { 1300, 0, 0 }, 1, TEXT("computer"), 2 },
		{ TEXT("bunk"), TEXT("Bunk"), TEXT("A night's sleep, wherever you are"), { 250, 0, 0 }, 1, nullptr, 2 }, { TEXT("stove"), TEXT("Stove"), TEXT("Two flames and a shelf of cans"), { 400, 0, 0 }, 1, nullptr, 2 }, { TEXT("locker"), TEXT("Weapons locker"), TEXT("Change what you carry, and find rounds in it"), { 700, 0, 0 }, 1, nullptr, 2 }, { TEXT("hatch"), TEXT("Drop hatch"), TEXT("Park over a manhole with the subway under it, and leave through the floor"), { 1600, 0, 0 }, 1, nullptr, 2 } }; return A;
}
bool ADHBus::Buy(const FString& Id)
{
	const FThing* Q = Things().FindByPredicate([&](const FThing& X) { return Id == X.Id; }); if (!Q || !Own()) return false; const int32 V = Lv(Q->Id); if (V >= Q->Most || (Q->Needs && !Lv(Q->Needs)) || !S()->Pay(Q->Cost[V])) return false; P(Q->Id) = V + 1; Shown.Reset(); S()->Keep(); C()->Sound(TEXT("clank"), N()->Where(), .8f); UE_LOG(LogTemp, Display, TEXT("BUS bought %s %d"), *Id, V + 1); return true;
}
/** Tools and somebody to hold them: in the yard, or in one of the two lots. */
bool ADHBus::Dealing() const { if (!IsValid(Car)) return false; const FVector A = Car->GetActorLocation(); return FVector::Dist2D(A, FVector(1500., -1900., 0.)) < 2700. && FMath::Abs(A.Z) < 500. || ADHDeep::Lot(A) >= 0; }
void ADHBus::Shop(int32 Page)
{
	FDHSheet Q; Q.bTalk = false; UDHState* St = S(); static const TCHAR* Nm[] = { TEXT("Outside"), TEXT("What makes it go"), TEXT("Inside") };
	if (Page < 0)
	{
		Q.Title = TEXT("The bus"); for (int32 I = 0; I < 3; I++) { int32 Has = 0, All = 0; for (const FThing& X : Things()) if (X.Page == I) { Has += Lv(X.Id); All += X.Most; } Q.Rows.Add({ Nm[I], FString::Printf(TEXT("%d of %d"), Has, All), TEXT(""), true, [this, I] { Shop(I); } }); }
		if (Car->Hp < 97.f) { const int32 Pr = FMath::CeilToInt((100.f - Car->Hp) * 6.f * (1.f - .2f * St->Has(TEXT("bench")))); Q.Rows.Add({ TEXT("Repair it"), FString::Printf(TEXT("$%s"), *UDHState::Money(Pr)), FString::Printf(TEXT("%d%% of it is still in order"), int32(Car->Hp)), St->Cash >= Pr, [this, Pr] { if (S()->Pay(Pr)) { Car->Hp = 100.f; C()->Sound(TEXT("clank"), Car->GetActorLocation(), 1.f); } Shop(); } }); }
		Q.Foot = FString::Printf(TEXT("$%s. Each thing by itself, when you want it"), *UDHState::Money(St->Cash)); Q.Cancel = [] {};
	}
	else
	{
		Q.Title = FString(TEXT("The bus. ")) + Nm[Page]; for (const FThing& X : Things()) if (X.Page == Page) { const int32 V = Lv(X.Id); const bool bFull = V >= X.Most, bNeed = X.Needs && !Lv(X.Needs); const FString Id = X.Id; const FThing* Nd = X.Needs ? Things().FindByPredicate([&](const FThing& O) { return !FCString::Strcmp(O.Id, X.Needs); }) : nullptr; Q.Rows.Add({ FString(X.Name) + (X.Most > 1 ? FString::Printf(TEXT("   %d of %d"), V, X.Most) : FString()), bFull ? FString(TEXT("Done")) : bNeed ? FString(TEXT("needs the ")) + FString(Nd->Name).ToLower() : TEXT("$") + UDHState::Money(X.Cost[V]), X.What, !bFull && !bNeed && St->Cash >= X.Cost[V], [this, Id, Page] { Buy(Id); Shop(Page); } }); }
		Q.Foot = TEXT("$") + UDHState::Money(St->Cash); Q.Cancel = [this] { Shop(); };
	}
	Y()->Ask(Q);
}

// ---- having one ------------------------------------------------------------------------------------------------------------
bool ADHBus::Keepable(const ADHCar* V) const { return V && !Own() && V->Kind == TEXT("citybus") && !V->Sitter && FVector::Dist2D(V->GetActorLocation(), FVector(1500., -1900., 0.)) < 2600.; }
void ADHBus::Keep(ADHCar* V)
{
	const FTransform X = V->GetActorTransform(); const FLinearColor Q = V->Paint; const float H = V->Hp; ADHNick* Nk = N(); if (Nk->Car == V) Nk->GetOut(true); const FVector At = X.GetLocation() - FVector(0, 0, V->HullZ()); V->Destroy(); P(TEXT("own")) = 1; T(TEXT("set")) = 0.f; T(TEXT("pi")) = T(TEXT("ro")) = 0.f; T(TEXT("r")) = Q.R; T(TEXT("g")) = Q.G; T(TEXT("b")) = Q.B; T(TEXT("x")) = At.X; T(TEXT("y")) = At.Y; T(TEXT("z")) = At.Z; T(TEXT("w")) = X.Rotator().Yaw; T(TEXT("hp")) = H; Stand(); S()->Keep();
	Y()->Say(TEXT("DANNY"), TEXT("You brought a bus. Nick. You brought a whole bus.")); Y()->Tell(TEXT("It's yours. The seats are out. Everything else you buy here in the yard, one thing at a time"), 9.f); UE_LOG(LogTemp, Display, TEXT("BUS kept"));
}
void ADHBus::Stand()
{
	if (IsValid(Car)) return; FVector At(T(TEXT("x")), T(TEXT("y")), T(TEXT("z"))); const bool St0 = T(TEXT("set")) > 0.f; if (At.Size2D() > 150000. || At.IsNearlyZero()) At = FVector(900., -2100., 5.); const FRotator R(0., T(TEXT("w")), 0.); Car = C()->Spawn(BUS, FVector2D(At) * .01, FVector2D(R.Vector()), false, FLinearColor(T(TEXT("r")), T(TEXT("g")), T(TEXT("b")))); if (!Car) return; if (At.Z < -400.) if (const ADHDeep* Dp = ADHDeep::Get(this)) At.Z = Dp->Floor(At); /* one that was kept while it fell */ const bool bKnown = Car && St0; Car->SetGround(At + FVector(0, 0, bKnown ? 0. : 4.), FRotator(T(TEXT("pi")), T(TEXT("w")), T(TEXT("ro"))).Quaternion()); if (bKnown) { Car->Roll(0.f, true, false); Car->Anchor(true); } Kept = At; Car->bMine = Car->bKeep = Car->bStolen = true; Car->bLocked = false; Car->Hp = FMath::Max(15.f, T(TEXT("hp"))); Speedy = FVector2D(Car->Push, Car->Top); AddTickPrerequisiteActor(Car); Shown.Reset(); Bits.Reset(); Walls.Reset(); Words.Reset(); bSolid = false;
}
void ADHBus::Save() { if (!IsValid(Car) || Car->bHitched || Car->bAdrift) return; const FVector A = Car->OnGround(FVector(0)); const ADHTown* Tn = ADHTown::Get(this); const FVector Last(T(TEXT("x")), T(TEXT("y")), T(TEXT("z")));
	if (A.Z < -400. && !Car->bAnchored && (Car->Hull->GetPhysicsLinearVelocity().Z < -400. || !Tn->Carries(Car->GetActorLocation(), Car))) { if (N()->Car != Car && !bIn && !Car->bAnchored) { Car->SetGround(Last + FVector(0, 0, 4.), FRotator(0., T(TEXT("w")), 0.).Quaternion()); Car->Hull->SetPhysicsLinearVelocity(FVector(0)); UE_LOG(LogTemp, Display, TEXT("BUS fell, back to where it stood: %s"), *Last.ToCompactString()); } return; } // it stays where he left it, always
	const bool bMoved = FVector::Dist(A, Kept) > 60.; T(TEXT("x")) = A.X; T(TEXT("y")) = A.Y; T(TEXT("z")) = A.Z; T(TEXT("w")) = Car->GetActorRotation().Yaw; T(TEXT("hp")) = Car->Hp; { const FRotator Rt = Car->GetActorRotation(); T(TEXT("pi")) = Rt.Pitch; T(TEXT("ro")) = Rt.Roll; T(TEXT("set")) = Car->bAnchored ? 1.f : 0.f; } if (bMoved && N()->Car != Car) { Kept = A; S()->Keep(); } }

/** Puts on it, and into it, what has been bought. */
void ADHBus::Dress(float Dt)
{
	ADHTown* Tn = ADHTown::Get(this); const double Far = FVector::Dist(N()->Where(), Car->GetActorLocation()); const bool bNear = Far < 9000.; static const TCHAR* All[] = { TEXT("shell"), TEXT("cage"), TEXT("sound"), TEXT("computer"), TEXT("antenna"), TEXT("bunk"), TEXT("stove"), TEXT("locker"), TEXT("hatch"), TEXT("parts"), TEXT("ram"), TEXT("armor"), TEXT("ladder"), TEXT("rack"), TEXT("lift"), TEXT("hitch") };
	for (const TCHAR* W : All)
	{
		const FString Id = W; const bool bHas = Id == TEXT("shell") || (Id == TEXT("lift") ? Lv(TEXT("rack")) : Id == TEXT("parts") ? Parts() : Lv(W)) > 0; TWeakObjectPtr<ADHPiece>& B = Bits.FindOrAdd(Id); if (!bHas || !bNear) { if (B.IsValid()) { B->Destroy(); B = nullptr; } continue; }
		if (!B.IsValid()) { const TSharedPtr<FDHSet> Q = Tn->Find(TEXT("bus_") + Id); if (!Q) continue; ADHPiece* A = GetWorld()->SpawnActor<ADHPiece>(); A->Set = Q; A->AttachToComponent(Car->Visual, FAttachmentTransformRules::SnapToTargetNotIncludingScale); B = A; }
		if (!B->bDone && B->Set && Tn->Fetch(*B->Set)) { B->Work(FPlatformTime::Seconds() + .003); if (B->bDone) for (UStaticMeshComponent* M : B->Meshes) if (M) { M->SetCullDistance(0.f); ADHTown::Along(M); if (Id == TEXT("antenna") || Id == TEXT("ram") || Id == TEXT("armor") || Id == TEXT("ladder") || Id == TEXT("rack") || Id == TEXT("lift") || Id == TEXT("hitch")) continue; /* what is inside is dry */ for (int32 J = 0; J < M->GetNumMaterials(); J++) if (UMaterialInterface* Mt = M->GetMaterial(J)) { UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(Mt); if (!D) D = M->CreateDynamicMaterialInstance(J, Mt); if (D) { D->SetScalarParameterValue(TEXT("Wet"), 0.f); D->SetScalarParameterValue(TEXT("Rain"), 0.f); } } } } if (B->bDone && B->Lamps.Num()) { const bool bLit = bIn || DoorK > .02f || (Far < 3500. && !Lv(TEXT("windows"))); if (B->bLit != bLit) B->SetLit(bLit); }
	}
	if (const TWeakObjectPtr<ADHPiece>* B = Bits.Find(TEXT("lift"))) if (B->IsValid()) (*B)->SetActorRelativeLocation(In(0., FMath::Lerp(.12, .98, double(FMath::SmoothStep(0.f, 1.f, Up))), 0.));
	const FString Now = FString::Printf(TEXT("%d %d %d %d %d %d"), Lv(TEXT("windows")), Lv(TEXT("sign")), Lv(TEXT("armor")), Lv(TEXT("engine")), Lv(TEXT("brakes")), Lv(TEXT("hitch"))); if (Now == Shown) return; Shown = Now; Look();
}
void ADHBus::Look()
{
	const int32 Gl = Car->Body->GetMaterialIndex(TEXT("glass")); if (Gl >= 0) { UMaterialInterface* M = Lv(TEXT("windows")) ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_black.P_black"), nullptr, LOAD_NoWarn | LOAD_Quiet) : Car->BodyMesh->GetMaterial(Gl); if (M) Car->Body->SetMaterial(Gl, M); }
	Car->Push = Speedy.X * (1. + .22 * Lv(TEXT("engine"))); Car->Toughness = .4f + .8f * Lv(TEXT("armor")) + (Lv(TEXT("ram")) ? .3f : 0.f); Car->Stopping = Lv(TEXT("brakes")) ? 1.25f : 1.f; if (Lv(TEXT("hitch")) && !Car->Gear) { Car->Gear = NewObject<UDHTow>(Car); Car->Gear->bBare = true; Car->Gear->Behind = 1.18f; Car->Gear->RegisterComponent(); }
	for (UTextRenderComponent* W : Words) if (W) W->DestroyComponent(); Words.Reset(); const bool bOut = Lv(TEXT("sign")) > 0; struct FW { const TCHAR* T; FVector At; double Yaw; float High; FColor Co; };
	const FW A[] = { { bOut ? TEXT("M7   NOT IN SERVICE") : TEXT("M23   MERCER CROSSTOWN"), FVector(0., 2.835, -5.115), 0., 15.f, FColor(255, 150, 40) }, { bOut ? TEXT("NOT IN SERVICE") : TEXT("M23 CROSSTOWN"), FVector(1.262, 2.70, -2.74), 90., 9.f, FColor(255, 150, 40) }, { TEXT("CITY TRANSIT"), FVector(1.262, 1.20, -.9), 90., 22.f, FColor(40, 60, 120) }, { TEXT("CITY TRANSIT"), FVector(-1.262, 1.20, -.6), -90., 22.f, FColor(40, 60, 120) }, { TEXT("4471"), FVector(.80, 1.26, -5.165), 0., 11.f, FColor(50, 55, 80) } };
	for (const FW& Q : A) { UTextRenderComponent* W = NewObject<UTextRenderComponent>(Car); W->SetupAttachment(Car->Hull); W->RegisterComponent(); W->SetText(FText::FromString(Q.T)); W->SetHorizontalAlignment(EHTA_Center); W->SetVerticalAlignment(EVRTA_TextCenter); W->SetWorldSize(Q.High); W->SetTextRenderColor(Q.Co); W->SetRelativeLocationAndRotation(Car->Spot(Q.At), FRotator(0., Q.Yaw, 0.)); W->SetCastShadow(false); W->SetCullDistance(6000.f); Words.Add(W); }
	if (bSolid) { Solid(false); Solid(true); }
}

// ---- in the back ------------------------------------------------------------------------------------------------------------
/** It stands, and stays standing exactly there until somebody drives it. */
void ADHBus::Park(bool bOn)
{
	if (!IsValid(Car) || bOn == Car->bAnchored) return; Car->Anchor(bOn); Rest = 0.f; if (bOn) { Save(); S()->Keep(); UE_LOG(LogTemp, Display, TEXT("BUS parked at %s"), *Car->OnGround(FVector(0)).ToCompactString()); } else { Solid(false); UE_LOG(LogTemp, Display, TEXT("BUS off")); }
}
/** Floor, walls, steps and furniture that hold somebody up, there while it is parked and Nick is about: he can walk in and out. */
void ADHBus::Solid(bool bOn)
{
	if (bOn == bSolid) return; bSolid = bOn; for (UBoxComponent* B : Walls) if (B) B->DestroyComponent(); Walls.Reset(); Shut = nullptr; for (UBoxComponent* B : { Car->Hull.Get(), Car->Cabin.Get() }) { B->SetCollisionResponseToChannel(ECC_Pawn, bOn ? ECR_Ignore : ECR_Block); B->SetCollisionResponseToChannel(ECC_Camera, bOn ? ECR_Ignore : ECR_Block); } if (!bOn) return;
	TArray<TPair<FVector, FVector>> A = { { FVector(1.10, .49, 1.10), FVector(.16, 2.31, .90) } /* the door itself comes first */, { FVector(-1.25, .10, -4.45), FVector(2.5, .385, 9.55) }, { FVector(-1.25, 2.80, -5.1), FVector(2.5, .16, 10.2) }, { FVector(-1.26, .3, -4.45), FVector(.14, 2.6, 9.55) }, { FVector(1.12, .3, -4.45), FVector(.14, 2.6, 5.55) }, { FVector(1.12, .3, 2.0), FVector(.14, 2.6, 3.1) }, { FVector(-1.25, .3, -5.1), FVector(2.5, 2.6, .75) }, /* the two front seats, with room between them */ { FVector(-1.25, .3, -4.4), FVector(.97, 1.2, .94) }, { FVector(.50, .3, -4.4), FVector(.70, 1.2, .94) }, { FVector(-1.25, .3, 4.85), FVector(2.5, 2.6, .25) }, { FVector(1.20, .10, 1.13), FVector(.28, .235, .84) }, { FVector(1.46, .02, 1.13), FVector(.30, .155, .84) }, { FVector(.64, FLOOR, -1.73), FVector(.5, .47, 1.38) } };
	if (Lv(TEXT("cage"))) A.Add({ FVector(-1.2, .3, 2.32), FVector(2.4, 2.6, .16) }); A.Add({ FVector(-1.13, FLOOR, -.26), FVector(.58, .66, .62) }); if (Lv(TEXT("computer"))) A.Add({ FVector(-1.13, FLOOR, -3.1), FVector(.66, .77, 1.62) }); if (Lv(TEXT("stove"))) A.Add({ FVector(-1.13, FLOOR, -1.31), FVector(.58, .78, .98) }); if (Lv(TEXT("bunk"))) A.Add({ FVector(-1.13, FLOOR, .44), FVector(.74, .60, 1.88) }); if (Lv(TEXT("locker"))) A.Add({ FVector(.64, FLOOR, -3.14), FVector(.5, 2.2, .97) }); if (Parts()) A.Add({ FVector(.60, FLOOR, -.40), FVector(.54, .8, 1.46) });
	for (const auto& Q : A) { UBoxComponent* B = NewObject<UBoxComponent>(Car); B->SetupAttachment(Car->Visual); B->SetBoxExtent(FVector(Q.Value.X, Q.Value.Z, Q.Value.Y) * 50.); B->SetCollisionProfileName(TEXT("BlockAll")); B->SetCollisionObjectType(ECC_WorldStatic); B->SetRelativeLocation(In(Q.Key.X + Q.Value.X * .5, Q.Key.Y + Q.Value.Y * .5, Q.Key.Z + Q.Value.Z * .5)); B->RegisterComponent(); if (!Walls.Num()) Shut = B; Walls.Add(B); }
	if (Shut && DoorK > .5f) Shut->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
/** He is out of it, whichever way he went. */
void ADHBus::Outside()
{
	bIn = false; if (IsValid(Car)) Car->bStill = false; if (ADHKeep* Kp = K()) for (FDHGuest& Q : S()->Guests) if (Q.Room == Room) { if (TObjectPtr<ADHPerson>* X = Kp->There.Find(Q.Id)) if (IsValid(*X)) (*X)->Destroy(); Kp->There.Remove(Q.Id); } Made = 0;
}
/** The door in the side: it slides open when he comes to it and shut behind him, and the steps are down for as long as the bus is parked. */
void ADHBus::Doorway(float Dt)
{
	if (!Leaf || Leaf->GetOwner() != Car)
	{
		auto Mk = [this](const TCHAR* Path, USceneComponent* On) { UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Car); M->SetupAttachment(On); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path)); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->RegisterComponent(); if (!M->GetStaticMesh()) UE_LOG(LogTemp, Error, TEXT("BUS no %s"), Path); return M; };
		Leaf = Mk(TEXT("/Game/Cars/basebus_door.basebus_door"), Car->Visual); StepMesh = Mk(TEXT("/Game/Cars/basebus_steps.basebus_steps"), Car->Visual); LeafIn = Mk(TEXT("/Game/City/C_D8014.C_D8014"), Leaf); LeafArmor = Mk(TEXT("/Game/City/C_D8001.C_D8001"), Leaf); ADHTown::Along(LeafIn); ADHTown::Along(LeafArmor); DoorK = 0.f; StepK = Car->bAnchored ? 1.f : 0.f; Rest = 0.f;
		/* the safe, against the left wall between the stove and the bunk; and a blanket for the dog */ auto Box = [this](const TCHAR* Shape, const TCHAR* Mat, const FVector& At, const FVector& Size, const FRotator& Rt = FRotator(0.)) { UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Car); M->SetupAttachment(Car->Visual); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape))); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Cars/Mat/%s.%s"), Mat, Mat))); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetRelativeLocationAndRotation(In(At.X, At.Y, At.Z), Rt); M->SetRelativeScale3D(FVector(Size.X, Size.Z, Size.Y)); M->RegisterComponent(); M->SetCullDistance(3000.f); return M; };
		Box(TEXT("Cube"), TEXT("P_steel"), FVector(-.85, .815, .05), FVector(.54, .66, .58)); Box(TEXT("Cube"), TEXT("P_rig"), FVector(-.57, .815, .05), FVector(.03, .56, .48)); Box(TEXT("Cylinder"), TEXT("P_chrome"), FVector(-.54, .87, .10), FVector(.12, .05, .12), FRotator(90., 0., 0.)); Box(TEXT("Cube"), TEXT("P_chrome"), FVector(-.54, .80, -.08), FVector(.03, .18, .03)); for (double Y0 : { .64, .99 }) Box(TEXT("Cylinder"), TEXT("P_chrome"), FVector(-.56, Y0, .29), FVector(.03, .09, .03));
		Blanket = Box(TEXT("Cube"), TEXT("P_carpet"), FVector(.05, .51, 1.72), FVector(.62, .035, .92)); Screens();
	}
	/* whatever the body wears, the door wears */ const TArray<FName> Nm = Leaf->GetMaterialSlotNames(); for (int32 I = 0; I < Nm.Num(); I++) { const int32 J = Car->Body->GetMaterialIndex(Nm[I]); if (J >= 0 && Leaf->GetMaterial(I) != Car->Body->GetMaterial(J)) Leaf->SetMaterial(I, Car->Body->GetMaterial(J)); }
	Watching(Dt); LeafArmor->SetVisibility(Lv(TEXT("armor")) > 0); Blanket->SetVisibility(S()->Prep.FindRef(TEXT("dog_bus")) > 0); ADHNick* Nk = N(); const FVector Me = Nk->Where(); const FTransform V = Car->Visual->GetComponentTransform(); const FVector Q = V.InverseTransformPosition(Me) * .01; const double Far = FVector::Dist(Me, Car->GetActorLocation());
	/* standing still with nobody at the wheel for a moment, it is parked */ const bool bUsed = Nk->Car == Car || Car->bHitched || Car->Sitter || Car->bDriven; if (bUsed) { if (Car->bAnchored) Park(false); Rest = 0.f; } else if (!Car->bAnchored) { const FVector At = Car->GetActorLocation(); const bool bSea = At.Y > 54000. && At.Z < -20.; Rest = !Car->bAdrift && !bSea && Car->Hull->GetPhysicsLinearVelocity().Size() < 12. && Car->GetActorUpVector().Z > .85 && ADHTown::Get(this)->Carries(At, Car) ? Rest + Dt : 0.f; if (Rest > .7f) Park(true); }
	const bool bDown = Car->bAnchored; Solid(bDown && (bIn || Far < 2500.));
	const bool bWant = bDown && !Nk->Car && FVector2D(Q.X - 1.35, Q.Y - DoorZ).Size() < 1.9 && Q.Z > -.6 && Q.Z < 2.8; const float D0 = DoorK; StepK = FMath::FInterpConstantTo(StepK, bDown ? 1.f : 0.f, Dt, 1.6f); DoorK = FMath::FInterpConstantTo(DoorK, bWant ? 1.f : 0.f, Dt, 1.7f); if (D0 <= 0.f && DoorK > 0.f) C()->Sound(TEXT("door_open"), L(1.3, 1.2, DoorZ), .6f, .7f); if (D0 > 0.f && DoorK <= 0.f) C()->Sound(TEXT("door_close"), L(1.3, 1.2, DoorZ), .7f, .7f);
	const double Ou = FMath::SmoothStep(0.f, .25f, DoorK), Al = FMath::SmoothStep(.18f, 1.f, DoorK), Dn = FMath::SmoothStep(0.f, 1.f, StepK); Leaf->SetRelativeLocation(In(.17 * Ou, 0., -.94 * Al)); StepMesh->SetRelativeLocation(In(-.66 * (1. - Dn), .10 * (1. - Dn), 0.)); StepMesh->SetVisibility(StepK > .01f);
	if (Shut) { const bool bBlock = DoorK < .55f && !(bWant && FMath::Abs(Q.X - 1.18) < .5); if (bBlock != (Shut->GetCollisionEnabled() != ECollisionEnabled::NoCollision)) Shut->SetCollisionEnabled(bBlock ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); }
	if (!bIn && bSolid && !Nk->Car && FMath::Abs(Q.X) < 1.02 && Q.Y > -4.3 && Q.Y < 4.9 && Q.Z > .9 && Q.Z < 2.7) { bIn = true; Car->bStill = true; UE_LOG(LogTemp, Display, TEXT("BUS walked in")); }
	else if (bIn && (Q.X > 1.32 || FMath::Abs(Q.X) > 1.6 || Q.Y < -4.7 || Q.Y > 5.3 || Q.Z < -.4 || Q.Z > 3.2)) { UE_LOG(LogTemp, Display, TEXT("BUS he is out of it at %.1f %.1f %.1f"), Q.X, Q.Y, Q.Z); Outside(); }
}
/** In a row at the top of the right-hand wall, over the seats, turned down to whoever stands there. */
void ADHBus::Screens()
{
	Cams.Reset(); Shown4.Reset(); static const TCHAR* Nm[] = { TEXT("FRONT"), TEXT("REAR"), TEXT("LEFT"), TEXT("RIGHT") }; static const FVector At[] = { FVector(0., 2.45, -5.45), FVector(0., 2.55, 5.45), FVector(-1.50, 2.55, -.3), FVector(1.50, 2.55, -.3) }; static const double Yw[] = { -90., 90., 180., 0. };
	const double Tl = .38; const FVector Nr(-FMath::Cos(Tl), 0., -FMath::Sin(Tl)), Rt(0., 1., 0.), Dn = FVector::CrossProduct(Nr, Rt); const FQuat Q = FMatrix(Rt, Dn, Nr, FVector(0)).ToQuat(); UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); UStaticMesh* Flat = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")); UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Screen.M_Screen")); UMaterialInterface* Case = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_trim.P_trim")); if (!Glass) UE_LOG(LogTemp, Error, TEXT("BUS no M_Screen"));
	for (int32 I = 0; I < 4; I++)
	{
		const FVector C = In(1.00, 2.55, -1.98 + I * .60); auto Mk = [&](UStaticMesh* Sm, const FVector& Where, const FVector& Big) { UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Car); M->SetupAttachment(Car->Visual); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Sm); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->SetRelativeLocationAndRotation(Where, Q); M->SetRelativeScale3D(Big); M->RegisterComponent(); M->SetCullDistance(2500.f); return M; };
		Mk(Cube, C - Nr * 4.5, FVector(.56, .37, .08))->SetMaterial(0, Case); UStaticMeshComponent* Face = Mk(Flat, C + Nr * .1, FVector(.51, .32, 1.));
		UTextureRenderTarget2D* R = NewObject<UTextureRenderTarget2D>(this); R->RenderTargetFormat = RTF_RGBA16f; R->ClearColor = FLinearColor::Black; R->InitAutoFormat(320, 200); R->UpdateResourceImmediate(true); Shown4.Add(R); if (Glass) { UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Glass, this); M->SetTextureParameterValue(TEXT("t"), R); M->SetScalarParameterValue(TEXT("gain"), 2.2f); Face->SetMaterial(0, M); }
		UTextRenderComponent* W = NewObject<UTextRenderComponent>(Car); W->SetupAttachment(Car->Visual); W->RegisterComponent(); W->SetText(FText::FromString(Nm[I])); W->SetHorizontalAlignment(EHTA_Center); W->SetVerticalAlignment(EVRTA_TextCenter); W->SetWorldSize(3.f); W->SetTextRenderColor(FColor(190, 200, 170)); W->SetCastShadow(false); W->SetCullDistance(900.f); W->SetRelativeLocationAndRotation(C + Dn * 13.5 + Nr * .4, FRotationMatrix::MakeFromXZ(Nr, -Dn).ToQuat());
		USceneCaptureComponent2D* K = NewObject<USceneCaptureComponent2D>(Car); K->SetupAttachment(Car->Visual); K->TextureTarget = R; K->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR; K->bCaptureEveryFrame = K->bCaptureOnMovement = false; K->FOVAngle = 104.f; K->MaxViewDistanceOverride = 9000.f; K->SetRelativeLocationAndRotation(In(At[I].X, At[I].Y, At[I].Z), FRotator(-17., Yw[I], 0.));
		FEngineShowFlags& F = K->ShowFlags; F.SetLumenGlobalIllumination(false); F.SetLumenReflections(false); F.SetScreenSpaceReflections(false); F.SetVolumetricFog(false); F.SetAmbientOcclusion(false); F.SetMotionBlur(false); F.SetBloom(false); F.SetDynamicShadows(false); F.SetAntiAliasing(false); F.SetTemporalAA(false); F.SetLensFlares(false); F.SetGrain(false); K->RegisterComponent(); Cams.Add(K);
	}
}
/** One of the four at a time, and only while somebody can see the screens. */
void ADHBus::Watching(float Dt)
{
	if (!bIn || !Cams.Num() || !FApp::CanEverRender()) return; CamT -= Dt; if (CamT > 0.f) return; static const float Often[] = { .20f, .12f, .08f }; CamT = Often[FMath::Clamp(S()->Quality, 0, 2)]; CamI = (CamI + 1) % Cams.Num(); if (IsValid(Cams[CamI])) Cams[CamI]->CaptureScene();
}
void ADHBus::Enter()
{
	ADHNick* Nk = N(); if (!IsValid(Car) || bIn || FMath::Abs(Car->Speed) > 3.f || Car->bHitched) return; if (Nk->Car == Car) Nk->GetOut(true); Car->Throttle = Car->Steer = 0.f; Car->bDriven = false; bIn = true; Park(true); Solid(true); Car->bStill = true; const float Yw = Car->GetActorRotation().Yaw; Nk->Put(L(.11, FLOOR, -3.72) + FVector(0, 0, 93.), Yw + 180.f); C()->Sound(TEXT("door_close"), Door(0.), .6f, .8f); UE_LOG(LogTemp, Display, TEXT("BUS inside"));
}
bool ADHBus::Rise() { if (!Own() || !IsValid(Car) || N()->Car != Car || Grabbing || Car->bHitched || FMath::Abs(Car->Speed) > 3.f || Car->GetActorUpVector().Z < .85) return false; Enter(); return bIn; }
void ADHBus::Leave(bool bWheel)
{
	if (!bIn) return; ADHNick* Nk = N(); const FVector Out = Door(.75); Outside(); if (bWheel) Park(false);
	if (bWheel) { Nk->Put(Out + FVector(0, 0, 95.), Car->GetActorRotation().Yaw); Nk->GetIn(Car); } else { FVector A = Out; FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, A + FVector(0, 0, 150.), A - FVector(0, 0, 200.), FCollisionObjectQueryParams(ECC_WorldStatic))) A = H.ImpactPoint; Nk->Put(A + FVector(0, 0, 95.), Car->GetActorRotation().Yaw + 90.f); C()->Sound(TEXT("door_open"), Out, .6f, .8f); }
}
/** Whoever Nick or Danny brings goes behind the steel wall. */
bool ADHBus::Take(ADHPerson* X)
{
	ADHKeep* Kp = K(); if (!Kp || !IsValid(X) || X->bDeadNow || !Lv(TEXT("cage")) || Packed() >= Most) return false; ADHNick* Nk = N(); if (Nk->Body == X) Nk->Body = nullptr; int32 Id = 0; for (const FName& Q : X->Tags) { const FString W = Q.ToString(); if (W.StartsWith(TEXT("guest"))) Id = FCString::Atoi(*W.Mid(5)); } FDHGuest* E = Id ? Kp->Guest(Id) : nullptr; const bool bNew = !E; if (bNew) { const FDHGuest F = Kp->File(X); E = &S()->Guests.Add_GetRef(F); } E->Room = Room; const FDHGuest Copy = *E;
	Kp->There.Remove(Copy.Id); Kp->Lives.Remove(Copy.Id); C()->People.Remove(X); C()->Sound(TEXT("bodyfall_1"), L(0., 1., 3.), .5f); X->Destroy(); if (bNew) Kp->Say(Copy, ADHKeep::Line(Copy, TEXT("arrive"))); S()->Keep(); UE_LOG(LogTemp, Display, TEXT("BUS took %s, %s, %d in the back"), *Copy.Name, *Copy.Kind, Packed()); return true;
}
/** Whoever lies in this car, alive. */
TArray<ADHPerson*> ADHBus::Lying(const ADHCar* V) const { TArray<ADHPerson*> R; const ADHPerson* D = Danny(); for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Mood == ADHPerson::Stowed && It->LiesIn == V && !It->bDeadNow && *It != D && !It->bPuppet) R.Add(*It); return R; }
int32 ADHBus::Across(ADHCar* V)
{
	int32 Num = 0; for (ADHPerson* P2 : Lying(V)) { const bool bBack = V->Laden == P2; if (!Take(P2)) break; if (bBack) V->Laden = nullptr; Num++; } if (Num) { C()->Sound(TEXT("door_close"), Door(0.), .8f, .8f); C()->Tell(FString::Printf(TEXT("%d moved. %d of %d in the bus"), Num, Packed(), Most)); } return Num;
}
/** They are only there to be seen while Nick is in the bus with them. */
void ADHBus::Crowd(float Dt)
{
	ADHKeep* Kp = K(); if (!bIn || !Kp || !Lv(TEXT("cage"))) return; int32 I = 0, New = 0; for (const FDHGuest& Q : S()->Guests)
	{
		if (Q.Room != Room) continue; const int32 No = I++; if (No >= Most) break; TObjectPtr<ADHPerson>* Was = Kp->There.Find(Q.Id); if (Was && IsValid(*Was)) continue; if (New++ >= 2) continue; const bool bSit = No < 10; const double Sd = No % 2 ? 1. : -1.; double X, Z, Tn; if (bSit) { X = Sd * .90; Z = 2.86 + (No / 2) * .43; Tn = Sd > 0. ? 180. : 0.; } else { const int32 M = No - 10; X = (M % 3 - 1) * .37 + (M / 3 % 2 ? .06 : -.06); Z = 2.90 + (M / 3) * .215; Tn = 90. * ((M * 7) % 4) + (M * 37) % 30; }
		ADHPerson* B = ADHPerson::Make(this, L(X, FLOOR, Z), 0.f, FMath::Max(0, Q.Look), Q.Look < 0); B->bCop = false; B->bKeep = true; B->Mood = ADHPerson::Wait; B->bSitting = bSit; B->bTied = true; B->Tags.Add(*FString::Printf(TEXT("guest%d"), Q.Id)); B->SetActorEnableCollision(false); B->GetCharacterMovement()->DisableMovement(); B->SetActorLocationAndRotation(L(X, bSit ? 1.015 : FLOOR, Z) + FVector(0, 0, bSit ? 91. - 48. : 91.), FRotator(0., Car->Visual->GetComponentRotation().Yaw + Tn, 0.), false, nullptr, ETeleportType::TeleportPhysics); if (!bSit && No % 4 == 1 && No > 15) B->Body().Special = TEXT("Around"); Kp->There.Add(Q.Id, B);
	}
	NextWord -= Dt; if (I && NextWord <= 0.f && !Y()->Sheet.Rows.Num()) { NextWord = FMath::FRandRange(11.f, 22.f); if (!Lv(TEXT("sound"))) { TArray<FDHGuest*> A; for (FDHGuest& Q : S()->Guests) if (Q.Room == Room) A.Add(&Q); const FDHGuest& Q = *A[FMath::RandRange(0, A.Num() - 1)]; Kp->Say(Q, ADHKeep::Line(Q, Q.Fed < .3f ? TEXT("hungry") : FMath::RandBool() ? TEXT("knock") : TEXT("wall"))); C()->Sound(TEXT("block_1"), L(0., 1.4, 2.4), .4f, .7f); } }
}
/** Thirty people can be heard through a sheet of steel, and seen through a window. */
void ADHBus::Noise(float Dt)
{
	const int32 Many = Packed(); if (!Many || C()->Wanted > 0) return; NoiseT -= Dt; if (NoiseT > 0.f) return; NoiseT = FMath::FRandRange(45.f, 90.f); const FVector A = Car->GetActorLocation(); if (Dealing()) return; if (const ADHDeep* Dp = ADHDeep::Get(this)) if (Dp->Under(A)) return; const bool bLoud = !Lv(TEXT("sound")), bSeen = !Lv(TEXT("windows")); if (!bLoud && !bSeen) return; if (FMath::FRand() > FMath::Min(.6f, .12f + Many * .025f) * (bLoud && bSeen ? 1.f : .6f)) return;
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bCop && It->Mood != ADHPerson::Down && FVector::Dist(It->GetActorLocation(), A) < 2600. && FVector::Dist(N()->Where(), A) < 6000.) { C()->Crime(.6f, It->GetActorLocation(), TEXT("They heard somebody in the bus")); C()->Tell(bLoud ? TEXT("A policeman heard them knocking") : TEXT("A policeman looked in through the window"), 5.f); return; }
	S()->Trouble = FMath::Min(1.f, S()->Trouble + .03f); Y()->Tell(bLoud ? TEXT("Somebody stopped by the bus and listened. Soundproofing would help") : TEXT("Somebody looked in through the bus window. Dark glass would help"));
}

// ---- the pages in there -------------------------------------------------------------------------------------------------------
void ADHBus::Desk()
{
	FDHSheet Q; Q.Title = TEXT("The computer"); UDHState* St = S(); UDHGarage* Gr = G(); ADHKeep* Kp = K(); Q.Rows.Add({ TEXT("Find a car"), C()->Found.Num() ? FString::Printf(TEXT("%d marked"), C()->Found.Num()) : FString(), TEXT("Pick a type, and it marks where they are parked on your map"), true, [this] { C()->Finder([this] { Desk(); }); } }); auto Pg = [Gr](const TCHAR* W) { return [Gr, W] { Gr->Page = W; }; }; Q.Rows.Add({ TEXT("Find work"), TEXT(""), TEXT("Whoever needs something done tonight"), true, Pg(TEXT("jobs")) });
	int32 Sum = 0; for (const FDHGuest& X : St->Guests) if (!X.bPaid) Sum += Kp->Price(X); Q.Rows.Add({ TEXT("Everybody who is staying with you"), St->Guests.Num() ? FString::Printf(TEXT("%d,  $%s"), St->Guests.Num(), *UDHState::Money(Sum)) : FString(TEXT("nobody")), TEXT("In the rooms over the garage, and in the back"), true, [Kp] { Kp->Rooms(); } }); Q.Rows.Add({ TEXT("Hand somebody back"), TEXT(""), TEXT("They come to the bus. It's safe"), St->Guests.Num() > 0, [Kp] { Kp->Phone(); } }); Q.Rows.Add({ TEXT("What people have said"), FString::Printf(TEXT("%d"), St->Tips.Num()), TEXT(""), St->Tips.Num() > 0, [Kp] { Kp->Tips(); } });
	Q.Rows.Add({ TEXT("The bus"), Dealing() ? TEXT("") : TEXT("in the yard, or in a lot"), TEXT("What it has, and what it could have"), Dealing(), [this] { Shop(); } }); if (St->bOwn) Q.Rows.Add({ TEXT("Upgrades and your cars"), TEXT(""), TEXT("The place on Mercer"), true, Pg(TEXT("garage")) }); Q.Rows.Add({ TEXT("The truck"), TEXT(""), TEXT("What the tow truck has"), true, Pg(TEXT("truck")) }); if (ADHBank::Known(this)) Q.Rows.Add({ TEXT("The bank"), TEXT(""), TEXT("Everything on the planning wall, typed up"), true, [this] { if (ADHBank* B = ADHBank::Get(this)) B->Wall(); } });
	if (C()->Wanted > 0) Q.Rows.Add({ TEXT("Have them look elsewhere"), TEXT("$400"), TEXT("A better call, across town"), St->Cash >= 400, [this] { if (S()->Pay(400)) { C()->Heat = 0.f; C()->Wanted = 0; C()->Tell(TEXT("They got a better call")); } } }); Q.Foot = FString::Printf(TEXT("$%s. %s"), *UDHState::Money(St->Cash), Lv(TEXT("antenna")) ? TEXT("The scanner is on: patrol cars show on your map") : TEXT("No antenna, no police scanner")); Q.Cancel = [] {}; Y()->Ask(Q);
}
void ADHBus::Cage()
{
	FDHSheet Q; ADHKeep* Kp = K(); UDHState* St = S(); Q.Title = TEXT("In the back"); int32 Sum = 0, Hungry = 0; TArray<const FDHGuest*> A; for (const FDHGuest& X : St->Guests) if (X.Room == Room) { A.Add(&X); if (!X.bPaid) Sum += Kp->Price(X, true); Hungry += X.Fed < .6f; } A.Sort([Kp](const FDHGuest& X, const FDHGuest& Z) { return Kp->Price(X) > Kp->Price(Z); });
	if (Hungry) Q.Rows.Add({ TEXT("Pass food through"), FString::Printf(TEXT("%d hungry, %d plates"), Hungry, St->Food), TEXT("As far as it goes"), St->Food > 0, [this] { UDHState* X = S(); for (FDHGuest& E : X->Guests) if (E.Room == Room && E.Fed < .6f && X->Food > 0) { X->Food--; E.Fed = 1.f; E.Mood = FMath::Min(1.f, E.Mood + .12f); } X->Keep(); Cage(); } });
	if (UDHDanny* Dn = UDHDanny::Get(this)) if (Sum > 0 && Dn->ByBus() && Kp->Idle()) Q.Rows.Add({ TEXT("Danny walks everybody out to whoever picks them up"), TEXT("$") + UDHState::Money(Sum), TEXT("One after the other. It's safe. Keep the bus where it is"), true, [Dn] { Dn->GiveBus(); } });
	for (const FDHGuest* X : A) { const int32 Id = X->Id; Q.Rows.Add({ X->Name, X->bPaid ? FString(TEXT("nobody pays any more")) : TEXT("$") + UDHState::Money(Kp->Price(*X, true)), ADHKeep::MoodOf(*X), true, [Kp, Id] { Kp->Page(Id); } }); } if (!A.Num()) Q.Rows.Add({ TEXT("It's empty"), TEXT(""), TEXT("Carry somebody to the door, or have Danny pull them in"), true, [] {} }); Q.Foot = FString::Printf(TEXT("%d of %d. Worth $%s to somebody"), A.Num(), Most, *UDHState::Money(Sum)); Q.Cancel = [] {}; Y()->Ask(Q);
}
void ADHBus::Locker()
{
	FDHArms::Rack(this);
}

// ---- Danny's errands ------------------------------------------------------------------------------------------------------------
const TCHAR* ADHBus::Job(int32 I) { static const TCHAR* W[] = { TEXT(""), TEXT("selling the parts"), TEXT("buying food"), TEXT("having a look around") }; return W[FMath::Clamp(I, 0, 3)]; }
bool ADHBus::Away() const { return Lv(TEXT("errand")) > 0; }
void ADHBus::Errands()
{
	FDHSheet Q; UDHState* St = S(); Q.Title = TEXT("Danny"); Q.Rows.Add({ TEXT("Sell the parts"), Parts() ? TEXT("$") + UDHState::Money(Parts()) : FString(TEXT("no parts")), TEXT("What came off the cars, to a man who doesn't ask. About three minutes"), Parts() > 0, [this] { Send(1); } }); Q.Rows.Add({ TEXT("Buy food"), TEXT("$60"), FString::Printf(TEXT("Twelve plates for whoever is staying. You have %d. About two minutes"), St->Food), St->Cash >= 60, [this] { if (S()->Pay(60)) Send(2); } }); Q.Rows.Add({ TEXT("Have a look around"), TEXT(""), TEXT("He listens where people talk, and comes back with something. About four minutes"), St->Tips.Num() < 6, [this] { Send(3); } }); Q.Foot = TEXT("He takes a motorcycle. Until he is back you do without him"); Q.Cancel = [] {}; Y()->Ask(Q);
}
/** A line for a motorcycle that leads away from here, for as long as there is room. */
static bool Road(const UObject* On, const FVector& At, float Yaw, TArray<FVector>& Out, const TArray<AActor*>& But) { double Best = 0.; FVector Dir(0); for (int32 I = 0; I < 12; I++) { const FVector D = FRotator(0., Yaw + I * 30., 0.).Vector(); const double Q = FDHRide::Clear(On, At, -D, 6000., But); if (Q > Best + 300.) { Best = Q; Dir = D; } } if (Best < 1100.) return false; Out = { At, At + Dir * (Best * .5), At + Dir * (Best - 220.) }; return true; }
void ADHBus::Send(int32 What)
{
	ADHPerson* D = Danny(); if (!D || Away()) return; if (D->Mood == ADHPerson::Ride) { D->StepOut(1.); } static const float Long[] = { 0.f, 180.f, 130.f, 240.f }; P(TEXT("errand")) = What; T(TEXT("errand")) = Long[What]; P(TEXT("load")) = What == 1 ? Parts() : 0; if (What == 1) { P(TEXT("parts")) = 0; Shown.Reset(); if (bIn) { Solid(false); Solid(true); } }
	static const TCHAR* W[] = { TEXT(""), TEXT("I know a guy. He pays in fives."), TEXT("Beans again? Fine. Beans again."), TEXT("I'll go stand somewhere and look stupid. I'm good at it.") }; Y()->Say(TEXT("DANNY"), W[What]); TArray<FVector> Way; FVector From = D->GetActorLocation() - FVector(0, 0, 91.); if (bIn && IsValid(Car)) From = Door(1.4); TArray<AActor*> But = { D, N() }; Trip = FDHRide(); TripIs = 0;
	if (FVector::Dist(From, N()->Where()) < 6000. && Road(this, From, D->GetActorRotation().Yaw, Way, But)) { ADHCar* B = C()->Spawn(TEXT("courier"), FVector2D(From) * .01, FVector2D((Way[1] - Way[0]).GetSafeNormal()), false, FLinearColor(.02f, .02f, .025f)); if (B) { B->bKeep = B->bStolen = true; D->Sit(B); B->bDriven = true; Trip.Set(B, Way); Trip.S = 160.; TripIs = 1; } }
	if (!TripIs) { D->Destroy(); G()->Danny = nullptr; } S()->Keep(); UE_LOG(LogTemp, Display, TEXT("BUS Danny is %s, %s"), Job(What), TripIs ? TEXT("on a motorcycle") : TEXT("on foot"));
}
void ADHBus::Back()
{
	const int32 What = Lv(TEXT("errand")); if (!What) return; const int32 Lod = Lv(TEXT("load")); P(TEXT("errand")) = 0; P(TEXT("load")) = 0; UDHState* St = S(); static const TCHAR* W[] = { TEXT(""), TEXT("He counted it twice. So did I."), TEXT("Twelve plates. Don't ask what kind of meat."), TEXT("I heard something. Might even be true.") }; FString Say = W[What], Tell;
	if (What == 1) { St->Earn(Lod); Tell = FString::Printf(TEXT("Danny sold the parts for $%s"), *UDHState::Money(Lod)); } else if (What == 2) { St->Food = FMath::Min(60, St->Food + 12); Tell = FString::Printf(TEXT("Danny brought food. %d plates"), St->Food); } else { const FString H = K() ? K()->Heard() : FString(); Tell = H.IsEmpty() ? FString(TEXT("Danny heard nothing new")) : H; if (H.IsEmpty()) Say = TEXT("Nothing. Two hours, and a man told me about his knee."); }
	const bool bWith = IsValid(Car) && FVector::Dist(Car->GetActorLocation(), N()->Where()) < 6000.; const FVector At = bWith ? Door(1.6) : FVector(2600., -230., 20.); ADHPerson* D = ADHPerson::Make(this, At + FVector(0, 0, 8.), 180.f, ADHPerson::LookOf(TEXT("denim"))); D->Who = TEXT("danny"); D->Hp = 160.f; D->Might = 1.4f; if (bWith) D->Tags.Add(TEXT("come")); G()->Danny = D; Y()->Say(TEXT("DANNY"), Say); Y()->Tell(Tell, 7.f); C()->Sound(TEXT("under_chime"), N()->Where(), .6f); S()->Keep(); UE_LOG(LogTemp, Display, TEXT("BUS Danny is back: %s"), *Tell);
	TArray<FVector> Way; TArray<AActor*> But = { D, N() }; if (bWith && Road(this, At, Car->GetActorRotation().Yaw, Way, But)) { Algo::Reverse(Way); if (ADHCar* B = C()->Spawn(TEXT("courier"), FVector2D(Way[0]) * .01, FVector2D((Way[1] - Way[0]).GetSafeNormal()), false, FLinearColor(.02f, .02f, .025f))) { B->bKeep = B->bStolen = true; D->Sit(B); Trip = FDHRide(); Trip.Set(B, Way); TripIs = 2; } }
}
void ADHBus::Errand(float Dt)
{
	if (TripIs) { ADHCar* B = Trip.Car.Get(); ADHPerson* D = B ? B->Sitter.Get() : nullptr; if (!B || !D) { if (B) B->Destroy(); TripIs = 0; return; } if (Trip.Go(Dt, TripIs == 1 ? 9. : 7.)) { if (TripIs == 1) { G()->Danny = nullptr; D->StepOut(1.); D->Destroy(); } else { D->StepOut(1.); D->bKeep = true; D->Mood = ADHPerson::Wait; } B->Destroy(); TripIs = 0; } return; }
	if (!Away()) return; T(TEXT("errand")) -= Dt; if (T(TEXT("errand")) <= 0.f) Back();
}

// ---- through the side door ---------------------------------------------------------------------------------------------------------
ADHPerson* ADHBus::Prey() const
{
	const ADHPerson* D = Danny(); if (!IsValid(Car) || Grabbing || !Lv(TEXT("cage")) || Packed() >= Most || !D || D->Car != Car || FMath::Abs(Car->Speed) > 3.2f) return nullptr; const FVector A = Door(1.2); ADHPerson* B = nullptr; double Gap = 330.; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { if (It->bKeep || It->bCop || It->Car || It->bPlayerBody || It->bPuppet || (It->Mood != ADHPerson::Walk && It->Mood != ADHPerson::Flee && It->Mood != ADHPerson::Wait)) continue; const double Q = FVector::Dist(It->GetActorLocation() - FVector(0, 0, 90.), A); if (Q < Gap) { Gap = Q; B = *It; } } return B;
}
void ADHBus::Grab(ADHPerson* X)
{
	ADHPerson* D = Danny(); if (!X || !D || Grabbing) return; Victim = X; X->bKeep = true; X->Mood = ADHPerson::Wait; Grabbing = 1; GrabT = 0.f; D->StepOut(1.); D->SetActorLocation(Door(.65) + FVector(0, 0, 97.), false, nullptr, ETeleportType::TeleportPhysics); GrabAt = Car->GetActorLocation(); C()->Sound(TEXT("door_open"), Door(0.), .9f, .75f); UE_LOG(LogTemp, Display, TEXT("BUS grab begins"));
}
void ADHBus::GrabWork(float Dt)
{
	if (!Grabbing) return; ADHPerson* D = Danny(); GrabT += Dt; if (!D || !IsValid(Victim) || FVector::Dist(GrabAt, Car->GetActorLocation()) > 900.) { if (IsValid(Victim)) { if (Victim->Mood == ADHPerson::Held) Victim->LayDown(Victim->GetActorLocation()); Victim->bKeep = false; if (Victim->Mood == ADHPerson::Wait) { Victim->Mood = ADHPerson::Walk; C()->Nearest(Victim); Victim->Scare(Door(), 9.f); } } Grabbing = 0; Victim = nullptr; Y()->Tell(TEXT("They got away. Hold the bus still")); return; }
	if (N()->Car == Car) { Car->Throttle = 0.f; Car->Hull->AddForce(-Car->GetVelocity() * Car->Mass * 1.6); }
	if (Grabbing == 1) { const FVector A = Victim->GetActorLocation(); D->GoTo(A - FVector(0, 0, 90.), 4.2f); if (FVector::Dist2D(D->GetActorLocation(), A) < 100. || GrabT > 2.4f) { Victim->Voice(TEXT("fear")); D->Voice(TEXT("effort")); C()->Sound(TEXT("punch_3"), A, .6f); D->Mood = ADHPerson::Wait; Victim->Pick(D->GetRootComponent()); Grabbing = 2; GrabT = 0.f; C()->Crime(Lv(TEXT("windows")) ? .5f : .8f, A, TEXT("They saw somebody pulled into a bus")); for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (FVector::Dist(It->GetActorLocation(), A) < 1400.) It->Scare(A, 7.f); } }
	else if (Grabbing == 2) { const FVector A = Door(.55); D->GoTo(A, 2.6f); if (FVector::Dist2D(D->GetActorLocation(), A) < 95. || GrabT > 2.8f) { ADHPerson* X = Victim; Victim = nullptr; Grabbing = 0; X->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); D->Mood = ADHPerson::Wait; D->SitIn(Car, 1); Take(X); C()->Sound(TEXT("door_close"), Door(0.), .9f, .75f); if (FMath::RandBool()) Y()->Say(TEXT("DANNY"), Packed() > 20 ? TEXT("There's no more room back there. There's a little more room.") : TEXT("Got 'em. Go. Go!")); } }
}

// ---- taking cars apart next to it ----------------------------------------------------------------------------------------------------
ADHCar* ADHBus::Wreck() const
{
	const ADHPerson* D = Danny(); if (!IsValid(Car) || StripT > 0.f || !D || D->Mood == ADHPerson::Ride && D->Car != Car || FVector::Dist(D->GetActorLocation(), N()->Where()) > 1500.) return nullptr; ADHCar* B = nullptr; double Gap = 330.; for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) { if (*It == Car || *It == C()->Truck || It->IsBike() || It->bMine || It->Sitter || It->bDriven || It->bStill || It->bPolice || It->Mass > 5000.f || FVector::Dist2D(It->GetActorLocation(), Car->GetActorLocation()) > 1500.) continue; const FVector Q = It->GetActorTransform().InverseTransformPositionNoScale(N()->Where()); const double A = FVector2D(FMath::Max(0., FMath::Abs(Q.X) - It->Size.X * 50.), FMath::Max(0., FMath::Abs(Q.Y) - It->Size.Y * 100.)).Size(); if (A < 170. && A < Gap) { Gap = A; B = *It; } } return B;
}
void ADHBus::Strip(ADHCar* V)
{
	ADHPerson* D = Danny(); if (!V || !D) return; if (Car->Gear && Car->Gear->Load == V) Car->Gear->Release(); if (D->Mood == ADHPerson::Ride) D->StepOut(1.); StripCar = V; V->bKeep = true; StripT = 24.f; StripBeat = 0.f; D->GoTo(V->OnGround(FVector(V->Size.Y + .55, 0., -.6)), 3.2f); Y()->Say(TEXT("DANNY"), FMath::RandBool() ? TEXT("Wheels first. I've been watching how they do it.") : TEXT("Hold the light. No, hold it on the bolt.")); if (!V->bStolen) { V->bStolen = true; C()->Crime(.5f, V->GetActorLocation(), TEXT("Somebody saw you take it apart")); }
}
void ADHBus::StripWork(float Dt)
{
	if (StripT <= 0.f) return; ADHCar* V = StripCar.Get(); ADHPerson* D = Danny(); if (!V || !D || N()->Car == V) { StripT = 0.f; if (V) V->bKeep = false; if (Glow) Glow->SetVisibility(false); return; } StripT -= Dt; StripBeat -= Dt; const FVector A = V->GetActorLocation(); if (D->Mood == ADHPerson::Wait || StripT < 19.f) { if (D->Mood == ADHPerson::Go || D->Mood == ADHPerson::Wait) { D->Mood = ADHPerson::Wait; D->SetActorRotation(FRotator(0., (A - D->GetActorLocation()).Rotation().Yaw, 0.)); D->Body().Special = TEXT("Crouch"); } }
	if (!Glow) { Glow = NewObject<UPointLightComponent>(this); Glow->SetupAttachment(RootComponent); Glow->SetMobility(EComponentMobility::Movable); Glow->SetIntensityUnits(ELightUnits::Candelas); Glow->SetLightColor(FLinearColor(.62f, .80f, 1.f)); Glow->SetAttenuationRadius(900.f); Glow->SetCastShadows(false); Glow->RegisterComponent(); } const bool bSpark = FMath::Fmod(StripT, 5.f) < 1.3f && FMath::FRand() < .7f; Glow->SetVisibility(bSpark); if (bSpark) { Glow->SetWorldLocation(A + FVector(0, 0, 40.)); Glow->SetIntensity(FMath::FRandRange(10.f, 45.f)); }
	if (StripBeat <= 0.f) { StripBeat = FMath::FRandRange(.5f, 1.6f); C()->Sound(FMath::RandBool() ? TEXT("clank") : TEXT("chain"), A, FMath::FRandRange(.3f, .7f), FMath::FRandRange(1.f, 1.7f)); } if (!C()->bDry && FMath::FRand() < Dt * .01f && C()->Wanted == 0) if (const ADHDeep* Dp = ADHDeep::Get(this)) if (!Dp->Under(A) && !Dealing()) C()->Crime(.35f, A, TEXT("Somebody wonders whose car that is"));
	if (StripT > 0.f) return; Glow->SetVisibility(false); D->Body().Special = TEXT(""); const int32 Pr = FMath::RoundToInt(ADHCar::PayOf(V->Kind) * .85f * S()->Worth(V->Kind) * FMath::Clamp(V->Hp / 100.f, .25f, 1.f) / 10.f) * 10; const FString Kd = V->Kind; const FLinearColor Pt = V->Paint; const FVector Gr = A - FVector(0, 0, V->HullZ()); const float Yw = V->GetActorRotation().Yaw; S()->Stir(Kd, .22f); V->Destroy(); if (ADHDeep* Dp = ADHDeep::Get(this)) Dp->Husk(Kd, Pt, Gr, Yw, true, false, true); P(TEXT("parts")) += Pr; Shown.Reset(); S()->Keep(); Y()->Tell(FString::Printf(TEXT("$%s of parts in the bus. Danny can sell them for you"), *UDHState::Money(Parts())), 6.f); UE_LOG(LogTemp, Display, TEXT("BUS stripped %s, %d of parts"), *Kd, Parts());
}

// ---- the rack ------------------------------------------------------------------------------------------------------------------------
void ADHBus::Load(ADHCar* B) { if (!B || !Lv(TEXT("rack")) || Bike) return; ADHNick* Nk = N(); if (Nk->Car == B) Nk->GetOut(true); Bike = B; B->bKeep = true; if (!B->bStolen && !B->bMine) { B->bStolen = true; C()->Crime(.4f, B->GetActorLocation(), TEXT("Somebody saw you take it")); } B->SetHitched(true); bLoad = true; UpWant = 0.f; C()->Sound(TEXT("winch"), L(0., 1., 5.4), .6f, 1.2f); }
void ADHBus::Unload() { if (!Bike) return; bLoad = false; UpWant = 0.f; C()->Sound(TEXT("winch"), L(0., 1., 5.4), .6f, 1.f); }
void ADHBus::Rack(float Dt)
{
	if (Up != UpWant) { Up = FMath::FInterpConstantTo(Up, UpWant, Dt, .42f); if (Up == UpWant) C()->Sound(TEXT("clank"), L(0., 1., 5.4), .8f); } if (!IsValid(Bike)) { Bike = nullptr; if (Up <= 0.f) UpWant = 1.f; RackT = 0.f; return; }
	const double H = FMath::Lerp(.12, .98, double(FMath::SmoothStep(0.f, 1.f, Up))) + .0; const FQuat Q = FQuat(Car->Visual->GetComponentQuat()); const FVector Goal = L(-.05, H, 5.56); /* it stands across, nose to the right */
	if (!bLoad) { if (Up <= .01f) { const FVector A = L(0., 0., 6.7); ADHCar* B = Bike; Bike = nullptr; RackT = 0.f; B->SetHitched(false); FHitResult Ht; FVector Gd = A; if (GetWorld()->LineTraceSingleByObjectType(Ht, A + FVector(0, 0, 120.), A - FVector(0, 0, 200.), FCollisionObjectQueryParams(ECC_WorldStatic))) Gd = Ht.ImpactPoint; B->SetGround(Gd + FVector(0, 0, 4.), Q); B->Freeze(false); B->Hull->SetPhysicsLinearVelocity(FVector(0)); UpWant = 1.f; C()->Sound(TEXT("clank"), Gd, .5f, .8f); } else Bike->SetGround(Goal, Q, true); return; }
	if (Up > 0.f && RackT < 1.f && UpWant == 0.f) return; /* the tray comes down first */ if (RackT < 1.f) { RackT = FMath::Min(1.f, RackT + Dt * .8f); const FVector From = Bike->OnGround(FVector(0)); Bike->SetGround(FMath::Lerp(From, Goal, FMath::Min(1.f, Dt * 5.f + RackT * RackT)), FQuat::Slerp(Bike->GetActorQuat(), Q, FMath::Min(1.f, Dt * 5.f + RackT * RackT)), true); if (RackT >= 1.f) { UpWant = 1.f; C()->Sound(TEXT("winch"), Goal, .7f, 1.2f); } return; } Bike->SetGround(Goal, Q, true);
}

// ---- holes in the street ----------------------------------------------------------------------------------------------------------------
/** Manhole covers in the streets that the subway runs under. */
void ADHBus::Covers()
{
	const FVector Me = N()->Where(); static int32 Beat = 0; if (Lids.Num() && ++Beat % 20) return;
	for (int32 I = 0; I < Lids.Num(); I++) if (Lids[I]) { const FHole& H = Holes[I]; Lids[I]->SetVisibility(!H.bIron && FVector::Dist2D(H.At, Me) < 7000.); } if (Holes.Num() && !Lids.Num()) for (const FHole& H : Holes) { UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this); M->SetupAttachment(RootComponent); M->SetMobility(EComponentMobility::Movable); M->SetUsingAbsoluteLocation(true); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_steel.P_steel"))); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->RegisterComponent(); M->SetWorldLocation(H.At); M->SetWorldScale3D(FVector(.72, .72, .03)); Lids.Add(M); }
}
void ADHBus::Hole()
{
	if (Holes.Num() || !ADHTown::Get(this)) return; double Last = -1e9; for (double Q = 0.; Q < UDHUnder::Loop; Q += 1.) { FVector A, D; UDHUnder::Track(Q, A, D); const double Ox = A.X - (ADHCity::CX + 132. * FMath::RoundToDouble((A.X - ADHCity::CX) / 132.)), Oy = A.Y - (ADHCity::CZ + 80. * FMath::RoundToDouble((A.Y - ADHCity::CZ) / 80.)); const bool bAv = FMath::Abs(Ox) < 3.2 && FMath::Abs(Oy) > 12., bSt = FMath::Abs(Oy) < 3.2 && FMath::Abs(Ox) > 12.; if (!(bAv || bSt) || Q - Last < 70.) continue; bool bNear = false; for (double Sn : UDHUnder::Stations) bNear |= FMath::Abs(Sn - Q) < 32.; if (bNear) continue; Last = Q; FHole& H = Holes.AddDefaulted_GetRef(); const FVector In1(-D.Y, D.X, 0.); H.At = FVector(A.X, A.Y, .02) * 100.; H.Low = FVector((A + In1 * 1.9).X, (A + In1 * 1.9).Y, -9.) * 100.; H.Yaw = D.Rotation().Yaw; } UE_LOG(LogTemp, Display, TEXT("BUS %d manholes over the subway"), Holes.Num()); Irons();
}
const ADHBus::FHole* ADHBus::Under(const FVector& Q, double R) const { const FHole* B = nullptr; for (const FHole& H : Holes) { const double A = FVector::Dist2D(H.At, Q); if (A < R) { R = A; B = &H; } } return B; }

// ---- what the keys would do ---------------------------------------------------------------------------------------------------------------
void ADHBus::Offers(ADHNick* Nk, TArray<FDHOffer>& E, TArray<FDHOffer>& F, bool bCarrying)
{
	UDHState* St = S(); if (!St || !Y() || Y()->Night > 0 || Y()->Phase != ADHStory::Play) return; const FVector Me = Nk->Where(); ADHPerson* D = Danny();
	if (Nk->Car && Keepable(Nk->Car) && FMath::Abs(Nk->Car->Speed) < 1.5f && C()->Wanted == 0) { ADHCar* V = Nk->Car; F.Add({ TEXT("Keep this bus"), .8f, -4., [this, V] { Keep(V); } }); return; }
	Manholes(Nk, E, bCarrying); if (!Own() || !IsValid(Car)) return; const bool bStop = FMath::Abs(Car->Speed) < 1.2f;
	if (Nk->Car)
	{
		if (Nk->Car->IsBike() && Lv(TEXT("rack")) && !Bike && bStop && FMath::Abs(Nk->Car->Speed) < 2.f && FVector::Dist2D(Nk->Car->GetActorLocation(), L(0., 0., 5.9)) < 330.) { ADHCar* B = Nk->Car; F.Add({ TEXT("Put it on the rack"), .3f, -3., [this, B] { Load(B); } }); }
		if (Nk->Car != Car) return; if (Grabbing) { F.Add({ TEXT("Hold it still"), 0.f, -9., [] {} }); return; } if (ADHPerson* X = Prey()) F.Add({ TEXT("Danny pulls them in"), 0.f, -5., [this, X] { Grab(X); } }); return;
	}
	if (bIn)
	{
		if (bCarrying) { if (ADHPerson* X = Nk->Body) E.Add({ TEXT("Put them back"), .3f, 0., [this, X] { Take(X); } }); F.Add({ TEXT("Step outside"), 0.f, 5., [this] { Leave(false); } }); return; } const FVector Q = Car->Visual->GetComponentTransform().InverseTransformPosition(Me) * .01, Fw = Car->Visual->GetComponentTransform().InverseTransformVectorNoScale(Nk->GetActorForwardVector()); const FVector2D At(Q.X + Fw.X * .3, Q.Y + Fw.Y * .3); auto Spot = [&](const TCHAR* W, float Hold, double X, double Z, double R, TFunction<void()> Do) { const double A = (At - FVector2D(X, Z)).Size(); if (A < R) E.Add({ W, Hold, -8. + A, Do }); }; Spot(TEXT("Take the wheel"), 0.f, -.05, -3.75, .85, [this] { Leave(true); });
		if (Lv(TEXT("computer"))) Spot(TEXT("Sit down at the computer"), 0.f, -.5, -2.3, .95, [this] { Desk(); }); Spot(LampSays(Lamp()), 0.f, .7, DoorZ - .85, .7, [this] { Switch(); }); Spot(TEXT("Open the safe"), 0.f, -.62, .05, .8, [this] { UDHGarage::Safe(this); }); if (Lv(TEXT("locker"))) Spot(TEXT("Open the locker"), 0.f, .62, -2.65, .8, [this] { C()->Sound(TEXT("door_open"), N()->Where(), .4f, 1.4f); Locker(); }); if (Lv(TEXT("stove"))) Spot(TEXT("Cook something"), .8f, -.5, -.82, .85, [this] { N()->Hp = 100.f; S()->Food = FMath::Min(60, S()->Food + 6); S()->Keep(); C()->Tell(FString::Printf(TEXT("Beans and eggs. You feel better, and there are %d plates"), S()->Food)); });
		if (Lv(TEXT("bunk"))) Spot(TEXT("Sleep"), 1.f, -.4, 1.35, .95, [this] { N()->Hp = 100.f; C()->Heat = 0.f; for (auto& H : S()->Heat) H.Value *= .5f; if (K()) K()->Slept(); S()->Keep(); C()->Tell(TEXT("Slept. It's still raining")); }); if (Lv(TEXT("cage"))) Spot(TEXT("Look in on them"), 0.f, 0., 2.35, .95, [this] { Cage(); }); if (Lv(TEXT("hatch"))) if (const FHole* H = Under(L(.1, 0., -.24), 320.)) { const FVector Lw = H->Low; const float Yw = H->Yaw; Spot(TEXT("Drop through the hatch"), .5f, .1, -.24, .8, [this, Lw, Yw] { Leave(false); FVector A = Lw; FHitResult Ht; if (GetWorld()->LineTraceSingleByObjectType(Ht, A + FVector(0, 0, 250.), A - FVector(0, 0, 500.), FCollisionObjectQueryParams(ECC_WorldStatic))) A = Ht.ImpactPoint; N()->Put(A + FVector(0, 0, 96.), Yw); C()->Sound(TEXT("clank"), A, .8f, .6f); C()->Heat = FMath::Min(C()->Heat, 1.f); UE_LOG(LogTemp, Display, TEXT("BUS dropped to %.1f"), A.Z * .01); }); } else Spot(TEXT("There's no hole under the hatch"), 0.f, .1, -.24, .55, [] {});
		if (D && !Away()) Spot(TEXT("Talk to Danny"), 0.f, .7, -1.2, .8, [this] { if (UDHDanny* Dn = UDHDanny::Get(this)) Dn->Page(); }); F.Add({ TEXT("Step outside"), 0.f, 5., [this] { Leave(false); } }); return;
	}
	if (!bCarrying && bStop && Lv(TEXT("cage"))) for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) // behind a car that stands by the bus: everybody in it goes across
	{
		ADHCar* V = *It; if (V == Car || V->bPuppet || V->GetVelocity().Size() > 60. || FVector::Dist2D(V->Trunk(), Me) > 190. || FMath::Abs(V->GetActorLocation().Z - Me.Z) > 250. || FVector::Dist(V->GetActorLocation(), Car->GetActorLocation()) > 2000.) continue; const TArray<ADHPerson*> L2 = Lying(V); if (!L2.Num()) continue; const int32 Fit = FMath::Min(L2.Num(), Most - Packed());
		if (Fit <= 0) F.Add({ TEXT("Nobody else fits in the bus"), 0.f, -2., [] {} }); else F.Add({ L2.Num() == 1 ? FString(TEXT("Move them to the bus")) : Fit < L2.Num() ? FString::Printf(TEXT("Move %d of the %d to the bus"), Fit, L2.Num()) : FString::Printf(TEXT("Move all %d to the bus"), Fit), .8f, -2., [this, V] { Across(V); } }); break;
	}
	const double Gap = FVector::Dist(Me, Car->GetActorLocation()); if (Gap > 1500.) return; const FVector Q = Car->Visual->GetComponentTransform().InverseTransformPosition(Me) * .01; const bool bLow = Q.Z < 2.2; if (!bLow) { if (Lv(TEXT("ladder")) && FMath::Abs(Q.Y - 4.07) < 1.3) E.Add({ TEXT("Climb down"), 0.f, -2., [this] { N()->Along({ L(-1.1, 2.95, 4.07) + FVector(0, 0, 95.), L(-1.75, 2.95, 4.07) + FVector(0, 0, 60.), L(-1.75, .05, 4.07) + FVector(0, 0, 96.) }); } }); return; }
	const bool bDoor = FVector::Dist2D(Me, Door(.7)) < 210. || FVector::Dist2D(Me, L(-1.9, 0., -3.96)) < 200., bRear = FVector::Dist2D(Me, L(0., 0., 5.8)) < 230.;
	if (bCarrying) { if (Nk->Body && !Nk->Body->bDeadNow && Nk->Body != D && (bDoor || bRear)) { ADHPerson* X = Nk->Body; if (!Lv(TEXT("cage"))) E.Add({ TEXT("There's no wall in the back to put them behind"), 0.f, 0., [] {} }); else if (Packed() >= Most) E.Add({ TEXT("Nobody else fits in there"), 0.f, 0., [] {} }); else E.Add({ TEXT("Put them in the back"), .5f, -4., [this, X] { Take(X); C()->Sound(TEXT("door_close"), Door(0.), .8f, .8f); } }); } return; }
	if (bStop && FMath::Abs(Me.Z - Car->GetActorLocation().Z) < 250. && FVector::Dist2D(Me, L(1.95, 0., DoorZ - .7)) < 130.) E.Add({ LampSays(Lamp()), 0.f, 3., [this] { Switch(); } });
	if (StripT > 0.f) F.Add({ TEXT("Danny is taking it apart"), 0.f, 2., [] {} }); else if (ADHCar* V = Wreck()) F.Add({ TEXT("Strip it with Danny"), .6f, -1.5, [this, V] { Strip(V); } });
	if (Dealing() && bStop && !bDoor && Q.Y < -4.2 && FMath::Abs(Q.X) < 2.6) F.Add({ TEXT("Work on the bus"), 0.f, -1., [this] { Shop(); } });
	if (Dealing() && bStop && FMath::Abs(FMath::Abs(Q.X) - 1.9) < .9 && FMath::Abs(Q.Y) < 3.2) F.Add({ TEXT("Work on the bus"), 0.f, -.5, [this] { Shop(); } }); if (Lv(TEXT("ladder")) && FVector::Dist2D(Me, L(-1.8, 0., 4.07)) < 130.) E.Add({ TEXT("Climb to the roof"), 0.f, -3., [this] { N()->Along({ L(-1.75, .05, 4.07) + FVector(0, 0, 96.), L(-1.75, 3.0, 4.07) + FVector(0, 0, 95.), L(-.7, 3.0, 4.07) + FVector(0, 0, 97.) }); } });
	if (Lv(TEXT("rack")) && bRear && Up >= 1.f) { if (Bike) E.Add({ TEXT("Take the motorcycle down"), .3f, -3., [this] { Unload(); } }); else for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (It->IsBike() && !It->Sitter && !It->bHitched && !It->bPuppet && FVector::Dist2D(It->GetActorLocation(), L(0., 0., 5.9)) < 420.) { ADHCar* B = *It; F.Add({ TEXT("Put the motorcycle on the rack"), .3f, -3., [this, B] { Load(B); } }); break; } }
}

/** Where a buyer can pull up. In a lot he comes down the ramp; in the street he stops behind the bus, or in front of it. */
bool ADHBus::Come(TArray<FVector>& Way) const
{
	if (!IsValid(Car)) return false; const FVector A = Car->OnGround(FVector(0)); const int32 Lt = ADHDeep::Lot(A); auto M = [](std::initializer_list<FVector> V) { TArray<FVector> R; for (const FVector& X : V) R.Add(X * 100.); return R; }; if (Lt == 0) { Way = M({ { 366., 84., -11. }, { 434., 84., -18.4 }, { 441., 81.6, -18.8 }, { 445., 76., -18.8 }, { 446.4, 68., -18.8 }, { 445., 61., -18.8 } }); return true; } if (Lt == 1) { Way = M({ { -561., 322., -8.9 }, { -492., 322., -17.2 }, { -482., 321.6, -17.8 }, { -476.5, 320.5, -17.8 } }); return true; }
	const FVector F = Car->GetActorForwardVector().GetSafeNormal2D(), Rt(-F.Y, F.X, 0.); TArray<AActor*> But = { Car, N() }; if (IsValid(Bike)) But.Add(Bike); if (Car->Gear && Car->Gear->Load) But.Add(Car->Gear->Load); const double Tail = 700. + (Car->Gear && Car->Gear->Load ? 650. : 0.); double Best = 1400.; bool bOk = false; for (double Sd : { 0., -330., 330., -160. }) for (double Dr : { 1., -1. }) { const FVector D = F * Dr, End = A - D * (Dr > 0. ? Tail + 150. : 900.) + Rt * Sd; const double Q = FDHRide::Clear(this, End, D, 6000., But); if (Q > Best * 1.15) { Best = Q; Way = { End - D * (Q - 260.), End - D * (Q * .4), End }; bOk = true; } } return bOk;
}

static constexpr float FloodCd = 260.f;
// ---- what he brought along ------------------------------------------------------------------------------------------------------------------
ADHCar* ADHBus::Mate(int32 Id) const { for (const FMate& M : Mates) if (M.Is.Id == Id) return M.Car.Get(); return nullptr; }
/** 1: something carries a car that stands at this spot. 0: it hung in the air, and the spot is now on the ground below. -1: nothing below at all. */
static int32 Stands(const ADHCar* V, FVector& Spot)
{
	FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHStands), false, V); FCollisionObjectQueryParams All(ECC_WorldStatic); All.AddObjectTypesToQuery(ECC_WorldDynamic); All.AddObjectTypesToQuery(ECC_PhysicsBody); All.AddObjectTypesToQuery(ECC_Vehicle); UWorld* W = V->GetWorld();
	if (W->LineTraceSingleByObjectType(H, Spot + FVector(0, 0, 60.), Spot - FVector(0, 0, 60.), All, Q)) return 1; if (!W->LineTraceSingleByObjectType(H, Spot + FVector(0, 0, 60.), Spot - FVector(0, 0, 4000.), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) return -1; Spot.Z = H.ImpactPoint.Z; return 0;
}
/** Notes who stands with the bus. What he drives off in keeps its old place until he parks it somewhere else. */
void ADHBus::Camp()
{
	const UDHGarage* Gr = G(); ADHCity* Ct = C(); const FVector Bs = Car->GetActorLocation(); const ADHTown* Tn = ADHTown::Get(this); bool bNew = false; TSet<const ADHCar*> Hosts; for (TActorIterator<ADHBike> It(GetWorld()); It; ++It) if (IsValid(It->Aboard)) Hosts.Add(It->Aboard); auto Hung = [&](const ADHCar* V, int32& Host, float& End) { if (Car->Gear && Car->Gear->Load == V) { Host = -1; End = Car->Gear->End; return true; } for (const FMate& M : Mates) if (const ADHCar* H = M.Car.Get()) if (H->Gear && H->Gear->Load == V) { Host = M.Is.Id; End = H->Gear->End; return true; } return false; };
	auto InYard = [](const FVector& P) { return P.X > 100. && P.X < 5600. && P.Y > -3300. && P.Y < 2300. && P.Z > -100. && P.Z < 300.; };
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) // somebody new
	{
		ADHCar* V = *It; if (V == Car || V->Sitter || V->bDriven || V->bPlayer || V->bPuppet || V->bTheirs || !V->StoryId.IsEmpty() || V == StripCar || V == Trip.Car || V->Kind == BUS || !(V->bStolen || V->bMine || V == Ct->Truck) || Mates.ContainsByPredicate([&](const FMate& M) { return M.Car == V; })) continue; const FVector P = V->GetActorLocation(); int32 Host = -1; float End = -1.f; const ADHBike* Bk = Cast<ADHBike>(V); const bool bOn = V == Bike || Hung(V, Host, End) || (Bk && IsValid(Bk->Aboard) && Mates.ContainsByPredicate([&](const FMate& M) { return M.Car == Bk->Aboard; }));
		if (!bOn && (V->bHitched || FVector::Dist2D(P, Bs) > 6000. || FMath::Abs(P.Z - Bs.Z) > 500. || V->GetVelocity().Size() > 60.)) continue; if (!bOn && (V->bMine || V == Ct->Truck) && InYard(P) && !Hosts.Contains(V)) continue; /* the yard keeps those */
		if (Mates.Num() >= 16) { int32 Fa = -1; double Fd = FVector::Dist2D(P, Bs); for (int32 I = 0; I < Mates.Num(); I++) if (Mates[I].Is.How == 0) { const double D = FVector::Dist2D(Mates[I].Is.Spot, Bs); if (D > Fd) { Fd = D; Fa = I; } } if (Fa < 0) continue; Mates.RemoveAt(Fa); }
		FMate& M = Mates.AddDefaulted_GetRef(); M.Car = V; M.Is.Id = NextId++; M.Is.Spot = V->OnGround(FVector(0)); M.Is.Turn = V->GetActorRotation(); bNew = true; UE_LOG(LogTemp, Display, TEXT("BUS %s stays with the bus, %d in all"), *V->Kind, Mates.Num());
	}
	for (int32 I = Mates.Num() - 1; I >= 0; I--)
	{
		FMate& M = Mates[I]; ADHCar* V = M.Car.Get(); if (!V) { Mates.RemoveAt(I); bNew = true; continue; } FDHCamp& O = M.Is; const int32 Hw = O.How; O.Kind = V->Kind; O.Plate = V->Plate; O.Colour = V->Paint; O.Hp = V->Hp; O.Look = V->Marks(); O.Age = V->Age; O.Dirt = V->Dirt; O.bPolice = V->bPolice; O.bTruck = V == Ct->Truck; O.Own = Gr->Kept.IndexOfByKey(V);
		const FVector P = V->OnGround(FVector(0)); const ADHBike* Bk = Cast<ADHBike>(V); if (V == Bike) { O.How = 1; O.Host = -1; } else if (Hung(V, O.Host, O.End)) O.How = 2; else if (Bk && IsValid(Bk->Aboard)) { const FMate* H = Mates.FindByPredicate([&](const FMate& X) { return X.Car == Bk->Aboard; }); if (!H) { Mates.RemoveAt(I); bNew = true; continue; } O.How = 3; O.Host = H->Is.Id; }
		else
		{
			if (V->bPlayer || V->Sitter || V->bHitched) { if (V->bHitched || V->bPuppet) { Mates.RemoveAt(I); bNew = true; } continue; } const bool bLost = !Tn->Carries(V->GetActorLocation(), V) || V->GetVelocity().Z < -400.;
			if (Hw == 0 && bLost && P.Z < O.Spot.Z - 300. && FVector::Dist2D(P, O.Spot) < 1500.) { if (Stands(V, O.Spot) == 0) UE_LOG(LogTemp, Display, TEXT("BUS %s: its place hung in the air, now %.0f"), *V->Kind, O.Spot.Z); V->SetGround(O.Spot + FVector(0, 0, 4.), O.Turn.Quaternion()); V->bAdrift = true; V->Freeze(true); continue; } if (bLost || V->bAdrift || V->GetVelocity().Size() > 60.) continue;
			O.How = 0; O.Host = -1; const double Mv = FVector::Dist(P, O.Spot); FVector Fl = P; if (Mv > 25. && Stands(V, Fl) == 1) { /* not where it hangs in the air for a moment */ const bool bFar = FVector::Dist2D(P, Bs) > 6000. || FMath::Abs(P.Z - Bs.Z) > 500., bHome = (V->bMine || O.bTruck) && InYard(P) && !Hosts.Contains(V); if (Mv > 600. && (bFar || bHome)) { UE_LOG(LogTemp, Display, TEXT("BUS %s is parked somewhere else"), *V->Kind); Mates.RemoveAt(I); bNew = true; continue; } O.Spot = P; O.Turn = V->GetActorRotation(); bNew = true; }
		}
		if (O.How) { O.Spot = P; O.Turn = V->GetActorRotation(); } bNew |= O.How != Hw;
	}
	UDHState* St = S(); St->Camp.Reset(); for (const FMate& M : Mates) St->Camp.Add(M.Is); if (bNew) St->Keep();
}
/** Puts everything back where it stood: first what is on the ground, then what hangs on something, then what lies in something. */
void ADHBus::Recall()
{
	UDHState* St = S(); UDHGarage* Gr = G(); ADHCity* Ct = C(); if (Lv(TEXT("hitch")) && !Car->Gear) return; if (St->Garage.Num() && Gr->Kept.Num() < St->Garage.Num()) return; bRecalled = true; bool bSecond = false; const TArray<FDHCamp> All = St->Camp; Mates.Reset(); NextId = 1; for (const FDHCamp& O : All) NextId = FMath::Max(NextId, O.Id + 1); TSet<int32> Done;
	for (int32 Turn = 0; Turn < 4; Turn++) for (const FDHCamp& O : All)
	{
		static const int32 Order[] = { 0, 1, 2, 3 }; if (O.How != Order[Turn] || Done.Contains(O.Id)) continue; Done.Add(O.Id); ADHCar* V = nullptr; if (O.bTruck) V = Ct->Truck; else if (O.Own >= 0) { if (Gr->Kept.IsValidIndex(O.Own) && IsValid(Gr->Kept[O.Own]) && Gr->Kept[O.Own]->Kind == O.Kind) V = Gr->Kept[O.Own]; if (!V) continue; } else if (!O.Kind.IsEmpty() && O.Kind != BUS) { V = Ct->Spawn(O.Kind, FVector2D(O.Spot) * .01, FVector2D(O.Turn.Vector()), O.bPolice, O.Colour); if (V) { V->Age = O.Age; V->Dirt = O.Dirt; V->Plate = O.Plate; V->Hp = O.Hp; V->Wear(O.Look); V->bStolen = true; V->bLocked = false; V->bAlarm = false; V->Show(); if (O.Kind == TEXT("tow") && St->Has(TEXT("second")) && !bSecond) { bSecond = true; if (UDHDanny* Dn = UDHDanny::Get(this)) Dn->Second(V); } } }
		if (!IsValid(V) || Mates.ContainsByPredicate([&](const FMate& M) { return M.Car == V; }) || V->bPlayer) continue; auto Ground = [&] { FVector Sp = O.Spot; FQuat Tq = O.Turn.Quaternion(); FHitResult Gh; FCollisionQueryParams Gq(SCENE_QUERY_STAT(DHCampGround), false, V); if (IsValid(Car)) Gq.AddIgnoredActor(Car); if (O.How == 0 && GetWorld()->LineTraceSingleByObjectType(Gh, Sp + FVector(0, 0, 60.), Sp - FVector(0, 0, 4000.), FCollisionObjectQueryParams(ECC_WorldStatic), Gq) && Sp.Z - Gh.ImpactPoint.Z > 25.) { Sp.Z = Gh.ImpactPoint.Z; Tq = FRotator(0., O.Turn.Yaw, 0.).Quaternion(); } /* he stood on another car: now he stands on the ground */ V->SetGround(Sp + FVector(0, 0, 4.), Tq); if (O.How == 0) Gr->Apart(V); V->Hull->SetPhysicsLinearVelocity(FVector(0)); V->bAdrift = true; V->Freeze(true); }; Ground();
		if (O.How == 1 && V->IsBike() && Lv(TEXT("rack")) && !Bike) { V->bAdrift = false; V->SetHitched(true); V->bKeep = true; Bike = V; bLoad = true; RackT = 1.f; Up = UpWant = 1.f; }
		else if (O.How == 2) { ADHCar* H = O.Host < 0 ? Car.Get() : Mate(O.Host); if (H && H->Gear && !H->Gear->Load) { V->bAdrift = false; H->Gear->Hang(V, O.End); } }
		else if (O.How == 3) { ADHBike* B = Cast<ADHBike>(V); ADHCar* H = Mate(O.Host); if (B && H) { B->bAdrift = false; B->RollIn(H, true); if (IsValid(B->Aboard)) B->Rolled = .999f; else Ground(); } }
		FMate& M = Mates.AddDefaulted_GetRef(); M.Car = V; M.Is = O;
	}
	if (All.Num()) UE_LOG(LogTemp, Display, TEXT("BUS %d of %d are back with it"), Mates.Num(), All.Num());
}

// ---- light outside ----------------------------------------------------------------------------------------------------------------------------
int32 ADHBus::Lamp() const { return FMath::Clamp(P(TEXT("lamp")), 0, 2); }
const TCHAR* ADHBus::LampSays(int32 Now) { return Now == 0 ? TEXT("Outside lights: on, dim") : Now == 1 ? TEXT("Outside lights: floodlights") : TEXT("Outside lights: off"); }
void ADHBus::Switch() { P(TEXT("lamp")) = (Lamp() + 1) % 3; S()->Keep(); C()->Sound(TEXT("clank"), L(1.2, 1.6, DoorZ), .3f, 1.7f); LampsOut(); }
void ADHBus::LampsOut()
{
	if (!Outs.Num() || !IsValid(Outs[0]) || Outs[0]->GetOwner() != Car)
	{
		Outs.Reset(); OutGlass.Reset(); WasLamp = -1; const double Hw = Car->Size.Y, Hl = Car->Size.X * .5, Hi = Car->Size.Z - .22; struct FAt { double X, Z, Yaw; }; const FAt At[] = { { Hw + .06, -2.6, 0. }, { Hw + .06, 3.1, 0. }, { -Hw - .06, -2.6, 180. }, { -Hw - .06, 3.1, 180. }, { 0., Hl + .02, 90. }, { 0., -Hl - .02, -90. } }; UMaterialInterface* Gl = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_lamp_head.P_lamp_head"));
		for (const FAt& Q : At)
		{
			auto Box = [&](const FVector& Sz, double Fwd, double Dn, UMaterialInterface* Mt) { UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Car); M->SetupAttachment(Car->Visual); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); M->SetMaterial(0, Mt); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); const FRotator R(-35., Q.Yaw, 0.); M->SetRelativeLocationAndRotation(In(Q.X, Hi, Q.Z) + R.RotateVector(FVector(Fwd, 0., Dn)), R); M->SetRelativeScale3D(Sz); M->RegisterComponent(); M->SetCullDistance(6000.f); return M; };
			Box(FVector(.09, .34, .20), 5., 0., LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_steel.P_steel"))); UStaticMeshComponent* Gs = Box(FVector(.02, .29, .15), 10., 0., Gl); if (Gl) { UMaterialInstanceDynamic* Dm = Gs->CreateDynamicMaterialInstance(0, Gl); OutGlass.Add(Dm); }
			auto Set = [&](ULocalLightComponent* U, double Fwd) { U->SetupAttachment(Car->Visual); U->SetMobility(EComponentMobility::Movable); U->IntensityUnits = ELightUnits::Candelas; const FRotator R(-35., Q.Yaw, 0.); U->SetRelativeLocationAndRotation(In(Q.X, Hi, Q.Z) + FRotator(0., Q.Yaw, 0.).RotateVector(FVector(Fwd, 0., -10.)), R); U->SetCastShadows(false); U->SetVisibility(false); U->MaxDrawDistance = 9000.f; U->MaxDistanceFadeRange = 1500.f; U->RegisterComponent(); Outs.Add(U); };
			UPointLightComponent* D = NewObject<UPointLightComponent>(Car); D->SetLightColor(FLinearColor(1.f, .62f, .30f)); D->SetSourceRadius(5.f); Set(D, 45.); D->SetIntensity(16.f); D->SetAttenuationRadius(950.f); D->SetVolumetricScatteringIntensity(.5f);
			USpotLightComponent* F = NewObject<USpotLightComponent>(Car); F->SetLightColor(FLinearColor(.94f, .97f, 1.f)); F->SetOuterConeAngle(58.f); F->SetInnerConeAngle(20.f); F->SetSourceRadius(6.f); Set(F, 18.); F->SetIntensity(FloodCd); F->SetAttenuationRadius(3400.f); F->SetVolumetricScatteringIntensity(1.2f);
		}
	}
	const int32 Now = Lamp(); if (Now == WasLamp) return; WasLamp = Now; for (int32 I = 0; I < Outs.Num(); I++) Outs[I]->SetVisibility(Now == (I & 1 ? 2 : 1)); for (UMaterialInstanceDynamic* M : OutGlass) if (M) { M->SetScalarParameterValue(TEXT("glow"), Now == 0 ? 0.f : Now == 1 ? .4f : 30.f); } UE_LOG(LogTemp, Display, TEXT("BUS outside lights %d"), Now);
}

void ADHBus::Tick(float Dt)
{
	Super::Tick(Dt); ADHTown* Tn = ADHTown::Get(this); if (!Tn || !Tn->Ready() || !C() || !N() || !S() || !Y() || !G()) return; Errand(Dt); Sign.Reset(); Hole(); HoleWork(Dt); Covers(); if (Y()->Night > 0 || !Own()) return; if (!IsValid(Car)) { Stand(); if (!IsValid(Car)) return; } Dress(Dt); if (!bRecalled) Recall(); LampsOut(); Rack(Dt); const FVector Me = N()->Where();
	Doorway(Dt);
	Crowd(Dt); GrabWork(Dt); StripWork(Dt); Noise(Dt); if (N()->Car == Car) { if (Car->Gear && Car->Gear->Load) Sign = TEXT(""); }
	if (ADHPerson* D = Danny()) if (D->Car == Car && D->Mood == ADHPerson::Ride && D->Seat == 1) { D->SetActorRelativeRotation(FRotator(0., -90., 0.)); }
	Slow -= Dt; if (Slow > 0.f) return; Slow = .5f; const bool bLame = Car->Hp < 35.f && !Lv(TEXT("tires")); Car->Top = Speedy.Y * (1. + .1 * Lv(TEXT("engine"))) * (bLame ? .5 : 1.); if (Lv(TEXT("ram")) && N()->Car == Car) for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != Car && It->Beaten <= 2.f) It->Beaten = FVector::Dist2D(It->GetActorLocation(), Car->GetActorLocation()) < 1100. ? 2.f : 1.f;
	if (bRecalled) Camp(); Keepsake += .5f; if (Keepsake > 5.f) { Keepsake = 0.f; Save(); }
}
