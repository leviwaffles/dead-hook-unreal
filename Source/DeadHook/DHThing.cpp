#include "DHThing.h"
#include "DHBin.h"
#include "DHHaul.h"
#include "DHNet.h"
#include "DHNick.h"
#include "DHCar.h"
#include "DHTown.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ADHThing::Tick(float Dt) { Super::Tick(Dt); if (Bin) { SetActorHiddenInGame(!Bin->Shown()); return; } if (IsValid(LiesIn) && bPlaced && !bBed) SetActorHiddenInGame(!FDHHaul::Seen(LiesIn)); if (ADHTown* T = ADHTown::Get(this)) if (!bHeld && !LiesIn && Id != TEXT("machine")) { const bool b = T->Loaded(GetActorLocation()); if (b != Mesh->IsSimulatingPhysics()) Mesh->SetSimulatePhysics(b); } }
ADHThing::ADHThing() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickInterval = .15f; Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh")); RootComponent = Mesh; Mesh->SetCollisionProfileName(TEXT("PhysicsActor")); Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
ADHThing* ADHThing::Make(const UObject* On, const FString& Id, const FString& Title, const FVector& At)
{
	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; ADHThing* T = On->GetWorld()->SpawnActor<ADHThing>(At, FRotator(0., FMath::FRandRange(-20., 20.), 0.), P); T->Id = Id; T->Title = Title.IsEmpty() ? FString(TEXT("box")) : Title;
	const TCHAR* M = Id.Contains(TEXT("trash")) || Id == TEXT("bag") ? TEXT("trashbag") : Id.Contains(TEXT("tyre")) ? TEXT("tyre") : Id.Contains(TEXT("crate")) || Id == TEXT("fish") ? TEXT("crate") : Id.Contains(TEXT("cardboard")) || Id == TEXT("box") || Id == TEXT("evidence") || Id == TEXT("cake") ? TEXT("box") : TEXT("");
	if (*M) T->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Things/%s.%s"), M, M), nullptr, LOAD_NoWarn | LOAD_Quiet));
	if (!T->Mesh->GetStaticMesh()) // a case, a book, a safe: a plain block of the right size
	{
		T->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); T->SetActorScale3D(Id == TEXT("book") ? FVector(.26, .2, .05) : Id == TEXT("case") ? FVector(.55, .16, .38) : Id == TEXT("machine") ? FVector(.6, .6, 1.4) : Id == TEXT("part") ? FVector(.7, .45, .22) : FVector(.42, .36, .3)); if (UMaterialInterface* B = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Std.M_Std"))) { UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(B, T); D->SetVectorParameterValue(TEXT("albedo"), Id == TEXT("case") ? FLinearColor(.07f, .03f, .015f) : Id == TEXT("book") ? FLinearColor(.12f, .015f, .012f) : Id == TEXT("machine") ? FLinearColor(.05f, .09f, .16f) : FLinearColor(.06f, .06f, .065f)); D->SetScalarParameterValue(TEXT("rough"), .45f); T->Mesh->SetMaterial(0, D); }
	}
	T->Mesh->SetSimulatePhysics(true); T->Mesh->SetMassOverrideInKg(NAME_None, 14.f); T->Mesh->SetLinearDamping(.4f); T->Mesh->SetAngularDamping(1.5f); return T;
}
void ADHThing::Hold(USceneComponent* By) { if (bPuppet && Cast<ADHNick>(By->GetOwner())) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Claim(this); LiesIn = nullptr; Bin = nullptr; bPlaced = false; bHeld = true; SetActorHiddenInGame(false); Mesh->SetSimulatePhysics(false); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); AttachToComponent(By, FAttachmentTransformRules::SnapToTargetNotIncludingScale); const FVector E = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetBounds().Origin * GetActorScale3D() : FVector(0); SetActorRelativeLocation(FVector(44., 0., 12.) - E); SetActorRelativeRotation(FRotator(0., Id == TEXT("case") ? 90. : 0., 0.)); }
void ADHThing::Let(const FVector& At, const FVector& V) { bHeld = false; LiesIn = nullptr; Bin = nullptr; bPlaced = false; DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); SetActorLocation(At); SetActorHiddenInGame(false); Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Mesh->SetSimulatePhysics(true); Mesh->SetPhysicsLinearVelocity(V); }
void ADHThing::Stow(ADHCar* C) { bHeld = false; Bin = nullptr; bPlaced = false; Mesh->SetSimulatePhysics(false); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); LiesIn = C; AttachToComponent(C->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale); SetActorHiddenInGame(true); FDHHaul::Set(this, C); }
bool ADHThing::Dump(ADHBin* B) { if (!FDHHaul::Set(this, B)) return false; bHeld = false; Mesh->SetSimulatePhysics(false); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); LiesIn = nullptr; Bin = B; return true; }
