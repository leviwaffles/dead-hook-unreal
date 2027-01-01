// What Nick does with the thing in his hand: blows, shots, loading, choosing. The numbers are those of the original (DHArms).
#include "DHSport.h"
#include "DHArms.h"
#include "DHPaper.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHDeep.h"
#include "DHNick.h"
#include "DHNet.h"
#include "DHPerson.h"
#include "DHState.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

static UStaticMesh* ArmMesh(const FString& Id) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Arms/arm_%s.arm_%s"), *Id, *Id), nullptr, LOAD_NoWarn | LOAD_Quiet); }
/** Into the right hand, the way it is held, whoever's hand it is. */
static void Place(USkeletalMeshComponent* M, UStaticMeshComponent* Tool) { USkeletalMesh* HandOf = M->GetSkeletalMeshAsset(); if (HandOf) { const FReferenceSkeleton& K = HandOf->GetRefSkeleton(); auto L = [&](const TCHAR* N) { const int32 I = K.FindBoneIndex(FName(N)); return I == INDEX_NONE ? FVector(1, 0, 0) : K.GetRefBonePose()[I].GetTranslation(); }; const FVector F = L(TEXT("Bip01-R-Finger2")).GetSafeNormal(); FVector U = L(TEXT("Bip01-R-Finger1")) - L(TEXT("Bip01-R-Finger4")); U = (U - F * (U | F)).GetSafeNormal(); const FVector P = F ^ U; const double Sc = FMath::Max(.01, M->GetSocketTransform(TEXT("Bip01-R-Hand")).GetScale3D().X); Tool->SetRelativeLocationAndRotation((F * 8.5 + P * 3.2) / Sc, FRotationMatrix::MakeFromYZ(-F, U).ToQuat()); } }
void FDHArms::Put(USkeletalMeshComponent* M, UStaticMeshComponent* Tool, const FString& Id) { Tool->SetStaticMesh(Id.IsEmpty() ? nullptr : ArmMesh(Id)); Place(M, Tool); }
bool ADHNick::Gun() const { const UDHState* S = UDHState::Get(this); return S && FDHArms::Gun(S->Hand); }

ADHPerson* ADHNick::InFront(double Far, double Cone) const
{
	const FVector F = GetActorForwardVector(), Me = GetActorLocation(); ADHPerson* B = nullptr; double Bd = Far; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { if (It->Mood == ADHPerson::Down || It->Mood == ADHPerson::Held || It->Mood == ADHPerson::Stowed || It->Mood == ADHPerson::Ride) continue; const FVector D = It->GetActorLocation() - Me; if (FMath::Abs(D.Z) < 120. && D.Size2D() < Bd && (D.GetSafeNormal2D() | F) > Cone) { Bd = D.Size2D(); B = *It; } } return B;
}
/** What goes best after the last one: hands first, then a knee or an elbow in close, a kick with room for it, and something big to finish. */
FString ADHNick::NextBlow() const
{
	auto Any = [](std::initializer_list<const TCHAR*> L) { return FString(*(L.begin() + FMath::RandRange(0, int32(L.size()) - 1))); }; const ADHPerson* M = Aimed.Get(); const double Gap = M ? FVector::Dist2D(M->GetActorLocation(), GetActorLocation()) : 900.; if (M && M->Hp < 24.f && LastBlow != TEXT("jab")) return Gap > 100. ? Any({ TEXT("upper"), TEXT("over"), TEXT("round"), TEXT("kick") }) : Any({ TEXT("upper"), TEXT("elbow"), TEXT("knee") });
	if (LastBlow == TEXT("jab")) return TEXT("cross"); if (LastBlow == TEXT("cross")) return Any({ TEXT("hook"), TEXT("hook"), TEXT("body") }); if (LastBlow == TEXT("hook") || LastBlow == TEXT("body")) return Gap < 110. ? Any({ TEXT("upper"), TEXT("elbow"), TEXT("knee") }) : Any({ TEXT("upper"), TEXT("over"), TEXT("kick"), TEXT("round") }); return TEXT("jab");
}
/** The world stops for a moment when a blow lands. */
void ADHNick::Freeze(float L) { const UDHNet* Nt = UDHNet::Get(this); if (bRing || (Nt && Nt->bOn)) return; FreezeT = L; UGameplayStatics::SetGlobalTimeDilation(this, .06f); }
void ADHNick::Punch(int32 W, bool bHeavy)
{
	UDHState* S = UDHState::Get(this); if (Moves.Blow || Way.Num() || !S) return; const FDHArm* A = W < 4 ? FDHArms::Get(S->Hand) : nullptr; if (A && A->bGun) return; Queued = 0.f; Charge = 0.f; Aimed = InFront(270., .72); bStrong = Opening > 0.f && W != 4; Opening = 0.f; if (W < 4) W = A ? 3 : bHeavy ? 2 : W;
	if (W == 3)
	{
		const bool bBar = A->Id == TEXT("crowbar"); const FString F = bBar ? TEXT("bar") : A->Form; const bool bSecond = Chained > 0.f && Moves.Act == F && !(bBar && bHeavy); const float H = bBar ? bHeavy ? .13f : .27f : A->Hit * (bHeavy ? .55f : 1.f), L = bBar ? bHeavy ? .62f : .68f : A->Time * (bHeavy ? .9f : 1.f);
		Chained = bBar ? 1.1f : A->Time + .5f; Moves.Swing(bSecond ? F + TEXT("2") : F, H, L, bHeavy); Stamina = FMath::Max(0.f, Stamina - (bHeavy ? .24f : A->Tire)); Kick(-.04f, .03f, .03f);
	}
	else if (W == 4) { Moves.Fist(TEXT("shove"), .17f, .62f); Moves.Blow = 4; }
	else
	{
		const FString B = bHeavy ? FString(TEXT("heavy")) : Chained > 0.f ? NextBlow() : FString(TEXT("jab")); LastBlow = B; Chained = 1.1f; struct FT { float H, L; FVector K; }; static const TMap<FString, FT> T = { { TEXT("heavy"), { .13f, .62f, FVector(-.03, .05, .05) } }, { TEXT("kick"), { .24f, .64f, FVector(.035, 0, .01) } }, { TEXT("round"), { .27f, .70f, FVector(.01, .05, .05) } }, { TEXT("knee"), { .22f, .56f, FVector(.03, .02, .01) } }, { TEXT("over"), { .21f, .56f, FVector(-.045, .035, .03) } }, { TEXT("elbow"), { .17f, .50f, FVector(0, .05, .04) } }, { TEXT("cross"), { .17f, .46f, FVector(-.010, .030, .020) } }, { TEXT("hook"), { .17f, .46f, FVector(0, -.045, -.045) } }, { TEXT("upper"), { .17f, .46f, FVector(.035, .018, .020) } }, { TEXT("body"), { .17f, .46f, FVector(-.045, .022, .018) } }, { TEXT("jab"), { .17f, .46f, FVector(.012, .02, .012) } } };
		const FT& Q = T[B]; Moves.Fist(B, Q.H, Q.L, bHeavy); Stamina = FMath::Max(0.f, Stamina - (bHeavy ? .24f : .05f)); Kick(Q.K.X, Q.K.Y, Q.K.Z);
	}
	if (ADHPerson* M = Aimed.Get()) M->Evade(Moves.Act);
	if (ADHCity* C = ADHCity::Get(this)) C->Sound(TEXT("whoosh"), GetActorLocation(), .5f, W == 3 && A->bBig ? .8f : 1.f);
}

/** A blow of Nick's lands on whoever stands closest in front; the chain, on everybody. */
void ADHNick::Swing()
{
	ADHCity* City = ADHCity::Get(this); UDHState* S = UDHState::Get(this); if (!City || !S) return; const int32 W = Moves.Blow; const FDHArm* A = W == 3 ? FDHArms::Get(S->Hand) : nullptr; if (W == 3 && !A) return; const bool bHeavy = Moves.bHeavy, bChain = A && A->Id == TEXT("chain"); const FVector F = GetActorForwardVector(), Me = GetActorLocation();
	TArray<TPair<double, ADHPerson*>> L; const double Far = A ? A->Far * 100. : 185.; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { if (It->Mood == ADHPerson::Down || It->Mood == ADHPerson::Held || It->Mood == ADHPerson::Stowed || It->Mood == ADHPerson::Ride) continue; const FVector D = It->GetActorLocation() - Me; if (FMath::Abs(D.Z) < 120. && D.Size2D() < Far && (D.GetSafeNormal2D() | F) > (bChain ? .25 : A ? .62 : .45)) L.Add({ D.Size2D(), *It }); }
	L.Sort([](const TPair<double, ADHPerson*>& X, const TPair<double, ADHPerson*>& Y) { return X.Key < Y.Key; }); if (L.Num() && !bChain) L.SetNum(1);
	if (L.Num())
	{
		const float Tired = Stamina > .25f ? 1.f : .65f, M = W == 4 ? 9.f : A ? FMath::FRandRange(15.f, 22.f) * Tired * A->Hurt * (1.f + .12f * S->Grade.FindRef(A->Id)) * (bHeavy ? A->Id == TEXT("sledge") ? 2.3f * .62f : 2.3f : 1.f) : FMath::FRandRange(15.f, 22.f) * Tired * (bHeavy ? 2.3f : 1.f); const bool bBig = bHeavy || (bStrong && W != 4); Landed1++; Shake = FMath::Max(Shake, W == 4 ? .18f : bBig ? .52f : .26f); if (W != 4) Freeze(bBig ? .10f : .045f); City->Sound(*FString::Printf(TEXT("punch_%d"), FMath::RandRange(0, 9)), L[0].Value->GetActorLocation(), 1.f); const FVector Hit = L[0].Value->GetActorLocation(); bool bLaw = false, bInnocent = false;
		for (const auto& Q : L) { ADHPerson* P = Q.Value; bLaw |= P->bCop; bInnocent |= !P->bFoe && !P->bKeep; const FVector To = (P->GetActorLocation() - Me).GetSafeNormal2D(); float M1 = M * (bStrong && W != 4 ? 2.f : 1.f); if (P->Dodges(Moves.Act, bBig || (A && A->Id == TEXT("sledge")), To, M1)) continue; if (W == 4 && FMath::FRand() < .22f) M1 = 999.f; P->bByHand = !A || A->Id == TEXT("knuckles"); P->Hurt(M1, To); P->Take(Moves.Act, To, bBig); }
		if (A && A->Id != TEXT("crowbar")) Worked(Hit + FVector(0, 0, 40.)); if (bLaw) City->Crime(1.f, Me, TEXT("You hit an officer")); else if (bInnocent) City->Crime(.35f, Me, TEXT("They saw that")); return;
	}
	if (UDHSport* Sp = UDHSport::Get(this)) if (Sp->Punch(this, A ? FMath::Min(1.6, A->Far - .2) * 100. : 125., W == 4 ? TEXT("shove") : Moves.Act, bHeavy, W == 4, A && A->Id != TEXT("knuckles") ? 1.25f : 1.f)) return;
	if (W == 4) return; const double Arm1 = A ? FMath::Min(2.2f, A->Far - .3f) * 100. : 145.;
	for (double Turn : { 0., 20., -20. }) for (double H : { 35., -10., 70. }) { FHitResult R; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHBlow), false, this); const FVector E = Me + FVector(0, 0, H); if (GetWorld()->LineTraceSingleByObjectType(R, E, E + F.RotateAngleAxis(Turn, FVector(0, 0, 1)) * Arm1, FCollisionObjectQueryParams(ECC_PhysicsBody), Q)) if (ADHCar* C = Cast<ADHCar>(R.GetActor())) { Batter(C, R.ImpactPoint, F, A && A->Id != TEXT("knuckles"), bHeavy); Shake = FMath::Max(Shake, bHeavy ? .34f : .2f); return; } }
	FHitResult R; FCollisionQueryParams Q(SCENE_QUERY_STAT(DHBlow), false, this); const FVector E = Me + FVector(0, 0, 60.); if (GetWorld()->LineTraceSingleByObjectType(R, E, E + F * 110., FCollisionObjectQueryParams(ECC_WorldStatic), Q)) { City->Sound(*FString::Printf(TEXT("block_%d"), FMath::RandRange(0, 2)), R.ImpactPoint, .4f); Shake = FMath::Max(Shake, .16f); }
}
void ADHNick::Batter(ADHCar* C, const FVector& At, const FVector& Dir, bool bBar, bool bHeavy)
{
	ADHCity* City = ADHCity::Get(this); if (!City || !C) return; C->Hp = FMath::Max(FMath::Min(C->Hp, 8.f), C->Hp - (bBar ? bHeavy ? 6.f : 3.f : bHeavy ? 1.6f : .6f)); const FVector P = C->Own(At), Gl = C->Glass(P); const bool bGlass = !C->IsBike() && P.Y > C->Belt + .03 && P.Y < C->Size.Z - .06 && FVector::Dist(Gl, P) < .40; C->HpSeen = C->Hp;
	if (bGlass) { const bool bOut = C->Smash(Gl, bBar ? bHeavy ? .80f : .45f : bHeavy ? .34f : .16f); City->Sound(bBar || bOut ? *FString::Printf(TEXT("glass_%d"), FMath::RandRange(0, 1)) : *FString::Printf(TEXT("block_%d"), FMath::RandRange(0, 2)), At, bOut ? 1.f : bBar ? .7f : .4f, bBar || bOut ? 1.f : 1.3f); }
	else { for (int32 I = 0; I < 2; I++) if (!C->LampOut[I] && (bBar || bHeavy) && FVector::Dist(FVector((I ? 1. : -1.) * FMath::Abs(C->HeadAt.X), C->HeadAt.Y, C->HeadAt.Z), P) < .42) { C->LampOut[I] = true; City->Sound(TEXT("glass_1"), At, .55f, 1.4f); } C->Dent(P, bBar ? bHeavy ? .17f : .10f : bHeavy ? .075f : .035f); City->Sound(*FString::Printf(TEXT("crash_%d"), FMath::RandRange(0, 3)), At, bBar ? .35f : .15f, bBar ? 1.3f : 1.6f); }
	if (!bBar) City->Sound(TEXT("block_1"), At, .5f, .8f);
	if (!C->bHitched && C->Hull) C->Hull->AddImpulseAtLocation(Dir.GetSafeNormal2D() * C->Mass * (bBar ? bHeavy ? .17 : .10 : .04) * 90., At); if (C->bAlarm) C->Alarm = 14.f; if (!C->bStolen && !C->bMine && !C->bPlayer && C != City->Truck) City->Crime(bBar ? .28f : .1f, At, TEXT("They saw that"));
}
/** After it lands: its sound, and wood gives out. */
void ADHNick::Worked(const FVector& At)
{
	UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); const FDHArm* A = S ? FDHArms::Get(S->Hand) : nullptr; if (!A || !C) return; struct FS { const TCHAR* Id; const TCHAR* W; float Db, P0, P1; };
	static const FS L[] = { { TEXT("pan"), TEXT("clank"), -5, .80f, .86f }, { TEXT("shovel"), TEXT("clank"), -4, .66f, .72f }, { TEXT("metal"), TEXT("clank"), -8, 1.55f, 1.70f }, { TEXT("wrench"), TEXT("clank"), -11, 1.4f, 1.4f }, { TEXT("club"), TEXT("clank"), -14, 2.6f, 2.6f }, { TEXT("stick"), TEXT("bat"), -5, 1.2f, 1.35f }, { TEXT("hockey"), TEXT("bat"), -5, 1.2f, 1.35f }, { TEXT("bat"), TEXT("bat"), -1, .92f, 1.08f }, { TEXT("iron"), TEXT("clank"), -11, 2.1f, 2.1f }, { TEXT("chain"), TEXT("chain"), -2, 1.1f, 1.3f }, { TEXT("sledge"), TEXT("bodyfall_1"), 3, .7f, .7f }, { TEXT("knuckles"), TEXT("clank"), -18, 2.8f, 2.8f } };
	for (const FS& Q : L) if (A->Id == Q.Id) C->Sound(Q.W, At, FMath::Pow(10.f, Q.Db / 20.f), FMath::FRandRange(Q.P0, Q.P1)); if (!A->Life) return;
	const FString Id = A->Id; int32& N = S->Worn.FindOrAdd(Id); N++; const int32 Lasts = A->Life * (1 + S->Grade.FindRef(Id)); if (N == Lasts - 8) C->Tell(Id == TEXT("bat") ? FString(TEXT("The bat has a crack in it")) : FString::Printf(TEXT("The %s has a crack in it"), *A->Name.ToLower()));
	else if (N >= Lasts) { C->Sound(TEXT("bat"), At, 1.25f, .6f); C->Tell(Id == TEXT("bat") ? FString(TEXT("The bat broke. Thirty-two ounces of ash, in two pieces")) : FString::Printf(TEXT("The %s broke. Both halves are yours"), *A->Name.ToLower())); S->LoseArm(Id); S->Keep(); }
}

void ADHNick::Reload()
{
	UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); const FDHArm* A = S ? FDHArms::Get(S->Hand) : nullptr; if (!A || !A->bGun || !C || Loading > 0.f || S->Loaded(A->Id) >= S->Room(A->Id)) return;
	if (S->Shots.FindRef(A->Id) <= S->Loaded(A->Id)) { C->Tell(S->Stock.FindRef(A->Id) > 0 ? TEXT("That was the last of it. There's more in the weapons room") : TEXT("Nothing left for this one")); return; }
	Loading = A->Load * (1.f - .12f * S->Grade.FindRef(A->Id)) * (A->Id == TEXT("revolver") && S->Goods.Contains(TEXT("loader")) ? .5f : 1.f); C->Sound(TEXT("gun_open"), GetActorLocation(), .5f);
}
void ADHNick::Shoot()
{
	UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); const FDHArm* A = S ? FDHArms::Get(S->Hand) : nullptr; if (!A || !A->bGun || !C || Shot > 0.f || Moves.Blow || (Loading > 0.f && !A->bEach)) return; Loading = 0.f; const FString Id = A->Id;
	if (S->Loaded(Id) <= 0) { Shot = .3f; C->Sound(TEXT("gun_dry"), GetActorLocation(), .6f); Reload(); return; }
	S->In.Add(Id, S->Loaded(Id) - 1); if (UDHPaper* Pp = UDHPaper::Get(this)) { Pp->Shots++; Pp->Snap(TEXT("shot")); } S->Shots.FindOrAdd(Id)--; Shot = A->Gap; const FVector From = Moves.Eye.GetLocation(); FVector D = View.GetRotation().GetForwardVector(); FCollisionQueryParams Q(SCENE_QUERY_STAT(DHShot), false, this); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_PhysicsBody); FHitResult H;
	if (Outside()) { const FVector V = View.GetLocation(), End = V + D * 6000.; FCollisionObjectQueryParams O2 = O; O2.AddObjectTypesToQuery(ECC_Pawn); D = ((GetWorld()->LineTraceSingleByObjectType(H, V + D * FMath::Max(0., (From - V) | D), End, O2, Q) ? FVector(H.ImpactPoint) : End) - From).GetSafeNormal(); }
	const float Jump1 = A->Kick * (1.f - .3f * S->Grade.FindRef(Id)); Kicked = Jump1 * 3.f; Kick(Jump1 * 1.4f, FMath::FRandRange(-.02f, .02f), FMath::FRandRange(-.02f, .02f)); Shake = FMath::Max(Shake, .25f);
	const FVector Mz = Tool->GetComponentTransform().TransformPosition(Id == TEXT("revolver") ? FVector(0, -24, 5) : FVector(0, -63, 6.8)); C->Sound(*(TEXT("shot_") + Id), Mz, 1.f, FMath::FRandRange(.96f, 1.04f)); if (Id != TEXT("revolver")) C->Sound(TEXT("gun_pump"), GetActorLocation(), .4f); Blink->SetWorldLocation(Mz + D * 10.); Flash = 1.f;
	// where it goes, and what it does there: nobody dies of it, they go down and wake up with a story
	const double Gone = A->Gone * 100.; const bool bHit = GetWorld()->LineTraceSingleByObjectType(H, From, From + D * Gone, O, Q); double At = bHit ? H.Distance : Gone; ADHPerson* Best = nullptr;
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { if (It->Mood == ADHPerson::Down || It->Mood == ADHPerson::Ride || It->Mood == ADHPerson::Held || It->Mood == ADHPerson::Stowed) continue; const FVector B = It->GetActorLocation() + FVector(0, 0, 14.); const double Along1 = FMath::Clamp((B - From) | D, 0., bHit ? double(H.Distance) : Gone); if (Along1 <= 30. || Along1 >= At) continue; const FVector Off = From + D * Along1 - B; if (Off.Size2D() < 27. + Along1 * A->Wide && FMath::Abs(Off.Z) < 85. + Along1 * A->Wide) { Best = *It; At = Along1; } }
	if (Best) { const bool bPal = Best->bPlayerBody; Best->Hurt(bPal ? A->Hurt : FMath::Max(A->Hurt, Best->Hp + 1.f), D.GetSafeNormal2D()); Best->Take(TEXT("shot"), D.GetSafeNormal2D(), true); }
	else if (bHit) { if (ADHCar* V = Cast<ADHCar>(H.GetActor())) { if (Id == TEXT("beanbag")) Batter(V, H.ImpactPoint, D, true, false); else { V->Riddle(H.ImpactPoint, D, Id == TEXT("pump")); if (!V->bHitched && V->Hull) V->Hull->AddImpulseAtLocation(D.GetSafeNormal2D() * V->Mass * 2., H.ImpactPoint); if (V->bAlarm) V->Alarm = 14.f; if (!V->bStolen && !V->bMine && !V->bPlayer && V != C->Truck) C->Crime(.28f, H.ImpactPoint, TEXT("They saw that")); } } else C->Sound(*FString::Printf(TEXT("block_%d"), FMath::RandRange(0, 2)), H.ImpactPoint, .5f, 1.6f); }
	// who heard it
	const FVector Me = GetActorLocation(); const double U = 42.2 - Me.X * .01, V = Me.Y * .01 + 4.; if (S->bOwn && U > 0. && U < 28. && V > 0. && V < 16. && Me.Z > -100.) { if (S->Level(TEXT("walls")) < 2) S->Trouble += S->Level(TEXT("walls")) ? .02f : .05f; return; } if (const ADHDeep* Dp = ADHDeep::Get(this)) if (Dp->Under(Me)) return;
	C->Alert(1.6f, Me); C->Tell(TEXT("Everybody heard that")); for (ADHPerson* P : C->People) if (IsValid(P) && !P->bCop && !P->bFoe && !P->bKeep && FVector::Dist(P->GetActorLocation(), Me) < 8000.) P->Scare(Me, 9.f);
}

/** Once a frame on foot: loading, winding up, choosing, and an officer who looks twice. */
void ADHNick::Armed(float Dt, bool bKeys, bool bHitL, bool bHeld)
{
	UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); APlayerController* PC = Cast<APlayerController>(GetController()); if (!S || !C || !PC) return; const float Real = FMath::Min(.1f, Dt / FMath::Max(.05f, GetWorld()->GetWorldSettings()->GetEffectiveTimeDilation()));
	if (!S->Hand.IsEmpty() && !S->HasArm(S->Hand)) S->Hand.Reset(); if (S->Hand != HadArm) { HadArm = S->Hand; if (!HadArm.IsEmpty()) { LastHand = HadArm; ShowFor = 2.4f; Moves.Fight = FMath::Max(Moves.Fight, 2.5f); C->Sound(TEXT("clank"), GetActorLocation(), .12f, 2.2f); } Loading = 0.f; Shot = .25f; Charge = 0.f; Moves.Steady = 0.f; Moves.Blow = 0; }
	const FDHArm* A = FDHArms::Get(S->Hand); const bool bFree1 = !Car && !Carrying() && Hp > 0.f && Lies <= 0.f && !Busy(); ShowFor = FMath::Max(0.f, ShowFor - Dt); Chained = FMath::Max(0.f, Chained - Dt); Queued = FMath::Max(0.f, Queued - Dt); Kicked = FMath::FInterpConstantTo(Kicked, 0.f, Dt, 4.f);
	if (Loading > 0.f && A) { Loading -= Dt; if (Loading <= 0.f) { const int32 Have = S->Shots.FindRef(A->Id), Rm = S->Room(A->Id); S->In.Add(A->Id, FMath::Min(Have, A->bEach ? S->Loaded(A->Id) + 1 : Rm)); C->Sound(TEXT("gun_load"), GetActorLocation(), .5f, FMath::FRandRange(.95f, 1.05f)); if (A->bEach && S->Loaded(A->Id) < FMath::Min(Rm, Have)) Loading = A->Load * (1.f - .12f * S->Grade.FindRef(A->Id)); } }
	// the ring: a tap draws or puts away, holding opens it, the mouse wheel takes the next
	const TArray<FString> All = S->ArmSlots(); auto Open = [&](bool b) { if (bRing == b) return; bRing = b; Point = FVector2D(0); PickArm = S->Hand; UGameplayStatics::SetGlobalTimeDilation(this, b ? .22f : 1.f); C->Sound(TEXT("ui"), GetActorLocation(), .2f, b ? 1.3f : 1.1f); };
	if (!bFree1 || bMenu || Moves.Blow) { KeyFor = 0.f; Open(false); }
	else if (bKeys)
	{
		const int32 By = PC->WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1 : PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) ? -1 : 0; if (By) { TArray<FString> Q = All; Q.Remove(FString()); const int32 I = FMath::Max(0, Q.Find(S->Hand.IsEmpty() ? LastHand : S->Hand)); S->Hand = Q[(I + (S->Hand.IsEmpty() ? 0 : By) + Q.Num()) % Q.Num()]; }
		if (PC->WasInputKeyJustPressed(EKeys::X)) KeyFor = .001f; else if (KeyFor > 0.f) { KeyFor += Real; if (PC->IsInputKeyDown(EKeys::X)) { if (KeyFor > .22f) { Open(true); if (Point.Size() >= .4) { const FString To = All[(int32(FMath::RoundToInt((FMath::Atan2(Point.Y, Point.X) + PI * .5) / (2. * PI / All.Num()))) + All.Num()) % All.Num()]; if (To != PickArm) { PickArm = To; C->Sound(TEXT("ui"), GetActorLocation(), .12f, 1.6f); } } } } else { if (bRing) { const FString To = PickArm; Open(false); S->Hand = To; } else S->Hand = !S->Hand.IsEmpty() ? FString() : LastHand == TEXT("crowbar") || S->Carry.Contains(LastHand) ? LastHand : FString(TEXT("crowbar")); KeyFor = 0.f; } }
		if (PC->WasInputKeyJustPressed(EKeys::R)) Reload();
	}
	if (FreezeT > 0.f) { FreezeT -= Real; if (FreezeT <= 0.f && !bRing) UGameplayStatics::SetGlobalTimeDilation(this, 1.f); } BlockAge = bBlock ? BlockAge + Dt : 0.f; Opening = FMath::Max(0.f, Opening - Dt); if (ADHPerson* M = Aimed.Get(); M && Moves.Blow && Moves.Tm < Moves.HitAt && M->Mood != ADHPerson::Down) { /* the feet carry a blow to the one it is meant for */ const FDHArm* Am = Moves.Blow == 3 ? FDHArms::Get(S->Hand) : nullptr; const FVector To = (M->GetActorLocation() - GetActorLocation()) * FVector(1, 1, 0); const double Fr = To.Size() * .01 - (Am ? Am->Far - .8 : Moves.Act == TEXT("kick") || Moves.Act == TEXT("round") ? 1.25 : Moves.Act == TEXT("knee") || Moves.Act == TEXT("elbow") ? .80 : 1.05); if (Fr > 0. && GetCharacterMovement()->IsMovingOnGround()) GetCharacterMovement()->Velocity = To.GetSafeNormal() * FMath::Clamp(Fr / FMath::Max(.05, double(Moves.HitAt - Moves.Tm)), 0., 6.) * 100.; }
	A = FDHArms::Get(S->Hand); const bool bGun1 = A && A->bGun; if (bRing) { bHitL = bHeld = false; bBlock = bAiming = false; Moves.bGuard = false; }
	if (bGun1) { Moves.Fight = FMath::Max(Moves.Fight, .4f); if (bFree1 && bHitL) Shoot(); Charge = HeldFor = 0.f; }
	else if (bFree1)
	{
		if (Moves.Blow && Moves.Tm > .06f && bHitL) Queued = .45f; if (Moves.Blow && Moves.Blow != 4 && !(Moves.bHeavy) && Queued > 0.f && Moves.Tm > Moves.HitAt && Moves.Tm > Moves.Long * .68f) Moves.Blow = 0; HeldFor = bHeld && !bBlock ? HeldFor + Dt : 0.f;
		if (!Moves.Blow) { if (Charge > 0.f && (HeldFor == 0.f || Stamina < .05f)) Punch(1, Charge > .35f); else if (bHitL || Queued > 0.f) Punch(1 + (Fist++ & 1)); /* from behind his guard too: it stays up */ else if (HeldFor > .5f) { Charge = FMath::Min(1.f, Charge + Dt / .55f); Moves.Fight = FMath::Max(Moves.Fight, 2.f); } }
	}
	else Charge = HeldFor = 0.f;
	Moves.Steady = FMath::FInterpConstantTo(Moves.Steady, bAiming ? 1.f : 0.f, Dt, 5.f); Moves.Charge = Charge; Moves.Kicked = Kicked; Moves.bLoading = Loading > 0.f; Moves.Arm = bFree1 ? S->Hand : FString();
	{ const float Vs = FMath::Clamp(float(GetVelocity().Size2D()) / 300.f, 0.f, 1.4f) * (GetCharacterMovement()->IsMovingOnGround() ? 1.f : 0.f), Sd = FMath::Sin(Stride * PI - .5); Moves.Gait = FMath::Lerp(Moves.Gait, FVector(Sd * .009, -Sd * Sd * .010, 0.) * Vs * (Moves.Steady > .5f ? .3 : 1.), 1. - FMath::Exp(-Dt * 14.)); }
	// an officer who sees it looks twice, and then asks
	Glance -= Dt; if (Glance <= 0.f) { Glance = .4f; bool bSaw = false; if (A && A->Id != TEXT("knuckles") && bFree1 && C->Wanted == 0 && !bBlue && (A->Id != TEXT("crowbar") || S->Start == 0)) for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bCop && It->Mood != ADHPerson::Down && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 1600.) { FHitResult H; if (!GetWorld()->LineTraceSingleByObjectType(H, It->GetActorLocation() + FVector(0, 0, 60.), GetActorLocation() + FVector(0, 0, 50.), FCollisionObjectQueryParams(ECC_WorldStatic))) { bSaw = true; break; } }
		if (bSaw) { Noticed += .4f; if (Noticed > .4f && Noticed < .9f) C->Tell(TEXT("They're looking at your hands")); if (Noticed > 2.6f) { Noticed = 0.f; C->Alert(bGun1 ? 1.6f : .8f, GetActorLocation()); } } else Noticed = FMath::Max(0.f, Noticed - .15f); }
}

/** The thing itself, in the right hand; and the chain, link by link. */
void ADHNick::Carried(float Dt)
{
	USkeletalMeshComponent* M = GetMesh(); const FString Id = Moves.Arm; const bool bChain = Id == TEXT("chain"); Flash = FMath::Max(0.f, Flash - Dt * 9.5f); Blink->SetIntensity(Flash * 60.f); Blink->SetVisibility(Flash > 0.f);
	if (Id != InHand || M->GetSkeletalMeshAsset() != HandOf)
	{
		InHand = Id; HandOf = M->GetSkeletalMeshAsset(); Tool->SetStaticMesh(Id.IsEmpty() || bChain ? nullptr : ArmMesh(Id)); Rope.Reset(); Links->ClearInstances(); if (bChain) { Links->SetStaticMesh(ArmMesh(TEXT("link"))); for (int32 I = 0; I < 16; I++) Links->AddInstance(FTransform::Identity, true); }
		Place(M, Tool);
	}
	if (!bChain) return; const FTransform X = Tool->GetComponentTransform(); const FVector Root = X.GetLocation(), Up = X.GetUnitAxis(EAxis::Z); constexpr int32 N = 17; constexpr double St = 5.2; if (Rope.Num() != N || FVector::Dist(Rope[0], Root) > 200.) { Rope.SetNum(N); RopeWas.SetNum(N); for (int32 I = 0; I < N; I++) RopeWas[I] = Rope[I] = Root - FVector(0, 0, St * I); }
	const double T = FMath::Clamp(double(Dt), .004, .033); for (int32 I = 1; I < N; I++) { const FVector V = (Rope[I] - RopeWas[I]) * .985; RopeWas[I] = Rope[I]; Rope[I] += V - FVector(0, 0, 980. * T * T); }
	for (int32 Z = 0; Z < 10; Z++) { Rope[0] = Root; Rope[1] = FMath::Lerp(Rope[1], Root + Up * St, .5); for (int32 I = 1; I < N; I++) { const FVector D = Rope[I] - Rope[I - 1]; const FVector Fx = D * (1. - St / FMath::Max(.01, D.Size())); if (I == 1) Rope[I] -= Fx; else { Rope[I] -= Fx * .5; Rope[I - 1] += Fx * .5; } } }
	for (int32 I = 0; I < 16; I++) { const FVector Y = (Rope[I + 1] - Rope[I]).GetSafeNormal(); Links->UpdateInstanceTransform(I, FTransform(FQuat(Y, PI * .5 * (I % 2)) * FRotationMatrix::MakeFromZX(Y, Y ^ FVector(.3, .9, .1)).ToQuat(), (Rope[I] + Rope[I + 1]) * .5), true, I == 15, true); }
}
