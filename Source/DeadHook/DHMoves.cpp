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
	const float Run = FMath::SmoothStep(2.2f, 4.2f, S), Go = FMath::SmoothStep(.1f, 1.2f, S), Stand = bSit ? 0.f : 1.f; const float Want[5] = { Stand * (1.f - Go) * (bMore ? 0.f : 1.f), Stand * Go * (1.f - Run), Stand * Run, 1.f - Stand, bMore ? 1.f : 0.f }, Pace[5] = { 1.f, FMath::Clamp(S / 1.45f, .5f, 1.8f), FMath::Clamp(S / 4.2f, .6f, 1.6f), 1.f, 1.f };
	for (int32 I = 0; I < 5; I++)
	{
		UAnimSequence* Q = I < 4 ? Anims[I].Get() : Extra.Get(); if (!Q) continue; At[I] = FMath::Fmod(At[I] + Dt * Pace[I], Q->GetPlayLength()); Weight[I] = FMath::FInterpTo(Weight[I], Want[I], Dt, 9.f); if (Weight[I] > .003f) A->UpdateAnimTrack(Q, I + 1, At[I], Weight[I], false);
	}
	bool bLands = false; if (Blow) { const float Old = K; K += Dt * Rate; bLands = Old < .5f && K >= .5f; if (K >= 1.f) { Blow = 0; K = 0.f; } }
	Guard = FMath::FInterpTo(Guard, bGuard || Blow ? 1.f : 0.f, Dt, 9.f); Hurt = FMath::FInterpTo(Hurt, 0.f, Dt, 5.f); FDHPose P; P.L = FVector(-.13, 1.42, .38); P.R = FVector(.13, 1.40, .25); P.WL = P.WR = Guard; P.Twist = -.12f * Guard; P.Lean = .12f * Guard;
	if (Blow)
	{
		const float Out = K < .3f ? -K / .3f * .35f : K < .5f ? FMath::Lerp(-.35f, 1.f, (K - .3f) / .2f) : 1.f - FMath::SmoothStep(.55f, 1.f, K), In = FMath::Max(0.f, Out);
		if (Blow == 1) { P.L = FMath::Lerp(P.L, FVector(-.01, 1.52, .84), Out); P.Twist = .38f * Out; } else if (Blow == 2) { P.R = FMath::Lerp(P.R, FVector(.0, 1.50, .88), Out); P.Twist = -.12f - .5f * Out; }
		else if (Blow == 3) { P.R = Out < 0.f ? FMath::Lerp(P.R, FVector(.34, 1.86, -.04), -Out / .35f) : FMath::Lerp(FVector(.34, 1.86, -.04), FVector(.0, 1.25, .84), Out); P.Twist = -.3f + .5f * -Out; P.Lean = .3f * In; } else { P.L = FMath::Lerp(P.L, FVector(-.15, 1.35, .74), Out); P.R = FMath::Lerp(P.R, FVector(.15, 1.35, .74), Out); }
		P.Lean += .14f * In;
	}
	if (bAim) { P.R = FVector(.12, 1.47 + Up * .5f, .62); P.L = FVector(.05, 1.43 + Up * .5f, .56); P.WL = P.WR = 1.f; P.Twist = 0.f; P.Lean = -Up * .4f; }
	if (bCarry && !Blow) { P.L = FVector(-.21, 1.02, .42); P.R = FVector(.21, 1.02, .42); P.WL = P.WR = 1.f; P.Lean = -.06f; P.Twist = 0.f; }
	if (Limp > 0.f) { P.WL = P.WR = 0.f; P.Lean = Limp; P.Twist = 0.f; }
	if (bRide && bSit) { P.L = HandL; P.R = HandR; P.WL = P.WR = 1.f; P.FL = FootL; P.FR = FootR; P.WF = 1.f; P.Lean = Stoop; P.Twist = 0.f; }
	P.Lean -= Hurt * .35f; P.Twist += Hurt * HurtSide * .6f; A->Pose = P; return bLands;
}
