#include "DHTow.h"
#include "DHNet.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"

static float Toward(float V, float To, float By) { return FMath::Abs(To - V) <= By ? To : V + FMath::Sign(To - V) * By; }
static float Ease(float X) { return FMath::SmoothStep(0.f, 1.f, X); }
/** From the car's old space (x right, y up, z back, metres) to where its meshes hang. */
static FVector In(double X, double Y, double Z) { return FVector(X, Z, Y) * 100.; }
static FVector In(const FVector& P) { return In(P.X, P.Y, P.Z); }

UDHTow::UDHTow() { PrimaryComponentTick.bCanEverTick = true; PrimaryComponentTick.TickGroup = TG_PostPhysics; }

UStaticMeshComponent* UDHTow::Part(const TCHAR* Name, USceneComponent* On)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Truck); C->SetupAttachment(On); C->SetCollisionProfileName(TEXT("NoCollision")); C->RegisterComponent(); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Cars/rig_%s.rig_%s"), Name, Name))); Parts.Add(C); return C;
}

void UDHTow::BeginPlay()
{
	Super::BeginPlay(); Truck = Cast<ADHCar>(GetOwner()); if (bBare) return; USceneComponent* V = Truck->Visual; const double Back = Truck->Size.X * .5;
	Part(TEXT("slide"), V)->SetRelativeLocation(In(0, 0, Back)); Part(TEXT("carriage"), V); Part(TEXT("arm"), V); UStaticMeshComponent* Head = Part(TEXT("head"), V); // 0 1 2 3
	for (int32 I = 0; I < 2; I++) { UStaticMeshComponent* S = Part(I ? TEXT("sider") : TEXT("sidel"), Head); Part(TEXT("finger"), S)->SetRelativeLocation(In(0, 0, .62)); Part(TEXT("hook"), V); Part(TEXT("cable"), V); } // 4 5 6 7, 8 9 10 11
	Beacon = NewObject<UPointLightComponent>(Truck); Beacon->SetupAttachment(V); Beacon->RegisterComponent(); Beacon->SetIntensityUnits(ELightUnits::Candelas); Beacon->SetLightColor(FLinearColor(1.f, .26f, .01f)); Beacon->SetAttenuationRadius(1300.f); Beacon->SetCastShadows(false); Beacon->SetVisibility(false); Draw(0.f);
}

FVector UDHTow::Hook() const { return Truck->OnGround(FVector(0., 0., Truck->Size.X * .5 + Behind)); }

ADHCar* UDHTow::Candidate(float& WhichEnd) const
{
	ADHCar* Best = nullptr; double Gap = 300.; const FVector H = Hook();
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It)
	{
		if (*It == Truck || It->IsBike() || It->bHitched || It->bStill || It->Sitter || It->bDriven || (bBare && It->Mass > 5000.f) || It->GetVelocity().Size() > 100.) continue;
		for (float S : { -1.f, 1.f }) { const double D = FVector::Dist2D(H, It->OnGround(FVector(0., 0., S * It->Size.X * .5))); if (D < Gap) { Gap = D; Best = *It; WhichEnd = S; } }
	}
	return Best;
}

/** The upgrade, or the one a night lends him. */
bool UDHTow::Snatches() const { const UDHState* St = UDHState::Get(this); const ADHStory* Y = ADHStory::Get(this); return (St && St->Has(TEXT("snatch"))) || (Y && Y->Doing() == TEXT("snatch")); }
/** With the snatch hook: a car near enough that keeps pace with the truck, or one that is parked or going slowly. Its driver has no say in it. */
ADHCar* UDHTow::Moving(float& WhichEnd) const
{
	ADHCar* Best = nullptr; double Gap = 1310.; const FVector H = Hook(), Tv = Truck->GetVelocity(), Tf = Truck->GetActorForwardVector(); const ADHStory* Y = ADHStory::Get(this); const bool bStory = Y && Y->Doing() == TEXT("snatch"); const ADHCity* City = ADHCity::Get(this);
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It)
	{
		ADHCar* C = *It; if (C == Truck || C->IsBike() || C->bPolice || C->bHitched || C->bStill || C->bPlayer || C->bTheirs || C->Kind == TEXT("basebus") || (C->Sitter && C->Sitter->bPlayerBody) || (bBare && C->Mass > 5000.f)) continue;
		if (C->Sitter && City && !bStory) { bool bNo = C->Sitter->bKeep; for (const FDHDriver& D : City->Drivers) if (D.Car == C && (D.bKeep || D.bHunter)) bNo = true; if (bNo) continue; }
		const FVector V = C->GetVelocity(); const bool bSlow = V.Size() < 700.; const double Dv = (V - Tv).Size(); if (Dv > (bSlow ? 1300. : 500.)) continue; const double Al = C->GetActorForwardVector() | Tf; float E = Al > 0. ? -1.f : 1.f; auto Far = [&](float S) { return FVector::Dist(H, C->OnGround(FVector(0., 0., S * C->Size.X * .5))); };
		if (FMath::Abs(Al) < .75) { if (!bSlow) continue; E = Far(-1.f) < Far(1.f) ? -1.f : 1.f; } double D = Far(E); if (D > 650.) continue; if (Dv > 500.) D += 650.; if (D < Gap) { Gap = D; Best = C; WhichEnd = E; } // one that keeps pace comes before the parked ones along the way
	}
	return Best;
}
ADHCar* UDHTow::Pick(float& E, bool& bSnatch) const
{
	bSnatch = false; if (Step != Rest && Step != Away) return nullptr; const bool bStill = FMath::Abs(Truck->Speed) < 1.6f; if (bStill) if (ADHCar* C = Candidate(E)) return C; if (!Snatches()) return nullptr; bSnatch = true; return Moving(E);
}
FString UDHTow::Offer()
{
	if (Busy()) return FString(); const bool bStill = FMath::Abs(Truck->Speed) < 1.6f; if (Step == Held) return bStill ? TEXT("F   Drop the car") : TEXT("");
	float E; bool b; return Pick(E, b) ? b ? TEXT("F   Snatch it") : TEXT("F   Hook it up") : TEXT("");
}

void UDHTow::Use()
{
	if (Busy()) return; const bool bStill = FMath::Abs(Truck->Speed) < 1.6f;
	if (Step == Held) { if (bStill) Step = Lower; else Release(); return; }
	float E = -1.f; bool b; if (ADHCar* C = Pick(E, b)) Attach(C, E, b);
}

/** Where it hangs against the truck, for all that happens on the move. */
void UDHTow::Keep() { const FTransform X = Truck->GetActorTransform(); RelAt = X.InverseTransformPositionNoScale(Load->OnGround(FVector(0))); RelTurn = X.GetRotation().Inverse() * Load->GetActorQuat(); }
void UDHTow::Attach(ADHCar* C, float WhichEnd, bool bOnTheMove)
{
	if (C->bPuppet) if (UDHNet* Nt = UDHNet::Get(C)) Nt->Claim(C); bRolling = bOnTheMove; Own = C->GetVelocity(); Own.Z = 0.; bSlack = bRolling && FVector::Dist2D(Own, Truck->GetVelocity()) > 200.; Load = C; End = WhichEnd; C->SetHitched(true); Axle = C->OnGround(FVector(0., 0., End < 0.f ? C->Axles.Y : C->Axles.X)); StartAt = C->OnGround(FVector(0)); StartTurn = C->GetActorQuat();
	Haul = .7f + FMath::Clamp(float(FVector::Dist2D(Hook(), C->OnGround(FVector(0., 0., End * C->Size.X * .5)))) * .01f, 0.f, 3.5f) * .4f; Out = Hauled = Low = Under = Raise = 0.f; Claw = 1.f; Step = Reach; Keep();
	ADHCity* City = ADHCity::Get(this); if (City) City->Sound(TEXT("chain"), Hook(), .8f);
	if (C->Sitter && !C->Sitter->bPlayerBody) { if (City) City->Drivers.RemoveAll([C](const FDHDriver& D) { return D.Car == C; }); C->Sitter->Voice(TEXT("fear")); Fares.Add({ C, 0.f }); }
	if (!C->bStolen) { C->bStolen = true; if (City) City->Crime(.4f, C->GetActorLocation(), TEXT("Somebody saw you take it")); if (C->bAlarm && !C->Sitter) C->Alarm = 28.f; }
}
/** Somebody gets in at the wheel: down on its wheels, standing still. */
void UDHTow::SetDown() { ADHCar* C = Load; if (!IsValid(C)) return; FVector G; FQuat Q; Pose(0.f, G, Q); C->SetGround(G + FVector(0, 0, 5.), Q); Release(); C->Hull->SetPhysicsLinearVelocity(FVector(0)); C->Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); C->LastV = FVector(0); C->Knock = .6f; }

void UDHTow::Hang(ADHCar* C, float WhichEnd)
{
	if (IsValid(Load) || !C || !Truck) return; Load = C; End = WhichEnd; bRolling = bSlack = false; C->SetHitched(true); const double Free = End < 0.f ? C->Axles.Y : C->Axles.X, Arm = FMath::Abs(End * C->Size.X * .5 - Free) * 100.; Axle = Hook() - Truck->GetActorForwardVector().GetSafeNormal2D() * Arm; Axle.Z = Truck->OnGround(FVector(0)).Z; Out = Hauled = Low = Under = Raise = Claw = 1.f; Step = Held; FVector G; FQuat Q; Pose(1.f, G, Q); C->SetGround(G, Q); Draw(0.f);
}
void UDHTow::Release()
{
	ADHCar* C = Load; Load = nullptr; Step = Away; if (!IsValid(C)) return;
	C->SetHitched(false); C->Hull->SetPhysicsLinearVelocity(Truck->GetVelocity() * .94); if (ADHCity* City = ADHCity::Get(this)) { City->Sound(TEXT("clank"), C->GetActorLocation(), .8f); City->Dropped(C); }
}

/** One end on the gear, raised by up to 34 cm, the other axle trailing on the road. */
void UDHTow::Pose(float Up, FVector& Ground, FQuat& Turn)
{
	const double Free = (End < 0.f ? Load->Axles.Y : Load->Axles.X), Arm = FMath::Abs(End * Load->Size.X * .5 - Free) * 100.; const FVector At = Hook(); FVector Back = -Truck->GetActorForwardVector(); Back.Z = 0.; Back.Normalize(); FVector D = Axle - At; D.Z = 0.; if (D.Size() < 10.) D = Back; D.Normalize();
	const double Fold = FMath::Clamp(FMath::Atan2(Back.X * D.Y - Back.Y * D.X, Back | D), -1.25, 1.25); D = Back.RotateAngleAxis(FMath::RadiansToDegrees(Fold), FVector::UpVector); const double Rise0 = FMath::Clamp((Axle.Z - At.Z) / Arm, -.6, .6); /* the road may climb or fall behind the truck */ FVector A = At + D * Arm * FMath::Sqrt(1. - Rise0 * Rise0); const FVector Tb = -Truck->GetActorForwardVector(); const double Guess = At.Z + Tb.Z * Arm; A.Z = Guess;
	FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, A + FVector(0, 0, 90.), A - FVector(0, 0, 130.), FCollisionObjectQueryParams(ECC_WorldStatic)) && !H.bStartPenetrating) A.Z = H.Location.Z; A.Z = FMath::Abs(Axle.Z - A.Z) < 120. ? FMath::Lerp(Axle.Z, A.Z, 1. - FMath::Exp(-22. * FMath::Min(.1, double(GetWorld()->GetDeltaSeconds())))) : A.Z;
	Axle = A; const FVector F = End < 0.f ? -D : D; const double Rise = FMath::Clamp((At.Z + 34. * Up - A.Z) / Arm, -.6, .6); Turn = FRotator(FMath::RadiansToDegrees(FMath::Asin(Rise)) * (End < 0.f ? 1. : -1.), FMath::RadiansToDegrees(FMath::Atan2(F.Y, F.X)), 0.).Quaternion(); Ground = Axle - Turn.RotateVector(FVector(-Free * 100., 0., 0.));
}

void UDHTow::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* F)
{
	Super::TickComponent(Dt, Type, F); if (!Truck) return; Clock += Dt; ADHCity* City = ADHCity::Get(this); auto Knock = [&](float P) { if (City) City->Sound(TEXT("clank"), Hook(), 1.f, P); };
	for (int32 I = Fares.Num() - 1; I >= 0; I--) // whoever sat at the wheel stays put until the ride is over, then gets out and has something to say about it
	{
		ADHCar* C = Fares[I].Car.Get(); if (!C || !C->Sitter || C->bPlayer) { Fares.RemoveAt(I); continue; } if (C != Load) { C->Throttle = 0.f; C->Brake = .35f; } const double V = (C == Load ? Truck.Get() : C)->GetVelocity().Size(); Fares[I].Still = V < 100. && (C != Load || Step == Held) ? Fares[I].Still + Dt : 0.f;
		if (Fares[I].Still > .5f) { ADHPerson* P = C->Sitter; P->StepOut(-1.); if (City) City->People.Add(P); P->Scare(Truck->GetActorLocation(), 8.f); Fares.RemoveAt(I); }
	}
	if (Step != Rest && Step != Away && !IsValid(Load)) { Load = nullptr; Step = Away; }
	float T = Dt; if (Load) T *= FMath::Clamp(4200.f / Load->Mass, .45f, 1.f) * Fast;
	switch (Step)
	{
	case Rest: break;
	case Away: Claw = Toward(Claw, Under > .3f ? 0.f : 1.f, T * 4.f); Out = Toward(Out, 0.f, T * 1.4f); Raise = Toward(Raise, 0.f, T * 2.f); Under = Toward(Under, 0.f, T * 2.2f); if (Under == 0.f) Low = Toward(Low, 0.f, T * 1.3f); if (Low + Out == 0.f && Claw == 1.f) { Step = Rest; Knock(1.3f); } break;
	case Reach: Out = Toward(Out, 1.f, T / (bSlack ? .4f : .95f)); Low = Toward(Low, 1.f, T / 1.2f); if (Out == 1.f) { Knock(1.f); Step = Pull; if (bSlack) { Keep(); Haul = .7f + FMath::Clamp(float(FVector::Dist2D(Hook(), Load->OnGround(FVector(0., 0., End * Load->Size.X * .5)))) * .01f, 0.f, 6.f) * .25f; } if (City) City->Sound(TEXT("winch"), Hook(), .8f); } break;
	case Pull: Hauled = Toward(Hauled, 1.f, T / Haul); Low = Toward(Low, 1.f, T); Claw = Toward(Claw, 0.f, T * 3.f); if (Hauled == 1.f && Low == 1.f) Step = Grab; break;
	case Grab: Under = Toward(Under, 1.f, T / .75f); if (Under == 1.f) { Claw = Toward(Claw, 1.f, T / .35f); if (Claw == 1.f) { Knock(.85f); Step = Lift; } } break;
	case Lift: Raise = Toward(Raise, 1.f, T / 1.2f); if (Raise == 1.f) { Knock(.7f); Step = Held; } break;
	case Held: break;
	case Lower: Raise = Toward(Raise, 0.f, T / .75f); if (Raise == 0.f) Release(); break;
	}
	if (Load && bRolling && (Step == Reach || Step == Pull)) { if (Step == Reach && bSlack) { Own -= Own.GetClampedToMaxSize(300. * Dt); StartAt = Load->OnGround(FVector(0)) + Own * Dt; StartTurn = Load->GetActorQuat(); } else { const FTransform X = Truck->GetActorTransform(); StartAt = X.TransformPositionNoScale(RelAt); StartTurn = X.GetRotation() * RelTurn; } }
	if (Load && Step == Reach && bRolling) { const double Free = End < 0.f ? Load->Axles.Y : Load->Axles.X; const FVector Was = Axle; Load->SetGround(StartAt, StartTurn, true); Axle = Load->OnGround(FVector(0., 0., Free)); Load->Roll(float((Axle - Was) | StartTurn.GetForwardVector()) * .01f / Load->WheelRadius, true, End < 0.f); }
	if (Load && Step != Reach)
	{
		FVector G; FQuat Q; const FVector Was = Axle; Pose(Ease(Raise), G, Q); if (Step == Pull) { const float E = Ease(Hauled); G = FMath::Lerp(StartAt, G, E); Q = FQuat::Slerp(StartTurn, Q, E); }
		Load->SetGround(G, Q, true); Load->Roll(float((Axle - Was) | Q.GetForwardVector()) * .01f / Load->WheelRadius, Raise == 0.f, End < 0.f); Truck->Hull->AddForce(-Truck->GetVelocity() * FMath::Min(Load->Mass, 5200.f) * .05f);
	}
	Draw(Dt);
}

/** Puts every part where the movement has got to. */
void UDHTow::Draw(float Dt)
{
	if (Parts.Num() < 12) return; const double Back = Truck->Size.X * .5; const FTransform V = Truck->Visual->GetComponentTransform(); auto Local = [&](const FVector& W) { const FVector P = V.InverseTransformPosition(W) * .01; return FVector(P.X, P.Z, P.Y); };
	if (Dt > 0.f) { const FVector A = V.InverseTransformVectorNoScale((Truck->GetVelocity() - WasV) * .01 / Dt); WasV = Truck->GetVelocity(); Sway = FMath::Lerp(Sway, FVector(FMath::Clamp(-A.X * .03, -.2, .2), 0., FMath::Clamp(-A.Y * .03, -.12, .28)), 1.f - FMath::Exp(-Dt * 4.f)); }
	FVector Pivot(0., FMath::Lerp(.68f, .13f, Ease(Low)), Back + .1), Goal = Pivot + FVector(0, 0, .34); double Way = 0., Wide = .66;
	if (Load)
	{
		const FVector U = Local(Load->OnGround(FVector(0., 0., End < 0.f ? Load->Axles.X : Load->Axles.Y))); Pivot.Y += FMath::Clamp(U.Y, 0., .5) * Raise; const FVector Flat(U.X, 0., U.Z - Pivot.Z), D = Flat.GetSafeNormal(); const float E = Ease(Under);
		Goal = FMath::Lerp(Pivot + FVector(0, 0, .34), Pivot + D * (Flat.Size() - .31), E); Way = FMath::Atan2(D.X, D.Z) * E; Wide = FMath::Lerp(.66, double(End < 0.f ? Load->Track : Load->TrackBack) + .22, FMath::SmoothStep(0.f, .5f, Under));
	}
	Parts[1]->SetRelativeLocation(In(Pivot)); const FVector R = Goal - Pivot; Parts[2]->SetRelativeLocationAndRotation(In(Pivot), FQuat(FVector::ZAxisVector, -FMath::Atan2(R.X, R.Z))); Parts[2]->SetRelativeScale3D(FVector(1., FMath::Max(R.Size(), .05), 1.)); Parts[3]->SetRelativeLocationAndRotation(In(Goal), FQuat(FVector::ZAxisVector, -Way));
	for (int32 I = 0; I < 2; I++)
	{
		const double S = I ? 1. : -1.; const int32 B = 4 + I * 4; Parts[B]->SetRelativeLocation(In(S * Wide, 0., 0.)); Parts[B + 1]->SetRelativeRotation(FQuat(FVector::ZAxisVector, S * UE_HALF_PI * Ease(Claw)));
		const FVector Tip(S * .187, 2.865, Back + .44); FVector At = Tip + FVector(0, -1.3, 0) + Sway; double Turn = 0.;
		if (Load) { const double W = FMath::Clamp(Load->Size.Y * .5, .3, .55); const FVector Grip = Local(Load->OnGround(FVector(S * W * -End, Load->Rock + .2, End * (Load->Size.X * .5 + .06)))); const float E = Ease(Out); At = FMath::Lerp(At, Grip, E) + FVector(0., -FMath::Sin(E * PI) * .25, FMath::Sin(E * PI) * .3); Turn = FMath::Atan2(Grip.X - Tip.X, Grip.Z - Tip.Z) * E; }
		Parts[B + 2]->SetRelativeLocationAndRotation(In(At), FQuat(FVector::ZAxisVector, -Turn)); const FVector Foot = At + FVector(0, .17, 0), Line = Tip - Foot; const double L = FMath::Max(Line.Size(), .05);
		Parts[B + 3]->SetRelativeLocationAndRotation(In(Foot), FQuat::FindBetweenNormals(FVector::ZAxisVector, In(Line).GetSafeNormal())); Parts[B + 3]->SetRelativeScale3D(FVector(1., 1., L));
	}
	const bool bFlash = Step != Rest; const float G = bFlash ? FMath::Pow(FMath::Max(0.f, FMath::Sin(Clock * 7.f)), 3.f) : 0.f; Beacon->SetVisibility(bFlash); Beacon->SetIntensity(G * 26.f); Beacon->SetRelativeLocation(In(FMath::Sin(Clock * 7.f) * .5, 2.75, 1.)); Truck->BeaconGlow(G * 22.f);
}
