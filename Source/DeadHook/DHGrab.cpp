#include "DHGrab.h"
#include "DHFolk.h"
#include "DHPaper.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHStory.h"
#include "DHState.h"
#include "DHGarage.h"
#include "DHTown.h"
#include "DHNet.h"
#include "DHCar.h"
#include "DHArms.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	FString Any(std::initializer_list<const TCHAR*> L) { return FString(*(L.begin() + FMath::RandRange(0, int32(L.size()) - 1))); }
	struct FShop { const TCHAR* Id; const TCHAR* Name; double X0, X1, Back, Door; float Call; double Cu, Cv; };
	const FShop Shops[5] = { { TEXT("diner"), TEXT("Blue Comet Diner"), -55.55, -44.45, 19.6, -45.80, 30.f, 6.6, 5.4 }, { TEXT("clothes"), TEXT("Dry Goods & Workwear"), -43.55, -34.45, 20.4, -43.35, 42.f, 6.6, 5.6 }, { TEXT("pawn"), TEXT("Pawnshop"), -13.55, -4.45, 20.8, -5.80, 20.f, 4.3, 4.3 }, { TEXT("bar"), TEXT("The Rookery"), 26.45, 35.55, 24.35, 26.65, -1.f, 5.4, 3.2 }, { TEXT("guns"), TEXT("Suds-O-Mat"), 46.45, 55.55, 18.6, 46.65, -1.f, 4.4, 7.9 } };
	const FVector2D Ways[5][3] = { { { 10.35, 7.6 }, { 10.35, 4.9 }, { 8.6, 4.4 } }, { { 4.5, 7.5 }, { 4.5, 5.5 }, { 5.6, 5.3 } }, { { 8.35, 6.5 }, { 8.35, 4.75 }, { 6.2, 3.7 } }, { { 8.65, 4.62 }, { 8.65, 2.75 }, { 7.6, 2.4 } }, { { 7.2, 9.8 }, { 7.2, 7.7 }, { 5.6, 7.1 } } };
	constexpr double Front = 29.6, FloorZ = 16.;
	/** A seat: metres from the west wall and the window, the way it faces, how high. */ struct FSeat { double U, V; float Yaw, H; bool bStool; };
	TArray<FSeat> SeatsOf(int32 I)
	{
		TArray<FSeat> L; auto Booth = [&](double U, double V) { L.Add({ U + .27, V + .58, 0.f, .47f, false }); L.Add({ U + 1.73, V + .58, 180.f, .47f, false }); };
		if (I == 0) { for (int32 K = 0; K < 4; K++) Booth(.35 + K * 2.32, .35); for (int32 K = 0; K < 2; K++) Booth(.25, 2.7 + K * 1.75); for (int32 K = 0; K < 7; K++) L.Add({ 3.7 + K * .86, 5.55, -90.f, .74f, true }); }
		else if (I == 3) { for (int32 K = 0; K < 6; K++) L.Add({ 2.5 + K * .98, 3.2, -90.f, .74f, true }); for (int32 K = 0; K < 2; K++) { L.Add({ 3.3 + K * 2.9, 1.15, 0.f, .46f, false }); L.Add({ 4.7 + K * 2.9, 1.15, 180.f, .46f, false }); } }
		else if (I == 4) for (int32 K = 0; K < 3; K++) L.Add({ 3.3 + K * .8, 4.3, -90.f, .46f, false }); return L;
	}
	float Nerve(const ADHPerson* P) { return FMath::Frac(P->GetUniqueID() * .6180339f) * .9f; }
	bool Showing(const UDHState* S) { return S && !S->Hand.IsEmpty() && S->Hand != TEXT("knuckles"); }
}
UDHGrab* UDHGrab::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHGrab>() : nullptr; }
ADHCity* UDHGrab::C() const { return ADHCity::Get(this); } ADHNick* UDHGrab::N() const { ADHCity* Q = C(); return Q ? Q->Nick() : nullptr; } ADHStory* UDHGrab::Y() const { return ADHStory::Get(this); } UDHState* UDHGrab::S() const { return UDHState::Get(this); }
bool UDHGrab::Free() const { const ADHStory* Q = Y(); return Q && Q->Night <= 0 && Q->Phase == ADHStory::Play; }
void UDHGrab::Shout(ADHPerson* P, const FString& T1) { if (P && N() && FVector::Dist(P->Lying(), N()->Where()) < 2600.) Y()->Say(P->bCop ? TEXT("OFFICER") : TEXT("STRANGER"), T1); }
void UDHGrab::Say(ADHPerson* P, const TCHAR* K)
{
	const FString W = K; Shout(P, W == TEXT("hostage") ? Any({ TEXT("Okay. Okay! I'm walking."), TEXT("Whatever you want. Easy."), TEXT("Do what they say! Everybody do what they say!") }) : W == TEXT("heard") ? Any({ TEXT("Who's there?"), TEXT("Back off! I see you!"), TEXT("Hey! What do you want?") }) : W == TEXT("loose") ? Any({ TEXT("I never saw you. I never saw anything."), TEXT("I'm going. I'm going!") }) : W == TEXT("standoff") ? Any({ TEXT("Let them go!"), TEXT("Easy. Nobody has to get hurt."), TEXT("Hold your fire! Hold it!") }) : Any({ TEXT("Hey! Hey, let go!"), TEXT("What is this? What do you want?"), TEXT("Somebody! Help!") }));
}
void UDHGrab::Startle(double R) { ADHNick* Q = N(); for (ADHPerson* P : C()->People) if (IsValid(P) && P != Who.Get() && !P->bCop && !P->bFoe && !P->bKeep && P->Mood == ADHPerson::Walk && FVector::Dist(P->GetActorLocation(), Q->Where()) < R) P->Scare(Q->Where(), 7.f); }

// ---- somebody by the neck ---------------------------------------------------------------------------------------------------
bool UDHGrab::Shields(const FVector& From) const { if (Truce > 0.f) return true; const ADHNick* Q = N(); if ((Stage != Keep && Stage != Tie) || !Who.IsValid() || !Q) return false; return ((From - Q->Where()).GetSafeNormal2D() | Q->GetActorForwardVector()) > .1; }
ADHPerson* UDHGrab::Behind() const
{
	ADHNick* Q = N(); const FVector Me = Q->GetActorLocation(), F = Q->GetActorForwardVector(); ADHPerson* B = nullptr; double Bd = 220.;
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { ADHPerson* P = *It; if ((P->Mood != ADHPerson::Walk && P->Mood != ADHPerson::Wait) || P->bCop || P->bFoe || P->bPlayerBody || P->bSitting || P->IsHidden() || (P->bKeep && !P->Tags.Contains(TEXT("grab")))) continue; const FVector D = P->GetActorLocation() - Me; if (FMath::Abs(D.Z) > 80. || D.Size2D() > Bd || (D.GetSafeNormal2D() | F) < .82 || (D.GetSafeNormal2D() | P->GetActorForwardVector()) < .35) continue; Bd = D.Size2D(); B = P; }
	return B;
}
void UDHGrab::Seize(ADHPerson* P)
{
	Who = P; Stage = Hold; Part = Age = Tug = Calm = 0.f; bShouted = false; HurtWas = N()->LastHurt; Need = .75f + Nerve(P) * .85f + (N()->Stamina < .3f ? .4f : 0.f); if (Job >= 0 && P == Clerk(Job)) { bOut = true; Way.Reset(); }
	if (P->bPuppet) if (UDHNet* Nt = UDHNet::Get(this)) Nt->Claim(P); P->Mood = ADHPerson::Grabbed; P->Remote = 0.f; P->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->GetCharacterMovement()->StopMovementImmediately(); P->GetCharacterMovement()->DisableMovement(); P->Body().Special = TEXT("");
	C()->Sound(TEXT("block_1"), P->GetActorLocation(), .5f, .7f); P->Voice(TEXT("fear")); C()->Crime(.4f, N()->Where(), TEXT("Somebody saw that")); UE_LOG(LogTemp, Display, TEXT("GRAB somebody by the neck"));
}
void UDHGrab::Off() { if (ADHPerson* P = Who.Get()) { P->Body().Fix = 0.f; P->Remote = 0.f; P->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); P->GetCharacterMovement()->SetMovementMode(MOVE_Falling); P->Mood = ADHPerson::Wait; P->Pause = 0.f; } if (ADHNick* Q = N()) Q->Moving().Fix = 0.f; Who = nullptr; Stage = None; Part = Tug = Calm = 0.f; }
void UDHGrab::Loose()
{
	ADHPerson* P = Who.Get(); Off(); if (!P) return; P->LaunchCharacter(N()->GetActorForwardVector() * 300., true, false); Say(P, TEXT("grab")); if (Job >= 0 && P == Clerk(Job)) { Hurry(P); return; } P->bKeep = false; if (Nerve(P) > .7f) { P->bFoe = true; P->Attack(N()); } else P->Scare(N()->Where(), 9.f); UE_LOG(LogTemp, Display, TEXT("GRAB they tore loose"));
}
void UDHGrab::WalkFree()
{
	ADHPerson* P = Who.Get(); Off(); if (!P) return; Say(P, TEXT("loose")); if (Job >= 0 && P == Clerk(Job)) Hurry(P); else { P->bKeep = false; P->Scare(N()->Where(), 9.f); } if (C()->Wanted > 0) for (ADHPerson* L : Law()) if (FVector::Dist(L->GetActorLocation(), N()->Where()) < 2500.) { Truce = 5.f; Y()->Tell(TEXT("They're busy with the hostage. Run")); break; } UE_LOG(LogTemp, Display, TEXT("GRAB let go"));
}
void UDHGrab::Out() { ADHPerson* P = Who.Get(); Off(); if (!P) return; const FVector W = N()->GetActorForwardVector(); P->Hurt(400.f, W); P->Take(TEXT("elbow"), W, true); C()->Sound(TEXT("punch_4"), P->GetActorLocation(), 1.f); }
void UDHGrab::Tied(ADHPerson* P)
{
	if (P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Held) P->KnockDown(FVector(0, 0, -30.), false); P->bTied = P->bHis = P->bKeep = true; P->bFoe = P->bShaken = false; C()->Sound(TEXT("chain"), P->Lying(), .35f, 1.3f); C()->Crime(.3f, N()->Where(), TEXT("Somebody saw that")); if (UDHPaper* Pp = UDHPaper::Get(this)) { Pp->Taken++; Pp->Snap(TEXT("taken")); } UE_LOG(LogTemp, Display, TEXT("GRAB tied up"));
}
bool UDHGrab::Wrestle(float Dt, bool bUse, bool bDown, bool bF, bool bHit)
{
	ADHPerson* P = Who.Get(); ADHNick* Q = N(); if (!P || P->Mood != ADHPerson::Grabbed) { Off(); return false; } if (Q->Car || Q->Hp <= 0.f || Q->Lies > 0.f || Q->LastHurt > HurtWas || Q->Busy()) { Loose(); return false; }
	Age += Dt; Truce = FMath::Max(0.f, Truce); const FVector F = Q->GetActorForwardVector(), Lf(F.Y, -F.X, 0.); const bool bKept = Stage == Keep; const FVector To = Q->GetActorLocation() + F * (bKept ? 44. : 46.) + (bKept ? Lf * 17. : FVector(0)); P->SetActorLocation(FMath::Lerp(P->GetActorLocation(), FVector(To.X, To.Y, Q->GetActorLocation().Z - 3.), 1. - FMath::Exp(-Dt * 18.)), false, nullptr, ETeleportType::TeleportPhysics); P->SetActorRotation(FMath::RInterpTo(P->GetActorRotation(), FRotator(0., F.Rotation().Yaw, 0.), Dt, 12.f)); P->Remote = bKept && Q->GetVelocityNow() > .3f ? 1.4f : .01f;
	FDHMoves& A = P->Body(); FDHMoves& B = Q->Moving(); const double J = Tug > 0.f ? FMath::Sin(Age * 21.) * .05 : bKept ? FMath::Sin(Age * 3.) * .008 : FMath::Sin(Age * 17.) * .03; A.Fix = 1.f; A.FixFist = .6f; if (bKept) { A.FixL = FVector(-.08, 1.40 + J, .21); A.FixR = FVector(.34, 1.52 + J, .16); } else { A.FixL = FVector(-.10, 1.42 + J, .20); A.FixR = FVector(.10, 1.42 - J, .20); }
	B.Fix = 1.f; B.FixFist = .6f; B.FixL = FVector(.02, 1.36, .60); B.FixR = B.Arm.IsEmpty() ? FVector(.10, 1.43, .40) : FVector(0);
	if ((Stage == Hold && FMath::FRand() < Dt * 9.f) || (Stage == Tie && FMath::FRand() < Dt * 2.5f) || (Tug > 0.f && FMath::FRand() < Dt * 8.f)) A.Reel(P->GetMesh(), FVector(FMath::FRandRange(-1., 1.), FMath::FRandRange(-1., 1.), 0.).GetSafeNormal(), .35f, Any({ TEXT("hook"), TEXT("body"), TEXT("cross") }));
	if (bKept)
	{
		Watch -= Dt; if (Watch <= 0.f) { Watch = 1.f; Startle(1100.); if (!bStand && C()->Wanted > 0) { bool bNear = false; for (ADHPerson* L : Law()) bNear |= FVector::Dist(L->GetActorLocation(), Q->Where()) < 2200.; Faced = bNear ? Faced + 1 : 0; if (Faced > 2) { Faced = 0; Begin(-1); } } if (Deal != TEXT("road") && C()->Wanted < 2) for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bCop && It->Mood != ADHPerson::Down && C()->Sees(It->GetActorLocation(), 24.)) { Y()->Wanted(2); break; } }
		if (Tug > 0.f) { Tug -= Dt; Q->Stamina = FMath::Max(0.f, Q->Stamina - Dt * .12f); Q->Hint = TEXT("E   They're pulling loose. Hold on"); if (bUse) { Tug = 0.f; Calm = FMath::FRandRange(8.f, 15.f) * (1.4f - Nerve(P) * .7f); C()->Sound(TEXT("block_0"), P->GetActorLocation(), .5f, .7f); Q->Shake = FMath::Max(Q->Shake, .15f); } else if (Tug <= 0.f) Loose(); return true; }
		Calm -= Dt; if (Calm <= 0.f) { Tug = 1.6f; Say(P, TEXT("grab")); P->Voice(TEXT("effort")); return true; } if (bF) { WalkFree(); return true; } if (bHit) { Out(); return true; }
		if (Job >= 0 && Take(Q, bUse, bDown, false, Dt)) { Q->Hint2 = TEXT("F   Let them go"); return true; } Q->Hint = TEXT("E   Hold to tie them"); Q->Hint2 = TEXT("F   Let them go"); if (bUse) { Stage = Tie; Part = 0.f; } return true;
	}
	if (!bDown) { if (Stage == Tie) { Stage = Keep; Part = 0.f; if (Calm <= 0.f) { Calm = FMath::FRandRange(8.f, 15.f) * (1.4f - Nerve(P) * .7f); Say(P, TEXT("hostage")); UE_LOG(LogTemp, Display, TEXT("GRAB a hostage")); } } else Loose(); return true; }
	Q->Stamina = FMath::Max(0.f, Q->Stamina - Dt * .26f); if (Stage == Hold)
	{
		Part = FMath::Min(1.f, Part + Dt / Need); Q->Hint = TEXT("E   Hold on"); Q->HoldPart = Part; if (!bShouted && Age > FMath::Min(1.3f, Need * .8f)) { bShouted = true; Say(P, TEXT("grab")); C()->Crime(.6f, Q->Where(), TEXT("Somebody called the police")); Startle(1600.); } if (Part >= 1.f) { Stage = Tie; Part = Age = 0.f; } return true;
	}
	const float Was = Part; Part += Dt / (3.f * (S()->Goods.Contains(TEXT("ties")) ? .6f : 1.f)); Q->Hint = TEXT("E   Tying them up"); Q->HoldPart = FMath::Min(1.f, Part); if (int32(Was * 7.f) != int32(Part * 7.f)) C()->Sound(TEXT("lock"), P->GetActorLocation(), .3f, FMath::FRandRange(.6f, .8f)); if (bHit) { Out(); return true; } if (Part >= 1.f) { Off(); Tied(P); } return true;
}
bool UDHGrab::Offers(const FVector& Me) const { return Job >= 0 || Holding(); }
bool UDHGrab::Run(ADHNick* Q, const TArray<FDHOffer>& E, bool bUse, bool bDown, bool bF, bool bHit, float Dt)
{
	if (Holding()) return Wrestle(Dt, bUse, bDown, bF, bHit);
	if (Stage == Knot)
	{
		ADHPerson* P = Who.Get(); if (!P || P->Mood != ADHPerson::Held || Q->Body != P || Q->Car || Q->Hp <= 0.f) { Stage = None; Who = nullptr; return false; } Age += Dt; if (!bDown) { Stage = None; Who = nullptr; return true; } /* they are up already; who keeps hold of the key ties them as well */
		if (Age > .5f) { Q->Hint = TEXT("E   Tying them up"); const float Was = Part; Part += Dt / (3.f * (S()->Goods.Contains(TEXT("ties")) ? .6f : 1.f)); Q->HoldPart = Part; if (int32(Was * 7.f) != int32(Part * 7.f)) C()->Sound(TEXT("lock"), P->Lying(), .3f, .7f); } if (Part >= 1.f) { Stage = None; Who = nullptr; Tied(P); } return true;
	}
	if (Q->Car || Q->Carrying() || Q->Busy() || Q->Hp <= 0.f || Q->Moving().Blow || Q->Moving().bGuard) return false; if (Job >= 0 && Take(Q, bUse, bDown, bF, Dt)) return true; if (!Free()) return false; const FVector Me = Q->GetActorLocation();
	if (E.Num() && E[0].Text == TEXT("Pick them up")) { ADHPerson* B = nullptr; double Bd = 185.; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->Mood == ADHPerson::Down) { const double D = FVector::Dist2D(It->Lying(), Me); if (D < Bd) { Bd = D; B = *It; } } if (B && !B->bTied && !B->bDeadNow && !B->bPlayerBody) { Q->Hint = TEXT("E   Pick up. Hold to tie"); if (bUse) { Who = B; Stage = Knot; Part = Age = 0.f; B->Pick(Q->GetRootComponent()); Q->Body = B; } return true; } }
	if (E.Num() && E[0].Rank < 0.) return false; ADHPerson* P = Behind(); if (!P) return false; if (Q->GetVelocityNow() > 4.7f) { if (FMath::FRand() < Dt * 2.f) { Say(P, TEXT("heard")); P->Scare(Me, 6.f); } return false; } if (FVector::Dist2D(P->GetActorLocation(), Me) > 125.) return false; Q->Hint = TEXT("E   Hold to grab them"); if (bUse) Seize(P); return true;
}

// ---- the five stores --------------------------------------------------------------------------------------------------------
FVector UDHGrab::At(int32 I, double U, double V, double Z) { return FVector((Shops[I].X0 + U) * 100., (Front - V) * 100., FloorZ + Z); }
FVector UDHGrab::Door(int32 I) { return FVector((Shops[I].Door + .57) * 100., Front * 100., FloorZ); }
int32 UDHGrab::Inside(const FVector& P) { if (P.Z > 340. || P.Z < -50. || P.Y > Front * 100. || P.Y < 1800.) return -1; for (int32 I = 0; I < 5; I++) if (P.X > Shops[I].X0 * 100. && P.X < Shops[I].X1 * 100. && P.Y > Shops[I].Back * 100.) return I; return -1; }
ADHPerson* UDHGrab::Clerk(int32 I) const { UDHGarage* G = UDHGarage::Get(this); return G ? G->Clerk(I) : nullptr; }
bool UDHGrab::Robbed(int32 I) const { const int32* Nt = S()->Prep.Find(FString(TEXT("robbed_")) + Shops[I].Id); return Nt && *Nt == S()->Prep.FindRef(TEXT("night")) + 1; }
void UDHGrab::HandsUp(ADHPerson* P, bool bUp) { if (!P) return; FDHMoves& M = P->Body(); M.Fix = bUp ? 1.f : 0.f; M.FixFist = 0.f; M.FixL = FVector(-.34, 1.78, .16); M.FixR = FVector(.34, 1.78, .16); }
bool UDHGrab::March(ADHPerson* P, const FVector& To, float Sp, float Dt)
{
	const FVector A = P->GetActorLocation(), D = (To - A) * FVector(1, 1, 0); const double L = D.Size(); P->Remote = Sp; P->SetActorRotation(FMath::RInterpTo(P->GetActorRotation(), FRotator(0., D.Rotation().Yaw, 0.), Dt, 9.f)); if (L < 14.) { P->Remote = 0.f; return true; } P->SetActorLocation(FVector(A.X, A.Y, FloorZ + 92.) + D / L * FMath::Min(L, double(Sp * 100.f * Dt)), false, nullptr, ETeleportType::TeleportPhysics); return false;
}
/** People at the tables: put there when he is near, taken away when he is not. */
void UDHGrab::Fill(int32 I)
{
	static const int32 Many[5] = { 6, 1, 1, 6, 3 }; TArray<FSeat> L = SeatsOf(I); for (int32 K = L.Num() - 1; K > 0; K--) L.Swap(K, FMath::RandRange(0, K)); UDHFolk* Fo = UDHFolk::Get(this); static const TCHAR* Sh[5] = { TEXT("diner"), TEXT("clothes"), TEXT("pawn"), TEXT("bar"), TEXT("guns") }; const TArray<int32> Rg = Fo ? Fo->At(Sh[I]) : TArray<int32>(); for (int32 K = 0; K < FMath::Max(Many[I], Rg.Num()) && L.Num(); K++) { const FSeat Q = L.Pop(); const int32 Rn = Rg.IsValidIndex(K) ? Rg[K] : -1; if (Rn < 0 && FMath::FRand() < .25f) continue; ADHPerson* P = ADHPerson::Make(this, At(I, Q.U, Q.V), Q.Yaw, Rn >= 0 ? UDHFolk::LookOf(Rn) : FMath::RandRange(0, 6)); if (Rn >= 0) Fo->Tag(P, Rn); P->bSitting = true; P->GetCharacterMovement()->DisableMovement(); P->SetActorEnableCollision(false); P->SetActorLocation(At(I, Q.U, Q.V, Q.H * 100. + 32.)); P->Tags.Add(TEXT("guest")); if (Q.bStool) P->Tags.Add(TEXT("stool")); Seated[I].Add(P); }
}
void UDHGrab::Rise(ADHPerson* P) { P->bSitting = false; P->Body().Fix = 0.f; P->Body().Special = TEXT(""); const FVector F = P->GetActorForwardVector(); FVector Q = P->GetActorLocation(); Q += P->Tags.Contains(TEXT("stool")) ? FVector(0, 65., 0) : FVector(0, -75., 0.) + F * 10.; Q.Z = FloorZ + 95.; P->SetActorLocation(Q, false, nullptr, ETeleportType::TeleportPhysics); P->SetActorEnableCollision(true); P->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); P->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
/** Out of the door, as fast as it goes, and away. */
void UDHGrab::Hurry(ADHPerson* P)
{
	if (!P || P->Mood == ADHPerson::Down) return; const int32 I = Inside(P->GetActorLocation()); HandsUp(P, false); if (P->bSitting) Rise(P); if (I < 0) { P->bKeep = false; P->Scare(N()->Where(), 9.f); return; } FGoing G; G.P = P; const FVector D = Door(I); if (I == 4 && P->GetActorLocation().Y < (Front - 5.75) * 100.) G.Way.Add(At(I, 6.95, 6.6)), G.Way.Add(At(I, 6.95, 5.2)); G.Way.Add(D - FVector(0, 130., 0)); G.Way.Add(D + FVector(0, 190., 0)); P->Mood = ADHPerson::Wait; P->GetCharacterMovement()->DisableMovement(); Going.Add(G); for (auto& L : Seated) L.Remove(P);
}
void UDHGrab::Panic(int32 I) { Alarm = 0.f; for (int32 K = Seated[I].Num() - 1; K >= 0; K--) if (Seated[I][K].IsValid()) Hurry(Seated[I][K].Get()); C()->Crime(.6f, N()->Where(), TEXT("Somebody called the police")); }
void UDHGrab::People(float Dt)
{
	ADHNick* Q = N(); const FVector Me = Q->Where(); Look -= Dt; if (Look <= 0.f) { Look = 1.f; for (int32 I = 0; I < 5; I++) { const double D = FVector::Dist2D(Me, At(I, (Shops[I].X1 - Shops[I].X0) * .5, 0.)); Seated[I].RemoveAll([](const TWeakObjectPtr<ADHPerson>& P) { return !P.IsValid() || P->Mood == ADHPerson::Down || !P->bSitting; }); const bool bDone = Robbed(I); ADHPiece* Pc = ADHTown::Get(this)->Standing(FString(TEXT("room_")) + Shops[I].Id); if (D < 4600. && Free() && !bDone && !(Fills & (1 << I)) && Pc && Pc->bDone) { Fills |= 1 << I; Fill(I); } else if (D > 6400. && (Fills & (1 << I))) { Fills &= ~(1 << I); for (auto& P : Seated[I]) if (P.IsValid()) { C()->People.Remove(P.Get()); P->Destroy(); } Seated[I].Reset(); if (UDHGarage* G = UDHGarage::Get(this)) G->NewClerk(I); } } }
	for (int32 K = Going.Num() - 1; K >= 0; K--) { FGoing& G = Going[K]; ADHPerson* P = G.P.Get(); if (!P || P->Mood == ADHPerson::Down || !G.Way.Num()) { Going.RemoveAt(K); continue; } if (March(P, G.Way[0], 4.4f, Dt)) { G.Way.RemoveAt(0); if (!G.Way.Num()) { P->Remote = 0.f; P->GetCharacterMovement()->SetMovementMode(MOVE_Falling); P->bKeep = false; C()->Nearest(P); P->Scare(Me, 12.f); Going.RemoveAt(K); } } }
}
void UDHGrab::Start(int32 I)
{
	Job = I; T = Force = Turned = Pick = 0.f; Sum = 0; bCalled = bLocked = bOut = bTrouble = bCoat = false; Took.Reset(); Way.Reset(); Loot.Reset(); const float H = S()->Warm(TEXT("robbery")), Less = FMath::Lerp(1.f, .45f, H); auto L = [&](const TCHAR* W, int32 M, float Lg) { Loot.Add({ W, FMath::RoundToInt(M * Less / 10.f) * 10, Lg, 0.f }); };
	if (I == 0) L(TEXT("Empty the register"), 220, 5.f); else if (I == 1) L(TEXT("Empty the register"), 170, 4.5f); else if (I == 2) { L(TEXT("Empty the register"), 330, 6.f); L(TEXT("Break the glass and take the rings"), 380, 4.f); } else if (I == 3) { L(TEXT("Empty the register"), 210, 5.f); L(TEXT("Take Costa's envelope, under the bar"), 620, 3.f); } else { L(TEXT("Empty the cash box"), 760, 6.f); L(TEXT("Take the shells under the counter"), 0, 2.5f); }
	CallIn = Shops[I].Call * FMath::Lerp(1.f, .6f, H); ADHPerson* K = Clerk(I); if (K) { HandsUp(K, true); K->Voice(TEXT("fear")); Shout(K, I == 4 ? FString(TEXT("You're robbing a gun store. Think about it.")) : Any({ TEXT("Okay. Okay! Hands are up."), TEXT("Take it. It's not even my money."), TEXT("Easy. I have a cat.") })); }
	if (I == 1 || I == 4) for (int32 G = Seated[I].Num() - 1; G >= 0; G--) Hurry(Seated[I][G].Get()); if (I == 0) for (auto& P : Seated[I]) if (P.IsValid()) P->Body().Bow = .75f; UE_LOG(LogTemp, Display, TEXT("ROB %s, %d guests"), Shops[I].Name, Seated[I].Num());
}
void UDHGrab::ComeOut() { ADHPerson* K = Clerk(Job); if (!K || bOut || Way.Num() || K->Mood == ADHPerson::Down) return; for (const FVector2D& W : Ways[Job]) Way.Add(At(Job, W.X, W.Y)); K->GetCharacterMovement()->DisableMovement(); K->SetActorEnableCollision(false); Shout(K, Any({ TEXT("I'm coming out. Slowly. Knees like these, always slowly."), TEXT("Fine. Fine! Coming round.") })); }
void UDHGrab::Unlock(bool bLoud) { if (bLocked && bLoud) C()->Sound(TEXT("lock"), Door(FMath::Max(0, Job)), .8f, 1.2f); bLocked = false; if (IsValid(Lock)) Lock->Destroy(); Lock = nullptr; }
void UDHGrab::Police() { bCalled = true; Y()->Say(TEXT("RADIO"), TEXT("Robbery in progress on Mercer. All units.")); Y()->Wanted(2); Begin(Job); }
void UDHGrab::Rob(float Dt)
{
	T += Dt; ADHNick* Q = N(); ADHPerson* K = Clerk(Job); const int32 I = Job; if (Q->Car || Inside(Q->Where()) != I) { Finish(); return; } const bool bDown = !K || K->Mood == ADHPerson::Down; const bool bWaits = !bDown && !bOut && !Way.Num();
	if (K && !bDown && K != Who.Get() && !(bTrouble && I == 4)) { if (Way.Num()) { if (March(K, Way[0], 1.9f, Dt)) { Way.RemoveAt(0); if (!Way.Num()) { bOut = true; K->SetActorEnableCollision(true); K->GetCharacterMovement()->SetMovementMode(MOVE_Falling); K->Tags.AddUnique(TEXT("grab")); K->Mood = ADHPerson::Wait; } } } else if (bOut && K->Mood == ADHPerson::Wait) K->SetActorRotation(FMath::RInterpTo(K->GetActorRotation(), FRotator(0., 90., 0.), Dt, 6.f)); else if (bWaits) K->SetActorRotation(FMath::RInterpTo(K->GetActorRotation(), FRotator(0., (Q->Where() - K->GetActorLocation()).Rotation().Yaw, 0.), Dt, 4.f)); }
	if (I == 0) { if (T > 13.f && !bTrouble && Stage == None && bWaits) { bTrouble = true; ADHPerson* M = ADHPerson::Make(this, At(0, 10.4, 9.), 90.f, 5); M->Who = TEXT("COOK"); M->Hp = 78.f; M->bArmed = M->bFoe = true; M->Give(TEXT("bat")); M->Attack(Q); Y()->Say(TEXT("COOK"), Any({ TEXT("Who's yelling in my diner?"), TEXT("I just mopped that!") })); } if (T > 6.f && T < 7.f && Seated[0].Num() > 2) { ADHPerson* P = Seated[0].Last().Get(); if (P && FVector::Dist2D(P->GetActorLocation(), Q->Where()) > 250.) { Hurry(P); T = 7.f; } } }
	else if (I == 2) { if (T > 3.5f && !bTrouble && !Holding() && bWaits) { bTrouble = bLocked = true; C()->Sound(TEXT("lock"), Door(2), 1.f, .7f); C()->Sound(TEXT("car_alarm"), At(2, 4.5, 5., 200.), .5f, 1.6f); Shout(K, Any({ TEXT("You're locked in, genius."), TEXT("That's a two-inch bolt. Good luck.") })); Y()->Tell(TEXT("He pushed a button. The door is locked")); AActor* B = GetWorld()->SpawnActor<AActor>(); UBoxComponent* X = NewObject<UBoxComponent>(B); B->SetRootComponent(X); X->SetBoxExtent(FVector(65., 6., 130.)); X->SetCollisionProfileName(TEXT("BlockAll")); X->SetCollisionObjectType(ECC_WorldStatic); X->RegisterComponent(); B->SetActorLocation(Door(2) + FVector(0, 27., 130.)); Lock = B; } }
	else if (I == 3) { if (T > 2.2f && !bTrouble) { bTrouble = true; int32 Most = 2; for (int32 G = Seated[3].Num() - 1; G >= 0; G--) { ADHPerson* P = Seated[3][G].Get(); if (!P) continue; if (Most-- > 0) { Rise(P); Seated[3].RemoveAt(G); P->bFoe = true; P->Hp = FMath::FRandRange(60.f, 80.f); P->Attack(Q); if (Most == 1) Shout(P, Any({ TEXT("In here? You're robbing here?"), TEXT("Sit down, tow man. Or don't.") })); } else Hurry(P); } } }
	else if (I == 4 && !bTrouble && bWaits && Stage == None) { const UDHState* St = S(); const FVector D = (K->GetActorLocation() - Q->Where()).GetSafeNormal2D(); const bool bCov = Q->Gun() && St->Loaded(St->Hand) > 0 && (D | Q->GetActorForwardVector()) > .86; Turned = bCov ? 0.f : Turned + Dt; if (Turned > (T < 4.f ? 2.4f : 1.1f)) { bTrouble = true; HandsUp(K, false); K->bGun = K->bFoe = true; K->Give(TEXT("revolver")); K->Hp = 80.f; K->Attack(Q); Shout(K, TEXT("Wrong laundry.")); } }
	if (bLocked && Holding()) { Unlock(true); Shout(Who.Get(), TEXT("It's open! It's open!")); } if (CallIn > 0.f && !bCalled) { CallIn -= Dt * (Holding() ? .45f : 1.f); if (CallIn <= 0.f) Police(); }
}
int32 UDHGrab::Paid(const FLoot& L) const { return L.Done >= 1.f ? L.Money : int32(L.Money * FMath::FloorToFloat(L.Done * 5.f) / 5.f / 5.f) * 5; }
bool UDHGrab::Take(ADHNick* Q, bool bUse, bool bDown, bool bF, float Dt)
{
	const FVector Me = Q->GetActorLocation(); ADHPerson* K = Clerk(Job); const bool bWaits = K && K->Mood != ADHPerson::Down && !bOut && !Way.Num() && !(bTrouble && Job == 4) && Stage == None; const FDHArm* Ar = FDHArms::Get(S()->Hand);
	if (bLocked && FVector::Dist2D(Me, Door(Job)) < 160.) { Q->Hint = TEXT("E   Force the door"); if (bDown) { const float Was = Force; Force += Dt / FMath::Max(1.6f, 5.f * (Ar ? Ar->Open : 1.8f)); if (int32(Was * 6.f) != int32(Force * 6.f)) C()->Sound(*FString::Printf(TEXT("crash_%d"), FMath::RandRange(0, 3)), Me, .4f, .8f); if (Force >= 1.f) Unlock(true); } Q->HoldPart = Force; return true; }
	const FVector Ct = At(Job, Shops[Job].Cu, Shops[Job].Cv); const bool bNear = FMath::Abs(Me.X - Ct.X) < 300. && FMath::Abs(Me.Y - Ct.Y) < 115.;
	if (bNear && bWaits) { Q->Hint2 = TEXT("F   Get them out here"); if (bF) { ComeOut(); return true; } }
	if (bNear && Loot.Num())
	{
		FLoot& L = Loot[0]; Q->Hint = TEXT("E   ") + L.Text + (L.Money ? FString::Printf(TEXT(". $%d"), L.Money - Paid(L)) : FString()); Q->HoldPart = L.Done; if (!bDown) return true; const int32 Was = Paid(L); if (L.Done == 0.f && L.Text.StartsWith(TEXT("Break"))) C()->Sound(TEXT("glass_0"), Me, 1.f); L.Done = FMath::Min(1.f, L.Done + Dt / L.Long); const int32 Now = Paid(L); if (Now > Was) { Sum += Now - Was; S()->Earn(Now - Was); C()->Sound(TEXT("under_chime"), Me, .35f, 1.5f); }
		if (L.Done >= 1.f) { Loot.RemoveAt(0); if (Job == 3 && !Loot.Num()) { Y()->Tell(TEXT("That one was Costa's. He'll hear about it")); Crew = 7.f; } else if (Job == 4 && !Loot.Num()) { int32 Got = 0; bool bAny = false; for (const TCHAR* G : { TEXT("revolver"), TEXT("pump"), TEXT("beanbag") }) if (S()->HasArm(G)) { bAny = true; const int32 B = S()->Shots.FindRef(G); S()->AddShots(G, 8); Got += S()->Shots.FindRef(G) - B; } if (!bAny) { S()->Earn(120); Sum += 120; Y()->Tell(TEXT("Shells for guns you don't own. $120 at the pawnshop")); } else Y()->Tell(FString::Printf(TEXT("%d shots on you, and the rest is in the armory"), Got)); } S()->Keep(); } return true;
	}
	if (bNear && bWaits) return true; if (Stage != None) return false;
	if (Job == 1 && !bCoat && FVector::Dist2D(Me, At(1, 2., 7.)) < 160.) { Q->Hint = TEXT("E   Put on something else"); Pick = bDown ? Pick + Dt / 2.5f : 0.f; Q->HoldPart = Pick; if (Pick >= 1.f) { Pick = 0.f; bCoat = true; if (C()->Wanted == 0) C()->Heat = 0.f; Y()->Tell(TEXT("A new coat. It's yours now. They're looking for the other one")); } return true; }
	if (Job == 0) for (auto& W : Seated[0]) if (ADHPerson* P = W.Get()) { const FVector D = P->GetActorLocation() - Me; if (Took.Contains(P) || D.Size2D() > 170. || (D.GetSafeNormal2D() | Q->GetActorForwardVector()) < .3) continue; Q->Hint = TEXT("E   Take their wallet"); Pick = bDown ? Pick + Dt / .9f : 0.f; Q->HoldPart = Pick; if (Pick >= 1.f) { Pick = 0.f; Took.Add(P); const int32 G = FMath::RandRange(3, 14) * 5; Sum += G; S()->Earn(G); C()->Sound(TEXT("under_chime"), Me, .35f, 1.4f); Y()->Tell(FString::Printf(TEXT("$%d"), G)); } return true; } return false;
}
void UDHGrab::Finish()
{
	const int32 I = Job; Unlock(false); Job = -1; Alarm = 0.f; for (auto& P : Seated[I]) if (P.IsValid()) P->Body().Bow = 0.f; ADHPerson* K = Clerk(I); if (K && K != Who.Get() && K->Mood != ADHPerson::Down && !bOut) HandsUp(K, false); if (Sum == 0 && !bCalled && T < 6.f) { C()->Crime(.4f, N()->Where(), TEXT("Somebody called the police")); return; }
	S()->Prep.Add(FString(TEXT("robbed_")) + Shops[I].Id, S()->Prep.FindRef(TEXT("night")) + 1); if (UDHPaper* Pp = UDHPaper::Get(this)) Pp->Note(TEXT("robbed"), Sum, Shops[I].Name); S()->Stir(TEXT("robbery"), .25f); S()->Keep(); Y()->Tell(FString::Printf(TEXT("$%d out of %s"), Sum, Shops[I].Name)); UE_LOG(LogTemp, Display, TEXT("ROB over: $%d out of %s, wanted %d"), Sum, Shops[I].Name, C()->Wanted); if (bCoat && C()->Wanted > 0 && !Holding() && !bStand) { C()->Heat = .95f; } else if (!bCalled && CallIn > 0.f) C()->Crime(.9f, N()->Where(), TEXT("Somebody called the police"));
}

// ---- the man with the megaphone ---------------------------------------------------------------------------------------------
TArray<ADHPerson*> UDHGrab::Law() const { TArray<ADHPerson*> L; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) if (It->bCop && It->Mood == ADHPerson::Chase) L.Add(*It); return L; }
int32 UDHGrab::Harm() const { return Y()->Felled; }
void UDHGrab::Tell(const TCHAR* W)
{
	Talk = 3.5f; const FString K = W; Y()->Say(TEXT("NEGOTIATOR"), K == TEXT("hello") ? Any({ TEXT("This is the police. Nobody is in a hurry. Talk to me."), TEXT("You in there. My name is Frank. Let's all go home tonight.") }) : K == TEXT("alone") ? Any({ TEXT("You're in there by yourself. Come out with your hands up."), TEXT("There's nobody left to hide behind. Walk out.") }) : K == TEXT("think") ? Any({ TEXT("A clear road. Give me a minute, I have to ask."), TEXT("The road. All right. I'm asking. Don't do anything.") }) : K == TEXT("road") ? Any({ TEXT("The road is yours. Let them go at your car."), TEXT("Everybody back! Let them through. You have the road.") }) : K == TEXT("time") ? Any({ TEXT("You want time. Fine. You've got it."), TEXT("More time. I'll tell them. They won't like it.") }) : K == TEXT("no") ? Any({ TEXT("That's all the time there is."), TEXT("No more. They're lacing their boots.") }) : K == TEXT("thanks") ? Any({ TEXT("Good. That was the right thing. Now you."), TEXT("They're out. Thank you. Your turn.") }) : K == TEXT("last") ? FString(TEXT("Fifteen seconds. I can't hold them any longer.")) : K == TEXT("in") ? FString(TEXT("Go! Go! Go!")) : FString(TEXT("That wasn't the deal. That was not the deal."))); UE_LOG(LogTemp, Display, TEXT("STANDOFF %s"), W);
}
void UDHGrab::Begin(int32 AtShop) { if (bStand) return; bStand = true; Shop = AtShop; Clock = 32.f; bStorm = bHad = bHello = bWarned = false; Given = 0; Deal.Reset(); StandFor = Talk = Lone = Wait = 0.f; Man = nullptr; Storm.Reset(); if (Shop >= 0) { for (int32 I = 0; I < 2; I++) C()->AddDriver(true, 45., 110.); C()->LastSeen = Door(Shop); } UE_LOG(LogTemp, Display, TEXT("STANDOFF begins")); }
void UDHGrab::End() { bStand = false; Deal.Reset(); Man = nullptr; Storm.Reset(); }
bool UDHGrab::Talks() const { return bStand && Man.IsValid() && Talk > 0.f; }
bool UDHGrab::Asking() const { return bStand && (Stage == Keep || Stage == Tie) && Deal.IsEmpty() && Man.IsValid() && !bStorm; }
void UDHGrab::Ask(int32 W) { if (!Asking()) return; if (W == 1) { Deal = TEXT("ask"); Wait = 9.f; Clock = FMath::Max(Clock, 14.f); Tell(TEXT("think")); } else if (Given >= 2) Tell(TEXT("no")); else { Given++; Clock += 40.f; bWarned = false; Tell(TEXT("time")); } }
TArray<FString> UDHGrab::Status() const { TArray<FString> L; if (!bStand) return L; const bool bIn = Shop >= 0 && Job == Shop; if (Deal == TEXT("road")) L.Add(FString::Printf(TEXT("The road is clear  %d"), FMath::CeilToInt(Wait))); else { if (bIn && Man.IsValid() && !bStorm) L.Add(FString::Printf(TEXT("They come in  %d"), FMath::Max(0, FMath::CeilToInt(Clock)))); if (Asking()) { L.Add(TEXT("1   Ask for a clear road")); if (Given < 2) L.Add(TEXT("2   Ask for time")); } } return L; }
void UDHGrab::Stand(float Dt)
{
	ADHNick* Q = N(); ADHCity* Ct = C(); if (Q->Hp <= 0.f || Ct->Fade > 0.f || !Free()) { End(); return; } StandFor += Dt; Talk = FMath::Max(0.f, Talk - Dt); const bool bHeld = Stage == Keep || Stage == Tie; if (Deal == TEXT("road")) { Road(Dt); return; } const bool bIn = Shop >= 0 && Inside(Q->Where()) == Shop && !Q->Car;
	if ((Ct->Wanted == 0 && StandFor > 1.f) || (StandFor > 4.f && !bIn && !bHeld) || Q->Car) { if (bHad && !bHeld && !bIn) Truce = FMath::Max(Truce, 6.f); End(); return; } Ct->Alert(Ct->Heat, Q->Where());
	const FVector To = Shop >= 0 ? Door(Shop) : Q->Where(); if (!Man.IsValid() || Man->Mood == ADHPerson::Down) { Man = nullptr; double B = 2600.; for (ADHPerson* L : Law()) { const double D = FVector::Dist2D(L->GetActorLocation(), To); if (D < B) { B = D; Man = L; } } if (Man.IsValid()) { Man->bGun = false; Man->Give(TEXT("")); } } else { FDHMoves& M = Man->Body(); M.Fix = 1.f; M.FixFist = .8f; M.FixL = FVector(0); M.FixR = Talk > 0.f ? FVector(.07, 1.62, .30) : FVector(.24, 1.05, .18); }
	if (bIn && !Man.IsValid()) { Lone += Dt; if (Lone > 22.f) { Lone = -40.f; for (int32 I = 0; I < 2; I++) { ADHPerson* P = ADHPerson::Make(this, Door(Shop) + FVector((Shop < 3 ? 1. : -1.) * (2200. + I * 150.), 420., -10.), 180.f, 0, true); P->bKeep = false; P->Mood = ADHPerson::Chase; } } }
	if (bIn) for (FDHDriver& D : Ct->Drivers) if (D.bUnit && D.Car.IsValid() && FVector::Dist2D(D.Car->GetActorLocation(), To) < 2400.) D.Halt = FMath::Max(D.Halt, .5f);
	if (Man.IsValid() && !bHello && Talk <= 0.f) { bHello = true; Tell(bHeld ? TEXT("hello") : TEXT("alone")); } if (bHad && !bHeld && bIn && Stage == None) { Clock = FMath::Max(Clock, 24.f); if (Man.IsValid()) Tell(TEXT("thanks")); } if (bHeld && !bHad) Clock = FMath::Max(Clock, 40.f); bHad = bHeld;
	if (bIn && Man.IsValid() && !bStorm) { Clock -= Dt; if (Clock < 15.f && !bWarned) { bWarned = true; Tell(TEXT("last")); } if (Clock <= 0.f) { bStorm = true; Tell(TEXT("in")); int32 I = 0; for (ADHPerson* L : Law()) if (L != Man.Get() && I < 3) { Storm.Add(L, { I * .8f, 0 }); I++; } if (!I) Storm.Add(Man, { 0.f, 0 }); Unlock(true); } }
	if (Deal == TEXT("ask")) { Wait -= Dt; if (!bHeld) Deal.Reset(); else if (Wait <= 0.f) { Harm0 = Harm(); Deal = TEXT("road"); Wait = 55.f; Tell(TEXT("road")); Y()->Tell(TEXT("The road is clear. Walk them to a car and let them go")); Y()->Wanted(0); } }
}
void UDHGrab::Road(float Dt)
{
	ADHNick* Q = N(); ADHCity* Ct = C(); const bool bHeld = Stage == Keep || Stage == Tie; auto Broke = [&] { Tell(TEXT("broke")); Y()->Wanted(3); End(); }; if (Harm() > Harm0) { Broke(); return; } Ct->Heat = 0.f; Ct->Wanted = 0; Wait -= Dt; if (bHeld) { if (Wait <= 0.f) Broke(); return; }
	if (bHad) { bHad = false; Wait = 20.f; Y()->Tell(TEXT("Twenty seconds. Go")); } if (Wait <= 0.f) { const bool bNear = Man.IsValid() && FVector::Dist2D(Man->GetActorLocation(), Q->Where()) < 15000.; End(); if (bNear) Y()->Wanted(1); }
}
bool UDHGrab::Holds(ADHPerson* L, float Dt)
{
	ADHNick* Q = N(); if (!Q) return false; const FVector P = L->GetActorLocation(), T1 = Q->Where(); auto Turn = [&] { L->SetActorRotation(FMath::RInterpTo(L->GetActorRotation(), FRotator(0., (T1 - P).Rotation().Yaw, 0.), Dt, 6.f)); }; auto Go = [&](const FVector& G, float Sp) { L->GetCharacterMovement()->MaxWalkSpeed = Sp * 100.f; L->AddMovementInput((G - P).GetSafeNormal2D()); };
	if (!bStand) { if (Q->Car || !Shields(P) || FVector::Dist(P, T1) > 600.) return false; if (FVector::Dist2D(P, T1) < 360.) Go(P + (P - T1), 1.6f); Turn(); if (FMath::FRand() < Dt * .12f) Say(L, TEXT("standoff")); return true; }
	if (Deal == TEXT("road")) { Turn(); return true; }
	if (bStorm) { TPair<float, int32>* W = Storm.Find(L); if (!W) { if (L == Man.Get()) { Turn(); return true; } return false; } if (W->Key > 0.f) { W->Key -= Dt; Turn(); return true; } const FVector G = Door(Shop) + FVector(0, W->Value ? -190. : 90., 0); if (W->Value > 1) return false; if (FVector::Dist2D(P, G) < 45.) W->Value++; else Go(G, 4.2f); return true; }
	if (Shop >= 0 && Inside(T1) == Shop) { const TArray<ADHPerson*> A = Law(); const int32 I = FMath::Max(0, A.Find(L)); const FVector Post = Door(Shop) + FVector((I / 2 + .7) * (I % 2 ? 240. : -240.), 560. + (I % 2) * 130., 0); const double D = FVector::Dist2D(P, Post); if (D > 100.) L->Walk2(Post, D > 400. ? 4.6f : 1.8f, Dt); else Turn(); return true; }
	if (Stage != Keep && Stage != Tie) return false; const double Gap = FVector::Dist2D(P, T1); if (Gap > 2400.) return false; if (Gap > 1000.) L->Walk2(T1, 2.6f, Dt); else if (Gap < 360.) { Go(P + (P - T1), 1.6f); Turn(); } else Turn(); return true;
}
void UDHGrab::Tick(float Dt)
{
	ADHNick* Q = N(); ADHStory* Yy = Y(); ADHTown* Tn = ADHTown::Get(this); if (!Q || !Yy || !Tn || !Tn->Ready() || !S() || Dt <= 0.f || Yy->Phase == ADHStory::Off) return; Truce = FMath::Max(0.f, Truce - Dt); if (!Holding() && Stage != Knot && Q->Moving().Fix > 0.f) Q->Moving().Fix = 0.f; if (Holding() && (Q->Hp <= 0.f || Q->Car)) Loose();
	People(Dt); if (Job >= 0) Rob(Dt); if (bStand) Stand(Dt); if (Crew > 0.f) { Crew -= Dt; if (Crew <= 0.f && Free() && Inside(Q->Where()) < 0) for (int32 I = 0; I < 2; I++) { ADHPerson* P = ADHPerson::Make(this, Q->Where() + Q->GetActorForwardVector() * -900. + FVector(I * 120., I * 90., -60.), 0.f, I + 1); P->bFoe = true; P->Attack(Q); if (!I) Yy->Say(TEXT("COSTA'S MAN"), TEXT("That envelope had a name on it.")); } else if (Crew <= 0.f) Crew = 1.f; }
	const int32 In = Free() && !Q->Car ? Inside(Q->Where()) : -1; if (Job >= 0 || In < 0) { if (In < 0) bGreeted = false; Alarm = Job >= 0 ? Alarm : FMath::Max(0.f, Alarm - Dt * .5f); return; } ADHPerson* K = Clerk(In); if (!K || K->Mood != ADHPerson::Wait) return;
	if (!bGreeted) { bGreeted = true; static const TCHAR* Hi[5][3] = { { TEXT("Sit anywhere that isn't wet."), TEXT("Kitchen's open. God knows why."), TEXT("You again. Coffee?") }, { TEXT("Everything's cotton. Mostly."), TEXT("That's a good color on nobody."), TEXT("You break the zipper, you own the zipper.") }, { TEXT("Buying or crying?"), TEXT("I don't ask. You don't answer."), TEXT("Everything in here has a story. Don't tell me.") }, { TEXT("What'll it be?"), TEXT("Wipe your feet. Or don't."), TEXT("No fights before midnight.") }, { TEXT("Washers are fifty cents."), TEXT("Dryer four eats socks."), TEXT("You here to wash something?") } }; Shout(K, Robbed(In) ? Any({ TEXT("You've got some nerve."), TEXT("Register's empty. You'd know.") }) : FString(Hi[In][FMath::RandRange(0, 2)])); }
	const bool bShow = Showing(S()); if (bShow && !Robbed(In)) { const FVector D = K->GetActorLocation() - Q->Where(); Aimed = D.Size2D() < 800. && (D.GetSafeNormal2D() | Q->GetActorForwardVector()) > .55 ? Aimed + Dt : 0.f; if (Aimed > .5f) { Aimed = 0.f; Start(In); return; } } else Aimed = 0.f; const bool bSwing = Q->Moving().Blow && In != 3; if (bShow || bSwing) { const float Was = Alarm; Alarm += Dt * (bSwing ? 3.f : 1.f); if (Was == 0.f) Shout(K, Any({ TEXT("Whoa. Put that away."), TEXT("Not in here. Please.") })); if (Alarm > 4.f && Seated[In].Num()) Panic(In); } else Alarm = FMath::Max(0.f, Alarm - Dt * .5f);
}
