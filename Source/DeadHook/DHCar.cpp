#include "DHCar.h"
#include "DHCity.h"
#include "DHTown.h"
#include "DHPerson.h"
#include "DHTow.h"
#include "DHBus.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

static UStaticMeshComponent* Piece(ADHCar* Car, FName Name, USceneComponent* On)
{
	UStaticMeshComponent* C = Car->CreateDefaultSubobject<UStaticMeshComponent>(Name); C->SetupAttachment(On); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetGenerateOverlapEvents(false); return C;
}

ADHCar::ADHCar()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PrePhysics; AutoPossessAI = EAutoPossessAI::Disabled; SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Hull")); RootComponent = Hull; Hull->SetCollisionProfileName(TEXT("PhysicsActor")); Hull->SetMobility(EComponentMobility::Movable);
	Cabin = CreateDefaultSubobject<UBoxComponent>(TEXT("Cabin")); Cabin->SetupAttachment(Hull); Cabin->SetCollisionProfileName(TEXT("PhysicsActor"));
	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual")); Visual->SetupAttachment(Hull); Visual->SetRelativeRotation(FRotator(0., 90., 0.));
	Body = Piece(this, TEXT("Body"), Visual); Steering = Piece(this, TEXT("Steering"), Visual);
	for (int32 I = 0; I < 4; I++) Wheels.Add(Piece(this, *FString::Printf(TEXT("Wheel%d"), I), Visual));
	for (int32 I = 0; I < 2; I++)
	{
		USpotLightComponent* L = CreateDefaultSubobject<USpotLightComponent>(*FString::Printf(TEXT("Head%d"), I)); L->SetupAttachment(Hull); L->SetIntensityUnits(ELightUnits::Candelas); L->SetLightColor(FLinearColor(1.f, .72f, .40f));
		L->SetOuterConeAngle(36.f); L->SetInnerConeAngle(1.f); L->SetAttenuationRadius(4200.f); L->SetSourceRadius(7.f); L->SetIntensity(480.f); L->SetVolumetricScatteringIntensity(.55f); L->SetCastShadows(I == 0); Heads.Add(L);
	}
	Tail = CreateDefaultSubobject<UPointLightComponent>(TEXT("Tail")); Tail->SetupAttachment(Hull); Tail->SetIntensityUnits(ELightUnits::Candelas); Tail->SetLightColor(FLinearColor(1.f, .03f, .01f)); Tail->SetAttenuationRadius(600.f); Tail->SetCastShadows(false); Tail->SetVolumetricScatteringIntensity(.5f);
}

void ADHCar::OnConstruction(const FTransform& T) { Super::OnConstruction(T); Show(); }

void ADHCar::Show()
{
	Hull->SetBoxExtent(FVector(Size.X * 50. - 3., Size.Y * 98., FMath::Max(10., (Belt - Rock) * 50. - 1.)));
	const double R0 = Roof.X - .35, R1 = Roof.Y + .25; Cabin->SetBoxExtent(FVector((R1 - R0) * 50., Size.Y * 88., (Size.Z - Belt) * 50.)); Cabin->SetRelativeLocation(Spot(FVector(0., (Size.Z + Belt) * .5, (R0 + R1) * .5)));
	Visual->SetRelativeLocation(FVector(0, 0, -HullZ())); Body->SetStaticMesh(BodyMesh); Steering->SetStaticMesh(SteeringMesh);
	Steering->SetRelativeLocationAndRotation(FVector(SteeringAt.X, SteeringAt.Z, SteeringAt.Y) * 100., FQuat(FVector::XAxisVector, .42));
	for (int32 I = 0; I < 4; I++) { Wheels[I]->SetStaticMesh(I > 1 && TwinMesh ? TwinMesh : WheelMesh); }
	for (int32 I = 0; I < 2; I++) { const double S = I ? 1. : -1.; Heads[I]->SetRelativeLocationAndRotation(Spot(FVector(S * FMath::Abs(HeadAt.X) * .92, HeadAt.Y, HeadAt.Z - .12)), FRotator(-3.2, S * 1.7, 0.)); }
	Tail->SetRelativeLocation(Spot(FVector(0., TailAt.Y, Size.X * .5 + .45)));
	const int32 P = Body->GetMaterialIndex(TEXT("paint"));
	if (P >= 0 && BodyMesh) if (UMaterialInstanceDynamic* M = Body->CreateDynamicMaterialInstance(P, BodyMesh->GetMaterial(P))) { M->SetVectorParameterValue(TEXT("col"), Paint); M->SetScalarParameterValue(TEXT("age"), Age); M->SetScalarParameterValue(TEXT("dirt"), Dirt); }
	auto Lamp = [this](FName Slot) { const int32 I = Body->GetMaterialIndex(Slot); return I >= 0 && BodyMesh ? Body->CreateDynamicMaterialInstance(I, BodyMesh->GetMaterial(I)) : nullptr; };
	HeadMat = Lamp(TEXT("lamp_head")); TailMat = Lamp(TEXT("lamp_tail")); BeaconMat = Lamp(TEXT("beacon")); Lamps(0.f); Drive(0.f);
}

void ADHCar::Lamps(float BrakeNow)
{
	if (HeadMat) HeadMat->SetScalarParameterValue(TEXT("glow"), bLightsOn ? 60.f : 0.f);
	const float T = (bLightsOn ? 2.2f : 0.f) + BrakeNow * 12.f; if (TailMat) TailMat->SetScalarParameterValue(TEXT("glow"), T);
	const ADHBus* Bs = bLightsOn ? ADHBus::Get(this) : nullptr; const bool bInside = Bs && Bs->bIn && Bs->Car != this; /* the second one goes through walls: not while somebody sits behind them */
	for (int32 I = 0; I < Heads.Num(); I++) Heads[I]->SetVisibility(bLightsOn && !(I && bInside));
	Tail->SetVisibility(T > .05f); Tail->SetIntensity(T * .45f);
}

void ADHCar::Place(FVector Ground, FVector Forward)
{
	Show(); Forward.Z = 0.; SetActorLocationAndRotation(Ground + FVector(0, 0, HullZ()), Forward.ToOrientationQuat(), false, nullptr, ETeleportType::TeleportPhysics); if (Hull && Hull->IsSimulatingPhysics()) { Hull->SetPhysicsLinearVelocity(FVector::ZeroVector); Hull->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector); } LastV = FVector::ZeroVector; Speed = 0.f;
}

void ADHCar::BeginPlay()
{
	Super::BeginPlay(); Show();
	if (Kind == TEXT("tow")) // the yard's name on the doors
		for (int32 I = 0; I < 6; I++)
		{
			const double S = I % 2 ? 1. : -1.; const int32 L = I / 2; static const TCHAR* Say[] = { TEXT("KESSLER"), TEXT("TOWING & RECOVERY"), TEXT("24 HOURS   555-0148") };
			const FVector P[] = { FVector(S * (Size.Y + .014), 1.27, DriverAt.Z - .08), FVector(S * (Size.Y + .022), 1.09, DriverAt.Z - .08), FVector(S * (Size.Y + .162), 1.125, Axles.Y) };
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); T->SetupAttachment(Hull); T->RegisterComponent(); T->SetText(FText::FromString(Say[L])); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter); T->SetWorldSize(L == 0 ? 21.f : 8.5f); T->SetTextRenderColor(FColor(218, 202, 158));
			T->SetRelativeLocationAndRotation(Spot(P[L]), FRotator(0., S * 90., 0.)); T->SetCastShadow(false);
		}
	UPhysicalMaterial* Slick = NewObject<UPhysicalMaterial>(this); Slick->Friction = .22f; Slick->Restitution = .10f; Hull->SetPhysMaterialOverride(Slick); Cabin->SetPhysMaterialOverride(Slick);
	Hull->SetSimulatePhysics(true); Hull->SetMassOverrideInKg(NAME_None, Mass, true); Hull->SetCenterOfMass(FVector(0., 0., (WheelRadius + .10) * 100. - HullZ())); Hull->SetLinearDamping(.02f); Hull->SetAngularDamping(.25f); Hull->SetNotifyRigidBodyCollision(false);
	if (bPolice) PoliceKit();
	if (Kind == TEXT("tow")) { Gear = NewObject<UDHTow>(this); Gear->RegisterComponent(); }
}

static TSharedPtr<FJsonObject> Book()
{
	static TSharedPtr<FJsonObject> B; if (!B) { FString T; FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Data/cars.json"))); FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), B); } return B;
}

TSharedPtr<FJsonObject> ADHCar::Data(const FString& W) { const TSharedPtr<FJsonObject>* D = nullptr; return Book() && Book()->TryGetObjectField(W, D) ? *D : TSharedPtr<FJsonObject>(); }
USceneComponent* ADHCar::SeatOn() const { return Hull; }
FVector ADHCar::SeatAt(int32 S) const { FVector P = DriverAt; if (S & 1) P.X = -P.X; if (S > 1) P.Z += .95; if (S == 1 && Kind == TEXT("basebus")) P = FVector(.84, 1.015, -1.25); /* the bench in the back */ return Spot(P) + FVector(0., 0., 91. - 48.); }
static TSharedPtr<FJsonObject> Spec(const FString& W) { const TSharedPtr<FJsonObject>* D = nullptr; return Book() && Book()->TryGetObjectField(W, D) ? (*D)->GetObjectField(TEXT("spec")) : nullptr; }
int32 ADHCar::PayOf(const FString& W) { const auto S = Spec(W); double V = 300.; if (S) S->TryGetNumberField(TEXT("pay"), V); return int32(V); }
FString ADHCar::NameOf(const FString& W) { const auto S = Spec(W); FString N = W; if (S) S->TryGetStringField(TEXT("name"), N); return N; }

void ADHCar::Configure(const FString& What, FLinearColor Colour, float HowOld, float HowDirty, bool bLaw)
{
	const TSharedPtr<FJsonObject>* D = nullptr; if (!Book() || !Book()->TryGetObjectField(What, D)) { UE_LOG(LogTemp, Error, TEXT("No car called %s"), *What); return; }
	auto N = [](const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Else = 0.) { double V = Else; O->TryGetNumberField(K, V); return V; }; auto V3 = [](const TArray<TSharedPtr<FJsonValue>>& A) { return FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()); }; const TSharedPtr<FJsonObject>& C = *D;
	Kind = What; Paint = Colour; Age = HowOld; Dirt = HowDirty; bPolice = bLaw; Track = N(C, TEXT("track")); TrackBack = N(C, TEXT("track2"), Track); Dual = N(C, TEXT("dual")); WheelRadius = N(C, TEXT("wheel_radius")); Size = FVector(N(C, TEXT("length")), N(C, TEXT("half_width")), N(C, TEXT("height"))); Belt = N(C, TEXT("belt")); Rock = N(C, TEXT("rock"));
	const auto& Ax = C->GetArrayField(TEXT("axles")); Axles = FVector2D(Ax[0]->AsNumber(), Ax[1]->AsNumber()); const auto& Rf = C->GetArrayField(TEXT("roof")); Roof = FVector2D(Rf[0]->AsNumber(), Rf[1]->AsNumber()); SteeringAt = V3(C->GetArrayField(TEXT("steering"))); DriverAt = V3(C->GetArrayField(TEXT("driver")));
	const auto L = C->GetObjectField(TEXT("lamps")); HeadAt = V3(L->GetArrayField(TEXT("head")).Last()->AsArray()); TailAt = V3(L->GetArrayField(TEXT("tail"))[0]->AsArray()); const auto S = C->GetObjectField(TEXT("spec")); Mass = N(S, TEXT("kg"), 1600.); Push = N(S, TEXT("push"), 11000.); Top = N(S, TEXT("top"), 55.); Pay = int32(N(S, TEXT("pay"), 300.)); S->TryGetStringField(TEXT("name"), Title); if (What != TEXT("tow")) Toughness = Mass > 5000.f ? 2.f : 1.f;
	auto M = [&](const TCHAR* P) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Cars/%s_%s.%s_%s"), *What, P, *What, P), nullptr, LOAD_NoWarn | LOAD_Quiet); }; BodyMesh = M(TEXT("body")); SteeringMesh = M(TEXT("steering")); WheelMesh = M(TEXT("wheel")); TwinMesh = Dual > 0.f ? M(TEXT("wheel2")) : nullptr; Show();
}

void ADHCar::PoliceKit()
{
	UStaticMesh* Box = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); UMaterialInterface* Lamp = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_lamp_head.P_lamp_head")); UMaterialInterface* Dark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_trim.P_trim")); const double Z = (Roof.X + Roof.Y) * .5 - .1;
	auto Put = [&](FVector At, FVector Big, UMaterialInterface* Mat) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(Hull); C->RegisterComponent(); C->SetStaticMesh(Box); C->SetMaterial(0, Mat); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetRelativeLocation(Spot(At)); C->SetRelativeScale3D(FVector(Big.Z, Big.X, Big.Y)); return C; };
	Put(FVector(0., Size.Z + .045, Z), FVector(1.24, .05, .30), Dark);
	for (int32 I = 0; I < 2; I++)
	{
		const double S = I ? 1. : -1.; UStaticMeshComponent* C = Put(FVector(S * .35, Size.Z + .12, Z), FVector(.50, .10, .24), Lamp); UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0, Lamp); const FLinearColor Q = I ? FLinearColor(.02f, .08f, 1.f) : FLinearColor(1.f, .012f, .008f); M->SetVectorParameterValue(TEXT("tint"), Q * .5f); M->SetVectorParameterValue(TEXT("glow_color"), Q); BarMats.Add(M);
		UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(Hull); L->RegisterComponent(); L->SetRelativeLocation(Spot(FVector(S * .5, Size.Z + .5, Z))); L->SetIntensityUnits(ELightUnits::Candelas); L->SetLightColor(Q); L->SetAttenuationRadius(1900.f); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(1.f); L->SetVisibility(false); BarLights.Add(L);
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); T->SetupAttachment(Hull); T->RegisterComponent(); T->SetText(FText::FromString(TEXT("POLICE"))); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter); T->SetWorldSize(23.f); T->SetTextRenderColor(FColor(14, 26, 74)); T->SetRelativeLocationAndRotation(Spot(FVector(S * (Size.Y + .012), (Belt + Rock) * .5 + .12, .42)), FRotator(0., S * 90., 0.)); T->SetCastShadow(false);
	}
}

void ADHCar::SetGround(const FVector& G, const FQuat& Q) { SetActorLocationAndRotation(G + Q.RotateVector(FVector(0., 0., HullZ())), Q, false, nullptr, ETeleportType::TeleportPhysics); }
void ADHCar::Freeze(bool bOn) { Hull->SetSimulatePhysics(!bOn); if (!bOn) { Hull->SetMassOverrideInKg(NAME_None, Mass, true); Hull->SetCenterOfMass(FVector(0., 0., (WheelRadius + .10) * 100. - HullZ())); Hull->WakeAllRigidBodies(); Idle = 0; LastV = FVector(0); } }
void ADHCar::SetHitched(bool bOn)
{
	bHitched = bOn; Freeze(bOn); for (UBoxComponent* B : { Hull.Get(), Cabin.Get() }) B->SetCollisionResponseToChannel(ECC_PhysicsBody, bOn ? ECR_Ignore : ECR_Block); Throttle = Brake = Steer = 0.f; bHandbrake = false;
}
void ADHCar::Roll(float Angle, bool bAll, bool bBack) { for (int32 I = 0; I < 4; I++) if (bAll || (I > 1) == bBack) Spin[I] = FMath::Fmod(Spin[I] + Angle, UE_TWO_PI); for (int32 I = 0; I < 4; I++) Comp[I] = .14f; SteerNow = 0.f; Drive(0.f); }
void ADHCar::BeaconGlow(float G) { if (BeaconMat) BeaconMat->SetScalarParameterValue(TEXT("glow"), G); }
void ADHCar::SetSitter(ADHPerson* P) { Sitter = P; bDriven = P != nullptr; if (P) bLightsOn = true; Idle = 0; }

void ADHCar::Sounds(float Dt)
{
	ADHCity* City = ADHCity::Get(this); if (!City) return; const bool bRun = bDriven && !bHitched;
	if (bRun && !Engine) { Engine = City->Loop(Kind == TEXT("tow") ? TEXT("engine_diesel_low") : bPolice || Mass > 1600.f ? TEXT("engine_v8_low") : TEXT("engine_four_low"), Hull, 2600.f); }
	if (Engine) { const float G = FMath::Fmod(FMath::Abs(Speed), 11.f) / 11.f, R = .55f + G * .55f + Throttle * .18f; Engine->SetPitchMultiplier(FMath::FInterpTo(Engine->PitchMultiplier, R, Dt, 5.f)); Engine->SetVolumeMultiplier(FMath::FInterpTo(Engine->VolumeMultiplier, bRun ? (bPlayer ? .42f : .28f) + Throttle * .25f : .001f, Dt, 6.f)); }
	if (bSiren && !Siren) Siren = City->Loop(TEXT("siren_wail"), Hull, 9000.f); if (Siren) Siren->SetVolumeMultiplier(bSiren ? .55f : .001f);
	if (Slip > .3f && bPlayer && !Skid) Skid = City->Loop(TEXT("skid"), Hull, 2600.f); if (Skid) Skid->SetVolumeMultiplier(FMath::FInterpTo(Skid->VolumeMultiplier, FMath::Max(.001f, FMath::Clamp(Slip, 0.f, 1.f) * .5f), Dt, 9.f));
	Slip = FMath::Max(0.f, Slip - Dt * 4.f);
}

void ADHCar::Tick(float Dt)
{
	Super::Tick(Dt); Dt = FMath::Clamp(Dt, .002f, .04f);
	if (bStill) { Clock += Dt; Sounds(Dt); LastV = FVector(0); if (bDriven) Lamps(Brake); return; }
	if (!bHitched) if (ADHTown* T = ADHTown::Get(this)) { const bool bGround = T->Loaded(GetActorLocation()); if (bGround == bAdrift) { bAdrift = !bGround; Freeze(bAdrift); } if (bAdrift) return; } // no street there yet: wait for it
	Clock += Dt; Sounds(Dt);
	if (BarMats.Num() == 2) { const float P = FMath::Fmod(Clock * 2.6f, 1.f); for (int32 I = 0; I < 2; I++) { const bool bLit = bSiren && (I ? P > .5f : P < .5f) && FMath::Fmod(P * 6.f, 1.f) < .62f; BarMats[I]->SetScalarParameterValue(TEXT("glow"), bLit ? 45.f : .15f); BarLights[I]->SetVisibility(bLit); BarLights[I]->SetIntensity(75.f); } }
	if (bHitched) return;
	const FVector V = Hull->GetPhysicsLinearVelocity() * .01; Knock = FMath::Max(0.f, Knock - Dt); if (LastV.SizeSquared() > 1. || V.SizeSquared() > 1.) { const float Hit = (V - LastV).Size(); if (Hit > 2.6f && Knock <= 0.f && Clock > 1.f) { Knock = .6f; Hp = FMath::Max(0.f, Hp - (Hit - 2.f) * (Hit - 2.f) * .55f * FMath::Min(1.f, 1700.f / Mass) / Toughness * Beaten); if (ADHCity* City = ADHCity::Get(this)) City->Crashed(this, Hit); } }
	if (Alarm > 0.f) { const float Was = FMath::Fmod(Alarm, 1.1f); Alarm -= Dt; if (FMath::Fmod(FMath::Max(0.f, Alarm), 1.1f) > Was) if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("horn"), GetActorLocation(), .8f, 1.15f); }
	if (!bDriven && V.SizeSquared() < .0009) Idle++; else Idle = 0;
	if (Idle > 90) { if (Hull->IsAnyRigidBodyAwake()) Hull->PutAllRigidBodiesToSleep(); return; } // parked and settled
	Drive(Dt);
	if (bDriven) Lamps(FMath::Max(Brake, bHandbrake ? .6f : 0.f));
}

float ADHCar::Lock() const { const float Town = FMath::Lerp(1.36f, 1.04f, FMath::SmoothStep(12.f, 27.f, FMath::Abs(Speed))); return FMath::Min(.62f, FMath::Atan(float(FMath::Abs(Axles.Y - Axles.X)) * 11.f * FMath::Lerp(1.f, Town, .8f) / FMath::Max(Speed * Speed, 1.f)) + .055f); }

/** The same tyres and springs as the old game: a ray down at each wheel, spring and damper, then grip shared between turning, driving and braking. */
void ADHCar::Drive(float Dt)
{
	const bool bMove = Dt > 0.f; const FTransform X = Hull->GetComponentTransform(); const FVector Up = X.GetUnitAxis(EAxis::Z), Fwd = X.GetUnitAxis(EAxis::X); const FVector V = bMove ? Hull->GetPhysicsLinearVelocity() * .01 : FVector(0); Speed = V | Fwd;
	const float Town = FMath::Lerp(1.36f, 1.04f, FMath::SmoothStep(12.f, 27.f, FMath::Abs(Speed)));
	const float Lock = this->Lock();
	if (bMove) SteerNow = FMath::FInterpConstantTo(SteerNow, Steer * Lock, Dt, FMath::Sign(Steer) != FMath::Sign(SteerNow) || FMath::Abs(Steer * Lock) < FMath::Abs(SteerNow) ? 3.f : 2.1f);
	const bool bSlip = bHandbrake && FMath::Abs(Steer) > .15f && Speed > 7.f; bool bRev = false; float Drv = 0.f; int32 Ground = 0;
	if (bDriven && Throttle > .01f) Drv = Throttle * Push * FMath::Clamp(1.f - FMath::Abs(Speed) / Top, 0.f, 1.f) * (FMath::Abs(Speed) < 8.f ? 1.25f : 1.f);
	if (bDriven && Brake > .01f && Speed < 1.2f && Throttle < .01f) { Drv = -Brake * Push * .62f * FMath::Clamp(1.f - FMath::Abs(Speed) / 11.f, 0.f, 1.f); bRev = true; }
	const FVector Com = bMove ? Hull->GetCenterOfMass() : X.GetLocation(); FCollisionQueryParams Q(SCENE_QUERY_STAT(DHWheel), false, this);
	for (int32 I = 0; I < 4; I++)
	{
		const double Side = I % 2 == 0 ? -1. : 1.; const FVector Rest(Side * (I < 2 ? Track : TrackBack), WheelRadius + .16, I < 2 ? Axles.X : Axles.Y);
		if (bMove)
		{
			const FVector O = X.TransformPosition(Spot(Rest)); FHitResult H; float C = 0.f;
			if (GetWorld()->LineTraceSingleByObjectType(H, O, O - Up * (WheelRadius + .30) * 100., FCollisionObjectQueryParams(ECC_WorldStatic), Q))
			{
				Ground++; C = FMath::Clamp(.30f - (float(H.Distance) * .01f - WheelRadius), 0.f, .40f); const FVector Pv = Hull->GetPhysicsLinearVelocityAtPoint(O) * .01; const double Rise = Pv | Up;
				const double K = Mass * 9.8 * .25 / .14, D = Mass * (Rise > 0. ? 1.55 : 2.1); double N = FMath::Max(0., K * C - D * .275 * Rise); if (C > .27f) N += Mass * 120. * (C - .27);
				FVector Wf = Fwd.RotateAngleAxis(FMath::RadiansToDegrees(I < 2 ? SteerNow : 0.f), Up); const FVector Nn = H.ImpactNormal; Wf = (Wf - Nn * (Wf | Nn)).GetSafeNormal(); const FVector Rt = Nn ^ Wf; const double Vl = Pv | Rt, Vf = Pv | Wf;
				double Mu = (I < 2 ? 1.10 : 1.04 * 1.18) + FMath::Min(FMath::Abs(Speed) * .007, .28); Mu *= FMath::Lerp(1.f, Town, FMath::Clamp(FMath::Abs(SteerNow) * 7.f, 0.f, 1.f));
				double Fl = -Vl * Mass * .25 / Dt * .32, Ff = Drv * (I >= 2 ? .33 : .17), Bk = (bRev ? Throttle : Brake) + (FMath::Abs(Throttle) > .01f ? 0. : .05), Bf = Bk * Stopping * Mass * 9.8 * .30 * (I < 2 ? 1.15 : .75);
				if (bSlip && I >= 2) { Bf = Mass * 9.8 * .34; Mu *= .5; } else if (bHandbrake) Bf = FMath::Max(Bf, FMath::Min(Mass * 9.8 * .32, Mu * N * .85));
				if (!bDriven) Bf = FMath::Max(Bf, Mass * 1.6);
				Ff -= FMath::Clamp(Vf * Mass * .25 / Dt * .5, -Bf, Bf); const double Tot = FMath::Sqrt(Fl * Fl + Ff * Ff), Mx = Mu * N;
				if (Tot > Mx * 1.25 && FMath::Abs(Speed) > 3.f) Slip = FMath::Min(1.f, Slip + Dt * 12.f); if (Tot > Mx && Tot > 0.) { const double Over = FMath::Clamp((Tot / FMath::Max(Mx, 1.) - 1.) * .5, 0., 1.), S = Mx * FMath::Lerp(1., .78, Over) / Tot; Fl *= S; Ff *= S; }
				Hull->AddForceAtLocation(Up * N * 100., O); Hull->AddForceAtLocation((Rt * Fl + Wf * Ff) * 100., H.ImpactPoint + Up * 16.); Turn[I] = bSlip && I >= 2 ? 0.f : float(Vf) / WheelRadius;
			}
			else Turn[I] *= .99f;
			Spin[I] = FMath::Fmod(Spin[I] + Turn[I] * Dt, UE_TWO_PI); Comp[I] = FMath::Lerp(Comp[I], C, FMath::Min(1.f, Dt * 25.f));
		}
		const FVector At(Rest.X + (I > 1 && TwinMesh ? Dual * .5 * Side : 0.), Rest.Z, WheelRadius + FMath::Clamp(Comp[I] - .14f, -.12f, .10f));
		Wheels[I]->SetRelativeLocationAndRotation(At * 100., FQuat(FVector::ZAxisVector, I < 2 ? SteerNow : 0.f) * FQuat(FVector::XAxisVector, Spin[I]) * FQuat(FVector::ZAxisVector, Side > 0. ? 0. : UE_DOUBLE_PI));
	}
	if (!bMove) return;
	const FVector Flat(V.X, V.Y, 0.), Old(LastV.X, LastV.Y, 0.); const double Sp = Flat.Size(); auto Angle = [](const FVector& A, const FVector& B) { return FMath::Atan2(A.X * B.Y - A.Y * B.X, A.X * B.X + A.Y * B.Y); };
	if (Sp > 6. && Old.Size() > 3. && Ground > 1 && !bSlip) // the tail stays behind the nose: it turns as fast as its path does
	{
		Path = FMath::Lerp(Path, float(Angle(Old, Flat)) / Dt, .25f); const double Beta = Angle(FVector(Fwd.X, Fwd.Y, 0.), Flat); const double Rate = Path + FMath::Clamp(Beta * 3., -1.6, 1.6), Off = Rate - Hull->GetPhysicsAngularVelocityInRadians().Z, W = FMath::SmoothStep(.05, .16, FMath::Abs(Beta)) * FMath::SmoothStep(6., 14., double(Speed));
		if (FMath::Abs(Beta) < 1.3) Hull->AddTorqueInRadians(Up * FMath::Clamp(Off * 8., -10., 10.) * W, NAME_None, true);
	}
	else Path = 0.f;
	LastV = V; Hull->AddForce(-V * V.Size() * .42 * (Mass / 1600.) * 100.); if (Ground) Hull->AddForce(-Up * FMath::Abs(Speed) * Mass * 1.2);
	Steering->SetRelativeRotation(FQuat(FVector::XAxisVector, .42) * FQuat(FVector::YAxisVector, SteerNow * 6.));
}
