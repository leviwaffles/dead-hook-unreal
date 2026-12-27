#include "DHPerson.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

static const TCHAR* Who[] = { TEXT("Male_Adult_04"), TEXT("Male_Adult_03"), TEXT("Male_Adult_12"), TEXT("Female_Adult_09"), TEXT("Male_Adult_07"), TEXT("Wood_Male_01"), TEXT("Female_Adult_14") };

ADHPerson::ADHPerson()
{
	PrimaryActorTick.bCanEverTick = true; GetCapsuleComponent()->InitCapsuleSize(28.f, 91.f); bUseControllerRotationYaw = false; AutoPossessAI = EAutoPossessAI::Disabled; GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -91.), FRotator(0., -90., 0.)); GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; GetMesh()->LightingChannels.bChannel0 = true;
	UCharacterMovementComponent* M = GetCharacterMovement(); M->bRunPhysicsWithNoController = true; M->bOrientRotationToMovement = true; M->RotationRate = FRotator(0., 420., 0.); M->MaxAcceleration = 900.f; M->MaxStepHeight = 32.f; M->bEnablePhysicsInteraction = false;
}
void ADHPerson::BeginPlay() { Super::BeginPlay(); Pace = FMath::FRandRange(1.15f, 1.7f); Side = FMath::RandBool() ? 1.f : -1.f; Aside = FVector2D(FMath::FRandRange(-.7, .7), FMath::FRandRange(-.7, .7)); }
void ADHPerson::Setup(int32 L, bool bLaw) { bCop = bLaw; const TCHAR* N = bLaw ? TEXT("Police_Male_03") : Who[L % UE_ARRAY_COUNT(Who)]; bWoman = FCString::Strstr(N, TEXT("Female")) != nullptr; Moves.Load(GetMesh(), N, bWoman); }
FVector2D ADHPerson::Corner(const FIntVector& K) { return FVector2D(K.X * 132. + (K.Z & 1 ? 57.8 : -57.8), K.Y * 80. + (K.Z & 2 ? 31.9 : -31.9)); }

void ADHPerson::Sit(ADHCar* C)
{
	Car = C; Mood = Seat; GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false); AttachToComponent(C->Hull, FAttachmentTransformRules::KeepWorldTransform); SetActorRelativeLocation(C->Spot(C->DriverAt) + FVector(0., 0., 91. - 48.)); SetActorRelativeRotation(FRotator::ZeroRotator); C->SetSitter(this);
}
void ADHPerson::StepOut(double S)
{
	if (!Car) return; ADHCar* C = Car; C->SetSitter(nullptr); C->Throttle = 0.f; C->Brake = 0.f; C->Steer = 0.f; DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	FVector P = C->OnGround(FVector(S * (C->Size.Y + .6), 0., C->DriverAt.Z)) + FVector(0, 0, 105.); SetActorLocationAndRotation(P, FRotator(0., C->GetActorRotation().Yaw + S * 90., 0.)); SetActorEnableCollision(true); GetCharacterMovement()->SetMovementMode(MOVE_Falling); Mood = bCop ? Chase : Walk; if (!bCop) Car = nullptr;
	if (ADHCity* City = ADHCity::Get(this)) { City->Nearest(this); City->Sound(TEXT("door_open"), P, .6f); }
}
void ADHPerson::Scare(const FVector& Where, float Long) { if (Mood == Down || Mood == Seat || bCop) return; Mood = Flee; Danger = Where; Fear = FMath::Max(Fear, Long); }

void ADHPerson::KnockDown(const FVector& Push, bool bDead)
{
	if (Mood == Down) return; Mood = Down; bDeadNow = bDead; DownFor = 0.f; GetCharacterMovement()->DisableMovement(); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); USkeletalMeshComponent* M = GetMesh(); M->SetCollisionProfileName(TEXT("Ragdoll")); M->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore); M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); M->SetSimulatePhysics(true); M->SetAllPhysicsLinearVelocity(Push); M->WakeAllRigidBodies();
	if (ADHCity* City = ADHCity::Get(this)) City->Sound(TEXT("bodyfall_0"), GetActorLocation(), 1.f);
}

void ADHPerson::Choose()
{
	ADHCity* City = ADHCity::Get(this); if (!City) return; const FIntVector Old = From; From = To; TArray<FIntVector> O; City->Links(From, O); O.RemoveAll([&](const FIntVector& K) { return K == Old; }); if (O.Num()) To = O[FMath::RandRange(0, O.Num() - 1)]; else To = Old;
	Aside = FVector2D(FMath::FRandRange(-.7, .7), FMath::FRandRange(-.7, .7)); Stuck = 0.f;
}

void ADHPerson::Tick(float Dt)
{
	Super::Tick(Dt); ADHCity* City = ADHCity::Get(this); if (!City) return;
	if (Mood == Down) { DownFor += Dt; return; }
	Moves.Step(GetMesh(), Dt, Mood == Seat ? 0.f : float(GetVelocity().Size2D()) * .01f, Mood == Seat); if (Mood == Seat) return;
	const FVector P = GetActorLocation(); UCharacterMovementComponent* M = GetCharacterMovement();
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) // is a car about to hit, or hitting?
	{
		const FVector V = It->GetVelocity(); if (V.SizeSquared2D() < 250. * 250. || *It == Car) continue; const FVector D = P - It->GetActorLocation(); if (D.SizeSquared2D() > 1500. * 1500. || FMath::Abs(D.Z) > 250.) continue;
		const FVector L = It->GetActorTransform().InverseTransformPositionNoScale(P); if (FMath::Abs(L.X) < It->Size.X * 50. + 25. && FMath::Abs(L.Y) < It->Size.Y * 100. + 22.) { const float S = V.Size() * .01f; City->Struck(this, *It, S); KnockDown(V * .85 + FVector(0, 0, 160. + S * 14.), S > 11.f); return; }
		const FVector N = V.GetSafeNormal2D(); const double Ahead = D | N, Off = FMath::Abs(D.X * N.Y - D.Y * N.X); if (Ahead > 0. && Ahead < V.Size2D() * 1.1 && Off < 190. && !bCop) { Mood = Flee; Fear = FMath::Max(Fear, 1.2f); Danger = P - (D - N * Ahead).GetSafeNormal2D() * 300.; }
	}
	if (bCop) { Cop(Dt); return; }
	FVector2D Go(0); float Speed = Pace;
	if (Mood == Flee) { Fear -= Dt; Go = FVector2D(P - Danger).GetSafeNormal(); Speed = 4.6f; if (Fear <= 0.f) { Mood = Walk; City->Nearest(this); } }
	else
	{
		const FVector2D G = Corner(To) + Aside, Q(P.X * .01, P.Y * .01); const bool bCross = From.X != To.X || From.Y != To.Y; if ((G - Q).Size() < .9) Choose();
		else { Go = (G - Q).GetSafeNormal(); if (bCross && (Q - Corner(From) - Aside).Size() < 1.6 && City->Signal(From.Y != To.Y) != 2) Speed = 0.f; else if (bCross) Speed = FMath::Max(Speed, 1.7f); }
	}
	if (Speed > 0.f)
	{
		Look -= Dt; static const FName Tag(TEXT("Walk")); const FVector A(Go.X, Go.Y, 0.); FHitResult H; FCollisionQueryParams Q(Tag, false, this); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_PhysicsBody); O.AddObjectTypesToQuery(ECC_Pawn);
		if (GetWorld()->SweepSingleByObjectType(H, P, P + A * 130., FQuat::Identity, O, FCollisionShape::MakeSphere(26.f), Q)) { const FVector2D S(-Go.Y * Side, Go.X * Side); Go = (Go * .35 + S).GetSafeNormal(); }
		if (GetVelocity().SizeSquared2D() < 400.) { Stuck += Dt; if (Stuck > 1.5f && Look <= 0.f) { Side = -Side; Look = 1.6f; } if (Stuck > 7.f) { Swap(From, To); Stuck = 0.f; } } else Stuck = FMath::Max(0.f, Stuck - Dt);
		M->MaxWalkSpeed = Speed * 100.f; AddMovementInput(FVector(Go.X, Go.Y, 0.));
	}
}

/** Runs to Nick while he is wanted, else walks back to the car. */
void ADHPerson::Cop(float Dt)
{
	ADHCity* City = ADHCity::Get(this); ADHNick* N = City->Nick(); if (!N) return; const FVector P = GetActorLocation(); FVector G; float Speed = 5.6f; bool bBack = true;
	if (City->Wanted > 0) { const FVector T = City->bSeen ? N->Where() : City->LastSeen; const double D = FVector::Dist2D(P, T); G = T; bBack = City->bSeen && (N->Car && FMath::Abs(N->Car->Speed) > 4.f || D > 3200.) && IsValid(Car); if (!bBack && D < (N->Car ? N->Car->Size.Y * 100. + 110. : 150.)) { Speed = 0.f; if (City->bSeen && (!N->Car || FMath::Abs(N->Car->Speed) < 1.5f)) City->Grabbing(Dt); } }
	if (bBack) { if (!IsValid(Car) || Car->bHitched || Car->bPlayer || Car->Sitter) { Car = nullptr; if (City->Wanted == 0) return; G = City->LastSeen; } else { G = Car->OnGround(FVector(-Car->Size.Y - .5, 0., Car->DriverAt.Z)); if (FVector::Dist2D(P, G) < 110.) { Sit(Car); City->Mount(Car); return; } if (City->Wanted == 0) Speed = 1.7f; } }
	FVector Go = (G - P).GetSafeNormal2D(); if (Speed > 0.f && !Go.IsZero())
	{
		FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHCop), false, this); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_PhysicsBody); if (GetWorld()->SweepSingleByObjectType(H, P, P + Go * 140., FQuat::Identity, O, FCollisionShape::MakeSphere(26.f), Q) && FVector::Dist2D(P, G) > 220.) Go = (Go * .3 + FVector(-Go.Y, Go.X, 0.) * Side).GetSafeNormal();
		if (GetVelocity().SizeSquared2D() < 900.) { Stuck += Dt; if (Stuck > 1.2f) { Side = -Side; Stuck = 0.f; } } GetCharacterMovement()->MaxWalkSpeed = Speed * 100.f; AddMovementInput(Go);
	}
	else SetActorRotation(FRotator(0., (N->Where() - P).Rotation().Yaw, 0.));
}
