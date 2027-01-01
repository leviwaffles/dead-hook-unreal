#include "DHBike.h"
#include "Engine/OverlapResult.h"
#include "DHHaul.h"
#include "TimerManager.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHStory.h"
#include "EngineUtils.h"
#include "DHTown.h"
#include "DHBend.h"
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
	const float Tilt = (bFallen ? Lean : FMath::Clamp(Lean, -.84f, .84f)) /* hard round a bend it would lie on its side, and he in the floor */ - (bFallen ? 0.f : bParked ? .13f : bUsed ? .05f * Foot : 0.f), Up = Lift * LiftBy; FQuat Q(FVector::XAxisVector, -Tilt); FVector P(0, 0, -HullZ() + (bFallen ? 0.f : (Comp[0] + Comp[2]) * .5f - .14f) * 40.);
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
/** The passage between the garage and the trains, m. */ static bool InPassage(const FVector& P) { return P.Z > -10.6 && P.Z < 1.5 && (P.X > -19.2 && P.X < 55.3 && P.Y > -13.5 && P.Y < -4.3 && (P.Y < -9.1 || P.X > 46. || P.X < -12.) || P.X > -19.2 && P.X < -14.8 && P.Y > -7. && P.Y < 50. || P.X > -49.1 && P.X < -14.8 && P.Y > 42.7 && P.Y < 49.9); }
float ADHBike::Hold() const { const ADHCity* C = ADHCity::Get(this); const float Wet = C && C->bDry ? 0.f : GetActorLocation().Z < -300. ? .3f : .9f; return Tyre * FMath::Lerp(1.02f, .84f, Wet) * FMath::Lerp(1.f, FMath::Lerp(.82f, .55f, Wet), Slick()); }
float ADHBike::Lock() const { return FMath::Min(.60f, FMath::Atan(float(FMath::Abs(Axles.Y - Axles.X)) * 9.8f * Tyre * .84f / FMath::Max(Speed * Speed, 1.f)) + .05f); }

void ADHBike::Tick(float Dt)
{
	Super::Tick(Dt); Dt = FMath::Clamp(Dt, .002f, .04f); if (Aboard || bIn) { Riding_(Dt); return; } if (!bHitched && !bStill) return;
	const FVector P = GetActorLocation(); const float Sp = bHitched && !bPuppet ? 0.f : float(((P - Was) | GetActorForwardVector()) / Dt * .01), Y = GetActorRotation().Yaw; if (FMath::Abs(Sp) < 90.f) Speed = FMath::Lerp(Speed, Sp, .3f); YawRate = FMath::Lerp(YawRate, FMath::DegreesToRadians(float(FMath::FindDeltaAngleDegrees(YawWas, Y))) / Dt, .3f); Was = P; YawWas = Y; // shown for somebody else, or carried
	bFallen = GetActorUpVector().Z < .5; const bool bRuns = (bPuppet || bStill) && !bFallen && (Sitter || Riders.Num()); Lean = FMath::Lerp(Lean, bRuns ? FMath::Clamp(FMath::Atan(Speed * YawRate / 9.8f), -.8f, .8f) : 0.f, .2f); Bar = FMath::Lerp(Bar, bRuns ? FMath::Clamp(YawRate / FMath::Max(2.f, FMath::Abs(Speed)), -.5f, .5f) : 0.f, .2f); Foot = FMath::Abs(Speed) < 1.1f ? 1.f : 0.f; SpinF += Speed / WheelRadius * Dt; SpinB += Speed / WheelRadius * Dt; Gearbox(Dt, bRuns); Pose(Dt);
}

// ------------------------------------------------------------------ in the back of a truck, as it was: rolled in from behind, and out again
bool ADHBike::Room(ADHCar* V, FTransform& At) const
{
	if (!V || V == this || V->IsBike() || V->Kind == TEXT("basebus")) return false; const TSharedPtr<FJsonObject> C = Data(V->Kind); if (!C) return false; const TArray<TSharedPtr<FJsonValue>>* A = nullptr; const bool bBed = C->TryGetArrayField(TEXT("bed"), A); double Hw, Floor, Z0, Z1;
	if (bBed) { Z0 = (*A)[0]->AsNumber(); Z1 = (*A)[1]->AsNumber(); Hw = (*A)[2]->AsNumber(); Floor = (*A)[3]->AsNumber(); }
	else
	{
		bool bLid = false; C->TryGetBoolField(TEXT("lid"), bLid); if (bLid || !C->TryGetArrayField(TEXT("hold"), A)) return false; Hw = (*A)[0]->AsNumber(); Floor = (*A)[1]->AsNumber(); Z0 = (*A)[2]->AsNumber(); Z1 = (*A)[3]->AsNumber();
		const TArray<TSharedPtr<FJsonValue>>* G = nullptr; const double High = C->TryGetArrayField(TEXT("cargo"), G) ? (*G)[4]->AsNumber() - Floor - .12 : (V->Size.Z - Floor) * .8; if (High < 1.05) return false;
	}
	if (Hw < .42) return false; TArray<FVector> There; for (TActorIterator<ADHBike> It(GetWorld()); It; ++It) if (It->Aboard == V && *It != this) There.Add(It->Stood.GetLocation()); const double Len = Z1 - Z0, L = Size.X; auto Put = [&](double X, double Z, double Turned) { const FQuat Q(FVector::ZAxisVector, Turned); return FTransform(Q, V->Spot(FVector(X, Floor + .02, Z)) + FVector(0., 0., HullZ())); };
	if (Len >= L - .55) { const int32 N = Hw > .72 ? 2 : 1, Rows = FMath::Max(1, int32((Len + .3) / 2.25)); for (int32 R = 0; R < Rows; R++) for (int32 I = 0; I < N; I++) { At = Put((I - (N - 1) * .5) * .82, FMath::Min(Z0 + L * .5 + .05 + R * 2.25, Z1 + .35 - L * .5), 0.); if (!There.ContainsByPredicate([&](const FVector& P) { return FVector::Dist(P, At.GetLocation()) < 60.; })) return true; } return false; }
	/* a short bed, the wrecker's for one: it stands across it from corner to corner */ if (!bBed || There.Num() || Len < 1.4) return false; At = Put(0., (Z0 + Z1) * .5 + .06, -FMath::Atan2(FMath::Min(Hw - .22, .5) * 2., Len)); return true;
}

ADHCar* ADHBike::TruckAhead() const
{
	if (bFallen || Aboard || bHitched || bPuppet) return nullptr; ADHCar* Best = nullptr; double Near = 1e9; for (TActorIterator<ADHCar> It(GetWorld()); It; ++It)
	{
		ADHCar* V = *It; if (V == this || V->IsBike() || V->Sitter || V->bPlayer || V->bStill || V->bPuppet || V->bHitched || V->GetVelocity().Size() > 50.) continue; const FVector P = V->GetActorTransform().InverseTransformPositionNoScale(GetActorLocation()) * .01; const double X = FMath::Abs(P.Y), Z = -P.X, H = V->Size.X * .5; if (FMath::Abs(P.Z) > 1.6) continue;
		const TSharedPtr<FJsonObject> C = Data(V->Kind); const bool bBed = C && C->HasField(TEXT("bed")); if (!(X < 1.5 && Z > H - .3 && Z < H + 3.2) && !(bBed && X < V->Size.Y + 1.7 && Z > .2 && Z < H + 1.)) continue; FTransform At; if (P.Size2D() < Near && Room(V, At)) { Near = P.Size2D(); Best = V; }
	}
	return Best;
}

void ADHBike::ShutBack(ADHCar* V, float After) { TWeakObjectPtr<ADHCar> W = V; FTimerHandle H; GetWorld()->GetTimerManager().SetTimer(H, [W] { if (W.IsValid()) FDHHaul::Back(W.Get(), false); }, After, false); }
void ADHBike::RollIn(ADHCar* V, bool bThere)
{
	FTransform At; if (!Room(V, At)) return; ADHCity* C = ADHCity::Get(this); if (C) if (ADHNick* N = C->Nick()) if (N->Car == this) N->GetOut(true); if (Laden && IsValid(Laden)) { ADHPerson* L = Laden; Laden = nullptr; L->LayDown(GetActorLocation() + FVector(0, 0, 40.)); }
	Stood = At; Aboard = V; bIn = true; Rolled = 0.f; bKeep = true; bLightsOn = false; const bool bDid = !bThere && FDHHaul::Back(V, true); if (bDid) { Rolled = -.5f; ShutBack(V, 2.3f); } SetHitched(true); RolledFrom = GetActorTransform().GetRelativeTransform(V->GetActorTransform()); RolledFrom.SetScale3D(FVector(1.)); AttachToComponent(V->Hull, FAttachmentTransformRules::KeepWorldTransform); if (C) C->Sound(TEXT("clank"), GetActorLocation(), .5f, .6f);
}

void ADHBike::RollOut()
{
	ADHCar* V = Aboard; Aboard = nullptr; bIn = false; Rolled = 0.f; DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); FVector G = GetActorLocation(); FQuat Q = FRotator(0., GetActorRotation().Yaw, 0.).Quaternion();
	if (IsValid(V)) { if (FDHHaul::Back(V, true)) ShutBack(V, 1.8f); Q = FRotator(0., V->GetActorRotation().Yaw, 0.).Quaternion(); const double Back = V->Size.X * .5 + Size.X * .5 + .25; const FVector Tries[] = { FVector(0., .4, Back + (V->Kind == TEXT("tow") ? .7 : 0.)), FVector(V->Size.Y + .8, .4, 1.), FVector(-V->Size.Y - .8, .4, 1.) }; G = V->OnGround(Tries[0]); for (const FVector& T : Tries) { const FVector P = V->OnGround(T); FCollisionQueryParams Qp(SCENE_QUERY_STAT(DHBikeOut), false, this); Qp.AddIgnoredActor(V); if (!GetWorld()->OverlapBlockingTestByChannel(P + FVector(0, 0, 50.), Q, ECC_Vehicle, FCollisionShape::MakeBox(FVector(Size.X * 45., 25., 25.)), Qp)) { G = P; break; } } }
	FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, G + FVector(0, 0, 80.), G - FVector(0, 0, 400.), FCollisionObjectQueryParams(ECC_WorldStatic))) G = H.ImpactPoint; SetGround(G + FVector(0, 0, 4.), Q); SetHitched(false); Hull->SetPhysicsLinearVelocity(FVector(0)); Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); LastV = FVector(0); Lean = Alone = 0.f; if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("clank"), G, .5f, .7f);
}

/** Up a plank, then along the floor, and there it stays: it hangs on the truck, so it goes exactly where that goes. */
void ADHBike::Riding_(float Dt)
{
	if (!IsValid(Aboard)) { RollOut(); return; } Speed = YawRate = 0.f; Foot = Bar = Lean = 0.f; if (Rolled < 1.f)
	{
		Rolled = FMath::Min(1.f, Rolled + Dt / 1.1f); FTransform T; T.Blend(RolledFrom, Stood, FMath::SmoothStep(0.f, 1.f, Rolled)); FVector P = T.GetLocation(); P.Z = FMath::Lerp(RolledFrom.GetLocation().Z, Stood.GetLocation().Z, double(FMath::SmoothStep(.1f, .6f, Rolled))) + FMath::Sin(FMath::Max(0.f, Rolled) * PI) * 6.; if (Rolled >= 1.f) { T = Stood; P = Stood.GetLocation(); if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("clank"), GetActorLocation(), .4f, .8f); }
		SetActorRelativeLocation(P); SetActorRelativeRotation(T.GetRotation()); SpinF += Dt * 5.f; SpinB += Dt * 5.f;
	}
	Pose(Dt);
}

void ADHBike::Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	const FVector Me = N->Where(); if (ADHBike* B = Cast<ADHBike>(N->Car.Get())) { if (FMath::Abs(B->Speed) < 1.5f) if (ADHCar* V = B->TruckAhead()) F.Add({ V->Kind == TEXT("tow") ? TEXT("Put it on the truck") : TEXT("Roll it in the back"), 0.f, -4., [B, V] { B->RollIn(V); } }); return; } if (N->Car) return;
	for (TActorIterator<ADHBike> It(N->GetWorld()); It; ++It)
	{
		ADHBike* B = *It; if (FVector::Dist(FDHOffer::To(B->GetActorLocation()), Me) > 1200.) continue;
		if (B->Aboard) { const ADHCar* V = B->Aboard; if (B->Rolled < 1.f || V->GetVelocity().Size() > 50.) continue; const FVector P = V->GetActorTransform().InverseTransformPositionNoScale(Me) * .01; const double X = FMath::Abs(P.Y), Z = -P.X, H = V->Size.X * .5; const TSharedPtr<FJsonObject> C = Data(V->Kind); if (FMath::Abs(P.Z) < 1.8 && ((X < 1.3 && Z > H - .2 && Z < H + 2.2) || (C && C->HasField(TEXT("bed")) && FVector::Dist2D(B->GetActorLocation(), Me) < 230.))) { F.Add({ TEXT("Roll the motorcycle out"), 0.f, -3., [B] { B->RollOut(); } }); return; } }
		else if ((B->bStolen || B->bMine) && !B->Sitter && FVector::Dist(B->GetActorLocation(), Me) < 230.) if (ADHCar* V = B->TruckAhead()) { F.Add({ V->Kind == TEXT("tow") ? TEXT("Put the motorcycle on the truck") : TEXT("Roll the motorcycle in the back"), .3f, -3., [B, V] { B->RollIn(V); } }); return; }
	}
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
		const double Sp = V.Size(); Throttle = 0.f; Lift = Lean = Bar = 0.f; Slip = FMath::Clamp(float(Sp) / 9.f, 0.f, .8f); if (Sp > .3) Hull->AddForce(-V.GetSafeNormal() * Mass * 420.); FellAt += Dt; { UDHBend::FHit Bh; UDHBend* Bk = UDHBend::Get(this); if (Bk && Bk->Under(X.GetLocation(), Bh) && Bh.Gap < .25f) { const double In = V | Bh.N; if (In < 2.5) Hull->AddForce(Bh.N * (2.5 - In) / Dt * Mass * 100. * .5); } } if (X.GetUnitAxis(EAxis::Z).Z > .3 && FellAt < 1.5f) { const FVector W = Hull->GetPhysicsAngularVelocityInRadians(); Hull->SetPhysicsAngularVelocityInRadians(FMath::Lerp(W, Fwd * -3.6 * FellWay + FVector(0, 0, W.Z), .35)); } LastV = V; Gearbox(Dt, false); Pose(Dt); return;
	}
	// ---- the round bank in the bends of the subway
	UDHBend::FHit Bh; UDHBend* Bk = UDHBend::Get(this); const bool bBank = Bk && bDriven && Bk->Under(X.GetLocation(), Bh) && Bh.Steep > .03f && (Bh.Gap - HullZ() * .01) < (bBanked ? .85 : .30); const float Wide = bBank ? 0.f : UDHBend::Open(X.GetLocation());
	// ---- a wall it only rides along must not stop it, and a real blow throws it down
	if (Dv.Size() > 1.4 + (bBank || bBanked || Wide > 0.f ? 2.5 * V.SizeSquared() / 40. * Dt : 0.) && Clock > 1.f && LastV.SizeSquared() > 4.)
	{
		FHitResult H; const FVector C = X.GetLocation(), D = LastV.GetSafeNormal(); const bool bWall = !bBank && !bBanked && GetWorld()->SweepSingleByObjectType(H, C - D * 25., C + D * 70., X.GetRotation(), World, FCollisionShape::MakeBox(FVector((Size.X - .3) * 50., 19., 20.)), Q) && FMath::Abs(H.ImpactNormal.Z) < .5; const FVector N = H.ImpactNormal.GetSafeNormal2D(); const double Into = bWall ? FMath::Max(0., -(LastV | N)) : 99.; bool bReal = bWall; FString Of = bWall ? GetNameSafe(H.GetActor()) : FString();
		if (!bReal) { FCollisionObjectQueryParams Bd; for (ECollisionChannel Ch : { ECC_PhysicsBody, ECC_Pawn, ECC_WorldDynamic, ECC_Vehicle }) Bd.AddObjectTypesToQuery(Ch); TArray<FOverlapResult> Ov; GetWorld()->OverlapMultiByObjectType(Ov, C + D * 40., X.GetRotation(), Bd, FCollisionShape::MakeBox(FVector(Size.X * 50. + 40., 55., 60.)), Q); for (const FOverlapResult& O : Ov) if (O.GetActor() && !O.GetActor()->IsHidden() && !Cast<ADHNick>(O.GetActor()) && O.GetComponent() && O.GetComponent()->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Block) { bReal = true; Of = GetNameSafe(O.GetActor()); break; } }
		if (bWall && Into < 4.6 && Into < LastV.Size() * .75) { const FVector On = LastV + N * (Into + .4); V = FVector(On.X, On.Y, V.Z); Hull->SetPhysicsLinearVelocity(V * 100.); Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); Speed = V | Fwd; }
		else if (!bReal) { /* an edge in the road, a seam between two floors: it rides on */ UE_LOG(LogTemp, Display, TEXT("BIKE rides over a seam, %.1f m/s off, at %s"), Dv.Size(), *C.ToCompactString()); V = bBank || bBanked ? LastV : FVector(LastV.X, LastV.Y, FMath::Clamp(V.Z, -6., 1.5)); Hull->SetPhysicsLinearVelocity(V * 100.); Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); Speed = V | Fwd; }
		else if (Dv.Size() > FallHit * (GetActorLocation().Z < -200. ? 1.5 : 1.) && FMath::Abs(Dv.GetSafeNormal().Z) < .75) { GoDown((Dv | Side) > 0. ? -1.f : 1.f, LastV); UE_LOG(LogTemp, Display, TEXT("BIKE hit %s, normal %s, %.1f m/s"), *Of, *N.ToCompactString(), Dv.Size()); LastV = V; Pose(Dt); return; }
	}
	const float Mu = Hold(), Sp = FMath::Abs(Speed); int32 Ground = 0, Hits = 0; FVector Up(0), At[2];
	for (int32 I = 0; I < 2; I++)
	{
		const FVector O = X.TransformPosition(Spot(FVector(0., WheelRadius + .16, I ? Axles.Y : Axles.X))); FHitResult H; float C = 0.f;
		if (bBank) { Comp[I * 2] = FMath::Lerp(Comp[I * 2], .14f, .2f); continue; }
		if (GetWorld()->LineTraceSingleByObjectType(H, O + FVector(0, 0, 25.), O - FVector(0, 0, (WheelRadius + .42) * 100.), World, Q) && H.ImpactNormal.Z > .35) { C = .30f - (float(O.Z - H.ImpactPoint.Z) * .01f - WheelRadius); At[Hits++] = H.ImpactPoint; Up += H.ImpactNormal; if (C > 0.f) { Ground++; const double Rise = Hull->GetPhysicsLinearVelocityAtPoint(O).Z * .01, N = FMath::Min(FMath::Max(0., Mass * 9.8 * .5 / .14 * FMath::Min(C, .34f) - Mass * 4.6 * Rise), Mass * 60.); Hull->AddForceAtLocation(FVector(0, 0, N * 100.), O); } }
		Comp[I * 2] = FMath::Lerp(Comp[I * 2], FMath::Clamp(C, .04f, .24f), .4f);
	}
	if (bBank) { Ground = 2; Up = Bh.N; } const bool bHeld = Ground > 0; Up = Up.IsZero() ? FVector::UpVector : Up.GetSafeNormal();
	// ---- power and brakes
	bool bRev = false; double A = 0.; if (bDriven && Throttle > .01f) { A = Throttle * Push * (bPolice ? 1.25 : 1.) / Mass * FMath::Clamp(1.f - Sp / Top, 0.f, 1.f); if (Speed < 0.f) A += 4.; } if (bDriven && Brake > .01f && Speed < .8f && Throttle < .01f) { A -= Brake * 3. * FMath::Clamp(1.f + Speed / 1.6f, 0.f, 1.f); bRev = true; }
	const float Hard = bRev ? (Throttle > .01f ? Throttle : 0.f) : FMath::Max(Brake, bHandbrake ? .55f : 0.f); double Stop = Hard * 10.5; if (!bDriven) Stop = FMath::Max(Stop, 5.); else if (Throttle < .01f && !bRev) Stop += Sp > 1.6f ? .7 : 2.6; const double Want = FMath::Clamp(A, -Mu * 9.8, Mu * 9.8 * (bPlayer ? 1.25 : 1.)), Brk = FMath::Min(Stop, Mu * 9.8 * .95);
	// ---- the bars set a turn, the turn sets the lean, and the lean turns it
	const double Wb = FMath::Abs(Axles.Y - Axles.X); const float Weight = Laden ? 1.f : 0.f; const bool bOut = bHandbrake && FMath::Abs(Steer) > .15f && Sp > 5.f; Slide = FMath::FInterpConstantTo(Slide, bOut ? 1.f : 0.f, Dt, bOut ? 4.5f : 2.6f); const float Ang = Steer * Lock() * (1.f - .45f * Weight) * (1.f - .75f * Lift);
	Bar = FMath::Lerp(Bar, Sp < 5.f ? Ang : Ang * .6f - Lean * .10f * FMath::Clamp(Sp / 20.f, 0.f, 1.f), 1.f - FMath::Exp(-Dt * 12.f)); SteerNow = Bar; /* what presses it on the ground: in the bank the turn itself does */ const double Press = bBank ? 9.8 * FMath::Cos(Bh.Steep) + double(Sp) * Sp * FMath::Sin(Bh.Steep) / Bh.Round : Wide > 0.f ? FMath::Max(9.8, 1.5 * Sp * Sp / Wide) : 9.8; const float Most = Mu * float(Press) * .92f / FMath::Max(Sp, 1.f), Turning = FMath::Clamp(Speed * FMath::Tan(Ang) / float(Wb), -Most, Most); float Tip = FMath::Atan(Sp * Turning / 9.8f); if (Laden && Sp > 2.f) Tip += FMath::Sin(Clock * 1.9f) * .05f;
	Lean = FMath::Lerp(Lean, Tip, 1.f - FMath::Exp(-Dt * Quick * (Wide > 0.f ? 2.2f : 1.f) * (1.f - .35f * Weight))); const float Real = Sp < 3.f ? Turning : FMath::Lerp(Turning, 9.8f * FMath::Tan(Lean) / FMath::Max(Sp, 1.f), FMath::SmoothStep(3.f, 7.f, Sp)); YawRate = Real; const double Vl = V | Side; Slip = FMath::Max(0.f, Slip - Dt * 4.f);
	if (bHeld)
	{
		const FVector Along = (Fwd - Up * (Fwd | Up)).GetSafeNormal(), Across_ = FVector::CrossProduct(Up, Along); FVector F = Along * Want; if (Sp > .05f) F -= Along * FMath::Sign(Speed) * FMath::Min(Brk, double(Sp) / Dt); const double Keep = Mu * Press * FMath::Lerp(1.25f, .62f, Slide); F -= Across_ * FMath::Clamp(Vl / Dt, -Keep, Keep); Hull->AddForce(F * Mass * 100.);
		if (Sp < .6f && FMath::Abs(Want) < .1 && (Hard > 0.f || !bDriven)) Hull->AddForce(Along * Along.Z * 980. * Mass); if (FMath::Abs(Vl) > 1.2 || Slide > .4f) Slip = FMath::Clamp(FMath::Max(float(FMath::Abs(Vl)) - .8f, Slide * 2.f) / 4.f, .2f, 1.f);
	}
	if (bBank) { /* it stays on the round of the wall, and what it had of speed it keeps */ const double Was_ = V.Size(); FVector On = V - Bh.N * (V | Bh.N); const FVector E = (Bh.Out * FMath::Cos(Bh.Steep) + FVector(0, 0, FMath::Sin(Bh.Steep))); const double Rise = On | E; if (Bh.Past > -.06f && Rise > 0.) On -= E * Rise; if (On.Size() > .5) On *= FMath::Min(Was_ / On.Size(), 1.3); if (Bh.Past > 0.f) On -= E * FMath::Min(double(Bh.Past) * 1.3 / Dt * .4, 9.); UDHBend::FHit Nx; const double Er = HullZ() * .01 - (Bk->Under(X.GetLocation() + On * Dt * 100., Nx) ? Nx.Gap : Bh.Gap); V = On + Bh.N * FMath::Clamp(Er / Dt * .45, -10., 10.); Hull->SetPhysicsLinearVelocity(V * 100.); }
	Hull->AddForce(-V * V.Size() * .8 * (Mass / 1600.) * 100.);
	const bool bWheelie = bPlayer && bUpFront && Throttle > .5f && Sp > 1.5f && Sp < 26.f && bHeld && !Laden; Lift = FMath::FInterpConstantTo(Lift, bWheelie ? 1.f : 0.f, Dt, bWheelie ? 1.9f : 2.8f);
	// ---- grip runs out
	float Risk = 0.f; if (bHeld && !bBank && Wide <= 0.f && bPlayer && Sp > 5.f) { const ADHCity* C = ADHCity::Get(this); const float Wet = C && C->bDry ? 0.f : 1.f; if (Slick() > 0.f && Wet > 0.f) Risk = FMath::Max(0.f, Hard - .55f) * (FMath::Abs(Lean) > .15f ? 9.f : 2.5f) + FMath::Max(0.f, FMath::Abs(Lean) - .42f) * 9.f + Slide * 7.f; Risk += FMath::Max(0.f, Hard - .8f) * FMath::Max(0.f, FMath::Abs(Lean) - .4f) * 14.f * (.4f + Wet); if (Slide > 0.f) Risk += FMath::Max(0.f, float(FMath::Abs(Vl)) / FMath::Max(Sp, 1.f) - .8f) * 9.f; }
	Lose = FMath::Clamp(Lose + (Risk > 0.f ? Risk : -3.f) * Dt, 0.f, 2.f); if (Lose > 1.f) { GoDown(FMath::Abs(Lean) > .05f ? FMath::Sign(Lean) : 1.f, V); LastV = V; Pose(Dt); return; }
	// ---- it stands up by itself, and follows the ground
	FVector Upright = FVector::UpVector; if (Hits == 2) { const FVector Line = (At[0] - At[1]).GetSafeNormal(); Upright = (Line ^ (FVector::UpVector ^ Line)).GetSafeNormal(); if (Upright.Z < 0.) Upright = -Upright; if (Upright.Z < .62) Upright = FVector::UpVector; } else if (!bHeld) Upright = FMath::Lerp(X.GetUnitAxis(EAxis::Z), FVector::UpVector, .05).GetSafeNormal();
	if (bBank) { Upright = Bh.N; if (Bh.Past > -.12f && Sp > 2.f) { /* at the top it goes along the wall */ const FVector Go = Bh.T * ((Fwd | Bh.T) < 0. ? -1. : 1.); const double Off = FMath::Atan2((Fwd ^ Go) | Bh.N, Fwd | Go); YawRate += float(FMath::Clamp(Off * 7., -2.5, 2.5)); } }
	if (bPlayer && bDriven && bHeld && !bBank && Speed > 1.f && X.GetLocation().Z < -5. && InPassage(X.GetLocation() * .01)) // in the passage from the garage to the trains it finds its way round the corners by itself, as long as he doesn't hold against it
	{
		const FVector C = X.GetLocation(), F2 = Fwd.GetSafeNormal2D(); const double Ln = FMath::Clamp(double(Sp) * .95, 3.2, 8.); auto Free = [&](double Deg, double L) { FHitResult H; const FVector D = F2.RotateAngleAxis(Deg, FVector::UpVector); return GetWorld()->SweepSingleByObjectType(H, C + FVector(0, 0, 25.), C + FVector(0, 0, 25.) + D * L * 100., FQuat::Identity, World, FCollisionShape::MakeSphere(18.f), Q) && H.ImpactNormal.Z < .6 ? double(H.Time) : 1.; };
		const double Ah = Free(0., Ln), Rt = Free(38., 6.) + Free(70., 6.) * .7, Lt = Free(-38., 6.) + Free(-70., 6.) * .7, Df = Rt - Lt; double Help = Ah < 1. ? FMath::Sign(Df) * FMath::Min(1., FMath::Abs(Df) * 3.) * (1. - Ah) * 2.6 * FMath::Clamp(double(Sp) / 3., .5, 1.5) : 0.; const double Cl = Free(90., 1.2) - Free(-90., 1.2); Help += Cl * .5; if (Help * Steer < 0. && FMath::Abs(Steer) > .3f) Help *= .25; YawRate += float(Help); if (Ah < .35 && Sp > 4.5f && Throttle > 0.f) Hull->AddForce(-Fwd * Mass * 100. * 5.);
	}
	bBanked = bBank; double Step = bHeld ? YawRate : Real * .6; if (Slide > 0.f && bHeld) Step += Steer * Slide * 1.5 * FMath::Clamp(1.f - float(FMath::Abs(Vl)) / FMath::Max(Sp, 1.f) * 1.3f, 0.f, 1.f); Hull->SetPhysicsAngularVelocityInRadians((X.GetUnitAxis(EAxis::Z) ^ Upright) * (bBank ? 16. : 9.) + (bBank ? Bh.N * Step : FVector(0, 0, Step)));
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
	ADHCity* City = ADHCity::Get(this); if (!City) return; const bool bRun = (bDriven && !bHitched || bPuppet && (Sitter || Riders.Num())) && !bFallen; static const TCHAR* Nm[] = { TEXT("idle"), TEXT("low"), TEXT("high") }; if (bRun && !Runs.Num()) for (const TCHAR* N : Nm) Runs.Add(City->Loop(*FString::Printf(TEXT("engine_%s_%s"), *Sort, N), Hull, Loud() ? 9500.f : 9000.f));
	Load = FMath::Lerp(Load, Throttle * (Shifting > 0.f ? .35f : 1.f), 1.f - FMath::Exp(-Dt * 9.f)); const FDHEngine& E = EngineOf(Sort); const double Rev = FMath::Lerp(E.Idle, E.Top, FMath::Clamp((Rpm - .13f) / .87f, 0.f, 1.f)), X = FMath::Loge(Rev), A = FMath::Loge(E.At[0]), B = FMath::Loge(E.At[1]), C = FMath::Loge(E.At[2]); const double W2 = FMath::SmoothStep((A + B) * .5 - .16, (A + B) * .5 + .16, X), W3 = FMath::SmoothStep((B + C) * .5 - .16, (B + C) * .5 + .16, X), W[] = { 1. - W2, W2 * (1. - W3), W3 };
	const float All = !bRun ? 0.f : (Loud() ? 1.15f : 1.5f) /* the plain ones as loud as a car, as they always were */ * (bPlayer ? 1.f : .7f) * FMath::Lerp(.62f, 1.f, Rpm) * FMath::Lerp(1.f, .5f + .5f * Load, float(W2)); for (int32 I = 0; I < Runs.Num(); I++) if (Runs[I]) { Runs[I]->SetPitchMultiplier(float(FMath::Clamp(Rev / E.At[I], .5, 2.4))); Runs[I]->SetVolumeMultiplier(FMath::Max(.001f, All * float(FMath::Sqrt(FMath::Max(0., W[I]))))); }
	if (Loud() && bRun) { if (GasWas > .5f && Throttle < .15f && Rpm > .38f) { PopsLeft = Sort == TEXT("hog") ? FMath::RandRange(1, 3) : FMath::RandRange(2, 4); PopIn = .1f; } else if (Throttle > .5f) { if (GearNow > GearWas && Rpm > .55f && Sort == TEXT("scream")) Pop(.55f); PopsLeft = 0; } if (PopsLeft > 0 && (PopIn -= Dt) <= 0.f) { PopsLeft--; PopIn = FMath::FRandRange(.18f, .5f); Pop(FMath::FRandRange(.45f, .9f)); } } else PopsLeft = 0;
	GasWas = Throttle > GasWas ? FMath::Lerp(GasWas, Throttle, .35f) : Throttle; GearWas = GearNow; if (bSiren && !Siren) Siren = City->Loop(TEXT("siren_wail"), Hull, 9000.f); if (Siren) Siren->SetVolumeMultiplier(bSiren && !bFallen ? .55f : .001f); if (Slip > .3f && bPlayer && !Skid) Skid = City->Loop(TEXT("skid"), Hull, 2600.f); if (Skid) Skid->SetVolumeMultiplier(FMath::FInterpTo(Skid->VolumeMultiplier, FMath::Max(.001f, FMath::Clamp(Slip, 0.f, 1.f) * .4f), Dt, 9.f));
}
