#include "DHRain.h"
#include "DHCity.h"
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
	Super::Tick(Dt); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { FVector P; FRotator R; PC->GetPlayerViewPoint(P, R); SetActorLocation(P); FHitResult H; bool bDry = P.Z < -100.; if (ADHCity* C = ADHCity::Get(this)) bDry |= C->bDry; for (int32 I = 0; I < 2 && !bDry; I++) bDry = GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0., 0., 20.), P + FVector(0., 0., 3000.), FCollisionObjectQueryParams(ECC_WorldStatic)); Drops->SetVisibility(!bDry); }
}
