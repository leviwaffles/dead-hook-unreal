#include "DHMoves.h"
#include "Animation/AnimSequence.h"
#include "AnimSequencerInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

void FDHMoves::Load(USkeletalMeshComponent* Mesh, const FString& Who, bool bWoman)
{
	USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/People/%s.%s"), *Who, *Who), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!M) { UE_LOG(LogTemp, Error, TEXT("No person called %s"), *Who); return; }
	Mesh->SetSkeletalMesh(M); Mesh->SetAnimInstanceClass(UAnimSequencerInstance::StaticClass()); Anims.Reset();
	for (const TCHAR* N : { TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Sit") }) { const FString F = bWoman && FCString::Strcmp(N, TEXT("Sit")) ? FString(TEXT("W")) + N : FString(N); Anims.Add(LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/People/%s.%s"), *F, *F), nullptr, LOAD_NoWarn | LOAD_Quiet)); }
	for (float& A : At) A = FMath::FRand() * .7f;
}

void FDHMoves::Step(USkeletalMeshComponent* Mesh, float Dt, float S, bool bSit)
{
	UAnimSequencerInstance* A = Cast<UAnimSequencerInstance>(Mesh->GetAnimInstance()); if (!A || Anims.Num() < 4) return;
	const float Run = FMath::SmoothStep(2.2f, 4.2f, S), Move = FMath::SmoothStep(.1f, 1.2f, S), Up = bSit ? 0.f : 1.f; const float Want[4] = { Up * (1.f - Move), Up * Move * (1.f - Run), Up * Run, 1.f - Up }, Pace[4] = { 1.f, FMath::Clamp(S / 1.45f, .5f, 1.8f), FMath::Clamp(S / 4.2f, .6f, 1.6f), 1.f };
	for (int32 I = 0; I < 4; I++)
	{
		if (!Anims[I]) continue; At[I] = FMath::Fmod(At[I] + Dt * Pace[I], Anims[I]->GetPlayLength()); Weight[I] = FMath::FInterpTo(Weight[I], Want[I], Dt, 9.f); if (Weight[I] > .003f) A->UpdateAnimTrack(Anims[I], I + 1, At[I], Weight[I], false);
	}
}
