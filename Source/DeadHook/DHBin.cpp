#include "DHBin.h"
#include "DHCity.h"
#include "DHGarage.h"
#include "DHHaul.h"
#include "DHKeep.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHThing.h"
#include "DHTown.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

static constexpr double Lift = 1.5, Axle = .5, Reach = 1.;
static FVector Our(double X, double Y, double Z) { return FVector(-Z, X, Y) * 100.; } // from the old space: right, up, back

ADHBin::ADHBin() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostPhysics; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable); }
TArray<ADHPerson*> ADHBin::In() const { TArray<ADHPerson*> R; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Mood == ADHPerson::Stowed && It->Bin == this) R.Add(*It); R.Sort([](const ADHPerson& A, const ADHPerson& B) { return A.LiesNo < B.LiesNo; }); return R; }
TArray<ADHThing*> ADHBin::Things() const { TArray<ADHThing*> R; for (TActorIterator<ADHThing> It(GetWorld()); It; ++It) if (It->Bin == this) R.Add(*It); return R; }

// ---- the lids -----------------------------------------------------------------------------------------------------------------
/** The two lids that were baked into the block are hidden, and two that move hang there instead. */
void ADHBin::Lids(ADHPiece* P)
{
	Of = P; for (int32 K = 0; K < 2; K++)
	{
		const FVector At = GetActorTransform().TransformPosition(Our(-.64, 1.29, K ? .54 : -.54)); for (UStaticMeshComponent* M : P->Meshes)
		{
			UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(M); if (!IsValid(M) || !M->GetStaticMesh() || (!I && FVector::Dist(M->GetComponentLocation(), At) > 3.)) continue; int32 No = -1; FTransform X = M->GetComponentTransform(); if (I) { for (int32 J = 0; J < I->GetInstanceCount() && No < 0; J++) { I->GetInstanceTransform(J, X, true); if (FVector::Dist(X.GetLocation(), At) < 3.) No = J; } if (No < 0) continue; }
			UStaticMeshComponent* F = NewObject<UStaticMeshComponent>(this); F->SetupAttachment(RootComponent); F->SetStaticMesh(M->GetStaticMesh()); for (int32 J = 0; J < M->GetNumMaterials(); J++) F->SetMaterial(J, M->GetMaterial(J)); F->SetCollisionEnabled(ECollisionEnabled::NoCollision); F->SetMobility(EComponentMobility::Movable); F->SetCullDistance(7000.f); F->RegisterComponent(); ADHTown::Along(F); F->SetRelativeLocation(Our(-.64, 1.29, K ? .54 : -.54)); Flaps.Add(F);
			if (I) { X.SetLocation(FVector(X.GetLocation().X, X.GetLocation().Y, -9000.)); X.SetScale3D(FVector(.0001)); I->UpdateInstanceTransform(No, X, true, true, true); } else M->SetVisibility(false); break;
		}
	}
	Pose();
}
void ADHBin::Pose() { for (int32 I = 0; I < Flaps.Num(); I++) Flaps[I]->SetRelativeRotation(FQuat(FVector::ZAxisVector, UE_DOUBLE_HALF_PI) * FQuat(FVector(0, -1, 0), Lift * FMath::SmoothStep(0.f, 1.f, Up[I]))); }
void ADHBin::Swing(bool bOn) { if (bWagon) return; bOpen = bOn; if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("clank"), GetActorLocation() + FVector(0, 0, 120.), .5f, .7f); }
/** This piece of the city goes away, with whatever was thrown in here. */
void ADHBin::Empty() { ADHCity* C = ADHCity::Get(this); for (ADHPerson* P : In()) { if (C) C->People.Remove(P); P->Destroy(); } for (ADHThing* T : Things()) T->Destroy(); }

// ---- the wagon ----------------------------------------------------------------------------------------------------------------
/** Low sides of boards, a red bed, four small wheels, and a handle that goes to whichever end he stands at. */
void ADHBin::Build()
{
	bWagon = true; auto Mt = [](const TCHAR* W) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Cars/Mat/%s.%s"), W, W)); };
	auto Bit = [&](USceneComponent* On, const TCHAR* Shape, const FVector& Mid, const FVector& Sz, const TCHAR* M, const FRotator& R = FRotator::ZeroRotator) { UStaticMeshComponent* Q = NewObject<UStaticMeshComponent>(this); Q->SetupAttachment(On); Q->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape))); Q->SetMaterial(0, Mt(M)); Q->SetCollisionEnabled(ECollisionEnabled::NoCollision); Q->SetMobility(EComponentMobility::Movable); Q->SetCullDistance(9000.f); Q->RegisterComponent(); Q->SetRelativeLocationAndRotation(Our(Mid.X, Mid.Y, Mid.Z), R); Q->SetRelativeScale3D(R.IsNearlyZero() ? FVector(Sz.Z, Sz.X, Sz.Y) : Sz); };
	Bit(RootComponent, TEXT("Cube"), FVector(0, Deck - .08, 0), FVector(Hw * 2., .08, Hl * 2.), TEXT("Paint_muscle")); for (int32 I = 0; I < 6; I++) Bit(RootComponent, TEXT("Cube"), FVector(-Hw + .14 + I * .245, Deck - .02, 0), FVector(.235, .04, Hl * 2. - .04), TEXT("P_wood"));
	for (double S : { -1., 1. })
	{
		for (double Y : { .105, .255 }) { Bit(RootComponent, TEXT("Cube"), FVector(S * (Hw - .02), Deck + Y, 0), FVector(.03, .11, Hl * 2.), TEXT("P_wood")); Bit(RootComponent, TEXT("Cube"), FVector(0, Deck + Y, S * (Hl - .02)), FVector(Hw * 2., .11, .03), TEXT("P_wood")); }
		for (double Z : { -Hl + .03, 0., Hl - .03 }) Bit(RootComponent, TEXT("Cube"), FVector(S * Hw, Deck + .14, Z), FVector(.03, .40, .05), TEXT("P_steel")); Bit(RootComponent, TEXT("Cube"), FVector(0, .26, S * Axle), FVector(.9, .14, .08), TEXT("P_steel")); Bit(RootComponent, TEXT("Cylinder"), FVector(0, .18, S * Axle), FVector(.036, .036, Hw * 2. - .2), TEXT("P_steel"), FRotator(0., 0., 90.));
		for (double X : { -1., 1. }) { USceneComponent* W = NewObject<USceneComponent>(this); W->SetupAttachment(RootComponent); W->RegisterComponent(); W->SetRelativeLocation(Our(X * (Hw - .10), .18, S * Axle)); Wheels.Add(W); Bit(W, TEXT("Cylinder"), FVector(0), FVector(.36, .36, .09), TEXT("P_tire"), FRotator(0., 0., 90.)); Bit(W, TEXT("Cylinder"), FVector(0), FVector(.20, .20, .11), TEXT("Paint_muscle"), FRotator(0., 0., 90.)); Bit(W, TEXT("Cube"), FVector(0), FVector(.125, .05, .05), TEXT("P_steel")); }
	}
	Tongue = NewObject<USceneComponent>(this); Tongue->SetupAttachment(RootComponent); Tongue->RegisterComponent(); Bit(Tongue, TEXT("Cylinder"), FVector(0, 0, -.475), FVector(.032, .032, .95), TEXT("P_steel"), FRotator(90., 0., 0.)); Bit(Tongue, TEXT("Cylinder"), FVector(0, 0, -.95), FVector(.038, .038, .26), TEXT("P_steel"), FRotator(0., 0., 90.));
	Solid = NewObject<UBoxComponent>(this); Solid->SetupAttachment(RootComponent); Solid->SetMobility(EComponentMobility::Movable); Solid->SetBoxExtent(FVector(Hl, Hw, .35) * 100.); Solid->SetCollisionProfileName(TEXT("BlockAllDynamic")); Solid->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); Solid->SetCanEverAffectNavigation(false); Solid->RegisterComponent(); Solid->SetRelativeLocation(FVector(0, 0, 42.));
}
void ADHBin::GoHome() { bHeld = false; SetActorLocationAndRotation(UDHGarage::At(-.82, 11.2), FRotator(0., 90., 0.)); if (UDHState* S = UDHState::Get(this)) for (const TCHAR* K : { TEXT("wagon_x"), TEXT("wagon_y"), TEXT("wagon_z"), TEXT("wagon_yaw") }) S->Times.Remove(K); }
double ADHBin::Gap(const FVector& P, double* End) const { const FVector L = GetActorTransform().InverseTransformPosition(P) * .01; if (End) *End = L.X; return FVector2D(FMath::Max(0., FMath::Abs(L.X) - (bWagon ? Hl : 1.12)), FMath::Max(0., FMath::Abs(L.Y) - (bWagon ? Hw : .65))).Size(); }
void ADHBin::Take(const ADHNick* N) { double E = 0.; Gap(N->GetActorLocation(), &E); Front = E < 0. ? -1. : 1.; bHeld = true; Stuck = 0.f; if (UDHState* S = UDHState::Get(this)) S->Hand.Reset(); if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("clank"), GetActorLocation() + FVector(0, 0, 50.), .2f, 1.3f); }
void ADHBin::LetGo()
{
	bHeld = false; const FVector P = GetActorLocation(); if (UDHState* S = UDHState::Get(this)) { const bool bHome = P.Z < -230. || ADHKeep::InHouse(P); if (bHome) { S->Times.Add(TEXT("wagon_x"), P.X); S->Times.Add(TEXT("wagon_y"), P.Y); S->Times.Add(TEXT("wagon_z"), P.Z); S->Times.Add(TEXT("wagon_yaw"), GetActorRotation().Yaw); } else S->Times.Remove(TEXT("wagon_x")); S->Keep(); } if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("clank"), P + FVector(0, 0, 30.), .2f);
}
/** Whether it could stand there without being in a wall, a car or a crate. Its corners may brush the walls, by the elevator most of all. */
bool ADHBin::Free(const FTransform& T) const
{
	const FVector2D Uv(42.2 - T.GetLocation().X * .01, T.GetLocation().Y * .01 + 4.); const bool bLift = Uv.X > -14.55 && Uv.X < 1.6 && Uv.Y > 14.7 && Uv.Y < 22.05 && T.GetLocation().Z > -100.; const double Trim = FMath::Max(bLift ? .45 : .30, .30 + .55 * Stuck); FCollisionQueryParams Q(SCENE_QUERY_STAT(DHWagon), false, this); if (const ADHCity* C = ADHCity::Get(this)) Q.AddIgnoredActor(C->Nick());
	FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_Vehicle); return !GetWorld()->OverlapAnyTestByObjectType(T.TransformPosition(FVector(0, 0, 55.)), T.GetRotation(), O, FCollisionShape::MakeBox(FVector(Hl - Trim * .5, Hw - Trim * .5, .25) * 100.), Q);
}
static double Off(const FTransform& T, const FTransform& G) { return FVector::Dist(T.GetLocation(), G.GetLocation()) * .01 + .6 * FMath::Abs(FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(T.Rotator().Yaw, G.Rotator().Yaw))); }
/** The way a trailer does. There is a grip at both ends: walk past it and it comes along the other way, without turning round. */
void ADHBin::Follow(ADHNick* N, float Dt)
{
	double E = 0.; const FVector Me = N->GetActorLocation(); Gap(Me, &E); if (E * Front < -Hl * .55) Front = -Front; const FVector At = GetActorLocation(), Fw = GetActorForwardVector() * Front, To(Me.X, Me.Y, At.Z), Ax = At - Fw * Axle * 100., L = To - Ax; const double Far = L.Size() * .01, Most = Axle + Hl + Reach; if (Far < .4) return; const FVector D = L.GetSafeNormal();
	if (Far > Most && ((To - At) | Fw) > 0.) // closer than that it stands still, so there is always a way past it
	{
		const FTransform G(FRotator(0., (D * Front).Rotation().Yaw, 0.), To - D * (Most - Axle) * 100.); if (Free(G) || !Free(GetActorTransform())) { SetActorTransform(G); Stuck = FMath::Max(0.f, Stuck - Dt); }
		else
		{
			for (int32 Go = 0; Go < 3; Go++) // round a corner: of all the small turns and shifts there is room for, the one that brings it nearest to where it should be
			{
				FTransform Best = GetActorTransform(); double Least = Off(Best, G) - .0005; for (double Tn : { 0., .05, -.05, .12, -.12 }) for (int32 I = 0; I < 9; I++) { const FVector By = I == 8 ? FVector(0) : FVector(4.5 * FMath::Cos(I * PI * .25), 4.5 * FMath::Sin(I * PI * .25), 0.); const FTransform T(FRotator(0., GetActorRotation().Yaw + FMath::RadiansToDegrees(Tn), 0.), GetActorLocation() + By); const double O = Off(T, G); if (O < Least && Free(T)) { Least = O; Best = T; } } SetActorTransform(Best);
			}
			Stuck = Off(GetActorTransform(), G) > .12 ? FMath::Min(1.f, Stuck + Dt) : FMath::Max(0.f, Stuck - Dt);
		}
	}
	const FVector Hk = GetActorLocation() - GetActorForwardVector() * Front * Axle * 100.; FVector Pl = (Me - Hk) * FVector(1, 1, 0); const double Over = Pl.Size() * .01 - Most - .25; if (Over > 0.) N->AddActorWorldOffset(-Pl.GetSafeNormal() * FMath::Min(Over, .12) * 100., true); // it holds him back when it cannot follow
	if (Tongue) { Tongue->SetRelativeLocation(FVector(Front * Hl * 100., 0., 32.)); const FVector Hd = Me - FVector(0, 0, 9.) - N->GetActorForwardVector() * 12. - Tongue->GetComponentLocation(); if (Hd.Size() > 20.) Tongue->SetWorldRotation(Hd.Rotation()); }
}
/** Onto the floor under it, also when that is the elevator's; and all of it onto the elevator before that moves. */
void ADHBin::Settle(float Dt)
{
	FVector P = GetActorLocation(); if (const UDHGarage* G = UDHGarage::Get(this)) { const FVector2D Uv(42.2 - P.X * .01, P.Y * .01 + 4.); if (G->Lift != G->LiftWant && Uv.X > -13.65 && Uv.X < -7.85 && Uv.Y > 15.6 && Uv.Y < 21.15 && FMath::Abs(P.Z - 3. - G->Lift * 100.) < 50.) { const double Yw = FMath::DegreesToRadians(GetActorRotation().Yaw), Cs = FMath::Abs(FMath::Cos(Yw)), Sn = FMath::Abs(FMath::Sin(Yw)), Hx = Hl * Cs + Hw * Sn + .1, Hy = Hl * Sn + Hw * Cs + .1; const FVector2D To(FMath::Clamp(Uv.X, -12.95 + Hx, -8.55 - Hx), FMath::Clamp(Uv.Y, 16.3 + Hy, 20.45 - Hy)); const FVector2D Q = Uv + (To - Uv).GetClampedToMaxSize(Dt * 2.); P.X = (42.2 - Q.X) * 100.; P.Y = (Q.Y - 4.) * 100.; } }
	FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHWagonFloor), false, this); if (const ADHCity* C = ADHCity::Get(this)) Q.AddIgnoredActor(C->Nick()); if (GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0, 0, 60.), P - FVector(0, 0, 600.), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) P.Z = FMath::FInterpConstantTo(P.Z, H.ImpactPoint.Z, double(Dt), H.ImpactPoint.Z > P.Z ? 200. : 400.); SetActorLocation(P);
	if (!bHeld && Tongue) Tongue->SetRelativeRotation(FMath::RInterpConstantTo(Tongue->GetRelativeRotation(), FRotator(-24., Front > 0. ? 0. : 180., 0.), Dt, 130.f));
}
void ADHBin::Tick(float Dt)
{
	Super::Tick(Dt); ADHCity* C = ADHCity::Get(this); ADHNick* N = C ? C->Nick() : nullptr; if (!N || Dt <= 0.f) return; Dt = FMath::Min(Dt, .1f);
	if (!bWagon) { const float G = bOpen ? 1.f : 0.f; if (Up[0] == G && Up[1] == G) return; if (bOpen && Up[0] == 0.f && Up[1] == 1.f && !bTouched) return; for (int32 I = 0; I < 2; I++) Up[I] = FMath::FInterpConstantTo(Up[I], G, Dt, 1.f / (.6f + I * .12f)); Pose(); if (!bOpen && Up[0] == G && Up[1] == G) C->Sound(TEXT("door_close"), GetActorLocation() + FVector(0, 0, 120.), .9f, .55f); return; }
	const double Away = FVector::Dist(GetActorLocation(), N->Where()); if (bHeld && (N->Car || N->Hp <= 0.f || N->Lies > 0.f || N->Busy() || Away > 600.)) LetGo(); if (Away > 18000. && !ADHKeep::InHouse(GetActorLocation()) && GetActorLocation().Z > -230. && !Load()) GoHome(); /* nobody steals a wagon like that; somebody brings it back */ const ADHTown* T = ADHTown::Get(this); if (Away > 4500. || !T || !T->Loaded(GetActorLocation())) return;
	if (bHeld != bPast) { bPast = bHeld; Solid->SetCollisionResponseToChannel(ECC_Pawn, bPast ? ECR_Ignore : ECR_Block); } /* there is no room to walk round it in the passage or the elevator */ const FVector Was = GetActorLocation(); if (bHeld) Follow(N, Dt); Settle(Dt);
	const double Al = (GetActorLocation() - Was) | GetActorForwardVector(); if (FMath::Abs(Al) > .02) { for (USceneComponent* W : Wheels) W->AddLocalRotation(FRotator(-FMath::RadiansToDegrees(Al / 18.), 0., 0.)); Rolled += FMath::Abs(Al); if (Rolled > 130.f) { Rolled = 0.f; C->Sound(TEXT("clank"), GetActorLocation() + FVector(0, 0, 20.), .07f, FMath::FRandRange(.5f, .65f)); } }
}

// ---- all of them --------------------------------------------------------------------------------------------------------------
UDHBins* UDHBins::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHBins>() : nullptr; }
float UDHBins::Slow() const { return FMath::Lerp(4.4f, 3.2f, FMath::Clamp(Wagon->Load() / 13.f, 0.f, 1.f)); }
void UDHBins::Tick(float Dt)
{
	ADHTown* T = ADHTown::Get(this); const ADHCity* C = ADHCity::Get(this); const UDHState* S = UDHState::Get(this); const ADHStory* Y = ADHStory::Get(this); if (!T || !T->Ready() || !C || !C->Nick() || !S || !Y || !T->Book) return; Look -= Dt; if (Look > 0.f) return; Look = .5f; const FVector Me = C->Nick()->Where();
	for (int32 I = All.Num() - 1; I >= 0; I--) { ADHBin* B = All[I]; if (!IsValid(B)) { All.RemoveAt(I); continue; } if (!B->Of.IsValid()) { B->Empty(); B->Destroy(); All.RemoveAt(I); } }
	if (!IsValid(Wagon) && S->bOwn && Y->Night <= 0 && Y->Phase == ADHStory::Play) { Wagon = GetWorld()->SpawnActor<ADHBin>(); Wagon->Build(); const float* X = S->Times.Find(TEXT("wagon_x")); if (X) { Wagon->SetActorLocationAndRotation(FVector(*X, S->Times.FindRef(TEXT("wagon_y")), S->Times.FindRef(TEXT("wagon_z"))), FRotator(0., S->Times.FindRef(TEXT("wagon_yaw")), 0.)); } else Wagon->GoHome(); } else if (IsValid(Wagon) && Y->Night > 0) { Wagon->Empty(); Wagon->Destroy(); Wagon = nullptr; }
	const TSharedPtr<FJsonObject>* P; if (!T->Book->TryGetObjectField(TEXT("places"), P)) return; TArray<ADHPiece*> L; T->Around(Me, L); const FIntPoint At = ADHTown::CellOf(Me);
	for (int32 Cx = -1; Cx <= 1; Cx++) for (int32 Cy = -1; Cy <= 1; Cy++)
	{
		const FIntPoint K = At + FIntPoint(Cx, Cy); const FString Nm = K == FIntPoint(0, 0) ? FString(TEXT("home")) : T->Find(FString::Printf(TEXT("cell_%d_%d"), K.X, K.Y)) ? FString() : FString::Printf(TEXT("block%d"), ADHTown::KindAt(K)); const TSharedPtr<FJsonObject>* Q; const TArray<TSharedPtr<FJsonValue>>* A; if (Nm.IsEmpty() || !(*P)->TryGetObjectField(Nm, Q) || !(*Q)->TryGetArrayField(TEXT("bins"), A)) continue; const FTransform Fr = T->Frame(K);
		for (const auto& V : *A)
		{
			const TArray<TSharedPtr<FJsonValue>>& X = V->AsObject()->GetArrayField(TEXT("t")); const FVector G = Fr.TransformPosition(FVector(X[9]->AsNumber(), X[11]->AsNumber(), X[10]->AsNumber()) * 100.); if (FVector::Dist(G, Me) > 7500. || All.ContainsByPredicate([&](const ADHBin* B) { return B->GetActorLocation().Equals(G, 5.); })) continue; const FVector W = Fr.TransformVectorNoScale(FVector(-X[6]->AsNumber(), -X[8]->AsNumber(), 0.));
			ADHPiece* On = nullptr; for (ADHPiece* Z : L) if (IsValid(Z) && Z->bDone && Z->Set && Z->Set->Name == Nm && FVector::Dist2D(Z->GetActorLocation(), Fr.GetLocation()) < 100.) On = Z; if (!On) continue; ADHBin* B = GetWorld()->SpawnActor<ADHBin>(G, FRotator(0., W.Rotation().Yaw, 0.)); B->Lids(On); All.Add(B);
		}
	}
}
ADHBin* UDHBins::Near(const FVector& P, double Within, const FVector* Fw) const
{
	ADHBin* Best = nullptr; auto Try = [&](ADHBin* B) { if (!IsValid(B) || FMath::Abs(B->GetActorLocation().Z + 91. - P.Z) > 140. || FVector::Dist2D(B->GetActorLocation(), P) > (Within + 1.4) * 100.) return; const double G = B->Gap(P); if (G < Within && (!Fw || ((B->GetActorLocation() - P).GetSafeNormal2D() | *Fw) > .25)) { Within = G; Best = B; } }; for (ADHBin* B : All) Try(B); Try(Wagon); return Best;
}
bool UDHBins::Caught(ADHPerson* P, const FVector& At, const FVector& V)
{
	auto Try = [&](ADHBin* B) { if (!IsValid(B) || (!B->bWagon && B->Up[0] + B->Up[1] < .9f) || FVector::DistSquared(B->GetActorLocation(), At) > 90000.) return false; const FVector L = B->GetActorTransform().InverseTransformPosition(At) * .01; const double Hx = B->bWagon ? ADHBin::Hl : 1.1, Hy = B->bWagon ? ADHBin::Hw : .65, Z0 = B->bWagon ? .3 : .6, Z1 = B->bWagon ? 1.6 : 1.85; if (V.Z > 50. || FMath::Abs(L.X) > Hx || FMath::Abs(L.Y) > Hy || L.Z < Z0 || L.Z > Z1 || FDHHaul::Free(B) < 0) return false; P->Dump(B); if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("clank"), At, .6f, .6f); return true; };
	for (ADHBin* B : All) if (Try(B)) return true; return Try(Wagon);
}
void UDHBins::Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	if (N->Car) return; const FVector Me = N->GetActorLocation(), Fw = N->GetActorForwardVector(); ADHBin* B = Near(Me, N->Carrying() ? 1.25 : 1.05, &Fw); ADHCity* C = ADHCity::Get(this); auto Law = [C, N] { if (C) C->Crime(.25f, N->GetActorLocation(), TEXT("Somebody saw what you put in there")); };
	if (!N->Carrying() && IsValid(Wagon) && FMath::Abs(Wagon->GetActorLocation().Z + 91. - Me.Z) < 80.) // at one of its two ends
	{
		const FVector L = Wagon->GetActorTransform().InverseTransformPosition(Me) * .01; const double Z = FMath::Abs(L.X); if (FMath::Abs(L.Y) < .75 && Z > ADHBin::Hl + .2 && Z < ADHBin::Hl + 1.7) { ADHBin* W = Wagon; auto Pull = [W, N] { if (IsValid(W)) W->Take(N); }; const TArray<ADHPerson*> On = W->In(); if (L.X * W->Front < 0. && On.Num()) { ADHPerson* P = On.Last(); E.Add({ TEXT("Take them off"), 0.f, 1.2, [N, P] { if (IsValid(P)) { P->Pick(N->GetRootComponent()); N->Body = P; } } }); F.Add({ TEXT("Pull from this end"), 0.f, 1.2, Pull }); } else E.Add({ TEXT("Pull the wagon"), 0.f, 1.2, Pull }); return; }
	}
	if (!B) return; FDHOffer::To(B->GetActorLocation() + FVector(0, 0, 80.)); const TCHAR* Nm = B->bWagon ? TEXT("wagon") : TEXT("dumpster");
	if (N->Body)
	{
		if (FDHHaul::Free(B) < 0) { E.Add({ TEXT("No room in there. Left click to throw"), 0.f, -1.4, [] {} }); return; }
		E.Add({ FString(B->bWagon ? TEXT("Pile them on the wagon") : TEXT("Throw in the dumpster")) + TEXT(". Left click to throw"), 0.f, -1.5, [N, B, C, Law] { ADHPerson* P = N->Body; if (!P || !IsValid(B)) return; if (!B->bWagon && B->Up[0] < .9f) { B->bTouched = true; B->Swing(true); } P->Dump(B); N->Body = nullptr; if (C) C->Sound(B->bWagon ? TEXT("bodyfall_0") : TEXT("bodyfall_1"), B->GetActorLocation() + FVector(0, 0, 80.), .6f, .8f); if (!B->bWagon) Law(); } }); return;
	}
	if (N->Thing) { E.Add({ FString::Printf(TEXT("Put the %s in the %s"), *N->Thing->Title, Nm), 0.f, .95, [N, B, C] { ADHThing* T = N->Thing; if (!T || !IsValid(B)) return; if (!B->bWagon && B->Up[0] < .9f) { B->bTouched = true; B->Swing(true); } if (!T->Dump(B)) { if (C) C->Tell(TEXT("No room in there")); return; } N->Thing = nullptr; if (C) C->Sound(TEXT("block_1"), B->GetActorLocation() + FVector(0, 0, 80.), .5f, .8f); } }); return; }
	if (!B->bWagon && (B->Up[0] < .5f || !B->bOpen)) E.Add({ TEXT("Open the dumpster"), 0.f, 1.7, [B] { if (IsValid(B)) { B->bTouched = true; B->Swing(true); } } });
	else
	{
		const TArray<ADHPerson*> On = B->In(); const TArray<ADHThing*> Th = B->Things(); auto Shut = [B] { if (IsValid(B)) { B->bTouched = true; B->Swing(false); } };
		if (On.Num()) { ADHPerson* P = On.Last(); E.Add({ B->bWagon ? TEXT("Take them off") : TEXT("Take them out"), 0.f, 1.7, [N, P] { if (IsValid(P)) { P->Pick(N->GetRootComponent()); N->Body = P; } } }); } else if (Th.Num()) { ADHThing* T = Th.Last(); E.Add({ TEXT("Take out the ") + T->Title, 0.f, 1.7, [N, T] { if (IsValid(T)) { T->Hold(N->GetRootComponent()); N->Thing = T; } } }); }
		if (!B->bWagon) (On.Num() || Th.Num() ? F : E).Add({ TEXT("Close the dumpster"), 0.f, On.Num() || Th.Num() ? 1.7 : 3.3, Shut });
	}
}
