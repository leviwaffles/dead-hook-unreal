#include "DHNet.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHTown.h"
#include "Common/UdpSocketBuilder.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "IPAddress.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

static constexpr int32 Port = 27416; static constexpr uint32 Magic = 0x44484b35;
UDHNet* UDHNet::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHNet>() : nullptr; }
FSocket* UDHNet::Make(int32 P, bool bCast) { FUdpSocketBuilder B(TEXT("DeadHook")); B.AsNonBlocking().AsReusable().BoundToAddress(FIPv4Address::Any).BoundToPort(P).WithReceiveBufferSize(1 << 18); if (bCast) B.WithBroadcast(); return B.Build(); }
static void Shut(FSocket*& S) { if (S) { S->Close(); ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(S); S = nullptr; } }
void UDHNet::Leave() { if (Sock && bOn) { TArray<uint8> B; FMemoryWriter W(B); uint32 M = Magic; uint8 K = 9; int32 I = Me; W << M << K << I; if (Host) Send(B, *Host); for (const FPeer& P : Peers) Send(B, *P.Address); } Shut(Sock); Shut(Ear); bOn = false; Peers.Reset(); TArray<int32> K; Others.GetKeys(K); for (int32 I : K) Drop(I); if (UDHState* Q = UDHState::Get(this)) { Q->bHost = false; Q->JoinTo.Reset(); } }
void UDHNet::Deinitialize() { Shut(Sock); Shut(Ear); Super::Deinitialize(); }
void UDHNet::Send(const TArray<uint8>& B, const FInternetAddr& To) { int32 N; if (Sock) Sock->SendTo(B.GetData(), B.Num(), N, To); }
/** Shouts into the network and lists who answers. */
void UDHNet::Look()
{
	if (bOn) return; const double T = FPlatformTime::Seconds(); if (!Sock) Sock = Make(0, true); if (!Sock) { Status = TEXT("The network can't be used"); return; } if (T - Shouted > 1.) { Shouted = T; TArray<uint8> B; FMemoryWriter W(B); uint32 M = Magic; uint8 K = 1; W << M << K; const TSharedRef<FInternetAddr> A = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr(); A->SetBroadcastAddress(); A->SetPort(Port); Send(B, *A); bool b; A->SetIp(TEXT("127.0.0.1"), b); Send(B, *A); } Found.RemoveAll([T](const FFound& F) { return T - F.Seen > 4.; });
}
void UDHNet::Begin()
{
	bBegan = true; UDHState* Q = UDHState::Get(this); if (!Q || Q->Start < 0) return; if (Q->bHost) { Shut(Sock); Sock = Make(Port, true); bOn = bHost = Sock != nullptr; Me = 0; Status = bOn ? TEXT("Your city is open") : TEXT("Another game already has the network"); } else if (!Q->JoinTo.IsEmpty()) { Shut(Sock); Sock = Make(0, true); Host = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr(); bool b = false; Host->SetIp(*Q->JoinTo, b); Host->SetPort(Port); bOn = Sock && b; bHost = false; Me = -1; Joined = FPlatformTime::Seconds(); Status = TEXT("Calling ") + Q->JoinTo; ADHCity::Get(this)->Nick()->Put(FVector(560. + FMath::RandRange(1, 4) * 110., -2700., 100.), 90.f); Q->LastHost = Q->JoinTo; } if (bOn) UE_LOG(LogTemp, Display, TEXT("NET %s"), *Status);
}
void UDHNet::Pack(TArray<uint8>& B)
{
	ADHCity* C = ADHCity::Get(this); ADHNick* N = C->Nick(); UDHState* Q = UDHState::Get(this); FMemoryWriter W(B); uint32 M = Magic; uint8 K = 3; int32 I = Me; W << M << K << I; FString Nm = Q->Name, Kind = N->Car ? N->Car->Kind : FString(); FVector3f P(N->Where()), V(N->Car ? N->Car->GetVelocity() : N->GetVelocity()); FQuat4f T(N->Car ? N->Car->GetActorQuat() : N->GetActorQuat()); float Sp = N->Car ? N->Car->Speed : 0.f, St = N->Car ? N->Car->Steer : 0.f; uint8 F = (N->Car && N->Car->bLightsOn ? 1 : 0) | (N->Hp <= 0.f ? 2 : 0) | (N->Carrying() ? 4 : 0) | (N->Moving().Blow ? 8 : 0) | (N->Car && N->Car->bPolice ? 16 : 0); FLinearColor Co = N->Car ? N->Car->Paint : FLinearColor::Black; uint8 Wd = C->Wanted; uint32 Cn = N->Car ? Number(N->Car) : 0u; uint8 Ep = Cn ? Ents[Cn].Epoch : 0; float Ck = C->Clock; W << Nm << Kind << P << V << T << Sp << St << F << Co << Wd << Cn << Ep << Ck;
}
void UDHNet::Read(const uint8* D, int32 Num, const FInternetAddr& From)
{
	TArray<uint8> B(D, Num); FMemoryReader R(B); R.ArMaxSerializeSize = 256; uint32 M = 0; uint8 K = 0; if (Num < 5) return; R << M << K; if (M != Magic) return; const double T = FPlatformTime::Seconds(); UDHState* Q = UDHState::Get(this); Heard++;
	if (K == 1 && bHost) { TArray<uint8> O; FMemoryWriter W(O); uint32 Mg = Magic; uint8 Two = 2; FString Nm = Q->Name; int32 Ps = Others.Num() + 1; W << Mg << Two << Nm << Ps; Send(O, From); return; }
	if (K == 2 && !bOn) { FString Nm; int32 Ps = 0; R << Nm << Ps; if (R.IsError() || Nm.Len() > 24) return; const FString A = From.ToString(false); for (FFound& F : Found) if (F.Address == A || F.Name == Nm) { F.Seen = T; F.Players = Ps; return; } FFound F; F.Name = Nm; F.Address = A; F.Players = Ps; F.Seen = T; Found.Add(F); return; } if (!bOn) return;
	int32 I = 0; R << I; if (R.IsError()) return; if (K == 4 && !bHost) { Me = I; return; } if (bHost) { FPeer* P = Peers.FindByPredicate([&](const FPeer& X) { return *X.Address == From; }); if (!P) { if (K != 3 || Peers.Num() >= 3) return; P = &Peers.AddDefaulted_GetRef(); P->Address = From.Clone(); P->Id = NextId++; if (ADHStory* Y = ADHStory::Get(this)) Y->Tell(TEXT("Somebody came to town")); } P->Seen = T; I = P->Id; TArray<uint8> O; FMemoryWriter W(O); uint32 Mg = Magic; uint8 Four = 4; int32 Id = I; W << Mg << Four << Id; Send(O, From); }
	if (K == 6) { FPeer* P = bHost ? Peers.FindByPredicate([&](const FPeer& X) { return X.Id == I; }) : nullptr; if (!bHost || P) Letter(R, P, From); return; } if (K == 7) { int32 Up = 0; R << Up; TArray<FLetter>* L = &Mail; if (bHost) { FPeer* P = Peers.FindByPredicate([&](const FPeer& X) { return X.Id == I; }); L = P ? &P->Out : nullptr; } if (L && !R.IsError()) while (L->Num() && (*L)[0].Number < Up) L->RemoveAt(0); return; }
	if (I == Me) return; if (K == 5) { Hear(R, I); } else if (K == 8) HearJob(R, I); if ((K == 5 || K == 8) && bHost) { TArray<uint8> X(D, Num); FMemory::Memcpy(X.GetData() + 5, &I, 4); for (const FPeer& W : Peers) if (W.Id != I) Send(X, *W.Address); } if (K == 9) { if (!bHost && I == 0) { Status = TEXT("The city closed"); TArray<int32> Ks; Others.GetKeys(Ks); for (int32 X : Ks) Drop(X); } else { Drop(I); Peers.RemoveAll([&](const FPeer& X) { return X.Id == I; }); } return; } if (K != 3) return;
	FString Nm, Kind; FVector3f P, V; FQuat4f Tn; float Sp = 0, St = 0; uint8 F = 0, Wd = 0, Ep = 0; uint32 Cn = 0; float Ck = 0; FLinearColor Co; R << Nm << Kind << P << V << Tn << Sp << St << F << Co << Wd << Cn << Ep << Ck; if (R.IsError() || Nm.Len() > 24 || Kind.Len() > 24 || P.ContainsNaN() || V.ContainsNaN() || Tn.ContainsNaN()) return; FOther& O = Others.FindOrAdd(I); O.Name = Nm; O.Kind = Kind; O.At = FVector(P); O.V = FVector(V); O.Turn = FQuat(Tn).GetNormalized(); O.Speed = Sp; O.Steer = St; O.Flags = F; O.Colour = Co; O.Seen = T; O.Wanted = Wd; O.CarNet = Cn; if (I == 0 && !bHost) if (ADHCity* C = ADHCity::Get(this)) if (FMath::Abs(C->Clock - Ck) > .3) C->Clock = FMath::Max(.1, double(Ck));
	if (Cn) { FEnt* E = Ents.Find(Cn); const bool bNew = !E; if (bNew) { E = &Ents.Add(Cn); E->Type = 0; E->At = O.At; } if (bNew || int8(Ep - E->Epoch) > 0 || (Ep == E->Epoch && I <= E->Owner)) { const bool bWas = E->Owner == Me && E->Actor.IsValid(); ADHNick* Nk = ADHCity::Get(this)->Nick(); if (bWas && Nk->Car == E->Actor) Nk->GetOut(true); E->Owner = I; E->Epoch = Ep; E->Seen = T; if (bWas) Lose(*E); } }
	if (bHost) { TArray<uint8> X(D, Num); FMemory::Memcpy(X.GetData() + 5, &I, 4); for (const FPeer& W : Peers) if (W.Id != I) Send(X, *W.Address); }
}
void UDHNet::Drop(int32 I) { FOther* O = Others.Find(I); if (!O) return; if (O->Body.IsValid()) O->Body->Destroy(); if (O->Car.IsValid() && !O->Car->Net) O->Car->Destroy(); Crew.Remove(I); Jobs.Remove(I); if (With == I) With = -1; if (ADHStory* Y = ADHStory::Get(this)) Y->Tell(O->Name + TEXT(" left")); Others.Remove(I); }
void UDHNet::Show(float Dt)
{
	ADHCity* C = ADHCity::Get(this); ADHTown* Tw = ADHTown::Get(this); const double T = FPlatformTime::Seconds(); TArray<int32> Old; for (auto& K : Others)
	{
		FOther& O = K.Value; if (T - O.Seen > 6.) { Old.Add(K.Key); continue; } const bool bNear = Tw->Loaded(O.At); const FVector At = O.At + O.V * FMath::Min(.25, T - O.Seen); if (!O.Body.IsValid()) { ADHPerson* P = ADHPerson::Make(this, O.At, 0.f, 4 + K.Key); P->Hp = 1e6f; P->bPlayerBody = true; P->Who = O.Name; P->GetCharacterMovement()->DisableMovement(); O.Body = P; } ADHPerson* P = O.Body.Get(); P->Remote = O.Kind.IsEmpty() ? FMath::Max(.01f, float(O.V.Size2D()) * .01f) : 0.f;
		const bool bRides = P->Mood == ADHPerson::Ride; if (O.Car.IsValid() && (!O.Kind.IsEmpty() ? O.Car->Kind != O.Kind : FVector::Dist(O.Car->GetActorLocation(), At) > 12000.)) { if (bRides) P->StepOut(-1.); if (!O.Car->Net) O.Car->Destroy(); O.Car = nullptr; } else if (O.Car.IsValid() && !bRides && !O.Kind.IsEmpty()) P->Sit(O.Car.Get());
		if (!O.Kind.IsEmpty()) { if (FEnt* E = O.CarNet ? Ents.Find(O.CarNet) : nullptr) { if (!O.Car.IsValid() || O.Car != E->Actor) { if (!E->Actor.IsValid() && (O.CarNet & 0x40000000u) && bNear) if (ADHCar* St = C->Stood(O.CarNet & 0x3FFFFFFFu)) { St->Net = O.CarNet; E->Actor = St; Lose(*E); } if (ADHCar* V = Cast<ADHCar>(E->Actor.Get())) { if (V->Sitter && V->Sitter != P) { V->Sitter->Destroy(); V->SetSitter(nullptr); } O.Car = V; V->bPuppet = true; if (!V->bHitched) V->SetHitched(true); P->Sit(V); } } } if (!O.Car.IsValid()) { ADHCar* V = C->Spawn(O.Kind, FVector2D(O.At) * .01, FVector2D(1, 0), O.Flags & 16, O.Colour); V->bKeep = true; V->bStolen = true; V->SetHitched(true); V->bPuppet = true; if (O.CarNet) if (FEnt* E = Ents.Find(O.CarNet)) { E->Actor = V; V->Net = O.CarNet; } O.Car = V; P->Sit(V); } ADHCar* V = O.Car.Get(); V->bLightsOn = O.Flags & 1; V->Speed = O.Speed; V->Steer = O.Steer; const FVector Q = FVector::Dist(V->GetActorLocation(), At) > 1500. ? At : FMath::VInterpTo(V->GetActorLocation(), At, Dt, 12.f); V->SetActorLocationAndRotation(Q, FQuat::Slerp(V->GetActorQuat(), O.Turn, FMath::Min(1.f, Dt * 12.f)), false, nullptr, ETeleportType::TeleportPhysics); V->Roll(O.Speed * Dt / FMath::Max(.1f, V->WheelRadius), true, true); }
		else { if (P->Mood == ADHPerson::Ride) { P->StepOut(-1.); O.Car = nullptr; } /* the car stays where it was left */ P->GetCharacterMovement()->DisableMovement(); const FVector Q = FVector::Dist(P->GetActorLocation(), At) > 800. ? At : FMath::VInterpTo(P->GetActorLocation(), At, Dt, 12.f); P->SetActorLocationAndRotation(Q, FQuat::Slerp(P->GetActorQuat(), O.Turn, FMath::Min(1.f, Dt * 12.f))); if (O.Flags & 8) P->Body().Hit(1, 3.f); P->Body().bCarry = O.Flags & 4; } P->SetActorHiddenInGame(!bNear); if (O.Car.IsValid()) O.Car->SetActorHiddenInGame(!bNear);
	}
	for (int32 I : Old) Drop(I); if (bHost) Peers.RemoveAll([T](const FPeer& P) { return T - P.Seen > 6.; });
}
void UDHNet::Tick(float Dt)
{
	ADHTown* Tw = ADHTown::Get(this); ADHCity* C = ADHCity::Get(this); if (!Tw || !C || !C->Nick()) return; if (!bBegan && Tw->Ready()) Begin(); if (!Sock) return; const TSharedRef<FInternetAddr> From = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr(); uint8 B[2048]; int32 N = 0; for (int32 I = 0; I < 200 && Sock && Sock->RecvFrom(B, sizeof(B), N, *From); I++) Read(B, N, *From); if (!bOn || !Tw->Ready()) return;
	const double T = FPlatformTime::Seconds(); if (T - Sent > .05) { Sent = T; TArray<uint8> O; Pack(O); if (bHost) for (const FPeer& P : Peers) Send(O, *P.Address); else if (Host) Send(O, *Host); } Show(Dt); Share(Dt); if (!bHost && Me < 0 && T - Joined > 8.) Status = TEXT("No answer. Is their city open?"); else Status = bHost ? FString::Printf(TEXT("Your city: %d in it"), Others.Num() + 1) : Me >= 0 ? FString::Printf(TEXT("%d in the city"), Others.Num() + 1) : Status;
}
