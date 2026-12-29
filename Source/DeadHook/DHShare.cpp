// One city for everybody on the network. Every PC works out the streets round its own player; each car, person and thing has one owner, whose word goes, and is a puppet on the others.
// Whatever somebody touches is theirs from then on. A crime runs on the PC of whoever started it; the others hear what there is to do, and whoever does a part of it does it for all.
#include "DHNet.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHGarage.h"
#include "DHKeep.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHThing.h"
#include "DHTow.h"
#include "DHTown.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "IPAddress.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SocketSubsystem.h"

static constexpr uint32 Magic = 0x44484b35, PARK = 0x40000000u, BYHAND = 0x80000000u;
static const TArray<FString>& CarKinds() { static TArray<FString> K; if (!K.Num()) { FString T; FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Data/cars.json"))); TSharedPtr<FJsonObject> O; if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), O) && O) for (const auto& Q : O->Values) K.Add(FString(Q.Key)); K.Sort(); } return K; }
static uint32& NetOf(AActor* A) { static uint32 None; if (ADHCar* C = Cast<ADHCar>(A)) return C->Net; if (ADHPerson* P = Cast<ADHPerson>(A)) return P->Net; if (ADHThing* T = Cast<ADHThing>(A)) return T->Net; None = 0; return None; }
static void SetPuppet(AActor* A, bool bOn) { if (ADHCar* C = Cast<ADHCar>(A)) C->bPuppet = bOn; else if (ADHPerson* P = Cast<ADHPerson>(A)) P->bPuppet = bOn; else if (ADHThing* T = Cast<ADHThing>(A)) T->bPuppet = bOn; }
static bool AtHome(const FVector& P) { return P.X > -30. && P.X < 4300. && P.Y > -420. && P.Y < 2500.; }

// ------------------------------------------------------------------ whose it is
/** The number of anything, given out now if it has none yet. Parked cars have the same one everywhere. */
uint32 UDHNet::Number(AActor* A)
{
	uint32& G = NetOf(A); if (G) return G; ADHCar* C = Cast<ADHCar>(A); G = C && C->ParkId ? PARK | (C->ParkId & 0x3FFFFFFFu) : uint32(FMath::Max(Me, 0) + 1) << 24 | Counter++; FEnt& E = Ents.Add(G); E.Actor = A; E.Owner = Me; E.Epoch = 1; E.Type = C ? 0 : Cast<ADHPerson>(A) ? 1 : 2; return G;
}
/** From here on it is worked out on this PC. */
void UDHNet::Claim(AActor* A)
{
	if (!bOn || !A) return; const uint32 G = NetOf(A); FEnt* E = Ents.Find(G); if (!E || E->Owner == Me) return; UE_LOG(LogTemp, Display, TEXT("SHARE %08x is mine now, was %d's"), G, E->Owner); E->Owner = Me; E->Epoch++; Own(*E);
}
void UDHNet::Own(FEnt& E)
{
	AActor* A = E.Actor.Get(); if (!A) return; SetPuppet(A, false); ADHCity* C = ADHCity::Get(this);
	if (ADHCar* V = Cast<ADHCar>(A)) { V->SetHitched(false); V->bKeep = E.bKeep; V->Hull->SetPhysicsLinearVelocity(FVector(E.Speed * V->GetActorForwardVector() * 100.)); if (V->Sitter) { V->bDriven = true; if (!C->Drivers.ContainsByPredicate([V](const FDHDriver& D) { return D.Car == V; })) { const FVector F = V->GetActorForwardVector(); FDHDriver& D = C->Drivers.AddDefaulted_GetRef(); D.Car = V; D.H = FMath::Abs(F.X) > FMath::Abs(F.Y) ? FVector2D(FMath::Sign(F.X), 0) : FVector2D(0, FMath::Sign(F.Y)); D.bUnit = V->Sitter->bCop; } } }
	else if (ADHPerson* P = Cast<ADHPerson>(A)) { P->Remote = 0.f; P->bKeep = E.bKeep; if (P->Mood <= ADHPerson::Flee || (P->Mood >= ADHPerson::Chase && P->Mood <= ADHPerson::Fight)) { P->SetActorEnableCollision(true); P->GetCharacterMovement()->SetMovementMode(MOVE_Falling); if (P->Mood == ADHPerson::Fight && !P->Foe.IsValid()) P->Attack(C->Nick()); C->Nearest(P); } C->People.AddUnique(P); }
	else if (ADHThing* T = Cast<ADHThing>(A)) if (!T->bHeld && !T->LiesIn) T->Let(T->GetActorLocation(), FVector(0));
}
void UDHNet::Lose(FEnt& E)
{
	AActor* A = E.Actor.Get(); if (!A) return; SetPuppet(A, true); ADHCity* C = ADHCity::Get(this);
	if (ADHCar* V = Cast<ADHCar>(A)) { E.bKeep = V->bKeep; C->Drivers.RemoveAll([V](const FDHDriver& D) { return D.Car == V; }); if (C->Truck && C->Truck->Gear && C->Truck->Gear->Load == V) C->Truck->Gear->Load = nullptr; V->SetHitched(true); }
	else if (ADHPerson* P = Cast<ADHPerson>(A)) { E.bKeep = P->bKeep; P->Remote = .01f; if (P->Mood != ADHPerson::Down) P->GetCharacterMovement()->DisableMovement(); C->People.Remove(P); }
	else if (ADHThing* T = Cast<ADHThing>(A)) T->Mesh->SetSimulatePhysics(false);
}
bool UDHNet::Far(const FVector& At, double Metres) const { for (const auto& O : Others) if (FVector::DistSquared(O.Value.At, At) < FMath::Square(Metres * 100.)) return false; return true; }
/** Whether this PC fills the streets there: whoever is nearest does. */
bool UDHNet::Mine(const FVector& At) const { if (!bOn || !Others.Num()) return true; const double D = FVector::DistSquared2D(ADHCity::Get(this)->Nick()->Where(), At); for (const auto& O : Others) { const double X = FVector::DistSquared2D(O.Value.At, At); if (X < 4500. * 4500. || X < D || (X == D && O.Key < Me)) return false; } return true; }
/** I am leaving and somebody else is still there: it is theirs now. */
bool UDHNet::Give(AActor* A)
{
	if (!bOn || !A || !Others.Num()) return false; const uint32 G = NetOf(A); if (!G) return false; FEnt* E = Ents.Find(G); if (!E) return false; if (E->Owner != Me) return true; int32 To = -1; double B = FMath::Min(17000., FVector::Dist2D(ADHCity::Get(this)->Nick()->Where(), A->GetActorLocation()) * .7); for (const auto& O : Others) { const double D = FVector::Dist2D(O.Value.At, A->GetActorLocation()); if (D < B) { B = D; To = O.Key; } } if (To < 0) return false; E->Owner = To; Lose(*E); E->Seen = FPlatformTime::Seconds(); const FDHJson J = MakeShared<FJsonObject>(); J->SetNumberField(TEXT("g"), G); Tell(To, TEXT("give"), J); return true;
}

// ------------------------------------------------------------------ how it is told
static void Deg(FArchive& Ar, double& V) { uint16 X = Ar.IsSaving() ? FRotator::CompressAxisToShort(V) : 0; Ar << X; if (Ar.IsLoading()) V = FRotator::DecompressAxisFromShort(X); }
static void Place(FArchive& Ar, FVector& P) { int32 X = FMath::RoundToInt(P.X), Y = FMath::RoundToInt(P.Y); int16 Z = FMath::Clamp(FMath::RoundToInt(P.Z), -32000, 32000); Ar << X << Y << Z; if (Ar.IsLoading()) P = FVector(X, Y, Z); }
void UDHNet::Word(FArchive& Ar, uint32& G, FEnt& E)
{
	Ar << E.Type << G << E.Epoch; Place(Ar, E.At); Deg(Ar, E.Turn.Yaw); int16 Sp = FMath::Clamp(FMath::RoundToInt(E.Speed * 100.f), -32000, 32000); Ar << Sp << E.Flags << E.Look << E.Hp; E.Speed = Sp * .01f; if (E.Type == 0) { Deg(Ar, E.Turn.Pitch); Deg(Ar, E.Turn.Roll); Ar << E.Kind << E.Steer << E.R << E.G << E.B; } else { Ar << E.In << E.Mood; if (E.Type == 2) Ar << E.Id << E.Title << E.Goods; }
}
void UDHNet::Fill(FEnt& E)
{
	AActor* A = E.Actor.Get(); E.At = A->GetActorLocation(); E.Turn = A->GetActorRotation(); E.Speed = 0.f; E.Flags = 0; E.Look = 0; E.Hp = 100;
	if (ADHCar* V = Cast<ADHCar>(A)) { E.Kind = FMath::Max(0, CarKinds().IndexOfByKey(V->Kind)); E.Speed = V->Speed; E.Steer = FMath::Clamp(int32(V->Steer * 100.f), -127, 127); const FColor K = V->Paint.ToFColor(true); E.R = K.R; E.G = K.G; E.B = K.B; E.Hp = FMath::Clamp(int32(V->Hp), 0, 200); E.Flags = (V->bLightsOn ? 1 : 0) | (V->bSiren ? 2 : 0) | (V->bPolice ? 4 : 0) | (V->Sitter ? 8 : 0) | (V->bStolen ? 16 : 0) | (V->bKeep ? 32 : 0) | (V->bLocked ? 64 : 0) | (V == ADHCity::Get(this)->Truck || V->bMine ? 128 : 0); if (V->Sitter) E.Look = (V->Sitter->Skin & 127) | (V->Sitter->bCop ? 128 : 0); return; }
	if (ADHPerson* P = Cast<ADHPerson>(A)) { E.At = P->Lying(); E.Look = P->Skin & 127; E.Mood = P->Mood == ADHPerson::Grabbed ? ADHPerson::Wait : P->Mood; E.Hp = FMath::Clamp(int32(P->Hp), 0, 200); E.Speed = P->GetVelocity().Size2D() * .01f; E.Flags = (P->bCop ? 1 : 0) | (P->bFoe ? 2 : 0) | (P->bKeep ? 4 : 0) | (P->bArmed ? 8 : 0) | (P->bTied ? 16 : 0) | (P->bSitting ? 32 : 0) | (P->bDeadNow ? 64 : 0); E.In = P->Mood == ADHPerson::Held ? BYHAND | uint32(FMath::Max(Me, 0)) : P->Mood == ADHPerson::Stowed && P->LiesIn ? Number(P->LiesIn) : P->Mood == ADHPerson::Ride && P->Car ? Number(P->Car) : 0u; if (P->Mood == ADHPerson::Ride) E.Speed = P->Seat; return; }
	if (ADHThing* T = Cast<ADHThing>(A)) { E.Id = T->Id; E.Title = T->Title; E.Goods = T->Goods; E.In = T->bHeld ? BYHAND | uint32(FMath::Max(Me, 0)) : T->LiesIn ? Number(T->LiesIn) : 0u; E.Mood = 0; }
}
/** Everything of mine that others can see, a few to a packet. */
void UDHNet::Report()
{
	ADHCity* C = ADHCity::Get(this); ADHStory* Y = ADHStory::Get(this); UDHGarage* Gr = UDHGarage::Get(this); TArray<AActor*> L; auto Tells = [&](AActor* A, bool bAlways) { const uint32 G = NetOf(A); if (G && !(G & PARK) && int32(G >> 24) != FMath::Max(Me, 0) + 1) bAlways = true; if (bAlways || !Far(A->GetActorLocation(), 260.)) L.Add(A); };
	for (TActorIterator<ADHCar> It(GetWorld()); It; ++It) { ADHCar* V = *It; if (V->bPuppet || V->bPlayer || (V->bAdrift && !(Y && Y->Cars.FindKey(V))) || Riding.Contains(V)) continue; if (V->ParkId && !V->Net && !V->bStolen && !V->bHitched && FVector::DistSquared2D(V->GetActorLocation(), V->ParkedAt) < 120. * 120.) continue; if (!V->Net && AtHome(V->GetActorLocation())) continue; if (!V->Net && (V->bMine || V == C->Truck) && FVector::Dist2D(V->GetActorLocation(), FVector(1800., -1900., 0.)) < 3000.) continue; Tells(V, Y && Y->Cars.FindKey(V)); }
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { ADHPerson* P = *It; if (P->bPuppet || P->bPlayerBody || (Gr && P == Gr->Danny && AtHome(P->GetActorLocation())) || (P->Mood == ADHPerson::Ride && P->Seat == 0) || (AtHome(P->GetActorLocation()) && P->Mood != ADHPerson::Held && P->Mood != ADHPerson::Stowed)) continue; Tells(P, Y && Y->Folk.FindKey(P)); }
	for (TActorIterator<ADHThing> It(GetWorld()); It; ++It) if (!It->bPuppet && !(AtHome(It->GetActorLocation()) && !It->bHeld && !It->LiesIn)) Tells(*It, Y && Y->Goods.FindKey(*It));
	TArray<uint8> B; auto Start = [&] { B.Reset(); FMemoryWriter W(B); uint32 M = Magic; uint8 K = 5; int32 I = Me; W << M << K << I; }; auto Out = [&] { if (B.Num() <= 9) return; if (bHost) for (const FPeer& P : Peers) Send(B, *P.Address); else if (Host) Send(B, *Host); }; Start();
	for (AActor* A : L) { uint32 G = Number(A); FEnt& E = Ents.FindChecked(G); if (E.Owner != Me) continue; E.Actor = A; Fill(E); FMemoryWriter W(B, false, true); Word(W, G, E); if (B.Num() > 1050) { Out(); Start(); } } Out(); Told = L.Num();
}
void UDHNet::Hear(FMemoryReader& R, int32 From)
{
	const double T = FPlatformTime::Seconds(); while (!R.AtEnd() && !R.IsError())
	{
		uint32 G = 0; FEnt W; Word(R, G, W); if (R.IsError() || W.At.ContainsNaN() || W.Type > 2 || W.Id.Len() > 40 || W.Title.Len() > 60 || W.Goods.Len() > 40) return; FEnt* E = Ents.Find(G); if (E && E->Actor.IsValid() && E->Actor == ADHCity::Get(this)->Nick()->Car && E->Owner == Me) { if (int8(W.Epoch - E->Epoch) >= 0) E->Epoch = W.Epoch + 1; continue; }
		if (E && (int8(W.Epoch - E->Epoch) < 0 || (W.Epoch == E->Epoch && From != E->Owner && From > E->Owner))) continue; if (!E) { E = &Ents.Add(G); E->Type = W.Type; } const bool bWasMine = E->Owner == Me && E->Actor.IsValid(); const TWeakObjectPtr<AActor> A = E->Actor; const bool bKept = E->bKeep; *E = W; E->Actor = A; E->bKeep = W.Type == 0 ? (W.Flags & 32) != 0 : W.Type == 1 ? (W.Flags & 4) != 0 : bKept; E->Owner = From; E->Seen = T; if (bWasMine) { const bool bK = E->bKeep; Lose(*E); E->bKeep = bK; }
	}
}
/** The others' cars, people and things, where they are by now. */
void UDHNet::Puppets(float Dt)
{
	ADHCity* C = ADHCity::Get(this); ADHTown* Tw = ADHTown::Get(this); ADHStory* Y = ADHStory::Get(this); ADHNick* N = C->Nick(); const double T = FPlatformTime::Seconds(); TArray<uint32> Dead; int32 Made = 0; auto Hands = [&](uint32 In) -> ADHPerson* { const FOther* O = Others.Find(int32(In & 0xffffu)); return O ? O->Body.Get() : nullptr; };
	for (auto& K : Ents)
	{
		FEnt& E = K.Value; AActor* A = E.Actor.Get(); if (E.Owner == Me) { if (!A) Dead.Add(K.Key); continue; } const bool bDriven = Others.Contains(E.Owner) && Others[E.Owner].CarNet == K.Key; if (bDriven) E.Seen = T;
		if (T - E.Seen > (Others.Contains(E.Owner) ? 4. : 1.)) { ADHCar* V = Cast<ADHCar>(A); const bool bStory = A && Y && (Y->Cars.FindKey(V) || Y->Folk.FindKey(Cast<ADHPerson>(A)) || Y->Goods.FindKey(Cast<ADHThing>(A))); if (bStory || (V && V == C->Truck)) { E.Owner = Me; E.Epoch++; Own(E); continue; } Dead.Add(K.Key); if (A) { if (V) { if (N->Car == V) continue; if (V->Sitter) V->Sitter->Destroy(); } A->Destroy(); } continue; }
		const bool bNear = Tw->Loaded(E.At); const FVector At = E.At + (E.Type == 0 || E.Mood < ADHPerson::Ride || E.Mood > ADHPerson::Down ? E.Turn.Vector() * E.Speed * 100. * FMath::Min(.3, T - E.Seen) : FVector(0));
		if (!A) { if (!bNear || Made > 2 || bDriven) continue; Made++; if (E.Type == 0) { ADHCar* V = nullptr; if (K.Key & PARK) V = C->Stood(K.Key & 0x3FFFFFFFu); if (!V) V = C->Spawn(CarKinds()[FMath::Clamp(int32(E.Kind), 0, CarKinds().Num() - 1)], FVector2D(E.At) * .01, FVector2D(E.Turn.Vector()), (E.Flags & 4) != 0, FLinearColor(FColor(E.R, E.G, E.B))); A = V; } else if (E.Type == 1) { A = ADHPerson::Make(this, E.At + FVector(0, 0, 5.), E.Turn.Yaw, E.Look, (E.Flags & 1) != 0); } else { ADHThing* H = ADHThing::Make(this, E.Id, E.Title, E.At); if (H) H->Goods = E.Goods; A = H; } if (!A) continue; NetOf(A) = K.Key; E.Actor = A; const bool bK = E.bKeep; Lose(E); E.bKeep = bK; }
		if (ADHCar* V = Cast<ADHCar>(A))
		{
			if (bDriven) continue; V->bKeep = true; V->bLightsOn = E.Flags & 1; V->bSiren = E.Flags & 2; V->bStolen = E.Flags & 16; V->bLocked = E.Flags & 64; V->bTheirs = E.Flags & 128; V->Hp = E.Hp; V->Speed = E.Speed; V->Steer = E.Steer * .01f; if (E.Flags & 8) { if (!V->Sitter && bNear) if (ADHPerson* P = ADHPerson::Make(this, E.At, 0.f, E.Look & 127, (E.Look & 128) != 0)) { P->bPuppet = true; P->Sit(V); C->People.Remove(P); } } else if (V->Sitter) { V->Sitter->Destroy(); V->SetSitter(nullptr); }
			const FVector Q = FVector::Dist(V->GetActorLocation(), At) > 1500. ? At : FMath::VInterpTo(V->GetActorLocation(), At, Dt, 10.f); V->SetActorLocationAndRotation(Q, FQuat::Slerp(V->GetActorQuat(), E.Turn.Quaternion(), FMath::Min(1.f, Dt * 10.f)), false, nullptr, ETeleportType::TeleportPhysics); V->Roll(E.Speed * Dt / FMath::Max(.1f, V->WheelRadius), true, true); V->SetActorHiddenInGame(!bNear); if (V->Sitter) V->Sitter->SetActorHiddenInGame(!bNear);
		}
		else if (ADHPerson* P = Cast<ADHPerson>(A))
		{
			P->bCop = E.Flags & 1; P->bFoe = E.Flags & 2; P->bKeep = true; P->bArmed = E.Flags & 8; P->bTied = E.Flags & 16; P->bSitting = E.Flags & 32; const int32 M = E.Mood; P->Remote = FMath::Max(.01f, M == ADHPerson::Ride ? .01f : E.Speed);
			if (M == ADHPerson::Held) { ADHPerson* By = Hands(E.In); if (P->Mood != ADHPerson::Held && By) { P->KnockLocal(); P->PickLocal(By->GetRootComponent()); } } else if (M == ADHPerson::Stowed) { const FEnt* In = Ents.Find(E.In); ADHCar* Vc = In ? Cast<ADHCar>(In->Actor.Get()) : nullptr; if (Vc && (P->Mood != ADHPerson::Stowed || P->LiesIn != Vc)) { P->KnockLocal(); P->StowLocal(Vc); } }
			else if (M == ADHPerson::Ride) { const FEnt* In = Ents.Find(E.In); ADHCar* Vc = In ? Cast<ADHCar>(In->Actor.Get()) : nullptr; if (Vc && P->Car != Vc) { if (P->Car) P->StepOut(1.); P->SitIn(Vc, FMath::Max(1, int32(E.Speed))); } }
			else if (M == ADHPerson::Down) { if (P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed) P->LayDown(E.At + FVector(0, 0, 20.)); else if (P->Mood != ADHPerson::Down) { P->bDeadNow = E.Flags & 64; P->KnockLocal(); } else if (FVector::Dist2D(P->Lying(), E.At) > 220. && bNear && T - E.Fixed > 1.5) { E.Fixed = T; P->LayDown(E.At + FVector(0, 0, 30.)); } }
			else { if (P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed) P->WakeUp(E.At); if (P->Mood == ADHPerson::Ride && P->Car) P->StepOut(1.); P->Mood = ADHPerson::EMood(M); P->Hp = FMath::Max(1, int32(E.Hp)); P->GetCharacterMovement()->DisableMovement(); const FVector Q = FVector::Dist(P->GetActorLocation(), At) > 700. ? At : FMath::VInterpTo(P->GetActorLocation(), At, Dt, 10.f); P->SetActorLocationAndRotation(Q, FMath::RInterpTo(P->GetActorRotation(), FRotator(0., E.Turn.Yaw, 0.), Dt, 10.f), false, nullptr, ETeleportType::TeleportPhysics); P->SetActorHiddenInGame(!bNear); }
			if (M != ADHPerson::Stowed) P->SetActorHiddenInGame(!bNear);
		}
		else if (ADHThing* H = Cast<ADHThing>(A)) { H->Goods = E.Goods; if (E.In & BYHAND) { ADHPerson* By = Hands(E.In); if (By && !H->bHeld) H->Hold(By->GetRootComponent()); } else if (E.In) { const FEnt* In = Ents.Find(E.In); ADHCar* Vc = In ? Cast<ADHCar>(In->Actor.Get()) : nullptr; if (Vc && H->LiesIn != Vc) H->Stow(Vc); } else { if (H->bHeld || H->LiesIn) { H->Let(E.At, FVector(0)); H->Mesh->SetSimulatePhysics(false); } H->SetActorLocationAndRotation(FMath::VInterpTo(H->GetActorLocation(), E.At, Dt, 12.f), E.Turn); H->SetActorHiddenInGame(!bNear); } H->bPuppet = true; }
	}
	for (uint32 K : Dead) Ents.Remove(K);
	if (C->Wanted > 0) { LawIn -= Dt; if (LawIn <= 0.f) { LawIn = 1.f; bool bTheirs = false; for (const auto& O : Others) bTheirs |= O.Value.Wanted > 0; if (!bTheirs) for (auto& K : Ents) if (K.Value.Owner != Me) { ADHPerson* P = Cast<ADHPerson>(K.Value.Actor.Get()); ADHCar* V = Cast<ADHCar>(K.Value.Actor.Get()); if ((P && P->bCop && P->Mood != ADHPerson::Down && P->Mood != ADHPerson::Ride) || (V && V->bPolice && V->Sitter)) if (FVector::Dist(K.Value.At, N->Where()) < 6000.) { Claim(K.Value.Actor.Get()); break; } } } } // an officer belongs to the PC of the one he is after
}

// ------------------------------------------------------------------ words that must arrive
void UDHNet::Tell(int32 To, const FString& Op, const FDHJson& J) { if (!bOn) return; FString T; FJsonSerializer::Serialize(J ? J.ToSharedRef() : MakeShared<FJsonObject>(), TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&T)); if (bHost) { for (FPeer& P : Peers) if (To < 0 || To == P.Id) P.Out.Add({ P.Next++, Me, To, Op, T }); } else Mail.Add({ MailNext++, Me, To, Op, T }); }
void UDHNet::Post(TArray<FLetter>& L, const FInternetAddr& To) { for (int32 I = 0; I < FMath::Min(6, L.Num()); I++) { TArray<uint8> B; FMemoryWriter W(B); uint32 M = Magic; uint8 K = 6; int32 Id = Me; FLetter& X = L[I]; W << M << K << Id << X.Number << X.From << X.To << X.Op << X.Text; Send(B, To); } }
/** A letter came in: the next one in order is opened, and either way the sender hears how far we are. */
void UDHNet::Letter(FMemoryReader& R, FPeer* P, const FInternetAddr& From)
{
	R.ArMaxSerializeSize = 1500; FLetter L; R << L.Number << L.From << L.To << L.Op << L.Text; if (R.IsError() || L.Op.Len() > 20) return; int32& Got = P ? P->Got : HostGot; if (L.Number == Got) { Got++; if (P) L.From = P->Id; if (P && L.To != Me) for (FPeer& X : Peers) if (X.Id != P->Id && (L.To < 0 || L.To == X.Id)) X.Out.Add({ X.Next++, L.From, L.To, L.Op, L.Text }); if (L.To < 0 || L.To == Me) Open(L.From, L.Op, ADHStory::Js(L.Text)); } TArray<uint8> B; FMemoryWriter W(B); uint32 M = Magic; uint8 K = 7; int32 Id = Me; W << M << K << Id << Got; Send(B, From);
}
void UDHNet::Open(int32 From, const FString& Op, const FDHJson& J)
{
	ADHCity* C = ADHCity::Get(this); ADHStory* Y = ADHStory::Get(this); if (!J || !C || !Y) return; const FString Nm = Others.Contains(From) ? Others[From].Name : FString(TEXT("Somebody")); UE_LOG(LogTemp, Display, TEXT("SHARE %s from %d"), *Op, From);
	if (Op == TEXT("give")) { if (FEnt* E = Ents.Find(uint32(ADHStory::Num(J, TEXT("g"))))) if (E->Actor.IsValid()) Claim(E->Actor.Get()); }
	else if (Op == TEXT("ouch")) { C->Nick()->Hurt(ADHStory::Num(J, TEXT("much")), FVector(ADHStory::Num(J, TEXT("x")), ADHStory::Num(J, TEXT("y")), 0.)); }
	else if (Op == TEXT("scare")) { const FVector P(ADHStory::Num(J, TEXT("x")), ADHStory::Num(J, TEXT("y")), ADHStory::Num(J, TEXT("z"))); for (ADHPerson* O : C->People) if (IsValid(O) && !O->bPuppet && FVector::Dist(O->GetActorLocation(), P) < 1600.) O->Scare(P, 6.f); }
	else if (Op == TEXT("in")) { if (Y->Busy() && !Crew.Contains(From)) { Crew.Add(From); Y->Tell(Nm + TEXT(" is in on it")); } } else if (Op == TEXT("out")) Crew.Remove(From);
	else if (Op == TEXT("hand")) { if (Crew.Contains(From) && Y->Busy() && Y->Index == int32(ADHStory::Num(J, TEXT("i")))) { UE_LOG(LogTemp, Display, TEXT("SHARE %s did step %d, %s"), *Nm, Y->Index, *Y->Doing()); Helped.Add(From); if (ADHCar* V = Y->CarOf(ADHStory::Str(Y->S, TEXT("car")))) V->bStolen = true; Y->Next(); } }
	else if (Op == TEXT("cut")) { if (From == With) { UE_LOG(LogTemp, Display, TEXT("SHARE my cut $%d"), int32(ADHStory::Num(J, TEXT("m")))); Y->Paid(int32(ADHStory::Num(J, TEXT("m"))), ADHStory::Str(J, TEXT("for"))); } }
	else if (Op == TEXT("over")) { Jobs.Remove(From); if (From == With) { With = -1; Y->Objective.Reset(); Y->Tip.Reset(); Y->bMarker = false; Y->Bar = Y->Clock = -1.f; if (!ADHStory::Str(J, TEXT("why")).IsEmpty()) Y->Tell(ADHStory::Str(J, TEXT("why"))); } }
}
void UDHNet::Cut(int32 M, const FString& For) { if (!bOn || M <= 0) return; const FDHJson J = MakeShared<FJsonObject>(); J->SetNumberField(TEXT("m"), M); J->SetStringField(TEXT("for"), For); for (int32 W : Crew) Tell(W, TEXT("cut"), J); }
void UDHNet::Over(const FString& Why) { if (!bOn || !bSaid) return; bSaid = false; const FDHJson J = MakeShared<FJsonObject>(); J->SetStringField(TEXT("why"), Why); Tell(-1, TEXT("over"), J); Crew.Reset(); Helped.Reset(); }
void UDHNet::Ouch(ADHPerson* B, float Much, const FVector& Way) { for (const auto& O : Others) if (O.Value.Body == B) { const FDHJson J = MakeShared<FJsonObject>(); J->SetNumberField(TEXT("much"), FMath::Min(40.f, Much)); J->SetNumberField(TEXT("x"), Way.X); J->SetNumberField(TEXT("y"), Way.Y); Tell(O.Key, TEXT("ouch"), J); } }
void UDHNet::Frighten(const FVector& P) { if (!bOn || Far(P, 250.)) return; const FDHJson J = MakeShared<FJsonObject>(); J->SetNumberField(TEXT("x"), P.X); J->SetNumberField(TEXT("y"), P.Y); J->SetNumberField(TEXT("z"), P.Z); Tell(-1, TEXT("scare"), J); }

// ------------------------------------------------------------------ crimes done together
/** What my crime wants done just now, for the others. */
void UDHNet::SayJob()
{
	ADHStory* Y = ADHStory::Get(this); if (!Y || Y->Night > 0 || !Y->Busy() || !Y->S) { if (bSaid) Over(TEXT("")); return; } bSaid = true; const FDHJson J = MakeShared<FJsonObject>(); ADHCar* V = Y->CarOf(ADHStory::Str(Y->S, TEXT("car"))); J->SetStringField(TEXT("name"), Y->JobName); J->SetNumberField(TEXT("i"), Y->Index); J->SetStringField(TEXT("k"), Y->Doing()); J->SetStringField(TEXT("text"), Y->Objective); J->SetBoolField(TEXT("m"), Y->bMarker); J->SetNumberField(TEXT("x"), FMath::RoundToInt(Y->Marker.X)); J->SetNumberField(TEXT("y"), FMath::RoundToInt(Y->Marker.Y)); J->SetNumberField(TEXT("z"), FMath::RoundToInt(Y->Marker.Z)); J->SetNumberField(TEXT("bar"), Y->Bar); J->SetNumberField(TEXT("clock"), Y->Clock); J->SetNumberField(TEXT("in"), Y->In);
	if (V && V != ADHCity::Get(this)->Truck) J->SetNumberField(TEXT("car"), Number(V)); for (const TCHAR* K : { TEXT("verb"), TEXT("r"), TEXT("hold"), TEXT("at"), TEXT("leave"), TEXT("hot"), TEXT("foot"), TEXT("drive"), TEXT("wanted") }) if (const TSharedPtr<FJsonValue> X = Y->S->TryGetField(K)) J->SetField(K, X); const FVector At = Y->Spot(Y->S); J->SetNumberField(TEXT("ax"), At.X); J->SetNumberField(TEXT("ay"), At.Y); J->SetNumberField(TEXT("az"), At.Z);
	FString T; FJsonSerializer::Serialize(J.ToSharedRef(), TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&T)); TArray<uint8> B; FMemoryWriter W(B); uint32 M = Magic; uint8 K = 8; int32 I = Me; W << M << K << I << T; if (B.Num() > 1900) return; if (bHost) for (const FPeer& P : Peers) Send(B, *P.Address); else if (Host) Send(B, *Host);
}
void UDHNet::HearJob(FMemoryReader& R, int32 From) { R.ArMaxSerializeSize = 1900; FString T; R << T; if (R.IsError()) return; const FDHJson J = ADHStory::Js(T); if (!J) return; const bool bNew = !Jobs.Contains(From); Jobs.Add(From, J); JobSeen.Add(From, FPlatformTime::Seconds()); if (bNew) if (ADHStory* Y = ADHStory::Get(this)) if (!Y->Busy()) Y->Tell((Others.Contains(From) ? Others[From].Name : FString(TEXT("Somebody"))) + TEXT(" has started something. It's on the map")); }
/** Somebody else's crime, seen from here: shows what there is to do, and says so when it has been done here. */
void UDHNet::Help(float Dt)
{
	ADHStory* Y = ADHStory::Get(this); ADHCity* C = ADHCity::Get(this); ADHNick* N = C->Nick(); const double T = FPlatformTime::Seconds(); if (!Y || Y->Night > 0 || Y->Phase != ADHStory::Play) return; for (auto It = Jobs.CreateIterator(); It; ++It) if (T - JobSeen.FindRef(It.Key()) > 6.) { if (It.Key() == With) { With = -1; Y->Objective.Reset(); Y->bMarker = false; Y->Bar = Y->Clock = -1.f; } It.RemoveCurrent(); }
	auto Where = [](const FDHJson& J) { return FVector(ADHStory::Num(J, TEXT("x")), ADHStory::Num(J, TEXT("y")), ADHStory::Num(J, TEXT("z"))); }; auto Out = [&] { Tell(With, TEXT("out"), nullptr); With = -1; if (!Y->Busy()) { Y->Objective.Reset(); Y->Tip.Reset(); Y->bMarker = false; Y->Bar = Y->Clock = -1.f; } };
	if (Y->Busy()) { if (With >= 0) Out(); return; } if (With < 0) for (const auto& J : Jobs) { const double A = Others.Contains(J.Key) ? FVector::Dist2D(Others[J.Key].At, N->Where()) : 1e9, B = ADHStory::Yes(J.Value, TEXT("m")) ? FVector::Dist2D(Where(J.Value), N->Where()) : 1e9; if (FMath::Min(A, B) < 7000.) { With = J.Key; Away = 0.f; HandAt = -1; Tell(With, TEXT("in"), nullptr); Y->Tell(TEXT("You're in on it")); break; } } if (With < 0 || !Jobs.Contains(With)) return;
	const FDHJson J = Jobs[With]; const FVector Mk = Where(J), At(ADHStory::Num(J, TEXT("ax")), ADHStory::Num(J, TEXT("ay")), ADHStory::Num(J, TEXT("az"))); const FOther* O = Others.Find(With); const double G = FMath::Min(O ? FVector::Dist2D(O->At, N->Where()) : 1e9, ADHStory::Yes(J, TEXT("m")) ? FVector::Dist2D(Mk, N->Where()) : 1e9); Away = G > 32000. ? Away + Dt : 0.f; if (Away > 25.f) { Out(); return; }
	Y->Objective = ADHStory::Str(J, TEXT("text")); Y->bMarker = ADHStory::Yes(J, TEXT("m")); Y->Marker = Mk; Y->Bar = ADHStory::Num(J, TEXT("bar"), -1.); Y->Clock = ADHStory::Num(J, TEXT("clock"), -1.); if (O && O->Wanted > C->Wanted && HandAt >= 0 && FVector::Dist2D(O->At, N->Where()) < 9000.) C->Heat = FMath::Max(C->Heat, O->Wanted > 2 ? 2.5f : O->Wanted > 1 ? 1.5f : .8f);
	const int32 I = ADHStory::Num(J, TEXT("i")); if (HandAt == I) return; const FString K = ADHStory::Str(J, TEXT("k")); FEnt* E = Ents.Find(uint32(ADHStory::Num(J, TEXT("car")))); ADHCar* V = E ? Cast<ADHCar>(E->Actor.Get()) : nullptr; UDHTow* Tow = C->Truck ? C->Truck->Gear.Get() : nullptr; const double Far1 = FVector::Dist2D(N->Where(), At) * .01; auto Done = [this, I] { HandAt = I; const FDHJson X = MakeShared<FJsonObject>(); X->SetNumberField(TEXT("i"), I); Tell(With, TEXT("hand"), X); };
	if (K == TEXT("work") && ADHStory::Yes(J, TEXT("m"))) { if (!N->Car && !N->Carrying() && FVector::Dist(N->Where(), Mk) < (ADHStory::Num(J, TEXT("r"), 2.2) + .9) * 100.) Y->Lend(ADHStory::Str(J, TEXT("verb")), Mk, ADHStory::Num(J, TEXT("r"), 2.2), ADHStory::Num(J, TEXT("hold")), Done); } if (!V) return;
	if ((K == TEXT("steal") || K == TEXT("enter")) && N->Car == V) { V->bStolen = true; if (J->HasField(TEXT("wanted"))) C->Heat = FMath::Max(C->Heat, .8f); Done(); } else if ((K == TEXT("hook") || K == TEXT("snatch")) && Tow && Tow->Load == V && !Tow->Busy()) Done(); else if (K == TEXT("lose") && N->Car == V && C->Wanted == 0 && C->Heat < .45f && ADHStory::Num(J, TEXT("in")) > 1.5) Done();
	else if (K == TEXT("deliver") && N->Car == V && Y->Arrived(V, At, 9.f) && FMath::Abs(V->Speed) < 2.5f) { if (C->Wanted > 0) Y->Tip = TEXT("Not with the police behind you"); else { if (ADHStory::Yes(J, TEXT("leave"))) N->GetOut(true); Done(); } } else if (K == TEXT("drop") && Tow && Tow->Load == V && N->Car == C->Truck && Far1 < ADHStory::Num(J, TEXT("r"), 9.) + 2. && FMath::Abs(N->Car->Speed) < 2.f && (C->Wanted == 0 || ADHStory::Yes(J, TEXT("hot")))) { Tow->Release(); Done(); }
}
void UDHNet::Share(float Dt)
{
	const double T = FPlatformTime::Seconds(); if (T - Reported > .1) { Reported = T; if (Others.Num() && Me >= 0) Report(); } if (T - JobSaid > .3) { JobSaid = T; if (Others.Num() && Me >= 0) SayJob(); } if (T - Posted > .15) { Posted = T; if (bHost) for (FPeer& P : Peers) Post(P.Out, *P.Address); else if (Host && Me >= 0) Post(Mail, *Host); } Puppets(Dt); Help(Dt);
	Riding.Reset(); for (const auto& O : Others) if (O.Value.Car.IsValid()) Riding.Add(O.Value.Car.Get());
}
