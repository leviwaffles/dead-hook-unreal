#include "DHTown.h"
#include "DHPerson.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/AssetManager.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static const double PX = 13200., PZ = 8000.;
static int32 Mod(int32 A, int32 B) { return ((A % B) + B) % B; }

UDHBoxes::UDHBoxes() { SetCollisionProfileName(TEXT("BlockAll")); SetCollisionObjectType(ECC_WorldStatic); Mobility = EComponentMobility::Movable; bCanEverAffectNavigation = false; SetGenerateOverlapEvents(false); }
FBoxSphereBounds UDHBoxes::CalcBounds(const FTransform& T) const { return Around.IsValid ? FBoxSphereBounds(Around).TransformBy(T) : FBoxSphereBounds(T.GetLocation(), FVector(10.), 10.); }

static UBodySetup* Solids(UObject* On, const TArray<TPair<FTransform, FVector>>& Boxes)
{
	UBodySetup* B = NewObject<UBodySetup>(On, NAME_None, RF_Transient); B->CollisionTraceFlag = CTF_UseSimpleAsComplex; B->bNeverNeedsCookedCollisionData = true;
	for (const auto& Q : Boxes) { FKBoxElem E(Q.Value.X, Q.Value.Y, Q.Value.Z); E.Center = Q.Key.GetLocation(); E.Rotation = Q.Key.Rotator(); B->AggGeom.BoxElems.Add(E); } B->CreatePhysicsMeshes(); return B;
}

// ---- one set, somewhere ----------------------------------------------------------------------------------------------
UDHBoxes* UDHBoxes::Hang(AActor* On, const TArray<TPair<FTransform, FVector>>& Bx) { UDHBoxes* C = NewObject<UDHBoxes>(On); C->Setup = Solids(C, Bx); for (const auto& Q : Bx) C->Around += FBox(Q.Value * -.5, Q.Value * .5).TransformBy(Q.Key); C->SetupAttachment(On->GetRootComponent()); C->RegisterComponent(); return C; }
ADHPiece::ADHPiece() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable); }
template <class T> static T* Hang(AActor* A, const FTransform& At, bool bStatic) { T* C = NewObject<T>(A); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(A->GetRootComponent()); C->SetRelativeTransform(At); return C; }

bool ADHPiece::Work(double Until)
{
	if (bDone || !Set) return true;
	if (!Solid && Set->Boxes.Num() && bSolid == false) { if (!Set->Solid) Set->Solid.Reset(Solids(GetTransientPackage(), Set->Boxes)); Solid = NewObject<UDHBoxes>(this); Solid->Setup = Set->Solid.Get(); for (const auto& Q : Set->Boxes) Solid->Around += FBox(Q.Value * -.5, Q.Value * .5).TransformBy(Q.Key); Solid->SetupAttachment(RootComponent); Solid->RegisterComponent(); bSolid = true; }
	if (Set->Handle && !Set->Handle->HasLoadCompleted()) return false;
	auto Late = [&]() { return FPlatformTime::Seconds() > Until; };
	for (; Part < Set->Parts.Num(); Part++)
	{
		if (Late()) return false; FDHPart& P = Set->Parts[Part]; const bool bSmall = P.Big < 2.2f; if (bFar && bSmall) continue;
		if (!P.Mesh.IsValid()) P.Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/%s.%s"), *P.Name, *P.Name), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!P.Mesh.IsValid()) continue; UStaticMeshComponent* C;
		if (P.At.Num() == 1 && P.Per == 0) { C = Hang<UStaticMeshComponent>(this, P.At[0], true); C->SetStaticMesh(P.Mesh.Get()); }
		else { UInstancedStaticMeshComponent* I = Hang<UInstancedStaticMeshComponent>(this, FTransform::Identity, true); I->SetStaticMesh(P.Mesh.Get()); I->SetNumCustomDataFloats(P.Per); I->AddInstances(P.At, false, false); for (int32 K = 0; K < P.At.Num() && P.Per > 0; K++) I->SetCustomData(K, MakeArrayView(P.Custom.GetData() + K * P.Per, P.Per), false); C = I; }
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCastShadow(P.Per == 0 && P.Big > .5f); C->bAffectDistanceFieldLighting = P.Big > 1.5f; if (bSmall) { C->SetCullDistance(P.Big < .8f ? 4500.f : 9000.f); Small.Add(C); }
		if (ADHTown* T = ADHTown::Get(this)) for (int32 K = 0; K < C->GetNumMaterials(); K++) if (UMaterialInterface* M = C->GetMaterial(K)) { const int32 N = T->LampNames.IndexOfByKey(M->GetName()); if (N >= 0) C->SetMaterial(K, T->Lamp(N)); }
		C->RegisterComponent(); Meshes.Add(C);
	}
	if (bFar) return bDone = true;
	for (; Light < Set->Lights.Num(); Light++)
	{
		if (Late()) return false; const FDHLight& L = Set->Lights[Light]; ULocalLightComponent* C;
		if (L.bSpot) { USpotLightComponent* S = Hang<USpotLightComponent>(this, L.At, false); S->SetOuterConeAngle(FMath::Min(80.f, L.Angle)); S->SetInnerConeAngle(L.Angle * .35f); S->SetSourceRadius(6.f); C = S; } else { UPointLightComponent* S = Hang<UPointLightComponent>(this, L.At, false); S->SetSourceRadius(4.f); C = S; }
		C->IntensityUnits = ELightUnits::Candelas; C->SetLightColor(L.Colour); C->SetIntensity(L.Bright); C->SetAttenuationRadius(L.Reach); C->SetCastShadows(L.bShadow); C->SetVolumetricScatteringIntensity(L.bSpot ? 1.2f : .5f); C->MaxDrawDistance = L.bSpot ? 9000.f : FMath::Clamp(L.Reach * 8.f, 3000.f, 6000.f); C->MaxDistanceFadeRange = 1500.f; C->SetVisibility(bLit); C->RegisterComponent(); Lamps.Add(C);
	}
	for (; Decal < Set->Decals.Num(); Decal++)
	{
		if (Late()) return false; const FDHDecal& D = Set->Decals[Decal]; UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Mat/I/D_%s.D_%s"), *D.Name, *D.Name), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!M) continue;
		UDecalComponent* C = Hang<UDecalComponent>(this, D.At, false); C->DecalSize = D.Size; C->SetDecalMaterial(M); C->FadeScreenSize = .018f; C->SetSortOrder(Decal % 32); C->RegisterComponent(); Small.Add(C);
	}
	const FIntPoint Cell = ADHTown::CellOf(GetActorLocation()); static UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
	for (int32 I = 0; I < Set->Signs.Num(); I++)
	{
		const FDHSign& S = Set->Signs[I]; UTextRenderComponent* C = Hang<UTextRenderComponent>(this, S.At, false); C->SetFont(Font); FString T = S.Text;
		if (Set->Name == TEXT("tile")) { static const TCHAR* Av[] = { TEXT("PIKE ST"), TEXT("ORCHARD AV"), TEXT("LUDLOW AV"), TEXT("CLINTON AV"), TEXT("BAYARD AV"), TEXT("DOYER AV"), TEXT("TILLARY AV"), TEXT("SUTTER AV"), TEXT("RIDGE AV"), TEXT("COLUMBIA AV"), TEXT("MARKET AV"), TEXT("HARLAN AV") }; T = I < 2 ? FString(Av[Mod(Cell.X, 12)]) : Cell.Y == 0 ? FString(TEXT("MERCER ST")) : FString::Printf(TEXT("W %d ST"), Mod(93 - Cell.Y, 200)); }
		C->SetText(FText::FromString(T)); C->SetHorizontalAlignment(EHTA_Center); C->SetVerticalAlignment(EVRTA_TextCenter); C->SetWorldSize(S.High * 100.f); C->SetTextRenderColor(S.Colour.ToFColor(true)); C->SetCullDistance(4500.f); C->SetCastShadow(false); C->RegisterComponent(); Small.Add(C);
	}
	return bDone = true;
}
void ADHPiece::SetFar(bool bOn)
{
	if (bOn == bFar) return; bFar = bOn;
	if (bOn) { for (UActorComponent* C : Small) if (IsValid(C)) { Meshes.Remove(Cast<UStaticMeshComponent>(C)); C->DestroyComponent(); } for (ULocalLightComponent* L : Lamps) if (IsValid(L)) L->DestroyComponent(); Small.Reset(); Lamps.Reset(); return; }
	// what was left out when it was far away comes now; the big things stay
	TArray<TObjectPtr<UStaticMeshComponent>> Old = Meshes; for (UStaticMeshComponent* C : Old) if (IsValid(C)) C->DestroyComponent(); Meshes.Reset(); Part = Light = Decal = 0; bDone = false;
}
void ADHPiece::SetLit(bool bOn) { bLit = bOn; for (ULocalLightComponent* L : Lamps) if (IsValid(L)) L->SetVisibility(bOn); }
void ADHPiece::Show(bool bOn) { SetActorHiddenInGame(!bOn); for (ULocalLightComponent* L : Lamps) if (IsValid(L)) L->SetVisibility(bOn && bLit); }

// ---- doors -----------------------------------------------------------------------------------------------------------
ADHDoor::ADHDoor() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); Leaf = CreateDefaultSubobject<USceneComponent>(TEXT("Leaf")); Leaf->SetupAttachment(RootComponent); Solid = CreateDefaultSubobject<UBoxComponent>(TEXT("Solid")); Solid->SetupAttachment(RootComponent); Solid->SetCollisionProfileName(TEXT("BlockAll")); Solid->SetCollisionObjectType(ECC_WorldStatic); }
void ADHDoor::Setup(const FDHDoorPlan& P)
{
	SetActorTransform(P.At); Title = P.Title; Kind = P.Kind; Wide = P.Wide; Tall = P.Tall; ADHTown* T = ADHTown::Get(this); if (TSharedPtr<FDHSet> S = T->Find(P.Mesh)) for (FDHPart& Q : S->Parts) for (const FTransform& X : Q.At) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(Leaf); C->SetRelativeTransform(X); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/%s.%s"), *Q.Name, *Q.Name), nullptr, LOAD_NoWarn | LOAD_Quiet)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); }
	if (Kind == TEXT("roll") && P.At.GetScale3D().Z < .5) { bFixed = true; Solid->SetCollisionEnabled(ECollisionEnabled::NoCollision); Open = Want = 1.f; Hold = 1e9f; } // the gate between the two halls stands open for good
	const bool bRoll = Kind == TEXT("roll"); Solid->SetBoxExtent(FVector(Wide * 50., bRoll ? 8. : 5., Tall * 50.)); Solid->SetRelativeLocation(FVector(bRoll ? 0. : Wide * 50., 0., Tall * 50.)); if (Kind == TEXT("shelf")) { Solid->SetBoxExtent(FVector(Wide * 50., 17., Tall * 50.)); Solid->SetRelativeLocation(FVector(Wide * 50., 19., Tall * 50.)); }
}
FVector ADHDoor::Middle() const { return GetActorTransform().TransformPosition(FVector(Kind == TEXT("roll") ? 0. : Wide * 50., 0., 100.)); }
void ADHDoor::Push(const FVector& From, float Long) { if (Want < .5f) if (ADHCity* C = ADHCity::Get(this)) C->Sound(Kind == TEXT("roll") ? TEXT("shutter") : TEXT("door_open"), Middle(), .6f); Want = 1.f; Hold = Long; if (Open < .1f) Way = GetActorTransform().InverseTransformPosition(From).Y > 0. ? 1.f : -1.f; }
void ADHDoor::Tick(float Dt)
{
	Super::Tick(Dt); Hold -= Dt; if (Kind == TEXT("roll") && Tall > 0.f && !bFixed) // up when he comes to it, down again behind him, never on anything
	{
		ADHCity* C = ADHCity::Get(this); ADHNick* N = C ? C->Nick() : nullptr; if (N && (Look -= Dt) <= 0.f)
		{
			Look = .15f; const FVector L = GetActorTransform().InverseTransformPosition(N->Where()) * .01; const bool bHome = Tall > 4.f, bIn = L.Y > 0. && FMath::Abs(L.Z) < 4.; const double D = L.Size2D(); bool bWant = FMath::Abs(L.Z) < 4. && D < (N->Car ? bIn ? N->Car->IsBike() ? 13. : 7. : 8. : 3.2) && (!bHome || bIn || C->Wanted == 0) && Locked.IsEmpty();
			if (!bWant && Want > .5f && Hold <= 0.f) { if (FMath::Abs(L.Z) < 4. && FMath::Abs(L.X) < Wide * .5 + .33 && FMath::Abs(L.Y) < 1.4) bWant = true; else for (TActorIterator<ADHCar> It(GetWorld()); It && !bWant; ++It) { const FVector M = GetActorTransform().InverseTransformPosition(It->GetActorLocation()) * .01; if (FMath::Abs(M.Z) > 4. || M.Size2D() > 9.) continue; const FVector Fw = GetActorTransform().InverseTransformVector(It->GetActorForwardVector()); const double Hx = FMath::Abs(Fw.X) * It->Size.X * .5 + FMath::Abs(Fw.Y) * It->Size.Y, Hy = FMath::Abs(Fw.Y) * It->Size.X * .5 + FMath::Abs(Fw.X) * It->Size.Y; bWant = FMath::Abs(M.X) < Wide * .5 + Hx && FMath::Abs(M.Y) < .75 + Hy; } }
			if (bWant) { if (Want < .5f) C->Sound(TEXT("shutter"), Middle(), .6f); Want = 1.f; Hold = FMath::Max(Hold, .3f); }
		}
	}
	if (Kind == TEXT("shelf")) // stays open while anybody is on the way through, and swings by itself for a motorcycle
	{
		ADHCity* C = ADHCity::Get(this); ADHNick* N = C ? C->Nick() : nullptr; auto In = [&](const FVector& P) { const FVector L = GetActorTransform().InverseTransformPosition(P) * .01; return L.Z > -1. && L.Z < 2.6 && L.X > -.4 && L.X < 2.45 && L.Y > -2.5 && L.Y < 1.4; };
		if (N && Want < .5f && N->Car && N->Car->IsBike() && FMath::Abs(N->Car->Speed) > .4f) { const FVector To = (Middle() - N->Where()) * FVector(1, 1, 0); if (To.Size() < 850. && FMath::Abs(N->Where().Z - 100.) < 150. && (To.GetSafeNormal() | N->Car->GetActorForwardVector()) * FMath::Sign(N->Car->Speed) > .75) Push(N->Where(), 1.4f); }
		if (Want > .5f && Hold <= 0.f) { bool bBusy = N && In(N->Where()); if (!bBusy) for (TActorIterator<ADHPerson> It(GetWorld()); It && !bBusy; ++It) bBusy = In(It->GetActorLocation()); if (bBusy) Hold = .5f; }
	}
	if (Hold <= 0.f && Want > 0.f) { Want = 0.f; if (Kind != TEXT("roll")) if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("door_close"), Middle(), .5f); } if (Open == Want) return;
	const bool bRoll = Kind == TEXT("roll"); Open = FMath::FInterpConstantTo(Open, Want, Dt, bRoll ? .67f : Kind == TEXT("shelf") ? 1.11f : 3.2f); if (bRoll) { const double Up = FMath::SmoothStep(0., 1., double(Open)) * .995; Leaf->SetRelativeLocation(FVector(0, 0, Up * Tall * 100.)); const double Left = (1. - Up) * Tall * 50.; Leaf->SetRelativeScale3D(FVector(1., 1., 1. - Up)); /* wound up under the lintel */ Solid->SetCollisionEnabled(Left < 6. ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics); Solid->SetRelativeLocation(FVector(0., 0., Tall * 100. - Left)); Solid->SetBoxExtent(FVector(Wide * 50., 8., Left)); }
	else if (Kind == TEXT("shelf")) { Leaf->SetRelativeRotation(FRotator(0., -90. * FMath::SmoothStep(0., 1., double(Open)), 0.)); Solid->SetCollisionEnabled(Open > .02f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics); }
	else { Leaf->SetRelativeRotation(FRotator(0., -Way * 100.f * FMath::SmoothStep(0.f, 1.f, Open), 0.)); Solid->SetCollisionEnabled(Open > .25f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics); }
}

// ---- the city --------------------------------------------------------------------------------------------------------
ADHTown::ADHTown() { PrimaryActorTick.bCanEverTick = true; }
ADHTown* ADHTown::Get(const UObject* On) { static TWeakObjectPtr<ADHTown> Me; UWorld* W = On ? On->GetWorld() : nullptr; if (!W || !W->IsGameWorld()) return nullptr; if (!Me.IsValid() || Me->GetWorld() != W) { Me = nullptr; for (TActorIterator<ADHTown> It(W); It; ++It) Me = *It; } return Me.Get(); }
FIntPoint ADHTown::CellOf(const FVector& P) { return FIntPoint(FMath::RoundToInt32(P.X / PX), FMath::RoundToInt32(P.Y / PZ)); }
bool ADHTown::Turned(FIntPoint C) { return Mod(C.X * 7 + C.Y * 11 + C.X * C.Y, 2) == 1; }
int32 ADHTown::KindAt(FIntPoint C)
{
	if (FMath::Abs(C.X) > Edge || FMath::Abs(C.Y) > Edge) { static const int32 K[] = { 0, 2, 3, 10, 11, 12, 1 }; return K[Mod(C.X * 3 + C.Y * 2, 7)]; }
	return C == FIntPoint(5, 0) ? 13 : C == FIntPoint(3, 0) ? 14 : C == FIntPoint(-3, 3) ? 15 : Mod(C.X * 5 + C.Y * 3, 13);
}
const TArray<TArray<FVector>>& ADHTown::Climbs(FIntPoint C)
{
	const FString Own = FString::Printf(TEXT("cell_%d_%d"), C.X, C.Y); const FString K = C == FIntPoint(0, 0) ? FString(TEXT("home")) : Find(Own) ? Own : FString::Printf(TEXT("block%d"), KindAt(C)); if (TArray<TArray<FVector>>* W = Ways.Find(K)) return *W; TArray<TArray<FVector>>& R = Ways.Add(K); const TSharedPtr<FJsonObject>* P; const TSharedPtr<FJsonObject>* Q; const TArray<TSharedPtr<FJsonValue>>* A; if (!Book || !Book->TryGetObjectField(TEXT("places"), P) || !(*P)->TryGetObjectField(K, Q)) return R;
	TArray<FVector>& Fc = Looks.FindOrAdd(K); for (const TCHAR* F : { TEXT("climbs") }) if ((*Q)->TryGetArrayField(F, A)) for (const auto& V : *A) { const TArray<TSharedPtr<FJsonValue>>* W; if (!V->AsObject()->TryGetArrayField(TEXT("path"), W) || W->Num() < 2) continue; TArray<FVector>& L = R.AddDefaulted_GetRef(); for (const auto& X : *W) { const auto& C3 = X->AsObject()->GetArrayField(TEXT("v")); L.Add(FVector(C3[0]->AsNumber(), C3[2]->AsNumber(), C3[1]->AsNumber())); } const TArray<TSharedPtr<FJsonValue>>& Fa = V->AsObject()->GetObjectField(TEXT("face"))->GetArrayField(TEXT("v")); Fc.Add(FVector(Fa[0]->AsNumber(), Fa[2]->AsNumber(), V->AsObject()->GetStringField(TEXT("kind")) == TEXT("escape") ? 1. : 0.)); } return R;
}
const TArray<FVector>& ADHTown::Faces(FIntPoint C) { const FString Own = FString::Printf(TEXT("cell_%d_%d"), C.X, C.Y); Climbs(C); return Looks.FindOrAdd(C == FIntPoint(0, 0) ? FString(TEXT("home")) : Find(Own) ? Own : FString::Printf(TEXT("block%d"), KindAt(C))); }
FTransform ADHTown::CellFrame(FIntPoint C) const { return FTransform(FRotator(0., Turned(C) ? 180. : 0., 0.), CellAt(C)); }
UMaterialInterface* ADHTown::Lamp(int32 I) const { return Lamps.IsValidIndex(I) ? Lamps[I] : nullptr; }

FTransform ADHTown::Xf(const TArray<TSharedPtr<FJsonValue>>& A, int32 I)
{
	auto V = [&](int32 K) { return FVector(A[I + K]->AsNumber(), A[I + K + 2]->AsNumber(), A[I + K + 1]->AsNumber()); }; FVector X = V(0), Y = V(6), Z = V(3); FVector S(X.Size(), Y.Size(), Z.Size()); if ((FVector::CrossProduct(X, Y) | Z) < 0.) { S.X = -S.X; X = -X; }
	return FTransform(FQuat(FMatrix(X.GetSafeNormal(), Y.GetSafeNormal(), Z.GetSafeNormal(), FVector::ZeroVector)).GetNormalized(), V(9) * 100., S);
}
static TSharedPtr<FJsonObject> ReadBook(const TCHAR* Name) { FString T; TSharedPtr<FJsonObject> B; FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Data") / Name)); FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), B); return B; }

void ADHTown::Load()
{
	const double T0 = FPlatformTime::Seconds(); Book = ReadBook(TEXT("story.json")); const TSharedPtr<FJsonObject> B = ReadBook(TEXT("city.json")); if (!B) { UE_LOG(LogTemp, Error, TEXT("No city.json")); return; }
	for (const auto& V : B->GetArrayField(TEXT("lamps"))) LampNames.Add(V->AsString()); for (const FString& N : LampNames) { UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Mat/I/%s.%s"), *N, *N)); Lamps.Add(M ? UMaterialInstanceDynamic::Create(M, this) : nullptr); }
	auto Colour = [](const TArray<TSharedPtr<FJsonValue>>& A) { auto L = [](double X) { return float(X <= .04045 ? X / 12.92 : FMath::Pow((X + .055) / 1.055, 2.4)); }; return FLinearColor(L(A[0]->AsNumber()), L(A[1]->AsNumber()), L(A[2]->AsNumber()), A.Num() > 3 ? A[3]->AsNumber() : 1.); };
	for (const auto& It : B->GetObjectField(TEXT("sets"))->Values)
	{
		TSharedPtr<FDHSet> S = MakeShared<FDHSet>(); S->Name = FString(It.Key); const TSharedPtr<FJsonObject> O = It.Value->AsObject();
		for (const auto& V : O->GetArrayField(TEXT("m"))) { const auto Q = V->AsObject(); FDHPart& P = S->Parts.AddDefaulted_GetRef(); P.Name = Q->GetStringField(TEXT("n")); P.Big = Q->GetNumberField(TEXT("big")); P.Per = Q->GetIntegerField(TEXT("c")); const auto& X = Q->GetArrayField(TEXT("x")); for (int32 I = 0; I < X.Num(); I += 12) P.At.Add(Xf(X, I)); for (const auto& F : Q->GetArrayField(TEXT("q"))) P.Custom.Add(F->AsNumber()); }
		S->Parts.StableSort([](const FDHPart& L, const FDHPart& R) { return L.Big > R.Big; });
		for (const auto& V : O->GetArrayField(TEXT("l"))) { const auto Q = V->AsObject(); FDHLight& L = S->Lights.AddDefaulted_GetRef(); L.bSpot = Q->GetIntegerField(TEXT("s")) > 0; L.At = Xf(Q->GetArrayField(TEXT("x"))); const FVector F = -L.At.GetUnitAxis(EAxis::Y); if (L.bSpot) { L.At = FTransform(F.Rotation(), L.At.GetLocation() + F * 45.); } else L.At = FTransform(L.At.GetLocation());
			FLinearColor C = Colour(Q->GetArrayField(TEXT("c"))); const float M = FMath::Max3(FMath::Max(C.R, C.G), C.B, 1e-4f); const float E = Q->GetNumberField(TEXT("e")); L.Colour = C * (1.f / M); L.Bright = E * PI * M * (L.bSpot ? 5.f : 1.5f); L.Reach = Q->GetNumberField(TEXT("r")) * 115.f; L.Angle = Q->GetNumberField(TEXT("a")); L.bShadow = Q->GetIntegerField(TEXT("h")) > 0 || E > 5.f; if (S->Name == TEXT("fur_shake")) L.Bright *= L.bSpot ? .09f : .4f; /* it hangs right over somebody's head */ else if (S->Name == TEXT("lot0")) L.Bright *= 1.9f; else if (S->Name.StartsWith(TEXT("ramp"))) L.Bright *= 2.2f; else if (S->Name == TEXT("cell_-4_4")) L.Bright *= 1.5f; else if (S->Name.StartsWith(TEXT("bus_"))) L.Bright *= .5f; }
		for (const auto& V : O->GetArrayField(TEXT("d"))) { const auto Q = V->AsObject(); FDHDecal& D = S->Decals.AddDefaulted_GetRef(); const FTransform X = Xf(Q->GetArrayField(TEXT("x"))); const auto& Z = Q->GetArrayField(TEXT("s")); D.At = FTransform(FRotationMatrix::MakeFromXZ(-X.GetUnitAxis(EAxis::Z), -X.GetUnitAxis(EAxis::Y)).ToQuat(), X.GetLocation()); D.Size = FVector(Z[1]->AsNumber(), Z[0]->AsNumber(), Z[2]->AsNumber()) * 50.; D.Name = Q->GetStringField(TEXT("n")); }
		for (const auto& V : O->GetArrayField(TEXT("t"))) { const auto Q = V->AsObject(); FDHSign& G = S->Signs.AddDefaulted_GetRef(); const FTransform X = Xf(Q->GetArrayField(TEXT("x"))); G.At = FTransform(FRotationMatrix::MakeFromXZ(X.GetUnitAxis(EAxis::Y), X.GetUnitAxis(EAxis::Z)).ToQuat(), X.GetLocation()); G.Text = Q->GetStringField(TEXT("t")); G.High = Q->GetNumberField(TEXT("h")); G.Colour = Colour(Q->GetArrayField(TEXT("c"))); }
		for (const auto& V : O->GetArrayField(TEXT("b"))) { const auto& A = V->AsArray(); FTransform X = Xf(A); const FVector Z(A[12]->AsNumber() * FMath::Abs(X.GetScale3D().X), A[14]->AsNumber() * FMath::Abs(X.GetScale3D().Y), A[13]->AsNumber() * FMath::Abs(X.GetScale3D().Z)); X.SetScale3D(FVector(1.)); if (Z.X > 1000. && Z.Z < 1.01 && X.GetLocation().Z < -49.) continue; /* the ground under everything: Cover lays it, with the holes */ if (FMath::Abs(X.GetLocation().Y - 59978.) < 5. && Z.X > 200. && Z.Z < .3) continue; /* the beam along the edge of the pier: a car rolls over it, and in */ S->Boxes.Add({ X, Z * 100. }); }
		for (const auto& V : O->GetArrayField(TEXT("p"))) S->Parking.Add(Xf(V->AsArray())); Sets.Add(S->Name, S);
	}
	for (const auto& V : B->GetArrayField(TEXT("doors"))) { const auto Q = V->AsObject(); FDHDoorPlan& D = DoorPlans.AddDefaulted_GetRef(); D.Set = Q->GetStringField(TEXT("set")); D.Mesh = Q->GetStringField(TEXT("mesh")); D.Kind = Q->GetStringField(TEXT("kind")); D.Title = Q->GetStringField(TEXT("title")); D.At = Xf(Q->GetArrayField(TEXT("xf"))); D.Wide = Q->GetNumberField(TEXT("wide")); D.Tall = Q->GetNumberField(TEXT("tall")); if (TSharedPtr<FDHSet> Own = Find(D.Set)) { const FVector Mid = D.At.TransformPosition(FVector(D.Kind == TEXT("roll") ? 0. : D.Wide * 50., 0., D.Tall * 50.)); const int32 Cut = Own->Boxes.RemoveAll([&](const auto& O) { return FVector::Dist(O.Key.GetLocation(), Mid) < 25. && FMath::Abs(O.Value.Z - D.Tall * 100.) < 12.; }); if (!Cut) UE_LOG(LogTemp, Display, TEXT("TOWN door %s had no shut copy"), *D.Mesh); } } // what the leaf itself stopped was in the book as well, shut for good
	if (TSharedPtr<FDHSet> Tn = Find(TEXT("up_tunnel"))) // the shelf in front of the way down hangs on a hidden hinge: it is a door of its own
	{
		const FVector At(4441., -406., 3.); TSharedPtr<FDHSet> Sh = MakeShared<FDHSet>(); Sh->Name = TEXT("shelf"); for (int32 I = Tn->Parts.Num() - 1; I >= 0; I--) if (Tn->Parts[I].At.Num() && FVector::Dist(Tn->Parts[I].At[0].GetLocation(), At) < 2.) { FDHPart Q = Tn->Parts[I]; for (FTransform& X : Q.At) X.AddToTranslation(-At); Sh->Parts.Add(Q); Tn->Parts.RemoveAt(I); }
		const int32 Cut = Tn->Boxes.RemoveAll([&](const auto& O) { return FVector::Dist(O.Key.GetLocation(), At + FVector(102., 19., 107.)) < 12. && O.Value.X < 215.; }); UE_LOG(LogTemp, Display, TEXT("TOWN the shelf: %d parts, %d solid"), Sh->Parts.Num(), Cut); Sets.Add(Sh->Name, Sh); FDHDoorPlan& D = DoorPlans.AddDefaulted_GetRef(); D.Set = TEXT("up_tunnel"); D.Mesh = D.Kind = TEXT("shelf"); D.At = FTransform(At); D.Wide = 2.04f; D.Tall = 2.15f;
	}
	UE_LOG(LogTemp, Display, TEXT("TOWN %d sets read in %.2f s"), Sets.Num(), FPlatformTime::Seconds() - T0);
}

bool ADHTown::Ask(FDHSet& S, bool bNow)
{
	if (S.bAsked) return true; S.bAsked = true; TArray<FSoftObjectPath> A; for (const FDHPart& P : S.Parts) A.Add(FSoftObjectPath(FString::Printf(TEXT("/Game/City/%s.%s"), *P.Name, *P.Name))); if (!A.Num()) return true;
	S.Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(A, FStreamableDelegate(), FStreamableManager::DefaultAsyncLoadPriority, true); if (bNow && S.Handle) S.Handle->WaitUntilComplete(); return true;
}
ADHPiece* ADHTown::Standing(const FString& Name) const { const TObjectPtr<ADHPiece>* P = Fixed.Find(Name); return P && IsValid(*P) ? P->Get() : nullptr; }
ADHPiece* ADHTown::Put(const FString& Name, const FTransform& At, bool bNow)
{
	if (ADHPiece* P = Standing(Name)) return P; const TSharedPtr<FDHSet> S = Find(Name); if (!S) { UE_LOG(LogTemp, Warning, TEXT("No set called %s"), *Name); return nullptr; } Ask(*S, bNow); ADHPiece* P = GetWorld()->SpawnActor<ADHPiece>(); P->SetActorTransform(At); P->Set = S; Fixed.Add(Name, P); if (bNow) P->Work(1e18);
	for (const FDHDoorPlan& D : DoorPlans) if (D.Set == Name) { ADHDoor* Q = GetWorld()->SpawnActor<ADHDoor>(); FDHDoorPlan X = D; X.At = D.At * At; Q->Setup(X); Doors.Add(Q); }
	return P;
}
void ADHTown::Take(const FString& Name) { if (ADHPiece* P = Standing(Name)) { P->Destroy(); Fixed.Remove(Name); } }

/** The ground of one block and its streets: flat, but for the holes with stairs in them. */
void ADHTown::Cover(FIntPoint C)
{
	const FVector2D O(C.X * PX, C.Y * PZ); TArray<FBox2D> R = { FBox2D(O - FVector2D(PX, PZ) * .5, O + FVector2D(PX, PZ) * .5) };
	for (const FBox2D& H : Holes) for (int32 I = R.Num() - 1; I >= 0; I--) if (R[I].Intersect(H)) { const FBox2D Q = R[I]; R.RemoveAt(I); auto Add = [&](double X0, double Y0, double X1, double Y1) { if (X1 - X0 > .5 && Y1 - Y0 > .5) R.Add(FBox2D(FVector2D(X0, Y0), FVector2D(X1, Y1))); }; const double A = FMath::Max(Q.Min.X, H.Min.X), B = FMath::Min(Q.Max.X, H.Max.X); Add(Q.Min.X, Q.Min.Y, A, Q.Max.Y); Add(B, Q.Min.Y, Q.Max.X, Q.Max.Y); Add(A, Q.Min.Y, B, FMath::Max(Q.Min.Y, H.Min.Y)); Add(A, FMath::Min(Q.Max.Y, H.Max.Y), B, Q.Max.Y); }
	TArray<TPair<FTransform, FVector>> B; for (const FBox2D& Q : R) B.Add({ FTransform(FVector(Q.GetCenter(), -50.)), FVector(Q.GetSize(), 100.) }); UDHBoxes* F = NewObject<UDHBoxes>(this); F->Setup = Solids(F, B); F->Around = FBox(FVector(O - FVector2D(PX, PZ) * .5, -100.), FVector(O + FVector2D(PX, PZ) * .5, 0.)); F->RegisterComponent(); Floors.Add(C, F);
}

void ADHTown::Lay(FIntPoint C)
{
	auto Make = [&](const FString& Name, const FTransform& At) { const TSharedPtr<FDHSet> S = Find(Name); if (!S) return (ADHPiece*)nullptr; Ask(*S, false); ADHPiece* P = GetWorld()->SpawnActor<ADHPiece>(); P->SetActorTransform(At); P->Set = S; P->bLit = bPower; return P; };
	if (!Floors.Contains(C)) Cover(C); if (!Tiles.Contains(C) && C.Y <= Edge) if (ADHPiece* P = Make(TEXT("tile"), FTransform(CellAt(C)))) Tiles.Add(C, P);
	if (!Blocks.Contains(C) && C.Y <= Edge && !(C.X == 0 && FMath::Abs(C.Y) <= 1)) { const FString Own = FString::Printf(TEXT("cell_%d_%d"), C.X, C.Y); if (ADHPiece* P = Make(Sets.Contains(Own) ? Own : FString::Printf(TEXT("block%d"), KindAt(C)), CellFrame(C))) Blocks.Add(C, P); }
}

void ADHTown::BeginPlay()
{
	Super::BeginPlay(); Load();
	const TSharedPtr<FJsonObject>* None = nullptr; if (Book && Book->HasTypedField<EJson::Array>(TEXT("holes"))) for (const auto& V : Book->GetArrayField(TEXT("holes"))) { const auto& A = V->AsObject()->GetArrayField(TEXT("r")); const FVector2D O(A[0]->AsNumber(), A[1]->AsNumber()), S(A[2]->AsNumber(), A[3]->AsNumber()); Holes.Add(FBox2D(O * 100., (O + S) * 100.)); }
	Holes.Add(FBox2D(FVector2D(39100., 9950.), FVector2D(43600., 10850.))); Holes.Add(FBox2D(FVector2D(-52200., 33750.), FVector2D(-47600., 34650.))); // down to the two lots
	for (const FBox2D& Sea : { FBox2D(FVector2D(-11800., 60010.), FVector2D(11800., 120000.)), FBox2D(FVector2D(-300000., 54010.), FVector2D(-11800., 120000.)), FBox2D(FVector2D(11800., 54010.), FVector2D(300000., 120000.)) }) Holes.Add(Sea); // the harbor is no floor
	Put(TEXT("home")); Put(TEXT("garage")); Put(TEXT("under_street"));
	for (int32 I = -Edge - 1; I <= Edge; I++) { auto Close = [&](const FVector& At, double Yaw) { FString N = FString::Printf(TEXT("closure#%d"), Closures.Num()); if (TSharedPtr<FDHSet> S = Find(TEXT("closure"))) { Ask(*S, false); ADHPiece* P = GetWorld()->SpawnActor<ADHPiece>(); P->SetActorTransform(FTransform(FRotator(0., -Yaw, 0.), At * 100.)); P->Set = S; Closures.Add(P); } }; for (double S : { -1., 1. }) Close(FVector(S * (EX + 15.), 40. + I * 80., 0.), 90. * S); Close(FVector(66. + I * 132., -EZ - 15., 0.), 180.); }
	Put(TEXT("pier"));
}
bool ADHTown::Loaded(const FVector& P) const { const FIntPoint C = CellOf(P); return Floors.Contains(C); }
bool ADHTown::Carries(const FVector& P, const AActor* Not) const
{
	if (!Loaded(P)) return false; if (P.Z > -100. || P.Y > 54000.) return true; /* the harbor is no floor */ FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHCarries), false, Not); return GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0, 0, 60.), P - FVector(0, 0, 900.), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
}
void ADHTown::Along(UMeshComponent* M)
{
	if (!M) return; UMaterialInterface* Mv = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_SurfaceAlong.M_SurfaceAlong")); if (!Mv) return;
	for (int32 I = 0; I < M->GetNumMaterials(); I++) if (UMaterialInterface* Old = M->GetMaterial(I)) if (const UMaterial* Bs = Old->GetMaterial()) if (Bs->GetFName() == TEXT("M_Surface")) { UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mv, M); if (UMaterialInstance* In = Cast<UMaterialInstance>(Old)) D->K2_CopyMaterialInstanceParameters(In); M->SetMaterial(I, D); }
}
void ADHTown::Fill(const FVector& P, double Seconds) { Here = FIntPoint(9999, 9999); (void)P; Look = 0.f; (void)Seconds; bReady = false; }

void ADHTown::Tick(float Dt)
{
	Super::Tick(Dt); APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return; FVector P; FRotator R; PC->GetPlayerViewPoint(P, R); if (ADHNick* N = Cast<ADHNick>(PC->GetPawn())) if (PC->GetViewTarget() == N) P = N->Where();
	const FIntPoint C = CellOf(P); const int32 NX = 2, NZ = 3;
	if (C != Here && (Here.X == 9999 || FMath::Abs(P.X / PX - Here.X) > .56 || FMath::Abs(P.Y / PZ - Here.Y) > .56))
	{
		Here = C; auto Sweep = [&](TMap<FIntPoint, TObjectPtr<ADHPiece>>& M) { for (auto It = M.CreateIterator(); It; ++It) { const FIntPoint D = It.Key() - C; if (FMath::Abs(D.X) > NX || FMath::Abs(D.Y) > NZ) { It.Value()->Destroy(); It.RemoveCurrent(); } else It.Value()->SetFar(FMath::Abs(D.X) > 1 || FMath::Abs(D.Y) > 1); } };
		Sweep(Blocks); Sweep(Tiles); for (auto It = Floors.CreateIterator(); It; ++It) { const FIntPoint D = It.Key() - C; if (FMath::Abs(D.X) > NX || FMath::Abs(D.Y) > NZ) { It.Value()->DestroyComponent(); It.RemoveCurrent(); } }
		for (int32 X = -NX; X <= NX; X++) for (int32 Y = -NZ; Y <= NZ; Y++) { const FIntPoint K = C + FIntPoint(X, Y); Lay(K); const bool bFar = FMath::Abs(X) > 1 || FMath::Abs(Y) > 1; for (auto* M : { &Blocks, &Tiles }) if (TObjectPtr<ADHPiece>* Q = M->Find(K)) (*Q)->SetFar(bFar); }
	}
	// a little at a time, the nearest first
	TArray<ADHPiece*> Todo; auto See = [&](ADHPiece* Q) { if (IsValid(Q) && !Q->bDone) Todo.Add(Q); }; for (auto& K : Fixed) See(K.Value); for (auto& K : Tiles) See(K.Value); for (auto& K : Blocks) See(K.Value); for (ADHPiece* Q : Closures) if (IsValid(Q) && FVector::Dist2D(Q->GetActorLocation(), P) < 26000.) See(Q);
	Todo.Sort([&](const ADHPiece& A, const ADHPiece& B) { return FVector::DistSquared2D(A.GetActorLocation(), P) < FVector::DistSquared2D(B.GetActorLocation(), P); }); const double Until = FPlatformTime::Seconds() + (bReady ? P.Z < -300. ? .004 : .0016 : .05); bool bAll = true;
	for (ADHPiece* Q : Todo) { if (!Q->Work(Until)) bAll = false; if (FPlatformTime::Seconds() > Until) { bAll = false; break; } } bSettled = bAll; if (bAll && !bReady) { bReady = true; UE_LOG(LogTemp, Display, TEXT("TOWN ready after %.1f s"), GetWorld()->GetRealTimeSeconds()); }
}
void ADHTown::Parks(FIntPoint C, TArray<FTransform>& Out) const
{
	if (C.X == 0 && FMath::Abs(C.Y) <= 1) { if (C == FIntPoint(0, 0)) if (TSharedPtr<FDHSet> S = Find(TEXT("home"))) Out.Append(S->Parking); return; } if (FMath::Abs(C.X) > Edge || FMath::Abs(C.Y) > Edge) return;
	const TSharedPtr<FDHSet> Own = Find(FString::Printf(TEXT("cell_%d_%d"), C.X, C.Y)); if (Own) return; const TSharedPtr<FDHSet> S = Find(FString::Printf(TEXT("block%d"), KindAt(C))); if (S) for (const FTransform& T : S->Parking) Out.Add(T * CellFrame(C));
	if (KindAt(C) == 4) // the parking garage: five rows of stalls, and most of them taken
	{
		struct FRow { double X0; int32 N; double Head, Dir, Lo, Hi; }; /* between Lo and Hi nobody parks: the way in, the booth */ static const FRow Rw[] = { { -41.25, 30, -14.8, 1., 99., 99. }, { -41.25, 30, 1.2, -1., -6., 6. }, { -55., 40, 3., 1., -7., 7. }, { -55., 40, 19.4, -1., -7., 7. }, { -55., 40, 19.4, 1., -7., 17. } }; const FTransform F = CellFrame(C); const int32 N0 = Out.Num();
		for (int32 R = 0; R < UE_ARRAY_COUNT(Rw); R++) for (int32 I = 0; I < Rw[R].N; I++) { const double X = Rw[R].X0 + (I + .5) * 2.75; if ((X > Rw[R].Lo && X < Rw[R].Hi) || HashCombine(GetTypeHash(C.X * 131 + C.Y), GetTypeHash(R * 101 + I)) % 100 >= 62) continue; const FVector P = F.TransformPosition(FVector(X, Rw[R].Head + Rw[R].Dir * 2.85, .15) * 100.); bool bTaken = false; for (int32 K = 0; K < N0 && !bTaken; K++) bTaken = FVector::Dist2D(Out[K].GetLocation(), P) < 150.; if (!bTaken) Out.Add(FTransform(FRotator(0., Rw[R].Dir > 0. ? 0. : 180., 0.), FVector(X, Rw[R].Head + Rw[R].Dir * 2.85, .15) * 100.) * F); }
	}
}
void ADHTown::Power(bool bOn) { bPower = bOn; for (auto* M : { &Blocks, &Tiles }) for (auto& K : *M) if (IsValid(K.Value)) K.Value->SetLit(bOn); for (const TCHAR* N : { TEXT("home"), TEXT("pier") }) if (ADHPiece* P = Standing(N)) P->SetLit(bOn); }
