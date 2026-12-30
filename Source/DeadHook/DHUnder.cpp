#include "DHUnder.h"
#include "DHBelow.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHStory.h"
#include "DHTown.h"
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
UDHUnder::FTrain UDHUnder::Now(int32 No) const { FTrain T; const double R = Round(); Step(T, FMath::Fmod(Clock + No * R / 3., R)); return T; }
double UDHUnder::Due(int32 St) const { const double R = Round(); double At = 0., Best = 1e9; for (int32 I = 0; I < St; I++) At += Dwell + Run(GapTo(I)); for (int32 N = 0; N < 3; N++) { const double T = FMath::Fmod(Clock + N * R / 3., R); Best = FMath::Min(Best, FMath::Fmod(At - T + R, R)); } return Best; }

void UDHUnder::Offers(ADHNick* N, TArray<FDHOffer>& E)
{
	if (N->Car || N->Carrying() || !bBelow) return; if (UDHBelow* Bl = UDHBelow::Get(this)) Bl->Offers(N, E); if (Riding >= 0) { const FTrain T = Now(Riding); if (T.Stop >= 0 && T.Into > 1.5 && T.Into < Dwell - 1.) E.Add({ FString(TEXT("Get off at ")) + Names[T.Stop], 0.f, 0., [this, N, T] { FVector P, D; Track(Stations[T.Stop] + (InCar * -16.7 + 25.05), P, D); const FVector In(-D.Y, D.X, 0.); Riding = -1; N->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); N->Put(FVector((P + In * 3.4).X * 100., (P + In * 3.4).Y * 100., -820.), D.Rotation().Yaw); } }); return; }
	for (int32 I = 0; I < 3; I++) { const FTrain T = Now(I); if (T.Stop < 0 || T.Into < 1. || T.Into > Dwell - 2.) continue; for (int32 C = 0; C < 4; C++) for (double O : { -5.2, 0., 5.2 }) { FVector P, D; Track(T.S + 25.05 - C * 16.7 + O, P, D); if (FVector2D(N->GetActorLocation() * .01 - P).Size() < 4.5 && N->GetActorLocation().Z < -600.) { E.Add({ TEXT("Board the train"), 0.f, 0., [this, N, I, C] { Riding = I; InCar = C; ADHPiece* W = Trains[I].Car.IsValidIndex(C) ? Trains[I].Car[C].Get() : nullptr; if (!W) { Riding = -1; return; } N->GetCharacterMovement()->DisableMovement(); N->SetActorEnableCollision(false); N->AttachToActor(W, FAttachmentTransformRules::KeepWorldTransform); N->SetActorRelativeLocation(FVector(260., 0., 91.)); N->SetActorRelativeRotation(FRotator(0., 180., 0.)); N->Face(W->GetActorRotation().Yaw + 180.f, -4.f); } }); return; } } }
}
void UDHUnder::Tick(float Dt)
{
	ADHTown* T = ADHTown::Get(this); ADHCity* C = ADHCity::Get(this); ADHNick* N = C ? C->Nick() : nullptr; if (!T || !T->Ready() || !N) return; Clock += Dt; const FVector Me = N->Where(); const bool bWas = bBelow; bBelow = Me.Z < -230.; Hit -= Dt;
	if (!bPut) { bool bNear = bBelow; for (int32 I = 0; I < 6 && !bNear; I++) { FVector P, D; Track(Stations[I], P, D); bNear = FVector2D(Me * .01 - P).Size() < 75.; } if (!bNear) return; bPut = true; for (int32 I = 0; I < 6; I++) T->Put(FString::Printf(TEXT("station%d"), I)); T->Put(TEXT("tunnels")); for (int32 I = 0; I < 3; I++) for (int32 K = 0; K < 4; K++) { const TSharedPtr<FDHSet> S = T->Find(FString::Printf(TEXT("train%d"), K)); ADHPiece* P = GetWorld()->SpawnActor<ADHPiece>(); P->Set = S; Trains[I].Car.Add(P); } }
	if (bWas != bBelow) T->bBelow = bBelow; Sign.Reset(); double Near = 1e9; for (int32 I = 0; I < 3; I++)
	{
		const FTrain Q = Now(I); for (int32 K = 0; K < Trains[I].Car.Num(); K++) if (ADHPiece* P = Trains[I].Car[K].Get()) { if (P->Set && !P->bDone) { if (!T->Fetch(*P->Set)) continue; P->Work(FPlatformTime::Seconds() + .002); if (P->bDone) for (UStaticMeshComponent* M : P->Meshes) ADHTown::Along(M); } const FTransform X = Rest(Q.S + 25.05 - K * 16.7); P->SetActorTransform(X); const bool bShow = bBelow && FVector::Dist2D(X.GetLocation(), Me) < 26000.; if (P->IsHidden() == bShow) P->Show(bShow); Near = FMath::Min(Near, FVector::Dist(X.GetLocation(), Me)); }
		if (Q.Stop != Trains[I].Stop) { if (bBelow && Q.Stop >= 0 && (Riding == I || Near < 5000.)) { FVector P, D; Track(Q.S, P, D); C->Sound(TEXT("under_doors"), P * 100. + FVector(0, 0, -800.), 1.f); if (Riding == I) C->Tell(FString(Names[Q.Stop]) + TEXT(".  Next stop ") + Names[Q.Next]); } Trains[I].Stop = Q.Stop; }
		if (bBelow && Riding < 0 && Q.Speed > 4. && Hit <= 0.f && Me.Z < -900.) for (int32 K = 0; K < 4; K++) { const FVector L = Rest(Q.S + 25.05 - K * 16.7).InverseTransformPosition(Me); if (FMath::Abs(L.X) < 850. && FMath::Abs(L.Y) < 165.) { Hit = 4.f; N->Hurt(200.f, FVector(1, 0, 0)); } }
	}
	if (!bBelow && Riding < 0) return; if (Riding >= 0) { const FTrain Q = Now(Riding); Sign = Q.Stop >= 0 ? FString(Names[Q.Stop]) : FString(TEXT("Next stop  ")) + Names[Q.Next]; if (N->Hp <= 0.f) Riding = -1; } else for (int32 I = 0; I < 5; I++) { FVector P, D; Track(Stations[I], P, D); if (FVector2D(Me * .01 - P).Size() < 55.) { const int32 S = Due(I); Sign = FString::Printf(TEXT("%s    next train %d:%02d"), Names[I], S / 60, S % 60); } }
	Told -= Dt; if (Told <= 0.f && Near < 6000.) { Told = 2.6f; C->Sound(TEXT("under_roll"), Me + FVector(0, 0, -100.), Riding >= 0 ? .5f : .3f); }
}
