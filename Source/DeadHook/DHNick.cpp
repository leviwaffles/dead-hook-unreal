#include "DHNick.h"
#include "DHCar.h"
#include "Animation/AnimSequence.h"
#include "AnimSequencerInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

ADHNick::ADHNick()
{
	PrimaryActorTick.bCanEverTick = true; GetCapsuleComponent()->InitCapsuleSize(30.f, 91.f); bUseControllerRotationYaw = false;
	UCharacterMovementComponent* M = GetCharacterMovement(); M->bOrientRotationToMovement = true; M->RotationRate = FRotator(0., 540., 0.); M->MaxWalkSpeed = 175.f; M->MaxAcceleration = 900.f; M->BrakingDecelerationWalking = 900.f; M->MaxStepHeight = 32.f;
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm")); Arm->SetupAttachment(RootComponent); Arm->SetUsingAbsoluteRotation(true); Arm->bDoCollisionTest = true; Arm->ProbeSize = 14.f; Arm->bEnableCameraLag = true; Arm->CameraLagSpeed = 14.f;
	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye")); Eye->SetupAttachment(Arm); Eye->SetFieldOfView(74.f); GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -91.), FRotator(0., -90., 0.));
}

void ADHNick::BeginPlay()
{
	Super::BeginPlay(); Yaw = GetActorRotation().Yaw; FParse::Value(FCommandLine::Get(), TEXT("Act="), Script);
	FString S; if (FParse::Value(FCommandLine::Get(), TEXT("Snap="), S, false)) { TArray<FString> P; S.ParseIntoArray(P, TEXT(",")); for (const FString& X : P) Snaps.Add(FCString::Atof(*X)); }
	if (USkeletalMesh* Me = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/People/Nick.Nick"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		GetMesh()->SetSkeletalMesh(Me); GetMesh()->SetAnimInstanceClass(UAnimSequencerInstance::StaticClass());
		for (const TCHAR* N : { TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Sit") }) Anims.Add(LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/People/%s.%s"), N, N), nullptr, LOAD_NoWarn | LOAD_Quiet));
	}
}

ADHCar* ADHNick::Nearest(float Within) const
{
	ADHCar* Best = nullptr; double D = Within * 100.;
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) { const double X = FVector::Dist(It->GetActorTransform().TransformPosition(It->Spot(It->DriverAt)), GetActorLocation()); if (X < D) { D = X; Best = *It; } }
	return Best;
}

void ADHNick::GetIn(ADHCar* C)
{
	if (!C || Car) return;
	Car = C; Car->bDriven = true; Car->bLightsOn = true; Yaw = Car->GetActorRotation().Yaw; Pitch = -10.f; GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false); AttachToComponent(Car->Hull, FAttachmentTransformRules::KeepWorldTransform);
	SetActorRelativeLocation(Car->Spot(Car->DriverAt) + FVector(0., 0., 91. - 48.)); SetActorRelativeRotation(FRotator::ZeroRotator); Arm->bDoCollisionTest = false;
}

void ADHNick::GetOut()
{
	if (!Car || FMath::Abs(Car->Speed) > 3.f) return;
	ADHCar* C = Car; const FVector P = C->GetActorTransform().TransformPosition(C->Spot(FVector(-C->Size.Y - .55, 0., C->DriverAt.Z))) + FVector(0., 0., 100.); C->bDriven = false; C->Throttle = C->Brake = C->Steer = 0.f; C->bHandbrake = false; Car = nullptr;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); SetActorLocationAndRotation(P, FRotator(0., C->GetActorRotation().Yaw - 90., 0.)); SetActorEnableCollision(true); Arm->bDoCollisionTest = true; GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void ADHNick::Tick(float Dt)
{
	Super::Tick(Dt); Clock += Dt; APlayerController* PC = Cast<APlayerController>(GetController()); if (!PC) return;
	float F = 0.f, R = 0.f, Lx = 0.f, Ly = 0.f, Gas = 0.f, Stop = 0.f; bool bRun = false, bHand = false, bUse = false;
	auto On = [PC](const FKey& K) { return PC->IsInputKeyDown(K); }; auto Ax = [PC](const FKey& K) { const float V = PC->GetInputAnalogKeyState(K); return FMath::Abs(V) < .16f ? 0.f : V; };
	if (Script.IsEmpty())
	{
		F = float(On(EKeys::W) || On(EKeys::Up)) - float(On(EKeys::S) || On(EKeys::Down)); R = float(On(EKeys::D) || On(EKeys::Right)) - float(On(EKeys::A) || On(EKeys::Left)); Gas = FMath::Max(F, 0.f); Stop = FMath::Max(-F, 0.f);
		F = FMath::Clamp(F + Ax(EKeys::Gamepad_LeftY), -1.f, 1.f); R = FMath::Clamp(R + Ax(EKeys::Gamepad_LeftX), -1.f, 1.f); Gas = FMath::Max(Gas, PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)); Stop = FMath::Max(Stop, PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis));
		PC->GetInputMouseDelta(Lx, Ly); Lx = Lx * 1.6f + Ax(EKeys::Gamepad_RightX) * 170.f * Dt; Ly = Ly * 1.6f + Ax(EKeys::Gamepad_RightY) * 110.f * Dt;
		bRun = On(EKeys::LeftShift) || On(EKeys::Gamepad_LeftThumbstick) || On(EKeys::Gamepad_FaceButton_Bottom); bHand = On(EKeys::SpaceBar) || On(EKeys::Gamepad_FaceButton_Bottom); bUse = PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top);
		if (PC->WasInputKeyJustPressed(EKeys::Escape)) UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
	}
	else
	{
		const double T = Clock;
		if (Script == TEXT("walk")) { F = T > 1.5 && T < 9. ? 1.f : 0.f; bRun = T > 5.; }
		else if (Script == TEXT("drive")) { if (T > 1. && !Car && T < 11.) for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (It->Kind == TEXT("tow")) { GetIn(*It); break; } Gas = T > 2. && T < 7. ? 1.f : 0.f; R = T > 4. && T < 4.6 ? .5f : T > 4.6 && T < 5.2 ? -.5f : 0.f; Stop = T > 7. && T < 9.6 ? 1.f : 0.f; if (T > 10.5 && Car) { Car->Throttle = Car->Brake = 0.f; GetOut(); } }
		if (Snapped < Snaps.Num() && T >= Snaps[Snapped]) FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectDir(), FString::Printf(TEXT(".cache/shots/%s_%d.png"), *Script, ++Snapped)), false, false);
		const FVector P = Car ? Car->GetActorLocation() : GetActorLocation(); if (T - Logged >= .5) { Logged = T; UE_LOG(LogTemp, Display, TEXT("ACT %s t %.1f in %d at %.1f %.1f %.2f speed %.1f tilt %.2f"), *Script, T, Car != nullptr, P.X * .01, P.Y * .01, P.Z * .01, Car ? Car->Speed : GetVelocity().Size() * .01, Car ? Car->GetActorUpVector().Z : 1.); }
		if (T > 12.) UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, true);
	}
	Yaw += Lx; Pitch = FMath::Clamp(Pitch + Ly, -65.f, 35.f); Quiet = FMath::Abs(Lx) + FMath::Abs(Ly) > .01f ? 0.f : Quiet + Dt;
	Hint.Reset();
	if (Car)
	{
		if (bUse) { GetOut(); return; }
		Car->Throttle = Gas; Car->Brake = Stop; Car->Steer = R; Car->bHandbrake = bHand; const float Cy = Car->GetActorRotation().Yaw; if (Quiet > 1.2f && FMath::Abs(Car->Speed) > 1.5f) { Yaw += FMath::FindDeltaAngleDegrees(Yaw, Cy) * FMath::Min(1.f, Dt * 2.6f); Pitch = FMath::FInterpTo(Pitch, -10.f, Dt, 1.5f); }
		Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, float(Car->Size.X) * 105.f + FMath::Abs(Car->Speed) * 4.f, Dt, 4.f); Arm->SetWorldLocation(Car->GetActorLocation() + FVector(0, 0, 95.)); Arm->SocketOffset = FVector(0, 0, 40.); Eye->SetFieldOfView(FMath::FInterpTo(Eye->FieldOfView, 74.f + FMath::Abs(Car->Speed) * .35f, Dt, 3.f));
	}
	else
	{
		const FRotator Y(0., Yaw, 0.); FVector D = Y.RotateVector(FVector(F, R, 0.)); GetCharacterMovement()->MaxWalkSpeed = bRun ? 520.f : 175.f; if (D.SizeSquared() > .01) AddMovementInput(D.GetClampedToMaxSize(1.));
		ADHCar* N = Nearest(2.6f); if (N) Hint = TEXT("E   Get in"); if (bUse && N) GetIn(N);
		Arm->SetRelativeLocation(FVector(0, 0, 62.)); Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, 250.f, Dt, 6.f); Arm->SocketOffset = FVector(0., 42., 8.); Eye->SetFieldOfView(FMath::FInterpTo(Eye->FieldOfView, 74.f, Dt, 4.f));
	}
	Arm->SetWorldRotation(FRotator(Pitch, Yaw, 0.)); Animate(Dt);
}

void ADHNick::Animate(float Dt)
{
	UAnimSequencerInstance* A = Cast<UAnimSequencerInstance>(GetMesh()->GetAnimInstance()); if (!A || Anims.Num() < 4) return;
	const float S = Car ? 0.f : float(GetVelocity().Size2D()) * .01f, Run = FMath::SmoothStep(2.2f, 4.2f, S), Move = FMath::SmoothStep(.1f, 1.2f, S); const float Want[4] = { Car ? 0.f : 1.f - Move, Car ? 0.f : Move * (1.f - Run), Car ? 0.f : Run, Car ? 1.f : 0.f }, Pace[4] = { 1.f, FMath::Clamp(S / 1.45f, .5f, 1.8f), FMath::Clamp(S / 4.2f, .6f, 1.6f), 1.f };
	for (int32 I = 0; I < 4; I++)
	{
		if (!Anims[I]) continue; const float From = At[I], L = Anims[I]->GetPlayLength(); At[I] = FMath::Fmod(From + Dt * Pace[I], L); Weight[I] = FMath::FInterpTo(Weight[I], Want[I], Dt, 9.f); if (Weight[I] > .003f) A->UpdateAnimTrack(Anims[I], I + 1, At[I], Weight[I], false);
	}
}
