#include "DHBelow.h"
#include "DHCity.h"
#include "DHGoods.h"
#include "DHLocals.h"
#include "DHNet.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHTown.h"
#include "DHUnder.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"

static const double Hall = -5., Plat = -9.25, Foot = -15.9; static const double Gates[4] = { 7.4, 8.3, 9.2, 10.1 }; static const double Wait0[6] = { -30.6, -22.8, -13.4, 20.8, 29., -5. };
UDHBelow* UDHBelow::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHBelow>() : nullptr; }
FVector UDHBelow::Spot(int32 St, double X, double Y, double Z) { FVector P, D; UDHUnder::Track(UDHUnder::Stations[St], P, D); return (P + D * X + FVector(-D.Y, D.X, 0.) * Z + FVector(0, 0, Y)) * 100.; }
/** Turn 0 looks across the track, as the original had it. */
float UDHBelow::Yaw(int32 St, double Turn) { FVector P, D; UDHUnder::Track(UDHUnder::Stations[St], P, D); return (D * -FMath::Sin(Turn) + FVector(-D.Y, D.X, 0.) * -FMath::Cos(Turn)).Rotation().Yaw; }
static UDHState* Sv(const UObject* O) { return UDHState::Get(O); }
static int32 Lvl(const UObject* O) { const UDHState* S = Sv(O); return S ? FMath::Clamp(S->Quality, 0, 2) : 1; }
int32 UDHBelow::Station(const FVector& P) const { if (P.Z > -230.) return -1; for (int32 I = 0; I < 6; I++) if (FVector::Dist2D(Spot(I, 0., 0., 4.), P) < 4600.) return I; return -1; }

static const TCHAR* Line(const FString& W)
{
	static const TMap<FString, TArray<const TCHAR*>> L = {
		{ TEXT("preacher"), { TEXT("The end is coming. It's running eleven minutes late."), TEXT("He sees everything! Mostly He looks away!"), TEXT("Repent! Or stand clear of the closing doors!"), TEXT("I had a house. I had a boat. Now I have a crate.") } }, { TEXT("blessed"), { TEXT("Bless you. I'm having soup.") } }, { TEXT("busker"), { TEXT("Thank you. The left bucket is new."), TEXT("Same hands since nine."), TEXT("Requests are extra.") } },
		{ TEXT("chess"), { TEXT("Sit. White goes first, and white is me."), TEXT("I play slow and I win slow.") } }, { TEXT("chess_win"), { TEXT("Mate. It was mate four moves ago.") } }, { TEXT("chess_lose"), { TEXT("Huh. I taught you that.") } }, { TEXT("dip"), { TEXT("Easy. Easy! It fell into my hand.") } }, { TEXT("dip_half"), { TEXT("Fine. Half. You drive a hard sleeve.") } }, { TEXT("case"), { TEXT("My case! You didn't open it? You didn't open it. Thank you.") } },
		{ TEXT("trader"), { TEXT("Everything here fell off something."), TEXT("No refunds. No receipts. No daylight.") } }, { TEXT("home"), { TEXT("You're letting the draft in."), TEXT("No train stops here. That's the point of it."), TEXT("Rent's fair."), TEXT("Keep your light down. People are asleep.") } }, { TEXT("wait"), { TEXT("Eleven minutes, it said."), TEXT("You smell that? That's the good stairs."), TEXT("Is this the one that stops?"), TEXT("I used to have a car.") } }, { TEXT("clerk"), { TEXT("It's a dollar. One dollar."), TEXT("Three times, I count. I have nothing else to do in here.") } }, { TEXT("scared"), { TEXT("Not on my train!"), TEXT("Next stop. Please, next stop.") } } };
	const TArray<const TCHAR*>* A = L.Find(W); return A ? (*A)[FMath::RandRange(0, A->Num() - 1)] : TEXT("");
}
void UDHBelow::Say(const FOne& E, const TCHAR* What)
{
	static const TMap<FString, const TCHAR*> N = { { TEXT("preacher"), TEXT("PREACHER") }, { TEXT("busker"), TEXT("DRUMMER") }, { TEXT("chess"), TEXT("CHESS PLAYER") }, { TEXT("dip"), TEXT("PICKPOCKET") }, { TEXT("trader"), TEXT("TRADER") }, { TEXT("clerk"), TEXT("CLERK") }, { TEXT("hollis"), TEXT("R. HOLLIS") } }; const TCHAR* const* W = N.Find(E.Role); if (ADHStory* Y = ADHStory::Get(this)) if (!Y->Busy() || !Y->Lines.Num()) Y->Say(W ? *W : TEXT("SOMEBODY"), Line(What));
}

// ---- who is where ---------------------------------------------------------------------------------------------------------
UDHBelow::FRef UDHBelow::Put(int32 Look, const FVector& Feet, float Yw, const FString& Role, int32 St, const TCHAR* Ps)
{
	ADHPerson* P = ADHPerson::Make(this, Feet, Yw, Look); P->Tags.Add(TEXT("below")); FRef E = MakeShared<FOne>(); E->P = P; E->Role = Role; E->St = St; E->Speed = FMath::FRandRange(1.25f, 1.6f); E->T = FMath::FRand() * 8.f; E->Id = ++Ids; All.Add(E); if (FCString::Strcmp(Ps, TEXT("sit")) == 0) { P->bSitting = true; P->GetCharacterMovement()->DisableMovement(); P->SetActorLocation(Feet + FVector(0, 0, 91. - 2.), false, nullptr, ETeleportType::TeleportPhysics); } else Pose(*E, Ps); if (Role == TEXT("clerk")) { P->GetCharacterMovement()->DisableMovement(); P->SetActorLocation(Feet + FVector(0, 0, 91.), false, nullptr, ETeleportType::TeleportPhysics); P->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore); } /* the booth is one solid box */ return E;
}
void UDHBelow::Pose(FOne& E, const TCHAR* W) { if (ADHPerson* P = E.P.Get()) { P->Body().Special = W; P->Body().Fix = 0.f; } }
void UDHBelow::Settle(int32 St)
{
	AActor* A = GetWorld()->SpawnActor<AActor>(); USceneComponent* R = NewObject<USceneComponent>(A); A->SetRootComponent(R); R->RegisterComponent(); Props.Add(St, A);
	auto Bit = [&](const TCHAR* Shape, const FVector& Lo, const FVector& Sz, const TCHAR* Mat, bool bSolid = false) { UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A); M->SetupAttachment(R); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape))); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Cars/Mat/P_%s.P_%s"), Mat, Mat))); M->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); M->RegisterComponent(); M->SetWorldLocationAndRotation(Spot(St, Lo.X + Sz.X * .5, Lo.Y + Sz.Y * .5, Lo.Z + Sz.Z * .5), FRotator(0., Yaw(St, -PI * .5), 0.)); M->SetWorldScale3D(FVector(Sz.X, Sz.Z, Sz.Y)); return M; };
	if (St == 0 || St == 4) { for (int32 I = 0; I < 2; I++) Bit(TEXT("Cylinder"), FVector(5.40 + I * .42, Hall, 11.95), FVector(.30, .36, .30), I ? TEXT("yellow") : TEXT("whitewall"), true); Bit(TEXT("Cube"), FVector(5.5, Hall, 12.55), FVector(.5, .42, .42), TEXT("wood")); Bit(TEXT("Cylinder"), FVector(6.4, Hall, 11.6), FVector(.2, .12, .2), TEXT("chrome")); }
	else if (St == 1)
	{
		Bit(TEXT("Cube"), FVector(-12.3, Plat, 5.55), FVector(.6, .30, .5), TEXT("wood")); Bit(TEXT("Cube"), FVector(-11.45, Plat + .25, 6.45), FVector(.85, .75, .03), TEXT("whitewall"));
		for (int32 I = 0; I < 2; I++) { UTextRenderComponent* T = NewObject<UTextRenderComponent>(A); T->SetupAttachment(R); T->RegisterComponent(); T->SetText(FText::FromString(I ? TEXT("IS DELAYED") : TEXT("THE END"))); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter); T->SetWorldSize(I ? 13.f : 19.f); T->SetTextRenderColor(I ? FColor(12, 12, 12) : FColor(120, 8, 5)); T->SetWorldLocationAndRotation(Spot(St, -11.02, Plat + (I ? .48 : .78), 6.44), FRotator(0., Yaw(St, 0.), 0.)); T->SetCastShadow(false); }
	}
	else if (St == 2)
	{
		Bit(TEXT("Cube"), FVector(5.6, Hall, 11.6), FVector(.7, .55, .7), TEXT("wood"), true); for (int32 I = 0; I < 64; I++) Bit(TEXT("Cube"), FVector(5.67 + (I % 8) * .07, Hall + .55, 11.67 + (I / 8) * .07), FVector(.07, .012, .07), (I + I / 8) % 2 ? TEXT("black") : TEXT("whitewall"));
		for (int32 I = 0; I < 15; I++) Bit(TEXT("Cone"), FVector(5.688 + (I * 5 % 8) * .07, Hall + .562, 11.688 + (I * 3 % 8) * .07), FVector(.034, .06, .034), I % 2 ? TEXT("lamp_tail") : TEXT("whitewall")); for (double Z : { 10.85, 12.5 }) Bit(TEXT("Cube"), FVector(5.7, Hall, Z), FVector(.5, .42, .42), TEXT("wood"));
	}
	People(St);
}
/** Everybody who belongs there. */
void UDHBelow::People(int32 St)
{
	auto Add = [&](int32 Look, double X, double Y, double Z, double Turn, const TCHAR* Role, const TCHAR* Ps) { Todo.Add([this, St, Look, X, Y, Z, Turn, R = FString(Role), Q = FString(Ps)] { if (Props.Contains(St)) Put(Look, Spot(St, X, Y, Z), Yaw(St, Turn), R, St, *Q); }); };
	Todo.Add([this, St] { UDHLocals* Lc = UDHLocals::Get(this); if (Lc && Props.Contains(St) && ADHStory::Get(this)->Night <= 0) Lc->Seated(St, Put(UDHLocals::LookOf(St), Spot(St, 20.5, Plat, 5.98), Yaw(St, 0.), TEXT("regular"), St, TEXT("sit"))); }); /* the same one on the same bench, every night */
	if (St == 5) { Add(6, 0., Plat, 6.15, 0., TEXT("trader"), TEXT("")); Add(5, -14.9, Plat, 5.75, .5, TEXT("home"), TEXT("")); Add(4, 11.4, Plat, 5.7, -.7, TEXT("home"), TEXT("Around")); Add(2, -9.9, Plat, 5.5, -PI * .4, TEXT("home"), TEXT("Crouch")); return; }
	Add(3, -7.4, Hall, 12.85, .35, TEXT("clerk"), TEXT("")); if (St == 0 || St == 4) Add(2, 5.75, Hall, 12.72, 0., TEXT("busker"), TEXT("sit")); else if (St == 1) Add(1, -12., Plat + .30, 5.8, 0., TEXT("preacher"), TEXT("Angry")); else if (St == 2) Add(4, 5.95, Hall, 12.7, 0., TEXT("chess"), TEXT("sit"));
	if (CaseTo == St) Add(1, -6., Plat, 5., 0., TEXT("hollis"), TEXT("Around")); static const int32 Num[] = { 3, 4, 6 };
	for (int32 I = 0; I < Num[Lvl(this)]; I++) { const int32 Lk = (Looks++ * 5 + 3) % 7; if (I % 3 == 0) Add(Lk, (I / 3 % 2 ? 21. : -30.6) + .5, Plat, 5.98, 0., TEXT("wait"), TEXT("sit")); else Add(Lk, Wait0[I % 6] + FMath::FRandRange(-.5, .5), Plat, FMath::FRandRange(3.6, 5.2), FMath::FRandRange(-.6, .6), TEXT("wait"), I % 2 ? TEXT("Around") : TEXT("")); }
}
void UDHBelow::Gone(FRef E)
{
	All.Remove(E); ADHPerson* P = E->P.Get(); if (!P) return; if (P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed || P->Mood == ADHPerson::Grabbed || P->bTied || P->bHis) return; if (ADHCity* C = ADHCity::Get(this)) C->People.Remove(P); P->Destroy();
}
void UDHBelow::Leave(int32 St) { for (const FRef& E : TArray<FRef>(All)) if (E->St == St && E->Train < 0) Gone(E); if (AActor* A = Props.FindRef(St).Get()) A->Destroy(); Props.Remove(St); }

// ---- trains ---------------------------------------------------------------------------------------------------------------
/** Stands or sits in a car: X along it, Y to the side, from its floor. */
void UDHBelow::Hold(FOne& E, int32 No, int32 Car, const FVector& L, float Yw)
{
	ADHPiece* W = UDHUnder::Get(this)->CarOf(No, Car); ADHPerson* P = E.P.Get(); if (!W || !P) return; P->Mood = ADHPerson::Wait; P->GetCharacterMovement()->StopMovementImmediately(); P->GetCharacterMovement()->DisableMovement(); P->SetActorEnableCollision(false); P->AttachToActor(W, FAttachmentTransformRules::KeepWorldTransform); P->SetActorRelativeLocation(L * 100. + FVector(0, 0, P->bSitting ? 89. : 91.)); P->SetActorRelativeRotation(FRotator(0., Yw, 0.)); E.Train = No; E.Car = Car; E.St = -1;
}
void UDHBelow::Riders(int32 No)
{
	bRides[No] = true; static const int32 Num[] = { 5, 7, 9 }; static const double Seat[] = { -3.7, -1.9, 1.5, 3.3, -6.8, 6.9 }, Stand[] = { -4.4, 1., 4.2, -1.6 };
	for (int32 I = 0; I < Num[Lvl(this)]; I++) { const int32 Cr = I % (UDHUnder::Get(this)->Money(No) ? 3 : 4); const double Sd = FMath::RandBool() ? 1. : -1.; const bool bSit = I % 3 != 2; const FVector L(bSit ? Seat[(I * 5 + No) % 6] : Stand[(I + Cr) % 4], Sd * (bSit ? 1.10 : .55), .02); const int32 Lk = (Looks++ * 5 + 3) % 7; Todo.Add([this, No, Cr, L, bSit, Sd, Lk] { ADHPiece* W = UDHUnder::Get(this)->CarOf(No, Cr); if (!W || !bRides[No]) return; FRef E = Put(Lk, W->GetActorTransform().TransformPosition(L * 100.), 0.f, TEXT("ride"), -1, bSit ? TEXT("sit") : TEXT("")); Hold(*E, No, Cr, L, (Sd > 0.) == bSit ? -90.f : 90.f); if (!bSit) E->Work = 1.f; }); }
	if (CaseTo < 0 && CaseIn < 0 && CaseRest <= 0.f && FMath::FRand() < .30f) if (ADHPiece* W = UDHUnder::Get(this)->CarOf(No, 1))
	{
		CaseIn = No; Case = GetWorld()->SpawnActor<AActor>(); UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Case); Case->SetRootComponent(M); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_vinyl.P_vinyl"))); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->RegisterComponent(); Case->AttachToActor(W, FAttachmentTransformRules::KeepWorldTransform); Case->SetActorRelativeLocation(FVector(-700., 112., 60.)); Case->SetActorRelativeRotation(FRotator::ZeroRotator); Case->SetActorScale3D(FVector(.42, .12, .30));
	}
}
void UDHBelow::Empty(int32 No) { bRides[No] = false; for (const FRef& E : TArray<FRef>(All)) if (E->Train == No) Gone(E); if (CaseIn == No) { if (IsValid(Case)) Case->Destroy(); Case = nullptr; CaseIn = -1; } }
/** Doors open: some get out, some get in. */
void UDHBelow::Boarding()
{
	UDHUnder* U = UDHUnder::Get(this); for (int32 No = 0; No < 3; No++)
	{
		const UDHUnder::FTrain T = U->Now(No); if (T.Stop < 0) { At[No] = -1; continue; } if (!bRides[No] || !Props.Contains(T.Stop)) continue;
		auto Door = [&](const FVector& P, int32& Cr, FVector& L) { double Best = 1e9; for (int32 K = 0; K < (U->Money(No) ? 3 : 4); K++) if (const ADHPiece* W = U->CarOf(No, K)) for (double X : { -5.2, 0., 5.2 }) { const FVector Q(X * 100., 220., 2.); const double D = FVector::Dist2D(W->GetActorTransform().TransformPosition(Q), P); if (D < Best) { Best = D; Cr = K; L = Q; } } return Best; };
		if (T.Into > 1.6 && At[No] != T.Stop)
		{
			At[No] = T.Stop; TArray<FRef> Out, Into; for (const FRef& E : All) if (ADHPerson* P = E->P.Get()) { if (P->Mood != ADHPerson::Wait || E->Slide >= 0.f) continue; if (E->Train == No && E->Role == TEXT("ride")) Out.Add(E); else if (E->Train < 0 && E->St == T.Stop && E->Role == TEXT("wait") && !E->Path.Num() && !E->bRobbed && P->GetActorLocation().Z < -780.) Into.Add(E); } for (int32 I = Out.Num() - 1; I > 0; I--) Out.Swap(I, FMath::RandRange(0, I)); for (int32 I = Into.Num() - 1; I > 0; I--) Into.Swap(I, FMath::RandRange(0, I));
			for (int32 I = 0; I < FMath::Min(2, Out.Num()); I++) { FRef E = Out[I]; ADHPerson* P = E->P.Get(); int32 Cr = 0; FVector L; Door(P->GetActorLocation(), Cr, L); ADHPiece* W = U->CarOf(No, Cr); P->bSitting = false; Pose(*E, TEXT("")); E->Work = 0.f; P->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); E->A = P->GetActorLocation(); E->A.Z = W->GetActorLocation().Z + 93.; E->B = W->GetActorTransform().TransformPosition(L + FVector(0, 40., 91.)); E->Slide = 0.f; E->bIn = false; E->Train = -1; E->St = T.Stop; E->Mark = -1; }
			int32 Num = 0; for (const FRef& E : Into) { int32 Cr = 0; FVector L; if (Num >= 2 || Door(E->P->GetActorLocation(), Cr, L) > 1100.) continue; Num++; ADHPerson* P = E->P.Get(); if (P->bSitting) { P->bSitting = false; const FVector Q = P->GetActorLocation() + P->GetActorForwardVector() * 45. + FVector(0, 0, 4.); P->SetActorLocation(Q, false, nullptr, ETeleportType::TeleportPhysics); P->GetCharacterMovement()->SetMovementMode(MOVE_Walking); } Pose(*E, TEXT("")); E->Path = { U->CarOf(No, Cr)->GetActorTransform().TransformPosition(L + FVector(0, 40., 0.)) }; E->bIn = true; E->Mark = No; E->Car = Cr; E->Slow = 0.f; }
		}
		if (T.Into > 12.) for (const FRef& E : All) if (E->bIn && E->Mark == No && E->Slide < 0.f) { E->bIn = false; E->Path.Reset(); if (ADHPerson* P = E->P.Get()) if (P->Mood == ADHPerson::Go) P->Mood = ADHPerson::Wait; } // too late
	}
}

// ---- on their feet --------------------------------------------------------------------------------------------------------
void UDHBelow::Arrive(int32 St)
{
	FRef E = Put((Looks++ * 5 + 3) % 7, Spot(St, Foot + .4, Hall, 8.05), Yaw(St, -PI * .5), TEXT("wait"), St); const double G = Gates[FMath::RandRange(0, 3)], X = FMath::FRandRange(9., 26.) * (FMath::RandBool() ? 1. : -1.), Z = FMath::FRandRange(3.4, 4.9); E->Path = { Spot(St, -8.4, Hall, G), Spot(St, -5.6, Hall, G), Spot(St, -.9, Hall, 4.3), Spot(St, 7.5, Plat, 4.3), Spot(St, X < 7.5 ? 7.8 : X, Plat, X < 7.5 ? 2.3 : Z) }; if (X < 7.5) { E->Path.Add(Spot(St, FMath::Min(X, -12.), Plat, 2.3)); E->Path.Add(Spot(St, FMath::Min(X, -12.), Plat, Z)); } E->Work = -1.f;
}
void UDHBelow::Up(FRef E, int32 St)
{
	ADHPerson* P = E->P.Get(); if (!P) return; if (P->bSitting) { P->bSitting = false; P->SetActorLocation(P->GetActorLocation() + P->GetActorForwardVector() * 45. + FVector(0, 0, 4.), false, nullptr, ETeleportType::TeleportPhysics); P->GetCharacterMovement()->SetMovementMode(MOVE_Walking); } E->St = St; E->Role = E->Role == TEXT("dip") ? E->Role : FString(TEXT("up")); Pose(*E, TEXT("")); const double G = Gates[FMath::RandRange(0, 3)]; const double X = FVector::DotProduct(P->GetActorLocation() - Spot(St, 0., 0., 0.), (Spot(St, 1., 0., 0.) - Spot(St, 0., 0., 0.)).GetSafeNormal()) * .01; E->Path.Reset();
	if (P->GetActorLocation().Z < -700.) { if (X < 7.) { E->Path.Add(Spot(St, X, Plat, 2.3)); E->Path.Add(Spot(St, 8., Plat, 2.3)); } E->Path.Add(Spot(St, 8., Plat, 4.3)); E->Path.Add(Spot(St, -.9, Hall, 4.3)); } E->Path.Add(Spot(St, -5.6, Hall, G)); E->Path.Add(Spot(St, -8.4, Hall, G)); E->Path.Add(Spot(St, -15., Hall, 8.05)); E->Path.Add(Spot(St, -25., 0., 8.05)); E->Slow = 0.f;
}
void UDHBelow::There(FRef E)
{
	ADHPerson* P = E->P.Get(); if (!P) return; if (E->Role == TEXT("up") || (E->Role == TEXT("dip") && E->bOff)) { Went++; Gone(E); return; }
	if (E->bIn) { E->A = P->GetActorLocation(); const ADHPiece* W = UDHUnder::Get(this)->CarOf(E->Mark, E->Car); if (!W) return; E->B = W->GetActorTransform().TransformPosition(FVector(FMath::FRandRange(-60., 60.), 40., 93.) + FVector(W->GetActorTransform().InverseTransformPosition(E->A).X, 0., 0.)); E->Slide = 0.f; return; }
	if (E->Role == TEXT("dip")) return; if (E->Work < 0.f) { Came++; E->Work = 0.f; } P->SetActorRotation(FRotator(0., Yaw(E->St, FMath::FRandRange(-.5, .5)), 0.)); Pose(*E, FMath::RandBool() ? TEXT("Around") : TEXT(""));
}
void UDHBelow::One(FRef E, float Dt)
{
	ADHPerson* P = E->P.Get(); if (!P || P->bDeadNow) { All.Remove(E); return; } if (P->bPuppet) return; const FVector Me = ADHCity::Get(this)->Nick()->Where(), At0 = P->GetActorLocation(); const double Gap = FVector::Dist(Me, At0);
	if (E->Slide >= 0.f) // over the sill, in or out
	{
		E->Slide += Dt * 145.f / FMath::Max(60.f, float(FVector::Dist2D(E->A, E->B))); P->SetActorEnableCollision(false); P->GetCharacterMovement()->DisableMovement(); P->Remote = 1.4f; P->SetActorLocation(FMath::Lerp(E->A, E->B, double(FMath::Min(1.f, E->Slide))), false, nullptr, ETeleportType::TeleportPhysics); P->SetActorRotation(FMath::RInterpTo(P->GetActorRotation(), FRotator(0., (E->B - E->A).Rotation().Yaw, 0.), Dt, 8.f)); if (E->Slide < 1.f) return; E->Slide = -1.f; P->Remote = 0.f; if (E->bGate) { E->bGate = false; P->SetActorEnableCollision(true); P->GetCharacterMovement()->SetMovementMode(MOVE_Walking); if (E->Path.Num()) E->Path.RemoveAt(0); E->Slow = 0.f; return; }
		if (E->bIn) { const ADHPiece* W = UDHUnder::Get(this)->CarOf(E->Mark, E->Car); E->bIn = false; if (!W) { Gone(E); return; } const FVector L = W->GetActorTransform().InverseTransformPosition(P->GetActorLocation()) * .01; E->Role = TEXT("ride"); GotIn++; Hold(*E, E->Mark, E->Car, FVector(L.X, L.Y, .02), 90.f); E->Work = 1.f; } else { P->SetActorEnableCollision(true); P->GetCharacterMovement()->SetMovementMode(MOVE_Walking); GotOut++; Up(E, E->St); } return;
	}
	if (E->Train >= 0 && P->Mood != ADHPerson::Wait && P->GetAttachParentActor() && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed) // somebody hit them, or frightened them: they are on their own feet from here on
	{
		P->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); P->bSitting = false; Pose(*E, TEXT("")); E->Work = 0.f; if (P->Mood == ADHPerson::Down) { E->Train = -1; return; } P->SetActorEnableCollision(true); P->GetCharacterMovement()->SetMovementMode(MOVE_Walking); if (P->Mood == ADHPerson::Flee || P->Mood == ADHPerson::Walk) { if (Talk <= 0.f) { Talk = 7.f; Say(*E, TEXT("scared")); } }
	}
	if (E->Train >= 0 && P->Mood == ADHPerson::Fight) return;
	if (E->Train >= 0 && !P->GetAttachParentActor()) if (const ADHPiece* W = UDHUnder::Get(this)->CarOf(E->Train, E->Car)) { const FVector L = W->GetActorTransform().InverseTransformPosition(P->GetActorLocation()) * .01; if (FMath::Abs(L.X) > 8.3 || FMath::Abs(L.Y) > 1.6) { E->Train = -1; E->St = Station(P->GetActorLocation()); return; } Hold(*E, E->Train, E->Car, FVector(L.X, L.Y, .02), 90.f); }
	if (E->Train >= 0) { if (P->GetCharacterMovement()->MovementMode != MOVE_None) P->GetCharacterMovement()->DisableMovement(); if (!P->bSitting && E->Work > 0.f) { P->Body().FixR = FVector(.24, 1.86, .12); P->Body().FixL = FVector(0); P->Body().FixFist = .9f; P->Body().Fix = 1.f; } if (Gap < 320. && Talk <= 0.f && E->T <= 0.f) { Talk = 16.f; E->T = 60.f; Say(*E, TEXT("wait")); } E->T -= Dt; return; }
	if (P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed || P->Mood == ADHPerson::Grabbed || P->Mood == ADHPerson::Fight || P->Pause > 0.f) { P->bSitting = false; return; }
	if (P->Mood == ADHPerson::Flee || P->Mood == ADHPerson::Walk) // nothing down here for the street's legs to follow
	{
		P->Mood = ADHPerson::Wait; if (E->Role != TEXT("clerk") && E->St >= 0 && E->St < 5) { E->Role = TEXT("up"); Up(E, E->St); E->Speed = 3.6f; if (Talk <= 0.f) { Talk = 7.f; Say(*E, TEXT("scared")); } }
	}
	if (E->Path.Num())
	{
		const FVector To = E->Path[0]; if (FVector::Dist2D(To, At0) < 62. && FMath::Abs(To.Z + 91. - At0.Z) < 130.) { E->Path.RemoveAt(0); E->Slow = 0.f; if (E->Path.Num() && FMath::Abs(FVector::Dist(To, E->Path[0]) - 280.) < 2.) { E->bGate = true; E->A = At0; E->B = FVector(E->Path[0].X, E->Path[0].Y, At0.Z); E->Slide = 0.f; return; } /* through the turnstile */ if (!E->Path.Num()) { P->Mood = ADHPerson::Wait; There(E); } return; } if (P->Mood != ADHPerson::Go || !P->Goal.Equals(To, 5.)) P->GoTo(To, E->Speed);
		if (FVector::Dist2D(E->Was, At0) > 35.) { E->Was = At0; E->Slow = 0.f; } else E->Slow += Dt; if (E->Slow > 9.f && Gap > 1200.) { UE_LOG(LogTemp, Display, TEXT("BELOW %s stuck at %s on the way to %s"), *E->Role, *At0.ToCompactString(), *To.ToCompactString()); if (E->Role == TEXT("up") || E->bOff) { Gone(E); return; } E->Path.Reset(); P->Mood = ADHPerson::Wait; } return;
	}
	E->T -= Dt; if (E->Role == TEXT("preacher")) { if (Gap < 1500. && E->T <= 0.f) { E->T = FMath::FRandRange(10.f, 17.f); Say(*E, TEXT("preacher")); } }
	else if (E->Role == TEXT("busker"))
	{
		const double Beat = GetWorld()->GetTimeSeconds() * 2. * PI * 104. / 60.; P->Body().FixL = FVector(-.17, .80 + FMath::Max(0., FMath::Sin(Beat)) * .16, .50); P->Body().FixR = FVector(.17, .80 + FMath::Max(0., FMath::Sin(Beat + PI)) * .16, .50); P->Body().FixFist = .8f; P->Body().Fix = 1.f;
		Drum -= Dt; if (Drum <= 0.f && Gap < 3400.) { USoundBase* W = LoadObject<USoundBase>(nullptr, TEXT("/Game/Sound/under_drum.under_drum"), nullptr, LOAD_NoWarn | LOAD_Quiet); const float D = W ? W->GetDuration() : 0.f; Drum = D > .5f && D < 600.f ? D - .02f : 4.f; ADHCity::Get(this)->Sound(TEXT("under_drum"), At0, .55f); }
	}
	else if ((E->Role == TEXT("wait") || E->Role == TEXT("home") || E->Role == TEXT("trader") || E->Role == TEXT("clerk")) && Gap < 320. && Talk <= 0.f && E->T <= 0.f) { Talk = 16.f; E->T = 60.f; Say(*E, *E->Role); }
}

// ---- a hand in the wrong pocket -------------------------------------------------------------------------------------------
void UDHBelow::Dip(float Dt)
{
	DipT -= Dt; FRef D; for (const FRef& E : All) if (E->Role == TEXT("dip")) D = E; const ADHCity* C = ADHCity::Get(this);
	if (!D.IsValid())
	{
		if (DipT > 0.f) return; DipT = FMath::FRandRange(80.f, 170.f); const int32 St = Station(C->Nick()->Where()); if (St < 0 || St == 5 || C->Wanted > 0) return; TArray<FRef> Who; for (const FRef& E : All) if (E->St == St && E->Role == TEXT("wait") && !E->Path.Num() && E->P.IsValid() && !E->P->bSitting && E->P->Mood == ADHPerson::Wait && E->P->GetActorLocation().Z < -780.) Who.Add(E); if (!Who.Num()) return; FRef V = Who[FMath::RandRange(0, Who.Num() - 1)]; ADHPerson* P = V->P.Get();
		const FVector Ax = (Spot(St, 1., 0., 0.) - Spot(St, 0., 0., 0.)).GetSafeNormal(), L = P->GetActorLocation() - Spot(St, 0., 0., 0.); const double X = (L | Ax) * .01, Z = (L | FVector(-Ax.Y, Ax.X, 0.)) * .01; V->bRobbed = true; FRef E = Put(0, Spot(St, FMath::Clamp(X + (X > 7. || X < -14. ? 13. : -13.), -34., 34.), Plat, FMath::Clamp(Z, 2.4, 5.8)), Yaw(St, 0.), TEXT("dip"), St); E->Mark = V->Id; E->Path = { P->GetActorLocation() - FVector(0, 0, 91.) - P->GetActorForwardVector() * 62. + P->GetActorRightVector() * 25. }; return;
	}
	if (D->bOff || D->Path.Num() || !D->P.IsValid() || D->P->Mood != ADHPerson::Wait) return; FRef V; for (const FRef& E : All) if (E->Id == D->Mark) V = E; if (!V.IsValid() || !V->P.IsValid() || V->Path.Num() || FVector::Dist(V->P->GetActorLocation(), D->P->GetActorLocation()) > 250.) { Off(D); return; }
	D->Work += Dt; D->P->SetActorRotation(FMath::RInterpTo(D->P->GetActorRotation(), FRotator(0., (V->P->GetActorLocation() - D->P->GetActorLocation()).Rotation().Yaw, 0.), Dt, 6.f)); D->P->Body().FixR = FVector(.10, 1.02 + FMath::Sin(D->Work * 5.f) * .02, .52); D->P->Body().FixFist = .3f; D->P->Body().Fix = FMath::Min(1.f, D->Work); if (D->Work > 12.f) Off(D);
}
void UDHBelow::Off(FRef E) { E->bOff = true; for (const FRef& V : All) if (V->Id == E->Mark) { V->bRobbed = false; V->T = FMath::FRandRange(40.f, 120.f); } if (E->P.IsValid()) E->P->Body().Fix = 0.f; E->Speed = FMath::Max(E->Speed, 2.f); Up(E, E->St); }
void UDHBelow::DipPage(FRef E)
{
	ADHStory* Y = ADHStory::Get(this); FDHSheet Q; Q.Title = TEXT("A hand in the wrong pocket"); Q.Foot = TEXT("It isn't theirs. The pocket or the wallet"); Q.Cancel = [] {}; auto Pay = [this](int32 V, const TCHAR* W) { Sv(this)->Earn(V); Sv(this)->Keep(); ADHCity::Get(this)->Tell(W); };
	Q.Rows.Add({ TEXT("Grab the wrist"), TEXT(""), TEXT(""), true, [this, E, Pay] { if (E->bOff) return; Say(*E, TEXT("dip")); Pay(12, TEXT("They give you $12. It was in the wallet")); E->Speed = 3.8f; Off(E); } }); Q.Rows.Add({ TEXT("Ask for half"), TEXT(""), TEXT(""), true, [this, E, Pay] { if (E->bOff) return; Say(*E, TEXT("dip_half")); Pay(20, TEXT("$20, and you saw nothing")); Off(E); } }); Q.Rows.Add({ TEXT("Look at the posters"), TEXT(""), TEXT(""), true, [this, E] { if (!E->bOff) Off(E); } }); Y->Ask(Q);
}
void UDHBelow::Chess()
{
	FDHSheet Q; Q.Title = TEXT("Chess"); Q.Foot = TEXT("They have been sitting here for eleven years"); Q.Cancel = [] {}; for (int32 V : { 5, 20, 50 }) Q.Rows.Add({ FString::Printf(TEXT("Play for $%d"), V), TEXT(""), TEXT(""), Sv(this)->Cash >= V, [this, V] { const bool bWon = FMath::FRand() < .40f; Sv(this)->Earn(bWon ? V : -V); Sv(this)->Keep(); for (const FRef& E : All) if (E->Role == TEXT("chess")) Say(*E, bWon ? TEXT("chess_lose") : TEXT("chess_win")); ADHCity::Get(this)->Tell(FString(bWon ? TEXT("You win $") : TEXT("You lose $")) + FString::FromInt(V)); } }); ADHStory::Get(this)->Ask(Q);
}
void UDHBelow::TakeCase()
{
	if (CaseIn < 0) return; const int32 Now = Station(ADHCity::Get(this)->Nick()->Where()); int32 To = FMath::RandRange(0, 4); if (To == Now) To = (To + 1) % 5; if (IsValid(Case)) Case->Destroy(); Case = nullptr; CaseIn = -1; CaseTo = To; FDHSheet Q; Q.Title = TEXT("Somebody's briefcase"); Q.Foot = FString::Printf(TEXT("The tag says R. Hollis, and to ask at %s"), UDHUnder::Names[To]);
	auto Back = [this, To] { ADHCity::Get(this)->Tell(FString::Printf(TEXT("Hollis waits on the platform at %s"), UDHUnder::Names[To]), 6.f); if (Props.Contains(To)) Put(1, Spot(To, -6., Plat, 5.), Yaw(To, 0.), TEXT("hollis"), To, TEXT("Around")); }; Q.Cancel = Back; Q.Rows.Add({ TEXT("Take it back"), TEXT(""), TEXT(""), true, Back }); Q.Rows.Add({ TEXT("Force the locks"), TEXT(""), TEXT(""), true, [this] { CaseTo = -1; CaseRest = 900.f; Sv(this)->Earn(30); Sv(this)->Keep(); ADHCity::Get(this)->Tell(TEXT("$30, a sandwich, and a very sad letter")); } }); ADHStory::Get(this)->Ask(Q);
}
void UDHBelow::Offers(ADHNick* N, TArray<FDHOffer>& E)
{
	const FVector Me = N->Where(); if (N->Carrying() || Me.Z > -230.) return; if (IsValid(Case) && FVector::Dist(UDHUnder::Get(this)->Riding == CaseIn ? FDHOffer::Any(Case->GetActorLocation()) : FDHOffer::To(Case->GetActorLocation()), Me) < (UDHUnder::Get(this)->Riding == CaseIn ? 1100. : 190.)) E.Add({ TEXT("Pick up the briefcase"), 0.f, -1., [this] { TakeCase(); } }); if (UDHUnder::Get(this)->Riding >= 0) return;
	FRef B; double Best = 260.; for (const FRef& O : All) if (O->P.IsValid() && O->Train < 0 && O->P->Mood == ADHPerson::Wait && !O->Path.Num() && !O->bOff && (O->Role == TEXT("busker") || O->Role == TEXT("preacher") || O->Role == TEXT("chess") || O->Role == TEXT("trader") || O->Role == TEXT("dip") || O->Role == TEXT("hollis"))) { const double D = FVector::Dist(O->P->GetActorLocation(), Me); if (D < Best && (D < 210. || O->Role == TEXT("trader") || O->Role == TEXT("chess") || O->Role == TEXT("busker"))) { Best = D; B = O; } } if (!B.IsValid()) return; FDHOffer::To(B->P->GetActorLocation()); UDHState* S = Sv(this); const FString R = B->Role;
	if (R == TEXT("busker") || R == TEXT("preacher")) { const bool bP = R == TEXT("preacher"); E.Add({ bP ? TEXT("Give the preacher a dollar") : TEXT("Drop a dollar in the can"), 0.f, -1., [this, B, S, N, bP] { if (S->Cash < 1) { ADHCity::Get(this)->Tell(TEXT("Not enough money")); return; } S->Earn(-1); ADHCity::Get(this)->Sound(TEXT("under_click"), N->Where(), .4f, 1.7f); if (bP) N->Breath = FMath::Max(N->Breath, 45.f); Say(*B, bP ? TEXT("blessed") : TEXT("busker")); B->T = 20.f; } }); }
	else if (R == TEXT("chess")) E.Add({ TEXT("Play a game of chess for money"), 0.f, -1., [this, B] { Say(*B, TEXT("chess")); Chess(); } }); else if (R == TEXT("trader")) E.Add({ TEXT("See what is for sale"), 0.f, -1., [this, B] { Say(*B, TEXT("trader")); FDHGoods::Counter(this, TEXT("trader")); } }); else if (R == TEXT("dip")) E.Add({ TEXT("Say something about that hand"), 0.f, -2., [this, B] { DipPage(B); } });
	else if (R == TEXT("hollis")) E.Add({ TEXT("Hand over the briefcase"), 0.f, -2., [this, B, S] { Say(*B, TEXT("case")); S->Earn(65); S->Keep(); ADHCity::Get(this)->Tell(TEXT("$65 and a handshake")); CaseRest = 900.f; CaseTo = -1; Up(B, B->St); } });
}
FString UDHBelow::Count() const { TMap<FString, int32> N; int32 Sit = 0; for (const FRef& E : All) { N.FindOrAdd(E->Role)++; Sit += E->P.IsValid() && E->P->bSitting; } FString W; for (const auto& K : N) W += FString::Printf(TEXT("%s %d, "), *K.Key, K.Value); return FString::Printf(TEXT("%s%d of them sit; came %d, went up %d, got in %d, got out %d"), *W, Sit, Came, Went, GotIn, GotOut); }

void UDHBelow::Tick(float Dt)
{
	ADHTown* T = ADHTown::Get(this); ADHCity* C = ADHCity::Get(this); ADHNick* N = C ? C->Nick() : nullptr; UDHUnder* U = UDHUnder::Get(this); if (!T || !T->Ready() || !N || !U || !Sv(this)) return; Dt = FMath::Min(Dt, .1f); const FVector Me = N->Where(); CaseRest = FMath::Max(0.f, CaseRest - Dt); Talk -= Dt; const UDHNet* Nt = UDHNet::Get(this);
	if (!U->bBelow) for (const FRef& E : TArray<FRef>(All)) if (E->Train < 0 && E->St < 0 && !E->bIn) Gone(E);
	const bool bBelow = U->bBelow; for (int32 I = 0; I < 6; I++) { const double D = FVector::Dist2D(Spot(I, 0., 0., 4.), Me); const bool bHas = Props.Contains(I); if (!bHas && bBelow && D < 11000. && T->Loaded(Spot(I, 0., Plat, 4.)) && (!Nt || !Nt->bOn || Nt->Mine(Spot(I, 0., Plat, 4.)))) Settle(I); else if (bHas && (!bBelow || D > 14000.)) Leave(I); }
	for (int32 I = 0; I < 3; I++) { const ADHPiece* W = U->CarOf(I, 1); if (!W) continue; const double D = FVector::Dist2D(W->GetActorLocation(), Me); if (!bRides[I] && bBelow && !W->IsHidden() && W->bDone && D < 25000. && (!Nt || !Nt->bOn || Nt->bHost)) Riders(I); else if (bRides[I] && (!bBelow || D > 27000.)) Empty(I); }
	if (Todo.Num()) { const TFunction<void()> F = Todo[0]; Todo.RemoveAt(0); F(); } if (!All.Num()) return; for (const FRef& E : TArray<FRef>(All)) One(E, Dt); if (!bBelow) return; Boarding(); Dip(Dt);
	Fill -= Dt; if (Fill <= 0.f) { Fill = FMath::FRandRange(14.f, 26.f); const int32 St = Station(Me); static const int32 Num[] = { 3, 4, 6 }; int32 Wt = 0; for (const FRef& E : All) Wt += E->St == St && E->Role == TEXT("wait"); if (St >= 0 && St < 5 && Props.Contains(St) && Wt < Num[Lvl(this)]) Arrive(St); }
}
