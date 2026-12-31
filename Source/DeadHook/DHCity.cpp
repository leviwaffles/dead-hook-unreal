#include "DHCity.h"
#include "DHSport.h"
#include "DHDanny.h"
#include "DHDeep.h"
#include "DHBadge.h"
#include "DHNet.h"
#include "DHBike.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHTow.h"
#include "DHTown.h"
#include "DHState.h"
#include "DHStory.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Dom/JsonObject.h"

const FVector2D ADHCity::Yard(18., -20.);
const double ADHCity::CX = 66., ADHCity::CZ = 40.; static const double PX = 132., PZ = 80.; FVector2D ADHCity::Crossing(int32 A, int32 B) { return FVector2D(CX + (A - 1) * PX, CZ + (B - 1) * PZ); }
static FVector2D Rt(const FVector2D& H) { return FVector2D(-H.Y, H.X); }
static FVector2D Flat(const FVector& P) { return FVector2D(P.X, P.Y) * .01; }
static const FLinearColor Colours[] = { { .012f, .013f, .016f }, { .10f, .012f, .012f }, { .02f, .035f, .09f }, { .16f, .165f, .17f }, { .025f, .06f, .045f }, { .22f, .20f, .16f }, { .055f, .035f, .025f }, { .30f, .30f, .29f }, { .045f, .05f, .06f }, { .20f, .15f, .09f }, { .08f, .13f, .18f } };
static const TCHAR* Kinds[] = { TEXT("sedan"), TEXT("compact"), TEXT("wagon"), TEXT("van"), TEXT("coupe"), TEXT("luxury"), TEXT("pickup"), TEXT("hatch"), TEXT("euro"), TEXT("suv"), TEXT("minivan"), TEXT("sedan"), TEXT("midsize"), TEXT("econo"), TEXT("exec"), TEXT("hothatch"), TEXT("yacht"), TEXT("eurowagon"), TEXT("personal"), TEXT("conversion"), TEXT("bigsuv"), TEXT("minitruck"), TEXT("boxtruck"), TEXT("step"), TEXT("sportsedan"), TEXT("pony"), TEXT("citybus"), TEXT("limo"), TEXT("ambulance"), TEXT("garbage") };

ADHCity::ADHCity() { PrimaryActorTick.bCanEverTick = true; }
ADHCity* ADHCity::Get(const UObject* On) { static TWeakObjectPtr<ADHCity> Me; UWorld* W = On ? On->GetWorld() : nullptr; if (!W || !W->IsGameWorld()) return nullptr; if (!Me.IsValid() || Me->GetWorld() != W) { Me = nullptr; for (TActorIterator<ADHCity> It(W); It; ++It) Me = *It; } return Me.Get(); }
ADHNick* ADHCity::Nick() const { APlayerController* PC = GetWorld()->GetFirstPlayerController(); return PC ? Cast<ADHNick>(PC->GetPawn()) : nullptr; }
int32 ADHCity::Signal(bool bAvenue) const { const double T = FMath::Fmod(Clock, 26.); return bAvenue ? (T < 10. ? 2 : T < 12.5 ? 1 : 0) : (T >= 13. && T < 23. ? 2 : T >= 23. && T < 25.5 ? 1 : 0); }
void ADHCity::Tell(const FString& What, float Long) { Message = What; MessageFor = Long; UE_LOG(LogTemp, Display, TEXT("SAY %s"), *What); }

void ADHCity::BeginPlay()
{
	Super::BeginPlay(); bOwnCars = FParse::Value(FCommandLine::Get(), TEXT("Cars="), Cars); bOwnFolk = FParse::Value(FCommandLine::Get(), TEXT("Folk="), Folk); if (FParse::Param(FCommandLine::Get(), TEXT("Fixed"))) FMath::RandInit(7);
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (It->Kind == TEXT("tow")) Truck = *It;
	for (const TCHAR* N : { TEXT("rain"), TEXT("traffic") }) if (USoundWave* W = Wave(N)) { W->bLooping = true; if (UAudioComponent* A = UGameplayStatics::SpawnSound2D(this, W, FCString::Strcmp(N, TEXT("rain")) ? .10f : .34f)) Beds.Add(A); }
}

USoundWave* ADHCity::Wave(const TCHAR* Name) { TObjectPtr<USoundWave>& W = Waves.FindOrAdd(Name); if (!W) W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Sound/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!W) { W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Sound/%s_0.%s_0"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!W) UE_LOG(LogTemp, Warning, TEXT("No sound called %s"), Name); } return W; }
static USoundAttenuation* FallOff(UObject* On, TMap<int32, TObjectPtr<USoundAttenuation>>& All, float Far) { TObjectPtr<USoundAttenuation>& F = All.FindOrAdd(int32(Far)); if (!F) { F = NewObject<USoundAttenuation>(On); F->Attenuation.bAttenuate = true; F->Attenuation.bSpatialize = true; F->Attenuation.AttenuationShapeExtents = FVector(Far * .08f); F->Attenuation.FalloffDistance = Far; F->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; } return F; }
void ADHCity::Sound(const TCHAR* Name, const FVector& At, float Loud, float Pitch) { if (USoundWave* W = Wave(Name)) UGameplayStatics::PlaySoundAtLocation(this, W, At, Loud, Pitch, 0.f, FallOff(this, Falls, 4500.f)); }
UAudioComponent* ADHCity::Loop(const TCHAR* Name, USceneComponent* On, float Far) { USoundWave* W = Wave(Name); if (!W) return nullptr; W->bLooping = true; W->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; /* or the engine throws away what starts softly, and it never comes back */ return UGameplayStatics::SpawnSoundAttached(W, On, NAME_None, FVector(ForceInit), EAttachLocation::KeepRelativeOffset, true, .001f, 1.f, FMath::FRand() * .9f * W->Duration, FallOff(this, Falls, Far), nullptr, false); }

// ---- streets ---------------------------------------------------------------------------------------------------------
bool ADHCity::Inside(const FVector2D& P) const { return FMath::Abs(P.X) < ADHTown::EX + 2. && FMath::Abs(P.Y) < ADHTown::EZ + 2.; }
FVector2D ADHCity::Lane(const FVector2D& P, const FVector2D& H) const { const FVector2D R = Rt(H) * 1.8; return FMath::Abs(H.X) > .5 ? FVector2D(P.X, CZ + PZ * FMath::RoundToDouble((P.Y - CZ) / PZ) + R.Y) : FVector2D(CX + PX * FMath::RoundToDouble((P.X - CX) / PX) + R.X, P.Y); }
FVector2D ADHCity::Cross(const FVector2D& P, const FVector2D& H) const
{
	const bool bX = FMath::Abs(H.X) > .5; const double A = bX ? CX : CZ, S = bX ? PX : PZ, D = H.X + H.Y, Q = bX ? P.X : P.Y, L = A + S * (D > 0. ? FMath::CeilToDouble((Q - 4. - A) / S) : FMath::FloorToDouble((Q + 4. - A) / S));
	return bX ? FVector2D(L, CZ + PZ * FMath::RoundToDouble((P.Y - CZ) / PZ)) : FVector2D(CX + PX * FMath::RoundToDouble((P.X - CX) / PX), L);
}

void ADHCity::Plan(FDHDriver& D, const FVector2D& C, const FVector2D* Goal)
{
	if (D.Planned == C) return; D.Planned = C; const FVector2D R = Rt(D.H); TArray<FVector2D> O; for (const FVector2D& X : { D.H, D.H, R, R, -R }) if (Inside(C + X * 40.)) O.Add(X);
	if (Goal) { double Best = 1e9; O.Add(-D.H); D.Turn = O[0]; for (const FVector2D& X : O) { if (!Inside(C + X * 40.)) continue; const double S = (C + X * 30. - *Goal).Size() + (X == -D.H ? 25. : 0.); if (S < Best) { Best = S; D.Turn = X; } } return; }
	D.Turn = O.Num() ? O[FMath::RandRange(0, O.Num() - 1)] : -D.H;
}

/** Round the corner on a true arc, from the middle of one lane to the middle of the other. */
void ADHCity::Turn(FDHDriver& D, const FVector2D& C)
{
	const FVector2D HH = D.H, H = D.Turn; D.H = H; D.Planned = FVector2D(1e9, 0); D.Path.Reset(); const double Dot = H | HH; if (Dot > .9) { D.Path.Add(Lane(C + H * 9., H)); return; }
	if (Dot < -.9) { const FVector2D A = Lane(C - HH * 7.5, HH), B = Lane(C + H * 9., H); D.Path = { (A + B) * .5 + HH * 5., B }; return; }
	const FVector2D In = Lane(C - HH * 20., HH), Out = Lane(C + H * 20., H), K = In + HH * ((Out - In) | HH); const ADHCar* V = D.Car.Get(); const double Q = ((H | Rt(HH)) > 0. ? 8. : 9.4) + FMath::Clamp((FMath::Abs(V->Axles.Y - V->Axles.X) - 2.9) * .9, 0., 2.); const FVector2D M = K - HH * Q + H * Q;
	for (int32 I = 1; I <= 10; I++) { const double T = I * .1 * UE_DOUBLE_HALF_PI; D.Path.Add(M - H * Q * FMath::Cos(T) + HH * Q * FMath::Sin(T)); } D.Path.Add(K + H * (Q + 5.));
}

void ADHCity::Drive(FDHDriver& D, float Dt)
{
	ADHCar* V = D.Car.Get(); if (!V || !V->Sitter || V->bHitched) return; ADHNick* N = Nick(); const FVector2D P = Flat(V->GetActorLocation()), F = FVector2D(V->GetActorForwardVector()).GetSafeNormal(); D.Panic = FMath::Max(0.f, D.Panic - Dt); D.Honk -= Dt;
	if (D.Halt > 0.f) { D.Halt -= Dt; V->Throttle = 0.f; V->Brake = 1.f; V->bHandbrake = V->Speed < 1.f; return; }
	const bool bHunt = N && ((D.bUnit && Wanted > 0) || D.bHunter); if (D.bArrived) { V->Throttle = 0.f; V->Brake = 1.f; V->bHandbrake = V->Speed < 1.f; return; } FVector2D Leg(0); const FVector2D* Aim = nullptr; if (D.Route.Num()) { if ((D.Route[0] - P).Size() < 15.) { const FVector2D R0 = D.Route[0]; D.Route.RemoveAt(0); if (D.bLoop) D.Route.Add(R0); else if (!D.Route.Num()) { D.bArrived = true; return; } } Leg = D.Route[0]; if (Cross(P, D.H).Equals(Leg, 5.) && D.Route.Num() > 1) Leg = D.Route[1]; Aim = &Leg; } const FVector2D Goal2 = bHunt ? Flat(bSeen || D.bHunter ? N->Where() : LastSeen) : FVector2D(0); const double Gap = bHunt ? (Goal2 - P).Size() : 1e9; V->bSiren = bHunt && D.bUnit; double Want = D.Panic > 0.f ? D.Cruise * 1.7 : D.Cruise; FVector2D Goal; bool bDirect = false;
	if (bHunt)
	{
		Want = 19.; FHitResult W; bDirect = Gap < 46. && !GetWorld()->LineTraceSingleByObjectType(W, V->GetActorLocation() + FVector(0, 0, 60.), FVector(Goal2.X * 100., Goal2.Y * 100., V->GetActorLocation().Z + 60.), FCollisionObjectQueryParams(ECC_WorldStatic));
		const float Vs = N->Car ? FMath::Abs(N->Car->Speed) : 0.f; if ((bSeen || D.bHunter) && Gap < (N->Car ? 9.5 : 13.) && Vs < 1.5f) { Want = 0.; D.Bail += Dt; if (FMath::Abs(V->Speed) < 1.2f && D.Bail > (N->Car ? .9f : .25f)) { D.Bail = 0.f; V->bSiren = D.bUnit; ADHPerson* O = V->Sitter; O->StepOut(-1.); if (D.bHunter) { O->Attack(N); People.AddUnique(O); D.bHunter = D.bKeep = false; } return; } } else D.Bail = 0.f;
		if (bDirect) { D.Path.Reset(); D.Planned = FVector2D(1e9, 0); Goal = Goal2 + (N->Car ? Flat(N->Car->GetVelocity()) * .4 : FVector2D(0)); if (Want > 0.) Want = FMath::Clamp(7. + Gap * .55 + Vs * .8, 6., 25.); D.H = FMath::Abs(F.X) > FMath::Abs(F.Y) ? FVector2D(FMath::Sign(F.X), 0) : FVector2D(0, FMath::Sign(F.Y)); }
	}
	if (!bDirect && D.Path.Num())
	{
		const double Ahead = 3.6 + FMath::Abs(V->Speed) * .25; while (D.Path.Num() > 1 && ((D.Path[0] - P).Size() < Ahead || ((D.Path[0] - P) | F) < .5)) D.Path.RemoveAt(0);
		Goal = D.Path[0]; if (D.Path.Num() == 1 && ((Goal - P).Size() < 3.6 || ((Goal - P) | F) < -.5)) D.Path.RemoveAt(0); Want = FMath::Min(Want, bHunt ? 8.5 : 6.2);
	}
	else if (!bDirect)
	{
		const FVector2D C = Cross(P, D.H); const double Whole = (C - P) | D.H, Dist = Whole - FMath::Max(0., V->Size.X * .5 - 2.7);
		if (Dist < 34. && Dist > 10.4) { Plan(D, C, bHunt ? &Goal2 : Aim); if ((D.Turn | D.H) < .9) Want = FMath::Min(Want, FMath::Sqrt(36. + (bHunt ? 9. : 4.8) * FMath::Max(0., Dist - 11.))); }
		if (Dist < 16.5 && Dist > 10.4 && !bHunt && !D.bRush && D.Panic <= 0.f && Signal(FMath::Abs(D.H.Y) > .5) != 2) { if (Dist > 12.2) Want = FMath::Min(Want, FMath::Max(0., (Dist - 13.) * 1.5)); } else if (Dist <= 10.4 && Dist > -2.) { Plan(D, C, bHunt ? &Goal2 : Aim); Turn(D, C); }
		Goal = Lane(P + D.H * FMath::Clamp(FMath::Abs(V->Speed) * .8, 5., 12.), D.H);
	}
	// what is in the way
	const FVector X = V->GetActorForwardVector(), Y = V->GetActorRightVector(), O = V->OnGround(FVector(0., .65, -V->Size.X * .5 + .1)); const double Reach = (3.5 + FMath::Abs(V->Speed) * .95) * 100.; double Block = 1e9; AActor* Who = nullptr; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHDriver), false, V); Q.AddIgnoredActor(V->Sitter); FCollisionObjectQueryParams T; T.AddObjectTypesToQuery(ECC_PhysicsBody); T.AddObjectTypesToQuery(ECC_Pawn);
	for (double S : { -.8, 0., .8 }) { const FVector A = O + Y * S * 100., Dir = X.RotateAngleAxis(FMath::RadiansToDegrees(V->Steer * V->Lock() * .8), FVector::UpVector); FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, A, A + Dir * Reach, T, Q) && H.Distance * .01 < Block && !(bHunt && N && (H.GetActor() == N->Car || H.GetActor() == N))) { Block = H.Distance * .01; Who = H.GetActor(); } }
	if (Block < 1e8) Want = FMath::Min(Want, FMath::Max(0., (Block - (bHunt ? 1.2 : 1.9)) * (bHunt ? 1.6 : 1.15)));
	const bool bRed = !D.Path.Num() && Want < .6 && Block > 6.; if (!bRed && FMath::Abs(V->Speed) < .8f && !(bHunt && Gap < 14.)) D.Stuck += Dt; else D.Stuck = FMath::Max(0.f, D.Stuck - Dt * 2.f);
	if (D.Stuck > 2.5f && Block < 6. && D.Honk < 0.f && !bHunt) { Sound(TEXT("horn"), V->GetActorLocation(), .5f, V->Mass > 1700.f ? .9f : 1.1f); D.Honk = FMath::FRandRange(3.f, 7.f); }
	if (D.Stuck > (bHunt ? 1.6f : 8.f) && D.Back <= 0.f) { D.Back = bHunt ? 1.5f : 1.7f; D.Stuck = bHunt ? 0.f : 3.f; }
	const FVector L3 = V->GetActorTransform().InverseTransformPositionNoScale(FVector(Goal.X * 100., Goal.Y * 100., V->GetActorLocation().Z)) * .01; const double Ang = FMath::Atan2(L3.Y, L3.X); float St = FMath::Clamp(float(Ang * 1.9), -1.f, 1.f);
	if (D.Path.Num() > 1) { const FVector2D B(L3.X + V->Axles.Y, L3.Y); St = FMath::Clamp(float(FMath::Atan(2. * FMath::Abs(V->Axles.Y - V->Axles.X) * FMath::Sin(FMath::Atan2(B.Y, B.X)) / FMath::Max(B.Size(), 1.)) / V->Lock()), -1.f, 1.f); }
	if (bHunt && FMath::Abs(Ang) > .5) Want = FMath::Min(Want, FMath::Max(5.5, 15. - FMath::Abs(Ang) * 5.));
	if (D.Back > 0.f) { D.Back -= Dt; V->Throttle = 0.f; V->Brake = .7f; V->Steer = -St; return; }
	const double E = Want - V->Speed; V->Steer = St; V->Throttle = FMath::Clamp(float(E * .35), 0.f, bHunt || D.Panic > 0.f ? 1.f : .75f); V->Brake = V->Speed > .5f ? FMath::Clamp(float(-E * .32), 0.f, 1.f) : 0.f; V->bHandbrake = Want < .3 && V->Speed < .6f; D.Lost = FMath::Abs(V->Speed) < .4f ? D.Lost + Dt : 0.f;
}

// ---- who comes and goes ----------------------------------------------------------------------------------------------
bool ADHCity::Hidden(const FVector& P, double Near) const
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return true; FVector E; FRotator R; PC->GetPlayerViewPoint(E, R); const double D = FVector::Dist(E, P); if (D < Near * 100.) return false; if (((P - E).GetSafeNormal() | R.Vector()) < .55) return true; if (D > 11000.) return true;
	FHitResult H; return GetWorld()->LineTraceSingleByObjectType(H, E, P + FVector(0, 0, 120.), FCollisionObjectQueryParams(ECC_WorldStatic));
}
static double LongOf(const FString& K) { double V = 5.; if (const TSharedPtr<FJsonObject> D = ADHCar::Data(K)) D->TryGetNumberField(TEXT("length"), V); return V; }
bool ADHCity::InWay(const ADHCar* O, const FVector& P, const FVector& F, double Long)
{
	const FVector2D Q = FVector2D(O->GetActorLocation() - P) * .01, W = FVector2D(F).GetSafeNormal(), X = FVector2D(O->GetActorForwardVector()).GetSafeNormal(); const double Al = (Long + O->Size.X) * .5 + .4; if (FMath::Abs(W | X) > .95) return FMath::Abs(Q | W) < Al && FMath::Abs(FVector2D::CrossProduct(Q, W)) < O->Size.Y + 1.35; return Q.Size() < FMath::Max(5.4, Al);
}
FString ADHCity::Common(uint32 Pick, double Longest)
{
	struct FOne { FString K; int32 W; double L; }; static TArray<FOne> A; if (!A.Num()) for (const TCHAR* K : { TEXT("sedan"), TEXT("yacht"), TEXT("luxury"), TEXT("hearse"), TEXT("interceptor"), TEXT("midsize"), TEXT("compact"), TEXT("econo"), TEXT("mini"), TEXT("hatch"), TEXT("hothatch"), TEXT("euro"), TEXT("exec"), TEXT("sportsedan"), TEXT("coupe"), TEXT("personal"), TEXT("pony"), TEXT("muscle"), TEXT("fastback"), TEXT("turbo"), TEXT("sports"), TEXT("gt"), TEXT("wedge"), TEXT("roadster"), TEXT("wagon"), TEXT("eurowagon"), TEXT("minivan"), TEXT("van"), TEXT("conversion"), TEXT("suv"), TEXT("bigsuv"), TEXT("boxer"), TEXT("minitruck"), TEXT("pickup"), TEXT("offroad"), TEXT("crewcab"), TEXT("step") })
		if (const TSharedPtr<FJsonObject> D = ADHCar::Data(K)) { double W = 0.; D->GetObjectField(TEXT("spec"))->TryGetNumberField(TEXT("parked"), W); if (W > 0.) A.Add({ K, int32(W), LongOf(K) }); }
	int32 Sum = 0; for (const FOne& O : A) if (O.L <= Longest) Sum += O.W; if (!Sum) return TEXT("sedan"); int32 N = Pick % Sum; for (const FOne& O : A) if (O.L <= Longest && (N -= O.W) < 0) return O.K; return TEXT("sedan");
}
static bool bThrough = false; // a car that only drives by
ADHCar* ADHCity::Spawn(const FString& Kind, const FVector2D& At, const FVector2D& Way, bool bLaw, FLinearColor Colour)
{
	if (!bParking) for (auto It = Stand.CreateIterator(); It; ++It) if (ADHCar* O = It.Value().Get()) if (!O->bStolen && !O->bPlayer && !O->bHitched && !O->Net && !O->bKeep && (InWay(O, FVector(At.X * 100., At.Y * 100., 0.), FVector(Way.X, Way.Y, 0.), LongOf(Kind)) || (!bThrough && FVector::Dist2D(O->GetActorLocation(), FVector(At.X * 100., At.Y * 100., 0.)) < 900. && Nick() && FVector::Dist2D(O->GetActorLocation(), Nick()->Where()) > 6000.))) { Gone.Add(It.Key(), GetWorld()->GetTimeSeconds()); O->Destroy(); It.RemoveCurrent(); } // somebody else was parked there
	ADHCar* C = GetWorld()->SpawnActorDeferred<ADHCar>(ADHBike::Is(Kind) ? ADHBike::StaticClass() : ADHCar::StaticClass(), FTransform(FVector(At.X * 100., At.Y * 100., 80.))); C->Configure(Kind, Colour, FMath::FRandRange(.05f, .8f), FMath::FRandRange(.3f, 1.f), bLaw); C->FinishSpawning(FTransform(FVector(At.X * 100., At.Y * 100., 80.))); C->Place(FVector(At.X * 100., At.Y * 100., 4.), FVector(Way.X, Way.Y, 0.)); return C;
}
bool ADHCity::AddDriver(bool bLaw, double Near, double Far)
{
	ADHNick* N = Nick(); if (!N) return false; const FVector2D Me = Flat(N->Where());
	for (int32 I = 0; I < 14; I++)
	{
		FVector2D P = Me + FVector2D(FMath::FRandRange(-Far, Far), FMath::FRandRange(-Far, Far)), H; if (FMath::RandBool()) { P.Y = CZ + PZ * FMath::RoundToDouble((P.Y - CZ) / PZ); H = FVector2D(FMath::RandBool() ? 1. : -1., 0.); if (FMath::Abs(P.X - CX - PX * FMath::RoundToDouble((P.X - CX) / PX)) < 18.) continue; } else { P.X = CX + PX * FMath::RoundToDouble((P.X - CX) / PX); H = FVector2D(0., FMath::RandBool() ? 1. : -1.); if (FMath::Abs(P.Y - CZ - PZ * FMath::RoundToDouble((P.Y - CZ) / PZ)) < 18.) continue; }
		if (!Inside(P)) continue; if (ADHTown* T = ADHTown::Get(this)) if (!T->Loaded(FVector(P.X * 100., P.Y * 100., 0.))) continue;
		P = Lane(P, H); if (UDHNet* Nt = UDHNet::Get(this)) if (!Nt->Mine(FVector(P.X * 100., P.Y * 100., 80.))) continue; const double D = (P - Me).Size(); if (D < Near || D > Far || !Hidden(FVector(P.X * 100., P.Y * 100., 80.), Near)) continue; bool bFree = true; for (TActorIterator<ADHCar> It(GetWorld()); It && bFree; ++It) { const FVector2D O = Flat(It->GetActorLocation()) - P; bFree = !(FMath::Abs(O | H) < 9. && FMath::Abs(O | Rt(H)) < 2.2); } if (!bFree) continue;
		bThrough = true; ADHCar* C = Spawn(bLaw ? TEXT("interceptor") : Kinds[FMath::RandRange(0, int32(UE_ARRAY_COUNT(Kinds)) - 1)], P, H, bLaw, bLaw ? FLinearColor(.45f, .46f, .47f) : Colours[FMath::RandRange(0, int32(UE_ARRAY_COUNT(Colours)) - 1)] * FMath::FRandRange(.7f, 1.4f)); bThrough = false;
		FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; ADHPerson* O = GetWorld()->SpawnActor<ADHPerson>(C->GetActorLocation(), FRotator::ZeroRotator, S); O->Setup(Looks++, bLaw); O->Sit(C); FDHDriver& Q = Drivers.AddDefaulted_GetRef(); Q.Car = C; Q.H = H; Q.Cruise = FMath::FRandRange(8., 11.5); Q.bUnit = bLaw; return true;
	}
	return false;
}
void ADHCity::Links(const FIntVector& K, TArray<FIntVector>& Out) const
{
	Out.Add(FIntVector(K.X, K.Y, K.Z ^ 1)); Out.Add(FIntVector(K.X, K.Y, K.Z ^ 2)); Out.Add(FIntVector(K.X + (K.Z & 1 ? 1 : -1), K.Y, K.Z ^ 1)); Out.Add(FIntVector(K.X, K.Y + (K.Z & 2 ? 1 : -1), K.Z ^ 2)); Out.RemoveAll([](const FIntVector& Q) { const FVector2D P = ADHPerson::Corner(Q); return FMath::Abs(P.X) > ADHTown::EX + 10. || FMath::Abs(P.Y) > ADHTown::EZ + 10.; });
}
void ADHCity::Nearest(ADHPerson* P)
{
	const FVector2D Q = Flat(P->GetActorLocation()); double Best = 1e9; const FIntPoint Q0 = ADHTown::CellOf(P->GetActorLocation()); for (int32 I = Q0.X - 1; I <= Q0.X + 1; I++) for (int32 J = Q0.Y - 1; J <= Q0.Y + 1; J++) for (int32 C = 0; C < 4; C++) { const FIntVector K(I, J, C); const FVector2D A = ADHPerson::Corner(K); TArray<FIntVector> L; Links(K, L); for (const FIntVector& T : L) { if (T.X != K.X || T.Y != K.Y) continue; const FVector2D B = ADHPerson::Corner(T), D = B - A; const double S = FMath::Clamp(((Q - A) | D) / D.SizeSquared(), 0., 1.), G = (A + D * S - Q).Size(); if (G < Best) { Best = G; P->From = K; P->To = T; } } }
}
void ADHCity::AddPerson(double Near, double Far)
{
	ADHNick* N = Nick(); if (!N) return; const FVector2D Me = Flat(N->Where());
	for (int32 I = 0; I < 14; I++)
	{
		const FIntPoint Q0 = ADHTown::CellOf(N->Where()); const FIntVector A(Q0.X + FMath::RandRange(-1, 1), Q0.Y + FMath::RandRange(-1, 1), FMath::RandRange(0, 3)); const FVector2D PA = ADHPerson::Corner(A); if (FMath::Abs(PA.X) > ADHTown::EX + 10. || FMath::Abs(PA.Y) > ADHTown::EZ + 10.) continue; if (ADHTown* T = ADHTown::Get(this)) if (!T->Loaded(FVector(PA.X * 100., PA.Y * 100., 0.))) continue; TArray<FIntVector> L; Links(A, L); L.RemoveAll([&](const FIntVector& K) { return K.X != A.X || K.Y != A.Y; }); if (!L.Num()) continue; const FIntVector B = L[FMath::RandRange(0, L.Num() - 1)];
		const FVector2D P = FMath::Lerp(PA, ADHPerson::Corner(B), FMath::FRandRange(.05, .95)); const double D = (P - Me).Size(); const FVector W(P.X * 100., P.Y * 100., 112.); if (D < Near || D > Far || !Hidden(W, Near)) continue; if (UDHNet* Nt = UDHNet::Get(this)) if (!Nt->Mine(W)) continue; FHitResult H; if (GetWorld()->OverlapAnyTestByObjectType(W, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeCapsule(26.f, 78.f))) continue;
		FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; ADHPerson* O = GetWorld()->SpawnActor<ADHPerson>(W, FRotator(0., FMath::RadiansToDegrees(FMath::Atan2(ADHPerson::Corner(B).Y - P.Y, ADHPerson::Corner(B).X - P.X)), 0.), S); O->Setup(Looks++, false); O->From = A; O->To = B; People.Add(O); return;
	}
}
void ADHCity::Remove(ADHCar* C) { if (!C) return; if (C->Sitter) C->Sitter->Destroy(); C->Destroy(); }

int32 ADHCity::HangAbout(bool bFirst)
{
	static TMap<int32, TArray<TPair<FVector, FVector>>> Where; if (!Where.Num())
	{
		FString T; TSharedPtr<FJsonObject> B; Where.Add(-1); if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Data/people.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), B) && B)
			for (const auto& K : B->Values) { auto& L = Where.Add(FCString::Atoi(*FString(K.Key))); for (const auto& V : K.Value->AsArray()) { const auto& A = V->AsArray(); auto N = [&](int32 I) { return A[I]->AsNumber() * 100.; }; L.Emplace(FVector(N(0), N(2), N(1)), FVector(N(3), N(4), N(1))); } }
	}
	ADHNick* Nk = Nick(); const ADHTown* T = ADHTown::Get(this); if (!Nk || !T) return 0; const FVector Me = Nk->Where(); int32 Num = 0; for (auto It = Posts.CreateIterator(); It; ++It) if (It.Value().Key.IsValid()) Num++; else if (FVector::Dist2D(It.Value().Value, Me) > 9500.) It.RemoveCurrent();
	if (Me.Z < -300.) return Num; const UDHState* St = UDHState::Get(this); static const int32 Mx[] = { 5, 9, 12 }; const int32 Most = Mx[FMath::Clamp(St ? St->Quality : 1, 0, 2)]; const FIntPoint C = ADHTown::CellOf(Me); UDHNet* Nt = UDHNet::Get(this);
	for (int32 X = C.X - 1; X <= C.X + 1; X++) for (int32 Y = C.Y - 1; Y <= C.Y + 1; Y++)
	{
		if (FIntPoint(X, Y) == FIntPoint(0, 0) || FMath::Abs(X) > ADHTown::Edge || FMath::Abs(Y) > ADHTown::Edge) continue; const auto* L = Where.Find(ADHTown::KindAt(FIntPoint(X, Y))); if (!L) continue; const FTransform F = T->Frame(FIntPoint(X, Y));
		for (int32 I = 0; I < L->Num() && Num < Most; I++)
		{
			const FIntVector K(X, Y, I); if (Posts.Contains(K)) continue; const FVector P = F.TransformPosition((*L)[I].Key); const double D = FVector::Dist2D(P, Me); if (D > 7200. || (!bFirst && !Hidden(P, 45.)) || !T->Loaded(P) || (Nt && !Nt->Mine(P))) continue; const FVector To = F.TransformPosition((*L)[I].Value) - P;
			ADHPerson* O = ADHPerson::Make(this, P + FVector(0, 0, 5.), float(To.Rotation().Yaw), Looks++); if (!O) continue; O->bKeep = false; O->Mood = ADHPerson::Wait; Posts.Add(K, { O, P }); Num++;
		}
	}
	return Num;
}
int32 ADHCity::Walkers() const { int32 Num = 0; for (const TObjectPtr<ADHPerson>& P : People) if (IsValid(P) && !P->bKeep && !P->bCop && !P->IsHidden() && P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed && P->Mood != ADHPerson::Ride) Num++; for (const auto& K : Posts) if (K.Value.Key.IsValid()) Num--; return FMath::Max(0, Num); }
void ADHCity::Tick(float Dt)
{
	Super::Tick(Dt); if (ADHTown* T = ADHTown::Get(this)) if (!T->Ready() && Clock == 0.) return; const bool bFirst = Clock == 0.; Clock += Dt; ADHNick* N = Nick(); if (!N) return; MessageFor -= Dt; Bolt = FMath::Max(0.f, Bolt - Dt * 1.8f); const FVector Me = N->Where();
	if (ADHTown* T = ADHTown::Get(this)) for (int32 I = 0; I < T->Lamps.Num(); I++) if (T->Lamps[I]) T->Lamps[I]->SetScalarParameterValue(TEXT("energy"), Signal(I < 3) == I % 3 ? 9.f : .02f);
	if (bFirst && !Truck) { Truck = Spawn(TEXT("tow"), FVector2D(18., -17.), FVector2D(.12, -1.), false, FLinearColor(.0194f, .0023f, .0012f)); /* dark red over cream, as it always was */ Truck->bStolen = false; }
	if (bFirst) { if (Cars > 0 && !ADHStory::Get(this)) GetWorld()->SpawnActor<ADHStory>(); }
	Parked(bFirst);
	{ const UDHState* Sq = UDHState::Get(this); const int32 Ql = FMath::Clamp(Sq ? Sq->Quality : 1, 0, 2); static const int32 Cr[] = { 10, 17, 24 }, Fk[] = { 18, 30, 40 }; if (!bOwnCars) Cars = Cr[Ql]; if (!bOwnFolk) Folk = Fk[Ql]; }
	if (bFirst) { for (int32 I = 0; I < Cars; I++) AddDriver(false, 22., 190.); for (int32 I = 0; I < Folk; I++) AddPerson(6., 90.); }
	Tidy -= Dt; if (Tidy <= 0.f)
	{
		Tidy = .35f; Drivers.RemoveAll([](const FDHDriver& D) { return !D.Car.IsValid(); }); People.RemoveAll([](const TObjectPtr<ADHPerson>& P) { return !IsValid(P); }); int32 Moving = 0;
		for (int32 I = Drivers.Num() - 1; I >= 0; I--) { FDHDriver& D = Drivers[I]; ADHCar* C = D.Car.Get(); const double G = FVector::Dist2D(C->GetActorLocation(), Me) * .01; if (C->bPlayer || C->bHitched || C->bStolen) { Drivers.RemoveAt(I); continue; } if (D.bKeep) continue; const bool bOver = C->GetActorUpVector().Z < .3 || C->GetActorLocation().Z < -200.; if ((G > 215. || (D.Lost > 30.f || bOver) && G > 45. && Hidden(C->GetActorLocation(), 45.)) && !(D.bUnit && !C->Sitter)) { if (UDHNet* Nt = UDHNet::Get(this)) if (!bOver && Nt->Give(C)) { if (Drivers.IsValidIndex(I) && Drivers[I].Car == C) Drivers.RemoveAt(I); continue; } Remove(C); Drivers.RemoveAt(I); continue; } if (!D.bUnit) Moving++; }
		HangAbout(false); int32 Crowd = Walkers(); if (UDHNet* Nt = UDHNet::Get(this)) for (const auto& K : Nt->Ents) if (K.Value.Owner != Nt->Id() && K.Value.Actor.IsValid() && FVector::Dist2D(K.Value.At, Me) < 15000.) { if (K.Value.Type == 0 && (K.Value.Flags & 8)) Moving++; else if (K.Value.Type == 1) Crowd++; }
		for (int32 I = 0; I < 2 && Moving < Cars; I++, Moving++) AddDriver(false, 62., 190.);
		for (int32 I = People.Num() - 1; I >= 0; I--) { ADHPerson* P = People[I]; if (P->bKeep || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed || P->Mood == ADHPerson::Ride) continue; const FVector At = P->Mood == ADHPerson::Down ? P->GetMesh()->GetComponentLocation() : P->GetActorLocation(); if (FVector::Dist2D(At, Me) > 10500. || At.Z < -300. || (P->DownFor > 25.f && Hidden(At, 20.))) { if (UDHNet* Nt = UDHNet::Get(this)) if (At.Z > -300. && P->DownFor < 25.f && Nt->Give(P)) continue; P->Destroy(); People.RemoveAt(I); } }
		for (int32 I = 0; I < 3 && Crowd < Folk; I++, Crowd++) AddPerson(38., 95.);
	}
	for (int32 I = 0; I < Drivers.Num(); I++) { FDHDriver D = Drivers[I]; Drive(D, Dt); if (Drivers.IsValidIndex(I) && Drivers[I].Car == D.Car) Drivers[I] = D; }
	Law(Dt);
}

/** Cars at the kerb: each parking place either has one tonight or not, and it stands there whenever somebody comes by. */
void ADHCity::Parked(bool bAll)
{
	ADHTown* T = ADHTown::Get(this); ADHNick* N = Nick(); if (!T || !N) return; const FVector Me = N->Where(); const FIntPoint C = ADHTown::CellOf(Me);
	if (C != ParkCell || bAll) { ParkCell = C; Spots.Reset(); for (int32 X = -1; X <= 1; X++) for (int32 Y = -2; Y <= 2; Y++) { const FIntPoint K = C + FIntPoint(X, Y); TArray<FTransform> A; T->Parks(K, A); for (int32 I = 0; I < A.Num(); I++) { const uint32 H = HashCombine(HashCombine(GetTypeHash(K.X * 131 + K.Y), GetTypeHash(I * 7919)), GetTypeHash(Night)); if (H % 100 < 90) Spots.Add({ A[I], H }); }
		for (int32 I = 0; I < 3; I++) // motorcycles: on the sidewalk by the curb, nose to the road
		{
			FRandomStream R(HashCombine(GetTypeHash(K.X * 977 + K.Y * 31 + I), GetTypeHash(Night * 53 + 7))); if (R.FRand() < .42f) continue; const double Sd = R.FRand() < .5f ? 1. : -1., Al = R.FRandRange(-46.f, 46.f); const bool bLong = R.FRand() < .6f; const FVector2D Q(K.X * PX + (bLong ? Al : Sd * 59.), K.Y * PZ + (bLong ? Sd * 33. : FMath::Clamp(Al * .5, -24., 24.))); if (!Inside(Q)) continue;
			const FVector2D W = bLong ? FVector2D(0., Sd) : FVector2D(Sd, 0.); const uint32 H = HashCombine(HashCombine(GetTypeHash(K.X * 131 + K.Y), GetTypeHash(I * 7919 + 5)), GetTypeHash(Night)); const int32 Pk = R.RandRange(0, 22); BikeAt.Add(H, Pk < 9 ? TEXT("scooter") : Pk < 16 ? TEXT("courier") : Pk < 20 ? TEXT("cruiser") : TEXT("sport")); Spots.Add({ FTransform(FRotator(0., FMath::RadiansToDegrees(FMath::Atan2(W.Y, W.X)) + 90. + R.FRandRange(-28.f, 28.f), 0.), FVector(Q.X, Q.Y, .16) * 100.), H });
		} } }
	if (bAll || ++Swept > 90) { Swept = 0; for (auto It = Stand.CreateIterator(); It; ++It) { ADHCar* V = It.Value().Get(); if (!V) { It.RemoveCurrent(); continue; } if (V->bStolen || V->bPlayer || V->bHitched || V->bPuppet || V->Net) { Gone.Add(It.Key(), GetWorld()->GetTimeSeconds()); It.RemoveCurrent(); } else if (FVector::Dist2D(V->GetActorLocation(), Me) > 13500.) { V->Destroy(); It.RemoveCurrent(); } } } // also those of blocks he has left behind
	const int32 Turns = bAll ? Spots.Num() : FMath::Min(80, Spots.Num()); /* a look at a place costs next to nothing, and one car a frame is put down */ const double Now = FPlatformTime::Seconds(); for (int32 I = 0; I < Turns && Spots.Num(); I++)
	{
		const TPair<FTransform, uint32>& S = Spots[ParkAt++ % Spots.Num()]; const FVector P = S.Key.GetLocation(); const uint32 Id = S.Value; const double D = FVector::Dist2D(P, Me); TWeakObjectPtr<ADHCar>* Was = Stand.Find(Id);
		if (Was && Was->IsValid()) { ADHCar* V = Was->Get(); if (V->bStolen || V->bPlayer || V->bHitched || V->bPuppet || V->Net) { Gone.Add(Id, GetWorld()->GetTimeSeconds()); Stand.Remove(Id); } else if (D > 13500. && FVector::Dist2D(V->GetActorLocation(), Me) > 12000.) { V->Destroy(); Stand.Remove(Id); } continue; }
		const double* Gn = Gone.Find(Id); UDHNet* Nt = UDHNet::Get(this); const bool bAgain = Gn && !(Nt && Nt->bOn) && GetWorld()->GetTimeSeconds() - *Gn > 900.; // a quarter of an hour later somebody else has parked there
		if ((Gn && !bAgain) || D > 11500. || (D < 7000. && !bAll && !Hidden(P, 25.)) || FVector::Dist2D(P, FVector(1800., -3700., 0.)) < 900.) continue; const FVector F = -S.Key.GetUnitAxis(EAxis::Y); const FString* Bk = BikeAt.Find(Id); const uint32 Pick = bAgain ? HashCombine(Id, GetTypeHash(int32(GetWorld()->GetTimeSeconds()))) : Id; const FString Kd = Bk ? FString() : Common(Pick >> 8, P.Z > 10. ? 5.6 : 99.); const double Lg = Bk ? 2.4 : LongOf(Kd);
		bool bFree = true; for (TActorIterator<ADHCar> It(GetWorld()); It && bFree; ++It) bFree = Bk ? FVector::DistSquared2D(It->GetActorLocation(), P) > 300. * 300. : !InWay(*It, P, F, Lg) && ((It->StoryId.IsEmpty() && !It->bKeep) || FVector::DistSquared2D(It->GetActorLocation(), P) > 900. * 900.); if (!bFree) continue;
		if (bAgain) { Gone.Remove(Id); for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (It->ParkId == Id) It->ParkId = 0; }
		if (Bk) // never into a hydrant or a stoop
		{
			FHitResult Hb; const FCollisionObjectQueryParams Ws(ECC_WorldStatic); if (!T->Loaded(P) || !GetWorld()->LineTraceSingleByObjectType(Hb, P + FVector(0, 0, 120.), P - FVector(0, 0, 60.), Ws) || Hb.ImpactPoint.Z > 40. || GetWorld()->OverlapAnyTestByObjectType(Hb.ImpactPoint + FVector(0, 0, 75.), F.ToOrientationQuat(), Ws, FCollisionShape::MakeBox(FVector(120., 52., 42.)))) { if (T->Loaded(P)) Gone.Add(Id, GetWorld()->GetTimeSeconds()); continue; }
			bParking = true; ADHCar* V = Spawn(*Bk, FVector2D(P.X, P.Y) * .01, FVector2D(F.X, F.Y), false, ADHBike::PaintOf(*Bk, Id >> 9)); bParking = false; V->Place(Hb.ImpactPoint + FVector(0, 0, 3.), F); V->ParkId = Id; V->ParkedAt = V->GetActorLocation(); Stand.Add(Id, V); if (!bAll) return; continue;
		}
		bParking = true; ADHCar* V = Spawn(Kd, FVector2D(P.X, P.Y) * .01, FVector2D(F.X, F.Y), false, Colours[(Pick >> 14) % UE_ARRAY_COUNT(Colours)]); bParking = false; V->ParkId = Id; V->ParkedAt = V->GetActorLocation(); Stand.Add(Id, V); if (!bAll) return;
	}
	(void)Now;
}

ADHCar* ADHCity::Stood(uint32 Id) { for (auto It = Stand.CreateIterator(); It; ++It) if ((It.Key() & 0x3FFFFFFFu) == Id) { ADHCar* V = It.Value().Get(); Gone.Add(It.Key(), GetWorld()->GetTimeSeconds()); It.RemoveCurrent(); return V; } for (const auto& S : Spots) if ((S.Value & 0x3FFFFFFFu) == Id) Gone.Add(S.Value, GetWorld()->GetTimeSeconds()); return nullptr; }
int32 ADHCity::Cash() const { const UDHState* S = UDHState::Get(this); return S ? S->Cash : 0; }
// ---- the law ---------------------------------------------------------------------------------------------------------
bool ADHCity::Sees(const FVector& From, double Reach) const { ADHNick* N = Nick(); if (!N) return false; const FVector P = N->Where() + FVector(0, 0, 50.); if (FVector::Dist(From, P) > Reach * 100.) return false; FHitResult H; return !GetWorld()->LineTraceSingleByObjectType(H, From + FVector(0, 0, 70.), P, FCollisionObjectQueryParams(ECC_WorldStatic)); }

void ADHCity::Crime(float Much, const FVector& Where, const FString& Say)
{ if (const UDHSport* Sp = UDHSport::Get(this)) if (Sp->Riding()) return;
	if (const ADHDeep* Dp = ADHDeep::Get(this)) if (Dp->Under(Where)) return; /* nobody down there calls anybody */ if (ADHBadge* Bg = ADHBadge::Get(this)) if (Bg->Covers(Much)) return; bool bLaw = false, bFolk = false; auto Clear = [&](const FVector& E) { FHitResult H; return !GetWorld()->LineTraceSingleByObjectType(H, E + FVector(0, 0, 60.), Where + FVector(0, 0, 80.), FCollisionObjectQueryParams(ECC_WorldStatic)); };
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { if (It->Mood == ADHPerson::Down) continue; const double D = FVector::Dist(It->GetActorLocation(), Where) * .01; if (D < (It->bCop ? 45. : 28.) && Clear(It->GetActorLocation())) { (It->bCop ? bLaw : bFolk) = true; if (!It->bCop && Much > .6f && D < 16.) It->Scare(Where, 6.f); } }
	if (Much > .6f) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Frighten(Where); if (!bLaw && !bFolk) { if (Wanted == 0) Tell(TEXT("Nobody saw that")); return; }
	Heat = FMath::Clamp(FMath::Max(Heat + Much, bLaw ? .8f : 0.f), 0.f, 3.2f); Unseen = 0.f; LastSeen = Where; Tell(bLaw ? TEXT("The police saw that") : Say);
}
void ADHCity::Struck(ADHPerson* P, ADHCar* By, float Speed) { UE_LOG(LogTemp, Display, TEXT("STRUCK %s at %.1f by %s"), P->bCop ? TEXT("officer") : TEXT("person"), Speed, By->bPlayer ? TEXT("Nick") : TEXT("traffic")); if (By->bPlayer) Crime(P->bCop ? 1.6f : Speed > 11.f ? 1.4f : .9f, P->GetActorLocation(), TEXT("They saw you run somebody down")); }
void ADHCity::Crashed(ADHCar* C, float Hard)
{
	UDHSport* Sp = UDHSport::Get(this); if (Sp) Sp->Hit(C, Hard); const bool bGame = Sp && Sp->Riding();
	static const TCHAR* S[] = { TEXT("crash_0"), TEXT("crash_1"), TEXT("crash_3") }; Sound(S[FMath::RandRange(0, 2)], C->GetActorLocation(), FMath::Clamp(Hard * .12f, .2f, 1.f)); ADHNick* N = Nick(); if (bGame || !N || !N->Car || FVector::Dist2D(N->Car->GetActorLocation(), C->GetActorLocation()) > 800.) return;
	for (FDHDriver& D : Drivers) if (D.Car == C && !D.bUnit) D.Panic = 6.f; else if (D.Car == C && Hard > 4.f && Wanted == 0) Crime(.6f, C->GetActorLocation(), TEXT("You hit a police car"));
}
void ADHCity::Took(ADHCar* C) { Crime(.7f, C->GetActorLocation(), TEXT("They're calling the police")); }
void ADHCity::Mount(ADHCar* C) { for (FDHDriver& D : Drivers) if (D.Car == C) { D.Path.Reset(); D.Stuck = D.Bail = 0.f; const FVector F = C->GetActorForwardVector(); D.H = FMath::Abs(F.X) > FMath::Abs(F.Y) ? FVector2D(FMath::Sign(F.X), 0) : FVector2D(0, FMath::Sign(F.Y)); D.Planned = FVector2D(1e9, 0); } }
void ADHCity::Grabbing(float Dt) { Caught += Dt * 2.f; }
void ADHCity::Dropped(ADHCar* C)
{
	if ((Flat(C->GetActorLocation()) - Yard).Size() > 13. || C->bPaid) return; C->bPaid = true; const int32 P = C->bPolice ? C->Pay * 2 : C->Pay; Delivered++; if (UDHState* St = UDHState::Get(this)) { ADHStory* Sy = ADHStory::Get(this); if (C->bKeep || (Sy && Sy->Night > 0)) return; St->Earn(P); } Tell(FString::Printf(TEXT("Kessler pays you $%d"), P), 6.f);
}
void ADHCity::Law(float Dt)
{
	ADHNick* N = Nick(); Look -= Dt; Unseen += Dt; const int32 Was = Wanted; const ADHDeep* Dp = ADHDeep::Get(this); const bool bDeep = Dp && Dp->Under(N->Where());
	if (Look <= 0.f) { Look = .2f; bSeen = false; const double Far = Wanted ? (N->Car && !N->Car->bLightsOn ? 27. : 44.) : 30.; for (TActorIterator<ADHPerson> It(GetWorld()); It && !bSeen; ++It) bSeen = It->bCop && It->Mood != ADHPerson::Down && (!bDeep || It->GetActorLocation().Z < -300.) && Sees(It->GetActorLocation(), Far); if (bSeen && Wanted) { LastSeen = N->Where(); Unseen = 0.f; } }
	if (Wanted == 0 || Unseen > (bDeep ? 3.f : 12.f)) Heat = FMath::Max(0.f, Heat - Dt * (Wanted ? bDeep ? .3f : .135f : .02f)); if (Wanted > 0 && Heat < .45f) Heat = 0.f; Wanted = Heat >= 2.4f ? 3 : Heat >= 1.4f ? 2 : Heat >= .45f ? 1 : 0; if (Was > 0 && Wanted == 0) Tell(TEXT("You lost them"));
	Caught = FMath::Max(0.f, Caught - Dt); if (Caught > 1.5f && Fade <= 0.f) { Fade = 4.f;  bHospital = false; } if (Fade > 0.f) { const float F = Fade; Fade -= Dt; if (F > 2.f && Fade <= 2.f) Busted(false); }
	Dispatch -= Dt; if (Dispatch <= 0.f)
	{
		Dispatch = 2.5f; int32 Units = 0; for (FDHDriver& D : Drivers) if (D.bUnit) Units++;
		if (Units < Wanted + 1 && Wanted > 0) { if (AddDriver(true, 55., 130.)) Dispatch = 8.f; } else if (Wanted == 0 && Units == 0 && Clock > 20. && FMath::FRand() < .12f) AddDriver(true, 80., 190.);
		if (Wanted == 0) { int32 Keep = 1; for (int32 I = Drivers.Num() - 1; I >= 0; I--) if (Drivers[I].bUnit && Drivers[I].Car.IsValid() && --Keep < 0 && FVector::Dist2D(Drivers[I].Car->GetActorLocation(), N->Where()) > 7000. && Drivers[I].Car->Sitter) { Remove(Drivers[I].Car.Get()); Drivers.RemoveAt(I); } }
		for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bCop && !It->bKeep && !It->bPuppet && It->Mood == ADHPerson::Chase && FVector::Dist2D(It->GetActorLocation(), N->Where()) > 8500.) { if (IsValid(It->Car) && !It->Car->bPlayer && !It->Car->bHitched && !It->Car->Sitter) It->Car->Destroy(); It->Destroy(); }
	}
}
/** A night in the cells: back at the yard, the truck beside him, some money lighter. */
void ADHCity::Busted(bool bHosp)
{
	ADHNick* N = Nick(); UDHState* St = UDHState::Get(this); ADHStory* Sy = ADHStory::Get(this); const bool bHurt = bHospital; bHospital = false; N->Hp = 100.f; if (Sy && Sy->Night > 0 && Sy->Phase == ADHStory::Play) { Heat = 0.f; Wanted = 0; Sy->Lose(bHurt ? TEXT("NICK IS IN THE HOSPITAL") : TEXT("NICK IS IN JAIL")); return; } if (Sy && Sy->Busy()) Sy->Quit(TEXT("The job is off")); bBeaten = bHurt; if (St) { Fined = FMath::RoundToInt(St->Cash * (bHurt ? .10f : .25f)); St->Earn(-Fined); } if (N->Carrying()) N->DropIt(); Heat = 0.f; Wanted = 0; Caught = 0.f; bSeen = false; if (Truck && Truck->Gear && Truck->Gear->Load) Truck->Gear->Release(); if (N->Car) { N->Car->Hull->SetPhysicsLinearVelocity(FVector(0)); N->Car->Speed = 0.f; N->GetOut(true); }
	UDHDanny* Dn = UDHDanny::Get(this); if (Dn) Dn->Over(); if (Dn && Dn->Home(N)) Tell(bHurt ? TEXT("You come to in the bus") : TEXT("They let you go. Back at the bus"), 5.f); else N->SetActorLocation(FVector(1300., -1700., 100.), false, nullptr, ETeleportType::TeleportPhysics); if (Truck && !(Dn && Dn->Base())) { Truck->Hull->SetPhysicsLinearVelocity(FVector(0)); Truck->Hull->SetPhysicsAngularVelocityInRadians(FVector(0)); Truck->Place(FVector(1800., -1700., 5.), FVector(0, -1, 0)); }
	for (int32 I = Drivers.Num() - 1; I >= 0; I--) if (Drivers[I].bUnit) { Remove(Drivers[I].Car.Get()); Drivers.RemoveAt(I); } for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bCop) It->Destroy();
}
