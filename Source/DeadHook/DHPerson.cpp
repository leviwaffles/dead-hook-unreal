#include "DHPerson.h"
#include "DHStory.h"
#include "DHArms.h"
#include "DHNet.h"
#include "DHBike.h"
#include "DHCity.h"
#include "DHTown.h"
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
int32 ADHPerson::LookOf(const FString& N) { return N == TEXT("woman") ? 3 : N == TEXT("woman2") ? 6 : N == TEXT("coat") ? 1 : N == TEXT("denim") ? 2 : N == TEXT("brown") ? 4 : N == TEXT("worker") ? 5 : 0; /* the bodies the original gave them */ }
ADHPerson* ADHPerson::Make(const UObject* On, const FVector& At, float Yaw, int32 Look, bool bLaw)
{
	FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; ADHPerson* P = On->GetWorld()->SpawnActor<ADHPerson>(At + FVector(0, 0, 95.), FRotator(0., Yaw, 0.), S); P->Setup(Look, bLaw); P->bKeep = true; P->Mood = Wait; if (ADHCity* C = ADHCity::Get(On)) C->People.Add(P); return P;
}
void ADHPerson::Setup(int32 L, bool bLaw) { Skin = L; Throat = L % 4; bCop = bLaw; const TCHAR* N = bLaw ? TEXT("Police_Male_03") : ::Who[L % UE_ARRAY_COUNT(::Who)]; bWoman = FCString::Strstr(N, TEXT("Female")) != nullptr; Moves.Load(GetMesh(), N, bWoman); }
FVector2D ADHPerson::Corner(const FIntVector& K) { return FVector2D(K.X * 132. + (K.Z & 1 ? 57.8 : -57.8), K.Y * 80. + (K.Z & 2 ? 31.9 : -31.9)); }

void ADHPerson::SitIn(ADHCar* C, int32 Where)
{
	if (Where == 0) { Sit(C); return; } Car = C; Seat = Where; Mood = EMood::Ride; GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false); AttachToComponent(C->SeatOn(), FAttachmentTransformRules::KeepWorldTransform); SetActorRelativeLocation(C->SeatAt(Where)); SetActorRelativeRotation(FRotator::ZeroRotator); C->Riders.AddUnique(this);
}
void ADHPerson::Sit(ADHCar* C)
{
	Seat = 0;
	Car = C; Mood = EMood::Ride; GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false); AttachToComponent(C->SeatOn(), FAttachmentTransformRules::KeepWorldTransform); SetActorRelativeLocation(C->SeatAt(0)); SetActorRelativeRotation(FRotator::ZeroRotator); C->SetSitter(this);
}
void ADHPerson::StepOut(double S)
{
	Moves.bRide = false; if (!Car) return; ADHCar* C = Car; C->Riders.Remove(this); if (C->Sitter == this) { C->SetSitter(nullptr); C->Throttle = 0.f; C->Brake = 0.f; C->Steer = 0.f; } if (Seat & 1) S = 1.; DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	FVector P = C->OnGround(FVector(S * (C->Size.Y + .6), 0., C->DriverAt.Z)) + FVector(0, 0, 105.); SetActorLocationAndRotation(P, FRotator(0., C->GetActorRotation().Yaw + S * 90., 0.)); SetActorEnableCollision(true); GetCharacterMovement()->SetMovementMode(MOVE_Falling); Mood = bCop ? Chase : bKeep ? Wait : Walk; if (!bCop) Car = nullptr;
	if (ADHCity* City = ADHCity::Get(this)) { City->Nearest(this); City->Sound(TEXT("door_open"), P, .6f); }
}
void ADHPerson::Scare(const FVector& Where, float Long) { if (Mood == Down || Mood == EMood::Ride || Mood >= Fight || bCop || bKeep) return; Mood = Flee; Danger = Where; Fear = FMath::Max(Fear, Long); }

void ADHPerson::KnockDown(const FVector& Push, bool bDead)
{
	if (bPlayerBody) { if (UDHNet* Nt = UDHNet::Get(this)) Nt->Ouch(this, 30.f, Push.GetSafeNormal()); return; } if (Mood == Down || Mood == Held || Mood == Stowed) return; if (bPuppet) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Claim(this); if (Car) StepOut(-1.); Hp = 0.f; Moves.bGuard = false; Mood = Down; bDeadNow = bDead; DownFor = 0.f; if (const ADHNick* Nk = ADHCity::Get(this) ? ADHCity::Get(this)->Nick() : nullptr) { const double Gp = FVector::Dist(Nk->Where(), GetActorLocation()); bRammed = Nk->Car && Gp < 1500.; bHis = Gp < 1800.; if (bHis) if (ADHStory* Sq = ADHStory::Get(this)) Sq->Felled++; bLoaded = false; } GetCharacterMovement()->DisableMovement(); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); USkeletalMeshComponent* M = GetMesh(); M->SetCollisionProfileName(TEXT("Ragdoll")); M->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore); M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); M->SetSimulatePhysics(true); M->SetAllPhysicsLinearVelocity(Push); M->WakeAllRigidBodies();
	if (ADHCity* City = ADHCity::Get(this)) City->Sound(TEXT("bodyfall_0"), GetActorLocation(), 1.f);
}

FVector ADHPerson::Lying() const { return Mood == Down ? GetMesh()->GetComponentLocation() : GetActorLocation(); }
void ADHPerson::Voice(const TCHAR* What) { if (ADHCity* C = ADHCity::Get(this)) { const int32 T = bWoman ? 4 + Throat % 3 : Throat; if (!FCString::Strcmp(What, TEXT("hurt"))) C->Sound(*FString::Printf(TEXT("hurt_%d_%d"), T, FMath::RandRange(0, 4)), GetActorLocation(), .8f); else if (!FCString::Strcmp(What, TEXT("effort"))) C->Sound(*FString::Printf(TEXT("effort_%d_%d"), Throat, FMath::RandRange(0, 1)), GetActorLocation(), .6f); else if (!FCString::Strcmp(What, TEXT("fear"))) C->Sound(*FString::Printf(TEXT("fear_%s_%d"), bWoman ? TEXT("w") : TEXT("m"), FMath::RandRange(0, 5)), GetActorLocation(), .8f); else C->Sound(*FString::Printf(TEXT("fall_%d_%d"), T, FMath::RandRange(0, 1)), GetActorLocation(), .8f); } }
bool ADHPerson::Hurt(float Much, const FVector& Way, bool bDeadly)
{
	if (bPlayerBody) { if (UDHNet* Nt = UDHNet::Get(this)) Nt->Ouch(this, Much * .5f, Way); return false; } if (Mood == Down || Mood == Held || Mood == Stowed) return false; if (bPuppet) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Claim(this); Hp -= Much; Moves.Hurt = 1.f; Moves.HurtSide = FMath::RandBool() ? 1.f : -1.f; Voice(TEXT("hurt")); GetCharacterMovement()->Velocity += Way * 160.; Pause = FMath::Max(Pause, .35f);
	if (Hp <= 0.f) { Voice(TEXT("fall")); KnockDown(Way * 260. + FVector(0, 0, 130.), bDeadly); return true; } if (Mood == EMood::Ride) return false;
	if (bCop || bFoe || (!bKeep && Throat == 0 && !bWoman)) { ADHNick* N = ADHCity::Get(this) ? ADHCity::Get(this)->Nick() : nullptr; if (!bCop && N) Attack(N); } else if (!bKeep) { Mood = Flee; Danger = GetActorLocation() - Way * 300.; Fear = 14.f; Voice(TEXT("fear")); } return false;
}
void ADHPerson::Take(const FString& Blow, const FVector& Way, bool bHeavy)
{
	if (bPlayerBody || Blow.IsEmpty()) return; if (Mood == Down) { FVector V = Blow == TEXT("bar2") ? FVector(55, 80, 25) : Blow == TEXT("bar") ? FVector(70, -85, 25) : FVector(90, 0, 25); if (const FVector* F = FDHArms::Falls(Blow)) V = *F; const FVector Across = FVector(0, 0, 1) ^ Way; /* down the way he was hit */ GetMesh()->AddImpulseToAllBodiesBelow(Way * V.X * 1.2 + Across * V.Y * 1.2 + FVector(0, 0, V.Z * 1.2), TEXT("Bip01-Spine1"), true, true); return; }
	const FVector4f* T = FDHArms::Takes(Blow); const float Push = (T ? T->Z * (bHeavy ? 1.3f : 1.f) : bHeavy ? 4.6f : 2.6f) * 100.f, Stun = FMath::Max(bHeavy ? 1.05f : .34f, T ? T->W : 0.f); if (Mood != EMood::Ride) GetCharacterMovement()->Velocity = Way * Push; Pause = FMath::Max(Pause, Stun); if (T) Moves.HurtSide = T->X > 0.f ? 1.f : -1.f; Moves.Hurt = 1.f;
}
void ADHPerson::Pick(USceneComponent* By)
{
	if (bPuppet) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Claim(this); const bool bWasIn = Mood == Stowed; Mood = Held; if (IsValid(LiesIn) && LiesIn->Laden == this) LiesIn->Laden = nullptr; LiesIn = nullptr; USkeletalMeshComponent* M = GetMesh(); if (!bWasIn) { M->SetSimulatePhysics(false); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform); M->SetRelativeLocationAndRotation(FVector(0, 0, -91.), FRotator(0., -90., 0.)); } SetActorHiddenInGame(false);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); GetCharacterMovement()->DisableMovement(); /* or the two of them push each other across the street */
	Moves.Limp = 1.35f; AttachToComponent(By, FAttachmentTransformRules::SnapToTargetNotIncludingScale); SetActorRelativeLocation(FVector(6., 22., 52.)); SetActorRelativeRotation(FRotator(-8., 180., 0.));
}
void ADHPerson::LayDown(const FVector& At) { if (IsValid(LiesIn) && LiesIn->Laden == this) LiesIn->Laden = nullptr; DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); LiesIn = nullptr; SetActorHiddenInGame(false); FVector Q = At; FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, At + FVector(0, 0, 70.), At - FVector(0, 0, 120.), FCollisionObjectQueryParams(ECC_WorldStatic)) && H.ImpactNormal.Z > .5) Q.Z = FMath::Max(Q.Z, H.ImpactPoint.Z + 97.); SetActorLocationAndRotation(Q, FRotator(0., GetActorRotation().Yaw, 0.), false, nullptr, ETeleportType::TeleportPhysics); Moves.Limp = 0.f; const float D = DownFor; Mood = Wait; KnockDown(FVector(0), bDeadNow); DownFor = D; bKeep = true; }
void ADHPerson::Stow(ADHCar* C) { if (Mood != Held) Pick(C->GetRootComponent()); Mood = Stowed; bLoaded = true; LiesIn = C; if (ADHBike* B = Cast<ADHBike>(C)) { B->Laden = this; Moves.Limp = 1.45f; const FTransform X = B->Across(); AttachToComponent(B->SeatOn(), FAttachmentTransformRules::SnapToTargetNotIncludingScale); SetActorRelativeLocation(X.GetLocation() + FVector(0., 0., 91. - 44.) + X.GetRotation().RotateVector(FVector(-16., 0., 0.))); SetActorRelativeRotation(X.GetRotation()); SetActorHiddenInGame(false); return; } AttachToComponent(C->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale); SetActorHiddenInGame(true); }
void ADHPerson::WakeUp(const FVector& At)
{
	USkeletalMeshComponent* M = GetMesh(); DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); M->SetSimulatePhysics(false); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform); M->SetRelativeLocationAndRotation(FVector(0, 0, -91.), FRotator(0., -90., 0.)); SetActorHiddenInGame(false); LiesIn = nullptr; Moves.Limp = 0.f; Hp = 60.f; DownFor = 0.f; bDeadNow = false; SetActorLocationAndRotation(At + FVector(0, 0, 95.), FRotator(0., GetActorRotation().Yaw, 0.)); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); SetActorEnableCollision(true); GetCharacterMovement()->SetMovementMode(MOVE_Falling); Mood = Wait;
}

/** To a place on foot, round whatever stands in the way. */
void ADHPerson::Stroll(const FVector& G, float Speed, float Dt)
{
	const FVector P = GetActorLocation(); FVector D = (G - P).GetSafeNormal2D(); if (D.IsZero()) return; FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHStroll), false, this); if (Foe.IsValid()) Q.AddIgnoredActor(Foe.Get()); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_PhysicsBody); O.AddObjectTypesToQuery(ECC_Pawn);
	const double Far = FMath::Min(140., FVector::Dist2D(P, G)); if (GetWorld()->SweepSingleByObjectType(H, P, P + D * Far, FQuat::Identity, O, FCollisionShape::MakeSphere(24.f), Q)) D = (D * .3 + FVector(-D.Y, D.X, 0.) * Side).GetSafeNormal(); if (GetVelocity().SizeSquared2D() < 900.) { Stuck += Dt; if (Stuck > 1.1f) { Side = -Side; Stuck = 0.f; } } else Stuck = 0.f; GetCharacterMovement()->MaxWalkSpeed = Speed * 100.f; AddMovementInput(D);
}
void ADHPerson::Brawl(float Dt)
{
	AActor* A = Foe.Get(); ADHNick* N = Cast<ADHNick>(A); ADHPerson* O = Cast<ADHPerson>(A); if (!A || (O && (O->Mood == Down || O->Mood == Held || O->Mood == Stowed)) || (N && N->Hp <= 0.f)) { Mood = Wait; Foe = nullptr; Moves.bGuard = false; if (!bKeep) { Mood = Walk; ADHCity::Get(this)->Nearest(this); } return; }
	const FVector P = GetActorLocation(), T = N ? N->Where() : A->GetActorLocation(); const double D = FVector::Dist2D(P, T); Moves.bGuard = D < 450.; Pause -= Dt; if (N && N->Car) { if (D > 1200. && !bKeep) { Mood = Walk; ADHCity::Get(this)->Nearest(this); } else if (D > 260. && FMath::Abs(N->Car->Speed) < 6.f) Stroll(T, 4.4f, Dt); return; }
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0., (T - P).Rotation().Yaw, 0.), Dt, 8.f)); if (D > 135.) { Stroll(T, D > 450. ? 4.6f : 2.2f, Dt); return; } if (Pause <= 0.f && Moves.Blow == 0) { Moves.Hit(bArmed ? 3 : FMath::RandRange(1, 2), bArmed ? 1.7f : 2.2f); Pause = FMath::FRandRange(.7f, 1.7f); Voice(TEXT("effort")); }
}

void ADHPerson::Choose()
{
	ADHCity* City = ADHCity::Get(this); if (!City) return; const FIntVector Old = From; From = To; TArray<FIntVector> O; City->Links(From, O); O.RemoveAll([&](const FIntVector& K) { return K == Old; }); if (O.Num()) To = O[FMath::RandRange(0, O.Num() - 1)]; else To = Old;
	Aside = FVector2D(FMath::FRandRange(-.7, .7), FMath::FRandRange(-.7, .7)); Stuck = 0.f;
}

void ADHPerson::Tick(float Dt)
{
	Super::Tick(Dt); ADHCity* City = ADHCity::Get(this); if (!City) return;
	if (ADHTown* T = ADHTown::Get(this)) if (Mood != EMood::Ride && Mood != Held && Mood != Stowed && Remote <= 0.f) { const bool bGround = T->Loaded(Mood == Down ? GetMesh()->GetComponentLocation() : GetActorLocation()); if (bGround == bAdrift) { bAdrift = !bGround; if (Mood == Down) { GetMesh()->SetEnableGravity(bGround); if (bGround) GetMesh()->WakeAllRigidBodies(); else { GetMesh()->SetAllPhysicsLinearVelocity(FVector(0)); GetMesh()->PutAllRigidBodiesToSleep(); } } else if (bGround) GetCharacterMovement()->SetMovementMode(MOVE_Walking); else GetCharacterMovement()->DisableMovement(); } if (bAdrift) return; }
	if (Mood == Down) // whoever came off a motorcycle gets up again, and has something to say about it
	{
		DownFor += Dt; if (bShaken && !bDeadNow && !bPuppet && !bTied && DownFor > 3.6f && GetMesh()->GetPhysicsLinearVelocity().Size() < 60.) { bShaken = false; FVector At = Lying(); FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, At + FVector(0, 0, 60.), At - FVector(0, 0, 200.), FCollisionObjectQueryParams(ECC_WorldStatic))) At = H.ImpactPoint; WakeUp(At); if (bCop) Mood = Chase; else if (!bKeep) { City->Nearest(this); Mood = Walk; ADHNick* N = City->Nick(); if (N && Throat == 0 && !bWoman && FVector::Dist(N->Where(), At) < 1800.) Attack(N); else Scare(N ? N->Where() : At, 9.f); } } return;
	}
	if (Mood == Stowed) { if (LiesIn && LiesIn->IsBike()) Moves.Step(GetMesh(), Dt, 0.f, true); return; } if (Mood == Held) { Moves.Step(GetMesh(), Dt, 0.f, true); return; }
	if (Moves.Step(GetMesh(), Dt, Mood == EMood::Ride ? 0.f : Remote > 0.f ? Remote : float(GetVelocity().Size2D()) * .01f, Mood == EMood::Ride || bSitting) && Mood == Fight && Foe.IsValid())
	{
		const FVector W = (Foe->GetActorLocation() - GetActorLocation()); if (W.Size2D() < 165.) { City->Sound(*FString::Printf(TEXT("punch_%d"), FMath::RandRange(0, 9)), Foe->GetActorLocation(), .9f); const float M = (bArmed ? 17.f : 8.f) * Might; if (ADHNick* N = Cast<ADHNick>(Foe.Get())) N->Hurt(M, W.GetSafeNormal2D()); else if (ADHPerson* O = Cast<ADHPerson>(Foe.Get())) O->Hurt(M * 1.6f, W.GetSafeNormal2D()); } else City->Sound(TEXT("whoosh"), GetActorLocation(), .4f);
	}
	if (Mood == EMood::Ride) return;
	const FVector P = GetActorLocation(); UCharacterMovementComponent* M = GetCharacterMovement();
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) // is a car about to hit, or hitting?
	{
		if ((bPuppet && !It->bPlayer) || (It->bPuppet && !bPuppet)) continue; const FVector V = It->GetVelocity(); if (V.SizeSquared2D() < 250. * 250. || *It == Car) continue; const FVector D = P - It->GetActorLocation(); if (D.SizeSquared2D() > 1500. * 1500. || FMath::Abs(D.Z) > 250.) continue;
		const FVector L = It->GetActorTransform().InverseTransformPositionNoScale(P); if (FMath::Abs(L.X) < It->Size.X * 50. + 25. && FMath::Abs(L.Y) < It->Size.Y * 100. + 22.) { const float S = V.Size() * .01f; City->Struck(this, *It, S); KnockDown(V * .85 + FVector(0, 0, 160. + S * 14.), S > 11.f); return; }
		const FVector N = V.GetSafeNormal2D(); const double Ahead = D | N, Off = FMath::Abs(D.X * N.Y - D.Y * N.X); if (Ahead > 0. && Ahead < V.Size2D() * 1.1 && Off < 190. && !bCop) { Mood = Flee; Fear = FMath::Max(Fear, 1.2f); Danger = P - (D - N * Ahead).GetSafeNormal2D() * 300.; }
	}
	if (bPuppet || bPlayerBody) { if (bCop && bPuppet && City->Wanted > 0 && City->Nick() && FVector::Dist(P, City->Nick()->Where()) < 170. && City->Nick()->GetVelocityNow() < 1.5f) City->Grabbing(Dt); return; } if (Mood == Fight) { Brawl(Dt); return; } if (Mood == Wait) return; if (Mood == Go) { if (There(60.f)) { Mood = Wait; return; } Stroll(Goal, GoPace, Dt); return; }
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
