#include "DHCar.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "DHMoves.h"
#include "Components/SkeletalMeshComponent.h"
#include "DHNick.h"
#include "DHCity.h"
#include "DHTown.h"
#include "DHPerson.h"
#include "DHTow.h"
#include "DHBus.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Components/BoxComponent.h"
#include "Physics/PhysicsInterfaceCore.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "GameFramework/PlayerController.h"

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
	if (P >= 0 && BodyMesh) if (UMaterialInstanceDynamic* M = Body->CreateDynamicMaterialInstance(P, BodyMesh->GetMaterial(P))) { M->SetVectorParameterValue(TEXT("col"), Paint); if (Kind == TEXT("tow")) M->SetVectorParameterValue(TEXT("col2"), FLinearColor(.1067f, .0887f, .0595f, 1.f)); M->SetScalarParameterValue(TEXT("age"), Age); M->SetScalarParameterValue(TEXT("dirt"), Dirt); }
	auto Lamp = [this](FName Slot) { const int32 I = Body->GetMaterialIndex(Slot); return I >= 0 && BodyMesh ? Body->CreateDynamicMaterialInstance(I, BodyMesh->GetMaterial(I)) : nullptr; };
	HeadMat = Lamp(TEXT("lamp_head")); TailMat = Lamp(TEXT("lamp_tail")); BeaconMat = Lamp(TEXT("beacon")); Lamps(0.f); Drive(0.f); if (bWorn) { bWorn = false; Crumple(); }
}

void ADHCar::Lamps(float BrakeNow)
{
	if (HeadMat) HeadMat->SetScalarParameterValue(TEXT("glow"), bLightsOn ? 60.f : 0.f);
	const float T = (bLightsOn ? 2.2f : 0.f) + BrakeNow * 12.f; if (TailMat) TailMat->SetScalarParameterValue(TEXT("glow"), T);
	const ADHBus* Bs = bLightsOn ? ADHBus::Get(this) : nullptr; const bool bInside = Bs && Bs->bIn && Bs->Car != this; /* the second one goes through walls: not while somebody sits behind them */
	for (int32 I = 0; I < Heads.Num(); I++) Heads[I]->SetVisibility(bLightsOn && !LampOut[I] && !(I && bInside));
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
	UPhysicalMaterial* Slick = NewObject<UPhysicalMaterial>(this); Slick->Friction = .28f; Slick->Restitution = .12f; Slick->bOverrideFrictionCombineMode = true; Slick->FrictionCombineMode = EFrictionCombineMode::Min; Hull->SetPhysMaterialOverride(Slick); Cabin->SetPhysMaterialOverride(Slick);
	Hull->SetSimulatePhysics(true); Hull->SetMassOverrideInKg(NAME_None, Mass, true);  Hull->SetLinearDamping(.015f); Hull->SetAngularDamping(.45f); Settle(); Hull->SetNotifyRigidBodyCollision(true); Hull->OnComponentHit.AddUniqueDynamic(this, &ADHCar::Touched); if (FBodyInstance* Bi = Hull->GetBodyInstance()) Bi->SetMaxDepenetrationVelocity(250.f);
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
FVector ADHCar::HipsAt(int32 S) const
{
	if (S < 2) return FVector(Kind == TEXT("basebus") ? (S & 1 ? .79 : -.57) : FMath::Abs(DriverAt.X) * (S & 1 ? 1. : -1.), DriverAt.Y - .02, DriverAt.Z + .06); double Z = DriverAt.Z + .8, Y = DriverAt.Y + .05; const TSharedPtr<FJsonObject> D = Data(Kind); const TArray<TSharedPtr<FJsonValue>>* A = nullptr; if (D && D->TryGetArrayField(TEXT("bench"), A)) Z = (*A)[1]->AsNumber(); else if (D && Mass > 2100.f && D->TryGetArrayField(TEXT("hold"), A)) { Z = (*A)[2]->AsNumber() + .75; Y = (*A)[1]->AsNumber() + .12; }
	Z = FMath::Min(Z, FMath::Max(Roof.Y - .02, DriverAt.Z + .4)); /* under the roof, not under the sloping glass behind it */ static const double Xs[] = { -.36, .36, 0. }; return FVector(Xs[FMath::Min(S - 2, 2)] * (Size.Y > .8 ? 1. : .9), Y, Z - .02);
}
void ADHCar::Nestle(AActor* Who, USkeletalMeshComponent* M, int32 Seat, FDHMoves& Mv, float Dt) const
{
	if (!Who || !M || IsBike() || Who->GetAttachParentActor() != this || (Kind == TEXT("basebus") && Seat > 0)) return; auto Old = [&](const TCHAR* B) { const FVector L = GetActorTransform().InverseTransformPositionNoScale(M->GetBoneLocation(B)); return FVector(L.Y, L.Z + HullZ(), -L.X) * .01; };
	const FVector Hip = Old(TEXT("Bip01-Pelvis")), Head = Old(TEXT("Bip01-Head")); if ((Head - Hip).Size() < .3 || (Head - Hip).Size() > 1.2) return; FVector D = HipsAt(Seat) - Hip; D.Y -= FMath::Max(0., Head.Y + D.Y + .20 - (Size.Z - .07)); if (D.Size() > 3.) return;
	const FVector Go = FVector(-D.Z, D.X, D.Y) * 100. * (Dt <= 0.f || D.Size() > .6 ? 1. : 1. - FMath::Exp(-Dt * 9.)); Who->SetActorRelativeLocation(Who->GetRootComponent()->GetRelativeLocation() + Go); const FVector O = Who->GetRootComponent()->GetRelativeLocation() - SeatAt(Seat); Mv.SeatOff = FVector(O.Y, O.Z, O.X) * .01;
	// the shoes on the floor, which lies a quarter of a metre under every seat, and the knees wherever that puts them
	const FVector H1 = Old(TEXT("Bip01-Pelvis")); auto Sole = [&](double Sd) { const FVector W = GetActorTransform().TransformPositionNoScale(Spot(FVector(H1.X + Sd, DriverAt.Y - .25 + .095, H1.Z - (Seat < 2 ? .68 : .50)))), Q = M->GetComponentTransform().InverseTransformPosition(W); return FVector(-Q.X, Q.Z, Q.Y) * .01; }; Mv.SoleL = Sole(-.12); Mv.SoleR = Sole(.12); Mv.bSole = true;
}
static TSharedPtr<FJsonObject> Spec(const FString& W) { const TSharedPtr<FJsonObject>* D = nullptr; return Book() && Book()->TryGetObjectField(W, D) ? (*D)->GetObjectField(TEXT("spec")) : nullptr; }
int32 ADHCar::PayOf(const FString& W) { const auto S = Spec(W); double V = 300.; if (S) S->TryGetNumberField(TEXT("pay"), V); return int32(V); }
FString ADHCar::NameOf(const FString& W) { const auto S = Spec(W); FString N = W; if (S) S->TryGetStringField(TEXT("name"), N); return N; }

void ADHCar::Configure(const FString& What, FLinearColor Colour, float HowOld, float HowDirty, bool bLaw)
{
	const TSharedPtr<FJsonObject>* D = nullptr; if (!Book() || !Book()->TryGetObjectField(What, D)) { UE_LOG(LogTemp, Error, TEXT("No car called %s"), *What); return; }
	auto N = [](const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Else = 0.) { double V = Else; O->TryGetNumberField(K, V); return V; }; auto V3 = [](const TArray<TSharedPtr<FJsonValue>>& A) { return FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()); }; const TSharedPtr<FJsonObject>& C = *D;
	Kind = What; Paint = Colour; Age = HowOld; Dirt = HowDirty; bPolice = bLaw; Track = N(C, TEXT("track")); TrackBack = N(C, TEXT("track2"), Track); Dual = N(C, TEXT("dual")); WheelRadius = N(C, TEXT("wheel_radius")); Size = FVector(N(C, TEXT("length")), N(C, TEXT("half_width")), N(C, TEXT("height"))); Belt = N(C, TEXT("belt")); Rock = N(C, TEXT("rock"));
	const auto& Ax = C->GetArrayField(TEXT("axles")); Axles = FVector2D(Ax[0]->AsNumber(), Ax[1]->AsNumber()); const auto& Rf = C->GetArrayField(TEXT("roof")); Roof = FVector2D(Rf[0]->AsNumber(), Rf[1]->AsNumber()); SteeringAt = V3(C->GetArrayField(TEXT("steering"))); { const auto& Ws = C->GetArrayField(TEXT("windshield")); const auto& Gh = C->GetArrayField(TEXT("glass_half")); if (Ws.Num() > 3 && Gh.Num() > 1) { Pane = FVector4(Ws[0]->AsNumber(), Ws[1]->AsNumber(), Ws[2]->AsNumber(), Ws[3]->AsNumber()); PaneBy = FVector(Gh[0]->AsNumber(), Gh[1]->AsNumber(), N(C, TEXT("glass_v"), .6)); } } DriverAt = V3(C->GetArrayField(TEXT("driver")));
	const auto L = C->GetObjectField(TEXT("lamps")); HeadAt = V3(L->GetArrayField(TEXT("head")).Last()->AsArray()); TailAt = V3(L->GetArrayField(TEXT("tail"))[0]->AsArray()); const auto S = C->GetObjectField(TEXT("spec")); Mass = N(S, TEXT("kg"), 1600.); Push = N(S, TEXT("push"), 11000.); Top = N(S, TEXT("top"), 55.); Pay = int32(N(S, TEXT("pay"), 300.)); Tires = N(S, TEXT("grip"), 1.); Hurts = N(S, TEXT("hurt"), 1.); S->TryGetStringField(TEXT("name"), Title); S->TryGetStringField(TEXT("type"), Sort); Rams = N(S, TEXT("ram"), 1.); if (What != TEXT("tow")) Toughness = Mass > 5000.f ? 2.f : 1.f;
	auto M = [&](const TCHAR* P) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Cars/%s_%s.%s_%s"), *What, P, *What, P), nullptr, LOAD_NoWarn | LOAD_Quiet); }; BodyMesh = M(TEXT("body")); SteeringMesh = M(TEXT("steering")); WheelMesh = M(TEXT("wheel")); TwinMesh = Dual > 0.f ? M(TEXT("wheel2")) : nullptr; Show();
	if (Age > .78f && !bLaw && !IsBike() && What != TEXT("tow") && What != TEXT("basebus") && FMath::FRand() < .8f) { for (int32 I = FMath::RandRange(1, 3); I > 0; I--) Dent(FVector(Size.Y * (FMath::RandBool() ? 1. : -1.), FMath::FRandRange(.45, .8), FMath::FRandRange(-.48, .48) * Size.X), FMath::FRandRange(.07f, .16f)); if (FMath::FRand() < .3f) Smash(Glass(FVector(FMath::FRandRange(-.8, .8), 0., FMath::FRand() < .7f ? -9. : 9.), FMath::FRandRange(.1, .8)), FMath::FRandRange(.2f, .7f)); }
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

void ADHCar::SetGround(const FVector& G, const FQuat& Q, bool bOn) { SetActorLocationAndRotation(G + Q.RotateVector(FVector(0., 0., HullZ())), Q, false, nullptr, bOn ? ETeleportType::None : ETeleportType::TeleportPhysics); }
void ADHCar::Freeze(bool bOn) { Hull->SetSimulatePhysics(!bOn); if (!bOn) { Hull->SetMassOverrideInKg(NAME_None, Mass, true); Settle(); Hull->WakeAllRigidBodies(); Idle = 0; LastV = FVector(0); } }
void ADHCar::Anchor(bool bOn) { if (bOn == bAnchored) return; bAnchored = bOn; bAdrift = false; Freeze(bOn); if (bOn) { Speed = 0.f; Throttle = Steer = 0.f; } }
void ADHCar::SetHitched(bool bOn)
{
	bHitched = bOn; Freeze(bOn); for (UBoxComponent* B : { Hull.Get(), Cabin.Get() }) B->SetCollisionResponseToChannel(ECC_PhysicsBody, bOn ? ECR_Ignore : ECR_Block); Throttle = Brake = Steer = 0.f; bHandbrake = false;
}
void ADHCar::Roll(float Angle, bool bAll, bool bBack) { for (int32 I = 0; I < 4; I++) if (bAll || (I > 1) == bBack) Spin[I] = FMath::Fmod(Spin[I] + Angle, UE_TWO_PI); for (int32 I = 0; I < 4; I++) Comp[I] = .14f; SteerNow = 0.f; Drive(0.f); }
void ADHCar::BeaconGlow(float G) { if (BeaconMat) BeaconMat->SetScalarParameterValue(TEXT("glow"), G); }
void ADHCar::SetSitter(ADHPerson* P) { Sitter = P; bDriven = P != nullptr; if (P) bLightsOn = true; Idle = 0; }

/** Recorded engines: the speed each recording was made at, and what the engine idles and tops out at, in turns a minute. */
struct FDHMotor { double At[3], Idle, Top; };
const TCHAR* ADHCar::EngineSort() const
{
	static const TMap<FString, const TCHAR*> M = [] { TMap<FString, const TCHAR*> Q; for (const TCHAR* K : { TEXT("compact"), TEXT("econo"), TEXT("mini"), TEXT("hatch"), TEXT("hothatch"), TEXT("minitruck"), TEXT("euro"), TEXT("eurowagon"), TEXT("turbo"), TEXT("roadster"), TEXT("midsize") }) Q.Add(K, TEXT("four")); for (const TCHAR* K : { TEXT("sports"), TEXT("gt"), TEXT("wedge"), TEXT("sportsedan"), TEXT("exec") }) Q.Add(K, TEXT("sport")); for (const TCHAR* K : { TEXT("boxtruck"), TEXT("freight"), TEXT("citybus"), TEXT("basebus"), TEXT("flatbed"), TEXT("garbage"), TEXT("bus"), TEXT("step"), TEXT("ambulance"), TEXT("dually") }) Q.Add(K, TEXT("diesel")); return Q; }();
	const TCHAR* const* X = M.Find(Kind); return X ? *X : TEXT("v8");
}
/** Three recordings that overlap, each played at the speed that gives this engine speed; the gearbox, the tyres on a wet road, the sirens and the alarm: all as in the original. */
void ADHCar::Sounds(float Dt)
{
	ADHCity* City = ADHCity::Get(this); if (!City) return; const bool bOn = bDriven && !bHitched && Hp > 0.f && Wire <= 0.f; const AActor* Pw = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr; const bool bNear = Pw && FVector::DistSquared(Pw->GetActorLocation(), GetActorLocation()) < FMath::Square(Motor.Num() ? 9500. : 8000.); static const double Cogs[] = { .17, .32, .50, .72, 1.02 };
	auto Off = [](TObjectPtr<UAudioComponent>& A) { if (A) { A->Stop(); A->DestroyComponent(); A = nullptr; } };
	const float A = FMath::Abs(Speed) / FMath::Max(Top, 1.f); Shift = FMath::Max(0.f, Shift - Dt); if (Shift <= 0.f) { if (Speed < -.5f) Cog = 1; else if (Cog < 5 && A > Cogs[Cog - 1] * FMath::Lerp(.70f, .97f, Throttle)) { Cog++; Shift = .28f; } else if (Cog > 1 && A < Cogs[Cog - 2] * FMath::Lerp(.50f, .72f, Throttle)) { Cog--; Shift = .22f; } }
	const float Goal = bOn ? FMath::Clamp(FMath::Max(.13f + (A < .06f ? .10f * Throttle : 0.f), float(A / Cogs[Cog - 1]) * .93f), .13f, 1.f) : 0.f; Revs = FMath::Lerp(Revs, Goal, 1.f - FMath::Exp(-Dt * (Shift > 0.f ? 11.f : 7.f))); Pull = FMath::Lerp(Pull, Throttle * (Shift > 0.f ? .35f : 1.f), 1.f - FMath::Exp(-Dt * 9.f));
	if (bOn && bNear && !Motor.Num()) for (const TCHAR* N : { TEXT("engine_%s_idle"), TEXT("engine_%s_low"), TEXT("engine_%s_high") }) Motor.Add(City->Loop(*FString(N).Replace(TEXT("%s"), EngineSort()), Hull, 9000.f)); if (bOn && bNear && Motor.Num() == 3) Motor.Add(City->Loop(TEXT("wet_road"), Hull, 9000.f));
	Quiet = bOn && bNear ? 0.f : Quiet + Dt; if (Motor.Num() && Quiet > .6f) { for (TObjectPtr<UAudioComponent>& M : Motor) Off(M); Motor.Reset(); Off(Skid); }
	if (Motor.Num() == 4)
	{
		static const TMap<FString, FDHMotor> All = { { TEXT("v8"), { { 761., 1326., 3645. }, 760., 5200. } }, { TEXT("four"), { { 1195., 1583., 3815. }, 950., 6200. } }, { TEXT("sport"), { { 749., 1685., 2562. }, 850., 6000. } }, { TEXT("diesel"), { { 822., 1355., 1992. }, 700., 2700. } } }; const FDHMotor& E = All[EngineSort()];
		const double Rev = FMath::Lerp(E.Idle, E.Top, FMath::Clamp((Revs - .13f) / .87f, 0.f, 1.f)) * FMath::Clamp(FMath::Pow(1500. / Mass, .10), .86, 1.10), X = FMath::Loge(Rev), L0 = FMath::Loge(E.At[0]), L1 = FMath::Loge(E.At[1]), L2 = FMath::Loge(E.At[2]), M1 = (L0 + L1) * .5, M2 = (L1 + L2) * .5, W2 = FMath::SmoothStep(M1 - .16, M1 + .16, X), W3 = FMath::SmoothStep(M2 - .16, M2 + .16, X), W[] = { (1. - W2) * .7225, W2 * (1. - W3), W3 * 1.1025 };
		const float Fall = FMath::Clamp(1.f - Quiet * 2.f, 0.f, 1.f), Loud = (bOn ? 1.f : Fall) * (bPlayer ? 1.f : .75f) * FMath::Lerp(.62f, 1.f, Revs) * FMath::Lerp(1.f, .5f + Pull * .5f, float(W2)) * 1.5f;
		for (int32 I = 0; I < 3; I++) if (Motor[I]) { Motor[I]->SetPitchMultiplier(float(FMath::Clamp(Rev / E.At[I], .5, 2.4))); Motor[I]->SetVolumeMultiplier(FMath::Max(.0001f, Loud * float(FMath::Sqrt(W[I])))); }
		if (Motor[3]) { const float V = FMath::Abs(Speed); Motor[3]->SetVolumeMultiplier(FMath::Max(.0001f, FMath::Clamp(V / 24.f, 0.f, 1.f) * .5f * Fall)); Motor[3]->SetPitchMultiplier(.75f + FMath::Clamp(V / 40.f, 0.f, .6f)); }
	}
	const bool bYelp = City->Wanted >= 2; if (bSiren) { if (!Siren) Siren = City->Loop(TEXT("siren_wail"), Hull, 14000.f); if (!Yelp) Yelp = City->Loop(TEXT("siren_yelp"), Hull, 14000.f); if (Siren) Siren->SetVolumeMultiplier(bYelp ? .0001f : .8f); if (Yelp) Yelp->SetVolumeMultiplier(bYelp ? .8f : .0001f); } else { Off(Siren); Off(Yelp); }
	if (Alarm > 0.f) { if (!Bell) Bell = City->Loop(TEXT("car_alarm"), Hull, 11000.f); if (Bell) Bell->SetVolumeMultiplier(.6f); } else Off(Bell);
	if (Slip > .3f && bNear && !Skid) Skid = City->Loop(TEXT("skid"), Hull, 9000.f); if (Skid) { Skid->SetVolumeMultiplier(FMath::Max(.0001f, FMath::Clamp(Slip, 0.f, 1.f) * .42f)); Skid->SetPitchMultiplier(.8f + FMath::Clamp(Slip, 0.f, 1.f) * .35f); }
	Slip = FMath::Max(0.f, Slip - Dt * 4.f);
}

/** Two wipers whose blades follow the curve of the glass. They sweep while it rains, and lie down when it is dry. */
void ADHCar::Wipe(float Dt)
{
	const bool bWant = bPlayer && !IsBike() && PaneBy.Z > .1; if (!bWant) { for (UStaticMeshComponent* B : Blades) if (IsValid(B)) B->DestroyComponent(); Blades.Reset(); return; } constexpr int32 Each = 5; if (!Blades.Num()) { UStaticMesh* Box = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); UMaterialInterface* Dark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_trim.P_trim")); for (int32 I = 0; I < Each * 2; I++) { UStaticMeshComponent* B = NewObject<UStaticMeshComponent>(this); B->SetupAttachment(Visual); B->SetStaticMesh(Box); B->SetMaterial(0, Dark); B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCastShadow(false); B->RegisterComponent(); Blades.Add(B); } }
	const ADHCity* City = ADHCity::Get(this); const bool bRain = City && !City->bDry && !(ADHTown::Get(this) && ADHTown::Get(this)->bBelow); const float Was = Sweep; if ((bRain && Wire <= 0.f && Hp > 0.f) || FMath::Fmod(Sweep, 2.f * PI) > .12f) Sweep += Dt * 3.5f; else Sweep = 0.f; if (bUpFront == false && Sweep > 0.f && int32(Was / PI) != int32(Sweep / PI) && City) const_cast<ADHCity*>(City)->Sound(TEXT("wiper"), GetActorLocation(), .10f);
	const double A = PI * FMath::Lerp(.04, .72, .5 - .5 * FMath::Cos(Sweep)); const FVector2D D(FMath::Cos(A), FMath::Sin(A)); auto On = [&](const FVector2D& Q, double Off) { const double X = FMath::Clamp(Q.X / .75, -.95, .95), T = Q.Y / PaneBy.Z, U = FMath::Clamp(T, 0., 1.); return FVector(X * (PaneBy.X + (PaneBy.Y - PaneBy.X) * FMath::Pow(U, 1.12) + .016 * FMath::Sin(PI * U)), Pane.X + (Pane.Z - Pane.X) * T - .13 * (1. - X * X) * (1. - .5 * U) - .018 - Off * .8, Pane.Y + (Pane.W - .035 - Pane.Y) * T + .035 * U * (1. - X * X) + .009 + Off * .6) * 100.; };
	auto Lay = [&](UStaticMeshComponent* B, const FVector& P, const FVector& Q, double Wd) { B->SetRelativeLocationAndRotation((P + Q) * .5, FRotationMatrix::MakeFromXZ(Q - P, FVector(0, -.8, .6)).ToQuat()); B->SetRelativeScale3D(FVector(FVector::Dist(P, Q) * 1.04 * .01, Wd, .008)); };
	for (int32 I = 0; I < 2; I++) { const FVector2D O(I ? .10 : -.30, -.03); for (int32 K = 0; K < Each - 1; K++) Lay(Blades[I * Each + K], On(O + D * (.13 + .45 * K / (Each - 1)), 0.), On(O + D * (.13 + .45 * (K + 1) / (Each - 1)), 0.), .011); Lay(Blades[I * Each + Each - 1], On(O, .012), On(O + D * .36, .022), .010); }
}
/** Hands on the steering wheel, turning with it; or under it, with two wires. */
void ADHCar::Wheel(FDHMoves& M)
{
	const FQuat Tilt(FVector::XAxisVector, -.42); const double Tn = FMath::Clamp(-double(SteerNow) * 6., -1.15, 1.15), Up = DriverAt.Y - .48, T = Clock; M.bWheel = true; for (int32 I = 0; I < 2; I++) { const double O = I ? 1. : -1., A = (I ? .42 : PI - .42) + Tn; const FVector P = Wire > 0.f ? SteeringAt + FVector(O * .07 + FMath::Sin(T * 9. + O) * .012, -.20 + FMath::Sin(T * 13.) * .01, .03) : SteeringAt + Tilt.RotateVector(FVector(FMath::Cos(A) * .185, FMath::Sin(A) * .185, .035)); (I ? M.HandR : M.HandL) = FVector(P.X - DriverAt.X, P.Y - Up, DriverAt.Z - P.Z); }
}
void ADHCar::ShutAll() { for (auto& A : Ajar) A.Value.Value = 0.f; }
void ADHCar::Swing(const FString& Part, bool bOpen)
{
	const TSharedPtr<FJsonObject> D = Data(Kind); const TArray<TSharedPtr<FJsonValue>>* A = nullptr; if (!D || !D->TryGetArrayField(TEXT("parts"), A) || !A->ContainsByPredicate([&](const TSharedPtr<FJsonValue>& X) { return X->AsObject()->GetStringField(TEXT("name")) == Part; })) return; Ajar.FindOrAdd(Part, TPair<float, float>(0.f, 0.f)).Value = bOpen ? 1.f : 0.f; if (!bOpen || bCut) return;
	auto Hang = [&](const FString& M) { UStaticMesh* Sm = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Cars/%s_%s.%s_%s"), *Kind, *M, *Kind, *M), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!Sm) return false; UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(Visual); C->SetStaticMesh(Sm); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); const TArray<FName> Sl = Sm->GetStaticMaterials().Num() ? C->GetMaterialSlotNames() : TArray<FName>(); for (int32 I = 0; I < Sl.Num(); I++) { const int32 B = Body->GetMaterialIndex(Sl[I]); if (B >= 0) C->SetMaterial(I, Body->GetMaterial(B)); } C->RegisterComponent(); Cuts.Add(C); return true; };
	if (!Hang(TEXT("shell"))) { UE_LOG(LogTemp, Error, TEXT("No pieces for %s"), *Kind); Ajar.Reset(); return; } for (const auto& X : *A) Hang(FString::Printf(TEXT("part%d"), int32(X->AsObject()->GetNumberField(TEXT("tag"))))); bCut = true; Body->SetVisibility(false); if (bWorn) Crumple();
	const TArray<TSharedPtr<FJsonValue>>* H = nullptr; if (D->TryGetArrayField(TEXT("hold"), H) && H->Num() > 3) // the bulb in a trunk: whoever lies in there can be seen at night
	{
		const double W = (*H)[0]->AsNumber(), F = (*H)[1]->AsNumber(), Z0 = (*H)[2]->AsNumber(), Z1 = (*H)[3]->AsNumber(); bool bLid = false; D->TryGetBoolField(TEXT("lid"), bLid); UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(Hull); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(bLid ? 1.6f : 2.6f); L->SetLightColor(FLinearColor(1.f, .84f, .62f)); L->SetAttenuationRadius((1.5 + FMath::Max(.4, Z1 - Z0) * .6) * 100.); L->SetCastShadows(false); L->SetSourceRadius(2.f); L->SetRelativeLocation(Spot(FVector(W * .55, bLid ? FMath::Max(double(Belt) + .12, F + .9) : Size.Z - .25, bLid ? Z1 - .12 : FMath::Lerp(Z0, Z1, .7)))); L->SetVisibility(false); L->RegisterComponent(); TrunkLamp = L;
	}
}
void ADHCar::Hinges(float Dt)
{
	const TSharedPtr<FJsonObject> D = Data(Kind); const TArray<TSharedPtr<FJsonValue>>* A = nullptr; if (!D || !D->TryGetArrayField(TEXT("parts"), A)) return; if (FMath::Abs(Speed) > 1.5f || bPlayer) ShutAll(); bool bAny = false, bTail = false; int32 I = 0;
	for (const auto& X : *A)
	{
		const TSharedPtr<FJsonObject> P = X->AsObject(); if (!Cuts.IsValidIndex(++I) || !Cuts[I]) continue; TPair<float, float>& Q = Ajar.FindOrAdd(P->GetStringField(TEXT("name")), TPair<float, float>(0.f, 0.f)); const float Was = Q.Key; Q.Key = FMath::FInterpConstantTo(Q.Key, Q.Value, Dt, Q.Value > 0.f ? 1.f / .55f : 1.f / .38f); const bool bDoor = P->GetStringField(TEXT("kind")) == TEXT("door"); bAny |= Q.Key > 0.f || Q.Value > 0.f; bTail |= !bDoor && Q.Key > .2f;
		if (Was > 0.f && Q.Key <= 0.f) if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("door_close"), bDoor ? GetActorLocation() : Trunk(), .8f, bDoor ? 1.f : .82f); const double F = Q.Value > 0.f ? FMath::Sin(Q.Key * UE_HALF_PI) : Q.Key * Q.Key * (3. - 2. * Q.Key), An = P->GetNumberField(TEXT("angle")) * F; const auto& Pv = P->GetArrayField(TEXT("pivot")); const FVector At = FVector(Pv[0]->AsNumber(), Pv[2]->AsNumber(), Pv[1]->AsNumber()) * 100.; const FString Ax = P->GetStringField(TEXT("axis"));
		if (Ax == TEXT("roll")) { const double S = FMath::Max(.05, 1. - An); Cuts[I]->SetRelativeScale3D(FVector(1., 1., S)); Cuts[I]->SetRelativeLocation(FVector(0., 0., At.Z * (1. - S))); } else { const FQuat R(Ax == TEXT("x") ? FVector::XAxisVector : FVector::ZAxisVector, -An); Cuts[I]->SetRelativeLocationAndRotation(At - R.RotateVector(At), R); }
	}
	if (TrunkLamp) TrunkLamp->SetVisibility(bTail); if (bAny) return; for (UStaticMeshComponent* C : Cuts) if (C) C->DestroyComponent(); Cuts.Reset(); if (TrunkLamp) TrunkLamp->DestroyComponent(); TrunkLamp = nullptr; Ajar.Reset(); bCut = false; Body->SetVisibility(true); // all shut: one mesh again
}

void ADHCar::Tick(float Dt)
{
	Super::Tick(Dt); if (FMath::Abs(Hp - HpSeen) > .01f) Watch(); if (bCut) Hinges(Dt); Dt = FMath::Clamp(Dt, .002f, .04f);
	if (bStill || bAnchored) { Clock += Dt; Sounds(Dt); LastV = FVector(0); if (bDriven) Lamps(Brake); return; }
	if (!bHitched && !bAnchored) if (ADHTown* T = ADHTown::Get(this)) { const bool bGround = T->Carries(GetActorLocation(), this); if (bGround == bAdrift) { bAdrift = !bGround; Freeze(bAdrift); } if (bAdrift) return; } // no street there yet: wait for it
	Clock += Dt; Sounds(Dt); if (bPlayer || Blades.Num()) Wipe(Dt); if (bPlayer && !IsBike()) if (ADHCity* Cy = ADHCity::Get(this)) if (ADHNick* Nk = Cy->Nick()) if (Nk->Car == this) Wheel(Nk->Moving());
	if (BarMats.Num() == 2) { const float P = FMath::Fmod(Clock * 2.6f, 1.f); for (int32 I = 0; I < 2; I++) { const bool bLit = bSiren && (I ? P > .5f : P < .5f) && FMath::Fmod(P * 6.f, 1.f) < .62f; BarMats[I]->SetScalarParameterValue(TEXT("glow"), bLit ? 45.f : .15f); BarLights[I]->SetVisibility(bLit); BarLights[I]->SetIntensity(75.f); } }
	if (bHitched) return;
	Hold(Dt); const FVector V = Hull->GetPhysicsLinearVelocity() * .01; Knock = FMath::Max(0.f, Knock - Dt); if (LastV.SizeSquared() > 1. || V.SizeSquared() > 1.) { const float Hit = (V - LastV).Size(); if (Hit > 2.6f && Knock <= 0.f && Clock > 1.f) { Knock = .6f; KnockBy = Hit; if (Kind != TEXT("tow") && Kind != TEXT("basebus") && !IsBike()) Hp = FMath::Max(0.f, Hp - FMath::Clamp((Hit - 1.2f) / 11.f, 0.f, 1.f) * 21.f * Hurts * Beaten * (bPolice ? .75f : 1.f)); else Hp = FMath::Max(0.f, Hp - (Hit - 2.f) * (Hit - 2.f) * .55f * FMath::Min(1.f, 1700.f / Mass) / Toughness * Beaten); Impact(Hit, (LastV - V).GetSafeNormal()); if (ADHCity* City = ADHCity::Get(this)) City->Crashed(this, Hit); } }
	if (Alarm > 0.f) Alarm -= Dt;
	if (bCoast && (bDriven || V.SizeSquared() < 2.25)) bCoast = false; if (!bDriven && V.SizeSquared() < .0009) Idle++; else Idle = 0;
	if (Idle > 90) { if (Hull->IsAnyRigidBodyAwake()) Hull->PutAllRigidBodiesToSleep(); return; } // parked and settled
	Drive(Dt);
	if (bDriven) Lamps(FMath::Max(Brake, bHandbrake ? .6f : 0.f));
}

/** Its weight sits low and a hand ahead of the middle, and it turns as hard as its length and width say. */
void ADHCar::Settle()
{
	FBodyInstance* B = Hull->GetBodyInstance(); if (!B || !B->IsValidBodyInstance()) return; const double L = Size.X, W = Size.Y; const FVector Com(IsBike() ? 0. : 5., 0., (WheelRadius + .10) * 100. - HullZ()), I = FVector(Mass * (4. * W * W + 1.8) / 9., Mass * (L * L + 1.8) / 12., Mass * (L * L + 4. * W * W) / 12. * 1.05) * 1e4;
	if (IsBike()) { Hull->SetCenterOfMass(Com); return; } FPhysicsCommand::ExecuteWrite(B->GetPhysicsActor(), [&](const FPhysicsActorHandle& A) { FPhysicsInterface::SetMass_AssumesLocked(A, Mass); FPhysicsInterface::SetComLocalPose_AssumesLocked(A, FTransform(Com)); FPhysicsInterface::SetMassSpaceInertiaTensor_AssumesLocked(A, I); });
}
float ADHCar::Lock() const { if (bPlayer) { const float Tn = FMath::Lerp(FMath::Max(1.04f, 1.36f / FMath::Max(Tires, .95f)), 1.04f, FMath::SmoothStep(12.f, 27.f, FMath::Abs(Speed))); return FMath::Min(.62f, FMath::Atan(float(FMath::Abs(Axles.Y - Axles.X)) * 11.f * Tires * FMath::Lerp(1.f, Tn, .8f) / FMath::Max(Speed * Speed, 1.f)) + .055f); } const float Town = FMath::Lerp(1.36f, 1.04f, FMath::SmoothStep(12.f, 27.f, FMath::Abs(Speed))); return FMath::Min(.62f, FMath::Atan(float(FMath::Abs(Axles.Y - Axles.X)) * 11.f * FMath::Lerp(1.f, Town, .8f) / FMath::Max(Speed * Speed, 1.f)) + .055f); }

/** The same tyres and springs as the old game: a ray down at each wheel, spring and damper, then grip shared between turning, driving and braking. */
void ADHCar::Drive(float Dt)
{
	const bool bMove = Dt > 0.f; if (bMove) if (const FBodyInstance* Bi = Hull->GetBodyInstance()) if (FMath::Abs(Bi->GetBodyMass() - Mass) > 1.f || FMath::Abs(Hull->GetComponentTransform().InverseTransformPosition(Hull->GetCenterOfMass()).Z - ((WheelRadius + .10) * 100. - HullZ())) > 1.) Settle(); const FTransform X = Hull->GetComponentTransform(); const FVector Up = X.GetUnitAxis(EAxis::Z), Fwd = X.GetUnitAxis(EAxis::X); const FVector V = bMove ? Hull->GetPhysicsLinearVelocity() * .01 : FVector(0); Speed = V | Fwd;
	const float Town = FMath::Lerp(bPlayer ? FMath::Max(1.04f, 1.36f / FMath::Max(Tires, .95f)) : 1.36f, 1.04f, FMath::SmoothStep(12.f, 27.f, FMath::Abs(Speed)));
	const float Lock = this->Lock();
	const FVector Flat(V.X, V.Y, 0.), Old(LastV.X, LastV.Y, 0.); const double Sp = Flat.Size(); auto Angle = [](const FVector& A, const FVector& B) { return FMath::Atan2(A.X * B.Y - A.Y * B.X, A.X * B.X + A.Y * B.Y); };
	if (bMove) // only the handbrake together with some steering starts a drift; the steering then sets how far the tail hangs out
	{
		Beta = Sp > 3. ? float(Angle(FVector(Fwd.X, Fwd.Y, 0.), Flat)) : 0.f; Path = FMath::Lerp(Path, Sp > 3. && Old.Size() > 3. ? float(Angle(Old, Flat)) / Dt : 0.f, .25f); const float B = FMath::Abs(Beta), St = FMath::Abs(Steer); const bool bGo = bPlayer && Sp > 8. && Up.Z > .7 && B < 1.7f;
		if (bGo && ((bHandbrake && St > .15f) || (Drift > .4f && B > .24f && St > .1f))) Drift = FMath::FInterpConstantTo(Drift, 1.f, Dt, 7.f); else if (!bGo || B < .09f || (St < .1f && B < .16f)) Drift = FMath::FInterpConstantTo(Drift, 0.f, Dt, 3.f);
	}
	const float Aim = FMath::Lerp(Steer * Lock, FMath::Clamp(Beta + Steer * .16f, -.66f, .66f), Drift), Bite = 1.f + .62f * FMath::Clamp((Top - 60.f) / 28.f, 0.f, 1.f);
	if (bMove) SteerNow = FMath::FInterpConstantTo(SteerNow, Aim, Dt, Drift > .1f ? 3.f + Drift * 4.f : FMath::Sign(Steer) != FMath::Sign(SteerNow) || FMath::Abs(Steer * Lock) < FMath::Abs(SteerNow) ? 3.f : 2.1f);
	const bool bSlip = bHandbrake && ((FMath::Abs(Steer) > .15f && Speed > 7.f) || Drift > .2f); bool bRev = false; float Drv = 0.f; int32 Ground = 0;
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
				const double K = Mass * 9.8 * .25 / .14, D = Mass * (Rise < 0. ? 5.2 : 7.4); /* over three times the original's dampers: one dip and it is over */ double N = FMath::Max(0., K * C - D * .275 * Rise); if (C > .27f) N += Mass * 120. * (C - .27);
				FVector Wf = Fwd.RotateAngleAxis(FMath::RadiansToDegrees(I < 2 ? SteerNow : 0.f), Up); const FVector Nn = H.ImpactNormal; Wf = (Wf - Nn * (Wf | Nn)).GetSafeNormal(); const FVector Rt = Nn ^ Wf; const double Vl = Pv | Rt, Vf = Pv | Wf;
				const double Hug = FMath::Lerp(1.f, Town, FMath::Clamp(FMath::Abs(SteerNow) * 7.f, 0.f, 1.f)); double Mu = ((I < 2 ? 1.10 : 1.04) + FMath::Min(FMath::Abs(Speed) * .007, .28)) * Tires;
				double Fl = -Vl * Mass * .25 / Dt * .32, Ff = Drv * (I >= 2 ? .33 : .17), Bk = (bRev ? Throttle : Brake) + (FMath::Abs(Throttle) > .01f ? 0. : .05), Bf = Bk * Stopping * Bite * Mass * 9.8 * .30 * (I < 2 ? 1.15 : .75);
				if (!bSlip && (Brake > .1f || bHandbrake) && !bRev) Mu *= FMath::Lerp(1.f, Bite, .8f * FMath::Max(Brake, float(bHandbrake))); if (bSlip && I >= 2) { Bf = Mass * 9.8 * .34; Mu *= FMath::Lerp(.46f, .62f, Drift); } else if (bHandbrake) Bf = FMath::Max(Bf, FMath::Min(Mass * 9.8 * .32 * Bite, Mu * N * .85)); else Mu *= FMath::Lerp((I >= 2 ? 1.18 : 1.) * Hug, 1., double(Drift));
				if (!bDriven) Bf = FMath::Max(Bf, Mass * (bCoast ? .42 : 1.6));
				Ff -= FMath::Clamp(Vf * Mass * .25 / Dt * .5, -Bf, Bf); const double Tot = FMath::Sqrt(Fl * Fl + Ff * Ff), Mx = Mu * N;
				if (Tot > Mx * 1.25 && FMath::Abs(Speed) > 3.f) Slip = FMath::Min(1.f, Slip + Dt * 12.f); if (bSlip && I >= 2 && FMath::Abs(Vf) + FMath::Abs(Vl) > 1.2) { const double Vv = FMath::Sqrt(Vl * Vl + Vf * Vf); Fl = -Vl / Vv * Mx; Ff = -Vf / Vv * Mx; Slip = FMath::Max(Slip, .7f); } else if (Tot > Mx && Tot > 0.) { const double Over = FMath::Clamp((Tot / FMath::Max(Mx, 1.) - 1.) * .5, 0., 1.), S = Mx * FMath::Lerp(1., .78, Over) / Tot; Fl *= S; Ff *= S; }
				Hull->AddForceAtLocation(Up * N * 100., O); Hull->AddForceAtLocation((Rt * Fl + Wf * Ff) * 100., H.ImpactPoint + Up * 16.); Turn[I] = bSlip && I >= 2 ? 0.f : float(Vf) / WheelRadius;
			}
			else Turn[I] *= .99f;
			Spin[I] = FMath::Fmod(Spin[I] + Turn[I] * Dt, UE_TWO_PI); Comp[I] = FMath::Lerp(Comp[I], C, FMath::Min(1.f, Dt * 25.f));
		}
		const FVector At(Rest.X + (I > 1 && TwinMesh ? Dual * .5 * Side : 0.), Rest.Z, WheelRadius + FMath::Clamp(Comp[I] - .14f, -.12f, .10f));
		Wheels[I]->SetRelativeLocationAndRotation(At * 100., FQuat(FVector::ZAxisVector, I < 2 ? SteerNow : 0.f) * FQuat(FVector::YAxisVector, Bent[I]) * FQuat(FVector::XAxisVector, Spin[I]) * FQuat(FVector::ZAxisVector, Side > 0. ? 0. : UE_DOUBLE_PI));
	}
	if (!bMove) return;
	if (Drift > .01f && Ground > 1)
	{
		const float Most = FMath::Lerp(.68f, .42f, FMath::Clamp((float(V.Size()) - 12.f) / 30.f, 0.f, 1.f)), Gas = bHandbrake ? 1.f : FMath::Lerp(.35f, 1.f, Throttle), Want = -Steer * Most * Gas, Rate = Path - FMath::Clamp((Want - Beta) * 3.6f, -2.2f, 2.2f); const double Wz = Hull->GetPhysicsAngularVelocityInRadians() | Up; Hull->AddTorqueInRadians(Up * FMath::Clamp((Rate - Wz) * 9., -11., 11.) * Drift, NAME_None, true);
		const FVector Rt = (FVector::UpVector ^ V).GetSafeNormal(); const float Bt = FMath::Sign(Steer) == -FMath::Sign(Beta) ? FMath::Clamp(FMath::Abs(Beta) / .35f, 0.f, 1.f) : 0.f; Hull->AddForce((Rt * Steer * Bt * 4.6 + Fwd * Throttle * Bt * 2.2) * Mass * Drift * 100.);
	}
	else if (Speed > 6.f && Ground > 1 && !bSlip && FMath::Abs(Beta) < 1.3f) // the tail stays behind the nose: it turns as fast as its path does
	{
		const double Rate = Path + FMath::Clamp(Beta * 3., -1.6, 1.6), Off = Rate - Hull->GetPhysicsAngularVelocityInRadians().Z, W = FMath::SmoothStep(.05, .16, double(FMath::Abs(Beta))) * FMath::SmoothStep(6., 14., double(Speed)); Hull->AddTorqueInRadians(Up * FMath::Clamp(Off * 8., -10., 10.) * W, NAME_None, true);
	}
	else if (bSlip && !bPlayer && Ground > 2) Hull->AddTorqueInRadians(Up * Steer * FMath::Sign(Speed) * Mass * 3.2 * 1e4);
	LastV = V; Hull->AddForce(-V * V.Size() * .42 * (Mass / 1600.) * 100.); if (Ground) Hull->AddForce(-Up * FMath::Abs(Speed) * Mass * 1.2);
	Steering->SetRelativeRotation(FQuat(FVector::XAxisVector, .42) * FQuat(FVector::YAxisVector, SteerNow * 6.));
}

// ---- dents, glass and lamps: as in the old game --------------------------------------------------------------------------------
static constexpr int32 MostHoles = 48;
FVector ADHCar::Own(const FVector& World) const { const FVector L = Body->GetComponentTransform().InverseTransformPosition(World) * .01; return FVector(L.X, L.Z, L.Y); }
void ADHCar::Dent(const FVector& At, float Much)
{
	const bool bBike = IsBike(), bBus = Kind == TEXT("basebus"); for (int32 I = 0; I < 4 && !bBike; I++) { const double X = I % 2 ? 1. : -1.; if (FMath::Abs(At.Z - (I < 2 ? Axles.X : Axles.Y)) < .8 && At.X * X > .3) Bent[I] = FMath::Clamp(Bent[I] - float(X) * Much * .45f, -.16f, .16f); } // knocks the nearest wheel out of true
	const float Near = bBike ? .4f : .5f, More = bBike ? .4f : .5f, Most = bBike ? .13f : bBus ? .08f : .36f, First = bBike ? FMath::Min(Much * .6f, .11f) : FMath::Min(Much, bBus ? .06f : .32f); HpSeen = Hp;
	for (FVector4& D : Dents) if (D.W > 0. && FVector::Dist(FVector(D), At) < Near) { D.W = FMath::Min(D.W + Much * More, double(Most)); Crumple(); return; } Dents[DentI] = FVector4(At, First); DentI = (DentI + 1) % 4; Crumple();
}
FVector ADHCar::Glass(const FVector& P, double Up) const
{
	const double Yb = Belt, Yr = Size.Z - .07, T = Up < 0. ? FMath::Clamp((P.Y - Yb) / FMath::Max(.1, Yr - Yb), .04, .92) : Up, Wide = FMath::Lerp(PaneBy.X, PaneBy.Y, T), Zf = FMath::Lerp(Pane.X, Pane.Z, T), Deck = Roof.Y + .45, Zr = FMath::Lerp(Deck, Roof.Y, T), H = FMath::Lerp(Yb, Yr, T);
	if (FMath::Abs(P.X) / Size.Y > FMath::Abs(P.Z) / (Size.X * .5) && P.Z > Pane.X + .15 && P.Z < Deck - .1) return FVector(FMath::Sign(P.X) * Wide, H, FMath::Clamp(P.Z, Zf + .15, FMath::Max(Zf + .15, Zr - .1))); return FVector(FMath::Clamp(P.X, FMath::Min(0., .18 - Wide), FMath::Max(0., Wide - .18)), H, P.Z < (Zf + Zr) * .5 ? Zf : Zr);
}
bool ADHCar::Smash(const FVector& At, float Hard)
{
	if (IsBike() || PaneBy.X <= 0.) return false; const bool bFront = FMath::Abs(At.X) < PaneBy.Y * .97 && At.Z < 0.; const double Out = .93, Cap = bFront ? .92 : 1.; int32 Least = 0; // a windshield only cracks
	for (FVector4& B : Blows) if (B.W > 0. && FVector::Dist(FVector(B), At) < (FMath::Abs(At.X) > .55 ? .40 : .22)) { const double Was = B.W; B.W = FMath::Min(Cap, Was + Hard * .6); Crumple(); return Was < Out && B.W >= Out; }
	for (int32 I = 1; I < 4; I++) if (Blows[I].W < Blows[Least].W) Least = I; if (Blows[Least].W > 0.) for (int32 I = 0; I < 4; I++) if (Blows[I].W <= 0.) Least = I; Blows[Least] = FVector4(At, FMath::Clamp(double(Hard), .1, Cap)); Crumple(); return Blows[Least].W >= Out;
}
void ADHCar::Touched(UPrimitiveComponent* Mine, AActor* Other, UPrimitiveComponent* Its, FVector Force, const FHitResult& H) { if (bTellHits) UE_LOG(LogTemp, Display, TEXT("TOUCH %s/%s at %s normal %s, me %s"), *GetNameSafe(Other), *GetNameSafe(Its), *H.ImpactPoint.ToString(), *H.ImpactNormal.ToCompactString(), *GetActorLocation().ToCompactString()); if (ADHCar* O = Cast<ADHCar>(Other)) { const float Fast = FMath::Max(Bumped > 0.f ? Came : float(LastV.Size()), O->Bumped > 0.f ? O->Came : float(O->LastV.Size())); if (Bumped <= 0.f) WasUp = LastV.Z; Bumped = .5f; if (O->Bumped <= 0.f) O->WasUp = O->LastV.Z; O->Bumped = .5f; Came = O->Came = Fast; } }
/** Two boxes that dig into one another can shoot apart. Tons of car rock and slide when they are rammed, they do not fly. */
void ADHCar::Hold(float Dt)
{
	if (Bumped <= 0.f || IsBike() || bNoHold) return; Bumped -= Dt; const double Hv = FMath::Clamp((Mass - 1200.) / 3400., 0., 1.); FVector V = Hull->GetPhysicsLinearVelocity(), W = Hull->GetPhysicsAngularVelocityInRadians(); const FVector V0 = V, W0 = W, Up = GetActorUpVector();
	V.Z = FMath::Min(V.Z, FMath::Max(double(WasUp), FMath::Min(FMath::Lerp(2.2, .3, Hv), .15 + Came * .2)) * 100.); const FVector Gain = (V - LastV * 100.) * FVector(1, 1, 0); const double Most = FMath::Lerp(1400., 550., Hv); if (Gain.Size() > Most && V.Size2D() > LastV.Size2D() * 100. + Most) { const FVector G = Gain.GetSafeNormal() * Most; V.X = LastV.X * 100. + G.X; V.Y = LastV.Y * 100. + G.Y; }
	{ const double Lim = FMath::Max(double(Came) + .35, LastV.Size2D() + 9. * Dt) * 100., Is = V.Size2D(); if (Is > Lim) { V.X *= Lim / Is; V.Y *= Lim / Is; } }
	if (Up.Z > .5) { const FVector Tip = W - FVector(0, 0, W.Z); const double Tm = FMath::Lerp(2.4, .7, Hv); if (Tip.Size() > Tm) W = Tip.GetSafeNormal() * Tm + FVector(0, 0, W.Z); W.Z = FMath::Clamp(W.Z, -FMath::Lerp(4., 1.6, Hv), FMath::Lerp(4., 1.6, Hv)); }
	if (!V.Equals(V0, 1.)) Hull->SetPhysicsLinearVelocity(V); if (!W.Equals(W0, .01)) Hull->SetPhysicsAngularVelocityInRadians(W);
}
/** It ran into something that way, and lost this much speed at once. */
void ADHCar::Impact(float Hit, const FVector& Dir)
{
	HpSeen = Hp; const FVector L0 = Body->GetComponentTransform().InverseTransformVectorNoScale(Dir); if (L0.Size2D() < .35) return; /* only a landing */ const double Hw = Size.Y, L = Size.X * .5, S = FMath::Max(FMath::Abs(L0.X) / Hw, FMath::Abs(L0.Y) / L); const float F = FMath::Clamp((Hit - 1.2f) / 11.f, 0.f, 1.f); if (F <= .02f || S < 1e-4) return;
	FVector P(FMath::Clamp(L0.X / S, -Hw, Hw), FMath::Clamp(Belt * .72, .4, 1.), FMath::Clamp(L0.Y / S, -L, L)); for (double Z : { double(Axles.X), double(Axles.Y) }) if (FMath::Abs(P.Z - Z) < .75 && FMath::Abs(P.X) > Hw * .6) { P.Y = WheelRadius * 1.9; break; } if (IsBike()) P = FVector(FMath::Clamp(P.X, -.2, .2), .7, FMath::Clamp(P.Z, -.6, .6));
	Dent(P, IsBike() ? F * .2f : F * .34f * FMath::Lerp(1.f, Hurts, .6f)); for (int32 I = 0; I < 2; I++) { const FVector Q((I ? 1. : -1.) * FMath::Abs(HeadAt.X), HeadAt.Y, HeadAt.Z); if (F > .3f && FVector::Dist(Q, P) < .85) for (const FVector4& D : Dents) if (D.W > .20 && FVector::Dist(FVector(D), Q) < .85) LampOut[I] = true; }
	if (F > .22f && !IsBike()) { Smash(Glass(P, .20), F * .9f + .1f); if (ADHCity* C = ADHCity::Get(this)) C->Sound(*FString::Printf(TEXT("glass_%d"), FMath::RandRange(0, 1)), GetActorLocation(), .55f); }
}
void ADHCar::Pierce(const FVector& World, const FVector& Way, float R)
{
	const FVector D = Body->GetComponentTransform().InverseTransformVectorNoScale(Way).GetSafeNormal(); FHole H; H.At = Own(World); H.Way = FVector(D.X, D.Z, D.Y); H.R = R; if (Holes.Num() < MostHoles) Holes.Add(H); else { Holes[HoleI % MostHoles] = H; HoleI++; }
}
void ADHCar::Riddle(const FVector& World, const FVector& Way, bool bShot)
{
	ADHCity* City = ADHCity::Get(this); Hp = FMath::Max(FMath::Min(Hp, 8.f), Hp - (bShot ? 6.f : 3.5f)); HpSeen = Hp; const FVector P = Own(World), Gl = Glass(P); const bool bGlass = !IsBike() && P.Y > Belt + .03 && P.Y < Size.Z - .06 && FVector::Dist(Gl, P) < .40; const FVector Sd = (Way ^ FVector::UpVector).GetSafeNormal(), Up = Sd ^ Way;
	if (bShot) for (int32 I = 0; I < 9; I++) { const double A = I * 2.4 + FMath::FRandRange(-.4f, .4f), R = 11. * FMath::Sqrt((I + .5) / 9.) * FMath::FRandRange(.75f, 1.2f); Pierce(World + Sd * FMath::Cos(A) * R + Up * FMath::Sin(A) * R, Way, .0075f); } else Pierce(World, Way, .012f);
	for (int32 I = 0; I < 2; I++) if (!LampOut[I] && FVector::Dist(FVector((I ? 1. : -1.) * FMath::Abs(HeadAt.X), HeadAt.Y, HeadAt.Z), P) < (bShot ? .34 : .20)) { LampOut[I] = true; if (City) City->Sound(TEXT("glass_1"), World, .55f, 1.4f); }
	if (bGlass && bShot) Smash(Gl, .55f); if (City) { if (bGlass) City->Sound(*FString::Printf(TEXT("glass_%d"), FMath::RandRange(0, 1)), World, .8f, 1.1f); else City->Sound(TEXT("clank"), World, .8f, FMath::FRandRange(1.5f, 1.8f)); } Crumple();
}
void ADHCar::Mend() { for (int32 I = 0; I < 4; I++) { Dents[I] = Blows[I] = FVector4(0, 0, 0, 0); Bent[I] = 0.f; } Holes.Reset(); HoleI = 0; LampOut[0] = LampOut[1] = false; DentI = 0; HpSeen = Hp; if (bWorn) Crumple(); }
/** Something else changed its health: straightened out again, or it comes back from a save and has been through something. */
void ADHCar::Watch()
{
	const float Was = HpSeen; HpSeen = Hp; if (Hp > Was) { if (Hp >= 97.f && Hp - Was > 1.f && Marked()) Mend(); return; } if (Was - Hp < 4.f || (Marked() && !bPuppet)) return;
	if (bPuppet) { Dent(FVector(Size.Y * (FMath::RandBool() ? 1. : -1.), .6, FMath::FRandRange(-.46, .46) * Size.X), FMath::Min(.2f, (Was - Hp) * .012f)); return; } const int32 N = FMath::Clamp(int32((95.f - Hp) / 18.f), 0, 4); for (int32 I = 0; I < N; I++) Dent(FVector(Size.Y * (I % 2 ? 1. : -1.), .6, (I < 2 ? .42 : -.44) * Size.X), .10f);
}
FString ADHCar::Marks() const
{
	if (!Marked()) return FString(); FString R; for (int32 K = 0; K < 8; K++) { const FVector4& D = K < 4 ? Dents[K] : Blows[K - 4]; R += FString::Printf(TEXT("%.2f,%.2f,%.2f,%.3f;"), D.X, D.Y, D.Z, D.W); } for (float B : Bent) R += FString::Printf(TEXT("%.3f;"), B); R += FString::Printf(TEXT("%d;%d"), int32(LampOut[0]), int32(LampOut[1])); for (const FHole& H : Holes) R += FString::Printf(TEXT(";%.3f,%.3f,%.3f,%.4f,%.3f,%.3f,%.3f"), H.At.X, H.At.Y, H.At.Z, H.R, H.Way.X, H.Way.Y, H.Way.Z); return R;
}
void ADHCar::Wear(const FString& M)
{
	HpSeen = Hp; TArray<FString> L; M.ParseIntoArray(L, TEXT(";")); if (L.Num() < 14) { if (Hp < 90.f) HpSeen = 100.f; return; } /* from before: the watch puts something there */
	for (int32 K = 0; K < 8; K++) { TArray<FString> Q; L[K].ParseIntoArray(Q, TEXT(",")); if (Q.Num() == 4) (K < 4 ? Dents[K] : Blows[K - 4]) = FVector4(FCString::Atod(*Q[0]), FCString::Atod(*Q[1]), FCString::Atod(*Q[2]), FCString::Atod(*Q[3])); } for (int32 I = 0; I < 4; I++) Bent[I] = FCString::Atof(*L[8 + I]); LampOut[0] = L[12] == TEXT("1"); LampOut[1] = L[13] == TEXT("1"); Holes.Reset(); HoleI = 0; for (int32 K = 14; K < L.Num() && Holes.Num() < MostHoles; K++) { TArray<FString> Q; L[K].ParseIntoArray(Q, TEXT(",")); if (Q.Num() == 7) { auto Nu = [&](int32 I) { return FCString::Atod(*Q[I]); }; Holes.Add({ FVector(Nu(0), Nu(1), Nu(2)), FVector(Nu(4), Nu(5), Nu(6)), float(Nu(3)) }); } } Crumple();
}
/** Puts the marks where they can be seen. A car without any keeps its plain materials, which cost less. */
void ADHCar::Crumple()
{
	if (!Body) return; if (!bWorn)
	{
		bWorn = true; for (int32 I = 0; I < Body->GetNumMaterials(); I++)
		{
			UMaterialInterface* M = Body->GetMaterial(I); const UMaterial* B = M ? M->GetMaterial() : nullptr; const FString Nm = B ? B->GetName() : FString(); if (Nm != TEXT("M_CarPaint") && Nm != TEXT("M_CarPart") && Nm != TEXT("M_CarGlass")) continue; UMaterialInterface* D = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Mat/%sDent.%sDent"), *Nm, *Nm), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!D) { UE_LOG(LogTemp, Error, TEXT("No %sDent"), *Nm); continue; }
			UMaterialInstanceDynamic* X = UMaterialInstanceDynamic::Create(D, this); X->K2_CopyMaterialInstanceParameters(M); Body->SetMaterial(I, X); if (M == HeadMat) HeadMat = X; if (M == TailMat) TailMat = X; if (M == BeaconMat) BeaconMat = X;
		}
	}
	auto Set = [&](UStaticMeshComponent* C) { if (!C) return; for (int32 I = 0; I < 4; I++) { C->SetCustomPrimitiveDataVector4(I * 4, Dents[I]); C->SetCustomPrimitiveDataVector4(16 + I * 4, Blows[I]); } if (C->ShadowCacheInvalidationBehavior != EShadowCacheInvalidationBehavior::Rigid) { C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid; C->MarkRenderStateDirty(); } };
	if (Cuts.Num()) for (int32 I = 0; I < Cuts.Num(); I++) if (Cuts[I]) for (int32 K = 0; K < Cuts[I]->GetNumMaterials(); K++) { const TArray<FName> Sl = Cuts[I]->GetMaterialSlotNames(); const int32 B = Sl.IsValidIndex(K) ? Body->GetMaterialIndex(Sl[K]) : -1; if (B >= 0) Cuts[I]->SetMaterial(K, Body->GetMaterial(B)); }
	Set(Body); for (UStaticMeshComponent* C : Cuts) Set(C); if (!Holes.Num() && !HoleTex) return;
	if (!HoleTex) { HoleTex = UTexture2D::CreateTransient(MostHoles, 2, PF_A32B32G32R32F); if (!HoleTex) return; HoleTex->SRGB = false; HoleTex->Filter = TF_Nearest; HoleTex->NeverStream = true; }
	TArray<FVector4f> Px; Px.SetNumZeroed(MostHoles * 2); for (int32 I = 0; I < Holes.Num(); I++) { Px[I] = FVector4f(FVector3f(Holes[I].At), Holes[I].R); Px[MostHoles + I] = FVector4f(FVector3f(Holes[I].Way), 0.f); }
	if (HoleTex->GetPlatformData() && HoleTex->GetPlatformData()->Mips.Num()) { FTexture2DMipMap& M = HoleTex->GetPlatformData()->Mips[0]; if (void* To = M.BulkData.Lock(LOCK_READ_WRITE)) FMemory::Memcpy(To, Px.GetData(), Px.Num() * sizeof(FVector4f)); M.BulkData.Unlock(); HoleTex->UpdateResource(); }
	for (int32 I = 0; I < Body->GetNumMaterials(); I++) if (UMaterialInstanceDynamic* X = Cast<UMaterialInstanceDynamic>(Body->GetMaterial(I))) { X->SetTextureParameterValue(TEXT("holes"), HoleTex); X->SetScalarParameterValue(TEXT("hole_n"), Holes.Num()); }
}
