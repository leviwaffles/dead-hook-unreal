#include "DHEdge.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHTown.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

// Sides: 0 west, 1 east, 2 north. The south is the harbor. The line runs through the police barriers that close the outermost streets.
static constexpr double LineX = (ADHTown::EX + 15.3) * 100., LineY = (ADHTown::EZ + 15.3) * 100., Bit = 4000., South = 60000.;
static FVector On(int32 Side, double Along, double Out, double Z) { return Side == 2 ? FVector(Along, -LineY - Out, Z) : FVector((Side ? 1. : -1.) * (LineX + Out), Along, Z); }
UDHEdge* UDHEdge::Get(const UObject* O) { const UWorld* W = O ? O->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHEdge>() : nullptr; }
double UDHEdge::Past(const FVector& P) { return FMath::Max(FMath::Abs(P.X) - LineX, -P.Y - LineY); }
void UDHEdge::Build()
{
	Rim = GetWorld()->SpawnActor<AActor>(); USceneComponent* R = NewObject<USceneComponent>(Rim); Rim->SetRootComponent(R); R->RegisterComponent();
	auto Put = [&](const FVector& Lo, const FVector& Hi) { UBoxComponent* B = NewObject<UBoxComponent>(Rim); B->SetupAttachment(R); B->SetBoxExtent((Hi - Lo) * .5); B->SetCollisionProfileName(TEXT("BlockAll")); B->SetCollisionObjectType(ECC_WorldStatic); B->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); B->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); B->RegisterComponent(); B->SetWorldLocation((Lo + Hi) * .5); };
	for (double S : { -1., 1. }) Put(FVector(S * (LineX + 100.) - 30., -LineY - 200., -60.), FVector(S * (LineX + 100.) + 30., South, 9000.)); Put(FVector(-LineX - 200., -LineY - 130., -60.), FVector(LineX + 200., -LineY - 70., 9000.));
}
/** Forty metres of the line: wherever nothing stands between the sidewalk and it, a wall is put up. */
void UDHEdge::Look(int32 Side, int32 I)
{
	const double From = I * Bit; const int32 N = 80; const double St = Bit / N; int32 Open = -1; UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); UMaterialInterface* Brick = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/I/K6.K6")); UMaterialInterface* Cap = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cars/Mat/P_steel.P_steel")); Looked++;
	for (int32 K = 0; K <= N; K++)
	{
		bool bGap = false; if (K < N) { bGap = true; for (double Z : { 50., 130. }) { FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHEdge), false, Rim); const double A = From + (K + .5) * St; if (GetWorld()->LineTraceSingleByObjectType(H, On(Side, A, -850., Z), On(Side, A, 15., Z), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) bGap = false; } }
		if (bGap && Open < 0) Open = K; if (bGap || Open < 0) continue;
		const double A0 = From + Open * St - 30., A1 = From + K * St + 30.; Open = -1; Walls++; auto Block = [&](double Z0, double Z1, double Deep, UMaterialInterface* M, bool bSolid) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Rim); C->SetupAttachment(Rim->GetRootComponent()); C->SetStaticMesh(Cube); if (M) C->SetMaterial(0, M); C->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); if (bSolid) C->SetCollisionObjectType(ECC_WorldStatic); C->RegisterComponent(); C->SetWorldLocation(On(Side, (A0 + A1) * .5, 15., (Z0 + Z1) * .5)); const double L = (A1 - A0) * .01; C->SetWorldScale3D(Side == 2 ? FVector(L, Deep, (Z1 - Z0) * .01) : FVector(Deep, L, (Z1 - Z0) * .01)); };
		Block(-20., 420., .30, Brick, true); Block(420., 430., .42, Cap, false); UE_LOG(LogTemp, Verbose, TEXT("EDGE side %d, %.0f to %.0f"), Side, A0, A1);
	}
}
void UDHEdge::Tick(float Dt)
{
	Super::Tick(Dt); ADHTown* T = ADHTown::Get(this); ADHCity* C = ADHCity::Get(this); ADHNick* N = C ? C->Nick() : nullptr; if (!T || !T->Ready() || !T->Settled() || !N) return; if (!Rim) Build(); const FVector Me = N->Where(); const double Ps = Past(Me); if (Ps < -14000.) return;
	if (Ps > 130. && Ps < 20000. && Me.Z > -60. && Me.Y < South && !N->Car && !N->Busy()) { const FVector To(FMath::Clamp(Me.X, -LineX + 1100., LineX - 1100.), FMath::Max(Me.Y, -LineY + 1100.), 110.); N->Put(To, N->GetActorRotation().Yaw); UE_LOG(LogTemp, Display, TEXT("EDGE back in from %s"), *Me.ToCompactString()); return; } // somebody who saved out there
	for (int32 Sd = 0; Sd < 3; Sd++)
	{
		const double Al = Sd == 2 ? Me.X : Me.Y; if (FMath::Abs(Sd == 2 ? Me.Y + LineY : Me.X - (Sd ? LineX : -LineX)) > 14000.) continue; const int32 I0 = FMath::FloorToInt32(Al / Bit);
		for (int32 D = 0; D < 3; D++) for (int32 S : { 1, -1 }) { const int32 I = I0 + D * S, Key = Sd * 1000 + I + 500; if (Done.Contains(Key) || (Sd == 2 ? FMath::Abs((I + .5) * Bit) > LineX : (I + .5) * Bit < -LineY || (I + .5) * Bit > 54000.)) continue; const FVector M = On(Sd, (I + .5) * Bit, -300., 50.); if (!T->Loaded(M) || !T->Loaded(On(Sd, I * Bit + 50., -300., 50.)) || !T->Loaded(On(Sd, (I + 1) * Bit - 50., -300., 50.)) || !T->Loaded(On(Sd, (I + .5) * Bit, 900., 50.))) { Since.Remove(Key); continue; } float& W = Since.FindOrAdd(Key); W += Dt; if (W < 3.f) continue; Done.Add(Key); Look(Sd, I); return; }
	}
}
