// What Nick sees: through his eyes, from behind, over the shoulder; and in a car from behind, further back, the driver's seat, the bonnet, the bumper and the front wheel.
#include "DHNick.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DHFolk.h"
#include "DHBike.h"
#include "DHCar.h"
#include "DHDocks.h"
#include "DHState.h"
#include "DHTow.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

static float Ease(float Dt, float Rate) { return 1.f - FMath::Exp(-Dt * Rate); }
static float Noise(double T, double At) { return FMath::PerlinNoise1D(float(T) + float(At) * 3.7f); }
void ADHNick::Kick(float P, float Y, float R) { KickV += FVector(P, Y, R) * 9.; }

FVector ADHNick::Clear(const FVector& From, const FVector& To, float Gap, bool bCars) const
{
	const FVector D = (To - From).GetSafeNormal(); if (D.IsNearlyZero()) return To; FCollisionObjectQueryParams O(ECC_WorldStatic); if (bCars) O.AddObjectTypesToQuery(ECC_PhysicsBody); FCollisionQueryParams Q(SCENE_QUERY_STAT(DHEyes), false, this); if (Car) Q.AddIgnoredActor(Car); if (Body) Q.AddIgnoredActor((const AActor*)Body.Get());
	FHitResult H; return GetWorld()->LineTraceSingleByObjectType(H, From, To + D * Gap, O, Q) ? From + D * FMath::Max(0., FVector::Dist(From, H.ImpactPoint) - Gap) : To;
}

void ADHNick::SetShot(int32 I) { if (Car) { CarShot = FMath::Clamp(I, 1, 6); LookX = LookY = 0.f; } else FootShot = FMath::Clamp(I, 1, 3); }
bool ADHNick::Outside() const { return Car ? CarShot != 3 : Eyes > .2f; }

void ADHNick::Smearing(const FQuat& Look)
{
	const FRotator D = (WasLook.Inverse() * Look).Rotator(); WasLook = Look; const UDHState* St = UDHState::Get(this); const bool bOn = St && St->bBlur; const double Span = FMath::Max(.3, FMath::DegreesToRadians(double(FovNow))); FVector2D B(FMath::DegreesToRadians(D.Yaw) / (Span * 1.78) * .42, -FMath::DegreesToRadians(D.Pitch) / Span * .42); const double L = B.Size(); if (!bOn || L > .4) B = FVector2D(0); else if (L > .035) B *= .035 / L;
	const float Rush = bOn && Car ? FMath::Clamp(FMath::Abs(Car->Speed) - 9.f, 0.f, 22.f) / 22.f * .05f : 0.f; if (!Smear) { UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Smear.M_Smear"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!M) return; Smear = UMaterialInstanceDynamic::Create(M, this); }
	const bool bAny = B.Size() > .0006 || Rush > .001f; if (bAny) { Smear->SetVectorParameterValue(TEXT("smear"), FLinearColor(B.X, B.Y, Rush, 0.f)); } Eye->AddOrUpdateBlendable(Smear, bAny ? 1.f : 0.f);
}
void ADHNick::CalcCamera(float Dt, FMinimalViewInfo& Out)
{
	Super::CalcCamera(Dt, Out); if (Seen == GFrameCounter) { Out.Location = View.GetLocation(); Out.Rotation = View.Rotator(); Out.FOV = ViewFov; return; } Seen = GFrameCounter; Dt = FMath::Clamp(Dt, 0.f, .1f); if (const UDHFolk* Fo = UDHFolk::Get(this)) if (Fo->bWatch) { const float Tw = GetWorld()->GetTimeSeconds(); View = FTransform(FRotator(Fo->Pitch + .05 * FMath::Sin(Tw * 1.3), Fo->Yaw + .06 * FMath::Sin(Tw * .9), 0.), UDHFolk::Eye()); ViewFov = Fo->Fov; Out.Location = View.GetLocation(); Out.Rotation = View.Rotator(); Out.FOV = ViewFov; return; }
	const UDHState* St = UDHState::Get(this); const float Fov = St ? St->Fov : 74.f; float Want = Fov;
	for (float Left = Dt; Left > 0.f;) { const float H = FMath::Min(Left, .008f); KickV += (KickP * -170. - KickV * 17.) * H; KickP += KickV * H; Left -= H; }
	if ((Car != nullptr) != bWasCar) { bWasCar = Car != nullptr; if (bSeenOnce) { Blend = 0.f; BlendFrom = View; } if (Car) { Chase = Car->GetActorRotation().Yaw; Surge = SwingBy = FarBack = 0.f; WasSpeed = Car->Speed; Bob = FVector(0); } else EyeZ = -1e9; }
	FTransform G = Car ? FromCar(Dt, Want) : FromFeet(Dt, Want); if (Blend < 1.f) { Blend = FMath::Min(1.f, Blend + Dt / .6f); const float K = FMath::SmoothStep(0.f, 1.f, Blend); G = FTransform(FQuat::Slerp(BlendFrom.GetRotation(), G.GetRotation(), K), FMath::Lerp(BlendFrom.GetLocation(), G.GetLocation(), double(K))); }
	const float S = FMath::Min(1.2f, Shake) * FMath::Min(1.2f, Shake) * (UDHState::Get(this) ? UDHState::Get(this)->Jolt : 1.f); const FVector J = FVector(Noise(Clock * 19., 0.), Noise(Clock * 19., 40.), Noise(Clock * 15., 80.)) * S; const FQuat Q = G.GetRotation() * FRotator(FMath::RadiansToDegrees(J.X * .09 + KickP.X), FMath::RadiansToDegrees(J.Y * .08 - KickP.Y), FMath::RadiansToDegrees(J.Z * .12 - KickP.Z)).Quaternion();
	View = FTransform(Q, G.GetLocation() + Q.RotateVector(FVector(-J.Z, J.X, J.Y) * 10.)); FovNow = bSeenOnce ? FMath::Lerp(FovNow, Want, Ease(Dt, 5.f)) : Want; bSeenOnce = true; EyeRel = View.GetRelativeTransform(GetActorTransform());
	ViewFov = FMath::RadiansToDegrees(2.f * FMath::Atan(16.f / 9.f * FMath::Tan(FMath::DegreesToRadians(FovNow * 9.f / 16.f * 1.12f) * .5f))); // the setting has always been counted this way
	Smearing(G.GetRotation()); Out.Location = View.GetLocation(); Out.Rotation = View.Rotator(); Out.FOV = ViewFov; Out.PerspectiveNearClipPlane = Car && Car->IsBike() && CarShot == 3 ? 30.f : 4.5f; if (bTorch && (Car || Hp <= 0.f)) bTorch = false; if (Torch->IsVisible() != bTorch) { Torch->SetVisibility(bTorch); Torch->SetWorldRotation(Out.Rotation); } if (bTorch) { const FQuat Tq = FQuat::Slerp(Torch->GetComponentQuat(), (Out.Rotation + FRotator(-2.9f, 0.f, 0.f)).Quaternion(), 1.f - FMath::Exp(-GetWorld()->GetDeltaSeconds() * 16.f)); const FVector From = FootShot == 2 ? Out.Location : GetActorLocation() + FVector(0, 0, 62.); Torch->SetWorldLocationAndRotation(From + Tq.RotateVector(FVector(25., -18., -22.)), Tq); } Eye->SetWorldLocationAndRotation(Out.Location, Out.Rotation);
}

FTransform ADHNick::FromFeet(float Dt, float& Want)
{
	const FVector A = GetActorLocation(), V = GetVelocity() * .01; const double Feet = A.Z - 93.; const bool bOn = GetCharacterMovement()->IsMovingOnGround() || GetCharacterMovement()->MovementMode == MOVE_None; EyeZ = !bOn || FMath::Abs(EyeZ - Feet) > 70. ? Feet : FMath::Lerp(EyeZ, Feet, double(Ease(Dt, 16.f)));
	const float Sp = float(V.Size2D()), Amp = FMath::Clamp(Sp / 3.f, 0.f, 1.5f), Ph = float(Stride) * UE_PI; Bob = FMath::Lerp(Bob, FVector(FMath::Sin(Ph) * .018, -FMath::Abs(FMath::Sin(Ph)) * .020, 0.) * Amp + FVector(0, FMath::Sin(Clock * 1.5) * .004, 0), double(Ease(Dt, 14.f))); Dip = FMath::Lerp(Dip, 0.f, Ease(Dt, 9.f)); Want += FMath::Clamp(Sp - 3.2f, 0.f, 3.f) * 2.f;
	const FRotator Flat(0., Yaw, 0.); const FVector Fw = Flat.Vector(), Rt = Flat.RotateVector(FVector(0, 1, 0)); CamTilt = FMath::Lerp(CamTilt, float(V | Rt) * .0055f - FMath::Sin(Ph) * .004f * Amp, Ease(Dt, 7.f)); if (bAiming) Want = 58.f; const float Low = Hp <= 0.f ? 1.15f : 0.f; CamLow = FMath::FInterpConstantTo(CamLow, Low, Dt, 1.6f);
	const FQuat B = FRotator(Pitch, Yaw, FMath::RadiansToDegrees(CamTilt) - 45.f * CamLow).Quaternion(); const FVector At = FVector(A.X, A.Y, EyeZ) + FVector(0, 0, 166. + Dip * 100. - CamLow * 100.); const FVector Ey = At + B.RotateVector(FVector(0., Bob.X, Bob.Y)) * 100.;
	const bool bLies = Lies > 0.f; Eyes = FMath::FInterpConstantTo(Eyes, (FootShot == 1 && !bLies) || Hp <= 0.f ? 0.f : 1.f, Dt, 3.5f); Shoulder = FMath::FInterpConstantTo(Shoulder, FootShot == 3 ? 1.f : 0.f, Dt, 3.5f); if (Eyes <= 0.f) return FTransform(B, Ey);
	const float E = FMath::SmoothStep(0.f, 1.f, Eyes), So = FMath::SmoothStep(0.f, 1.f, Shoulder); const FQuat Aim = FRotator(FMath::Clamp(Pitch, -65.9f, 43.f), Yaw, 0.).Quaternion(); const FVector Base = At + FVector(0, 0, FMath::Lerp(12., 2., double(So))); FVector Far = Clear(Base, Base + Aim.GetRightVector() * 56. * So * E, 22.f, true); Far = Clear(Far, Far - Aim.GetForwardVector() * FMath::Lerp(290., 165., double(So)) * E, 22.f, true);
	return FTransform(FQuat::Slerp(B, Aim, E), FMath::Lerp(Ey, Far, double(E)));
}

FTransform ADHNick::FromCar(float Dt, float& Want)
{
	ADHCar* C = Car; const FTransform X(C->GetActorQuat(), C->OnGround(FVector(0))); const FVector V = C->GetVelocity() * .01; const float Sp = FMath::Abs(C->Speed); const APlayerController* PC = Cast<APlayerController>(GetController()); const bool bKeys = Script.IsEmpty() && !bMenu; const float Back = bKeys && PC && (PC->IsInputKeyDown(EKeys::Q) || PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick)) ? 180.f : 0.f;
	if (SeenKind != C->Kind) { SeenKind = C->Kind; Hood = -.9f; Cargo = 0.f; Grips = FVector(0); Bend = 0.f; if (const auto D = ADHCar::Data(C->Kind)) { const TArray<TSharedPtr<FJsonValue>>* L; if (D->TryGetArrayField(TEXT("hood"), L) && L->Num()) Hood = (*L)[0]->AsNumber(); if (D->TryGetArrayField(TEXT("cargo"), L) && L->Num() > 4) Cargo = (*L)[4]->AsNumber(); if (D->TryGetArrayField(TEXT("grips"), L) && L->Num() > 2) Grips = FVector((*L)[0]->AsNumber(), (*L)[1]->AsNumber(), (*L)[2]->AsNumber()); const TSharedPtr<FJsonObject>* Q; double T = 0.; if (D->TryGetObjectField(TEXT("spec"), Q) && (*Q)->TryGetNumberField(TEXT("stoop"), T)) Bend = FMath::Max(0., T); } }
	const ADHBike* Bk = Cast<ADHBike>(C); const float Turning = Dt > 0.f ? float(C->Hull->GetPhysicsAngularVelocityInRadians().Z) : 0.f; auto In = [&](const FVector& P) { return X.TransformPosition(FVector(-P.Z, P.X, P.Y) * 100.); };
	if (CarShot >= 4) // bolted to the body
	{
		Want += FMath::Clamp(Sp * .3f, 0.f, 9.f); FVector At(0, C->Belt + .30, Hood - .12); float T = LookX, L = LookY - 3.4f; if (CarShot == 5) { At = FVector(0, C->Rock + .34, -C->Size.X * .5 - .22); L = LookY; } else if (CarShot == 6) { At = FVector(-C->Size.Y - .62, C->WheelRadius + .42, C->Axles.X + 1.75); T += 9.2f; }
		if (Bk) At = CarShot == 4 ? FVector(0, C->Belt + .42, -.35) : CarShot == 5 ? FVector(0, .62, C->Axles.X - .42) : FVector(-.62, .42, C->Axles.X + 1.35); return FTransform(X.GetRotation() * FRotator(0, 0, Bk && CarShot == 4 ? FMath::RadiansToDegrees(Bk->Lean) * .6f : 0.f).Quaternion() * FRotator(L, T + Back, 0.).Quaternion(), In(At));
	}
	if (CarShot == 3)
	{
		Want += FMath::Clamp(Sp * .25f, 0.f, 7.f) - 4.f; const FVector Gv = Dt > 0.f ? (V - CamV) / FMath::Max(Dt, .004f) : FVector(0); CamV = FMath::Lerp(CamV, V, double(Ease(Dt, 6.f))); const FVector Lg = X.GetRotation().UnrotateVector(Gv); Bob = FMath::Lerp(Bob, FVector(FMath::Clamp(-Lg.Y * .0012, -.04, .04), 0., FMath::Clamp(Lg.X * .0011, -.05, .05)), double(Ease(Dt, 7.f)));
		if (Bk) { float H = C->DriverAt.Y + .80f - Bend * .22f, Z = C->DriverAt.Z - .04f - Bend * .40f; const float Lw = Grips.Y; if (Grips.Z > Z - (H - Lw) * .35f) { H -= .12f; Z = Grips.Z + (H - Lw) * .66f; } const FVector P = Bk->SeatOn()->GetComponentTransform().TransformPosition(FVector(-Z - Bob.Z, Bob.X, H + Bob.Y) * 100.); return FTransform(X.GetRotation() * FRotator(0, 0, FMath::RadiansToDegrees(Bk->Lean) * .62f).Quaternion() * FRotator(0., LookX + Back + FMath::RadiansToDegrees(C->SteerNow) * .3f, 0.).Quaternion() * FRotator(LookY - 15.5f, 0., 0.).Quaternion(), P); }
		const FVector P(C->DriverAt.X + Bob.X, FMath::Min(C->Size.Z - .235, C->Belt + .27) + Bob.Y, C->DriverAt.Z - .08 + Bob.Z); return FTransform(X.GetRotation() * FRotator(LookY - 4.3f, LookX + Back + FMath::RadiansToDegrees(C->SteerNow) * .22f, 0.).Quaternion(), In(P));
	}
	Want += -10.f + 30.f * FMath::SmoothStep(3.f, 44.f, Sp); FVector N = X.GetUnitAxis(EAxis::X); if (V.Size() > 4. && C->Speed > 0.f) N = FMath::Lerp(N, V.GetSafeNormal(), .55); const float To = N.Size2D() > .05 ? float(N.Rotation().Yaw) : Chase; Chase += FMath::FindDeltaAngleDegrees(Chase, To) * Ease(Dt, 4.2f + Sp * .06f);
	const FVector D = FRotator(0., Chase + LookX + Back, 0.).Vector(), R(-D.Y, D.X, 0.); const float Len = Bk ? 3.1f : C->Size.X; FVector Pv = X.GetLocation() + (Bk && !Bk->bFallen ? X.GetUnitAxis(EAxis::Z) /* up the side of the tunnel, straight above it is inside the wall */ : FVector(0, 0, 1.)) * C->Size.Z * 78.; if (Cargo > 0.f) Pv.Z = FMath::Max(Pv.Z, X.GetLocation().Z + Cargo * 86.); const float Tall = FMath::Clamp(float(Pv.Z - X.GetLocation().Z) * .01f - 1.3f, 0.f, 1.5f), Fast = FMath::SmoothStep(6.f, 40.f, Sp);
	const float Pull = (C->Speed - WasSpeed) / FMath::Max(Dt, .004f); WasSpeed = C->Speed; Surge = FMath::Lerp(Surge, FMath::Clamp(Pull / 9.f, -1.f, 1.f), Ease(Dt, 2.6f)); Want += FMath::Max(0.f, Surge) * 5.f; const float Side = V.Size() > 4. ? float(X.GetUnitAxis(EAxis::Y) | V) : 0.f; SwingBy = FMath::Lerp(SwingBy, FMath::Clamp(-Side * .09f - Turning * .22f, -.9f, .9f), Ease(Dt, 3.f));
	float Room = CarShot == 2 ? 3.2f : 0.f; if (C->Gear && C->Gear->Load) Room += C->Gear->Load->Size.X * .8f; FarBack = FMath::Lerp(FarBack, Room, Ease(Dt, 2.5f)); const float Bk2 = Len * .5f + 2.75f + Surge * .65f - Fast * .35f + Tall * 1.5f + FarBack;
	FVector At = Pv - D * Bk2 * 100. + R * SwingBy * 100. + FVector(0, 0, (1.18 + Tall * .75 - Fast * .24 + FarBack * .22 - FMath::DegreesToRadians(LookY) * 2.4) * 100.); At += FVector(Noise(Clock * 26., 7.), 0., Noise(Clock * 31., 90.)) * 5. * Fast * Fast; if (Pv.Z < -50.) // along a tunnel wall a thin line gets past it, and the picture then shows what is behind it
	{
		FCollisionQueryParams Wq(SCENE_QUERY_STAT(DHEyesRound), false, this); Wq.AddIgnoredActor(C); const FCollisionObjectQueryParams Wo(ECC_WorldStatic); double Rd = 32.; while (Rd > 6. && GetWorld()->OverlapAnyTestByObjectType(Pv, FQuat::Identity, Wo, FCollisionShape::MakeSphere(Rd), Wq)) Rd -= 5.; FHitResult H; if (GetWorld()->SweepSingleByObjectType(H, Pv, At, FQuat::Identity, Wo, FCollisionShape::MakeSphere(Rd), Wq)) At = H.Location;
	}
	else At = Clear(Pv, At, 30.f, false); At.Z = FMath::Max(At.Z, FMath::Min(45., X.GetLocation().Z + 45.));
	if (X.GetLocation().Z < -50.) { FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, At, At + FVector(0, 0, 30.), FCollisionObjectQueryParams(ECC_WorldStatic))) At.Z = H.ImpactPoint.Z - 30.; }
	CamTilt = FMath::Lerp(CamTilt, FMath::Clamp(Turning * .05f * (.5f + Fast), -.09f, .09f), Ease(Dt, 4.f)); FRotator Rr = (Pv + D * 600. + FVector(0, 0, 2.) - At).Rotation(); Rr.Roll = FMath::RadiansToDegrees(CamTilt); return FTransform(Rr, At);
}
