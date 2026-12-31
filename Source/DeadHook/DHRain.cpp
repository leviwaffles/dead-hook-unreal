#include "DHRain.h"
#include "DHCity.h"
#include "DHBus.h"
#include "DHCar.h"
#include "DHNick.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

ADHRain::ADHRain()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	Drops = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Drops")); RootComponent = Drops; Drops->SetCollisionProfileName(TEXT("NoCollision")); Drops->SetCastShadow(false); Drops->SetBoundsScale(12.f); Drops->bAffectDistanceFieldLighting = false; Drops->bAffectDynamicIndirectLighting = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> M(TEXT("/Game/Cars/raindrops.raindrops")); if (M.Succeeded()) Drops->SetStaticMesh(M.Object);
}
void ADHRain::Tick(float Dt)
{
	Super::Tick(Dt); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { FVector P; FRotator R; PC->GetPlayerViewPoint(P, R); SetActorLocation(P); FHitResult H;
		/* none under the roof of what he sits or stands in; outside its windows it goes on */ const ADHCity* Cy = ADHCity::Get(this); const ADHNick* Nk = Cy ? Cy->Nick() : nullptr; const ADHBus* Bs = ADHBus::Get(this); const ADHCar* V = Nk && Nk->Car ? Nk->Car.Get() : Bs && Bs->bIn ? Bs->Car.Get() : nullptr; if (V && V->IsBike()) V = nullptr;
		if (!Mat && Drops->GetMaterial(0)) Mat = Drops->CreateDynamicMaterialInstance(0); if (Mat && (V || bRoofed)) { bRoofed = V != nullptr; if (V) { const bool bBig = V->Size.Z > 2.5; const double A = bBig ? -V->Size.X * .5 : V->Roof.X - .6, B = bBig ? V->Size.X * .5 : V->Roof.Y + .5, Lo = bBig ? .1 : V->Belt - .45, Hi = V->Size.Z; const FVector C = V->OnGround(FVector(0., (Lo + Hi) * .5, (A + B) * .5)), F = V->GetActorForwardVector(), Rt = V->GetActorRightVector(); Mat->SetVectorParameterValue(TEXT("in_at"), FLinearColor(C.X, C.Y, C.Z, 1.f)); Mat->SetVectorParameterValue(TEXT("in_fw"), FLinearColor(F.X, F.Y, F.Z, (B - A) * 50.)); Mat->SetVectorParameterValue(TEXT("in_rt"), FLinearColor(Rt.X, Rt.Y, Rt.Z, V->Size.Y * 100. - 2.)); Mat->SetScalarParameterValue(TEXT("in_up"), (Hi - Lo) * 50.); } else Mat->SetVectorParameterValue(TEXT("in_at"), FLinearColor(0, 0, 0, 0)); }
		const FVector Top = V ? FVector(P.X, P.Y, FMath::Max(P.Z, V->OnGround(FVector(0., V->Size.Z, 0.)).Z + 25.)) : P; bool bDry = P.Z < -100.; if (ADHCity* C = ADHCity::Get(this)) bDry |= C->bDry; for (int32 I = 0; I < 2 && !bDry; I++) bDry = GetWorld()->LineTraceSingleByObjectType(H, Top + FVector(0., 0., 20.), Top + FVector(0., 0., 3000.), FCollisionObjectQueryParams(ECC_WorldStatic)); Drops->SetVisibility(!bDry); }
}
