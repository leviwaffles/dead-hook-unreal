#include "DHBike.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHTown.h"
#include "DHUnder.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

static constexpr float FallHit = 6.5f, LiftBy = .42f, Ratio[] = { .17f, .32f, .50f, .72f, 1.02f };
/** From the old space (x right, y up, z back) to that of the picture (x right, y back, z up), in centimetres. */
static FVector Pic(const FVector& P) { return FVector(P.X, P.Z, P.Y) * 100.; }

bool ADHBike::Is(const FString& W) { static const TSet<FString> K = { TEXT("scooter"), TEXT("courier"), TEXT("cruiser"), TEXT("sport"), TEXT("policebike") }; return K.Contains(W); }
FLinearColor ADHBike::PaintOf(const FString& W, uint32 Pick)
{
	const TSharedPtr<FJsonObject> D = ADHCar::Data(W); const TArray<TSharedPtr<FJsonValue>>* A = nullptr; if (!D || !D->TryGetArrayField(TEXT("paints"), A) || !A->Num()) return FLinearColor(.03f, .03f, .035f); const auto& C = (*A)[Pick % A->Num()]->AsArray(); return FLinearColor(C[0]->AsNumber(), C[1]->AsNumber(), C[2]->AsNumber());
}

ADHBike::ADHBike()
{
	Sway = CreateDefaultSubobject<USceneComponent>(TEXT("Sway")); Sway->SetupAttachment(Hull); Visual->SetupAttachment(Sway); Rake = CreateDefaultSubobject<USceneComponent>(TEXT("Rake")); Rake->SetupAttachment(Visual); Front = CreateDefaultSubobject<USceneComponent>(TEXT("Front")); Front->SetupAttachment(Rake);
	Steering->SetupAttachment(Front); Wheels[0]->SetupAttachment(Front); Stand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stand")); Stand->SetupAttachment(Visual); Stand->SetCollisionProfileName(TEXT("NoCollision")); for (USpotLightComponent* L : Heads) L->SetupAttachment(Sway); Tail->SetupAttachment(Sway);
}

void ADHBike::Configure(const FString& What, FLinearColor Colour, float HowOld, float HowDirty, bool bLaw)
{
	if (const TSharedPtr<FJsonObject> C = Data(What))
	{
		auto V3 = [&](const TCHAR* K) { const auto& A = C->GetArrayField(K); return FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()); }; RakeAt = V3(TEXT("steering")); FrontAt = V3(TEXT("front")); Pillion = V3(TEXT("pillion")); Grips = V3(TEXT("grips")); Pegs = V3(TEXT("pegs")); Pegs2 = V3(TEXT("pegs2")); RakeBy = C->GetNumberField(TEXT("rake"));
		const auto S = C->GetObjectField(TEXT("spec")); Tyre = S->GetNumberField(TEXT("grip")); Quick = S->GetNumberField(TEXT("turn")); Stoop = S->GetNumberField(TEXT("stoop")); Hurtful = S->GetNumberField(TEXT("hurt")); Sort = S->GetStringField(TEXT("engine"));
		auto M = [&](const TCHAR* P) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Cars/%s_%s.%s_%s"), *What, P, *What, P), nullptr, LOAD_NoWarn | LOAD_Quiet); }; BackMesh = M(TEXT("wheel2")); StandMesh = What == TEXT("scooter") ? nullptr : M(TEXT("stand"));
	}
	Super::Configure(What, Colour, HowOld, HowDirty, bLaw);
}

void ADHBike::Show()
{
	Super::Show(); Hull->SetBoxExtent(FVector((Size.X - .3) * 50., 17., 27.)); Cabin->SetCollisionEnabled(ECollisionEnabled::NoCollision); Cabin->SetBoxExtent(FVector(4.)); Sway->SetRelativeLocation(FVector(0, 0, -HullZ())); Visual->SetRelativeLocation(FVector(0)); Stand->SetStaticMesh(StandMesh);
	Rake->SetRelativeLocationAndRotation(Pic(RakeAt), FQuat(FVector::XAxisVector, -RakeBy)); Steering->SetRelativeLocationAndRotation(FVector(0), FQuat::Identity); Wheels[0]->SetStaticMesh(WheelMesh); Wheels[1]->SetStaticMesh(BackMesh); Wheels[2]->SetStaticMesh(nullptr); Wheels[3]->SetStaticMesh(nullptr);
	if (SteeringMesh) { const int32 P = Steering->GetMaterialIndex(TEXT("paint")), B = Body->GetMaterialIndex(TEXT("paint")); if (P >= 0 && B >= 0) Steering->SetMaterial(P, Body->GetMaterial(B)); }
	for (USpotLightComponent* L : Heads) L->SetRelativeLocationAndRotation(FVector(-(HeadAt.Z - .1) * 100., 0., HeadAt.Y * 100.), FRotator(-3.4, 0., 0.)); Tail->SetRelativeLocation(FVector(-(TailAt.Z + .25) * 100., 0., TailAt.Y * 100.)); Pose(0.f);
}
void ADHBike::Lamps(float B) { Super::Lamps(B); Heads[1]->SetVisibility(false); }

void ADHBike::PoliceKit()
{
	UStaticMesh* Box = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); UMaterialInterface* Lamp = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_lamp_head.P_lamp_head"));
	for (int32 I = 0; I < 2; I++)
	{
		const double S = I ? 1. : -1.; const FLinearColor Q = I ? FLinearColor(.02f, .08f, 1.f) : FLinearColor(1.f, .012f, .008f); UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(Sway); C->RegisterComponent(); C->SetStaticMesh(Box); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetRelativeLocation(FVector(-(HeadAt.Z + .10) * 100., S * 24., 103.)); C->SetRelativeScale3D(FVector(.08, .10, .10));
		UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0, Lamp); M->SetVectorParameterValue(TEXT("tint"), Q * .5f); M->SetVectorParameterValue(TEXT("glow_color"), Q); BarMats.Add(M);
		UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(Sway); L->RegisterComponent(); L->SetRelativeLocation(FVector(70., S * 40., 125.)); L->SetIntensityUnits(ELightUnits::Candelas); L->SetLightColor(Q); L->SetAttenuationRadius(1500.f); L->SetCastShadows(false); L->SetVisibility(false); BarLights.Add(L);
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); T->SetupAttachment(Sway); T->RegisterComponent(); T->SetText(FText::FromString(TEXT("POLICE"))); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter); T->SetWorldSize(11.f); T->SetTextRenderColor(FColor(14, 26, 74)); T->SetRelativeLocationAndRotation(FVector(-75., S * 31.2, 47.), FRotator(0., S * 90., 0.)); T->SetCastShadow(false);
	}
}

// ------------------------------------------------------------------ who sits on it
USceneComponent* ADHBike::SeatOn() const { return Sway; }
FVector ADHBike::SeatAt(int32 S) const { const FVector P = S ? Pillion : DriverAt; return FVector(-P.Z * 100., 0., P.Y * 100. + 7.5 - 48. + 91.); }
FTransform ADHBike::Across() const { return FTransform(FQuat(FVector::ZAxisVector, UE_DOUBLE_HALF_PI), FVector(-Pillion.Z * 100., 0., Pillion.Y * 100.)); }
/** Where a hand belongs, in the old space: the bars turn, so the grips go with them. */
FVector ADHBike::Grip(float S) const
{
	const FQuat Tilt(FVector::XAxisVector, -RakeBy), Turned(FVector::ZAxisVector, bFallen ? .35 : Bar); const FVector H = Pic(RakeAt), G = Pic(FVector(Grips.X * S, Grips.Y, Grips.Z)); const FVector P = H + Tilt.RotateVector(Turned.RotateVector(Tilt.UnrotateVector(G - H))); return FVector(P.X, P.Z, P.Y) * .01;
}
void ADHBike::Riding(FDHMoves& M, int32 S)
{
	const FVector Seat = S ? Pillion : DriverAt; const double Up = Seat.Y + .075 - .48; const float Fast = FMath::SmoothStep(12.f, 32.f, FMath::Abs(Speed)); M.bRide = true; M.Stoop = (S ? Stoop * .4f + .10f : Stoop) + Fast * .22f - Lift * .15f; auto To = [&](const FVector& P) { return FVector(P.X, P.Y - Up, Seat.Z - P.Z); };
	for (int32 I = 0; I < 2; I++)
	{
		const float O = I ? 1.f : -1.f; const FVector H = S ? FVector(O * .17, DriverAt.Y + .24, DriverAt.Z - .10) : Grip(O) + FVector(-O * .005, .035, .085); (I ? M.HandR : M.HandL) = To(H); const FVector Pg = S ? Pegs2 : Pegs; FVector F(Pg.X * O, Pg.Y + .10, Pg.Z + .05);
		if (!S && !I && Foot > .01f && !bFallen) { const FVector Down = Sway->GetRelativeRotation().Quaternion().UnrotateVector(FVector(0., -36., 9.)) * .01; F = FMath::Lerp(F, FVector(Down.Y, Down.Z, DriverAt.Z - .12), FMath::SmoothStep(0.f, 1.f, Foot)); } (I ? M.FootR : M.FootL) = To(F);
	}
}

/** Leaning, the bars, the front coming up, the stand, and the people on it. */
void ADHBike::Pose(float Dt)
{
	const bool bUsed = bDriven || Sitter || Riders.Num(); const bool bParked = !bUsed && !bHitched && !bFallen && FMath::Abs(Speed) < 1.f; Out = Dt > 0.f ? FMath::FInterpConstantTo(Out, bParked ? 1.f : 0.f, Dt, 2.9f) : bParked ? 1.f : 0.f;
	const float Tilt = Lean - (bFallen ? 0.f : bParked ? .13f : bUsed ? .05f * Foot : 0.f), Up = Lift * LiftBy; FQuat Q(FVector::XAxisVector, -Tilt); FVector P(0, 0, -HullZ() + (bFallen ? 0.f : (Comp[0] + Comp[2]) * .5f - .14f) * 40.);
	if (Up > .001f) { const FQuat N(FVector::YAxisVector, -Up); const FVector R(-Axles.Y * 100., 0, 0); P += R - N.RotateVector(R); Q = N * Q; } Sway->SetRelativeLocationAndRotation(P, Q);
	Front->SetRelativeRotation(FQuat(FVector::ZAxisVector, bFallen ? .35 : Bar)); Wheels[0]->SetRelativeLocationAndRotation(Pic(FrontAt), FQuat(FVector::XAxisVector, RakeBy) * FQuat(FVector::XAxisVector, SpinF)); Wheels[1]->SetRelativeLocationAndRotation(FVector(0., Axles.Y, WheelRadius) * 100., FQuat(FVector::XAxisVector, SpinB));
	if (StandMesh) { static const FQuat Folded = FQuat::FindBetweenVectors(FVector(-.125, .07, -.255), FVector(-.05, .28, -.05)); Stand->SetRelativeLocationAndRotation(FVector(-8., 2., 27.), FQuat::Slerp(Folded, FQuat::Identity, FMath::SmoothStep(0.f, 1.f, Out))); }
	if (Dt <= 0.f) return; if (Sitter) Riding(Sitter->Body(), 0); for (ADHPerson* R : Riders) if (IsValid(R)) Riding(R->Body(), 1); if (bPlayer) if (ADHCity* C = ADHCity::Get(this)) if (ADHNick* N = C->Nick()) if (N->Car == this) Riding(N->Moving(), 0);
}

// ------------------------------------------------------------------ riding
/** Painted lines, crossings and iron covers: slippery when wet. */
float ADHBike::Slick() const
{
	const FVector2D P = FVector2D(GetActorLocation()) * .01; if (GetActorLocation().Z < -100. || GetActorLocation().Z > 150.) return 0.f; const double Ox = P.X - (ADHCity::CX + 132. * FMath::RoundToDouble((P.X - ADHCity::CX) / 132.)), Oz = P.Y - (ADHCity::CZ + 80. * FMath::RoundToDouble((P.Y - ADHCity::CZ) / 80.)), X = FMath::Abs(Ox), Z = FMath::Abs(Oz);
	if ((X > 13. && Z > 13.) || (X > 6. && Z > 6.)) return 0.f; if ((X < .2 && Z > 11.) || (Z < .2 && X > 11.)) return 1.f; for (int32 I = 0; I < 2; I++) { const double A = I ? Z : X, B = I ? X : Z; if (A < 5.7 && B > 10.3 && B < 10.9) return 1.f; if (A < 5.7 && B > 6.7 && B < 9.7) { double O = FMath::Fmod((I ? Oz : Ox) + 5.4, 1.02); if (O < 0.) O += 1.02; if (O < .52) return 1.f; } } return 0.f;
}
float ADHBike::Hold() const { const ADHCity* C = ADHCity::Get(this); const float Wet = C && C->bDry ? 0.f : GetActorLocation().Z < -300. ? .3f : .9f; return Tyre * FMath::Lerp(1.02f, .84f, Wet) * FMath::Lerp(1.f, FMath::Lerp(.82f, .55f, Wet), Slick()); }
float ADHBike::Lock() const { return FMath::Min(.60f, FMath::Atan(float(FMath::Abs(Axles.Y - Axles.X)) * 9.8f * Tyre * .84f / FMath::Max(Speed * Speed, 1.f)) + .05f); }

void ADHBike::Tick(float Dt)
{
	Super::Tick(Dt); Dt = FMath::Clamp(Dt, .002f, .04f); if (!bHitched && !bStill) return;
	const FVector P = GetActorLocation(); const float Sp = float(((P - Was) | GetActorForwardVector()) / Dt * .01), Y = GetActorRotation().Yaw; if (FMath::Abs(Sp) < 90.f) Speed = FMath::Lerp(Speed, Sp, .3f); YawRate = FMath::Lerp(YawRate, FMath::DegreesToRadians(float(FMath::FindDeltaAngleDegrees(YawWas, Y))) / Dt, .3f); Was = P; YawWas = Y; // shown for somebody else, or carried
	bFallen = GetActorUpVector().Z < .5; const bool bRuns = (bPuppet || bStill) && !bFallen && (Sitter || Riders.Num()); Lean = FMath::Lerp(Lean, bRuns ? FMath::Clamp(FMath::Atan(Speed * YawRate / 9.8f), -.8f, .8f) : 0.f, .2f); Bar = FMath::Lerp(Bar, bRuns ? FMath::Clamp(YawRate / FMath::Max(2.f, FMath::Abs(Speed)), -.5f, .5f) : 0.f, .2f); Foot = FMath::Abs(Speed) < 1.1f ? 1.f : 0.f; SpinF += Speed / WheelRadius * Dt; SpinB += Speed / WheelRadius * Dt; Gearbox(Dt, bRuns); Pose(Dt);
}

void ADHBike::Gearbox(float Dt, bool bOn)
{
	const float A = FMath::Abs(Speed) / Top; Shifting = FMath::Max(0.f, Shifting - Dt); if (Shifting <= 0.f) { if (Speed < -.5f) GearNow = 1; else if (GearNow < 5 && A > Ratio[GearNow - 1] * FMath::Lerp(.70f, .97f, Throttle)) { GearNow++; Shifting = .28f; } else if (GearNow > 1 && A < Ratio[GearNow - 2] * FMath::Lerp(.50f, .72f, Throttle)) { GearNow--; Shifting = .22f; } }
	const float Goal = bOn ? FMath::Clamp(FMath::Max(.13f + (A < .06f ? .10f * Throttle : 0.f), A / Ratio[GearNow - 1] * .93f), .13f, 1.f) : 0.f; Rpm = FMath::Lerp(Rpm, Goal, 1.f - FMath::Exp(-Dt * (Shifting > 0.f ? 11.f : 7.f))); if (bOn && bPlayer && bHandbrake && Throttle > .2f && FMath::Abs(Speed) < 1.f) Rpm = FMath::Lerp(Rpm, .13f + .72f * Throttle, 1.f - FMath::Exp(-Dt * 16.f)); // the hand brake on and the gas open: it stands there and roars
}

void ADHBike::Drive(float Dt)
{
	if (Dt <= 0.f) { Pose(0.f); return; }
	const FTransform X = Hull->GetComponentTransform(); const FVector Fwd = X.GetUnitAxis(EAxis::X), Side = X.GetUnitAxis(EAxis::Y); FVector V = Hull->GetPhysicsLinearVelocity() * .01; Speed = V | Fwd; const FVector Dv = V - LastV; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHBikeWheel), false, this); const FCollisionObjectQueryParams World(ECC_WorldStatic);
	if (bFallen)
	{
		const double Sp = V.Size(); Throttle = 0.f; Lift = Lean = Bar = 0.f; Slip = FMath::Clamp(float(Sp) / 9.f, 0.f, .8f); if (Sp > .3) Hull->AddForce(-V.GetSafeNormal() * Mass * 420.); FellAt += Dt; if (X.GetUnitAxis(EAxis::Z).Z > .3 && FellAt < 1.5f) { const FVector W = Hull->GetPhysicsAngularVelocityInRadians(); Hull->SetPhysicsAngularVelocityInRadians(FMath::Lerp(W, Fwd * -3.6 * FellWay + FVector(0, 0, W.Z), .35)); } LastV = V; Gearbox(Dt, false); Pose(Dt); return;
	}
	// ---- a wall it only rides along must not stop it, and a real blow throws it down
	if (Dv.Size() > 1.4 && Clock > 1.f && LastV.SizeSquared() > 4.)
	{
		FHitResult H; const FVector C = X.GetLocation(), D = LastV.GetSafeNormal(); const bool bWall = GetWorld()->SweepSingleByObjectType(H, C - D * 25., C + D * 70., X.GetRotation(), World, FCollisionShape::MakeBox(FVector((Size.X - .3) * 50., 19., 20.)), Q) && FMath::Abs(H.ImpactNormal.Z) < .5; const FVector N = H.ImpactNormal.GetSafeNormal2D(); const double Into = bWall ? FMath::Max(0., -(LastV | N)) : 99.;
		if (bWall && Into < 4.6 && Into < LastV.Size() * .75) { const FVector On = LastV + N * (Into + .4); V = FVector(On.X, On.Y, V.Z); Hull->SetPhysicsLinearVelocity(V * 100.); Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); Speed = V | Fwd; }
		else if (Dv.Size() > FallHit * (GetActorLocation().Z < -200. ? 1.5 : 1.) && FMath::Abs(Dv.GetSafeNormal().Z) < .75) { GoDown((Dv | Side) > 0. ? -1.f : 1.f, LastV); LastV = V; Pose(Dt); return; }
	}
	const float Mu = Hold(), Sp = FMath::Abs(Speed); int32 Ground = 0, Hits = 0; FVector Up(0), At[2];
	for (int32 I = 0; I < 2; I++)
	{
		const FVector O = X.TransformPosition(Spot(FVector(0., WheelRadius + .16, I ? Axles.Y : Axles.X))); FHitResult H; float C = 0.f;
		if (GetWorld()->LineTraceSingleByObjectType(H, O + FVector(0, 0, 25.), O - FVector(0, 0, (WheelRadius + .42) * 100.), World, Q) && H.ImpactNormal.Z > .35) { C = .30f - (float(O.Z - H.ImpactPoint.Z) * .01f - WheelRadius); At[Hits++] = H.ImpactPoint; Up += H.ImpactNormal; if (C > 0.f) { Ground++; const double Rise = Hull->GetPhysicsLinearVelocityAtPoint(O).Z * .01, N = FMath::Min(FMath::Max(0., Mass * 9.8 * .5 / .14 * FMath::Min(C, .34f) - Mass * 4.6 * Rise), Mass * 60.); Hull->AddForceAtLocation(FVector(0, 0, N * 100.), O); } }
		Comp[I * 2] = FMath::Lerp(Comp[I * 2], FMath::Clamp(C, .04f, .24f), .4f);
	}
	const bool bHeld = Ground > 0; Up = Up.IsZero() ? FVector::UpVector : Up.GetSafeNormal();
	// ---- power and brakes
	bool bRev = false; double A = 0.; if (bDriven && Throttle > .01f) { A = Throttle * Push * (bPolice ? 1.25 : 1.) / Mass * FMath::Clamp(1.f - Sp / Top, 0.f, 1.f); if (Speed < 0.f) A += 4.; } if (bDriven && Brake > .01f && Speed < .8f && Throttle < .01f) { A -= Brake * 3. * FMath::Clamp(1.f + Speed / 1.6f, 0.f, 1.f); bRev = true; }
	const float Hard = bRev ? (Throttle > .01f ? Throttle : 0.f) : FMath::Max(Brake, bHandbrake ? .55f : 0.f); double Stop = Hard * 10.5; if (!bDriven) Stop = FMath::Max(Stop, 5.); else if (Throttle < .01f && !bRev) Stop += Sp > 1.6f ? .7 : 2.6; const double Want = FMath::Clamp(A, -Mu * 9.8, Mu * 9.8 * (bPlayer ? 1.25 : 1.)), Brk = FMath::Min(Stop, Mu * 9.8 * .95);
	// ---- the bars set a turn, the turn sets the lean, and the lean turns it
	const double Wb = FMath::Abs(Axles.Y - Axles.X); const float Weight = Laden ? 1.f : 0.f; const bool bOut = bHandbrake && FMath::Abs(Steer) > .15f && Sp > 5.f; Slide = FMath::FInterpConstantTo(Slide, bOut ? 1.f : 0.f, Dt, bOut ? 4.5f : 2.6f); const float Ang = Steer * Lock() * (1.f - .45f * Weight) * (1.f - .75f * Lift);
	Bar = FMath::Lerp(Bar, Sp < 5.f ? Ang : Ang * .6f - Lean * .10f * FMath::Clamp(Sp / 20.f, 0.f, 1.f), 1.f - FMath::Exp(-Dt * 12.f)); SteerNow = Bar; const float Most = Mu * 9.8f * .92f / FMath::Max(Sp, 1.f), Turning = FMath::Clamp(Speed * FMath::Tan(Ang) / float(Wb), -Most, Most); float Tip = FMath::Atan(Sp * Turning / 9.8f); if (Laden && Sp > 2.f) Tip += FMath::Sin(Clock * 1.9f) * .05f;
	Lean = FMath::Lerp(Lean, Tip, 1.f - FMath::Exp(-Dt * Quick * (1.f - .35f * Weight))); const float Real = Sp < 3.f ? Turning : FMath::Lerp(Turning, 9.8f * FMath::Tan(Lean) / FMath::Max(Sp, 1.f), FMath::SmoothStep(3.f, 7.f, Sp)); YawRate = Real; const double Vl = V | Side; Slip = FMath::Max(0.f, Slip - Dt * 4.f);
	if (bHeld)
	{
		const FVector Along = (Fwd - Up * (Fwd | Up)).GetSafeNormal(), Across_ = FVector::CrossProduct(Up, Along); FVector F = Along * Want; if (Sp > .05f) F -= Along * FMath::Sign(Speed) * FMath::Min(Brk, double(Sp) / Dt); const double Keep = Mu * 9.8 * FMath::Lerp(1.25f, .62f, Slide); F -= Across_ * FMath::Clamp(Vl / Dt, -Keep, Keep); Hull->AddForce(F * Mass * 100.);
		if (Sp < .6f && FMath::Abs(Want) < .1 && (Hard > 0.f || !bDriven)) Hull->AddForce(Along * Along.Z * 980. * Mass); if (FMath::Abs(Vl) > 1.2 || Slide > .4f) Slip = FMath::Clamp(FMath::Max(float(FMath::Abs(Vl)) - .8f, Slide * 2.f) / 4.f, .2f, 1.f);
	}
	Hull->AddForce(-V * V.Size() * .8 * (Mass / 1600.) * 100.);
	const bool bWheelie = bPlayer && bUpFront && Throttle > .5f && Sp > 1.5f && Sp < 26.f && bHeld && !Laden; Lift = FMath::FInterpConstantTo(Lift, bWheelie ? 1.f : 0.f, Dt, bWheelie ? 1.9f : 2.8f);
	// ---- grip runs out
	float Risk = 0.f; if (bHeld && bPlayer && Sp > 5.f) { const ADHCity* C = ADHCity::Get(this); const float Wet = C && C->bDry ? 0.f : 1.f; if (Slick() > 0.f && Wet > 0.f) Risk = FMath::Max(0.f, Hard - .55f) * (FMath::Abs(Lean) > .15f ? 9.f : 2.5f) + FMath::Max(0.f, FMath::Abs(Lean) - .42f) * 9.f + Slide * 7.f; Risk += FMath::Max(0.f, Hard - .8f) * FMath::Max(0.f, FMath::Abs(Lean) - .4f) * 14.f * (.4f + Wet); if (Slide > 0.f) Risk += FMath::Max(0.f, float(FMath::Abs(Vl)) / FMath::Max(Sp, 1.f) - .8f) * 9.f; }
	Lose = FMath::Clamp(Lose + (Risk > 0.f ? Risk : -3.f) * Dt, 0.f, 2.f); if (Lose > 1.f) { GoDown(FMath::Abs(Lean) > .05f ? FMath::Sign(Lean) : 1.f, V); LastV = V; Pose(Dt); return; }
	// ---- it stands up by itself, and follows the ground
	FVector Upright = FVector::UpVector; if (Hits == 2) { const FVector Line = (At[0] - At[1]).GetSafeNormal(); Upright = (Line ^ (FVector::UpVector ^ Line)).GetSafeNormal(); if (Upright.Z < 0.) Upright = -Upright; if (Upright.Z < .62) Upright = FVector::UpVector; } else if (!bHeld) Upright = FMath::Lerp(X.GetUnitAxis(EAxis::Z), FVector::UpVector, .05).GetSafeNormal();
	double Step = bHeld ? Real : Real * .6; if (Slide > 0.f && bHeld) Step += Steer * Slide * 1.5 * FMath::Clamp(1.f - float(FMath::Abs(Vl)) / FMath::Max(Sp, 1.f) * 1.3f, 0.f, 1.f); Hull->SetPhysicsAngularVelocityInRadians((X.GetUnitAxis(EAxis::Z) ^ Upright) * 9. + FVector(0, 0, Step));
	Foot = FMath::FInterpConstantTo(Foot, Sp < 1.1f && bHeld ? 1.f : 0.f, Dt, 4.f); if (!bDriven) { Alone = Sp > 1.5f ? Alone + Dt : 0.f; if (Alone > .9f) GoDown(FMath::RandBool() ? 1.f : -1.f, V); } else Alone = 0.f;
	SpinF = FMath::Fmod(SpinF + Speed / WheelRadius * Dt * (1.f - Lift), UE_TWO_PI); SpinB = FMath::Fmod(SpinB + (bHandbrake && Sp > 2.f ? 0.f : Speed / WheelRadius) * Dt, UE_TWO_PI); LastV = V; Gearbox(Dt, bDriven); Pose(Dt);
}

void ADHBike::GoDown(float Way, const FVector& Before)
{
	if (bFallen) return; bFallen = true; FellAt = 0.f; FellWay = Way; Lose = Slide = Lift = 0.f; ADHCity* City = ADHCity::Get(this); Hull->SetCenterOfMass(FVector(0., Way * 22., 75. - HullZ())); if (UPhysicalMaterial* M = Hull->GetBodyInstance() ? Hull->GetBodyInstance()->GetSimplePhysicalMaterial() : nullptr) { M->Friction = .5f; Hull->SetPhysMaterialOverride(M); }
	Hp = FMath::Max(5.f, Hp - 3.f); const FVector Off = Before * 60. + FVector(0, 0, 170.); if (Laden && IsValid(Laden)) { ADHPerson* L = Laden; Laden = nullptr; L->LayDown(GetActorLocation() + FVector(0, 0, 40.)); } if (ADHPerson* S = Sitter) { S->StepOut(-1.); S->KnockDown(Off, false); S->bShaken = true; } for (ADHPerson* R : TArray<TObjectPtr<ADHPerson>>(Riders)) if (IsValid(R)) { R->StepOut(1.); R->KnockDown(Off, false); R->bShaken = true; }
	if (bPlayer && City) if (ADHNick* N = City->Nick()) if (N->Car == this) N->Thrown(Off, FMath::Clamp(float(Before.Size() - 5.) * 1.7f, 0.f, 45.f)); Lean = 0.f; bDriven = false; Throttle = Brake = Steer = 0.f; Hull->SetPhysicsAngularVelocityInRadians(GetActorForwardVector() * -3.4 * Way); if (City) { City->Sound(*FString::Printf(TEXT("crash_%d"), FMath::RandBool() ? 0 : 3), GetActorLocation(), .5f, 1.35f); City->Sound(TEXT("skid"), GetActorLocation(), .25f, 1.2f); } UE_LOG(LogTemp, Display, TEXT("BIKE %s down at %.1f m/s, lean %.2f, at %s"), *Kind, Before.Size(), Lean, *GetActorLocation().ToCompactString());
}
void ADHBike::PickUp()
{
	FVector F = GetActorForwardVector().GetSafeNormal2D(); if (F.IsNearlyZero()) F = FVector(1, 0, 0); bFallen = false; if (UPhysicalMaterial* M = Hull->GetBodyInstance() ? Hull->GetBodyInstance()->GetSimplePhysicalMaterial() : nullptr) { M->Friction = .12f; Hull->SetPhysMaterialOverride(M); } FVector G = GetActorLocation(); FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHBikeUp), false, this); if (GetWorld()->LineTraceSingleByObjectType(H, G + FVector(0, 0, 40.), G - FVector(0, 0, 200.), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) G = H.ImpactPoint;
	Freeze(false); SetGround(G + FVector(0, 0, 4.), F.ToOrientationQuat()); Hull->SetPhysicsLinearVelocity(FVector(0)); Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); LastV = FVector(0); Lean = 0.f; Foot = 1.f; Alone = 0.f; if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("clank"), G, .5f, .7f);
}

// ------------------------------------------------------------------ what one hears
struct FDHEngine { double At[3], Idle, Top; };
static const FDHEngine& EngineOf(const FString& S) { static const TMap<FString, FDHEngine> E = { { TEXT("moped"), { { 1500., 3600., 6500. }, 1500., 8200. } }, { TEXT("single"), { { 1250., 2800., 5600. }, 1250., 7600. } }, { TEXT("twin"), { { 850., 1700., 3200. }, 850., 5000. } }, { TEXT("hog"), { { 780., 1700., 3400. }, 780., 4700. } }, { TEXT("scream"), { { 1400., 5000., 10500. }, 1400., 13200. } } }; const FDHEngine* X = E.Find(S); return X ? *X : E[TEXT("single")]; }
void ADHBike::Pop(float L) { if (ADHCity* C = ADHCity::Get(this)) if (bPlayer || (C->Nick() && FVector::Dist(C->Nick()->Where(), GetActorLocation()) < 7000.)) C->Sound(*FString::Printf(TEXT("%s_pop_%d"), *Sort, FMath::RandRange(0, 2)), OnGround(FVector(.2, .35, .8)), L, FMath::FRandRange(.94f, 1.06f)); }
void ADHBike::Sounds(float Dt)
{
	ADHCity* City = ADHCity::Get(this); if (!City) return; const bool bRun = (bDriven && !bHitched || bPuppet && (Sitter || Riders.Num())) && !bFallen; static const TCHAR* Nm[] = { TEXT("idle"), TEXT("low"), TEXT("high") }; if (bRun && !Runs.Num()) for (const TCHAR* N : Nm) Runs.Add(City->Loop(*FString::Printf(TEXT("engine_%s_%s"), *Sort, N), Hull, Loud() ? 9500.f : 3200.f));
	Load = FMath::Lerp(Load, Throttle * (Shifting > 0.f ? .35f : 1.f), 1.f - FMath::Exp(-Dt * 9.f)); const FDHEngine& E = EngineOf(Sort); const double Rev = FMath::Lerp(E.Idle, E.Top, FMath::Clamp((Rpm - .13f) / .87f, 0.f, 1.f)), X = FMath::Loge(Rev), A = FMath::Loge(E.At[0]), B = FMath::Loge(E.At[1]), C = FMath::Loge(E.At[2]); const double W2 = FMath::SmoothStep((A + B) * .5 - .16, (A + B) * .5 + .16, X), W3 = FMath::SmoothStep((B + C) * .5 - .16, (B + C) * .5 + .16, X), W[] = { 1. - W2, W2 * (1. - W3), W3 };
	const float All = !bRun ? 0.f : (Loud() ? 1.15f : .42f) * (bPlayer ? 1.f : .7f) * FMath::Lerp(.62f, 1.f, Rpm) * FMath::Lerp(1.f, .5f + .5f * Load, float(W2)); for (int32 I = 0; I < Runs.Num(); I++) if (Runs[I]) { Runs[I]->SetPitchMultiplier(float(FMath::Clamp(Rev / E.At[I], .5, 2.4))); Runs[I]->SetVolumeMultiplier(FMath::Max(.001f, All * float(FMath::Sqrt(FMath::Max(0., W[I]))))); }
	if (Loud() && bRun) { if (GasWas > .5f && Throttle < .15f && Rpm > .38f) { PopsLeft = Sort == TEXT("hog") ? FMath::RandRange(1, 3) : FMath::RandRange(2, 4); PopIn = .1f; } else if (Throttle > .5f) { if (GearNow > GearWas && Rpm > .55f && Sort == TEXT("scream")) Pop(.55f); PopsLeft = 0; } if (PopsLeft > 0 && (PopIn -= Dt) <= 0.f) { PopsLeft--; PopIn = FMath::FRandRange(.18f, .5f); Pop(FMath::FRandRange(.45f, .9f)); } } else PopsLeft = 0;
	GasWas = Throttle > GasWas ? FMath::Lerp(GasWas, Throttle, .35f) : Throttle; GearWas = GearNow; if (bSiren && !Siren) Siren = City->Loop(TEXT("siren_wail"), Hull, 9000.f); if (Siren) Siren->SetVolumeMultiplier(bSiren && !bFallen ? .55f : .001f); if (Slip > .3f && bPlayer && !Skid) Skid = City->Loop(TEXT("skid"), Hull, 2600.f); if (Skid) Skid->SetVolumeMultiplier(FMath::FInterpTo(Skid->VolumeMultiplier, FMath::Max(.001f, FMath::Clamp(Slip, 0.f, 1.f) * .4f), Dt, 9.f));
}
