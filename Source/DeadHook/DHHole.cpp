#include "DHBus.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHStory.h"
#include "DHTown.h"
#include "DHUnder.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

// ---- down a manhole, with or without a bus ------------------------------------------------------------------------------------------
/** The iron covers that lie in every street, as the city was built: the middle of the nearest one. */
static bool Iron(const FVector& Me, double R, FVector& Out)
{
	static const FVector2D Each[] = { { -30., 41.6 }, { 14., 38.4 }, { 66.5, 12. } }, Home[] = { { 48., 40. }, { -22., -40.4 }, { 20., -38.6 } }; bool b = false; auto Try = [&](const FVector2D& P) { const double D = FVector2D::Distance(P * 100., FVector2D(Me)); if (D < R) { R = D; Out = FVector(P.X * 100., P.Y * 100., 2.); b = true; } };
	const int32 X = FMath::RoundToInt(Me.X / 13200.), Y = FMath::RoundToInt(Me.Y / 8000.); for (int32 I = X - 1; I <= X + 1; I++) for (int32 K = Y - 1; K <= Y + 1; K++) for (const FVector2D& P : Each) Try(P + FVector2D(I * 132., K * 80.)); for (const FVector2D& P : Home) Try(P); return b;
}
/** The covers right over the rails are ways down of their own. */
void ADHBus::Irons()
{
	for (int32 I = -2; I <= 2; I++) for (int32 K = -1; K <= 7; K++) for (const FVector2D& P : { FVector2D(-30., 41.6), FVector2D(14., 38.4), FVector2D(66.5, 12.) })
	{
		const FVector At(P.X + I * 132., P.Y + K * 80., 0.); double Bd = 2.6; FVector A, D, Ba(0), Dr(0); bool bNear = false; for (double Q = 0.; Q < UDHUnder::Loop; Q += .5) { UDHUnder::Track(Q, A, D); const double G = FVector::Dist2D(A, At); if (G >= Bd) continue; Bd = G; Ba = A; Dr = D; bNear = false; for (double Sn : UDHUnder::Stations) bNear |= FMath::Abs(Sn - Q) < 32.; } if (Dr.IsZero() || bNear) continue;
		if (Holes.ContainsByPredicate([&](const FHole& H) { return FVector::Dist2D(H.At, At * 100.) < 900.; })) continue; const FVector In1(-Dr.Y, Dr.X, 0.); FHole& H = Holes.AddDefaulted_GetRef(); H.At = FVector(At.X, At.Y, .02) * 100.; H.Low = FVector((Ba + In1 * 1.9).X, (Ba + In1 * 1.9).Y, -9.) * 100.; H.Yaw = Dr.Rotation().Yaw; H.bIron = true;
	}
	UE_LOG(LogTemp, Display, TEXT("BUS %d ways down with the iron covers"), Holes.Num());
}
static UStaticMeshComponent* Bit(AActor* On, const TCHAR* Sh, const TCHAR* Mt, const FVector& At, const FVector& Sc, const FRotator& R = FRotator::ZeroRotator)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(On); M->SetupAttachment(On->GetRootComponent()); M->SetMobility(EComponentMobility::Movable); M->SetUsingAbsoluteLocation(true); M->SetUsingAbsoluteRotation(true); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Sh, Sh))); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Cars/Mat/%s.%s"), Mt, Mt))); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->RegisterComponent(); M->SetWorldLocationAndRotation(At, R); M->SetWorldScale3D(Sc); return M;
}
static void Dim(const ADHNick* Nk, bool bOut, float Long) { if (APlayerController* Pc = Cast<APlayerController>(Nk->GetController())) if (Pc->PlayerCameraManager) Pc->PlayerCameraManager->StartCameraFade(bOut ? 0.f : 1.f, bOut ? 1.f : 0.f, Long, FLinearColor::Black, false, bOut); }
void ADHBus::Open(const FVector& At) { LidBack(); Lid.Add(Bit(this, TEXT("Cylinder"), TEXT("P_black"), At + FVector(0, 0, 1.6), FVector(.70, .70, .008))); Lid.Add(Bit(this, TEXT("Cylinder"), TEXT("P_steel"), At + FVector(82., 14., 3.5), FVector(.72, .72, .04), FRotator(3., 20., 0.))); LidT = 5.f; C()->Sound(TEXT("clank"), At, .8f, .55f); }
void ADHBus::LidBack() { for (UStaticMeshComponent* M : Lid) if (M) M->DestroyComponent(); Lid.Reset(); }
void ADHBus::Manholes(ADHNick* Nk, TArray<FDHOffer>& E, bool bCarrying)
{
	if (bIn || Nk->Car || bCarrying || GoT > 0.f || !Holes.Num()) return; const FVector Me = Nk->Where();
	if (Me.Z < -700.) { if (const FHole* H = Under(Me, 420.)) { if (Me.Z > H->Low.Z + 400. || Me.Z < H->Low.Z - 250.) return; const bool bBus = Own() && IsValid(Car) && Lv(TEXT("hatch")) && FMath::Abs(Car->Speed) < 1.2f && FVector::Dist2D(L(.1, 0., -.24), H->At) < 320.; const FVector A = H->At; E.Add({ bBus ? TEXT("Climb up into the bus") : TEXT("Climb out through the manhole"), .7f, -2., [this, bBus, A] { C()->Sound(TEXT("clank"), A, .7f, .7f); if (bBus) { Enter(); return; } Open(A); GoT = .8f; GoTo_ = A + FVector(0, 0, 100.); GoYaw = N()->GetActorRotation().Yaw; bGoUp = true; Dim(N(), true, .5f); } }); } return; }
	if (FMath::Abs(Me.Z - 91.) > 120.) return; FVector Hole_; const FHole* H = Under(Me, 135.); if (!H && !Iron(Me, 135., Hole_)) return; const FVector A = H ? H->At : Hole_; const bool bDrain = !H; if (!H) H = Under(A, 60000.); if (!H) return; const FVector Lw = H->Low; const float Yw = H->Yaw;
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) if (FVector::DistSquared2D(It->GetActorLocation(), A) < 700. * 700.) { const FVector Q = It->GetActorTransform().InverseTransformPositionNoScale(A); if (FMath::Abs(Q.X) < It->Size.X * 50. + 20. && FMath::Abs(Q.Y) < It->Size.Y * 100. + 20.) { E.Add({ TEXT("There's a car on the manhole"), 0.f, .4, [] {} }); return; } }
	E.Add({ TEXT("Climb down the manhole"), .5f, .4, [this, A, Lw, Yw, bDrain] { Open(A); N()->Along({ A + FVector(0, 0, 96.), A - FVector(0, 0, 60.) }); GoT = 1.15f; GoTo_ = Lw; GoYaw = Yw; bGoUp = false; Dim(N(), true, .9f); if (bDrain) C()->Tell(TEXT("The drain runs a good way. It comes out by the subway tracks")); } });
}
void ADHBus::HoleWork(float Dt)
{
	if (Lid.Num()) { LidT -= Dt; if (LidT <= 0.f) { C()->Sound(TEXT("clank"), Lid[0]->GetComponentLocation(), .4f, .6f); LidBack(); } }
	if (GoT > 0.f) { GoT -= Dt; if (GoT <= 0.f) { FVector A = GoTo_; if (!bGoUp) { FHitResult Ht; if (GetWorld()->LineTraceSingleByObjectType(Ht, A + FVector(0, 0, 250.), A - FVector(0, 0, 500.), FCollisionObjectQueryParams(ECC_WorldStatic))) A = Ht.ImpactPoint; A.Z += 96.; } N()->Put(A, GoYaw); Dim(N(), false, .7f); UE_LOG(LogTemp, Display, TEXT("HOLE %s, %.2f"), bGoUp ? TEXT("up") : TEXT("down"), A.Z * .01); } }
	const FVector Me = N()->Where(); const FHole* H = Me.Z < -700. ? Under(Me, 7000.) : nullptr; const int32 No = H ? int32(H - Holes.GetData()) : -1; if (No == RungAt) return; RungAt = No; for (UStaticMeshComponent* M : Rungs) if (M) M->DestroyComponent(); Rungs.Reset(); if (!H) return; // iron rungs on the wall under the nearest one, to find it by
	const FVector D = FRotator(0., H->Yaw, 0.).Vector(), In1(-D.Y, D.X, 0.); FHitResult Fl, W, Tp; FCollisionObjectQueryParams O(ECC_WorldStatic); FVector A = H->Low; if (GetWorld()->LineTraceSingleByObjectType(Fl, A + FVector(0, 0, 250.), A - FVector(0, 0, 500.), O)) A = Fl.ImpactPoint; if (!GetWorld()->LineTraceSingleByObjectType(W, A + FVector(0, 0, 120.), A + FVector(0, 0, 120.) + In1 * 500., O)) { if (!Fl.bBlockingHit) RungAt = -2; return; }
	const double Top = GetWorld()->LineTraceSingleByObjectType(Tp, A + FVector(0, 0, 100.), A + FVector(0, 0, 900.), O) ? Tp.ImpactPoint.Z : A.Z + 400.; const FVector B(W.ImpactPoint.X - In1.X * 9., W.ImpactPoint.Y - In1.Y * 9., 0.); const FRotator R = D.Rotation(); for (double Sd : { -21., 21. }) Rungs.Add(Bit(this, TEXT("Cube"), TEXT("P_yellow"), B + D * Sd + FVector(0, 0, (A.Z + Top) * .5), FVector(.04, .05, (Top - A.Z) * .01), R)); for (double Z = A.Z + 30.; Z < Top - 10.; Z += 30.) Rungs.Add(Bit(this, TEXT("Cube"), TEXT("P_yellow"), B + FVector(0, 0, Z), FVector(.42, .03, .03), R));
}
