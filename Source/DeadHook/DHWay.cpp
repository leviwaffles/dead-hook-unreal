#include "DHWay.h"
#include "DHPerson.h"
#include "Components/PrimitiveComponent.h"
#include "DHTown.h"
#include "Engine/World.h"

static const double Cell = 45.; static const int32 Most = 3200, PerFrame = 70;
static FCollisionShape Man() { return FCollisionShape::MakeCapsule(33.f, 57.f); }
/** What stops a man on foot. People move, and doors that swing he opens himself. */
static FCollisionQueryParams Not(const ADHPerson* P)
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(DHWay), false, P); TArray<AActor*> A; P->GetAttachedActors(A, true, true); Q.AddIgnoredActors(A); if (ADHTown* T = ADHTown::Get(P)) for (ADHDoor* D : T->Doors) if (D && D->Kind != TEXT("roll")) Q.AddIgnoredActor(D); return Q;
}
static FCollisionResponseParams Solid() { FCollisionResponseParams R; R.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore); return R; }
static bool Ground(const ADHPerson* P, const FVector& At, const FCollisionQueryParams& Q, double& Z) { FHitResult H; if (!P->GetWorld()->LineTraceSingleByChannel(H, At + FVector(0, 0, 60.), At - FVector(0, 0, 110.), ECC_Pawn, Q, Solid())) return false; Z = H.ImpactPoint.Z; return true; }
static bool Reach(const ADHPerson* P, const FVector& A, const FVector& B, const FCollisionQueryParams& Q) { FHitResult H; return !P->GetWorld()->LineTraceSingleByChannel(H, A + FVector(0, 0, 75.), B + FVector(0, 0, 75.), ECC_Pawn, Q, Solid()) || !H.GetComponent() || H.GetComponent()->GetCollisionObjectType() != ECC_WorldStatic; }
bool FDHWay::Clear(const ADHPerson* P, const FVector& A, const FVector& B)
{
	const double L = FVector::Dist2D(A, B); if (L < 5.) return true; const FCollisionQueryParams Q = Not(P); FHitResult H; const FVector Up(0, 0, 98.);
	if (P->GetWorld()->SweepSingleByChannel(H, A + Up, B + Up, FQuat::Identity, ECC_Pawn, Man(), Q, Solid()) && !(L * (1. - H.Time) < 75. && Reach(P, FMath::Lerp(A, B, double(H.Time)), B, Q))) return false;
	for (double S = 120.; S < L - 60.; S += 150.) { double Z; if (!Ground(P, FMath::Lerp(A, B, S / L), Q, Z)) return false; } return true; // and there is ground to walk on
}
double FDHWay::Guess(const FIntPoint& C) const { const int32 X = FMath::Abs(Target.X - C.X), Y = FMath::Abs(Target.Y - C.Y); return FMath::Max(X, Y) + .414 * FMath::Min(X, Y); }
FVector FDHWay::Spot(const FIntPoint& C) const { const double* Z = Floor.Find(C); return FVector(Base.X + C.X * Cell, Base.Y + C.Y * Cell, Z ? *Z : Base.Z); }
bool FDHWay::Stand(const ADHPerson* P, const FIntPoint& C, double Z)
{
	if (const double* K = Floor.Find(C)) return *K > -1e8; const FCollisionQueryParams Q = Not(P); FVector S(Base.X + C.X * Cell, Base.Y + C.Y * Cell, Z); double F = -1e9; if (Ground(P, S, Q, F)) { S.Z = F + 98.; if (P->GetWorld()->OverlapBlockingTestByChannel(S, FQuat::Identity, ECC_Pawn, Man(), Q, Solid())) F = -1e9; } else F = -1e9; Floor.Add(C, F); return F > -1e8;
}
void FDHWay::Begin(ADHPerson* P, const FVector& To)
{
	Goal = To; State = Search; Corners.Reset(); Floor.Reset(); Cost.Reset(); Back.Reset(); Closed.Reset(); Heap.Reset(); Base = P->GetActorLocation() - FVector(0, 0, 91.); Target = FIntPoint(FMath::RoundToInt((To.X - Base.X) / Cell), FMath::RoundToInt((To.Y - Base.Y) / Cell)); const FIntPoint O(0, 0); Best = O; Cost.Add(O, 0.f); Floor.Add(O, Base.Z); Heap.HeapPush(FNode{ float(Guess(O)), O }, [](const FNode& A, const FNode& B) { return A.G < B.G; });
}
void FDHWay::Look(ADHPerson* P)
{
	static const FIntPoint Round[] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } }; const FCollisionQueryParams Q = Not(P); auto Less = [](const FNode& A, const FNode& B) { return A.G < B.G; };
	for (int32 I = 0; I < PerFrame; I++)
	{
		if (!Heap.Num() || Closed.Num() > Most) { if (Guess(FIntPoint(0, 0)) - Guess(Best) > 8.) { Trace(P, Best); return; } Lost++; State = None; Wait = 2.5f; return; } // as near as he can get, or nothing at all
		FNode N; Heap.HeapPop(N, Less); const FIntPoint C = N.C; if (Closed.Contains(C)) continue; Closed.Add(C); const double G = Guess(C); if (G < Guess(Best)) Best = C; if (G < 2.3 && FMath::Abs(Spot(C).Z - Goal.Z) < 170. && (G < .5 || Reach(P, Spot(C), Goal, Q))) { Trace(P, C); return; }
		for (const FIntPoint& S : Round)
		{
			const FIntPoint O = C + S; const double Z = Spot(C).Z; if (Closed.Contains(O) || FMath::Abs(O.X) > 90 || FMath::Abs(O.Y) > 90 || !Stand(P, O, Z) || FMath::Abs(Spot(O).Z - Z) > 45.) continue; const bool bDiag = S.X && S.Y; if (bDiag && !(Stand(P, C + FIntPoint(S.X, 0), Z) && Stand(P, C + FIntPoint(0, S.Y), Z))) continue;
			const float Far = Cost[C] + (bDiag ? 1.414f : 1.f); const float* Old = Cost.Find(O); if (!Old || Far < *Old) { Cost.Add(O, Far); Back.Add(O, C); Heap.HeapPush(FNode{ float(Far + Guess(O) * 1.05), O }, Less); }
		}
	}
}
void FDHWay::Trace(ADHPerson* P, FIntPoint C)
{
	TArray<FVector> All; while (C != FIntPoint(0, 0)) { All.Insert(Spot(C), 0); C = Back[C]; } Corners.Reset(); FVector From_ = Base; int32 I = 0;
	while (I < All.Num()) { int32 K = I; while (K + 1 < All.Num() && K - I < 40 && Clear(P, From_, All[K + 1])) K++; Corners.Add(All[K]); From_ = All[K]; I = K + 1; } State = Path; Wait = .25f; Found++;
}
FVector FDHWay::Next(ADHPerson* P, const FVector& To, float Dt)
{
	Wait -= Dt; const FVector At = P->GetActorLocation() - FVector(0, 0, 91.); if (State != Idle && FVector::Dist(Goal, To) > 130.) { const bool bKeep = State == Path && Corners.Num() > 1 && FVector::Dist(Goal, To) < 350.; if (!bKeep) Reset(); }
	switch (State)
	{
	case Idle: if (Wait <= 0.f) { Wait = .2f; if (!Clear(P, At, To)) Begin(P, To); } break;
	case Search: Look(P); return State == Path && Corners.Num() ? Corners[0] : State == Search ? At : To;
	case Path: while (Corners.Num() && FVector::Dist2D(Corners[0], At) < 32.) Corners.RemoveAt(0); if (Wait <= 0.f) { Wait = .25f; if (Clear(P, At, To)) Corners.Reset(); else if (Corners.Num() > 1 && Clear(P, At, Corners[1])) Corners.RemoveAt(0); } if (!Corners.Num()) { State = Idle; Wait = 0.f; return To; } return Corners[0];
	case None: if (Wait <= 0.f) State = Idle; break;
	}
	return To;
}
