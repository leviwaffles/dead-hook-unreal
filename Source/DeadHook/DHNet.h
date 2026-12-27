#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHNet.generated.h"
class ADHCar; class ADHPerson; class FSocket;

/** Playing together over the local network: small packets, twenty times a second. Everybody has a city of their own and sees the others, their cars, and the crimes they are wanted for. */
UCLASS()
class UDHNet : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHNet* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHNet, STATGROUP_Tickables); } virtual bool IsTickableWhenPaused() const override { return true; } virtual void Deinitialize() override; virtual bool ShouldCreateSubsystem(UObject* O) const override { return Super::ShouldCreateSubsystem(O); }
	struct FFound { FString Name, Address; int32 Players = 0; double Seen = 0.; }; TArray<FFound> Found; void Look(); void Leave(); FString Status; bool bOn = false, bHost = false;
	struct FOther { FString Name, Kind; FVector At = FVector(0), V = FVector(0); FQuat Turn = FQuat::Identity; float Speed = 0.f, Steer = 0.f; int32 Flags = 0; double Seen = 0.; TWeakObjectPtr<ADHPerson> Body; TWeakObjectPtr<ADHCar> Car; FLinearColor Colour; }; TMap<int32, FOther> Others; int32 Heard = 0;
private:
	struct FPeer { TSharedPtr<class FInternetAddr> Address; int32 Id = 0; double Seen = 0.; }; TArray<FPeer> Peers; FSocket* Sock = nullptr; FSocket* Ear = nullptr; TSharedPtr<class FInternetAddr> Host; int32 Me = 0, NextId = 1; double Sent = 0., Asked = -10., Shouted = 0., Joined = 0.; bool bBegan = false; void Begin(); void Pack(TArray<uint8>& B); void Read(const uint8* B, int32 N, const FInternetAddr& From); void Send(const TArray<uint8>& B, const FInternetAddr& To); void Show(float Dt); void Drop(int32 Id); FSocket* Make(int32 Port, bool bCast);
};
