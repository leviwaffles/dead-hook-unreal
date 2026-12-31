#include "DHRoofs.h"
#include "Components/SkeletalMeshComponent.h"
#include "DHCity.h"
#include "DHGarage.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHTown.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"

struct FRoofKind { const TCHAR* Kind; TArray<const TCHAR*> Say; };
static const TArray<FRoofKind>& Kinds()
{
	static const TArray<FRoofKind> K = { { TEXT("smoker"), { TEXT("Nice night, if you don't look at it."), TEXT("I come up here to quit. It isn't going well."), TEXT("Door sticks. Most people give up."), TEXT("You can see my mother's place from here. So I sit on this side.") } }, { TEXT("pigeons"), { TEXT("Don't run. They hate running."), TEXT("That one's Eleanor. She's been to Jersey."), TEXT("Forty-one birds. Forty, and one that's just visiting."), TEXT("They always come back. My kids moved to Tampa.") } }, { TEXT("couple"), { TEXT("You said you'd fix the antenna."), TEXT("Your brother can sleep on somebody else's roof."), TEXT("I'm not shouting. This is how the wind makes it sound."), TEXT("Eleven years, and you still can't fold a sheet.") } }, { TEXT("passing"), { TEXT("Evening. Don't mind us."), TEXT("He's not with me either.") } }, { TEXT("sleeper"), { TEXT("Five more minutes."), TEXT("Tell them I left.") } } }; return K;
}
static const TCHAR* Back[] = { TEXT("I said I'd look at it. I looked at it."), TEXT("He's between roofs right now."), TEXT("They can hear you in Queens."), TEXT("Nobody can fold that kind. It's got elastic.") };
ADHRoofs::ADHRoofs() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); Rope = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rope")); Rope->SetupAttachment(RootComponent); Rope->SetCollisionEnabled(ECollisionEnabled::NoCollision); Rope->SetVisibility(false); }
ADHRoofs* ADHRoofs::Get(const UObject* On) { static TWeakObjectPtr<ADHRoofs> L; UWorld* W = On ? On->GetWorld() : nullptr; if (!W) return nullptr; if (L.IsValid() && L->GetWorld() == W) return L.Get(); for (TActorIterator<ADHRoofs> It(W); It; ++It) { L = *It; return *It; } return nullptr; }
bool ADHRoofs::High() const { const ADHNick* N = ADHCity::Get(this)->Nick(); const FVector P = N->Where(); return !N->Car && P.Z > 420. && !(P.X > -100. && P.X < 4400. && P.Y > -500. && P.Y < 2600.); }
/** A place to stand up there, somewhere round a point: flat, open to the sky, away from the edge. */
bool ADHRoofs::Flat(const FVector& Near, FVector& Out) const
{
	FCollisionObjectQueryParams O(ECC_WorldStatic); for (int32 I = 0; I < 14; I++) { const float An = FMath::FRandRange(0.f, 2.f * PI), R = FMath::FRandRange(150.f, 850.f); const FVector P = Near + FVector(FMath::Cos(An) * R, FMath::Sin(An) * R, 0.); FHitResult H; bool bOk = true; double Zz = 0.; for (const FVector& D : { FVector(0), FVector(90, 0, 0), FVector(-90, 0, 0), FVector(0, 90, 0), FVector(0, -90, 0) }) { if (!GetWorld()->LineTraceSingleByObjectType(H, P + D + FVector(0, 0, 260.), P + D - FVector(0, 0, 130.), O) || H.ImpactNormal.Z < .97 || (D.IsZero() ? (Zz = H.ImpactPoint.Z, false) : FMath::Abs(H.ImpactPoint.Z - Zz) > 25.)) { bOk = false; break; } } if (bOk && FMath::Abs(Zz - Near.Z) < 120.) { Out = FVector(P.X, P.Y, Zz); return true; } } return false;
}
/** The top of the way up that is nearest to Nick on this block, or the farthest one at his height. */
FVector ADHRoofs::Top(bool bFar) const
{
	ADHTown* T1 = ADHTown::Get(this); const FVector Me = ADHCity::Get(this)->Nick()->Where() - FVector(0, 0, 88.); FVector B(0); double Bd = bFar ? -1. : 1e9; const FIntPoint K = ADHTown::CellOf(Me); const FTransform X = T1->Frame(K); for (const TArray<FVector>& P : T1->Climbs(K)) { const FVector Q = X.TransformPosition((P[0].Z > P.Last().Z ? P[0] : P.Last()) * 100.); if (Q.Z < 400.) continue; const double D = FVector::Dist(Q, Me); if (bFar && (FMath::Abs(Q.Z - Me.Z) > 130. || D > 5500.)) continue; if (bFar ? D > Bd : D < Bd) { Bd = D; B = Q; } } return B;
}
void ADHRoofs::Clear() { for (ADHPerson* P : Folk) if (IsValid(P) && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed && P != Down) P->Destroy(); for (ADHPerson* P : Cops) if (IsValid(P) && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed) P->Destroy(); Folk.Reset(); Cops.Reset(); Who.Reset(); for (USceneComponent* B : Bulbs) if (B) B->DestroyComponent(); Bulbs.Reset(); }
void ADHRoofs::Bulb(const FVector& Foot)
{
	auto Put = [&](const TCHAR* Shape, const TCHAR* Mat, const FVector& At, const FVector& Size) { UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this); M->SetupAttachment(RootComponent); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Shape)); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, Mat)); M->SetCollisionProfileName(TEXT("NoCollision")); M->SetCastShadow(false); M->RegisterComponent(); M->SetWorldLocation(At); M->SetWorldScale3D(Size); Bulbs.Add(M); };
	Put(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Game/Mat/I/K1441.K1441"), Foot + FVector(0, 0, 125.), FVector(.05, .05, 2.5)); Put(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Game/Mat/I/K848.K848"), Foot + FVector(0, 0, 256.), FVector(.09, .09, .13));
	UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(16.f); L->SetLightColor(FLinearColor(1.f, .74f, .46f)); L->SetAttenuationRadius(1500.f); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(.5f); L->RegisterComponent(); L->SetWorldLocation(Foot + FVector(0, 0, 262.)); Bulbs.Add(L);
}
void ADHRoofs::Folks()
{
	ADHTown* T1 = ADHTown::Get(this); const FTransform X = T1->Frame(Cell); int32 Many = 0; for (const TArray<FVector>& P : T1->Climbs(Cell)) { const FVector Q = X.TransformPosition((P[0].Z > P.Last().Z ? P[0] : P.Last()) * 100.); if (Q.Z < 400. || Many >= 5 || FMath::FRand() < .35f || Folk.ContainsByPredicate([&](const TObjectPtr<ADHPerson>& O) { return FVector::Dist(O->GetActorLocation(), Q) < 900.; })) continue; FVector At; if (!Flat(Q, At)) continue; const FRoofKind& K = Kinds()[FMath::RandRange(0, 4)];
		static const int32 Men[] = { 0, 2, 4, 5 }; const bool bTwo = !FCString::Strcmp(K.Kind, TEXT("couple")); ADHPerson* M = ADHPerson::Make(this, At + FVector(0, 0, 95.), FMath::FRandRange(0.f, 360.f), bTwo ? 3 : Men[FMath::RandRange(0, 3)]); if (!M) continue; Bulb(At + FVector(110., 70., 0.)); M->bKeep = true; M->Mood = ADHPerson::Wait; M->GetCharacterMovement()->bCanWalkOffLedges = false; Folk.Add(M); Who.Add(M, { K.Kind, At }); Many++; if (bTwo) if (ADHPerson* O = ADHPerson::Make(this, At + M->GetActorForwardVector() * 110. + FVector(0, 0, 95.), M->GetActorRotation().Yaw + 180.f, 4)) { O->bKeep = true; O->Mood = ADHPerson::Wait; O->GetCharacterMovement()->bCanWalkOffLedges = false; Folk.Add(O); Who.Add(O, { TEXT("other"), At }); }
		if (!FCString::Strcmp(K.Kind, TEXT("sleeper"))) { M->DownFor = 1e6f; M->LayDown(At + FVector(0, 0, 40.)); M->DownFor = 1e6f; } } UE_LOG(LogTemp, Display, TEXT("ROOF %d people up here"), Folk.Num());
}
/** In front of him the roof ends: where to let somebody over, and where they would arrive. */
bool ADHRoofs::Edge(FVector& Over, FVector& Low) const
{
	const ADHNick* N = ADHCity::Get(this)->Nick(); const FVector P = N->GetActorLocation(), Fw = N->GetActorForwardVector().GetSafeNormal2D(); FCollisionObjectQueryParams O(ECC_WorldStatic); FHitResult H; for (double D : { 110., 150., 190. }) { const FVector Q = P + Fw * D; if (GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0, 0, 75.), Q + FVector(0, 0, 75.), O)) return false; if (!GetWorld()->LineTraceSingleByObjectType(H, Q + FVector(0, 0, 75.), Q - FVector(0, 0, 6000.), O) || H.ImpactNormal.Z < .8) continue; if (P.Z - 88. - H.ImpactPoint.Z > 260.) { Over = Q; Low = H.ImpactPoint; return true; } } return false;
}
void ADHRoofs::Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F)
{
	ADHStory* Y = ADHStory::Get(this); if (!Y || Y->Night > 0 || N->Car || !High()) return; if (N->Body && !Down.IsValid()) { FVector Q, L; if (Edge(Q, L)) E.Add({ TEXT("Let them down over the edge"), .8f, -4., [this, N] { Put(N); } }); return; }
	if (N->Carrying()) return; for (ADHPerson* P : Folk) if (IsValid(P) && P->Mood == ADHPerson::Wait && Who.Contains(P) && !Who[P].bHeld && FVector::Dist(FDHOffer::To(P->GetActorLocation()), N->Where()) < 200.) { F.Add({ TEXT("Ask for their money"), .5f, -1., [this, P, Y] { Who[P].bHeld = true; const int32 M = FMath::RandRange(2, 12) * 5; UDHState::Get(this)->Earn(M); P->Scare(ADHCity::Get(this)->Nick()->Where(), 8.f); Y->Say(TEXT("SOMEBODY"), TEXT("Up here? Really? Take it.")); Y->Tell(FString::Printf(TEXT("$%d. There is only one door off this roof, and you're standing in front of it"), M)); ADHCity::Get(this)->Crime(.5f, P->GetActorLocation(), TEXT("Somebody on the next roof saw that")); } }); break; }
}
void ADHRoofs::Put(ADHNick* N)
{
	ADHPerson* P = N->Body; FVector Q, L; if (!P || !Edge(Q, L)) return; N->Body = nullptr; P->LayDown(Q); Down = P; A = Q; Z = L + FVector(0, 0, 45.); T = 0.f; Long = FMath::Max(1.5f, float(A.Z - Z.Z) / 260.f); Rope->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))); Rope->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/I/K1441.K1441"))); Rope->SetVisibility(true); ADHCity::Get(this)->Sound(TEXT("whoosh"), Q, .7f); UE_LOG(LogTemp, Display, TEXT("ROOF lets somebody down %.1f m"), (A.Z - Z.Z) * .01);
}
void ADHRoofs::Tick(float Dt)
{
	Super::Tick(Dt); ADHCity* C = ADHCity::Get(this); ADHStory* Y = ADHStory::Get(this); ADHTown* T1 = ADHTown::Get(this); if (!C || !C->Nick() || !Y || !T1 || !T1->Ready()) return; ADHNick* N = C->Nick(); SaidCd -= Dt;
	if (ADHPerson* P = Down.Get()) { T += Dt; const float K = FMath::Clamp(T / Long, 0.f, 1.f); const FVector At = FMath::Lerp(A, Z, double(K)); P->LayDown(At); const FVector Tp = A + FVector(0, 0, 20.); Rope->SetWorldLocation((Tp + At) * .5); Rope->SetWorldRotation(FRotator::ZeroRotator); Rope->SetWorldScale3D(FVector(.03, .03, FMath::Max(.01, (Tp.Z - At.Z) * .01))); if (K >= 1.f) { P->GetMesh()->SetAllPhysicsLinearVelocity(FVector(0)); P->GetMesh()->SetAllPhysicsAngularVelocityInRadians(FVector(0)); Down = nullptr; Rope->SetVisibility(false); Y->Tell(TEXT("Down in one piece. Now you")); } }
	Look -= Dt; if (Look > 0.f) return; Look = .25f; const bool bUp = Y->Night <= 0 && Y->Phase == ADHStory::Play && High(); const FIntPoint K = ADHTown::CellOf(N->Where()); if (Folk.Num() + Cops.Num() && (K != Cell || (!bUp && N->Where().Z < 300. && FVector::Dist(N->Where(), Folk.Num() && IsValid(Folk[0]) ? Folk[0]->GetActorLocation() : N->Where()) > 5000.))) { Clear(); Cell = FIntPoint(9999, 9999); } if (!bUp) { Hunted = 0.f; if (N->Where().Z < 300.) Waves = 0; return; } if (K != Cell) { Cell = K; Waves = 0; Folks(); }
	Folk.RemoveAll([](const TObjectPtr<ADHPerson>& P) { return !IsValid(P); }); Cops.RemoveAll([](const TObjectPtr<ADHPerson>& P) { return !IsValid(P); }); for (ADHPerson* P : Folk) if (FWho* W = Who.Find(P)) { if (P->Mood == ADHPerson::Flee && FVector::Dist2D(P->GetActorLocation(), W->At) > 450.) P->Mood = ADHPerson::Wait; if (P->Mood == ADHPerson::Walk) P->Mood = ADHPerson::Wait; W->Said -= Look; if (SaidCd <= 0.f && W->Said <= 0.f && (P->Mood == ADHPerson::Wait || W->Kind == TEXT("sleeper")) && W->Kind != TEXT("other") && FVector::Dist(P->GetActorLocation(), N->Where()) < 650. && !W->bHeld) { for (const FRoofKind& Q : Kinds()) if (W->Kind == Q.Kind) { const int32 I = FMath::RandRange(0, Q.Say.Num() - 1); Y->Say(P->Woman() ? TEXT("WOMAN") : TEXT("SOMEBODY"), Q.Say[I]); if (W->Kind == TEXT("couple")) Y->Say(TEXT("SOMEBODY"), Back[I]); } W->Said = 45.f; SaidCd = 12.f; } }
	if (C->Wanted > 0) { Hunted += Look; if (Waves == 0 && Hunted > 5.f && Hunted < 5.4f) Y->Say(TEXT("OFFICER"), TEXT("Up there! On the roof!")); if (Hunted > (Waves ? 34.f : 15.f) && Waves < 4) { Hunted = 5.5f; FVector Q = Top(true); if (Q.IsZero()) Q = Top(); FVector At; int32 Sent = 0; for (int32 I = 0; !Q.IsZero() && I < (C->Wanted < 3 ? 2 : 3); I++) if (Flat(Q, At)) { if (FVector::Dist(At, N->Where()) < 500. && I == 0 && Waves == 0) continue; if (ADHPerson* P = ADHPerson::Make(this, At + FVector(0, 0, 95.), 0.f, 0, true)) { P->bKeep = true; P->Mood = ADHPerson::Chase; P->GetCharacterMovement()->bCanWalkOffLedges = false; Cops.Add(P); Sent++; } } if (Sent) { Waves++; Y->Say(TEXT("OFFICER"), Waves == 1 ? TEXT("Watch the front. We'll take the stairs.") : TEXT("He has to come down some time.")); } UE_LOG(LogTemp, Display, TEXT("ROOF %d officers up the stairs"), Sent); } } else Hunted = 0.f;
}
