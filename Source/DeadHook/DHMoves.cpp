#include "DHMoves.h"
#include "DHPose.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

static UAnimSequence* Move(const FString& F) { return LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/People/%s.%s"), *F, *F), nullptr, LOAD_NoWarn | LOAD_Quiet); }
void FDHMoves::Load(USkeletalMeshComponent* Mesh, const FString& Who, bool bWoman)
{
	USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/People/%s.%s"), *Who, *Who), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!M) { UE_LOG(LogTemp, Error, TEXT("No person called %s"), *Who); return; }
	Mesh->SetSkeletalMesh(M); Mesh->SetAnimInstanceClass(UDHPoseAnim::StaticClass()); Anims.Reset();
	for (const TCHAR* N : { TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Sit") }) Anims.Add(Move(bWoman && FCString::Strcmp(N, TEXT("Sit")) ? FString(TEXT("W")) + N : FString(N)));
	for (float& A : At) A = FMath::FRand() * .7f;
}

bool FDHMoves::Step(USkeletalMeshComponent* Mesh, float Dt, float S, bool bSit)
{
	UDHPoseAnim* A = Cast<UDHPoseAnim>(Mesh->GetAnimInstance()); if (!A || Anims.Num() < 4) return false;
	if (Special != Was) { Was = Special; if (!Special.IsEmpty()) { Extra = Move(Special); At[4] = 0.f; } } const bool bMore = !Special.IsEmpty() && Extra && S < .4f && !bSit;
	const float Run = FMath::SmoothStep(2.1f, 2.7f, S), Go = FMath::SmoothStep(.1f, 1.2f, S), Stand = bSit ? 0.f : 1.f; const float Want[5] = { Stand * (1.f - Go) * (bMore ? 0.f : 1.f), Stand * Go * (1.f - Run), Stand * Run, 1.f - Stand, bMore ? 1.f : 0.f }, Pace[5] = { 1.f, FMath::Clamp(S / 1.45f, .5f, 1.8f), FMath::Clamp(S / 4.2f, .6f, 1.6f), 1.f, 1.f };
	for (int32 I = 0; I < 5; I++)
	{
		UAnimSequence* Q = I < 4 ? Anims[I].Get() : Extra.Get(); if (!Q) continue; At[I] = FMath::Fmod(At[I] + Dt * Pace[I], Q->GetPlayLength()); Weight[I] = FMath::FInterpTo(Weight[I], Want[I], Dt, 9.f); if (Weight[I] > .003f) A->UpdateAnimTrack(Q, I + 1, At[I], Weight[I], false);
	}
	bool bLands = false; if (Blow) { const float Old = Tm; Tm += Dt; bLands = Old < HitAt && Tm >= HitAt; K = Tm < HitAt ? .5f * Tm / HitAt : .5f + .5f * (Tm - HitAt) / FMath::Max(.01f, Long - HitAt); if (Tm >= Long && !bLands) { Blow = 0; K = 0.f; } }
	Guard = FMath::FInterpTo(Guard, bGuard || Blow ? 1.f : 0.f, Dt, 9.f); Hurt = FMath::FInterpTo(Hurt, 0.f, Dt, 5.f); FDHPose P; P.L = FVector(-.13, 1.42, .38); P.R = FVector(.13, 1.40, .25); P.WL = P.WR = Guard; P.Twist = -.12f * Guard; P.Lean = .12f * Guard;
	if (Blow)
	{
		const float Out = K < .3f ? -K / .3f * .35f : K < .5f ? FMath::Lerp(-.35f, 1.f, (K - .3f) / .2f) : 1.f - FMath::SmoothStep(.55f, 1.f, K), In = FMath::Max(0.f, Out);
		if (Blow == 1) { P.L = FMath::Lerp(P.L, FVector(-.01, 1.52, .84), Out); P.Twist = .38f * Out; } else if (Blow == 2) { P.R = FMath::Lerp(P.R, FVector(.0, 1.50, .88), Out); P.Twist = -.12f - .5f * Out; }
		else if (Blow == 3) { P.R = Out < 0.f ? FMath::Lerp(P.R, FVector(.34, 1.86, -.04), -Out / .35f) : FMath::Lerp(FVector(.34, 1.86, -.04), FVector(.0, 1.25, .84), Out); P.Twist = -.3f + .5f * -Out; P.Lean = .3f * In; } else { P.L = FMath::Lerp(P.L, FVector(-.15, 1.35, .74), Out); P.R = FMath::Lerp(P.R, FVector(.15, 1.35, .74), Out); }
		P.Lean += .14f * In;
	}
	if (bAim && Arm.IsEmpty()) { P.R = FVector(.12, 1.47 + Up * .5f, .62); P.L = FVector(.05, 1.43 + Up * .5f, .56); P.WL = P.WR = 1.f; P.Twist = 0.f; P.Lean = -Up * .4f; }
	if (bCarry && !Blow) { P.L = FVector(-.21, 1.02, .42); P.R = FVector(.21, 1.02, .42); P.WL = P.WR = 1.f; P.Lean = -.06f; P.Twist = 0.f; }
	if (Limp > 0.f) { P.WL = P.WR = 0.f; P.Lean = Limp; P.Twist = 0.f; }
	if (bSit && !bRide && Limp <= 0.f) P.Lean = -.16f; if (bWheel && bSit && !bPhone) { P.L = HandL - SeatOff; P.R = HandR - SeatOff; P.WL = P.WR = 1.f; P.Twist = 0.f; }
	if (bRide && bSit) { P.L = HandL; P.R = HandR; P.WL = P.WR = 1.f; P.FL = FootL; P.FR = FootR; P.WF = 1.f; P.Lean = Stoop; P.Twist = 0.f; }
	if (bSole && bSit && !bRide) { P.FL = SoleL; P.FR = SoleR; P.WF = 1.f; } bSole = false;
	P.Lean -= Hurt * .35f; P.Twist += Hurt * HurtSide * .6f; P.FistL = P.FistR = Guard; if (bCarry) P.FistL = P.FistR = .3f; if ((bRide || bWheel) && bSit) P.FistL = P.FistR = .8f; P.Pin = FMath::Clamp((Weight[1] + Weight[2]) * 12.f, 0.f, 1.f); /* also at a slow walk: a part of the recorded way would show, and jump back with every round of the clip */
	Fight = FMath::Max(FMath::Max(0.f, Fight - Dt), Blow ? 4.5f : bGuard ? 1.2f : 0.f); if (bEyes && !bSit && !bCarry && Limp <= 0.f)
	{
		const float T = FPlatformTime::Seconds() * 2.1, Sw = FMath::Sin(T) * .008f; FVector L(-.17, -.21 + Sw, .42), R(.16, -.23 - Sw, .36); if (bGuard) { L = FVector(-.10, -.12, .38); R = FVector(.10, -.14, .34); } const float Reach = FMath::SmoothStep(.18f, .5f, K) * (1.f - FMath::SmoothStep(.56f, 1.f, K)), Wind = FMath::SmoothStep(0.f, .18f, K) * (1.f - FMath::SmoothStep(.18f, .42f, K));
		if (Blow == 1 || Blow == 2)
		{
			const double O = Blow == 2 ? 1. : -1.; FVector& H = Blow == 2 ? R : L; const float Q = Tm / FMath::Max(.01f, Long), Rc = FMath::SmoothStep(.12f, .36f, Q) * (1.f - FMath::SmoothStep(.42f, 1.f, Q)), Wn = FMath::SmoothStep(0.f, .12f, Q) * (1.f - FMath::SmoothStep(.12f, .3f, Q)); auto Pulse = [&](float A0, float A1, float B0) { return double(FMath::SmoothStep(A0, A1, Q) * (1.f - FMath::SmoothStep(B0, 1.f, Q))); };
			if (Leg(Act)) { const double U = FMath::Sin(FMath::Clamp(Q, 0.f, 1.f) * PI); const bool bKnee = Act == TEXT("knee"); L += (bKnee ? FVector(.03, -.14, .10) : FVector(-.03, .02, -.05)) * U; R += (bKnee ? FVector(-.02, -.12, .14) : FVector(.16, -.16, -.16)) * U; }
			else if (Act == TEXT("heavy")) { const float Ht = HitAt / Long; R = FMath::Lerp(FMath::Lerp(FVector(.36, -.10, .10), FVector(-.05, -.08, .84), double(FMath::SmoothStep(Ht * .62f, Ht * 1.08f, Q))), FVector(.16, -.23, .36), double(FMath::SmoothStep(Ht * 1.5f, 1.f, Q))); }
			else if (Act == TEXT("hook") || Act == TEXT("elbow")) { H = FMath::Lerp(H, FVector(O * .44, -.20, .30), Pulse(0.f, .22f, .55f)); H = FMath::Lerp(H, FVector(O * .04, -.09, .62), double(Rc)) + FVector(-O * .20, 0, -.12) * Pulse(.36f, .6f, .6f); }
			else if (Act == TEXT("upper")) { H += FVector(.05, -.30, -.10) * double(FMath::SmoothStep(0.f, .18f, Q) * (1.f - FMath::SmoothStep(.24f, .4f, Q))); H = FMath::Lerp(H, FVector(O * .02, 0., .58), double(Rc)) + FVector(0, .12, 0) * Pulse(.36f, .55f, .55f); }
			else if (Act == TEXT("body")) H = FMath::Lerp(H, FVector(O * .02, -.38, .74), double(Rc)) + FVector(O * .05, -.10, -.12) * Wn;
			else H = FMath::Lerp(H, FVector(O * .03, -.10, .80), double(Rc)) + FVector(O * .05, -.03, -.10) * Wn;
			if (!Leg(Act) && Act != TEXT("heavy")) (Blow == 2 ? L : R) += FVector(O * .03, .05, -.08) * Rc;
		}
		else if (Blow == 4) { L = FMath::Lerp(L, FVector(-.13, -.20, .74), double(Reach)); R = FMath::Lerp(R, FVector(.13, -.20, .74), double(Reach)); }
		float Wl = FMath::Min(1.f, Fight * 1.4f), Wr = Wl; if (Charge > 0.f && !Blow) R = FMath::Lerp(R, Arm == TEXT("crowbar") ? FVector(.34, .08, .14) : FVector(.36, -.10, .10), double(FMath::SmoothStep(0.f, 1.f, Charge))); if (Blow == 3) { if (Act.StartsWith(TEXT("knuckles"))) R = FMath::Lerp(R, FVector(.03, -.10, .80), double(Reach)); else { const float Q = Tm / Long, H = HitAt / Long, Wd = bHeavy ? 1.f : FMath::SmoothStep(0.f, H * .62f, Q); const bool b2 = Act == TEXT("bar2"); R = FMath::Lerp(FMath::Lerp(FMath::Lerp(R, b2 ? FVector(-.32, .02, .26) : FVector(.34, .08, .14), double(Wd)), b2 ? FVector(.22, -.20, .72) : FVector(-.10, -.26, .74), double(FMath::SmoothStep(H * .62f, H * 1.08f, Q))), FVector(.16, -.23, .36), double(FMath::SmoothStep(H * 1.5f, 1.f, Q))); } } if (Arm == TEXT("crowbar")) { if (Fight <= 0.f) R = FVector(.25, -.50, .30); Wr = 1.f; }
		const float E = 1.f - FMath::Exp(-Dt * 48.f); EyeL = FMath::Lerp(EyeL, L, double(E)); EyeR = FMath::Lerp(EyeR, R, double(E)); auto Put = [&](const FVector& V) { const FVector Q = Mesh->GetComponentTransform().InverseTransformPosition(Eye.TransformPosition(FVector(V.Z, V.X, V.Y) * 100.)); return FVector(-Q.X, Q.Z, Q.Y) * .01; }; P.L = Put(EyeL); P.R = Put(EyeR); P.WL = Wl; P.WR = Wr; P.Reach = 1.3f; P.FistL = Blow == 4 ? .15f : Wl; P.FistR = Blow == 4 ? .15f : Wr; P.Twist = 0.f; P.Lean = 0.f;
	}
	Slip = FMath::Max(0.f, Slip - Dt); if (!Arm.IsEmpty() && !bSit && !bCarry && Limp <= 0.f) { Hold(P, Mesh, Dt); Legs = 0.f; bFeet = false; } else if (!bSit && !bCarry && Limp <= 0.f && !bAim && !bPhone) Fists(P, Mesh, Dt, S); else { bNow = false; W = Legs = 0.f; bFeet = false; }
	if (Bow > 0.f) P.Lean += Bow; if (Fix > 0.f && Limp <= 0.f) { const double Off = Mesh->GetRelativeLocation().X * -.01; if (!FixL.IsZero()) { P.L = FixL + FVector(0, 0, Off); P.WL = Fix; P.FistL = FixFist; } if (!FixR.IsZero()) { P.R = FixR + FVector(0, 0, Off); P.WR = Fix; P.FistR = FixFist; } if (bEyes) P.Reach = 1.3f; }
	if (Lie.IsValid()) { P = FDHPose(); P.Lie = Lie; if (LieT < 1.f && LieFrom.Num() == Lie->Num()) { LieT = FMath::Min(1.f, LieT + Dt / .7f); const float Kt = FMath::SmoothStep(0.f, 1.f, LieT); TSharedPtr<TArray<FTransform>> Mid = MakeShared<TArray<FTransform>>(*Lie); for (int32 I = 0; I < Mid->Num(); I++) (*Mid)[I].Blend(LieFrom[I], (*Lie)[I], Kt); if (Mid->Num() > 1) (*Mid)[1].AddToTranslation((*Mid)[0].InverseTransformVectorNoScale(FVector(0, 0, FMath::Sin(LieT * UE_PI) * LieHigh * 100.f))); P.Lie = Mid; } } A->Pose = P; return bLands;
}

void FDHMoves::Reel(USkeletalMeshComponent* Mesh, const FVector& Way, float Hard, const FString& Kind)
{
	static const TMap<FString, FVector2f> Kinds = { { TEXT("jab"), { .5f, -1.f } }, { TEXT("cross"), { -.8f, -1.f } }, { TEXT("hook"), { 1.5f, -.35f } }, { TEXT("heavy"), { -1.6f, -1.f } }, { TEXT("bar"), { -1.4f, -1.f } }, { TEXT("bar2"), { 1.5f, -1.f } }, { TEXT("over"), { -1.2f, -1.f } }, { TEXT("elbow"), { -2.f, -.8f } }, { TEXT("round"), { -2.2f, -.7f } }, { TEXT("body"), { 0.f, 1.1f } }, { TEXT("upper"), { 0.f, -1.5f } }, { TEXT("shove"), { 0.f, -.8f } }, { TEXT("knee"), { 0.f, 1.2f } }, { TEXT("kick"), { 0.f, .5f } } };
	FVector2f T(0.f, -1.f); if (const FVector4f* A = FDHArms::Takes(Kind)) T = FVector2f(A->X, A->Y); else if (const FVector2f* B = Kinds.Find(Kind)) T = *B; const FVector L = Mesh->GetComponentTransform().InverseTransformVectorNoScale(Way); // his own frame: x to the left, y ahead
	if ((Kind == TEXT("body") || Kind == TEXT("knee") || Kind == TEXT("kick") || Kind.StartsWith(TEXT("sledge")) || Kind == TEXT("chain")) && Hard > .3f) Fold = 1.f; if (Hard > .5f) Loose = FMath::Max(Loose, Hard); Slip = 0.f; Hard *= 1.3f; HvV += FVector(T.Y * (4.f + Hard * 9.f) * FMath::Clamp(-L.Y, .3, 1.), T.X * (2.f + Hard * 6.f), L.X * (3.f + Hard * 6.f) + T.X * Hard * 2.f);
}
/** Fists, elbows, knees and feet, seen from outside: a stance that shifts its weight, blows that start in the hips, feet that stand where they stand. */
void FDHMoves::Fists(FDHPose& P, USkeletalMeshComponent* Mesh, float Dt, float Speed)
{
	static const FDHArm Bare; const bool bOn = Fight > 0.f; W = FMath::FInterpConstantTo(W, bOn ? 1.f : 0.f, Dt, bOn ? 7.f : 3.f); HvV += (-Hv * 120. - HvV * 12.) * Dt; Hv += HvV * Dt; Hv = FVector(FMath::Clamp(Hv.X, -.75, .75), FMath::Clamp(Hv.Y, -.8, .8), FMath::Clamp(Hv.Z, -.5, .5)); Fold = FMath::Max(0.f, Fold - Dt * 1.7f); Loose = FMath::Max(0.f, Loose - Dt * 2.4f);
	const bool bShaken = Hv.Size() > .02 || HvV.Size() > .2; Legs = FMath::FInterpConstantTo(Legs, (bOn || (bShaken && Legs > 0.f)) && Speed < 2.7f ? 1.f : 0.f, Dt, 6.f); if (W <= 0.f && !bShaken) { bNow = false; bFeet = false; return; }
	Stance(Dt, Bare); Beat += Dt; const float Sway = FMath::Sin(Beat * 3.1f) + FMath::Sin(Beat * 1.27f) * .5f, Bob = FMath::Abs(FMath::Sin(Beat * 3.1f)) * 2.f - 1.f, Calm = (Blow ? .25f : 1.f) * (bGuard ? .45f : 1.f), Away = Slip > 0.f ? FMath::Sin((1.f - Slip / .46f) * PI) : 0.f, Bent = FMath::SmoothStep(0.f, .7f, Fold); const float* V = Now.V;
	P.Stand = FMath::Max(W, Legs); P.Hips = FVector(V[13] + Sway * .040f * Calm + SlipTo * .17f * Away, -(V[11] + (Bob * .020f + .012f) * Calm) - FMath::Abs(Hv.X) * .06 - Away * .13f - Bent * .09f, V[12] + Hv.X * .22 + FMath::Sin(Beat * 1.7f) * .035f * Calm - Away * .05f - Bent * .06f) * W; P.HipTurn = V[9] * W * (Legs > .5f ? 1.f : .35f) + Hv.Y * .3;
	const float Lean = (V[14] + Away * .30f + Bent * .55f) * W + Hv.X, Twist = (V[10] + Sway * .075f * Calm - SlipTo * .30f * Away) * W + Hv.Y * .8, Tilt = (V[15] + Sway * .035f * Calm + SlipTo * .34f * Away) * W + Hv.Z;
	if (!bEyes)
	{
		P.Twist = -FMath::Clamp(Twist, -1.3f, 1.3f); P.Lean = Lean; P.Tilt = -Tilt;
		for (int32 I = 0; I < 2; I++)
		{
			const double O = I ? 1. : -1.; const FVector H = Now.At(I * 3); const bool bMine = Blow && !Leg(Act) && (Blow == 4 || Blow == I + 1); FVector A(H.X, H.Y - V[11] * .8 + .06 - FMath::Abs(Hv.X) * .05, H.Z + V[12] * (bMine ? 0. : .8) + Hv.X * .28);
			if (!bMine) { const double Rl = Beat * 4.6 + O * 1.3; A += FVector(FMath::Sin(Rl) * .022, FMath::Cos(Rl) * .026, -FMath::Sin(Rl * .5) * .025) * (Blow ? .4 : 1.) + FVector(O * .24, -.10 + Hv.X * .2, -.14) * Loose; A = FMath::Lerp(A, FVector(O * .07, 1.06 - V[11], .24), double(Bent * .85f)); }
			(I ? P.R : P.L) = A; (I ? P.WR : P.WL) = W; (I ? P.FistR : P.FistL) = Blow == 4 ? .15f : W;
		}
	}
	// each foot stays where it was put; when the body has moved off it, or a blow wants it elsewhere, it steps there, one at a time
	if (Legs <= 0.f) { bFeet = false; return; } const FTransform X = Mesh->GetComponentTransform(); const FVector Go = Dt > 0.f && bFeet ? ((X.GetLocation() - LastAt) / Dt * FVector(1, 1, 0)).GetClampedToMaxSize(250.) : FVector(0); LastAt = X.GetLocation();
	for (int32 I = 0; I < 2; I++)
	{
		const double O = I ? 1. : -1.; const FVector Want = X.TransformPosition(FVector(-O * 13.5 + Hv.Z * 25., (V[20 + I] + Hv.X * .35) * 100., 0.)) + Go * .10; FFoot& F = Feet[I]; FFoot& Other = Feet[1 - I]; if (!bFeet || FVector::Dist2D(F.At, Want) > 100.) { F.At = bFeet ? Want : X.TransformPosition(FVector(-O * 12., 0., 0.)); F.From = F.At; F.T = 1.f; }
		if (F.T >= 1.f) { const double Gap = FVector::Dist2D(F.At, Want); if (Gap > (Blow && !I ? 9. : 15.) && (Other.T >= .75f || Gap > 42.)) { F.From = F.At; F.T = 0.f; } } double Up1 = 0.; if (F.T < 1.f) { F.T = FMath::Min(1.f, F.T + Dt / (Blow || Go.Size() > 120. ? .13f : .19f)); F.At = FMath::Lerp(F.From, Want, double(FMath::SmoothStep(0.f, 1.f, F.T))); Up1 = FMath::Sin(F.T * PI) * FMath::Clamp(FVector::Dist2D(F.From, Want) * .0028, .02, .08); }
		F.At.Z = X.GetLocation().Z; const FVector L = X.InverseTransformPosition(F.At) * .01; FVector Ft(-L.X, .085 + Up1, L.Y - .03); if (I && V[19] > .01f) { F.T = 1.f; F.At = F.From = Want; Ft = FMath::Lerp(Ft, FVector(V[16], V[17] + .085, V[18]) + (bEyes ? FVector(0, .20, .12) : FVector(0)), double(V[19])); } (I ? P.FR : P.FL) = Ft;
	}
	bFeet = true; P.WF = Legs;
}

/** The pose of a blow or of standing ready, out of the tables: hips first, then the chest, then the hand, each a moment behind the last. */
void FDHMoves::Stance(float Dt, const FDHArm& A)
{
	FDHStance Goal; auto Set = [&](FDHStance& S, int32 I, const FVector& V) { S.V[I] = V.X; S.V[I + 1] = V.Y; S.V[I + 2] = V.Z; }; Set(Goal, 0, bGuard ? FVector(-.09, 1.52, .27) : FVector(-.13, 1.42, .38)); Set(Goal, 3, bGuard ? FVector(.09, 1.50, .25) : FVector(.13, 1.40, .25)); Set(Goal, 6, FVector(0, 1, 0)); Goal.V[9] = -.38f; Goal.V[10] = bGuard ? .05f : -.12f; Goal.V[11] = bGuard ? .11f : .075f; Goal.V[14] = bGuard ? .20f : .12f; Goal.V[16] = .135f; Goal.V[18] = -.2f; Goal.V[20] = .20f; Goal.V[21] = -.20f;
	FVector R, S; if (FDHArms::Hold(A.Form, bGuard ? 1 : 0, R, S)) { Set(Goal, 3, R); Set(Goal, 6, S); } if (!bNow) { Now = From = Goal; bNow = true; }
	const FString Ac = Blow == 3 || (Blow && Arm.IsEmpty()) ? Act : Charge > 0.f && !Blow ? A.Id == TEXT("crowbar") ? FString(TEXT("bar")) : Arm.IsEmpty() ? FString(TEXT("heavy")) : A.Form : FString(); float Q = Blow == 3 || (Blow && Arm.IsEmpty()) ? K : .3f * Charge; if (Blow && !Act.IsEmpty() && bHeavy) Q = Tm < HitAt ? FMath::Max(Q, .3f + .2f * Tm / HitAt) : FMath::Max(Q, .5f); if (!Ac.IsEmpty() && (Ac != LastAct || Q < LastK - .2f)) From = Now; LastAct = Ac; LastK = Q;
	const TArray<FDHKey>* Rows = Ac.IsEmpty() ? nullptr : FDHArms::Moves(Ac); if (!Rows) { for (int32 I = 0; I < 22; I++) Now.V[I] = FMath::Lerp(Now.V[I], Goal.V[I], 1.f - FMath::Exp(-Dt * 13.f)); return; }
	FDHStance A0 = From, B0 = Goal; float T0 = 0.f, U = 1.f; bool bFound = false; for (const FDHKey& Y : *Rows) { FDHStance To = Goal; for (int32 I = 0; I < 22; I++) if (Y.Has & (1u << I)) To.V[I] = Y.S.V[I]; if (Q <= Y.At) { U = (Q - T0) / FMath::Max(.001f, Y.At - T0); U = FMath::IsNearlyEqual(Y.At, .5f) ? U * U * (2.2f - 1.2f * U) : FMath::SmoothStep(0.f, 1.f, U); B0 = To; bFound = true; break; } A0 = To; T0 = Y.At; }
	if (!bFound) { U = FMath::SmoothStep(0.f, 1.f, (Q - T0) / (1.f - T0)); B0 = Goal; } for (int32 I = 0; I < 22; I++) { const float Lead = I == 9 || I == 11 || I == 12 || I >= 19 ? .22f : I >= 10 ? .08f : -.02f, G = FMath::Lerp(A0.V[I], B0.V[I], FMath::Clamp(U + Lead * FMath::Sin(U * PI), 0.f, 1.f)); Now.V[I] = FMath::Lerp(Now.V[I], G, 1.f - FMath::Exp(-Dt * 60.f)); }
}
/** Puts the hands where they belong on the thing, seen from outside or through his own eyes. */
void FDHMoves::Hold(FDHPose& P, USkeletalMeshComponent* Mesh, float Dt)
{
	const FDHArm* A = FDHArms::Get(Arm); if (!A) return; W = FMath::FInterpConstantTo(W, Fight > 0.f ? 1.f : 0.f, Dt, Fight > 0.f ? 7.f : 3.f); const float Rd = FMath::Clamp(Fight * 1.4f, 0.f, 1.f); if (!A->bGun) Stance(Dt, *A); FVector R0, S0, R1, S1, R2, S2; const bool bHeld = FDHArms::Hold(A->Form, 0, R0, S0) && FDHArms::Hold(A->Form, 1, R1, S1) && FDHArms::Hold(A->Form, 2, R2, S2); const FTransform C = Mesh->GetComponentTransform();
	// everything here is right, up, ahead; the cross products are those of the original's frame, where ahead is minus z
	auto Cross = [](const FVector& a, const FVector& b) { const FVector Q = FVector(a.X, a.Y, -a.Z) ^ FVector(b.X, b.Y, -b.Z); return FVector(Q.X, Q.Y, -Q.Z); }; auto Dir = [&](const FVector& V) { return bEyes ? C.InverseTransformVectorNoScale(Eye.TransformVectorNoScale(FVector(V.Z, V.X, V.Y))) : FVector(-V.X, V.Z, V.Y); }; auto Pos = [&](const FVector& V) { if (!bEyes) return V; const FVector Q = C.InverseTransformPosition(Eye.TransformPosition(FVector(V.Z, V.X, V.Y) * 100.)); return FVector(-Q.X, Q.Z, Q.Y) * .01; };
	auto Grip = [&](const FVector& At1, FVector S, FVector F, float Much) { S.Normalize(); F -= S * (F | S); if (F.Size() < .2) F = FVector(0, -1, 0) + S * S.Y; F.Normalize(); const FVector X = Cross(S, F); P.R = Pos(At1); P.WR = Much; P.AlongR = Dir(F); P.ThumbR = Dir(S); P.FistR = .95f; P.Reach = bEyes ? 1.3f : 1.f; if (A->bTwo) { P.L = Pos(At1 + S * A->Two.Y - F * A->Two.Z + X * (A->Two.X + .055)); P.WL = Much; P.AlongL = Dir(F); P.ThumbL = Dir(S); P.FistL = .9f; } };
	const FVector NR = Now.At(3), NS = Now.At(6); const double Up1 = FMath::Tan(FMath::Clamp(double(Up), -.9, .9));
	if (bEyes)
	{
		if (!bHeld) { if (Arm != TEXT("crowbar")) return; /* knuckles: the fists as they are */ const FVector F = FVector(-.35, .10, 1.).GetSafeNormal(); FVector Pm(-.8, -.6, 0.); Pm = (Pm - F * (Pm | F)).GetSafeNormal(); if (Blow != 4) { P.AlongR = Dir(F); P.ThumbR = Dir(Cross(F, Pm)); P.FistR = .95f; } return; }
		FVector R = FMath::Lerp(R2, R0, double(Rd)), S = FMath::Lerp(S2, S0, double(Rd)), F(-.15, -.25, 1.), R3, S3; const bool bSeen = FDHArms::Seen(A->Form, R3, S3); if (bSeen) { R = FMath::Lerp(R2, R3, Arm == TEXT("chain") ? 1. : .6 + .4 * Rd); S = S3; }
		if (A->bGun) { R = Arm == TEXT("revolver") ? FMath::Lerp(FVector(.11, 1.42, .42), FVector(0., 1.475, .46), double(Steady)) : FMath::Lerp(FVector(.14, 1.36, .16), FVector(0., 1.475, .17), double(Steady)); R += FVector(0., bLoading ? -.10 : 0., -Kicked * .12); S = FVector(bLoading ? -.35 : 0., 1., -Kicked * .5 + (bLoading ? .35 : 0.)); F = FVector(0, 0, 1); }
		else if (W > .05f) { Taken = FMath::FInterpConstantTo(Taken, Blow || bGuard || Charge > 0.f || !bSeen ? 1.f : 0.f, Dt, 9.f); R = FMath::Lerp(R, NR, double(W * Taken)); S = FMath::Lerp(S, NS, double(W * Taken)); R.Z += .06; } else R.Y += FMath::Sin(FPlatformTime::Seconds() * 1.6) * .006;
		const FVector Lw = P.L; const float Ww = P.WL; Grip(R + Gait - FVector(0, 1.62, 0), S, F, 1.f); if (Blow == 4) { P.L = Lw; P.WL = Ww; P.AlongL = FVector(0); } P.Twist = P.Lean = P.Tilt = 0.f; return;
	}
	if (A->bGun) { const FVector R = FMath::Lerp(R2, Steady > .5f ? R1 : R0, double(Rd)), S = FMath::Lerp(S2, S0, double(Rd)); const double Q = Rd > .5f ? Up1 : 0.; if (Blow != 4) { Grip(FVector(R.X, R.Y + Q * R.Z * .6, R.Z), FVector(S.X, S.Y, S.Z - Q), FVector(-.1, Q, 1.), 1.f); P.Twist = 0.f; P.Lean = -Up * .3f * Rd; } return; }
	if (Blow == 4) return; const bool bMine = Blow == 3; const FVector At1(NR.X, NR.Y - Now.V[11] * .8 + .06, NR.Z + (bMine ? 0. : Now.V[12] * .8)); P.Twist = -FMath::Clamp(Now.V[10] + Now.V[9] * .4f, -1.1f, 1.1f) * W; P.Lean = Now.V[14] * W; P.Tilt = -Now.V[15] * W; P.L = FVector(Now.V[0], Now.V[1] - Now.V[11] * .8, Now.V[2]); P.WL = W; P.FistL = W;
	if (bHeld) { FVector S = FMath::Lerp(S2, NS, double(W)), Rr = FMath::Lerp(R2, At1, double(W)); Grip(Rr, S, FMath::Lerp(FVector(-.1, 0., 1.), Rr - FVector(.2, 1.40, 0.) + FVector(0., -.15, .2), double(W)), 1.f); }
	else { P.R = At1; P.WR = W; P.FistR = Arm == TEXT("crowbar") ? .95f : FMath::Max(.8f, W); if (Arm == TEXT("crowbar") && W > .01f) { const double O = bMine ? FMath::Clamp((NR.Z - .35) / .4, 0., 1.) : 0.; const FVector F = FMath::Lerp(FVector(-.2, .75, .7), FVector(-.05, .05, 1.), O).GetSafeNormal(); FVector Pm(-1, 0, 0); Pm = (Pm - F * (Pm | F)).GetSafeNormal(); P.AlongR = Dir(F); P.ThumbR = Dir(Cross(F, Pm)); } }
}
