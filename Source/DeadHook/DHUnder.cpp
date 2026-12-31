#include "DHUnder.h"
#include "DHBelow.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHStory.h"
#include "DHTown.h"
#include "DHState.h"
#include "DHNet.h"
#include "DHBus.h"
#include "DHBike.h"
#include "DHPerson.h"
#include "DHThing.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

const double UDHUnder::Stations[6] = { 200., 476., 712., 1012., 1400., 1545. }; const TCHAR* UDHUnder::Names[6] = { TEXT("Mercer St"), TEXT("Orchard Av"), TEXT("River Road"), TEXT("The Docks"), TEXT("Columbia Av"), TEXT("Clay St") };
static const double Top = 14., Acc = 1.3, Dwell = 15.; static const double X0 = 158., Z0 = 80., Z1 = 480., R0 = 40.;
UDHUnder* UDHUnder::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHUnder>() : nullptr; }
/** A place on the loop, in metres: X east, Y south. */
void UDHUnder::Track(double S, FVector& P, FVector& D)
{
	S = FMath::Fmod(FMath::Fmod(S, Loop) + Loop, Loop); double A;
	if (S < 316.) { P = FVector(-X0 + S, Z0 - R0, 0.); D = FVector(1, 0, 0); } else if (S < 378.832) { A = (S - 316.) / R0; P = FVector(X0 + R0 * FMath::Sin(A), Z0 - R0 * FMath::Cos(A), 0.); D = FVector(FMath::Cos(A), FMath::Sin(A), 0.); } else if (S < 778.832) { P = FVector(X0 + R0, Z0 + S - 378.832, 0.); D = FVector(0, 1, 0); } else if (S < 841.664) { A = (S - 778.832) / R0; P = FVector(X0 + R0 * FMath::Cos(A), Z1 + R0 * FMath::Sin(A), 0.); D = FVector(-FMath::Sin(A), FMath::Cos(A), 0.); }
	else if (S < 1157.664) { P = FVector(X0 - (S - 841.664), Z1 + R0, 0.); D = FVector(-1, 0, 0); } else if (S < 1220.496) { A = (S - 1157.664) / R0; P = FVector(-X0 - R0 * FMath::Sin(A), Z1 + R0 * FMath::Cos(A), 0.); D = FVector(-FMath::Cos(A), -FMath::Sin(A), 0.); } else if (S < 1620.496) { P = FVector(-X0 - R0, Z1 - (S - 1220.496), 0.); D = FVector(0, -1, 0); } else { A = (S - 1620.496) / R0; P = FVector(-X0 - R0 * FMath::Cos(A), Z0 - R0 * FMath::Sin(A), 0.); D = FVector(FMath::Sin(A), -FMath::Cos(A), 0.); }
}
FTransform UDHUnder::Rest(double S) { FVector A, B, D; Track(S - 5.5, A, D); Track(S + 5.5, B, D); return FTransform(FRotator(0., (B - A).Rotation().Yaw, 0.), ((A + B) * .5 + FVector(0, 0, -9.23)) * 100.); }
static double Run(double D) { return D / Top + Top / Acc; }
static double GapTo(int32 I) { return I < 4 ? UDHUnder::Stations[I + 1] - UDHUnder::Stations[I] : UDHUnder::Loop - UDHUnder::Stations[4] + UDHUnder::Stations[0]; }
double UDHUnder::Round() { double T = 0.; for (int32 I = 0; I < 5; I++) T += Dwell + Run(GapTo(I)); return T; }
void UDHUnder::Step(FTrain& T, double Time) const
{
	for (int32 I = 0; I < 5; I++) { if (Time < Dwell) { T.S = Stations[I]; T.Speed = 0.; T.Stop = I; T.Into = Time; T.Next = (I + 1) % 5; return; } Time -= Dwell; const double G = GapTo(I), All = Run(G); if (Time < All) { const double Ramp = Top / Acc; double D; if (Time < Ramp) { D = .5 * Acc * Time * Time; T.Speed = Acc * Time; } else if (Time > All - Ramp) { const double Q = All - Time; D = G - .5 * Acc * Q * Q; T.Speed = Acc * Q; } else { D = (Time - Ramp * .5) * Top; T.Speed = Top; } T.S = FMath::Fmod(Stations[I] + D, Loop); T.Stop = -1; T.Next = (I + 1) % 5; return; } Time -= All; }
}
UDHUnder::FTrain UDHUnder::Now(int32 No) const { FTrain T; const double R = Round(); Step(T, FMath::Fmod(FMath::Fmod(Clock - Trains[No].Late + No * R / 3., R) + R, R)); T.Speed *= Trains[No].Rate; return T; }
double UDHUnder::Due(int32 St) const { const double R = Round(); double At = 0., Best = 1e9; for (int32 I = 0; I < St; I++) At += Dwell + Run(GapTo(I)); for (int32 N = 0; N < 3; N++) { const double T = FMath::Fmod(Clock - Trains[N].Late + N * R / 3., R); Best = FMath::Min(Best, FMath::Fmod(At - T + R * 3., R)); } return Best; }
double UDHUnder::Far(double A, double B) { double D = FMath::Fmod(A - B, Loop); if (D > Loop * .5) D -= Loop; else if (D < -Loop * .5) D += Loop; return D; }
FVector2D UDHUnder::Find(const FVector& W)
{
	const double X = W.X * .01, Y = W.Y * .01; if (Y > Z0 && Y < Z1 && FMath::Abs(X) > X0) return X > 0. ? FVector2D(378.832 + Y - Z0, X0 + R0 - X) : FVector2D(1220.496 + Z1 - Y, X + X0 + R0);
	if (FMath::Abs(X) <= X0) return Y < (Z0 + Z1) * .5 ? FVector2D(X + X0, Y - (Z0 - R0)) : FVector2D(841.664 + X0 - X, Z1 + R0 - Y);
	const bool bE = X > 0., bN = Y < (Z0 + Z1) * .5; const double U = FMath::Abs(X) - X0, V = bN ? Z0 - Y : Y - Z1, R = FMath::Sqrt(U * U + V * V); const double A = bE == bN ? FMath::Atan2(U, V) : FMath::Atan2(V, U); // from where the corner begins
	return FVector2D((bE ? bN ? 316. : 778.832 : bN ? 1620.496 : 1157.664) + R0 * A, R0 - R);
}
double UDHUnder::CarAt(int32 No, int32 K) const { return K == 3 && Trains[No].Loose >= 0. ? Trains[No].Loose : FMath::Fmod(Now(No).S + (1.5 - K) * Pitch + Loop, Loop); }
static bool Within(const FVector& L) { return FMath::Abs(L.X) < 8.36 && FMath::Abs(L.Y) < 1.60 && L.Z > -.6 && L.Z < 2.5; }
FIntPoint UDHUnder::Holds(const FVector& Feet) const { if (Feet.Z > -600.) return FIntPoint(-1, -1); for (int32 I = 0; I < 3; I++) for (int32 K = 0; K < Trains[I].Car.Num(); K++) if (const ADHPiece* P = Trains[I].Car[K].Get()) if (!P->IsHidden() && Within(P->GetActorTransform().InverseTransformPosition(Feet) * .01)) return FIntPoint(I, K); return FIntPoint(-1, -1); }
bool UDHUnder::OnRails(const FVector& Feet) const { return Feet.Z < (Bed + .75) * 100. && Feet.Z > (Bed - 1.) * 100. && FMath::Abs(Find(Feet).Y) < 1.72; }
float& UDHUnder::Rest() const { return UDHState::Get(this)->Times.FindOrAdd(TEXT("money_rest"), 420.f); }

/** What one can touch of a car: floor, roof, walls, seats, and the doors, which are only there while they are shut. */
void UDHUnder::Build(int32 No, int32 K)
{
	FCars& A = Trains[No]; ADHPiece* P = A.Car[K].Get(); typedef TArray<TPair<FTransform, FVector>> FSolid; auto Bx = [](FSolid& B, double X, double Y, double Z, double Wd, double Hh, double Dp) { B.Emplace(FTransform(FVector(X + Wd * .5, Z + Dp * .5, Y + Hh * .5) * 100.), FVector(Wd, Dp, Hh) * 100.); };
	const bool bGold = K == 3 && A.bMoney; FSolid B, D; Bx(B, -8.36, -.4, -1.5, 16.72, .4, 3.07); Bx(B, -8., 2.2, -1.5, 16., .4, 3.); Bx(B, -8., 0., -1.5, 16., 2.3, .1); double X = -8.; for (double Dr : { -5.2, 0., 5.2, 99. }) { const double To = FMath::Min(8., Dr - .65); Bx(B, X, 0., 1.4, To - X, 2.3, .1); if (Dr < 90.) { Bx(B, Dr - .65, 1.98, 1.4, 1.3, .3, .1); Bx(D, Dr - .65, 0., 1.4, 1.3, 1.98, .1); X = Dr + .65; } }
	for (double E : { -1., 1. }) { const bool bShut = (E > 0. && K == 0) || (E < 0. && K == 3); if (bShut) Bx(B, E * 8. - .06, 0., -1.5, .12, 2.3, 3.); else { Bx(B, E * 8. - .06, 0., -1.5, .12, 2.3, 1.1); Bx(B, E * 8. - .06, 0., .4, .12, 2.3, 1.1); for (double Z : { -.55, .45 }) Bx(B, E * 8.18 - .18, 0., Z, .36, 1.2, .1); } }
	if (bGold) { for (double Sd : { -1., 1. }) Bx(B, -7.5, 0., Sd * 1.15 - .24, 6.2, 1.8, .48); Bx(B, 2.6, 0., -1.4, 1.4, .9, .7); Bx(B, 5., 0., -1.35, .9, 1., .8); FSolid Ht; Bx(Ht, 7.95, 0., -.4, .1, 1.95, .8); A.Hatch = UDHBoxes::Hang(P, Ht); } else for (double Sd : { -1., 1. }) { static const double Q[][2] = { { -4.35, 3.5 }, { .85, 3.5 }, { -7.7, 1.65 }, { 6.05, 1.65 } }; for (const auto& V : Q) Bx(B, V[0], 0., Sd * 1.16 - .25, V[1], .46, .5); }
	UDHBoxes::Hang(P, B); A.Shut[K] = UDHBoxes::Hang(P, D); A.Leaf[K][0] = A.Leaf[K][1] = nullptr; for (UStaticMeshComponent* M : P->Meshes) if (M && M->GetStaticMesh()) { const FString Nm = M->GetStaticMesh()->GetName(); if (Nm == TEXT("C_1596") || Nm == TEXT("C_1605")) A.Leaf[K][0] = M; else if (Nm == TEXT("C_1597") || Nm == TEXT("C_1606")) A.Leaf[K][1] = M; }
}
/** Hangs the yellow car on, or takes it off again. Only while nobody can see it. */
void UDHUnder::HangOn(int32 No, bool bOn)
{
	FCars& A = Trains[No]; A.Loose = -1.; A.bHatched = false; if (A.bMoney == bOn && !bOn) return; A.bMoney = bOn; if (A.Car.Num() < 4) return; if (ADHPiece* P = A.Car[3].Get()) P->Destroy(); ADHPiece* P = GetWorld()->SpawnActor<ADHPiece>(); P->Set = ADHTown::Get(this)->Find(bOn ? TEXT("train_gold") : TEXT("train3")); P->bSolid = true; P->SetActorTransform(Rest(CarAt(No, 3))); P->Show(false); A.Car[3] = P;
}
void UDHUnder::Yellow()
{
	const UDHNet* Nt = UDHNet::Get(this); const ADHStory* Y = ADHStory::Get(this); const bool bMay = !(Nt && Nt->bOn) && Y && Y->Night <= 0, bDue = bMay && Rest() <= 0.f; bool bAny = false; TArray<int32> Free;
	for (int32 I = 0; I < 3; I++) { FCars& A = Trains[I]; if (Heist.No == I) { bAny |= A.bMoney; continue; } if (!A.bLive && A.bMoney && (!bDue || A.Loose >= 0. || A.bHatched)) HangOn(I, false); bAny |= A.bMoney; if (!A.bLive && !A.bMoney) Free.Add(I); } if (bDue && !bAny && Free.Num()) HangOn(Free[FMath::RandRange(0, Free.Num() - 1)], true);
}

// ---- the driver ---------------------------------------------------------------------------------------------------------
/** Whoever could be standing on the rails. */
void UDHUnder::Bodies(TArray<AActor*>& Out) const
{
	ADHNick* N = ADHCity::Get(this)->Nick(); if (N->Car) Out.Add(N->Car.Get()); else if (!N->Busy()) Out.Add(N); for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->GetActorLocation().Z < -800. && !It->GetAttachParentActor() && It->Mood != ADHPerson::Held && It->Mood != ADHPerson::Stowed && It->Mood != ADHPerson::Ride && !It->bPuppet && !It->IsHidden()) Out.Add(*It);
}
static FVector FeetOf(const AActor* A) { if (const ADHPerson* P = Cast<ADHPerson>(A)) return P->Mood == ADHPerson::Down ? P->Lying() - FVector(0, 0, 10.) : P->GetActorLocation() - FVector(0, 0, 91.); if (const ADHCar* C = Cast<ADHCar>(A)) return C->OnGround(FVector(0)); return A->GetActorLocation() - FVector(0, 0, 93.); }
/** He looks ahead. He brakes for whoever is on the rails and leans on the horn, and he never drives into the train in front. */
void UDHUnder::Watch(int32 No, float Dt)
{
	FCars& A = Trains[No]; const FTrain Q = Now(No); double Room = 1e9; bool bBody = false; const double Nose = Q.S + Pitch * 2.; TArray<AActor*> L; Bodies(L); A.Horn -= Dt;
	for (const AActor* B : L) { const FVector Fe = FeetOf(B); if (!OnRails(Fe)) continue; const double G = Far(Find(Fe).X, Nose); if (G > -4. && G < 75. && G < Room) { Room = G; bBody = true; } }
	for (int32 O = 0; O < 3; O++) if (O != No) { const double G = FMath::Fmod(Now(O).S - Q.S + Loop, Loop) - Pitch * 4.; if (G < 60. && G < Room) { Room = G; bBody = false; } if (Trains[O].Loose >= 0.) { const double H = Far(Trains[O].Loose, Nose) - 9.; if (H > -4. && H < 75. && H < Room) { Room = H; bBody = false; } } }
	double Want = A.Late < .5 || Q.Stop >= 0 ? 1. : 1.12; if (Room < 75.)
	{
		const double Can = FMath::Sqrt(FMath::Max(0., 2. * 2.2 * (Room - 3.))), Full = FMath::Max(.1, Q.Speed / FMath::Max(.05, double(A.Rate))); if (Q.Stop < 0) Want = FMath::Clamp(Can / Full, 0., 1.); else if (Q.Into > Dwell - .2) Want = 0.;
		if (bBody && (Q.Speed > 1. || A.Rate < .2f) && A.Horn <= 0.f && A.bLive) { A.Horn = 3.2f; ADHCity::Get(this)->Sound(TEXT("under_horn"), A.Car[0].IsValid() ? A.Car[0]->GetActorLocation() : FVector(0), 1.6f); }
	}
	A.Rate = FMath::FInterpConstantTo(A.Rate, float(Want), Dt, Want < A.Rate ? .24f : .12f);
}
/** Hit all the same: out of the way and sore, never under it. */
void UDHUnder::Knock(int32 No, double Speed)
{
	FCars& A = Trains[No]; const ADHPiece* W = A.Car[0].Get(); if (Speed < .6 || !W) return; const FTransform X = W->GetActorTransform(); TArray<AActor*> L; Bodies(L); ADHNick* N = ADHCity::Get(this)->Nick();
	for (AActor* B : L)
	{
		const FVector Fe = FeetOf(B), Q = X.InverseTransformPosition(Fe) * .01; if (Q.X < 7.4 || Q.X > 9. + Speed * .05 || FMath::Abs(Q.Y) > 1.75 || Q.Z > .2 || Q.Z < -2.4) continue; A.Rate = FMath::Min(A.Rate, .5f); const FVector Sd = X.GetUnitAxis(EAxis::Y), Fw = X.GetUnitAxis(EAxis::X); FVector To = Fe + (Sd * (2.35 - Q.Y) + Fw * .8) * 100.; To.Z = Bed * 100. + 3.;
		if (B == N)
		{
			N->DropIt(); N->GetCharacterMovement()->StopMovementImmediately(); N->SetActorLocation(To + FVector(0, 0, 93.), false, nullptr, ETeleportType::TeleportPhysics); ADHCity* C = ADHCity::Get(this); C->Sound(*FString::Printf(TEXT("punch_%d"), FMath::RandRange(0, 5)), To, 1.f, .6f); N->Shake = 1.f; N->Kick(.2f, .25f, .3f); const float M = FMath::Min(FMath::Clamp(float(Speed) * 2.4f, 4.f, 26.f), FMath::Max(0.f, N->Hp - 6.f)); if (M > 0.f) N->Hurt(M, Sd); C->Tell(TEXT("The train knocks you against the wall"));
		}
		else if (ADHCar* V = Cast<ADHCar>(B)) { if (V->Hull && V->Hull->IsSimulatingPhysics()) V->Hull->SetPhysicsLinearVelocity((Sd * 3. + Fw * Speed * .5) * 100.); }
		else if (ADHPerson* P = Cast<ADHPerson>(B)) { if (P->Mood == ADHPerson::Down) { for (FBodyInstance* Bi : P->GetMesh()->Bodies) if (Bi && Bi->IsValidBodyInstance()) { FTransform T = Bi->GetUnrealWorldTransform(); T.AddToTranslation(To - Fe); Bi->SetBodyTransform(T, ETeleportType::TeleportPhysics); } } else { P->SetActorLocation(To + FVector(0, 0, 91.), false, nullptr, ETeleportType::TeleportPhysics); P->Stagger(1.5f, Sd); } }
	}
}
void UDHUnder::Doors(int32 No, const FTrain& Q, float Dt)
{
	FCars& A = Trains[No]; ADHCity* C = ADHCity::Get(this); const ADHNick* N = C->Nick(); float Want = Q.Stop >= 0 && Q.Into > 1. && Q.Into < Dwell - 2.4 ? 1.f : 0.f; const FVector Fe = N->Where() - FVector(0, 0, 93.);
	if (Want == 0.f && A.Open > .5f && Q.Stop >= 0) for (int32 K = 0; K < 4; K++) if (const ADHPiece* P = A.Car[K].Get()) { const FVector L = P->GetActorTransform().InverseTransformPosition(Fe) * .01; if (FMath::Abs(L.Y - 1.5) < .42 && L.Z > -.6 && L.Z < 1.5) for (double X : { -5.2, 0., 5.2 }) if (FMath::Abs(L.X - X) < .75) { Want = 1.f; } } if (Want == 1.f && Q.Into >= Dwell - 2.4) A.Late += Dt; // they wait for whoever stands in the door
	const float Was = A.Open; A.Open = FMath::FInterpConstantTo(A.Open, Want, Dt, 1.3f); auto At = [&](int32 K) { return A.Car[K].IsValid() ? A.Car[K]->GetActorLocation() + FVector(0, 0, 100.) : Fe; }; if (Want > 0.f && Was == 0.f) C->Sound(TEXT("under_doors"), At(1), .8f); else if (Want == 0.f && Was == 1.f) { C->Sound(TEXT("under_chime"), At(1), .7f); C->Sound(TEXT("under_doors"), At(2), .8f, .94f); }
	for (int32 K = 0; K < 4; K++) { const float Sh = A.bMoney && K == 3 ? 0.f : A.Open; for (int32 J = 0; J < 2; J++) if (UStaticMeshComponent* M = A.Leaf[K][J].Get()) { const FVector To((J ? 60. : -60.) * Sh, 0., 0.); if (!M->GetRelativeLocation().Equals(To, .1)) M->SetRelativeLocation(To); } if (UDHBoxes* B = A.Shut[K].Get()) { const ECollisionEnabled::Type E = Sh > .45f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics; if (B->GetCollisionEnabled() != E) B->SetCollisionEnabled(E); } }
}

// ---- the money --------------------------------------------------------------------------------------------------------
static FVector Shelf(int32 I) { return FVector(-1.9 - (I / 2) * 2.1, 0., 0.) * 100.; }
bool UDHUnder::Tunnel() const { const FTrain Q = Now(Heist.No); return Q.Stop < 0 && FMath::Abs(Far(CarAt(Heist.No, 3), Stations[Q.Next])) >= 62.; }
void UDHUnder::KickIn(int32 No)
{
	FCars& A = Trains[No]; ADHPiece* P = A.Car[3].Get(); ADHCity* C = ADHCity::Get(this); ADHStory* Y = ADHStory::Get(this); if (!P || A.bHatched) return; A.bHatched = true; if (UDHBoxes* B = A.Hatch.Get()) B->SetCollisionEnabled(ECollisionEnabled::NoCollision); for (UStaticMeshComponent* M : P->Meshes) if (M && M->GetStaticMesh()) { const FString Nm = M->GetStaticMesh()->GetName(); if (Nm == TEXT("C_1607")) M->SetRelativeRotation(FRotator(0., -109., 0.).Quaternion() * M->GetRelativeRotation().Quaternion()); else if (Nm == TEXT("C_1608")) M->SetVisibility(false); }
	C->Sound(TEXT("clank"), P->GetActorTransform().TransformPosition(FVector(800., 0., 100.)), 1.f, .6f); C->Nick()->Kick(-.05f, 0.f, 0.f); Heist = FHeist(); Heist.No = No; Heist.Stage = TEXT("guards"); static const TCHAR* L[] = { TEXT("It's nickels! You're robbing nickels!"), TEXT("Wrong car. Wrong car!"), TEXT("I count to three and then I count your teeth.") }; Y->Say(TEXT("GUARD"), L[FMath::RandRange(0, 2)]); if (C->Wanted < 1) Y->Hunt(1);
	bool bGun = FMath::RandBool(); for (const auto& W : Guards) if (ADHPerson* G = W.Get()) { G->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); G->SetActorEnableCollision(true); G->GetCharacterMovement()->SetMovementMode(MOVE_Walking); G->Hp = 95.f; G->Might = 1.3f; G->bFoe = true; G->bKeep = true; G->bArmed = bGun; bGun = false; G->Attack(C->Nick()); }
}
void UDHUnder::Grab() { if (Heist.No < 0) return; Heist.Took++; ADHCity* C = ADHCity::Get(this); C->Sound(TEXT("bodyfall_1"), C->Nick()->Where(), .5f, 1.4f); if (Heist.Took >= 6) Heist.Stage = TEXT("out"); }
void UDHUnder::Pin()
{
	if (Heist.No < 0 || Trains[Heist.No].Loose >= 0. || !Tunnel()) return; FCars& A = Trains[Heist.No]; ADHPiece* P = A.Car[3].Get(); if (!P) return; ADHCity* C = ADHCity::Get(this); ADHNick* N = C->Nick(); const double L = P->GetActorTransform().InverseTransformPosition(N->GetActorLocation()).X; Heist.Roll = float(Now(Heist.No).Speed); A.Loose = CarAt(Heist.No, 3); C->Sound(TEXT("clank"), P->GetActorTransform().TransformPosition(FVector(820., 0., 0.)), 1.3f, .5f); if (L < 820.) C->Tell(TEXT("The train goes on. The money doesn't")); else N->SetActorLocation(P->GetActorTransform().TransformPosition(FVector(720., 0., 95.)), false, nullptr, ETeleportType::TeleportPhysics);
}
void UDHUnder::Over(const TCHAR* Why)
{
	ADHStory* Y = ADHStory::Get(this); if (Why && *Why) Y->Tell(Why); Rest() = 1800.f; Heist = FHeist(); Y->Objective.Reset(); Y->Tip.Reset(); Y->bMarker = false; for (const auto& G : Guards) if (G.IsValid()) G->bKeep = false; Guards.Reset(); if (UDHState* S = UDHState::Get(this)) S->Keep();
}
void UDHUnder::Rob(float Dt)
{
	FHeist& H = Heist; ADHStory* Y = ADHStory::Get(this); ADHCity* C = ADHCity::Get(this); ADHNick* N = C->Nick(); if (H.No < 0) return; H.Age += Dt; FCars& A = Trains[H.No]; ADHPiece* P = A.Car.IsValidIndex(3) ? A.Car[3].Get() : nullptr; if (!P || N->Hp <= 0.f || Y->Busy()) { Over(TEXT("")); return; }
	if (A.Loose >= 0.) { H.Apart += Dt; H.Roll = FMath::Max(0.f, H.Roll - Dt * 1.5f); A.Loose = FMath::Fmod(A.Loose + H.Roll * Dt, Loop); } const FVector Me = N->Where(); auto Goal = [&](const FString& T, const FVector& At) { Y->Objective = T; Y->bMarker = !At.IsZero(); Y->Marker = At; };
	if (!bBelow) { if (!H.Took) { Over(TEXT("The money rides on without you")); return; } if (C->Wanted > 0) { Goal(FString::Printf(TEXT("Lose the police. You are carrying %d bags of tokens"), H.Took), FVector(0)); return; } const int32 Nb = H.Took; Over(TEXT("")); Y->Paid(Nb * 190, FString::Printf(TEXT("%d bags. It rings when you walk"), Nb)); return; }
	const FTransform X = P->GetActorTransform(); const FVector L = X.InverseTransformPosition(Me - FVector(0, 0, 93.)) * .01; const bool bIn = Within(L); const FTrain Q = Now(H.No); const double Gap = FVector::Dist(X.GetLocation(), Me) * .01; if (!H.Took && (Gap > 90. || (!bIn && A.Loose < 0. && Q.Stop < 0 && Gap > 20. && InCar != 2))) { Over(TEXT("The money rides on without you")); return; }
	int32 Up = 0; FVector Who(0); for (const auto& G : Guards) if (ADHPerson* W = G.Get()) if (W->Mood != ADHPerson::Down && W->Hp > 0.f) { Up++; Who = W->GetActorLocation(); if (W->Mood == ADHPerson::Wait || W->Mood == ADHPerson::Walk || W->Mood == ADHPerson::Flee) W->Attack(N); }
	auto Cop = [&](const FVector& At) { ADHPerson* W = ADHPerson::Make(this, At, (Me - At).Rotation().Yaw, 0, true); W->bCop = true; W->Mood = ADHPerson::Chase; W->Foe = N; }; // the police
	if (A.Loose < 0.) { if (Q.Stop >= 0 && H.Age > 4.f && !H.Met.Contains(Q.Stop) && bIn) { H.Met.Add(Q.Stop); Y->Hunt(H.Took || !Up ? 3 : 2); for (const FVector& V : { FVector(-300., 340., 95.), FVector(200., 300., 95.), FVector(1200., 340., 95.) }) Cop(X.TransformPosition(V)); } }
	else if (H.Apart > 50.f && H.Roll <= 0.f && !H.bSent) { H.bSent = true; Y->Hunt(2); double Bd = 1e9; for (int32 I = 0; I < 5; I++) if (FMath::Abs(Far(Stations[I], A.Loose)) < FMath::Abs(Bd)) Bd = Far(Stations[I], A.Loose); const double Nr = FMath::Clamp(Bd, -55., 55.); for (int32 I = 0; I < 2; I++) { FVector T, D; Track(A.Loose + Nr - I * 2. * FMath::Sign(Nr), T, D); T += FVector(-D.Y, D.X, 0.) * 2.5; Cop(T * 100. + FVector(0, 0, Bed * 100. + 95.)); } }
	if (H.Stage == TEXT("guards")) { Goal(TEXT("Deal with the guards"), Up ? Who : X.GetLocation()); if (!Up) H.Stage = TEXT("bags"); } else if (H.Stage == TEXT("bags")) Goal(FString::Printf(TEXT("Take the bags (%d of 6)"), H.Took), X.TransformPosition(Shelf(H.Took) + FVector(0, 0, 100.)));
	else { const double Sm = Find(Me).X; double Bd = 1e9; FVector Best(0); for (int32 I = 0; I < 5; I++) { const double D = FMath::Abs(Far(Sm, Stations[I])); if (D < Bd) { Bd = D; Best = UDHBelow::Spot(I, -15.9, -4., 8.05); } } if (const ADHBus* Bs = ADHBus::Get(this)) for (const auto& Ho : Bs->Holes) { const double D = FMath::Abs(Far(Sm, Find(Ho.Low).X)); if (D < Bd) { Bd = D; Best = Ho.Low; } } Goal(TEXT("Up to the street with it"), Best); }
	if (A.Loose < 0. && !N->Car && L.X > 6.3 && L.X < 9.4 && FMath::Abs(L.Y) < 1. && FMath::Abs(L.Z) < 1. && !Tunnel()) Y->Tip = TEXT("Not in a station. Wait for the tunnel"); else if (Y->Tip.StartsWith(TEXT("Not in a station"))) Y->Tip.Reset();
}

void UDHUnder::Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	if (N->Car || !bBelow) return; if (!N->Carrying()) if (UDHBelow* Bl = UDHBelow::Get(this)) Bl->Offers(N, E); const FVector Fe = N->GetActorLocation() - FVector(0, 0, 93.); const ADHStory* Y = ADHStory::Get(this);
	if (Heist.No < 0 && Riding >= 0 && InCar == 2 && Trains[Riding].bMoney && !Trains[Riding].bHatched && Trains[Riding].Loose < 0. && Y && !Y->Busy() && !N->Carrying()) if (const ADHPiece* P = CarOf(Riding, 2)) if (P->GetActorTransform().InverseTransformPosition(Fe).X < -640.) { const int32 No = Riding; F.Add({ TEXT("Kick the door of the money car in"), 0.f, -9., [this, No] { KickIn(No); } }); }
	if (Heist.No < 0 || N->Carrying()) return; const ADHPiece* P = CarOf(Heist.No, 3); if (!P) return; const FVector L = P->GetActorTransform().InverseTransformPosition(Fe) * .01; if (FMath::Abs(L.Y) > 1.6 || FMath::Abs(L.Z) > 1.2) return;
	if (Heist.Stage == TEXT("bags") && Heist.Took < 6 && FMath::Abs(L.X - Shelf(Heist.Took).X * .01) < 1.7) E.Add({ TEXT("Take a bag"), 1.9f, -9., [this] { Grab(); } }); else if (Heist.Stage != TEXT("out") && Trains[Heist.No].Loose < 0. && L.X > 6.3 && L.X < 9.4 && Tunnel()) E.Add({ TEXT("Pull the pin"), 2.6f, -8., [this] { Pin(); } });
}

/** Everybody who stands in a car goes where it goes. */
static void Carry(AActor* A, const FTransform& Was, const FTransform& Is)
{
	const FTransform To = A->GetActorTransform() * Was.Inverse() * Is; const float Tn = FMath::FindDeltaAngleDegrees(Was.Rotator().Yaw, Is.Rotator().Yaw);
	if (ADHPerson* P = Cast<ADHPerson>(A)) if (P->Mood == ADHPerson::Down) { for (FBodyInstance* Bi : P->GetMesh()->Bodies) if (Bi && Bi->IsValidBodyInstance()) Bi->SetBodyTransform(Bi->GetUnrealWorldTransform() * Was.Inverse() * Is, ETeleportType::TeleportPhysics); return; }
	A->SetActorLocationAndRotation(To.GetLocation(), To.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics); if (ADHNick* N = Cast<ADHNick>(A)) N->Turn(Tn); if (ACharacter* H = Cast<ACharacter>(A)) H->GetCharacterMovement()->SaveBaseLocation();
}
void UDHUnder::Tick(float Dt)
{
	ADHTown* T = ADHTown::Get(this); ADHCity* C = ADHCity::Get(this); ADHNick* N = C ? C->Nick() : nullptr; if (!T || !T->Ready() || !N) return; Clock += Dt; const FVector Me = N->Where(); const bool bWas = bBelow; bBelow = Me.Z < -230.; if (Rest() > 0.f && Heist.No < 0) Rest() -= Dt; const UDHNet* Nt = UDHNet::Get(this); const bool bNet = Nt && Nt->bOn;
	if (!bPut) { bool bNear = bBelow; for (int32 I = 0; I < 6 && !bNear; I++) { FVector P, D; Track(Stations[I], P, D); bNear = FVector2D(Me * .01 - P).Size() < 75.; } if (!bNear) return; bPut = true; for (int32 I = 0; I < 6; I++) T->Put(FString::Printf(TEXT("station%d"), I)); T->Put(TEXT("tunnels")); for (int32 I = 0; I < 3; I++) for (int32 K = 0; K < 4; K++) { ADHPiece* P = GetWorld()->SpawnActor<ADHPiece>(); P->Set = T->Find(K == 3 && Trains[I].bMoney ? FString(TEXT("train_gold")) : FString::Printf(TEXT("train%d"), K)); P->bSolid = true; P->Show(false); Trains[I].Car.Add(P); } }
	if (bWas != bBelow) T->bBelow = bBelow; Yellow(); Rob(Dt); Sign.Reset(); double Near = 1e9; TArray<AActor*> Loose1; if (bBelow) { if (!N->Busy()) Loose1.Add(N->Car ? static_cast<AActor*>(N->Car.Get()) : N); for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->GetActorLocation().Z < -400. && !It->GetAttachParentActor() && !It->bPuppet && It->Mood != ADHPerson::Held && It->Mood != ADHPerson::Stowed && It->Mood != ADHPerson::Ride) Loose1.Add(*It); for (TActorIterator<ADHBike> It(GetWorld()); It; ++It) if (It->GetActorLocation().Z < -400. && *It != N->Car) Loose1.Add(*It); for (TActorIterator<ADHThing> It(GetWorld()); It; ++It) if (It->GetActorLocation().Z < -400. && !It->bHeld && !It->GetAttachParentActor()) Loose1.Add(*It); }
	for (int32 I = 0; I < 3; I++)
	{
		FCars& A = Trains[I]; if (!bBelow || bNet) { A.Rate = 1.f; A.Late = FMath::FInterpConstantTo(float(A.Late), 0.f, Dt, 1.f); } else { Watch(I, Dt); A.Late += Dt * (1. - A.Rate); }
		const FTrain Q = Now(I); bool bLive = false; for (int32 K = 0; K < A.Car.Num(); K++) if (ADHPiece* P = A.Car[K].Get())
		{
			const FTransform X = Rest(CarAt(I, K)), Old = P->GetActorTransform(); const double Gp = FVector::Dist(X.GetLocation(), Me); const bool bShow = bBelow && Gp < 26000.; bLive |= bShow; if (P->Set && !P->bDone) { if (T->Fetch(*P->Set)) { P->Work(FPlatformTime::Seconds() + .002); if (P->bDone) { for (UStaticMeshComponent* M : P->Meshes) ADHTown::Along(M); Build(I, K); } } }
			if (!P->IsHidden() && bShow && FVector::Dist(X.GetLocation(), Old.GetLocation()) < 3000.) { TArray<AActor*> In1; for (AActor* B : Loose1) if (IsValid(B)) { const ADHPerson* Pn = Cast<ADHPerson>(B); const FVector Fe = B->IsA<ADHNick>() ? B->GetActorLocation() - FVector(0, 0, 93.) : Pn ? FeetOf(Pn) : B->GetActorLocation(); if (Within(Old.InverseTransformPosition(Fe) * .01)) In1.Add(B); } P->SetActorTransform(X); for (AActor* B : In1) { Carry(B, Old, X); Loose1.Remove(B); } } else P->SetActorTransform(X);
			if (P->IsHidden() == bShow) { P->Show(bShow); P->SetActorEnableCollision(bShow); } Near = FMath::Min(Near, Gp);
		}
		A.bLive = bLive; if (bLive) { Doors(I, Q, Dt); if (!bNet) Knock(I, Q.Speed); const bool bBr = Q.Stop < 0 && Q.Speed > .4 && (A.Rate < .92f || (FMath::Abs(Far(Stations[Q.Next], Q.S)) < 60. && Q.Speed < Top - .5)); if (bBr && !A.bBrakes && Near < 9000.) C->Sound(TEXT("under_brake"), A.Car[0].IsValid() ? A.Car[0]->GetActorLocation() : Me, .5f); A.bBrakes = bBr; }
		if (A.bMoney && !A.bHatched && Heist.No < 0 && A.Loose < 0.) { ADHPiece* P = A.Car[3].Get(); if (bLive && P && P->bDone && !Guards.Num()) for (int32 J = 0; J < 2; J++) { ADHPerson* G = ADHPerson::Make(this, P->GetActorTransform().TransformPosition(FVector(J ? -100. : 140., 0., 95.)), P->GetActorRotation().Yaw, 0, true); G->bCop = false; G->bKeep = true; G->Mood = ADHPerson::Wait; G->GetCharacterMovement()->DisableMovement(); G->SetActorEnableCollision(false); G->AttachToActor(P, FAttachmentTransformRules::KeepWorldTransform); G->SetActorRelativeLocation(FVector(J ? -100. : 140., 0., 93.)); G->SetActorRelativeRotation(FRotator(0., 0., 0.)); Guards.Add(G); } else if (!bLive && Guards.Num()) { for (const auto& G : Guards) if (G.IsValid()) G->Destroy(); Guards.Reset(); } }
		if (Q.Stop != A.Stop) { if (Q.Stop >= 0 && Riding == I) C->Tell(FString(Names[Q.Stop]) + TEXT(".  Next stop ") + Names[Q.Next]); A.Stop = Q.Stop; }
	}
	if (!bBelow) { Riding = -1; return; } const FIntPoint In = Holds((N->Car ? N->Car->GetActorLocation() : N->GetActorLocation() - FVector(0, 0, 93.))); Riding = In.X >= 0 && (In.Y < 3 || Trains[In.X].Loose < 0.) ? In.X : -1; InCar = In.Y;
	if (Riding >= 0) { const FTrain Q = Now(Riding); Sign = Q.Stop >= 0 ? FString(Names[Q.Stop]) : FString(TEXT("Next stop  ")) + Names[Q.Next]; } else for (int32 I = 0; I < 5; I++) { FVector P, D; Track(Stations[I], P, D); if (FVector2D(Me * .01 - P).Size() < 55.) { const int32 S = Due(I); Sign = FString::Printf(TEXT("%s    next train %d:%02d"), Names[I], S / 60, S % 60); } }
	Told -= Dt; if (Told <= 0.f && Near < 6000.) { Told = 2.6f; C->Sound(TEXT("under_roll"), Me + FVector(0, 0, -100.), Riding >= 0 ? .5f : .3f); }
}
