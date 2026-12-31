#include "DHHaul.h"
#include "Components/SkeletalMeshComponent.h"
#include "DHBike.h"
#include "DHBin.h"
#include "DHThing.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHStory.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"

typedef FDHLimp L_; typedef TSharedPtr<FJsonObject> FObj;
static TArray<double> Nums(const FObj& D, const TCHAR* K) { TArray<double> R; const TArray<TSharedPtr<FJsonValue>>* A = nullptr; if (D && D->TryGetArrayField(K, A)) for (const auto& X : *A) { double Q = 0.; X->TryGetNumber(Q); R.Add(Q); } return R; }
static double Num1(const FObj& D, const TCHAR* K) { double V = 0.; if (D) D->TryGetNumberField(K, V); return V; }
static bool Lid(const FObj& D) { bool b = false; if (D) D->TryGetBoolField(TEXT("lid"), b); return b; }
struct FPart { FString Name, Kind; }; static TArray<FPart> PartsOf(const FObj& D) { TArray<FPart> R; const TArray<TSharedPtr<FJsonValue>>* A = nullptr; if (D && D->TryGetArrayField(TEXT("parts"), A)) for (const auto& X : *A) R.Add({ X->AsObject()->GetStringField(TEXT("name")), X->AsObject()->GetStringField(TEXT("kind")) }); return R; }

// ---- the body -----------------------------------------------------------------------------------------------------------------
static FVector Mesh_(const FVector& V) { return FVector(-V.X, -V.Z, V.Y); } static FVector Old_(const FVector& V) { return FVector(-V.X, V.Z, -V.Y); }
static FQuat Axes(const FVector& U, const FVector& F) { const FVector Q = Mesh_(U).GetSafeNormal(); FVector G = Mesh_(F); G -= Q * (Q | G); if (G.Size() < .01) G = Q ^ FVector(1, 0, 0); return FRotationMatrix::MakeFromZY(Q, G.GetSafeNormal()).ToQuat(); }
TArray<FTransform> FDHHaul::Bones(const FReferenceSkeleton& R, const FDHLimp& P, TArray<FTransform>* World)
{
	const TArray<FTransform>& Lc = R.GetRefBonePose(); const int32 M = Lc.Num(); TArray<FTransform> G0, G; G0.SetNum(M); G.SetNum(M); for (int32 I = 0; I < M; I++) { const int32 Pr = R.GetParentIndex(I); G0[I] = Pr < 0 ? Lc[I] : Lc[I] * G0[Pr]; }
	const FQuat Low = Axes(P.V[L_::Up], P.V[L_::Front]), High = Axes(P.V[L_::Spine], P.V[L_::Front]), Hd = Axes(P.V[L_::Head], P.V[L_::Front]); auto Ix = [&](const TCHAR* N) { return R.FindBoneIndex(FName(*(FString(TEXT("Bip01-")) + N))); }; TMap<int32, FQuat> Turn; auto Set = [&](const TCHAR* N, const FQuat& Q) { const int32 I = Ix(N); if (I >= 0) Turn.Add(I, Q); };
	Set(TEXT("Pelvis"), Low); Set(TEXT("Spine"), FQuat::Slerp(Low, High, .5)); Set(TEXT("Spine1"), High); Set(TEXT("Spine2"), High); Set(TEXT("Neck"), FQuat::Slerp(High, Hd, .5)); Set(TEXT("Head"), Hd);
	static const struct { const TCHAR* A; const TCHAR* B; const TCHAR* C; int32 U, F; bool bLeg; } Ls[] = { { TEXT("L-UpperArm"), TEXT("L-Forearm"), TEXT("L-Hand"), L_::Lu, L_::Lf, false }, { TEXT("R-UpperArm"), TEXT("R-Forearm"), TEXT("R-Hand"), L_::Ru, L_::Rf, false }, { TEXT("L-Thigh"), TEXT("L-Calf"), TEXT("L-Foot"), L_::Lt, L_::Lc, true }, { TEXT("R-Thigh"), TEXT("R-Calf"), TEXT("R-Foot"), L_::Rt, L_::Rc, true } };
	for (const auto& X : Ls) { const int32 A = Ix(X.A), B = Ix(X.B), C = Ix(X.C); if (A < 0 || B < 0 || C < 0) continue; const FQuat Q0 = X.bLeg ? Low : High; const FVector D0 = (G0[B].GetLocation() - G0[A].GetLocation()).GetSafeNormal(), D1 = (G0[C].GetLocation() - G0[B].GetLocation()).GetSafeNormal(); const FQuat Q1 = FQuat::FindBetweenNormals(Q0.RotateVector(D0), Mesh_(P.V[X.U]).GetSafeNormal()) * Q0, Q2 = FQuat::FindBetweenNormals(Q1.RotateVector(D1), Mesh_(P.V[X.F]).GetSafeNormal()) * Q1; Turn.Add(A, Q1); Turn.Add(B, Q2); }
	const int32 Pv = Ix(TEXT("Pelvis")); TArray<FTransform> Out; Out.SetNum(M);
	for (int32 I = 0; I < M; I++) { const int32 Pr = R.GetParentIndex(I); FTransform T = Pr < 0 ? Lc[I] : Lc[I] * G[Pr]; if (const FQuat* Q = Turn.Find(I)) T.SetRotation((*Q * G0[I].GetRotation()).GetNormalized()); if (I == Pv) T.SetLocation(Mesh_(P.Hip) * 100.); G[I] = T; Out[I] = Pr < 0 ? T : T.GetRelativeTransform(G[Pr]); }
	if (World) *World = MoveTemp(G); return Out;
}
/** The walls a body has to stay inside of: at the belt line and, with a T in front, under the roof. */
struct FBox3 { double X0, X1, Z0, Z1, Y0, Y1, Belt = 1e9, TX0 = 0., TX1 = 0., TZ0 = 0., TZ1 = 0.; void Straight() { TX0 = X0; TX1 = X1; TZ0 = Z0; TZ1 = Z1; } };
static FVector Within(const FVector& Q, double M, const FBox3& R)
{
	const double Y = FMath::Clamp(Q.Y, R.Y0 + M * .8, FMath::Max(R.Y0 + M * .8, R.Y1 - M)), Up = R.Belt < 1e8 ? FMath::Clamp((Y + M - R.Belt) / FMath::Max(.05, R.Y1 - R.Belt), 0., 1.) : 0.; const double X0 = FMath::Lerp(R.X0, R.TX0, Up), X1 = FMath::Lerp(R.X1, R.TX1, Up), Z0 = FMath::Lerp(R.Z0, R.TZ0, Up), Z1 = FMath::Lerp(R.Z1, R.TZ1, Up);
	return FVector(X1 - X0 > M * 2. ? FMath::Clamp(Q.X, X0 + M, X1 - M) : (X0 + X1) * .5, Y, Z1 - Z0 > M * 2. ? FMath::Clamp(Q.Z, Z0 + M, Z1 - M) : (Z0 + Z1) * .5);
}
struct FTip { FVector At; double M; int32 By; FVector From; };
static TArray<FTip> Tips(const FReferenceSkeleton& R, const FDHLimp& P)
{
	TArray<FTransform> G; FDHHaul::Bones(R, P, &G); auto O = [&](const TCHAR* N) { const int32 I = R.FindBoneIndex(FName(*(FString(TEXT("Bip01-")) + N))); return I < 0 ? P.Hip : Old_(G[I].GetLocation()) * .01; }; const FVector Hd = O(TEXT("Head")); TArray<FTip> T = { { P.Hip, .13, -1, P.Hip }, { O(TEXT("Spine2")), .14, L_::Spine, P.Hip }, { Hd + P.V[L_::Head].GetSafeNormal() * .17, .08, L_::Head, Hd }, { Hd, .10, L_::Spine, P.Hip } };
	static const struct { const TCHAR* A; const TCHAR* B; int32 K; double More, M; } Ls[] = { { TEXT("L-UpperArm"), TEXT("L-Forearm"), L_::Lu, 0., .06 }, { TEXT("L-Forearm"), TEXT("L-Hand"), L_::Lf, .13, .06 }, { TEXT("R-UpperArm"), TEXT("R-Forearm"), L_::Ru, 0., .06 }, { TEXT("R-Forearm"), TEXT("R-Hand"), L_::Rf, .13, .06 }, { TEXT("L-Thigh"), TEXT("L-Calf"), L_::Lt, 0., .06 }, { TEXT("L-Calf"), TEXT("L-Foot"), L_::Lc, .05, .09 }, { TEXT("R-Thigh"), TEXT("R-Calf"), L_::Rt, 0., .06 }, { TEXT("R-Calf"), TEXT("R-Foot"), L_::Rc, .05, .09 } };
	for (const auto& X : Ls) { const FVector A = O(X.A), B = O(X.B); T.Add({ A + P.V[X.K].GetSafeNormal() * ((B - A).Size() + X.More), X.M, X.K, A }); } return T;
}
/** The same pose moved and folded up until all of it is inside. */
static FDHLimp Fit(const FReferenceSkeleton& Sk, const FDHLimp& In, const FBox3& R)
{
	FDHLimp P = In, Best = In; double Least = 1e9;
	for (int32 Go = 0; Go < 14; Go++)
	{
		FVector Lo(0), Hi(0); const TArray<FTip> T = Tips(Sk, P); double Over = 0.; for (const FTip& X : T) { const FVector D = Within(X.At, X.M, R) - X.At; Lo = Lo.ComponentMin(D); Hi = Hi.ComponentMax(D); Over = FMath::Max(Over, D.Size()); } if (Over < Least) { Least = Over; Best = P; } if (Over < .015) break; if (Go % 2 == 0) { P.Hip += Lo + Hi; continue; }
		for (const FTip& X : T)
		{
			if (X.By < 0) continue; const FVector D = Within(X.At, X.M, R) - X.At; if (D.Size() < .01) continue; const FVector Arm = X.At - X.From; FVector To = Arm + D * 1.25;
			if (To.Size() < Arm.Size() * .6) { FVector Sd = (Within(X.From + FVector(0, 0, 9), 0., R) + Within(X.From - FVector(0, 0, 9), 0., R)) * .5 - X.From; if (FMath::Abs(Sd.Z) < .05) Sd = (Within(X.From + FVector(9, 0, 0), 0., R) + Within(X.From - FVector(9, 0, 0), 0., R)) * .5 - X.From; To += (Sd + FVector(.01, .02, .01)).GetSafeNormal() * Arm.Size() * .7; } // it has to go somewhere: along the wall
			P.V[X.By] = To.GetSafeNormal(); if (X.By == L_::Spine) P.V[L_::Up] = FMath::Lerp(P.V[L_::Up].GetSafeNormal(), To.GetSafeNormal(), .5);
		}
	}
	FDHHaul::Juts = Least; return Best;
}
double FDHHaul::Juts = 0.;
static FDHLimp Make(const FVector& Hip, std::initializer_list<FVector> L) { FDHLimp P; P.Hip = Hip; int32 I = 0; for (const FVector& X : L) P.V[I++] = X; return P; }
static FDHLimp PoseAt(const FDHHaul::FPlace& E, int32 No)
{
	FDHLimp P; const FVector& H = E.Hip;
	if (E.How == FDHHaul::Flat || E.How == FDHHaul::Well)
	{
		P = Make(H, { { 0, 0, -1 }, { 0, 1, 0 }, { 0, .03, -1 }, { .10, .02, -1 }, { -.42, -.06, .9 }, { -.10, .02, 1 }, { .50, -.06, .86 }, { .22, .02, 1 }, { -.14, .02, 1 }, { -.10, -.03, 1 }, { .20, .10, 1 }, { .02, -.12, 1 } });
		if (No % 3 == 1) { P.V[L_::Ru] = { .40, .05, .9 }; P.V[L_::Rf] = { -.80, .30, .52 }; P.V[L_::Head] = { -.22, .02, -1 }; } else if (No % 3 == 2) { P.V[L_::Lu] = { -.9, -.05, .2 }; P.V[L_::Lf] = { -.35, .03, -.9 }; }
		if (E.bTight || E.How == FDHHaul::Well) { P.V[L_::Lt] = { -.22, .72, .66 }; P.V[L_::Lc] = { -.06, -.86, .50 }; P.V[L_::Rt] = { .30, .66, .70 }; P.V[L_::Rc] = { .10, -.80, .60 }; }
	}
	else if (E.How == FDHHaul::Curl) { const double W = No % 2 ? -.08 : .10; P = Make(H, { { 1, .02, .10 }, { -.10, .30 + W, 1 }, { .93, .05, .30 }, { .72, -.05, .62 }, { -.35, -.10, .90 }, { .62, .02, .60 }, { -.55, .22, .72 }, { -.15, -.30, .85 }, { .42, .06, .90 }, { -.92, -.04, -.30 }, { .22, .20 + W, .95 }, { -.90, -.16, -.36 } }); }
	else if (E.How == FDHHaul::Slump)
	{
		auto B = [&](const FVector& X, const FVector& Y) { return FMath::Lerp(X, Y, E.Low); };
		if (No % 2 == 0) P = Make(H, { { .04, .96, .26 }, { 0, .26, -.96 }, B({ .10, .97, .18 }, { -.44, .78, .12 }), B({ .40, .78, -.46 }, { -.72, .36, -.55 }), { -.24, -.92, -.20 }, { .22, -.40, -.88 }, { .20, -.95, -.14 }, { -.10, -.62, -.78 }, { -.18, .05, -1 }, { -.02, -.92, -.32 }, { .18, .03, -1 }, { .05, -.94, -.26 } });
		else P = Make(H, { { .05, .86, -.50 }, { 0, -.50, -.86 }, B({ .16, .66, -.72 }, { .12, .30, -.95 }), B({ .30, -.10, -.94 }, { .20, -.62, -.76 }), { -.22, -.96, -.16 }, { .10, -.92, -.36 }, { .16, -.97, -.10 }, { -.06, -.96, -.26 }, { -.30, -.02, -.95 }, { -.06, -.96, -.20 }, { .26, -.04, -.96 }, { .05, -.97, -.16 } });
	}
	else { P = Make(H, { { -1, .06, 0 }, { 0, 1, -.25 }, { -.98, .12, .05 }, { -.90, .32, -.10 }, { .75, -.10, -.55 }, { .70, .12, -.30 }, { .62, -.05, .20 }, { .55, .45, -.60 }, { .62, .42, -.62 }, { .10, -.92, -.30 }, { .80, .52, -.20 }, { .12, -.95, -.12 } }); if (No % 2) P.V[L_::Head] = { -.92, .05, -.38 }; }
	if (E.bFlip) { for (FVector& X : P.V) X.X = -X.X; for (int32 I : { L_::Lu, L_::Lf, L_::Lt, L_::Lc }) Swap(P.V[I], P.V[I + 2]); } // the other way round on the seat, still facing forward
	if (const FVector Lt = P.V[L_::Up] ^ P.V[L_::Front]; FMath::Abs(Lt.X) > .7 * Lt.Size() && ((P.V[L_::Lu] - P.V[L_::Ru] + P.V[L_::Lt] - P.V[L_::Rt]) | Lt) < 0.) for (int32 I = L_::Lu; I < L_::Num; I++) P.V[I].X = -P.V[I].X; // the left arm is on the left
	const double S = FMath::Sin(E.Yaw), Cs = FMath::Cos(E.Yaw); for (FVector& X : P.V) X = FVector(X.X * Cs + X.Z * S, X.Y, -X.X * S + X.Z * Cs); return P;
}

// ---- the room -----------------------------------------------------------------------------------------------------------------
/** Half the width, the floor, the front and back end, and how high it can be filled. */
static TArray<double> BoxOf(const FObj& D, const FString& W)
{
	if (W == TEXT("bed")) { const TArray<double> B = Nums(D, TEXT("bed")); return { B[2], B[3], B[0], B[1], 1.45 }; }
	const TArray<double> H = Nums(D, TEXT("hold")), Cg = Nums(D, TEXT("cargo")); return { H[0], H[1], H[2], H[3], Lid(D) ? Num1(D, TEXT("belt")) - H[1] : Cg.Num() ? Cg[4] - H[1] - .12 : (Num1(D, TEXT("height")) - H[1]) * .80 };
}
static bool Has(const FObj& D, const FString& W) { return D && (W == TEXT("bed") ? Nums(D, TEXT("bed")).Num() > 3 : W == TEXT("back") ? Nums(D, TEXT("bed")).Num() < 4 && Nums(D, TEXT("hold")).Num() > 3 : W == TEXT("seat") ? Nums(D, TEXT("bench")).Num() > 1 : Nums(D, TEXT("passenger")).Num() > 2 && PartsOf(D).ContainsByPredicate([](const FPart& P) { return P.Name == TEXT("door_f"); })); }
static void Heap(const TArray<double>& B, bool bHatch, TArray<FDHHaul::FPlace>& Out);
TArray<FDHHaul::FPlace> FDHHaul::Places(const ADHCar* C, const FString& W)
{
	TArray<FPlace> Out; const FObj D = C && !C->IsBike() && C->Kind != TEXT("basebus") && C->Kind != TEXT("citybus") ? ADHCar::Data(C->Kind) : nullptr; if (!Has(D, W)) return Out; const double Tall = Num1(D, TEXT("height")); const TArray<double> S = Nums(D, TEXT("passenger")); auto Add = [&](EHow H, const FVector& Hip, double Yaw = 0., bool bFlip = false, bool bTight = false, double Low = 0.) { FPlace P; P.How = H; P.Hip = Hip; P.Yaw = Yaw; P.bFlip = bFlip; P.bTight = bTight; P.Low = Low; Out.Add(P); };
	if (W == TEXT("seat"))
	{
		const TArray<double> B = Nums(D, TEXT("bench")); const double Ledge = B[1] - .26; if (Ledge - S[2] > .50) for (int32 I = 0; I < 2; I++) Add(Well, FVector(I ? -.10 : .10, Num1(D, TEXT("rock")) + .26 + I * .19, Ledge - .12), I ? -UE_DOUBLE_HALF_PI : UE_DOUBLE_HALF_PI); // room for their feet: two go down there first
		const int32 M = FMath::Clamp(int32((Tall - B[0] - .20) / .19), 2, 5); for (int32 I = 0; I < M; I++) Add(OnSeat, FVector(I % 2 ? -.12 : .12, B[0] + .13 + I * .19, B[1] + (I % 2 ? .03 : -.02)), 0., I % 2 == 1); return Out;
	}
	if (W == TEXT("front")) { const double X = FMath::Abs(S[0]), Low = FMath::Clamp((.98 - Tall + S[1]) / .18, 0., 1.6); Add(Slump, FVector(X, S[1] + .10, S[2] + .06), 0., false, false, Low); if (Tall >= 1.27) Add(Slump, FVector(X + .02, S[1] + .27 - .03 * Low, S[2] - .12 + .12 * Low), 0., false, false, Low); return Out; }
	Heap(BoxOf(D, W), W == TEXT("back") && !Lid(D), Out); return Out;
}
/** Places on a floor of that size, layer on layer. */
static void Heap(const TArray<double>& B, bool bHatch, TArray<FDHHaul::FPlace>& Out)
{
	const double Hw = B[0], Lg = B[3] - B[2]; int32 Lay = FMath::Clamp(int32(B[4] / .23), 1, 12); auto Add = [&](FDHHaul::EHow H, const FVector& Hip, double Yaw = 0., bool bFlip = false, bool bTight = false) { FDHHaul::FPlace P; P.How = H; P.Hip = Hip; P.Yaw = Yaw; P.bFlip = bFlip; P.bTight = bTight; Out.Add(P); };
	if (Lg > 1.55) // stretched out, side by side
	{
		const int32 Rows = FMath::Max(1, int32(Lg / 1.72)), Wide = FMath::Clamp(int32((Hw * 2. + .12) / .52), 1, 4); for (int32 Y = 0; Y < Lay; Y++) { const int32 Cols = Y % 2 == 0 || Wide == 1 ? Wide : Wide - 1; for (int32 R = 0; R < Rows; R++) for (int32 K = 0; K < Cols; K++) Add(FDHHaul::Flat, FVector((K - (Cols - 1) * .5) * FMath::Min(.56, (Hw * 2. - .46) / FMath::Max(1., Wide - 1.)), B[1] + .12 + Y * .23, B[2] + Lg * (R + .5) / Rows + (Y % 2 ? -.02 : .02)), (Y + K) % 2 ? UE_DOUBLE_PI : 0., false, Lg / Rows < 1.95); } return;
	}
	const int32 Cols = FMath::Max(1, int32((Lg + .12) / .56)); if (bHatch && Lg < .75) Lay = 1; // curled up, across; a small hatch takes one, under the glass
	for (int32 Y = 0; Y < Lay; Y++) for (int32 K = 0; K < Cols; K++) { const bool bTurn = (Y + K) % 2 == 1; const double Z = FMath::Min(B[2] + Lg * (K + .5) / Cols, bTurn ? B[3] : B[3] - .44); Add(FDHHaul::Curl, FVector((bTurn ? .36 : -.36) * FMath::Min(1., Hw / .52), B[1] + .15 + Y * .23, Z + (bTurn ? .14 : -.14)), bTurn ? UE_DOUBLE_PI : 0.); }
}
static TArray<double> BoxOf(const ADHBin* B) { return B->bWagon ? TArray<double>{ ADHBin::Hw - .03, ADHBin::Deck, -ADHBin::Hl + .02, ADHBin::Hl - .02, 1.2 } : TArray<double>{ .50, .82, -1., 1., .55 }; }
/** Whether a thing is in the way of somebody in that place. */
static bool Taken(const FDHHaul::FPlace& E, const TArray<ADHThing*>& Th) { const FVector2D R = E.How == FDHHaul::Curl ? FVector2D(.62, .26) : FVector2D(.24, .88), O(E.How == FDHHaul::Curl ? 0. : E.Hip.X, E.Hip.Z); for (const ADHThing* T : Th) if (T->Lay.Y > E.Hip.Y - .06 && FMath::Abs(T->Lay.X - O.X) < (T->Foot.X + R.X) * .8 && FMath::Abs(T->Lay.Z - O.Y) < (T->Foot.Y + R.Y) * .8) return true; return false; }
static TArray<ADHThing*> ThingsIn(const ADHCar* C) { TArray<ADHThing*> R; for (TActorIterator<ADHThing> It(C->GetWorld()); It; ++It) if (It->LiesIn == C && It->bPlaced) R.Add(*It); return R; }
static FBox3 RoomOf(const FObj& D, const FString& W)
{
	FBox3 R; const double Belt = Num1(D, TEXT("belt")), Roof = Num1(D, TEXT("height")) - .08; const TArray<double> Gl = Nums(D, TEXT("glass_half")), Rf = Nums(D, TEXT("roof")), S = Nums(D, TEXT("passenger")), Cg = Nums(D, TEXT("cargo")); const double Low = (Gl.Num() > 1 ? Gl[0] : .8) - .07, Top = (Gl.Num() > 1 ? Gl[1] : .7) - .06, Back = Rf.Num() > 1 ? Rf[1] : 9.;
	if (W == TEXT("bed") || W == TEXT("back"))
	{
		TArray<double> B = BoxOf(D, W); if (W == TEXT("back") && !Cg.Num()) { B[0] = FMath::Max(B[0], Num1(D, TEXT("half_width")) - .15); if (B[3] - B[2] < .8) B[2] -= .30; } R.X0 = -B[0]; R.X1 = B[0]; R.Z0 = B[2]; R.Z1 = B[3]; R.Y0 = B[1]; R.Straight();
		R.Y1 = W == TEXT("bed") ? 9. : Cg.Num() ? Cg[4] - .12 : Lid(D) ? Belt + .01 : Roof; if (W == TEXT("back") && !Cg.Num() && !Lid(D)) { R.Belt = Belt; R.TX0 = -FMath::Min(B[0], Top); R.TX1 = -R.TX0; R.TZ1 = FMath::Min(B[3], Back - .05); } return R;
	}
	R.Y0 = Num1(D, TEXT("rock")) + .10; R.Y1 = Roof; R.Belt = Belt;
	if (W == TEXT("seat")) { const double Bk = Nums(D, TEXT("bench"))[1] + .36; R.X0 = -Low; R.X1 = Low; R.Z0 = S[2] + .22; R.Z1 = Bk; R.Straight(); R.TX0 = -Top; R.TX1 = Top; R.TZ1 = FMath::Min(Bk, Back + .05); return R; }
	const TArray<double> Ws = Nums(D, TEXT("windshield")); const double Dash = FMath::Max(S[2] - 1.05, (Ws.Num() ? Ws[0] : -9.) + .10); R.X0 = -.24; R.X1 = Low; R.Z0 = Dash; R.Z1 = S[2] + .42; R.Straight(); R.TX1 = Top; R.TZ0 = FMath::Max(Dash, (Ws.Num() > 2 ? Ws[2] : -9.) + .05); return R;
}
TArray<ADHPerson*> FDHHaul::In(const ADHCar* C, const FString& W) { TArray<ADHPerson*> R; for (TActorIterator<ADHPerson> It(C->GetWorld()); It; ++It) if (It->Mood == ADHPerson::Stowed && It->LiesIn == C && It->LiesAt == W) R.Add(*It); R.Sort([](const ADHPerson& A, const ADHPerson& B) { return A.LiesNo < B.LiesNo; }); return R; }
int32 FDHHaul::Many(const ADHCar* C, const FString& W) { return Places(C, W).Num(); }
int32 FDHHaul::Free(const ADHCar* C, const FString& W)
{
	const int32 M = Many(C, W); if (!M) return -1; if (W == TEXT("seat") || W == TEXT("front")) { for (const ADHPerson* R : C->Riders) if (IsValid(R) && (W == TEXT("front") ? R->Seat == 1 : R->Seat >= 2)) return -1; if (W == TEXT("front")) for (TActorIterator<ADHPerson> It(C->GetWorld()); It; ++It) if (It->Who == TEXT("danny") && It->Tags.Contains(TEXT("come"))) return -1; } // somebody awake sits there, or will
	TSet<int32> Used; for (const ADHPerson* P : In(C, W)) Used.Add(P->LiesNo); const bool bLow = W == TEXT("bed") || W == TEXT("back"); const TArray<ADHThing*> Th = bLow ? ThingsIn(C) : TArray<ADHThing*>(); const TArray<FPlace> Pl = Th.Num() ? Places(C, W) : TArray<FPlace>(); for (int32 I = 0; I < M; I++) if (!Used.Contains(I) && !(Th.Num() && Taken(Pl[I], Th))) return I; return -1;
}
int32 FDHHaul::Free(const ADHBin* B) { TArray<FPlace> Pl; Heap(BoxOf(B), false, Pl); TSet<int32> Used; for (const ADHPerson* P : B->In()) Used.Add(P->LiesNo); const TArray<ADHThing*> Th = B->Things(); for (int32 I = 0; I < Pl.Num(); I++) if (!Used.Contains(I) && !Taken(Pl[I], Th)) return I; return -1; }
static const TCHAR* const InTurn[] = { TEXT("bed"), TEXT("back"), TEXT("seat"), TEXT("front") };
int32 FDHHaul::Room(const ADHCar* C) { int32 R = 0; for (const TCHAR* W : InTurn) if (Free(C, W) >= 0) R += Many(C, W) - In(C, W).Num(); return R; }
TArray<FTransform> FDHHaul::Read(const ADHPerson* P) { TArray<FTransform> R; const USkeletalMeshComponent* M = P->GetMesh(); if (!P->IsHidden()) for (int32 I = 0; I < M->GetNumBones(); I++) R.Add(M->GetBoneTransform(I)); return R; }
bool FDHHaul::Put(ADHPerson* P, ADHCar* C, const FString& Where, const TArray<FTransform>* Was)
{
	FString W = Where; int32 No = W.IsEmpty() ? -1 : Free(C, W); if (W.IsEmpty()) for (const TCHAR* X : InTurn) if ((No = Free(C, X)) >= 0) { W = X; break; } if (No < 0) return false; USkeletalMeshComponent* M = P->GetMesh(); const USkeletalMesh* Sm = M->GetSkeletalMeshAsset(); if (!Sm) return false;
	const FObj D = ADHCar::Data(C->Kind); P->LiesAt = W; P->LiesNo = No; P->Seat = -1; const TArray<FPlace> Pl = Places(C, W); P->Moves.Lie = MakeShared<TArray<FTransform>>(Bones(Sm->GetRefSkeleton(), Fit(Sm->GetRefSkeleton(), PoseAt(Pl[No], No), RoomOf(D, W)))); P->Moves.Limp = 0.f;
	P->AttachToComponent(C->SeatOn(), FAttachmentTransformRules::SnapToTargetNotIncludingScale); P->SetActorRelativeLocation(C->Spot(FVector(0)) - M->GetRelativeLocation()); P->SetActorRelativeRotation(FRotator::ZeroRotator); P->SetActorHiddenInGame(W == TEXT("back") && !Seen(C)); Glide(P, C->GetActorLocation(), Was, W == TEXT("bed") ? .18f : W == TEXT("back") ? .42f : .10f); return true;
}
/** From the shoulder over the side, then down. */
void FDHHaul::Glide(ADHPerson* P, const FVector& By, const TArray<FTransform>* Was, float High)
{
	const USkeletalMeshComponent* M = P->GetMesh(); P->Moves.LieT = 1.f; const FReferenceSkeleton& Rs = M->GetSkeletalMeshAsset()->GetRefSkeleton(); const TArray<FTransform>& To = *P->Moves.Lie; if (!Was || Was->Num() != To.Num() || To.Num() < 2) return; const FTransform Rt = To[0] * M->GetComponentTransform(); if (FVector::Dist((*Was)[1].GetLocation(), By) > 700.) return;
	TArray<FTransform> Fr = To; for (int32 I = 1; I < Fr.Num(); I++) { const int32 Pr = Rs.GetParentIndex(I); if (Pr == 0) { const FTransform X = (*Was)[I].GetRelativeTransform(Rt); Fr[I].SetRotation(X.GetRotation()); if (I == 1) Fr[I].SetLocation(X.GetLocation()); } else Fr[I].SetRotation((*Was)[I].GetRelativeTransform((*Was)[Pr]).GetRotation()); } P->Moves.LieFrom = MoveTemp(Fr); P->Moves.LieT = 0.f; P->Moves.LieHigh = High;
}
bool FDHHaul::Put(ADHPerson* P, ADHBin* B, const TArray<FTransform>* Was)
{
	const int32 No = Free(B); USkeletalMeshComponent* M = P->GetMesh(); const USkeletalMesh* Sm = M->GetSkeletalMeshAsset(); if (No < 0 || !Sm) return false; TArray<FPlace> Pl; const TArray<double> Bx = BoxOf(B); Heap(Bx, false, Pl); FBox3 R; R.X0 = -Bx[0]; R.X1 = Bx[0]; R.Z0 = Bx[2]; R.Z1 = Bx[3]; R.Y0 = Bx[1] - (B->bWagon ? 0. : .02); R.Y1 = B->bWagon ? 9. : 1.42; R.Straight(); P->LiesAt = TEXT("bin"); P->LiesNo = No; P->Seat = -1;
	P->Moves.Lie = MakeShared<TArray<FTransform>>(Bones(Sm->GetRefSkeleton(), Fit(Sm->GetRefSkeleton(), PoseAt(Pl[No], No), R))); P->Moves.Limp = 0.f; P->AttachToComponent(B->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale); P->SetActorRelativeLocation(-M->GetRelativeLocation()); P->SetActorRelativeRotation(FRotator::ZeroRotator); P->SetActorHiddenInGame(false); Glide(P, B->GetActorLocation(), Was, .42f); return true;
}
/** The lowest free spot for a thing between the others, from the front to the back; its middle in the old space. */
static bool Wedge(ADHThing* T, const TArray<double>& B, const TArray<ADHThing*>& Th, const TArray<FDHHaul::FPlace>& Pl, const TArray<ADHPerson*>& Who, FVector& Out)
{
	const FVector Sz = T->Mesh->GetStaticMesh() ? T->Mesh->GetStaticMesh()->GetBounds().BoxExtent * T->GetActorScale3D().GetAbs() * .01 : FVector(.2); T->bAcross = Sz.X > Sz.Y; const FVector2D Ft = T->bAcross ? FVector2D(Sz.X, Sz.Y) : FVector2D(Sz.Y, Sz.X); double Best = 1e9; const double X1 = FMath::Max(0., B[0] - Ft.X), Za = B[2] + Ft.Y, Zb = FMath::Max(Za, B[3] - Ft.Y);
	for (double Z = Za; Z < Zb + .001; Z += .09) for (double X = -X1; X < X1 + .001; X += .09)
	{
		double Y = B[1]; for (const ADHThing* O : Th) if (O != T && FMath::Abs(O->Lay.X - X) < (O->Foot.X + Ft.X) * .96 && FMath::Abs(O->Lay.Z - Z) < (O->Foot.Y + Ft.Y) * .96) Y = FMath::Max(Y, O->Lay.Y); for (const ADHPerson* P : Who) if (Pl.IsValidIndex(P->LiesNo)) { const FDHHaul::FPlace& E = Pl[P->LiesNo]; const bool bCurl = E.How == FDHHaul::Curl; if (FMath::Abs((bCurl ? 0. : E.Hip.X) - X) < (bCurl ? .62 : .24) * .8 + Ft.X && FMath::Abs(E.Hip.Z - Z) < (bCurl ? .26 : .88) + Ft.Y) Y = FMath::Max(Y, E.Hip.Y + .13); }
		if (Y + Sz.Z * 2. > B[1] + B[4] + .05) continue; const double Sc = Y * 10. + (Z - Za) + FMath::Abs(X) * .1; if (Sc < Best) { Best = Sc; Out = FVector(X, Y + Sz.Z, Z); }
	}
	if (Best > 1e8) return false; T->Lay = FVector(Out.X, Out.Y + Sz.Z, Out.Z); T->Foot = Ft; T->bPlaced = true; return true;
}
static void Fix(ADHThing* T, const FVector& Mid) { const FRotator R(0., T->bAcross ? 90. : 0., 0.); const FVector O = T->Mesh->GetStaticMesh() ? T->Mesh->GetStaticMesh()->GetBounds().Origin * T->GetActorScale3D() : FVector(0); T->SetActorRelativeRotation(R); T->SetActorRelativeLocation(Mid - R.RotateVector(O)); }
bool FDHHaul::Set(ADHThing* T, ADHCar* C)
{
	T->bPlaced = false; const FObj D = C->IsBike() || C->Kind == TEXT("basebus") || C->Kind == TEXT("citybus") ? nullptr : ADHCar::Data(C->Kind); const FString W = Has(D, TEXT("bed")) ? TEXT("bed") : TEXT("back"); if (!Has(D, W)) return false; FVector M; if (!Wedge(T, BoxOf(D, W), ThingsIn(C), Places(C, W), In(C, W), M)) return false;
	T->bBed = W == TEXT("bed"); T->AttachToComponent(C->SeatOn(), FAttachmentTransformRules::KeepWorldTransform); Fix(T, C->Spot(M)); T->SetActorHiddenInGame(!T->bBed && !Seen(C)); return true;
}
bool FDHHaul::Set(ADHThing* T, ADHBin* B) { T->bPlaced = false; TArray<FPlace> Pl; Heap(BoxOf(B), false, Pl); FVector M; if (!Wedge(T, BoxOf(B), B->Things(), Pl, B->In(), M)) return false; T->bBed = B->bWagon; T->AttachToComponent(B->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform); Fix(T, FVector(-M.Z, M.X, M.Y) * 100.); T->SetActorHiddenInGame(!B->Shown()); return true; }
bool FDHHaul::Back(ADHCar* C, bool bOpen) { bool bDid = false; if (!C->IsBike()) for (const FPart& P : PartsOf(ADHCar::Data(C->Kind))) if (P.Kind != TEXT("door") && C->IsOpen(P.Name) != bOpen) { C->Swing(P.Name, bOpen); bDid = true; } return bDid; }

bool FDHHaul::Caught(ADHPerson* P)
{
	const FVector At = P->Lying(), V = P->GetMesh()->GetPhysicsLinearVelocity(TEXT("Bip01-Pelvis"));
	for (TActorIterator<ADHCar> It(P->GetWorld()); It; ++It)
	{
		ADHCar* C = *It; if (C->IsBike() || C->bStill || FVector::DistSquared(C->GetActorLocation(), At) > 780. * 780.) continue; const FObj D = ADHCar::Data(C->Kind); const FVector Q = C->GetActorTransform().InverseTransformPositionNoScale(At), W = C->GetActorTransform().InverseTransformVectorNoScale(V) * .01, L(Q.Y * .01, (Q.Z + C->HullZ()) * .01, -Q.X * .01); const double Wz = -W.X;
		for (const TCHAR* X : { TEXT("bed"), TEXT("back") })
		{
			if (!Has(D, X) || Free(C, X) < 0) continue; const bool bBack = X[1] == 'a'; if (bBack && PartsOf(D).Num() && !PartsOf(D).ContainsByPredicate([&](const FPart& Pt) { return Pt.Kind != TEXT("door") && C->IsOpen(Pt.Name); })) continue; const TArray<double> B = BoxOf(D, X);
			if (bBack && Wz < -1. && FMath::Abs(L.X) < C->Size.Y && FMath::Abs(L.Z - C->Size.X * .5) < .75 && L.Y > B[1] - .25 && L.Y < FMath::Max(double(C->Belt) + .75, B[1] + B[4])) { P->Stow(C, X); return true; } // in through the open lid or doors
			if (V.Z > 50. || FMath::Abs(L.X) > B[0] + .1 || L.Z < B[2] - .05 || L.Z > B[3] + .1 || L.Y < B[1] - .1 || L.Y > B[1] + FMath::Min(B[4], .9) + .15) continue; P->Stow(C, X); return true;
		}
	}
	if (UDHBins* Bn = UDHBins::Get(P)) if (Bn->Caught(P, At, V)) return true;
	if (V.Size() > 250.) for (TActorIterator<ADHPerson> It(P->GetWorld()); It; ++It) { ADHPerson* O = *It; if (O == P || O->bPuppet || O->bPlayerBody || O->Who == TEXT("danny") || !(O->Mood == ADHPerson::Walk || O->Mood == ADHPerson::Flee || O->Mood == ADHPerson::Chase || O->Mood == ADHPerson::Wait || O->Mood == ADHPerson::Go || O->Mood == ADHPerson::Fight)) continue; const FVector Df = At - O->GetActorLocation(); if (Df.Size2D() < 75. && FMath::Abs(Df.Z) < 115.) { O->KnockDown(V * .45, false); P->GetMesh()->SetAllPhysicsLinearVelocity(V * .45); if (ADHCity* C = ADHCity::Get(P)) C->Sound(TEXT("bodyfall_1"), At, .8f, .9f); break; } }
	return false;
}
static bool Kept(const ADHCar* C) { for (const ADHPerson* R : C->Riders) if (IsValid(R) && R->Seat == 1) return true; for (TActorIterator<ADHPerson> It(C->GetWorld()); It; ++It) if (It->Who == TEXT("danny") && It->Tags.Contains(TEXT("come"))) return true; return false; }
bool FDHHaul::Ready(ADHCar* C)
{
	const TArray<FPart> Ps = PartsOf(ADHCar::Data(C->Kind)); const TCHAR* W = nullptr; for (const TCHAR* X : InTurn) if (Free(C, X) >= 0) { W = X; break; } if (!W || W[0] == 'b' && W[1] == 'e') return false; bool bDid = false; const bool bFour = Ps.ContainsByPredicate([](const FPart& P) { return P.Name == TEXT("door_l"); });
	for (const FPart& P : Ps) if (W[0] == 'b' ? P.Kind != TEXT("door") : P.Name == (W[0] == 's' && bFour ? TEXT("door_l") : TEXT("door_f"))) if (!C->IsOpen(P.Name)) { C->Swing(P.Name, true); bDid = true; } return bDid;
}

// ---- lids and doors -----------------------------------------------------------------------------------------------------------
bool FDHHaul::Seen(const ADHCar* C) { const TArray<FPart> P = PartsOf(ADHCar::Data(C->Kind)); return !P.Num() || C->bCut || P[0].Kind == TEXT("hatch"); }
bool FDHHaul::IsOpen(const FSpot& S) { return !S.Parts.Num() || S.Car->IsOpen(S.Parts[0]); }
void FDHHaul::Swing(const FSpot& S, bool bOpen) { for (const FString& P : S.Parts) S.Car->Swing(P, bOpen); if (S.Parts.Num() && bOpen) if (ADHCity* C = ADHCity::Get(S.Car)) C->Sound(TEXT("door_open"), S.Car->Trunk(), .7f, .9f); if (bOpen && S.Car->bLocked && S.Car->bAlarm) S.Car->Alarm = 28.f; }
FDHHaul::FSpot FDHHaul::Near(const ADHNick* N, bool bCarrying)
{
	FSpot Best; double Nr = 1.25; const FVector Me = N->Where(), Fw = N->GetActorForwardVector();
	for (TActorIterator<ADHCar> It(N->GetWorld()); It; ++It)
	{
		ADHCar* C = *It; if (C->IsBike() || C->Sitter || C->bStill || FVector::DistSquared2D(C->GetActorLocation(), Me) > 800. * 800. || FMath::Abs(C->GetActorLocation().Z - Me.Z) > 240. || C->GetVelocity().Size() > 80.) continue; const FObj D = ADHCar::Data(C->Kind); if (!D) continue;
		const FVector Q = C->GetActorTransform().InverseTransformPositionNoScale(Me), L(Q.Y * .01, 0., -Q.X * .01); const double Hw = C->Size.Y + (C->Dual > 0.f ? .15 : 0.), End = C->Size.X * .5; const TArray<FPart> Ps = PartsOf(D); auto Got = [&](const TCHAR* X) { return Ps.ContainsByPredicate([&](const FPart& P) { return P.Name == X; }); };
		auto Try = [&](const TCHAR* W, const TCHAR* Nm, const TArray<FString>& Pt, double Gap, double Z) { if (Gap >= Nr || ((C->GetActorTransform().TransformPositionNoScale(C->Spot(FVector(0., 0., Z))) - Me).GetSafeNormal2D() | Fw) < .25) return; Nr = Gap; Best.Car = C; Best.Where = W; Best.Name = Nm; Best.Parts = Pt; };
		if (Has(D, TEXT("bed"))) Try(TEXT("bed"), TEXT("bed"), {}, FVector2D(FMath::Max(0., FMath::Abs(L.X) - Hw), FMath::Max3(0., L.Z - End, Nums(D, TEXT("bed"))[0] + .2 - L.Z)).Size(), End - 1.);
		else if (Has(D, TEXT("back")) && L.Z > End - (C->bHitched ? 1.2 : .3)) { TArray<FString> Fl; for (const FPart& P : Ps) if (P.Kind != TEXT("door")) Fl.Add(P.Name); Try(TEXT("back"), Lid(D) ? TEXT("trunk") : Fl.Num() == 1 && Fl[0] == TEXT("hatch") ? TEXT("hatch") : TEXT("back"), Fl, FVector2D(FMath::Max(0., FMath::Abs(L.X) - Hw * .8), L.Z > End - .3 ? L.Z - End : 0.).Size(), End - 1.); }
		if (Has(D, TEXT("seat")) && FMath::Abs(L.X) > Hw - .1 && Got(TEXT("door_l"))) { const double St = Nums(D, TEXT("bench"))[1]; if (L.Z > St - (bCarrying ? .9 : .45) && L.Z < St + .8) Try(TEXT("seat"), TEXT("rear door"), { L.X > 0. ? TEXT("door_r") : TEXT("door_l") }, FVector2D(FMath::Abs(L.X) - Hw, FMath::Max(0., FMath::Abs(L.Z - St) - .45)).Size() + .15, St); }
		if (L.X > Hw - .1 && Got(TEXT("door_f")) && !Kept(C)) // two doors: the back seat is reached past the front one
		{
			const double Pz = Nums(D, TEXT("passenger"))[2]; const bool bPast = Has(D, TEXT("seat")) && !Got(TEXT("door_l")); if (L.Z <= Pz - 1. || L.Z >= Pz + .6) continue; bool bSeat = false; if (bCarrying) bSeat = bPast && Free(C, TEXT("front")) < 0; else { bSeat = bPast && !In(C, TEXT("front")).Num() && In(C, TEXT("seat")).Num(); if (!C->IsOpen(TEXT("door_f")) && !In(C, bSeat ? TEXT("seat") : TEXT("front")).Num()) continue; }
			Try(bSeat ? TEXT("seat") : TEXT("front"), TEXT("passenger door"), { TEXT("door_f") }, FVector2D(L.X - Hw, FMath::Max(0., FMath::Abs(L.Z - Pz) - .45)).Size() + .15, Pz);
		}
	}
	return Best;
}
void FDHHaul::Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	const FSpot S = Near(N, N->Body != nullptr); if (S.Car) FDHOffer::To(S.Car->GetActorLocation() + FVector(0, 0, 40.));
	if (N->Body)
	{
		const TCHAR* Th = TEXT(". Left click to throw"); if (!S.Car) { E.Add({ FString(TEXT("Put down")) + Th, 0.f, 9., [N] { N->DropIt(); } }); if (N->Body->bTied) F.Add({ TEXT("Let them go"), 0.f, 9., [N] { ADHPerson* B = N->Body; if (!B) return; N->Body = nullptr; const FVector At = N->GetActorLocation() + N->GetActorForwardVector() * 90. - FVector(0, 0, 91.); B->LayDown(At + FVector(0, 0, 91.)); B->bTied = false; B->bHis = false; B->bKeep = false; B->WakeUp(At); B->Scare(N->GetActorLocation(), 12.f); } }); return; }
		if (Free(S.Car, S.Where) < 0) { E.Add({ FString(TEXT("No room in there")) + Th, 0.f, 1., [] {} }); return; }
		const FString W = S.Where == TEXT("bed") ? TEXT("Lay in the bed") : S.Where == TEXT("seat") ? TEXT("Put on the back seat") : S.Where == TEXT("front") ? TEXT("Put in the front seat") : S.Name == TEXT("back") ? TEXT("Put in the back") : TEXT("Put in the trunk");
		E.Add({ W + Th, 0.f, 1., [N, S] { ADHPerson* B = N->Body; if (!B || !IsValid(S.Car)) return; if (!IsOpen(S)) Swing(S, true); B->Stow(S.Car, S.Where); N->Body = nullptr; N->LastCar = S.Car; if (S.Where != TEXT("bed")) if (ADHCity* Q = ADHCity::Get(N)) Q->Crime(.25f, N->GetActorLocation(), TEXT("Somebody saw what you put in there")); } }); return;
	}
	if (!S.Car) return; const int32 Now = In(S.Car, S.Where).Num();
	if (!IsOpen(S)) { if (!S.Car->bPolice) E.Add({ TEXT("Open the ") + S.Name, 0.f, 1.6, [S] { if (IsValid(S.Car)) Swing(S, true); } }); return; }
	if (Now) E.Add({ TEXT("Take them out"), 0.f, 1.6, [N, S] { if (!IsValid(S.Car)) return; const TArray<ADHPerson*> Q = In(S.Car, S.Where); if (Q.Num()) { ADHPerson* B = Q.Last(); B->Pick(N->GetRootComponent()); N->Body = B; } } });
	if (S.Parts.Num()) { auto Shut = [S] { if (IsValid(S.Car)) Swing(S, false); }; if (Now) F.Add({ TEXT("Close the ") + S.Name, 0.f, 1.6, Shut }); else E.Add({ TEXT("Close the ") + S.Name, 0.f, 3.2, Shut }); }
}
