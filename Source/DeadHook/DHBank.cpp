#include "DHBank.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHTown.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

ADHBank::ADHBank() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
ADHBank* ADHBank::Get(const UObject* On) { static TMap<TWeakObjectPtr<UWorld>, TWeakObjectPtr<ADHBank>> All; UWorld* W = On ? On->GetWorld() : nullptr; if (!W) return nullptr; TWeakObjectPtr<ADHBank>& B = All.FindOrAdd(W); if (!B.IsValid()) { TActorIterator<ADHBank> It(W); B = It ? *It : nullptr; } return B.Get(); }
ADHStory* ADHBank::Y() const { return ADHStory::Get(this); }
ADHCity* ADHBank::C() const { return ADHCity::Get(this); }
ADHNick* ADHBank::N() const { return C()->Nick(); }
UDHState* ADHBank::S() const { return UDHState::Get(this); }
ADHPerson* ADHBank::Danny() const { return Y()->Man(TEXT("danny")); }
ADHPerson* ADHBank::Sal() const { return Y()->Man(TEXT("sal")); }
int32 ADHBank::Prep(const UObject* On, const TCHAR* W) { const UDHState* Q = UDHState::Get(On); const int32* V = Q ? Q->Prep.Find(W) : nullptr; return V ? *V : 0; }
void ADHBank::Did(const UObject* On, const TCHAR* W, int32 V) { if (UDHState* Q = UDHState::Get(On)) { Q->Prep.Add(W, V); Q->Keep(); } }
bool ADHBank::Known(const UObject* On) { const UDHState* Q = UDHState::Get(On); return Q && Q->Reached > 45; }

// ---- the place -------------------------------------------------------------------------------------------------------
UStaticMeshComponent* ADHBank::Shape(AActor* Owner, USceneComponent* On, const TCHAR* Kind, const TCHAR* Mat, const FVector& Rel, const FVector& Size, const FRotator& Turn)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Owner); M->SetupAttachment(On); M->SetMobility(EComponentMobility::Movable); M->SetCollisionProfileName(TEXT("NoCollision")); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Kind, Kind)));
	if (UMaterialInterface* I = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Mat/I/%s.%s"), Mat, Mat))) M->SetMaterial(0, I); M->RegisterComponent(); M->SetRelativeLocationAndRotation(Rel, Turn); M->SetRelativeScale3D(Size); return M;
}
UStaticMeshComponent* ADHBank::Sack(AActor* Owner, USceneComponent* On, const FVector& Rel, float Turn)
{
	UStaticMeshComponent* M = Shape(Owner, On, TEXT("Sphere"), TEXT("K1441"), Rel, FVector(.44, .34, .40), FRotator(0., Turn, 0.)); Shape(Owner, M, TEXT("Cylinder"), TEXT("K1441"), FVector(0, 0, 52.), FVector(.30, .34, .22)); Shape(Owner, M, TEXT("Cylinder"), TEXT("K24"), FVector(0, 0, 44.), FVector(.24, .28, .07)); return M;
}
void ADHBank::Build()
{
	bBuilt = true; ADHTown* Tw = ADHTown::Get(this); const FTransform F = Tw->Frame(FIntPoint(3, 0)); auto Mesh = [&](int32 No, const FVector& L) { USceneComponent* P = NewObject<USceneComponent>(this); P->SetupAttachment(RootComponent); P->SetMobility(EComponentMobility::Movable); P->RegisterComponent(); P->SetWorldLocationAndRotation(F.TransformPosition(FVector(L.X, L.Z, L.Y) * 100.), F.GetRotation()); UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this); M->SetupAttachment(P); M->SetMobility(EComponentMobility::Movable); M->SetCollisionProfileName(TEXT("NoCollision")); const FString Nm = FString::Printf(TEXT("C_%04d"), No); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/%s.%s"), *Nm, *Nm))); M->RegisterComponent(); return P; };
	auto Solid = [&](USceneComponent* On, const FVector& L, const FVector& Z) { UBoxComponent* B = NewObject<UBoxComponent>(this); B->SetupAttachment(On); B->SetMobility(EComponentMobility::Movable); B->SetBoxExtent(FVector(Z.X, Z.Z, Z.Y) * 50.); B->SetCollisionProfileName(TEXT("BlockAll")); B->SetCollisionObjectType(ECC_WorldStatic); B->RegisterComponent(); B->SetWorldLocationAndRotation(F.TransformPosition(FVector(L.X, L.Z, L.Y) * 100.), F.GetRotation()); return B; };
	auto Leaf = [&](const TCHAR* Id, int32 No, const FVector& L, float Way, float Turn, float Fast, const FVector& Bc, const FVector& Bz, int32 No2 = -1, const FVector& L2 = FVector(0)) { FLeaf Q; Q.Parts[0] = Mesh(No, L); Q.Way[0] = Way; if (No2 >= 0) { Q.Parts[1] = Mesh(No2, L2); Q.Way[1] = -Way; } Q.Turn = Turn; Q.Fast = Fast; Q.Was = F.GetRotation(); Q.Solid = Solid(RootComponent, Bc, Bz); Leaves.Add(Id, Q); };
	Leaf(TEXT("front"), 0, FVector(15., .16, 29.78), 1.f, 1.5f, 1.6f, FVector(16., 1.66, 29.78), FVector(2., 3., .12), 1, FVector(17., .16, 29.78)); Leaf(TEXT("vault"), 2, FVector(14.95, .16, 20.), -1.f, 2.95f, .55f, FVector(16., 1.31, 19.85), FVector(2.1, 2.3, .3)); Leaf(TEXT("plate"), 3, FVector(14.6, .16, 16.12), 1.f, 1.95f, .55f, FVector(16., 1.56, 16.12), FVector(2.8, 2.8, .18)); Leaf(TEXT("staff"), 4, FVector(23.95, .16, 16.12), 1.f, 1.6f, 1.6f, FVector(24.5, 1.33, 16.12), FVector(1.1, 2.35, .1)); Leaf(TEXT("guard"), 5, FVector(8.4, .16, 19.64), 1.f, 1.5f, 1.6f, FVector(9., 1.36, 19.64), FVector(1.2, 2.4, .1)); Leaf(TEXT("sky"), 6, FVector(16., 7.47, 21.7), 1.f, 1.25f, 1.6f, FVector(16., 7.4, 21.), FVector(2.1, .2, 1.5)); Leaves[TEXT("sky")].bFlap = true; Open(TEXT("guard"), true, true);
	static const double Cp[3][3] = { { 21.2, 3.05, 20.15 }, { 4.75, 3.05, 29.15 }, { 27.3, 3.05, 24.4 } }, Lp[3][3] = { { 21.25, 3.1, 19.84 }, { 4.79, 3.1, 28.84 }, { 27.34, 3.1, 24.09 } }; static const double Cu[3][3] = { { 17.2, 9.85, UE_PI }, { .75, .85, .5 }, { 23.3, 5.6, 1.12 * UE_PI } };
	for (int32 I = 0; I < 3; I++) { const FVector P(Cp[I][0], Cp[I][1], Cp[I][2]); Mesh(8, P); FCam Q; USceneComponent* B = Mesh(7, P); USceneComponent* L = Mesh(9, FVector(Lp[I][0], Lp[I][1], Lp[I][2])); L->AttachToComponent(B, FAttachmentTransformRules::KeepWorldTransform); Q.Pivot = B; Q.Uv = FVector2D(Cu[I][0], Cu[I][1]); Q.Yaw = Cu[I][2]; Q.Was = B->GetComponentQuat(); Cams.Add(Q); }
}
void ADHBank::Pose(FLeaf& L) { const float E = FMath::SmoothStep(0.f, 1.f, L.Now); for (int32 I = 0; I < 2; I++) if (USceneComponent* P = L.Parts[I].Get()) P->SetWorldRotation(L.Was * FQuat(L.bFlap ? FVector::XAxisVector : FVector::ZAxisVector, (L.bFlap ? 1.f : -L.Way[I]) * L.Turn * E)); if (L.Solid.IsValid()) L.Solid->SetCollisionEnabled(L.bGone || L.Now > .35f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics); }
void ADHBank::Open(const FString& Id, bool b, bool bNow)
{
	FLeaf* L = Leaves.Find(Id); if (!L || L->bGone) return; if (L->bOpen != b && !bNow) { const bool bBig = Id == TEXT("vault") || Id == TEXT("plate"); C()->Sound(bBig ? TEXT("clank") : b ? TEXT("door_open") : TEXT("door_close"), L->Solid->GetComponentLocation(), 1.f, bBig ? .7f : 1.f); } L->bOpen = b; if (bNow) { L->Now = b ? 1.f : 0.f; Pose(*L); }
}
bool ADHBank::Shut(const FString& Id) const { const FLeaf* L = Leaves.Find(Id); return L && !L->bGone && L->Now < .35f; }
void ADHBank::Torn(const FString& Id) { FLeaf* L = Leaves.Find(Id); if (!L || L->bGone) return; L->bGone = true; L->bOpen = true; if (USceneComponent* P = L->Parts[0].Get()) { P->SetWorldLocationAndRotation(At(12.6, 17.2, .32), FQuat(FRotator(-88., 97., 0.)) * L->Was); } Pose(*L); if (USceneComponent* P = L->Parts[0].Get()) P->SetWorldRotation(FQuat(FVector::XAxisVector, UE_HALF_PI * .97) * FQuat(FVector::ZAxisVector, .2) * L->Was); }
FString ADHBank::Room(const FVector2D& Q) { return Q.Y < 7.45 ? TEXT("hall") : Q.Y < 10.3 ? TEXT("desk") : Q.X < 7.2 ? TEXT("guard") : Q.X < 16.7 ? TEXT("vault") : TEXT("staff"); }
FString ADHBank::Inside(const FVector& P) { const FVector2D Q = Uv(P); const double Z = P.Z * .01 - .95; return Q.X > .2 && Q.X < 23.8 && Q.Y > .2 && Q.Y < 13.8 && Z > -.5 && Z < 6.9 ? Room(Q) : FString(); }

// ---- who sees what ---------------------------------------------------------------------------------------------------
static bool IsFront(const FString& R) { return R == TEXT("hall") || R == TEXT("desk"); }
bool ADHBank::Clear(const FVector2D& A, const FVector2D& B) const
{
	const FString Ra = Room(A), Rb = Room(B); if (Ra == Rb || (IsFront(Ra) && IsFront(Rb))) return true; if (!IsFront(Ra) && !IsFront(Rb)) return false; const FString Bk = IsFront(Ra) ? Rb : Ra; const double K = FMath::IsNearlyEqual(A.Y, B.Y) ? 0. : (10.3 - A.Y) / (B.Y - A.Y), U = A.X + (B.X - A.X) * K;
	return Bk == TEXT("guard") ? U > 4.4 && U < 5.6 && !Shut(TEXT("guard")) : Bk == TEXT("vault") ? U > 10.95 && U < 13.05 && !Shut(TEXT("vault")) : U > 17.6 && U < 18.8;
}
float ADHBank::EyeOn(const FVector2D& From, const FVector2D& Dir, float Reach, float Wide) const
{
	ADHNick* Nk = N(); if (Nk->Car || Inside(Nk->GetActorLocation()).IsEmpty() || Nk->GetActorLocation().Z > 355.) return 0.f; const FVector2D Me = Uv(Nk->GetActorLocation()), D = Me - From; const double G = D.Size(); if (G > Reach || !Clear(From, Me) || (G > 1.3 && (D.GetSafeNormal() | Dir) < Wide)) return 0.f; return FMath::Clamp(1.25 - G / Reach, .15, 1.);
}
float ADHBank::Watched(ADHPerson*& By)
{
	float M = 0.f; By = nullptr; for (ADHPerson* P : Up()) { const FRoute* R = Routes.Find(P); if (R && R->bAsleep) continue; const FVector F = P->GetActorForwardVector(); const float E = EyeOn(Uv(P->GetActorLocation()), FVector2D(-F.X, F.Y), 11.f, .42f) * (WayIn == TEXT("front") ? .35f : 1.f); if (E > M) { M = E; By = P; } }
	for (int32 I = 0; I < Cams.Num() && I < CamsN; I++) if (Cams[I].bWorks && WayIn != TEXT("front")) { const float E = EyeOn(Cams[I].Uv, Cams[I].Dir, 9.5f, .86f) * .7f; if (E > 0.f) Cams[I].Seen = .6f; M = FMath::Max(M, E); } return M;
}

// ---- the people ------------------------------------------------------------------------------------------------------
ADHPerson* ADHBank::Person(int32 Lk, double U, double W, const FVector2D& Face, bool bLaw) { const FVector P = At(U, W); ADHPerson* M = ADHPerson::Make(this, P, (At(Face.X, Face.Y) - P).Rotation().Yaw, Lk, bLaw); M->bCop = false; return M; }
ADHPerson* ADHBank::Guard(double U, double W, const FVector2D& Face, const TArray<FVector2D>& Beat, bool bAsleep)
{
	ADHPerson* P = Person(1, U, W, Face); P->Hp = 80.f; P->Might = 1.05f; P->bFoe = true; Men.Add(P); FRoute& R = Routes.Add(P); R.Beat = Beat; R.bAsleep = bAsleep; R.Wait = 2.f + Men.Num(); P->bSitting = bAsleep; return P;
}
void ADHBank::ClearPeople() { ADHNick* Nk = N(); for (auto* L : { &Men, &Folk }) { for (ADHPerson* P : *L) if (IsValid(P)) { if (Nk && Nk->Body == P) { P->bKeep = false; continue; } C()->People.Remove(P); P->Destroy(); } L->Reset(); } Routes.Reset(); if (IsValid(RealOne)) RealOne->Destroy(); if (IsValid(Desk)) Desk->Destroy(); RealOne = Desk = nullptr; bPublic = false; }
TArray<ADHPerson*> ADHBank::Up() const { TArray<ADHPerson*> L; for (ADHPerson* P : Men) if (IsValid(P) && P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed) L.Add(P); return L; }
void ADHBank::Guards()
{
	ClearPeople(); const bool bQuiet = WayIn == TEXT("roof"); if (GuardsN > 0) Guard(4., 12.3, FVector2D(4., 13.8), {}, bQuiet && GuardsN < 3); if (GuardsN > 1) Guard(14., 9., FVector2D(8., 9.), { { 8.5, 9. }, { 15.5, 8.8 }, { 18.2, 11.4 }, { 15.5, 8.8 } }); if (GuardsN > 2) Guard(20., 3.4, FVector2D(4., 4.), { { 20., 4.6 }, { 4.6, 4.6 }, { 4., 2.2 }, { 20., 2.2 } }); if (GuardsN > 3) Guard(18.2, 11.6, FVector2D(20., 12.), { { 20.5, 11.8 }, { 18.2, 11.6 } });
}
TArray<FVector2D> ADHBank::Path(const FVector2D& A, const FVector2D& B)
{
	auto Gate = [](const FString& R, bool bOut) -> TArray<FVector2D> { TArray<FVector2D> G; if (R == TEXT("hall")) G = { { 17.4, 6.3 }, { 17.4, 8.5 } }; else if (R == TEXT("guard")) G = { { 5., 11.1 }, { 5., 9.3 } }; else if (R == TEXT("vault")) G = { { 12., 11.3 }, { 12., 9.3 } }; else if (R == TEXT("staff")) G = { { 18.2, 11.4 }, { 18.2, 9.4 } }; if (!bOut) Algo::Reverse(G); return G; };
	TArray<FVector2D> L; const FString Ra = Room(A), Rb = Room(B); if (Ra != Rb) { L.Append(Gate(Ra, true)); L.Append(Gate(Rb, false)); } L.Add(B); return L;
}
void ADHBank::Send(ADHPerson* P, const FVector2D& To, float Pace, TFunction<void()> Then) { if (!IsValid(P)) return; TArray<FVector> L; for (const FVector2D& Q : Path(Uv(P->GetActorLocation()), To)) L.Add(At(Q.X, Q.Y)); Lead(P, L, Pace, Then); }
void ADHBank::Lead(ADHPerson* P, const TArray<FVector>& L, float Pace, TFunction<void()> Then) { if (!IsValid(P)) return; FRoute& R = Routes.FindOrAdd(P); R.Path = L; R.Pace = Pace; R.Late = 0.f; R.Then = Then; R.bAsleep = false; P->bSitting = false; if (P->Mood == ADHPerson::Go) P->Mood = ADHPerson::Wait; }
void ADHBank::Walk(float Dt)
{
	TArray<TWeakObjectPtr<ADHPerson>> K; Routes.GetKeys(K); for (const auto& W : K)
	{
		ADHPerson* P = W.Get(); if (!P) { Routes.Remove(W); continue; } FRoute& R = Routes[W]; if (P->Mood != ADHPerson::Wait && P->Mood != ADHPerson::Go) continue;
		if (R.Path.Num())
		{
			R.Late += Dt; if (FVector::Dist2D(P->GetActorLocation(), R.Path[0]) < 65.) { R.Path.RemoveAt(0); R.Late = 0.f; P->Mood = ADHPerson::Wait; if (!R.Path.Num()) { TFunction<void()> Do = R.Then; R.Then = nullptr; R.Wait = FMath::FRandRange(2.5f, 5.f); if (Do) { Do(); return; } } continue; }
			if (R.Late > 9.f) { P->SetActorLocation(R.Path[0] + FVector(0, 0, 95.), false, nullptr, ETeleportType::TeleportPhysics); continue; } if (P->Mood == ADHPerson::Wait || !P->Goal.Equals(R.Path[0], 1.)) P->GoTo(R.Path[0], R.Pace); continue;
		}
		if (!R.Look.IsZero()) P->SetActorRotation(FMath::RInterpTo(P->GetActorRotation(), FRotator(0., (R.Look - P->GetActorLocation()).Rotation().Yaw, 0.), Dt, 5.f)); if (R.bAsleep || !R.Beat.Num()) continue; R.Wait -= Dt; if (R.Wait <= 0.f) { R.I = (R.I + 1) % R.Beat.Num(); Send(P, R.Beat[R.I], 1.25f); return; }
	}
}

// ---- open to the public ----------------------------------------------------------------------------------------------
FString ADHBank::WhyNot() const
{
	UDHState* Q = S(); if (Q->Times.FindRef(TEXT("bank")) > 0.f) return FString::Printf(TEXT("They're still counting. Come back in %d minutes"), FMath::CeilToInt(Q->Times.FindRef(TEXT("bank")) / 60.f)); if (!Prep(this, TEXT("looked"))) return TEXT("Have a look round inside first"); if (!Prep(this, TEXT("set"))) return TEXT("Plan it first, on the planning wall"); return TEXT("");
}
void ADHBank::Public(float Dt)
{
	ADHNick* Nk = N(); const FVector Me = Nk->Where(); const double G = FVector::Dist2D(Me, At(12., 3.)); const bool bWant = Known(this) && G < 7000. && S()->Times.FindRef(TEXT("bank")) <= 0.f;
	if (!bWant) { if (bPublic && G > 8000.) ClearPeople(); if (!bWant && Leaves[TEXT("front")].bOpen && Inside(Me).IsEmpty()) Open(TEXT("front"), false); return; }
	if (!bPublic) { ClearPeople(); GuardsN = 1; Guard(10., 1.6, FVector2D(12., -5.)); Folk.Add(Person(6, 6.6, 8.3, FVector2D(6.6, 2.))); Folk.Add(Person(1, 21., 8.9, FVector2D(18., 6.))); bPublic = true; Stay = 0.f; Shoo = 0; Asked = 0; }
	const FVector2D Q = Uv(Me); const FString R = Inside(Me); Open(TEXT("front"), C()->Wanted == 0 && (FVector::Dist2D(Me, At(12., 0.)) < 320. || !R.IsEmpty())); LineCd -= Dt; for (ADHPerson* P : Up()) if (P->Mood == ADHPerson::Fight) { C()->Crime(.9f, Me, TEXT("They pressed the button")); break; }
	if (R.IsEmpty() || Nk->Car) { Stay = 0.f; return; } if (Q.Y > 1.2 && LineCd < 0.f) { static const TCHAR* L[][2] = { { TEXT("GUARD"), TEXT("Evening. Wipe your feet.") }, { TEXT("TELLER"), TEXT("Deposits only. The other thing is by appointment.") }, { TEXT("GUARD"), TEXT("That's a vault. You can look at it from there.") } }; Hurry(L[Asked % 3][0], L[Asked % 3][1]); Asked++; LineCd = 14.f; }
	Stay += Dt; if (R == TEXT("hall")) { if (Stay > 5.f && !Prep(this, TEXT("looked"))) { Did(this, TEXT("looked"), 1); if (!Prep(this, TEXT("seed"))) Did(this, TEXT("seed"), FMath::RandRange(1, 1 << 20)); Y()->Tell(TEXT("You've seen enough. Plan the rest on the wall")); } Stare = 0.f; }
	else { Stare += Dt; if (Stare > 2.5f) { Stare = -6.f; Hurry(TEXT("GUARD"), TEXT("Staff only, pal. The street's that way.")); if (Up().Num()) Send(Up()[0], FVector2D(15.4, 6.2), 1.8f, [this] { After(9.f, [this] { if (bPublic && Up().Num()) Send(Up()[0], FVector2D(10., 1.6)); }); }); if (++Shoo >= 3) C()->Crime(.9f, Me, TEXT("They pressed the button")); } }
}

void ADHBank::Tick(float Dt)
{
	Super::Tick(Dt); ADHTown* Tw = ADHTown::Get(this); if (!Tw || !Tw->Ready() || !C() || !N() || !Y()) return; if (!bBuilt) Build(); Age += Dt; if (float* R = S()->Times.Find(TEXT("bank"))) *R = FMath::Max(0.f, *R - Dt); for (int32 I = Later.Num() - 1; I >= 0; I--) if ((Later[I].Key -= Dt) <= 0.f) { TFunction<void()> Do = Later[I].Value; Later.RemoveAt(I); Do(); break; }
	for (auto& K : Leaves) { FLeaf& L = K.Value; const float W = L.bOpen ? 1.f : 0.f; if (L.bGone || L.Now == W) continue; L.Now = FMath::FInterpConstantTo(L.Now, W, Dt, L.Fast); Pose(L); }
	const bool bNear = FVector::Dist2D(N()->Where(), At(12., 7.)) < 9000.; if (bNear) for (int32 I = 0; I < Cams.Num(); I++) { FCam& K = Cams[I]; K.bWorks = I < CamsN; K.Seen = FMath::Max(0.f, K.Seen - Dt); if (K.Seen > 0.f || !K.bWorks) continue; const float A = FMath::Sin(Age * .45f + I * 2.f) * .75f; K.Dir = FVector2D(FMath::Cos(K.Yaw + A), FMath::Sin(K.Yaw + A)); if (USceneComponent* P = K.Pivot.Get()) P->SetWorldRotation(FQuat(FVector::ZAxisVector, -A) * K.Was); }
	Walk(Dt); if (!bOn) Public(Dt);
}
