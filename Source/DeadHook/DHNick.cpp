#include "DHNick.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHPerson.h"
#include "DHTow.h"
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
	Moves.Load(GetMesh(), TEXT("Nick"), false);
}
FVector ADHNick::Where() const { return Car ? Car->GetActorLocation() : GetActorLocation(); }

ADHCar* ADHNick::Nearest(float Within) const
{
	ADHCar* Best = nullptr; double D = Within * 100.;
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) { const double X = FVector::Dist(It->GetActorTransform().TransformPosition(It->Spot(It->DriverAt)), GetActorLocation()); if (X < D && !It->bHitched && It->GetVelocity().Size() < 400.) { D = X; Best = *It; } }
	return Best;
}

void ADHNick::GetIn(ADHCar* C)
{
	if (!C || Car) return;
	ADHCity* City = ADHCity::Get(this); if (C->bHitched) return; if (City) City->Sound(TEXT("door_close"), C->GetActorLocation(), .7f);
	if (ADHPerson* P = C->Sitter) { P->StepOut(-1.); if (City) { City->People.Add(P); C->bStolen = true; City->Took(C); } P->Scare(C->GetActorLocation(), 8.f); } else if (!C->bStolen && C->Kind != TEXT("tow")) { C->bStolen = true; if (City) City->Crime(.5f, C->GetActorLocation(), TEXT("Somebody saw you take it")); }
	Car = C; Car->bPlayer = true; Car->bDriven = true; Car->bLightsOn = true; Yaw = Car->GetActorRotation().Yaw; Pitch = -10.f; GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false); AttachToComponent(Car->Hull, FAttachmentTransformRules::KeepWorldTransform);
	SetActorRelativeLocation(Car->Spot(Car->DriverAt) + FVector(0., 0., 91. - 48.)); SetActorRelativeRotation(FRotator::ZeroRotator); Arm->bDoCollisionTest = false;
}

void ADHNick::GetOut(bool bForce)
{
	if (!Car || (!bForce && FMath::Abs(Car->Speed) > 3.f)) return;
	ADHCar* C = Car; const FVector P = C->GetActorTransform().TransformPosition(C->Spot(FVector(-C->Size.Y - .55, 0., C->DriverAt.Z))) + FVector(0., 0., 100.); C->bDriven = C->bPlayer = false; C->Throttle = C->Brake = C->Steer = 0.f; C->bHandbrake = false; Car = nullptr; if (ADHCity* City = ADHCity::Get(this)) City->Sound(TEXT("door_open"), P, .7f);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); SetActorLocationAndRotation(P, FRotator(0., C->GetActorRotation().Yaw - 90., 0.)); SetActorEnableCollision(true); Arm->bDoCollisionTest = true; GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void ADHNick::Tick(float Dt)
{
	Super::Tick(Dt); Clock += Dt; ADHCity* City = ADHCity::Get(this); bool bTow = false; APlayerController* PC = Cast<APlayerController>(GetController()); if (!PC) return;
	float F = 0.f, R = 0.f, Lx = 0.f, Ly = 0.f, Gas = 0.f, Stop = 0.f; bool bRun = false, bHand = false, bUse = false;
	auto On = [PC](const FKey& K) { return PC->IsInputKeyDown(K); }; auto Ax = [PC](const FKey& K) { const float V = PC->GetInputAnalogKeyState(K); return FMath::Abs(V) < .16f ? 0.f : V; };
	if (Script.IsEmpty())
	{
		F = float(On(EKeys::W) || On(EKeys::Up)) - float(On(EKeys::S) || On(EKeys::Down)); R = float(On(EKeys::D) || On(EKeys::Right)) - float(On(EKeys::A) || On(EKeys::Left)); Gas = FMath::Max(F, 0.f); Stop = FMath::Max(-F, 0.f);
		F = FMath::Clamp(F + Ax(EKeys::Gamepad_LeftY), -1.f, 1.f); R = FMath::Clamp(R + Ax(EKeys::Gamepad_LeftX), -1.f, 1.f); Gas = FMath::Max(Gas, PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)); Stop = FMath::Max(Stop, PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis));
		PC->GetInputMouseDelta(Lx, Ly); Lx = Lx * 1.6f + Ax(EKeys::Gamepad_RightX) * 170.f * Dt; Ly = Ly * 1.6f + Ax(EKeys::Gamepad_RightY) * 110.f * Dt;
		bRun = On(EKeys::LeftShift) || On(EKeys::Gamepad_LeftThumbstick) || On(EKeys::Gamepad_FaceButton_Bottom); bHand = On(EKeys::SpaceBar) || On(EKeys::Gamepad_FaceButton_Bottom); bUse = PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top);
		bTow = PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left); if (Car && PC->WasInputKeyJustPressed(EKeys::H) && City) City->Sound(TEXT("horn"), Car->GetActorLocation(), 1.f, Car->Mass > 3000.f ? .75f : 1.f);
		if (PC->WasInputKeyJustPressed(EKeys::Escape)) UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
	}
	else
	{
		Act(City, F, R, Gas, Stop, bHand, bRun);
	}
	if (City && City->Fade > 0.f) { F = R = Gas = 0.f; Stop = Car ? 1.f : 0.f; }
	Yaw += Lx; Pitch = FMath::Clamp(Pitch + Ly, -65.f, 35.f); Quiet = FMath::Abs(Lx) + FMath::Abs(Ly) > .01f ? 0.f : Quiet + Dt;
	Hint.Reset();
	if (Car)
	{
		if (bUse) { GetOut(); return; }
		if (UDHTow* G = Car->Gear) { Hint = G->Offer(); if (bTow) G->Use(); if (G->Busy()) { Gas = Stop = 0.f; bHand = true; } if (City && G->Step == UDHTow::Held && (FVector2D(Car->GetActorLocation()) * .01 - ADHCity::Yard).Size() < 14.) Hint = TEXT("F   Drop it for Kessler"); }
		Car->Throttle = Gas; Car->Brake = Stop; Car->Steer = R; Car->bHandbrake = bHand; const float Cy = Car->GetActorRotation().Yaw; if (Quiet > 1.2f && FMath::Abs(Car->Speed) > 1.5f) { Yaw += FMath::FindDeltaAngleDegrees(Yaw, Cy) * FMath::Min(1.f, Dt * 2.6f); Pitch = FMath::FInterpTo(Pitch, -10.f, Dt, 1.5f); }
		Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, float(Car->Size.X) * 105.f + (Car->Gear && Car->Gear->Load ? 420.f : 0.f) + FMath::Abs(Car->Speed) * 4.f, Dt, 4.f); Arm->SetWorldLocation(Car->GetActorLocation() + FVector(0, 0, 95.)); Arm->SocketOffset = FVector(0, 0, 40.); Eye->SetFieldOfView(FMath::FInterpTo(Eye->FieldOfView, 74.f + FMath::Abs(Car->Speed) * .35f, Dt, 3.f));
	}
	else
	{
		const FRotator Y(0., Yaw, 0.); FVector D = Y.RotateVector(FVector(F, R, 0.)); GetCharacterMovement()->MaxWalkSpeed = bRun ? 520.f : 175.f; if (D.SizeSquared() > .01) AddMovementInput(D.GetClampedToMaxSize(1.));
		ADHCar* N = Nearest(2.6f); if (N) Hint = N->Sitter ? TEXT("E   Pull them out") : TEXT("E   Get in"); if (bUse && N) GetIn(N);
		Arm->SetRelativeLocation(FVector(0, 0, 62.)); Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, 250.f, Dt, 6.f); Arm->SocketOffset = FVector(0., 42., 8.); Eye->SetFieldOfView(FMath::FInterpTo(Eye->FieldOfView, 74.f, Dt, 4.f));
	}
	Arm->SetWorldRotation(FRotator(Pitch, Yaw, 0.)); Moves.Step(GetMesh(), Dt, Car ? 0.f : float(GetVelocity().Size2D()) * .01f, Car != nullptr);
	if (!Car && GetVelocity().SizeSquared2D() > 2500.) { Foot += float(GetVelocity().Size2D()) * Dt; if (Foot > (bRun ? 135.f : 78.f)) { Foot = 0.f; if (City) City->Sound(*FString::Printf(TEXT("step_%d"), FMath::RandRange(0, 5)), GetActorLocation() - FVector(0, 0, 90.), .22f); } }
}


/** Scripted runs for the tests: tow, chase, town, drive and walk. */
void ADHNick::Act(ADHCity* City, float& F, float& R, float& Gas, float& Stop, bool& bHand, bool& bRun)
{
	APlayerController* PC = Cast<APlayerController>(GetController()); const double T = Clock, In = T - StageAt; double Long = 12.; auto Next = [&](const TCHAR* Say) { UE_LOG(LogTemp, Display, TEXT("ACT %s stage %d done at %.1f: %s"), *Script, Stage, T, Say); Stage++; StageAt = T; };
	ADHCar* Truck = City ? City->Truck.Get() : nullptr; UDHTow* G = Truck ? Truck->Gear.Get() : nullptr;
	if (Script == TEXT("walk")) { F = T > 1.5 && T < 9. ? 1.f : 0.f; bRun = T > 5.; }
	else if (Script == TEXT("drive")) { if (T > 1. && !Car && T < 11.) GetIn(Truck); Gas = T > 2. && T < 7. ? 1.f : 0.f; R = T > 4. && T < 4.6 ? -.5f : T > 4.6 && T < 5.2 ? .5f : 0.f; Stop = T > 7. && T < 9.2 ? 1.f : 0.f; if (T > 10.5 && Car) GetOut(true); }
	else if (Script == TEXT("town")) Long = 60.;
	else if (Script == TEXT("tow") && G)
	{
		Long = 40.;
		if (Stage == 0 && T > 1.) { GetIn(Truck); ADHCar* B = nullptr; double D = 1e9; for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != Truck && !It->Sitter) { const double X = FVector::Dist(It->GetActorLocation(), Truck->GetActorLocation()); if (X < D && FMath::Abs(It->GetActorForwardVector().X) > .9) { D = X; B = *It; } } if (B) { const FVector E = B->OnGround(FVector(0., 0., -B->Size.X * .5)), Fw = B->GetActorForwardVector(); Truck->Place(FVector(E.X, E.Y, 5.) + Fw * (Truck->Size.X * 50. + 170.), Fw); } Next(B ? *B->Kind : TEXT("no car")); }
		else if (Stage == 1 && In > 1.5) { UE_LOG(LogTemp, Display, TEXT("ACT offer: %s"), *G->Offer()); G->Use(); Next(G->Busy() ? TEXT("hooking") : TEXT("NOT HOOKED")); }
		else if (Stage == 2 && (G->Step == UDHTow::Held || In > 14.)) Next(G->Step == UDHTow::Held ? TEXT("held") : TEXT("NOT HELD"));
		else if (Stage == 3) { Gas = In < 5. ? .7f : 0.f; R = In > 2. && In < 3. ? -.4f : In > 3. && In < 4. ? .4f : 0.f; Stop = In > 5. ? 1.f : 0.f; if (In > 7.5) { Next(TEXT("drove")); Truck->Hull->SetPhysicsLinearVelocity(FVector(0)); Truck->Place(FVector(1800., -2300., 5.), FVector(0, 1, 0)); } }
		else if (Stage == 4 && In > 1.5) { G->Use(); Next(*G->Offer()); } else if (Stage == 5 && In > 3.) Next(*FString::Printf(TEXT("money %d, delivered %d, load %d"), City->Money, City->Delivered, G->Load != nullptr));
		if (G->Load) UE_LOG(LogTemp, Verbose, TEXT("load"));
	}
	else if (Script == TEXT("chase") && G)
	{
		Long = 75.; if (Stage == 0 && T > 1.) { City->Heat = 1.f; City->LastSeen = Where(); Next(TEXT("wanted")); }
		else if (Stage == 1) { if (City->Fade > 0.f) Next(TEXT("caught on foot")); else if (In > 45.) Next(TEXT("NOT CAUGHT")); }
		else if (Stage == 2 && In > 5.) { GetIn(Truck); City->Heat = 1.f; City->LastSeen = Where(); Next(Truck == Car ? TEXT("in the truck at the yard") : TEXT("NOT IN")); }
		else if (Stage == 3) { Gas = In < 9. && FMath::Abs(Truck->Speed) < 9.f ? .8f : 0.f; const FVector P = Truck->GetActorLocation() * .01; const double Aim = P.Y > -36. ? -90. : 0.; R = FMath::Clamp(float(FMath::FindDeltaAngleDegrees(Truck->GetActorRotation().Yaw, Aim)) * .04f, -1.f, 1.f); }
	}
	if (Snapped < Snaps.Num() && T >= Snaps[Snapped]) FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectDir(), FString::Printf(TEXT(".cache/shots/%s_%d.png"), *Script, ++Snapped)), false, false);
	const FVector P = Where(); if (T - Logged >= (Long > 30. ? 2. : .5))
	{
		Logged = T; int32 Units = 0, Go = 0; double Near = 999.; FString Tr; if (City) for (const FDHDriver& D : City->Drivers) if (ADHCar* C = D.Car.Get()) { if (D.bUnit) { Units++; Near = FMath::Min(Near, FVector::Dist2D(C->GetActorLocation(), P) * .01); } else { if (FMath::Abs(C->Speed) > 1.f) Go++; } Tr += FString::Printf(TEXT(" %.0f,%.0f/%.0f"), C->GetActorLocation().X * .01, C->GetActorLocation().Y * .01, C->Speed); }
		UE_LOG(LogTemp, Display, TEXT("ACT %s t %.1f in %d at %.1f %.1f %.2f speed %.1f tilt %.2f | people %d cars %d moving %d units %d near %.0f wanted %d seen %d money %d%s"), *Script, T, Car != nullptr, P.X * .01, P.Y * .01, P.Z * .01, Car ? Car->Speed : GetVelocity().Size() * .01, Car ? Car->GetActorUpVector().Z : 1., City ? City->People.Num() : 0, City ? City->Drivers.Num() : 0, Go, Units, Near, City ? City->Wanted : 0, City && City->bSeen, City ? City->Money : 0, *Tr);
		if (G && G->Load) { const FVector L = G->Load->GetActorLocation() * .01; UE_LOG(LogTemp, Display, TEXT("ACT load at %.1f %.1f %.2f step %d raise %.2f"), L.X, L.Y, L.Z, int32(G->Step), G->Raise); }
	}
	if (T > Long) UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, true);
}
