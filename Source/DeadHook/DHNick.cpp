#include "DHNick.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHDocks.h"
#include "Kismet/GameplayStatics.h"
#include "DHBadge.h"
#include "DHDog.h"
#include "DHKeep.h"
#include "DHRoofs.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHThing.h"
#include "DHTow.h"
#include "DHTown.h"
#include "DHGarage.h"
#include "DHHud.h"
#include "DHNet.h"
#include "DHUnder.h"
#include "Dom/JsonObject.h"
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

static bool Phaseless(const ADHStory* S) { return !S || S->Phase == ADHStory::Play || S->Phase == ADHStory::Off || S->Phase == ADHStory::Ending; }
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
	if (!C || Car || Hp <= 0.f) return; if (Carrying()) DropIt(); Way.Reset(); LastCar = C;
	ADHCity* City = ADHCity::Get(this); if (C->bPuppet) { if (C->Sitter && C->Sitter->bPlayerBody) return; if (C->bTheirs) { if (City) City->Tell(TEXT("That one belongs to a friend")); return; } if (UDHNet* Nt = UDHNet::Get(this)) Nt->Claim(C); } if (C->bHitched) return; if (City) City->Sound(TEXT("door_close"), C->GetActorLocation(), .7f);
	if (ADHPerson* P = C->Sitter) { P->StepOut(-1.); if (City) { City->People.Add(P); C->bStolen = true; City->Took(C); } P->Scare(C->GetActorLocation(), 8.f); } else if (!C->bStolen && !C->bMine && C->Kind != TEXT("tow")) { C->bStolen = true; if (City && C->bLocked) City->Sound(TEXT("glass"), C->GetActorLocation(), .7f); if (C->bAlarm) C->Alarm = 14.f; if (City) City->Crime(.5f, C->GetActorLocation(), TEXT("Somebody saw you take it")); }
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
	Super::Tick(Dt); { ADHTown* T = ADHTown::Get(this); if (!T || T->Ready()) Clock += Dt; } if (Snapped < Snaps.Num() && Clock >= Snaps[Snapped]) FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectDir(), FString::Printf(TEXT(".cache/shots/%s_%d.png"), Script.IsEmpty() ? TEXT("auto") : *Script, ++Snapped)), true, false); ADHCity* City = ADHCity::Get(this); bool bTow = false; APlayerController* PC = Cast<APlayerController>(GetController()); if (!PC) return;
	float F = 0.f, R = 0.f, Lx = 0.f, Ly = 0.f, Gas = 0.f, Stop = 0.f; bool bRun = false, bHand = false, bUse = false, bUseDown = false, bTowDown = false, bHitL = false, bHitR = false; bBlock = bAiming = false; UDHState* St = UDHState::Get(this); ADHStory* Story = ADHStory::Get(this);
	auto On = [PC](const FKey& K) { return PC->IsInputKeyDown(K); }; auto Ax = [PC](const FKey& K) { const float V = PC->GetInputAnalogKeyState(K); return FMath::Abs(V) < .16f ? 0.f : V; };
	const bool bMonkey = Script == TEXT("monkey") || Script == TEXT("flow"); if (bMonkey) SetTickableWhenPaused(true); const bool bKeys = Script.IsEmpty() || bMonkey; if (bMonkey) Act(City, F, R, Gas, Stop, bHand, bRun); if (bMenu && bKeys) {} else if (bKeys)
	{
		F = float(On(EKeys::W) || On(EKeys::Up)) - float(On(EKeys::S) || On(EKeys::Down)); R = float(On(EKeys::D) || On(EKeys::Right)) - float(On(EKeys::A) || On(EKeys::Left)); Gas = FMath::Max(F, 0.f); Stop = FMath::Max(-F, 0.f);
		F = FMath::Clamp(F + Ax(EKeys::Gamepad_LeftY), -1.f, 1.f); R = FMath::Clamp(R + Ax(EKeys::Gamepad_LeftX), -1.f, 1.f); Gas = FMath::Max(Gas, PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)); Stop = FMath::Max(Stop, PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis));
		PC->GetInputMouseDelta(Lx, Ly); { const float Tn = St ? St->Turn : 1.f; Lx *= Tn; Ly *= Tn * (St && St->bInvert ? -1.f : 1.f); } Lx = Lx * 1.6f + Ax(EKeys::Gamepad_RightX) * 170.f * Dt; Ly = Ly * 1.6f + Ax(EKeys::Gamepad_RightY) * 110.f * Dt;
		bRun = On(EKeys::LeftShift) || On(EKeys::Gamepad_LeftThumbstick) || On(EKeys::Gamepad_FaceButton_Bottom); bHand = On(EKeys::SpaceBar) || On(EKeys::Gamepad_FaceButton_Bottom); bUse = PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top);
		bTow = PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left); if (Car && PC->WasInputKeyJustPressed(EKeys::H) && City) City->Sound(TEXT("horn"), Car->GetActorLocation(), 1.f, Car->Mass > 3000.f ? .75f : 1.f);
		bUseDown = On(EKeys::E) || On(EKeys::Gamepad_FaceButton_Top); bTowDown = On(EKeys::F) || On(EKeys::Gamepad_FaceButton_Left); if (Car && PC->WasInputKeyJustPressed(EKeys::L)) Car->bLightsOn = !Car->bLightsOn; bAiming = !Car && St && St->Hand == TEXT("pistol") && On(EKeys::RightMouseButton); bBlock = !Car && !bAiming && (On(EKeys::RightMouseButton) || On(EKeys::Gamepad_LeftShoulder)); bHitL = !Car && (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || PC->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder)); bHitR = !Car && PC->WasInputKeyJustPressed(EKeys::Q); if (!Car && PC->WasInputKeyJustPressed(EKeys::G)) DropIt(420.f);
		if (St && PC->WasInputKeyJustPressed(EKeys::One)) St->Hand = TEXT(""); if (St && PC->WasInputKeyJustPressed(EKeys::Two) && St->Arms.Contains(TEXT("bat"))) St->Hand = TEXT("bat"); if (St && PC->WasInputKeyJustPressed(EKeys::Three) && St->Arms.Contains(TEXT("pistol"))) St->Hand = TEXT("pistol"); if (!Car && PC->WasInputKeyJustPressed(EKeys::SpaceBar) && !Carrying()) Jump();
	}
	else
	{
		Act(City, F, R, Gas, Stop, bHand, bRun);
	}
	if (Hp <= 0.f) { F = R = Gas = 0.f; bUse = bTow = bHitL = bHitR = false; } else if (Clock - LastHurt > 7.) Hp = FMath::Min(100.f, Hp + Dt * 5.f); Shake = FMath::Max(0.f, Shake - Dt * 2.5f); Shot -= Dt; if (Car && Car->Knock > .55f) Shake = FMath::Max(Shake, .5f);
	if (bHitL) { if (Carrying()) DropIt(720.f); else if (bAiming) Shoot(); else Punch(St && St->Hand == TEXT("bat") ? 3 : 1 + (Fist++ & 1)); } if (bHitR && !Carrying()) Punch(4); Moves.bGuard = bBlock; Moves.bAim = bAiming; Moves.Up = FMath::DegreesToRadians(Pitch); Moves.bCarry = Thing != nullptr;
	if (City && City->Fade > 0.f) { F = R = Gas = 0.f; Stop = Car ? 1.f : 0.f; } if (ADHDocks* Dk = ADHDocks::Get(this)) if (Dk->bSeated) { Dk->Steer(R, F, bMenu ? 0.f : float(bRun) - float(bHand)); F = R = 0.f; bRun = false; }
	Yaw += Lx; Pitch = FMath::Clamp(Pitch + Ly, -65.f, 35.f); Quiet = FMath::Abs(Lx) + FMath::Abs(Ly) > .01f ? 0.f : Quiet + Dt;
	Hint.Reset(); Hint2.Reset(); HoldPart = 0.f; TArray<FDHOffer> E, Fs; if (!bMenu && Hp > 0.f && Phaseless(Story)) Offers(E, Fs); E.Sort([](const FDHOffer& A, const FDHOffer& B) { return A.Rank < B.Rank; }); Fs.Sort([](const FDHOffer& A, const FDHOffer& B) { return A.Rank < B.Rank; });
	if (E.Num()) { Hint = TEXT("E   ") + E[0].Text; if (Last != E[0].Text) { Last = E[0].Text; Pressed = 0.f; } if (E[0].Hold > 0.f) { Pressed = bUseDown ? Pressed + Dt : 0.f; HoldPart = Pressed / E[0].Hold; if (HoldPart >= 1.f) { Pressed = -1e3f; bUse = false; E[0].Do(); return; } if (HoldPart < 0.f) HoldPart = 0.f; if (bUse) bUse = false; } else if (bUse) { bUse = false; E[0].Do(); return; } } else { Last.Reset(); Pressed = 0.f; }
	if (Fs.Num()) { Hint2 = TEXT("F   ") + Fs[0].Text; if (Fs[0].Hold > 0.f) { PressedF = bTowDown ? PressedF + Dt : 0.f; HoldPart = FMath::Max(HoldPart, FMath::Max(0.f, PressedF / Fs[0].Hold)); if (PressedF >= Fs[0].Hold) { PressedF = -1e3f; Fs[0].Do(); return; } } else if (bTow) { Fs[0].Do(); return; } } else PressedF = 0.f;
	if (Way.Num()) { const FVector P = GetActorLocation(), D = Way[0] - P; if (D.Size() < 14.) { Way.RemoveAt(0); if (!Way.Num()) { SetActorEnableCollision(true); GetCharacterMovement()->SetMovementMode(MOVE_Falling); } } else { SetActorLocation(P + D.GetSafeNormal() * FMath::Min(D.Size(), 230. * Dt)); if (D.SizeSquared2D() > 100.) SetActorRotation(FRotator(0., D.Rotation().Yaw, 0.)); } F = R = 0.f; }
	if (Car)
	{
		if (bUse) { GetOut(); return; }
		if (UDHTow* G = Car->Gear) { if (Hint2.IsEmpty()) { Hint2 = G->Offer(); if (bTow) G->Use(); } if (G->Busy()) { Gas = Stop = 0.f; bHand = true; } if (City && G->Step == UDHTow::Held && (FVector2D(Car->GetActorLocation()) * .01 - ADHCity::Yard).Size() < 14.) Hint2 = TEXT("F   Drop it for Kessler"); }
		Car->Throttle = Gas; Car->Brake = Stop; Car->Steer = R; Car->bHandbrake = bHand; const float Cy = Car->GetActorRotation().Yaw; if (Quiet > 1.2f && FMath::Abs(Car->Speed) > 1.5f) { Yaw += FMath::FindDeltaAngleDegrees(Yaw, Cy) * FMath::Min(1.f, Dt * 2.6f); Pitch = FMath::FInterpTo(Pitch, -10.f, Dt, 1.5f); }
		Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, float(Car->Size.X) * 105.f + (Car->Gear && Car->Gear->Load ? 420.f : 0.f) + FMath::Abs(Car->Speed) * 4.f, Dt, 4.f); Arm->SetWorldLocation(Car->GetActorLocation() + FVector(0, 0, 95.)); Arm->SocketOffset = FVector(0, 0, 40.); Eye->SetFieldOfView(FMath::FInterpTo(Eye->FieldOfView, (St ? St->Fov : 74.f) + FMath::Abs(Car->Speed) * .35f, Dt, 3.f));
	}
	else
	{
		const FRotator Y(0., Yaw, 0.); FVector D = Y.RotateVector(FVector(F, R, 0.)); GetCharacterMovement()->MaxWalkSpeed = Body ? 120.f : Thing ? (bRun ? 270.f : 165.f) : bBlock || bAiming ? 140.f : bRun ? 520.f : 175.f; GetCharacterMovement()->bOrientRotationToMovement = !(bBlock || bAiming || Moves.Blow); if (bBlock || bAiming || Moves.Blow) SetActorRotation(FMath::RInterpTo(GetActorRotation(), Y, Dt, 14.f)); if (D.SizeSquared() > .01) AddMovementInput(D.GetClampedToMaxSize(1.));
		ADHCar* N = Nearest(2.6f); if (N && !Carrying() && Hint.IsEmpty()) { Hint = N->Sitter ? TEXT("E   Pull them out") : N->bStolen || N->bMine || N == (City ? City->Truck.Get() : nullptr) || !N->bLocked ? TEXT("E   Get in") : TEXT("E   Break in"); if (bUse) { GetIn(N); return; } }
		const UDHUnder* Un = UDHUnder::Get(this); const bool bRide = Un && Un->Riding >= 0; if (bRide) Pitch = FMath::Clamp(Pitch, -12.f, 14.f); Arm->SetRelativeLocation(FVector(0, 0, bRide ? 50. : 62.)); Arm->bEnableCameraLag = !bRide; const bool bTable = ADHKeep::Get(this) && ADHKeep::Get(this)->Talking(); if (bTable) F = R = 0.f; Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, bRide ? 95.f : bTable ? 120.f : bAiming ? 130.f : Un && Un->bBelow ? 175.f : 250.f, Dt, bRide ? 30.f : 6.f); Arm->SocketOffset = bTable ? FVector(0., 66., 12.) : FVector(0., 42., 8.); Eye->SetFieldOfView(FMath::FInterpTo(Eye->FieldOfView, bAiming ? 58.f : St ? St->Fov : 74.f, Dt, 6.f));
	}
	GetMesh()->SetOwnerNoSee(!Car && FVector::Dist(Eye->GetComponentLocation(), GetActorLocation() + FVector(0, 0, 65.)) < 62.); // backed against a wall: look past him, not through him
	Arm->SetWorldRotation(FRotator(Pitch + FMath::Sin(Clock * 47.) * Shake * 1.2, Yaw + FMath::Sin(Clock * 39.) * Shake * 1.2, 0.)); if (Moves.Step(GetMesh(), Dt, Car ? 0.f : float(GetVelocity().Size2D()) * .01f, Car != nullptr)) Swing();
	if (!Car && GetVelocity().SizeSquared2D() > 2500.) { Foot += float(GetVelocity().Size2D()) * Dt; if (Foot > (bRun ? 135.f : 78.f)) { Foot = 0.f; if (City) City->Sound(*FString::Printf(TEXT("step_%d"), FMath::RandRange(0, 5)), GetActorLocation() - FVector(0, 0, 90.), .22f); } }
}


float ADHNick::GetVelocityNow() const { return Car ? FMath::Abs(Car->Speed) : float(GetVelocity().Size()) * .01f; }
FVector ADHNick::Looking() const { return FRotator(Pitch, Yaw, 0.).Vector(); }
void ADHNick::Put(const FVector& At, float To) { if (Car) GetOut(true); Way.Reset(); GetCharacterMovement()->StopMovementImmediately(); SetActorEnableCollision(true); SetActorLocationAndRotation(At, FRotator(0., To, 0.), false, nullptr, ETeleportType::TeleportPhysics); GetCharacterMovement()->SetMovementMode(MOVE_Falling); Yaw = To; Pitch = -8.f; }
static FString DoorName(const FString& T) { return T.StartsWith(TEXT("cell")) ? FString::Printf(TEXT("door of room %d"), FCString::Atoi(*T.Mid(4)) + 1) : T == TEXT("shake") ? FString(TEXT("door to the back room")) : T == TEXT("armory") ? FString(TEXT("weapons room")) : T == TEXT("roof") ? FString(TEXT("door to the roof")) : T.ToLower(); }
void ADHNick::Along(const TArray<FVector>& P) { if (!P.Num()) return; Way = P; GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false); }
void ADHNick::Dress(bool b) { if (b == bBlue) return; bBlue = b; Moves.Load(GetMesh(), b ? TEXT("Police_Male_03") : TEXT("Nick"), false); }
void ADHNick::DropIt(float Throw)
{
	const FVector F = GetActorForwardVector(); if (Thing) { ADHThing* T = Thing; Thing = nullptr; T->Let(GetActorLocation() + F * 62. + FVector(0, 0, Throw > 0.f ? 45. : -10.), Throw > 0.f ? Looking() * Throw + FVector(0, 0, 160.) : FVector(0)); if (Throw > 500.f) for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { const FVector D = It->GetActorLocation() - GetActorLocation(); if (It->Mood != ADHPerson::Down && D.Size() < 750. && (D.GetSafeNormal2D() | Looking().GetSafeNormal2D()) > .965) { It->Hurt(26.f, F); break; } } } if (Body) { ADHPerson* B = Body; Body = nullptr; B->LayDown(GetActorLocation() + F * 75. + FVector(0, 0, 10.)); }
}
void ADHNick::Hurt(float M, const FVector& W)
{
	if (Hp <= 0.f || Car) return; ADHCity* City = ADHCity::Get(this); if (bBlock && (W | GetActorForwardVector()) < -.2) { M *= .18f; if (City) City->Sound(TEXT("block"), GetActorLocation(), .8f); } else { Moves.Hurt = 1.f; Moves.HurtSide = FMath::RandBool() ? 1.f : -1.f; if (City) City->Sound(*FString::Printf(TEXT("hurt_0_%d"), FMath::RandRange(0, 3)), GetActorLocation(), .7f); } Shake = FMath::Max(Shake, M * .05f); LastHurt = Clock; Hp -= M; if (Hp <= 0.f) { Hp = 0.f; DropIt(); if (City) { City->Tell(TEXT("KNOCKED OUT"), 4.f); City->bHospital = true; City->Fade = 4.f; } }
}
void ADHNick::Punch(int32 W) { if (Moves.Blow || Way.Num()) return; Moves.Hit(W, W == 3 ? 1.9f : W == 4 ? 1.8f : 3.f); if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("whoosh"), GetActorLocation(), .5f); }
/** A blow of Nick's lands on whoever stands closest in front. */
void ADHNick::Swing()
{
	ADHCity* City = ADHCity::Get(this); ADHPerson* Best = nullptr; double B = 185.; const FVector F = GetActorForwardVector(); for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { if (It->Mood == ADHPerson::Down || It->Mood == ADHPerson::Held || It->Mood == ADHPerson::Stowed || It->Mood == ADHPerson::Ride) continue; const FVector D = It->GetActorLocation() - GetActorLocation(); if (FMath::Abs(D.Z) < 120. && D.Size2D() < B && (D.GetSafeNormal2D() | F) > .45) { B = D.Size2D(); Best = *It; } } if (!City) return;
	if (Best) { const float M = Moves.Blow == 3 ? 42.f : Moves.Blow == 4 ? 9.f : 17.f; City->Sound(Moves.Blow == 3 ? TEXT("bat") : *FString::Printf(TEXT("punch_%d"), FMath::RandRange(0, 9)), Best->GetActorLocation(), 1.f); Shake = FMath::Max(Shake, .25f); const bool bInnocent = !Best->bFoe && !Best->bKeep; Best->Hurt(M, F); if (Moves.Blow == 4) Best->LaunchCharacter(F * 420. + FVector(0, 0, 90.), true, true); if (Best->bCop) City->Crime(1.f, GetActorLocation(), TEXT("You hit an officer")); else if (bInnocent) City->Crime(.35f, GetActorLocation(), TEXT("They saw that")); return; }
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < It->Size.X * 50. + 60. && ((It->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() | F) > .5) { It->Hp = FMath::Max(1.f, It->Hp - (Moves.Blow == 3 ? 6.f : 1.f)); City->Sound(Moves.Blow == 3 ? TEXT("glass") : TEXT("bodyfall"), It->GetActorLocation(), .7f); break; }
}
void ADHNick::Shoot()
{
	UDHState* St = UDHState::Get(this); ADHCity* City = ADHCity::Get(this); if (Shot > 0.f || !St || !City) return; Shot = .38f; if (St->Ammo <= 0) { City->Sound(TEXT("gun_dry"), GetActorLocation(), .8f); return; } St->Ammo--; City->Sound(TEXT("shot_revolver"), GetActorLocation(), 1.f); Shake = .6f; Pitch += 1.6f; FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHShot), false, this); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_Pawn); O.AddObjectTypesToQuery(ECC_PhysicsBody); const FVector A = Eye->GetComponentLocation(), D = Eye->GetForwardVector();
	if (GetWorld()->LineTraceSingleByObjectType(H, A + D * 150., A + D * 9000., O, Q)) { if (ADHPerson* P = Cast<ADHPerson>(H.GetActor())) P->Hurt(60.f, D, true); else if (ADHCar* C = Cast<ADHCar>(H.GetActor())) { C->Hp -= 7.f; City->Sound(TEXT("glass"), H.ImpactPoint, .8f); } } City->Crime(1.1f, GetActorLocation(), TEXT("Everybody heard that")); for (ADHPerson* P : City->People) if (IsValid(P)) P->Scare(GetActorLocation(), 12.f);
}
/** Ladders and fire escapes, up and down. */
void ADHNick::Climbs(TArray<FDHOffer>& Out)
{
	ADHTown* T = ADHTown::Get(this); if (!T || Carrying()) return; const FIntPoint C0 = ADHTown::CellOf(GetActorLocation()); const FTransform X = T->Frame(C0); const FVector Me = X.InverseTransformPosition(GetActorLocation() - FVector(0, 0, 88.)) * .01; for (const TArray<FVector>& P : T->Climbs(C0)) { const double A = FVector::Dist(P[0], Me), B = FVector::Dist(P.Last(), Me); if (FMath::Min(A, B) > 1.7) continue; const bool bUp = A <= B; Out.Add({ (P[0].Z < P.Last().Z) == bUp ? TEXT("Climb up") : TEXT("Climb down"), 0.f, 3. + FMath::Min(A, B), [this, P, X, bUp] { Way.Reset(); for (int32 I = 0; I < P.Num(); I++) Way.Add(X.TransformPosition(P[bUp ? I : P.Num() - 1 - I] * 100.) + FVector(0, 0, 95.)); GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false); } }); return; }
}
/** Everything the hands could do here. */
void ADHNick::Offers(TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	ADHCity* City = ADHCity::Get(this); if (!City || Way.Num()) return; if (ADHStory* S = ADHStory::Get(this)) S->Offers(E); if (UDHGarage* G = UDHGarage::Get(this)) G->Offers(this, E, F); if (ADHDocks* Dk = ADHDocks::Get(this)) { Dk->Offers(this, E, F); if (Dk->bSeated) return; } if (UDHUnder* U = UDHUnder::Get(this)) { U->Offers(this, E); if (U->Riding >= 0) return; } if (ADHBadge* Bg = ADHBadge::Get(this)) Bg->Offers(this, E, F); if (Car) return; const FVector Me = GetActorLocation(), Fw = GetActorForwardVector();
	if (ADHKeep* Kp = ADHKeep::Get(this)) { if (Kp->Talking()) { E.Reset(); F.Reset(); return; } Kp->Offers(this, E, F, Carrying()); } if (ADHDog* Dg = ADHDog::Get(this)) Dg->Offers(this, E, F); if (ADHRoofs* Rf = ADHRoofs::Get(this)) Rf->Offers(this, E, F);
	if (Carrying()) { E.Add({ Body ? TEXT("Lay them down") : TEXT("Put it down"), 0.f, 9., [this] { DropIt(); } }); for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (!It->Sitter && FVector::Dist2D(It->Trunk(), Me) < 190.) { ADHCar* C = *It; E.Add({ C->Kind == TEXT("tow") ? TEXT("Put it on the truck") : Body ? TEXT("Put them in the trunk") : TEXT("Put it in the trunk"), 0.f, 1., [this, C] { if (Thing) Thing->Stow(C); if (Body) Body->Stow(C); Thing = nullptr; Body = nullptr; LastCar = C; if (ADHCity* Q = ADHCity::Get(this)) Q->Sound(TEXT("door_close"), C->GetActorLocation(), .8f, .85f); } }); break; } return; }
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { ADHPerson* P = *It; if (!(P->bFoe || P->bCop) || (P->Mood != ADHPerson::Wait && P->Mood != ADHPerson::Go && P->Mood != ADHPerson::Walk) || P->Car) continue; const FVector D = P->GetActorLocation() - Me; if (D.Size() < 135. && (P->GetActorForwardVector() | D.GetSafeNormal()) > .3) { F.Add({ TEXT("Put them to sleep"), .7f, -8., [this, P] { P->Voice(TEXT("effort")); P->KnockDown(FVector(0, 0, -20.), false); if (ADHCity* Q = ADHCity::Get(this)) Q->Sound(TEXT("whoosh"), P->GetActorLocation(), .4f); } }); break; } }
	for (TActorIterator<ADHThing> It(GetWorld()); It; ++It) { if (It->bHeld) continue; const bool bIn = IsValid(It->LiesIn); const double D = FVector::Dist2D(bIn ? It->LiesIn->Trunk() : It->GetActorLocation(), Me); if (D < (bIn ? 175. : 135.) && FMath::Abs(It->GetActorLocation().Z - Me.Z) < 220. && It->Mesh->IsSimulatingPhysics() != bIn) { ADHThing* T = *It; E.Add({ (bIn ? TEXT("Take out the ") : TEXT("Pick up the ")) + T->Title, 0.f, (bIn ? 2.5 : 1.) + D * .003, [this, T] { T->Hold(GetRootComponent()); Thing = T; } }); } }
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { ADHPerson* P = *It; const bool bIn = P->Mood == ADHPerson::Stowed; if (!bIn && P->Mood != ADHPerson::Down) continue; if (bIn && !IsValid(P->LiesIn)) continue; const double D = FVector::Dist2D(bIn ? P->LiesIn->Trunk() : P->Lying(), Me); if (D < (bIn ? 175. : 185.)) E.Add({ bIn ? TEXT("Pull them out of the trunk") : TEXT("Pick them up"), .5f, (bIn ? 3. : 2.) + D * .003, [this, P] { P->Pick(GetRootComponent()); Body = P; } }); }
	if (ADHTown* T = ADHTown::Get(this)) for (ADHDoor* D : T->Doors) if (D && D->Want < .5f && FVector::Dist(D->Middle(), Me) < 230. + D->Wide * 20.) { E.Add({ D->Locked.IsEmpty() ? D->Title.IsEmpty() ? FString(TEXT("Open the door")) : TEXT("Open the ") + DoorName(D->Title) : D->Locked, 0.f, 4., [this, D] { if (D->Locked.IsEmpty()) { D->Push(GetActorLocation(), 5.f); if (ADHCity* Q = ADHCity::Get(this)) Q->Sound(TEXT("door_open"), D->Middle(), .5f); } } }); break; }
	Climbs(E); (void)Fw; (void)F;
}

/** Scripted runs for the tests: tow, chase, town, drive and walk. */
void ADHNick::Act(ADHCity* City, float& F, float& R, float& Gas, float& Stop, bool& bHand, bool& bRun)
{
	APlayerController* PC = Cast<APlayerController>(GetController()); const double T = Clock, In = T - StageAt; double Long = 12.; auto Next = [&](const TCHAR* Say) { UE_LOG(LogTemp, Display, TEXT("ACT %s stage %d done at %.1f: %s"), *Script, Stage, T, Say); Stage++; StageAt = T; };
	ADHCar* Truck = City ? City->Truck.Get() : nullptr; UDHTow* G = Truck ? Truck->Gear.Get() : nullptr;
	if (Script == TEXT("walk")) { F = T > 1.5 && T < 9. ? 1.f : 0.f; bRun = T > 5.; }
	else if (Script == TEXT("drive")) { if (T > 1. && !Car && T < 11.) GetIn(Truck); Gas = T > 2. && T < 7. ? 1.f : 0.f; R = T > 4. && T < 4.6 ? -.5f : T > 4.6 && T < 5.2 ? .5f : 0.f; Stop = T > 7. && T < 9.2 ? 1.f : 0.f; if (T > 10.5 && Car) GetOut(true); }
	else if (Script == TEXT("town")) Long = 60.;
	else if (Script == TEXT("cross") && Truck) // right across the city by the streets, with the keys
	{
		Long = 210.; static const int32 Rt[][2] = { { 1, 0 }, { 3, 0 }, { 3, 2 }, { 5, 2 }, { 5, -2 }, { 2, -2 }, { 2, 3 }, { -2, 3 }, { -2, -3 }, { 0, -3 }, { 0, 0 } }; if (Stage == 0) { if (T > 1.) { Truck->Place(FVector(0., -3820., 5.), FVector(1, 0, 0)); GetIn(Truck); Next(TEXT("rolling")); } }
		else if (Stage <= int32(UE_ARRAY_COUNT(Rt)) && Car) { const FVector2D A = ADHCity::Crossing(Rt[Stage - 1][0], Rt[Stage - 1][1]), P = FVector2D(Car->GetActorLocation()) * .01, D = A - P; const FVector2D H = FMath::Abs(D.X) > FMath::Abs(D.Y) ? FVector2D(FMath::Sign(D.X), 0) : FVector2D(0, FMath::Sign(D.Y)); const FVector2D R2(-H.Y, H.X); const double Off = (P - A) | R2; const FVector2D Aim = H * 12. + R2 * (1.9 - Off); const double An = FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw, FMath::RadiansToDegrees(FMath::Atan2(Aim.Y, Aim.X))); R = FMath::Clamp(float(An) * .035f, -1.f, 1.f); const double Left = D | H; const float Want = Left < 34. || FMath::Abs(An) > 25. ? 6.5f : 15.f; Gas = Car->Speed < Want ? .9f : 0.f; Stop = Car->Speed > Want + 2.f ? .7f : 0.f; if (Left < 7.5) Next(TEXT("corner")); if (In > 45.) { UE_LOG(LogTemp, Error, TEXT("ACT cross STUCK at %.0f %.0f"), P.X, P.Y); Next(TEXT("STUCK")); } }
		else if (Stage > int32(UE_ARRAY_COUNT(Rt))) Long = T;
	}
	else if (Script == TEXT("fight") && City) // three men, with the fists
	{
		Long = 60.; if (Stage == 0 && T > 1.) { for (int32 I = 0; I < 3; I++) { ADHPerson* O = ADHPerson::Make(this, GetActorLocation() + FVector(350. + I * 90., I * 150. - 150., -80.), 180.f, I); O->bFoe = true; O->Hp = 60.f; O->Might = .6f; O->Attack(this); O->Tags.Add(TEXT("test")); } Next(TEXT("three men")); }
		else if (Stage == 1) { ADHPerson* B = nullptr; double D = 1e9; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Tags.Contains(TEXT("test")) && It->Mood != ADHPerson::Down) { const double X = FVector::Dist(It->GetActorLocation(), GetActorLocation()); if (X < D) { D = X; B = *It; } } if (!B) Next(*FString::Printf(TEXT("all down, Nick has %.0f"), Hp)); else { const FVector W = (B->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(); Yaw = W.Rotation().Yaw; F = D > 130. ? 1.f : 0.f; bRun = D > 400.; if (D < 150.) { SetActorRotation(FRotator(0., Yaw, 0.)); Punch(1 + (Fist++ & 1)); } } if (In > 45.) Next(TEXT("NOT DONE")); }
		else if (Stage == 2 && In < 6. && [&] { ADHPerson* B = nullptr; double D = 1e9; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Tags.Contains(TEXT("test"))) { const double X = FVector::Dist2D(It->Lying(), Where()); if (X < D) { D = X; B = *It; } } if (!B || D < 110.) return false; Yaw = (B->Lying() - Where()).Rotation().Yaw; F = .6f; return true; }()) {} else if (Stage == 2 && In > 1.5) { TArray<FDHOffer> E, Fs; Offers(E, Fs); FString S2; for (const FDHOffer& O : E) S2 += O.Text + TEXT(" | "); Next(*S2); for (const FDHOffer& O : E) if (O.Text.StartsWith(TEXT("Pick them"))) { O.Do(); break; } } else if (Stage == 3 && In > 2.) { Next(Body ? TEXT("carrying a man") : TEXT("NOT CARRYING")); DropIt(); } else if (Stage == 4 && In > 2.) Long = T - 1.;
	}
	else if (Script == TEXT("subway") && City) // down the stairs, onto a train, off again
	{
		Long = 150.; UDHUnder* U = UDHUnder::Get(this); FVector P, D; UDHUnder::Track(UDHUnder::Stations[0], P, D); const FVector In2(-D.Y, D.X, 0.), At = (P + In2 * 3.2) * 100.; TArray<FDHOffer> E; if (Stage == 0 && T > 1.) { Put(FVector(At.X, At.Y, -780.), 0.f); Next(TEXT("on the platform")); } else if (Stage == 1 && In > 3.) { U->Offers(this, E); if (E.Num()) { E[0].Do(); Next(TEXT("boarded")); } else if (In > 90.) { Next(TEXT("NO TRAIN")); } } else if (Stage == 2 && In > 25.) { U->Offers(this, E); if (E.Num()) { const FString W = E[0].Text; E[0].Do(); Next(*W); } } else if (Stage == 3 && In > 3.) { Next(*FString::Printf(TEXT("standing at z %.1f"), GetActorLocation().Z * .01)); Long = T + .5; }
	}
	else if (Script == TEXT("keep") && City) // people in the rooms: brought in, asked, fed, given back; then the police come up the stairs
	{
		Long = 260.; ADHKeep* K = ADHKeep::Get(this); ADHStory* Y = ADHStory::Get(this); UDHState* St = UDHState::Get(this); auto U = [&](double A, double B, float W) { Put(UDHGarage::At(A, B, 4.56) + FVector(0, 0, 96.), W); }; auto Say = [&] { TArray<FDHOffer> E, Fs; Offers(E, Fs); FString O; for (const auto& X : E) O += X.Text + TEXT(" | "); for (const auto& X : Fs) O += TEXT("F ") + X.Text + TEXT(" | "); return O; }; if (!K || !Y || !St) return; SetTickableWhenPaused(true);
		if (Stage == 0) { if (T > 2.) { St->bOwn = true; St->Cash += 5000; St->Food = 5; for (const TCHAR* X : { TEXT("lights"), TEXT("hand"), TEXT("shake"), TEXT("cots") }) St->Fix.Add(X, 1); if (UDHGarage* Gr = UDHGarage::Get(this)) Gr->Dress(); U(10., 19., 0.f); Next(TEXT("upstairs")); } }
		else if (Stage == 1) { if (In > 4.) { for (int32 I = 0; I < 5; I++) K->Test(I + (I == 1 ? 5 : 0)); Next(TEXT("five people")); } }
		else if (Stage == 2) { if (In > 1. && In < 6.) { U(10.1, 21.6, 90.f); if (In > 1.05) StageAt -= 5.; } if (In > 14.) { Next(*Say()); K->Rooms(); } }
		else if (Stage == 3) { if (In > 3.) { Next(*FString::Printf(TEXT("page: %s"), *Y->Sheet.Foot)); Y->Sheet = FDHSheet(); if (ADHHud* Q = Cast<ADHHud>(PC->GetHUD())) Q->Open(TEXT("")); Y->bAuto = true; if (ADHPerson* P = ADHPerson::Make(this, UDHGarage::At(5., 22., 4.56), 0.f, 4)) { P->KnockDown(FVector(0), false); P->Pick(GetRootComponent()); Body = P; U(4.3, 22., 90.f); } } }
		else if (Stage == 4) { if (In > 1.) { const FString O = Say(); TArray<FDHOffer> E, Fs; Offers(E, Fs); for (const auto& X : E) if (X.Text.StartsWith(TEXT("Sit them"))) { X.Do(); break; } Next(*O); } }
		else if (Stage == 5) { if (In > 2. && St->Guests.Num()) { Next(*Say()); K->Begin(St->Guests.Last().Id); Yaw = 90.f; Pitch = -8.f; } }
		else if (Stage == 6) { if (!K->Talking() && In > 2.) { Next(*FString::Printf(TEXT("asked, %d tips"), St->Tips.Num())); Y->bAuto = false; K->Page(St->Guests[0].Id); } else if (In > 90.) Next(TEXT("NOT DONE ASKING")); }
		else if (Stage == 7) { if (In > 3.) { const TArray<FDHSheet::FRow> Rw = Y->Sheet.Rows; Y->Sheet = FDHSheet(); if (ADHHud* Q = Cast<ADHHud>(PC->GetHUD())) Q->Open(TEXT("")); if (Rw.Num() && Rw[0].Do) Rw[0].Do(); Put(FVector(2500., -800., 110.), 0.f); Next(*(Rw.Num() ? Rw[0].Left : FString(TEXT("NO ROWS")))); } }
		else if (Stage == 8) { if (K->Count() < 6) Next(TEXT("given back")); else if (In > 60.) Next(TEXT("NOT GIVEN BACK")); }
		else if (Stage == 9) { if (In > 2.) { U(9., 19., 180.f); K->Raid(); Next(TEXT("raid")); } }
		else if (Stage == 10) { Hp = 100.f; if (!K->Raided()) { Next(*FString::Printf(TEXT("raid over, %d left"), K->Count())); Long = T + 1.; } else if (In > 110.) Next(TEXT("RAID NOT OVER")); }
	}
	else if (Script == TEXT("dog") && City) // the stray: fed three times, named, at home, out and about, in the car, at somebody's trousers
	{
		Long = 200.; ADHDog* D = ADHDog::Get(this); ADHStory* Y = ADHStory::Get(this); UDHState* St = UDHState::Get(this); if (!D || !Y || !St) return; SetTickableWhenPaused(true); auto Shut = [&] { Y->Sheet = FDHSheet(); if (ADHHud* Q = Cast<ADHHud>(PC->GetHUD())) Q->Open(TEXT("")); }; const FVector Dg = D->GetActorLocation(); if (Stage > 0 && Stage != 7 && Stage != 8) { const FRotator Rt = (Dg + FVector(0, 0, 30.) - Eye->GetComponentLocation()).Rotation(); Yaw = Rt.Yaw; Pitch = Rt.Pitch; }
		if (Stage == 0) { if (T > 3.) { St->bOwn = true; St->Food = 6; St->Cash += 3000; if (UDHGarage* Gr = UDHGarage::Get(this)) Gr->Dress(); Put(Dg + FVector(30., 165., 96.), -90.f); Next(TEXT("at the gate")); } }
		else if (Stage >= 1 && Stage <= 3) { if (In > 8.) { TArray<FDHOffer> E, Fs; St->Times.Remove(TEXT("dog")); Offers(E, Fs); FString O = TEXT("NOTHING OFFERED"); for (const auto& X : E) if (X.Text.StartsWith(TEXT("Give him"))) { O = X.Text; X.Do(); break; } Next(*O); } }
		else if (Stage == 4) { if (Y->Sheet.Rows.Num() && In > 7.) { const TFunction<void()> Do = Y->Sheet.Rows[5].Do; Shut(); Do(); for (const TCHAR* K : { TEXT("bed"), TEXT("bowl"), TEXT("kennel") }) D->Set(K, 1); D->Set(TEXT("collar"), 1); D->Furnish(); Next(*(TEXT("named ") + D->Called())); } else if (In > 30.) Next(TEXT("DIDN'T MOVE IN")); }
		else if (Stage == 5) { if (In > 14.) { Put(FVector(2720., 60., 100.), -60.f); D->Put(FVector(2870., -150., 3.), 200.f); D->Settle(TEXT("lie"), 30.f); Next(TEXT("in his bed")); } }
		else if (Stage == 6) { if (In > 6.) { D->Page(); Next(*(TEXT("page ") + Y->Sheet.Foot)); } }
		else if (Stage == 7) { if (In > 2.) { Shut(); D->Put(FVector(2400., -1500., 5.), 0.f); Put(FVector(2300., -1400., 100.), 0.f); D->Come(); Yaw = -90.f; Pitch = -14.f; Next(TEXT("come along")); } }
		else if (Stage == 8) { F = 1.f; bRun = In > 5.; Yaw = -90.f + In * 14.f; Pitch = -16.f; if (In > 11.) { Next(*FString::Printf(TEXT("walked, he is %.1f m away"), FVector::Dist(Dg, GetActorLocation()) * .01)); if (Truck) { Put(Truck->OnGround(FVector(-2., 0., 0.)) + FVector(0, 0, 95.), 0.f); GetIn(Truck); } } }
		else if (Stage == 9) { if (In > 9.) { Next(D->GetAttachParentActor() ? TEXT("rides along") : TEXT("NOT IN THE CAR")); GetOut(true); } }
		else if (Stage == 10) { if (In > 3.) { if (ADHPerson* P = ADHPerson::Make(this, GetActorLocation() + FVector(700., 0., 0.), 180.f, 4)) { P->bFoe = P->bKeep = true; P->Attack(this); } Next(*FString::Printf(TEXT("out, he is %.1f m away"), FVector::Dist(Dg, GetActorLocation()) * .01)); } }
		else if (Stage == 11) { Hp = 100.f; if (In > 9.) { Next(*(TEXT("a fight, he is at ") + D->Mood)); D->Stay(); } }
		else if (Stage == 12) { if (In > 2.) { Next(TEXT("stays")); Long = T + 1.; } }
	}
	else if (Script == TEXT("roofs") && City) // up a ladder: who is there, somebody over the edge, police on the stairs
	{
		Long = 170.; ADHRoofs* Rf = ADHRoofs::Get(this); ADHTown* Tn = ADHTown::Get(this); if (!Rf || !Tn) return; auto Say = [&] { TArray<FDHOffer> E, Fs; Offers(E, Fs); FString O; for (const auto& X : E) O += X.Text + TEXT(" | "); for (const auto& X : Fs) O += TEXT("F ") + X.Text + TEXT(" | "); return O; };
		if (Stage == 0) { if (T > 2.) { Put(FVector(66. + 40., 40. + 40., 1.) * 100. + FVector(0, 0, 100.), 0.f); Next(TEXT("another block")); } }
		else if (Stage == 1) { if (In > 8. && Tn->Settled()) { const FVector Q = Rf->Top(); if (Q.IsZero()) { Next(TEXT("NO WAY UP HERE")); Long = T + 1.; } else { Put(Q + FVector(0, 0, 105.), 0.f); Next(*(TEXT("up at ") + (Q * .01).ToString())); } } else if (In > 40.) Next(TEXT("NOT SETTLED")); }
		else if (Stage == 2) { if (In > 3.) { FString W; for (ADHPerson* P : Rf->Folk) if (IsValid(P)) W += FString::Printf(TEXT("%.0f m, "), FVector::Dist(P->GetActorLocation(), GetActorLocation()) * .01); if (Rf->Folk.Num()) { ADHPerson* P = Rf->Folk[0]; Put(P->GetActorLocation() + FVector(150., 0., 8.), 180.f); Yaw = 200.f; } Next(*FString::Printf(TEXT("%d people: %s"), Rf->Folk.Num(), *W)); } }
		else if (Stage == 3) { if (In > 6.) { Next(*Say()); if (Rf->Folk.Num() && IsValid(Rf->Folk[0])) { ADHPerson* P = Rf->Folk[0]; if (P->Mood != ADHPerson::Down) P->KnockDown(FVector(0), false); P->Pick(GetRootComponent()); Body = P; } const FVector Me = GetActorLocation(); FCollisionObjectQueryParams O(ECC_WorldStatic); for (int32 A = 0; A < 24 && !bOk; A++) { const FVector Dr = FRotator(0., A * 15., 0.).Vector(); for (double L = 100.; L < 3000. && !bOk; L += 50.) { FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, Me + FVector(0, 0, 40.), Me + Dr * L + FVector(0, 0, 40.), O)) break; if (!GetWorld()->LineTraceSingleByObjectType(H, Me + Dr * L, Me + Dr * L - FVector(0, 0, 400.), O)) { Put(Me + Dr * (L - 100.) + FVector(0, 0, 5.), A * 15.f); Yaw = A * 15.f; bOk = true; } } } } }
		else if (Stage == 4) { if (In > 1.) { TArray<FDHOffer> E, Fs; Offers(E, Fs); FString O = TEXT("NO EDGE"); for (const auto& X : E) if (X.Text.StartsWith(TEXT("Let them"))) { O = X.Text; X.Do(); break; } Next(*O); } }
		else if (Stage == 5) { Pitch = -40.f; if (!Rf->Lowering() && In > 2.) { Next(Rf->Folk.Num() && IsValid(Rf->Folk[0]) ? *FString::Printf(TEXT("down at %.1f m"), Rf->Folk[0]->Lying().Z * .01) : TEXT("NOBODY LEFT")); City->Heat = 1.7f; } }
		else if (Stage == 6) { Pitch = -8.f; Hp = 100.f; City->Heat = 1.7f; Yaw = float(T) * 20.f; if (In > 26.) { FString W; for (ADHPerson* P : Rf->Cops) if (IsValid(P)) W += FString::Printf(TEXT("%.0f m at %.1f, "), FVector::Dist(P->GetActorLocation(), GetActorLocation()) * .01, P->GetActorLocation().Z * .01); Next(*FString::Printf(TEXT("%d officers: %s"), Rf->Cops.Num(), *W)); Long = T + 1.; } }
	}
	else if (Script == TEXT("blue") && City) // in uniform: a patrol car, a quiz, somebody pulled over, bribed, taken along, handed in
	{
		Long = 260.; ADHBadge* B = ADHBadge::Get(this); ADHStory* Y = ADHStory::Get(this); UDHState* St = UDHState::Get(this); if (!B || !Y || !St) return; auto Say = [&] { TArray<FDHOffer> E, Fs; Offers(E, Fs); FString O; for (const auto& X : E) O += X.Text + TEXT(" | "); for (const auto& X : Fs) O += TEXT("F ") + X.Text + TEXT(" | "); return O; }; auto Do = [&](const TCHAR* W) { TArray<FDHOffer> E, Fs; Offers(E, Fs); E.Append(Fs); for (const auto& X : E) if (X.Text.StartsWith(W)) { X.Do(); return true; } return false; }; auto Pick = [&](int32 I) { if (!Y->Sheet.Rows.IsValidIndex(I)) return false; const TFunction<void()> D = Y->Sheet.Rows[I].Do; Y->Sheet = FDHSheet(); if (ADHHud* Q = Cast<ADHHud>(PC->GetHUD())) Q->Open(TEXT("")); D(); return true; }; SetTickableWhenPaused(true);
		if (Stage == 0) { if (T > 3.) { St->bOwn = true; if (UDHGarage* Gr = UDHGarage::Get(this)) Gr->Dress(); Put(FVector(66360., -1200., 100.), 0.f); Next(TEXT("behind the precinct")); } }
		else if (Stage == 1) { if (In > 5.) { const FString O = Say(); Do(TEXT("Take a uniform")); City->Heat = 0.f; Put(UDHGarage::At(21.7, 1.9, 4.56) + FVector(0, 0, 96.), -90.f); Next(*O); } }
		else if (Stage == 2) { if (In > 5.) { const FString O = Say(); Do(TEXT("Wear the")); Next(*(O + (bBlue ? TEXT(" WORN") : TEXT(" NOT WORN")))); } }
		else if (Stage == 3) { if (In > 2.) { if (ADHPerson* P = ADHPerson::Make(this, GetActorLocation() + GetActorForwardVector() * -150. + FVector(0, 0, 5.), 0.f, 0, true)) { P->Mood = ADHPerson::Wait; B->Quiz(P); } Next(*(TEXT("quiz: ") + Y->Sheet.Title)); } }
		else if (Stage == 4) { if (In > 3.) { Pick(FMath::Max(0, Y->Sheet.Pick)); const FVector2D L = ADHCity::Yard; ADHCar* V = City->Spawn(TEXT("interceptor"), FVector2D(69.5, 100.), FVector2D(0, 1), true, FLinearColor(.02f, .02f, .03f)); if (V) { V->bLocked = false; V->bKeep = true; Put(V->OnGround(FVector(-2., 0., 0.)) + FVector(0, 0, 95.), 90.f); GetIn(V); } (void)L; Next(V ? TEXT("answered; in the patrol car") : TEXT("NO PATROL CAR")); } }
		else if (Stage == 5) { if (In > 4.) { ADHCar* A = nullptr; double Bd = 1e9; for (const FDHDriver& D : City->Drivers) if (D.Car.IsValid() && !D.bUnit && D.Car->Sitter) { const double X = FVector::Dist(D.Car->GetActorLocation(), Where()); if (X < Bd) { Bd = X; A = D.Car.Get(); } } const FString O = Say(); if (A && Car) { Car->Place(A->GetActorLocation() - A->GetActorForwardVector() * 1200. - FVector(0, 0, 90.), A->GetActorForwardVector()); } StageAt = T; Next(*FString::Printf(TEXT("behind somebody, %s"), *O)); } }
		else if (Stage == 6) { if (In > .4) { const bool bGot = Do(TEXT("Pull them")); if (bGot) Next(TEXT("pulled over")); else if (In > 3.) { Stage = 5; StageAt = T - 5.; } if (++Fist > 40) { Next(TEXT("NOBODY PULLED OVER")); Stage = 99; } } }
		else if (Stage == 7) { if (In > 6.) { for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (It->Sitter && It->Sitter->bKeep == false && FVector::Dist(It->GetActorLocation(), Where()) < 3000.) for (const FDHDriver& D : City->Drivers) if (D.Car == *It && D.bKeep) { GetOut(true); Put(It->OnGround(FVector(-It->Size.Y - .9, 0., 0.)) + FVector(0, 0, 95.), It->GetActorRotation().Yaw + 90.f); } Next(TEXT("walks up to the window")); } }
		else if (Stage == 8) { if (In > 3.) { const FString O = Say(); Do(TEXT("Talk to")); Next(*(O + TEXT(" -> ") + Y->Sheet.Title)); } }
		else if (Stage == 9) { if (In > 3.) { Pick(0); Next(TEXT("papers")); } }
		else if (Stage == 10) { if (In > 6.) { const FString O = Y->Sheet.Foot; const bool bP = Pick(4); Next(*(O + (bP ? TEXT(" -> cuffs") : TEXT(" -> THEY RAN, or no page")))); } }
		else if (Stage == 11) { if (In > 9.) { if (LastCar) { GetIn(LastCar); Car->Place(FVector(66000., 1200., 20.), FVector(0, 1, 0)); } Next(*FString::Printf(TEXT("%d riders"), LastCar ? LastCar->Riders.Num() : 0)); } }
		else if (Stage == 12) { if (In > 4.) { const int32 Was = St->Cash; const FString O = Say(); Do(TEXT("Hand them")); Next(*FString::Printf(TEXT("%s $%d"), *O, St->Cash - Was)); Long = T + 2.; } }
	}
	else if (Script == TEXT("docks") && City) // the closed pier: in past the watchman, a container, three cars, doors, customs, thieves, the crane, the ship and the money
	{
		Long = 260.; SetTickableWhenPaused(true); ADHDocks* Dk = ADHDocks::Get(this); ADHStory* Y = ADHStory::Get(this); UDHState* Sx = UDHState::Get(this); UDHGarage* Gr = UDHGarage::Get(this); if (!Dk || !Y || !Sx || !Gr) return; Hp = 100.f; float& Ck = Sx->Times.FindOrAdd(TEXT("dock_clock")); auto Do = [&](const TCHAR* W) { TArray<FDHOffer> E, Fs; Offers(E, Fs); E.Append(Fs); for (const FDHOffer& O : E) if (O.Text.StartsWith(W)) { O.Do(); return true; } return false; };
		auto Buy = [&](const TCHAR* W) { bool bDid = false; FString L; for (int32 I = 0; I < Y->Sheet.Rows.Num(); I++) { L += Y->Sheet.Rows[I].Left + TEXT(" = ") + Y->Sheet.Rows[I].Right + TEXT(" / "); if (!bDid && Y->Sheet.Rows[I].bOn && Y->Sheet.Rows[I].Left.StartsWith(W)) { const TFunction<void()> Fn = Y->Sheet.Rows[I].Do; UE_LOG(LogTemp, Display, TEXT("DOCK picks %s"), *Y->Sheet.Rows[I].Left); Fn(); bDid = true; break; } } if (!bDid) UE_LOG(LogTemp, Display, TEXT("DOCK NO ROW %s in %s"), W, *L); Gr->Page.Reset(); UGameplayStatics::SetGamePaused(this, false); return bDid; };
		if (Stage == 0) { if (T > 2.) { Ck = 840.f; Put(FVector(6600., 52700., 110.), 90.f); Next(TEXT("at the gate")); } }
		else if (Stage == 1) { if (In > 4.) Next(Do(TEXT("Pay the watchman")) ? *FString::Printf(TEXT("paid, allowed %d, arm %.1f"), Dk->Allowed(), Dk->Arm) : TEXT("NO WATCHMAN")); }
		else if (Stage == 2) { if (In > 2.) { Put(ADHDocks::Desk() + FVector(0, 0, 95.), 0.f); Next(*FString::Printf(TEXT("arm %.1f, to the office"), Dk->Arm)); } }
		else if (Stage == 3) { if (In > 2.) { const bool bA = Do(TEXT("Pier office")), bB = bA && Buy(TEXT("A container for 3")); Next(*FString::Printf(TEXT("office %d bought %d row %d"), bA, bB, Dk->K(TEXT("row")))); } }
		else if (Stage == 4 || Stage == 5 || Stage == 6) { if (In > 3.) { const FString K = Dk->Wants()[Stage - 4]; if (!IsValid(Dk->Rented)) { Next(TEXT("NO CONTAINER")); return; } const FVector P = Dk->Rented->GetActorLocation() + FVector(0, (Stage - 5) * -20., 20.); ADHCar* V = City->Spawn(K, FVector2D(P) * .01, FVector2D(0, 1), false, FLinearColor::Black); V->bStolen = true; Next(*FString::Printf(TEXT("%s in, %d strapped before it"), *K, Sx->Shipment.Num())); } }
		else if (Stage == 7) { if (In > 3.) { for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (FVector::Dist2D(It->GetActorLocation(), Dk->Rented->GetActorLocation()) < 3000.) UE_LOG(LogTemp, Display, TEXT("DOCK car %s at %s box %s holds %d in %.1f hitched %d hp %.0f speed %.2f sitter %d"), *It->Kind, *It->GetActorLocation().ToCompactString(), *Dk->Rented->GetActorLocation().ToCompactString(), Dk->Rented->Holds(It->GetActorLocation()), Dk->Rented->In(It->GetActorLocation()).Y, It->bHitched, It->Hp, It->Speed, It->Sitter != nullptr); Put(Dk->Rented->Mouth(2.) + FVector(0, 0, 100.), 90.f); Next(*FString::Printf(TEXT("%d of %d strapped"), Sx->Shipment.Num(), Dk->K(TEXT("size")))); } }
		else if (Stage == 8) { if (In > 1.) Next(Do(TEXT("Close the doors")) ? TEXT("doors closed") : TEXT("NO DOORS")); }
		else if (Stage == 9) { if (In > 3.) { Ck = 840.f - 480.f + 2.f; Next(*FString::Printf(TEXT("customs soon, doors %.1f"), Dk->Rented->Now)); } }
		else if (Stage == 10) { if (In > 8.) { Put(Dk->Rented->Mouth(14.) + FVector(900., 0, 100.), 90.f); Next(*FString::Printf(TEXT("customs done %d, %d cars left"), Dk->K(TEXT("checked")), Sx->Shipment.Num())); } }
		else if (Stage == 11) { if (In > 4.) { int32 N = 0; for (ADHPerson* B : Dk->Bad) if (IsValid(B)) { N++; B->Hurt(300.f, FVector(1., 0, 0)); } Next(*FString::Printf(TEXT("%d thieves knocked down"), N)); } }
		else if (Stage == 12) { if (In > 4.) { City->Heat = 0.f; Put(ADHDocks::Desk() + FVector(0, 0, 95.), 0.f); Ck = 47.f; Next(*FString::Printf(TEXT("theft %.0f, %d cars left"), Dk->Theft, Sx->Shipment.Num())); } }
		else if (Stage == 13) { if (In > 3. && Do(TEXT("Pier office"))) { FString L; for (const auto& R : Y->Sheet.Rows) L += R.Left + TEXT(" = ") + R.Right + TEXT(" / "); Gr->Page.Reset(); UGameplayStatics::SetGamePaused(this, false); Next(*L); } else if (In > 6.) Next(TEXT("NO OFFICE")); }
		else if (Stage == 14) { if (Dk->K(TEXT("row")) == 3 || (IsValid(Dk->Rented) && Dk->Rented->GetActorLocation().Z > 300. && !Dk->Working()) || In > 42.) { Next(*FString::Printf(TEXT("on board %d at %s"), Dk->K(TEXT("row")), IsValid(Dk->Rented) ? *Dk->Rented->GetActorLocation().ToCompactString() : TEXT("-"))); Ck = FMath::Min(Ck, 5.f); Pressed = 0.f; } }
		else if (Stage == 15) { if (In > 9.) { Next(*FString::Printf(TEXT("sailed, money %d, sent %d, ship at %.0f"), Sx->Cash, Dk->K(TEXT("sent")), Dk->ShipX)); Long = T + 1.; } }
	}
	else if ((Script == TEXT("sharea") || Script == TEXT("shareb")) && City) // two games: the same cars and people in both, then the second one takes a car, hits somebody, carries him off and does the first one's work
	{
		Long = 240.; UDHNet* Nt = UDHNet::Get(this); ADHStory* Y = ADHStory::Get(this); if (!Nt || !Y) return; const bool bB = Script == TEXT("shareb"); const FVector Me = Where(); Hp = 100.f;
		if (int32(T) != int32(T - GetWorld()->GetDeltaSeconds())) { FString L; int32 Own = 0, Not = 0; for (const auto& K : Nt->Ents) if (AActor* A = K.Value.Actor.Get()) { (K.Value.Owner == Nt->Id() ? Own : Not)++; if (FVector::Dist2D(A->GetActorLocation(), FVector(6600., 4000., 0.)) < 20000.) { const ADHPerson* P = Cast<ADHPerson>(A); const FVector Q = P ? P->Lying() : A->GetActorLocation(); L += FString::Printf(TEXT(" %08x:%d:%.0f,%.0f:%d"), K.Key, K.Value.Owner, Q.X, Q.Y, P ? int32(P->Mood) : 20 + int32(K.Value.Type)); } } UE_LOG(LogTemp, Display, TEXT("SHARED %s at %.0f clock %.1f now %.2f own %d not %d told %d with %d job '%s' heat %.1f:%s"), *Script, T, City->Signal(true) * 1.f, FPlatformTime::Seconds(), Own, Not, Nt->Told, Nt->With, *Y->Objective, City->Heat, *L); }
		if (Stage == 0) { if (T > 2.) { Put(FVector(bB ? 7400. : 6900., 4900., 110.), 0.f); Next(TEXT("at the crossing")); } }
		else if (!bB)
		{
			if (Stage == 1) { if (In > 55.) { Put(FVector(7100., 4900., 110.), 0.f); Y->Job(TEXT("tow")); Next(*(TEXT("job ") + Y->JobName + TEXT(" ") + Y->Doing())); } }
			else if (Stage == 2) { if (!Y->Busy()) Next(TEXT("job over")); else if (In > 90.) Next(*(TEXT("JOB NOT DONE at ") + Y->Doing())); } else if (Stage == 3) { if (In > 8.) { Next(TEXT("end")); Long = T + 1.; } }
			return;
		}
		if (Stage == 1) { if (In > 18.) { ADHCar* V = nullptr; for (const auto& K : Nt->Ents) if (K.Value.Owner != Nt->Id() && K.Value.Type == 0) if (ADHCar* X = Cast<ADHCar>(K.Value.Actor.Get())) if (X->Sitter && !X->Sitter->bPlayerBody && !X->bPolice) V = X; if (V) { Put(V->OnGround(FVector(-2.2, 0., 0.)) + FVector(0, 0, 95.), 0.f); GetIn(V); City->Heat = 0.f; Next(*FString::Printf(TEXT("took %08x, in it %d, puppet %d"), V->Net, Car == V, V->bPuppet)); } else if (In > 30.) Next(TEXT("NO CAR OF THE OTHER'S")); } }
		else if (Stage == 2) { Gas = In < 4. ? .6f : 0.f; Stop = In < 4. ? 0.f : 1.f; if (In > 7.) { GetOut(true); City->Heat = 0.f; Next(TEXT("drove it and left it")); } }
		else if (Stage == 3) { if (In > 5.) { ADHPerson* P = nullptr; for (const auto& K : Nt->Ents) if (K.Value.Owner != Nt->Id() && K.Value.Type == 1) if (ADHPerson* X = Cast<ADHPerson>(K.Value.Actor.Get())) if (X->Mood == ADHPerson::Walk && !X->bCop) P = X; if (P) { Put(P->GetActorLocation() + FVector(90., 0., 5.), 180.f); P->Hurt(200.f, FVector(-1., 0., 0.)); City->Heat = 0.f; Next(*FString::Printf(TEXT("hit %08x, mood %d puppet %d"), P->Net, int32(P->Mood), P->bPuppet)); } else if (In > 25.) Next(TEXT("NOBODY OF THE OTHER'S")); } }
		else if (Stage == 4) { if (In > 3. && In - GetWorld()->GetDeltaSeconds() <= 3.) { ADHPerson* B = nullptr; double D = 2000.; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Mood == ADHPerson::Down && FVector::Dist(It->Lying(), Where()) < D) { B = *It; D = FVector::Dist(B->Lying(), Where()); } if (B) Put(B->Lying() + FVector(90., 0., 90.), 180.f); } else if (In > 3.6) { TArray<FDHOffer> E, Fs; Offers(E, Fs); FString O = TEXT("NOT OFFERED"); for (const auto& X : E) if (X.Text.StartsWith(TEXT("Pick them"))) { O = X.Text; X.Do(); break; } Next(*O); } }
		else if (Stage == 5) { if (In > 4.) { DropIt(); City->Heat = 0.f; Next(TEXT("laid down")); } }
		else if (Stage == 6) { City->Heat = 0.f; if (Nt->With < 0 && Nt->Jobs.Num() && Nt->HandAtNow() < 0) for (const auto& O : Nt->Others) if (Nt->Jobs.Contains(O.Key) && FVector::Dist2D(O.Value.At, Me) > 4000.) Put(O.Value.At + FVector(300., 0., 30.), 0.f); if (Nt->With >= 0) { const FDHJson J = Nt->Jobs.FindRef(Nt->With); const FString K = ADHStory::Str(J, TEXT("k")); UDHNet::FEnt* E = Nt->Ents.Find(uint32(ADHStory::Num(J, TEXT("car")))); ADHCar* V = E ? Cast<ADHCar>(E->Actor.Get()) : nullptr; ADHCar* Tw = City->Truck; const FVector At(ADHStory::Num(J, TEXT("ax")), ADHStory::Num(J, TEXT("ay")), 30.);
				if (int32(In * 2.) != int32((In - GetWorld()->GetDeltaSeconds()) * 2.)) UE_LOG(LogTemp, Display, TEXT("HELP step %s car %08x here %d away %.0f m load %d"), *K, E ? uint32(ADHStory::Num(J, TEXT("car"))) : 0u, V != nullptr, FVector::Dist2D(Y->Marker, Me) * .01, Tw && Tw->Gear && Tw->Gear->Load); if (Pressed > 0.f) { Pressed -= .02f; return; }
				if (!V && Y->bMarker && FVector::Dist2D(Y->Marker, Me) > 4000.) { if (Car) GetOut(true); Put(Y->Marker + FVector(300., 300., 120.), 0.f); Pressed = 3.f; }
				else if (K == TEXT("hook") && V && Tw) { if (Car != Tw) { if (Car) GetOut(true); GetIn(Tw); } else if (Tw->Gear->Load != V && !Tw->Gear->Busy()) { Tw->Place(V->GetActorLocation() + V->GetActorForwardVector() * (Tw->Size.X + V->Size.X) * 52. - FVector(0, 0, 60.), V->GetActorForwardVector()); Tw->Gear->Attach(V, -1.f); Pressed = 4.f; } }
				else if (K == TEXT("drop") && Tw && Tw->Gear->Load) { if (FVector::Dist2D(Me, At) > 700.) { Tw->Place(At, FVector(1, 0, 0)); Pressed = 1.f; } Stop = 1.f; }
				else if ((K == TEXT("steal") || K == TEXT("enter")) && V && Car != V) { if (Car) GetOut(true); Put(V->OnGround(FVector(-2.2, 0., 0.)) + FVector(0, 0, 95.), 0.f); GetIn(V); Pressed = 1.f; } else if (K == TEXT("deliver") && V && Car == V) { if (FVector::Dist2D(Me, At) > 700.) V->Place(At, FVector(1, 0, 0)); Stop = 1.f; } }
			else if (Nt->HandAtNow() > 0 && In > 20.) { Next(*FString::Printf(TEXT("helped, money %d"), City->Cash())); Long = T + 3.; } else if (In > 170.) Next(TEXT("NOT HELPED")); }
	}
	else if (Script == TEXT("house") && City) // buys all there is, then looks into every corner: what is offered there goes into the log
	{
		struct FSee { const TCHAR* N; FVector P; float Y; }; const auto At = [](double U, double V, double Z) { return UDHGarage::At(U, V, Z) + FVector(0, 0, 95.); }; static const FSee See[] = { { TEXT("board"), At(-1.1, 9.3, .03), -90.f }, { TEXT("office"), At(2.4, 13.8, 4.56), 0.f }, { TEXT("bays"), At(14., 12., .03), 180.f }, { TEXT("switch"), At(1.6, 3.2, 4.56), -90.f }, { TEXT("phone"), At(9., 2.6, 4.56), -90.f }, { TEXT("kitchen"), At(15.3, 5., 4.56), -90.f }, { TEXT("bed"), At(25.3, 5.8, 4.56), -90.f }, { TEXT("elevator"), At(-9.5, 18.4, .1), 0.f }, { TEXT("payphone"), FVector(560., -3000., 100.), 90.f }, { TEXT("bench"), FVector(1260., -330., 100.), 90.f }, { TEXT("Danny"), FVector(2450., -230., 100.), 0.f }, { TEXT("diner"), FVector(-5000., 2650., 110.), -90.f }, { TEXT("clothes"), FVector(-3900., 2650., 110.), -90.f }, { TEXT("pawn"), FVector(-900., 2650., 110.), -90.f }, { TEXT("bar"), FVector(3100., 2750., 110.), -90.f }, { TEXT("guns"), FVector(5100., 2650., 110.), -90.f }, { TEXT("bank"), FVector(37600., -2000., 110.), -90.f } };
		const int32 Num = UE_ARRAY_COUNT(See); Long = 14. + Num * 5.6; UDHGarage* H = UDHGarage::Get(this); UDHState* Q = UDHState::Get(this); if (Stage == 0 && T > 1.5) { int32 Got = 0; for (int32 Go = 0; Go < 9; Go++) for (bool bT : { false, true }) { TArray<UDHGarage::FRow> Rw; H->Rows(Rw, bT); for (const auto& X : Rw) if (H->Buy(X)) Got++; } int32 Left = 0; for (bool bT : { false, true }) { TArray<UDHGarage::FRow> Rw; H->Rows(Rw, bT); for (const auto& X : Rw) if (X.Level < X.Most) Left++; } for (const TCHAR* K : { TEXT("euro"), TEXT("sedan") }) H->KeepCar(City->Spawn(K, FVector2D(21., -14. - 4. * (K[0] == 'e')), FVector2D(0, -1), false, FLinearColor(.1f, .02f, .02f))); Next(*FString::Printf(TEXT("%d things bought, %d not; %d cars"), Got, Left, H->Kept.Num())); }
		else if (Stage >= 1 && Stage <= Num && In > (Stage == 1 ? 6. : 3.)) { if (Stage > 1 || F == 0.f) { const FSee& K = See[Stage - 1]; if (LastSee != Stage) { LastSee = Stage; Put(K.P, K.Y); Yaw = K.Y; Pitch = -8.f; StageAt = T - (Stage == 1 ? 3.6 : .6); } else { TArray<FDHOffer> E, Fs; Offers(E, Fs); FString L; for (const FDHOffer& O : E) L += O.Text + TEXT(" | "); for (const FDHOffer& O : Fs) L += TEXT("F:") + O.Text + TEXT(" | "); const FVector Is = Where() * .01; FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectDir(), FString::Printf(TEXT(".cache/shots/house_%s.png"), K.N)), true, false); Next(*FString::Printf(TEXT("%s z %.2f: %s"), K.N, Is.Z, *L)); for (const FDHOffer& O : E) if (O.Text.StartsWith(TEXT("Baseball")) || O.Text.StartsWith(TEXT("Revolver")) || O.Text.StartsWith(TEXT("Send the")) || O.Text.StartsWith(TEXT("Danny, come"))) { O.Do(); break; } } } }
		else if (Stage == Num + 1 && In > 2.) { Next(*FString::Printf(TEXT("cash %d arms %d ammo %d"), Q->Cash, Q->Arms.Num(), Q->Ammo)); Long = T - 1.; }
	}
	else if (Script == TEXT("flow") && PC) // every menu, with real key presses; goes on through the loading of each new world
	{
		Long = 1e6; static const TCHAR* Keys[] = { TEXT("SHOT main"), TEXT("Down"), TEXT("Down"), TEXT("Enter"), TEXT("LOAD Start 0"), TEXT("Escape"), TEXT("SHOT pause"), TEXT("Down"), TEXT("Down"), TEXT("Down"), TEXT("Enter"), TEXT("SHOT settings"), TEXT("Right"), TEXT("Down"), TEXT("Enter"), TEXT("Down"), TEXT("Left"), TEXT("Left"), TEXT("Down"), TEXT("Right"), TEXT("SHOT settings2"), TEXT("Escape"), TEXT("Escape"), TEXT("M"), TEXT("SHOT map"), TEXT("M"), TEXT("J"), TEXT("SHOT jobs"), TEXT("Enter"), TEXT("SHOT job"), TEXT("Escape"), TEXT("Down"), TEXT("SHOT pausejob"), TEXT("Enter"), TEXT("Escape"), TEXT("Up"), TEXT("SHOT pauselast"), TEXT("Enter"), TEXT("LOAD menu"), TEXT("Enter"), TEXT("LOAD night"), TEXT("SHOT night"), TEXT("Escape"), TEXT("Down"), TEXT("Down"), TEXT("Enter"), TEXT("LOAD again"), TEXT("Escape"), TEXT("Up"), TEXT("Enter"), TEXT("LOAD menu again"), TEXT("Down"), TEXT("Enter"), TEXT("SHOT nights"), TEXT("Escape"), TEXT("Down"), TEXT("Down"), TEXT("Down"), TEXT("Enter"), TEXT("SHOT lan"), TEXT("Escape"), TEXT("Up"), TEXT("SHOT quit"), TEXT("Enter") };
		static int32 I = 0, Wait = 60; static FKey Was; ADHHud* H = Cast<ADHHud>(PC->GetHUD()); UDHState* Q = UDHState::Get(this); ADHStory* Y = ADHStory::Get(this); ADHTown* Tn = ADHTown::Get(this); static int32 Sat = 0; if (++Sat > 2 && Was.IsValid()) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(Was, IE_Released, 0.f)); Was = FKey(); } if (!H || !Tn || !Tn->Ready() || H->Page == TEXT("loading")) { Wait = 60; return; } if (--Wait > 0) return; if (I >= int32(UE_ARRAY_COUNT(Keys))) { if (I++ > 200) { UE_LOG(LogTemp, Error, TEXT("ACT flow DID NOT QUIT")); FPlatformMisc::RequestExit(false); } return; }
		const FString K = Keys[I++]; Wait = 24; UE_LOG(LogTemp, Display, TEXT("ACT flow %d %s | page '%s' start %d night %d busy %d paused %d | quality %d window %d loud %.1f music %.2f cash %d"), I, *K, *H->Page, Q->Start, Y ? Y->Night : -9, Y && Y->Busy(), GetWorld()->IsPaused(), Q->Quality, Q->bWindow, Q->Volume, Q->Music, Q->Cash); if (K.StartsWith(TEXT("SHOT "))) { FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectDir(), FString::Printf(TEXT(".cache/shots/flow_%s.png"), *K.Mid(5))), true, false); } else if (K.StartsWith(TEXT("LOAD"))) Wait = 90; else { Was = FKey(*K); Sat = 0; PC->InputKey(FInputKeyEventArgs::CreateSimulated(Was, IE_Pressed, 1.f)); }
	}
	else if (Script == TEXT("life") && City && Truck) // Danny comes along, rides and gets out; the elevator takes a car up; a car is kept, called and sold
	{
		Long = 200.; UDHGarage* Gg = UDHGarage::Get(this); UDHState* Q = UDHState::Get(this); static TWeakObjectPtr<ADHCar> Mine; static int32 Cash0 = 0; auto Take = [&](const TCHAR* W) { TArray<FDHOffer> E, Fs; Offers(E, Fs); E.Append(Fs); for (const FDHOffer& O : E) if (O.Text.Contains(W)) { O.Do(); return true; } FString L; for (const FDHOffer& O : E) L += O.Text + TEXT(" | "); UE_LOG(LogTemp, Display, TEXT("ACT life offers: %s"), *L); return false; }; ADHPerson* Da = Gg ? Gg->Danny.Get() : nullptr; auto Gap = [&] { return IsValid(Da) ? FVector::Dist(Da->GetActorLocation(), Where()) * .01 : 999.; };
		if (Stage == 0 && T > 1. && T < 2. && Gg) { for (int32 Go = 0; Go < 12; Go++) { TArray<UDHGarage::FRow> Rw; Gg->Rows(Rw, false); for (const auto& X : Rw) if (X.Level < X.Most && X.Why.IsEmpty()) Gg->Buy(X); } } if (Stage == 0 && T > 5.) { if (!IsValid(Da)) { Next(TEXT("NO DANNY")); Long = T; } else { Put(Da->GetActorLocation() + FVector(120., 0., 60.), 180.f); Next(TEXT("beside Danny")); } } else if (Stage == 1 && In > 1.) Next(Take(TEXT("come along")) ? TEXT("asked") : TEXT("NOT ASKED")); else if (Stage == 2) { Yaw = 0.f; F = In < 6. ? 1.f : 0.f; if (In > 11.) Next(*FString::Printf(TEXT("walked, Danny is %.1f m off"), Gap())); } else if (Stage == 3 && In > .5) { Truck->Place(Where() + FVector(300., 300., -60.), FVector(1, 0, 0)); GetIn(Truck); Next(TEXT("in the truck")); } else if (Stage == 4 && (In > 20. || (Da && Da->Mood == ADHPerson::Ride))) { Next(Da && Da->Mood == ADHPerson::Ride ? *FString::Printf(TEXT("Danny rides after %.1f s"), In) : TEXT("DANNY DOES NOT GET IN")); } else if (Stage == 5) { Gas = In < 3. ? 1.f : 0.f; Stop = In > 3. ? 1.f : 0.f; if (In > 7.) { const double G2 = Gap(); GetOut(true); Next(*FString::Printf(TEXT("drove, Danny %.1f m off"), G2)); } } else if (Stage == 6 && In > 5.) Next(*FString::Printf(TEXT("out: Danny %s, %.1f m off"), Da && Da->Mood == ADHPerson::Ride ? TEXT("STILL RIDES") : TEXT("out"), Gap()));
		else if (Stage == 7) { Put(UDHGarage::At(-9.5, 18.4, .1) + FVector(0, 0, 95.), 0.f); Next(TEXT("on the elevator")); } else if (Stage == 8 && In > 1.5) Next(Take(TEXT("elevator up")) ? TEXT("sent up") : TEXT("NO ELEVATOR")); else if (Stage == 9 && In > 7.) { Next(*FString::Printf(TEXT("standing at z %.2f, floor at %.2f"), Where().Z * .01, Gg->Lift)); } else if (Stage == 10 && In > .3) Next(Take(TEXT("elevator down")) ? TEXT("sent down") : TEXT("NO WAY DOWN")); else if (Stage == 11 && In > 7.) Next(*FString::Printf(TEXT("back at z %.2f"), Where().Z * .01));
		else if (Stage == 12) { ADHCar* V = City->Spawn(TEXT("sedan"), FVector2D(21., -14.), FVector2D(0, -1), false, FLinearColor(.2f, .02f, .02f)); Mine = V; if (V) { V->bLocked = false; V->bStolen = true; } City->Heat = 0.f; City->Wanted = 0; Next(V ? TEXT("a car in the yard") : TEXT("NO CAR")); } else if (Stage == 13 && In > 2. && Mine.IsValid()) { GetIn(Mine.Get()); Next(TEXT("in it")); } else if (Stage == 14 && In > 1.5) { const int32 N0 = Q->Garage.Num(); const bool b = Take(TEXT("Keep this")); Next(*FString::Printf(TEXT("%s: %d cars, then %d"), b ? TEXT("kept") : TEXT("NOT OFFERED"), N0, Q->Garage.Num())); } else if (Stage == 15 && In > 1.) { GetOut(true); Cash0 = Q->Cash; Gg->SellCar(Q->Garage.Num() - 1); Next(*FString::Printf(TEXT("sold for %d, %d left, the car is %s"), Q->Cash - Cash0, Q->Garage.Num(), Mine.IsValid() && !Mine->IsActorBeingDestroyed() ? TEXT("STILL THERE") : TEXT("gone"))); }
		else if (Stage == 16 && In > 1.) { ADHCar* V = City->Spawn(TEXT("sedan"), FVector2D(0., 2.), FVector2D(0, -1), false, FLinearColor(.02f, .02f, .2f)); if (V) { V->bLocked = false; V->bStolen = true; GetIn(V); } Next(TEXT("in front of the garage")); } else if (Stage == 17 && In > 2.) { Cash0 = Q->Cash; const bool b = Take(TEXT("Sell it to Kessler")); Next(*FString::Printf(TEXT("%s: %d, on foot %d"), b ? TEXT("Kessler paid") : TEXT("KESSLER DOES NOT BUY"), Q->Cash - Cash0, !Car)); Long = T + 1.; }
	}
	else if (Script == TEXT("lanhost") && Truck) // drives past, stops, gets out, walks up, goes away; the other one watches (languest)
	{
		Long = 75.; if (Stage == 0 && T > 30.) { Truck->Place(FVector(-6400., -4800., 5.), FVector(0, -1, 0)); GetIn(Truck); Next(TEXT("in the truck")); } else if (Stage == 1) { Gas = Truck->Speed < 7.f ? .8f : 0.f; if (Where().Y < -7300.) Next(TEXT("there")); } else if (Stage == 2) { Stop = 1.f; if (In > 3.) { GetOut(true); Next(TEXT("out")); } } else if (Stage == 3) { Yaw = 0.f; F = In > 1. && In < 3. ? 1.f : 0.f; if (In > 14.) Next(TEXT("going")); } else if (Stage == 4) Long = T - 1.;
	}
	else if (Script == TEXT("languest") && City)
	{
		Long = 90.; if (Stage == 0 && T > 1.) { Put(FVector(-5880., -8100., 110.), 135.f); Next(TEXT("watching")); } Yaw = 135.f; if (int32(T * 2.) != int32((T - GetWorld()->GetDeltaSeconds()) * 2.)) { FString L; if (UDHNet* Nn = UDHNet::Get(this)) for (const auto& O : Nn->Others) { const ADHPerson* B = O.Value.Body.Get(); const ADHCar* V = O.Value.Car.Get(); L += FString::Printf(TEXT(" %s body %s mood %d hidden %d | car %s '%s'"), *O.Value.Name, B ? *(B->GetActorLocation() * .01).ToCompactString() : TEXT("-"), B ? int32(B->Mood) : -1, B && B->IsHidden(), V ? *(V->GetActorLocation() * .01).ToCompactString() : TEXT("-"), *O.Value.Kind); } UE_LOG(LogTemp, Display, TEXT("ACT languest %.1f:%s"), T, *L); }
	}
	else if (Script == TEXT("roads") && Truck) // every lane, both ways, full throttle for six seconds: who stops, and at what
	{
		Long = 1e6; static const double Ys[] = { -110., -90., -70., -56., -30., -10., 10., 24., 50., 90. }; const int32 N = Stage - 1; if (Stage == 0) { if (T > 1.) { GetIn(Truck); Next(TEXT("go")); } } else if (N >= 80) Long = T - 1.; else { static const double Xs[] = { -66., 66., 198., -198. }; const double X = Xs[N / 20]; const bool bUp = (N % 2) != 0; const FVector At = FVector((X + (bUp ? 1.9 : -1.9)) * 100., Ys[(N % 20) / 2] * 100., 5.); static bool bSet = false; static FVector From; if (!bSet) { Truck->Place(At, FVector(0, bUp ? -1 : 1, 0)); bSet = true; From = At; } Gas = In > 1.5 ? 1.f : 0.f; Yaw = Truck->GetActorRotation().Yaw; if (In > 6.) { const double Went = (Truck->GetActorLocation() - From).Size2D() * .01; FString L; if (Went < 20.) { TArray<FHitResult> Hs; FCollisionQueryParams Qp; Qp.AddIgnoredActor(Truck); Qp.AddIgnoredActor(this); const FVector P = Truck->GetActorLocation(); GetWorld()->SweepMultiByObjectType(Hs, P, P + Truck->GetActorForwardVector() * 700., Truck->GetActorQuat(), FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeBox(FVector(100., 100., 60.)), Qp); for (const FHitResult& H : Hs) L += FString::Printf(TEXT(" [%s/%s %.1f %.1f %.1f]"), *GetNameSafe(H.GetActor()), *GetNameSafe(H.GetComponent()), H.ImpactPoint.X * .01, H.ImpactPoint.Y * .01, H.ImpactPoint.Z * .01); } bSet = false; Next(*FString::Printf(TEXT("%.1f %.1f %s went %.1f %s%s"), From.X * .01, From.Y * .01, bUp ? TEXT("up") : TEXT("down"), Went, Went < 20. ? TEXT("STUCK") : TEXT("ok"), *L)); } }
	}
	else if (Script == TEXT("monkey")) // any key at any time, as fast as it goes: nothing may break
	{
		const float Dt = GetWorld()->GetDeltaSeconds(); Long = 240.; FParse::Value(FCommandLine::Get(), TEXT("For="), Long); if (!PC) return; static FRandomStream Rn(1); static bool bSeeded = false; if (!bSeeded) { bSeeded = true; int32 Sd = 1; FParse::Value(FCommandLine::Get(), TEXT("Seed="), Sd); Rn.Initialize(Sd); } static const FKey K[] = { EKeys::W, EKeys::W, EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::E, EKeys::E, EKeys::E, EKeys::F, EKeys::F, EKeys::Q, EKeys::G, EKeys::H, EKeys::L, EKeys::R, EKeys::M, EKeys::J, EKeys::One, EKeys::Two, EKeys::Three, EKeys::SpaceBar, EKeys::LeftShift, EKeys::LeftMouseButton, EKeys::RightMouseButton, EKeys::Escape, EKeys::Down, EKeys::Up, EKeys::Left, EKeys::Right, EKeys::Enter }; static TMap<FKey, double> Dn;
		for (auto It = Dn.CreateIterator(); It; ++It) if (T > It.Value()) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(It.Key(), IE_Released, 0.f)); It.RemoveCurrent(); } if (Rn.FRand() < Dt * 6.f) { const FKey Q = K[Rn.RandRange(0, UE_ARRAY_COUNT(K) - 1)]; if (!Dn.Contains(Q)) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(Q, IE_Pressed, 1.f)); Dn.Add(Q, T + (Q == EKeys::W ? Rn.FRandRange(.5f, 5.f) : Rn.FRandRange(.05f, .9f))); Presses++; } } if (Rn.FRand() < Dt) Yaw += Rn.FRandRange(-120.f, 120.f);
		if (Rn.FRand() < Dt * .03f) { static const FVector2D Sp[] = { { 13., -17. }, { 0., 30. }, { 380., -20. }, { 640., 30. }, { 18., 48. }, { -520., -190. }, { 66., 500. }, { 21., -10. }, { -50., 27. }, { 800., 440. }, { -800., -440. } }; const FVector2D W = Sp[Rn.RandRange(0, UE_ARRAY_COUNT(Sp) - 1)]; if (Car) {} else if (Truck && Rn.FRand() < .5f) { Truck->Place(FVector(0., Rn.FRandRange(-4000.f, 4000.f), 5.), FVector(0, 1, 0)); GetIn(Truck); } else Put(FVector(W.X * 100., W.Y * 100., 120.), Yaw); } if (Where().Z < -3000.) { UE_LOG(LogTemp, Error, TEXT("ACT monkey FELL OUT OF THE WORLD at %s"), *Where().ToString()); Put(FVector(1300., -1700., 100.), 0.f); }
		bMenu = bMenu || false;
	}
	else if (Script == TEXT("stairs")) { Long = 24.; if (Stage == 0 && T > 1.) { Put(FVector(1500., 4805., 105.), 0.f); Next(TEXT("from the west")); } else if (Stage == 1 && In > 9.) { if (Where().Z < -300.) { Next(TEXT("went down")); Long = T - 1.; } else { Put(FVector(2700., 4805., 105.), 180.f); Next(TEXT("from the east")); } } else if (Stage == 2 && In > 9.) Next(Where().Z < -300. ? TEXT("went down") : TEXT("NO WAY DOWN")); Yaw = Stage < 2 ? 0.f : 180.f; F = In > .5 && Stage ? 1.f : 0.f; }
	else if (Script == TEXT("idle")) Long = 9.;
	else if (Script == TEXT("tow") && G)
	{
		Long = 40.;
		if (Stage == 0 && T > 1.) { GetIn(Truck); ADHCar* B = nullptr; double D = 1e9; for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (*It != Truck && !It->Sitter) { const double X = FVector::Dist(It->GetActorLocation(), Truck->GetActorLocation()); if (X < D && FMath::Abs(It->GetActorForwardVector().X) > .9) { D = X; B = *It; } } if (B) { const FVector E = B->OnGround(FVector(0., 0., -B->Size.X * .5)), Fw = B->GetActorForwardVector(); Truck->Place(FVector(E.X, E.Y, 5.) + Fw * (Truck->Size.X * 50. + 170.), Fw); } Next(B ? *B->Kind : TEXT("no car")); }
		else if (Stage == 1 && In > 1.5) { UE_LOG(LogTemp, Display, TEXT("ACT offer: %s"), *G->Offer()); G->Use(); Next(G->Busy() ? TEXT("hooking") : TEXT("NOT HOOKED")); }
		else if (Stage == 2 && (G->Step == UDHTow::Held || In > 14.)) Next(G->Step == UDHTow::Held ? TEXT("held") : TEXT("NOT HELD"));
		else if (Stage == 3) { Gas = In < 5. ? .7f : 0.f; R = In > 2. && In < 3. ? -.4f : In > 3. && In < 4. ? .4f : 0.f; Stop = In > 5. ? 1.f : 0.f; if (In > 7.5) { Next(TEXT("drove")); Truck->Hull->SetPhysicsLinearVelocity(FVector(0)); Truck->Place(FVector(1800., -2300., 5.), FVector(0, 1, 0)); } }
		else if (Stage == 4 && In > 1.5) { G->Use(); Next(*G->Offer()); } else if (Stage == 5 && In > 3.) Next(*FString::Printf(TEXT("money %d, delivered %d, load %d"), City->Cash(), City->Delivered, G->Load != nullptr));
		if (G->Load) UE_LOG(LogTemp, Verbose, TEXT("load"));
	}
	else if (Script == TEXT("chase") && G)
	{
		Long = 75.; if (Stage == 0 && T > 1.) { Put(FVector(3000., -3300., 100.), 0.f); City->Heat = 1.f; City->LastSeen = Where(); Next(TEXT("wanted")); }
		else if (Stage == 1) { if (City->Fade > 0.f) Next(TEXT("caught on foot")); else if (In > 45.) Next(TEXT("NOT CAUGHT")); }
		else if (Stage == 2 && In > 5.) { GetIn(Truck); City->Heat = 1.f; City->LastSeen = Where(); Next(Truck == Car ? TEXT("in the truck at the yard") : TEXT("NOT IN")); }
		else if (Stage == 3) { Gas = In < 9. && FMath::Abs(Truck->Speed) < 9.f ? .8f : 0.f; const FVector P = Truck->GetActorLocation() * .01; const double Aim = P.Y > -36. ? -90. : 0.; R = FMath::Clamp(float(FMath::FindDeltaAngleDegrees(Truck->GetActorRotation().Yaw, Aim)) * .04f, -1.f, 1.f); }
	}
	const FVector P = Where(); if (T - Logged >= (Long > 30. ? 2. : .5))
	{
		Logged = T; int32 Units = 0, Go = 0; double Near = 999.; FString Tr; if (City) for (const FDHDriver& D : City->Drivers) if (ADHCar* C = D.Car.Get()) { if (D.bUnit) { Units++; Near = FMath::Min(Near, FVector::Dist2D(C->GetActorLocation(), P) * .01); } else { if (FMath::Abs(C->Speed) > 1.f) Go++; } Tr += FString::Printf(TEXT(" %.0f,%.0f/%.0f"), C->GetActorLocation().X * .01, C->GetActorLocation().Y * .01, C->Speed); }
		UE_LOG(LogTemp, Display, TEXT("ACT %s t %.1f in %d at %.1f %.1f %.2f speed %.1f tilt %.2f | people %d cars %d moving %d units %d near %.0f wanted %d seen %d money %d%s"), *Script, T, Car != nullptr, P.X * .01, P.Y * .01, P.Z * .01, Car ? Car->Speed : GetVelocity().Size() * .01, Car ? Car->GetActorUpVector().Z : 1., City ? City->People.Num() : 0, City ? City->Drivers.Num() : 0, Go, Units, Near, City ? City->Wanted : 0, City && City->bSeen, City ? City->Cash() : 0, *Tr);
		if (G && G->Load) { const FVector L = G->Load->GetActorLocation() * .01; UE_LOG(LogTemp, Display, TEXT("ACT load at %.1f %.1f %.2f step %d raise %.2f"), L.X, L.Y, L.Z, int32(G->Step), G->Raise); }
	}
	if (T > Long) UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, true);
}
