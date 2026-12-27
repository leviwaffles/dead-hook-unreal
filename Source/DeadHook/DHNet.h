#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHStory.h"
#include "DHNet.generated.h"
class ADHCar; class ADHPerson; class FSocket; class FMemoryReader;

/** Playing together over the local network: small packets, twenty times a second. One city: each PC works out the streets round its own player and shows what the others work out. */
UCLASS()
class UDHNet : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHNet* Get(const UObject* On); virtual void Tick(float Dt) override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHNet, STATGROUP_Tickables); } virtual bool IsTickableWhenPaused() const override { return true; } virtual void Deinitialize() override; virtual bool ShouldCreateSubsystem(UObject* O) const override { return Super::ShouldCreateSubsystem(O); }
	struct FFound { FString Name, Address; int32 Players = 0; double Seen = 0.; }; TArray<FFound> Found; void Look(); void Leave(); FString Status; bool bOn = false, bHost = false;
	struct FOther { FString Name, Kind; FVector At = FVector(0), V = FVector(0); FQuat Turn = FQuat::Identity; float Speed = 0.f, Steer = 0.f; int32 Flags = 0, Wanted = 0; uint32 CarNet = 0; double Seen = 0.; TWeakObjectPtr<ADHPerson> Body; TWeakObjectPtr<ADHCar> Car; FLinearColor Colour; }; TMap<int32, FOther> Others; int32 Heard = 0, Told = 0;
	// the shared streets
	struct FEnt { TWeakObjectPtr<AActor> Actor; int32 Owner = -1; uint8 Type = 0, Epoch = 0, Flags = 0, Look = 0, Hp = 100, Kind = 0, R = 0, G = 0, B = 0, Mood = 0; int8 Steer = 0; bool bKeep = false; FVector At = FVector(0); FRotator Turn = FRotator::ZeroRotator; float Speed = 0.f; uint32 In = 0; FString Id, Title, Goods; double Seen = 0., Fixed = 0.; }; TMap<uint32, FEnt> Ents;
	void Claim(AActor* A); bool Give(AActor* A); bool Mine(const FVector& At) const; bool Far(const FVector& At, double Metres) const; int32 Id() const { return Me; } int32 HandAtNow() const { return HandAt; } void Ouch(ADHPerson* Body, float Much, const FVector& Way); void Frighten(const FVector& At); uint32 Number(AActor* A);
	/** Crimes done together: who is in on mine, whose I am in on. */
	TSet<int32> Crew, Helped; int32 With = -1; TMap<int32, FDHJson> Jobs; void Cut(int32 Money, const FString& For); void Over(const FString& Why);
private:
	struct FLetter { int32 Number = 0, From = 0, To = -1; FString Op, Text; }; void Own(FEnt& E); void Lose(FEnt& E); void Word(FArchive& Ar, uint32& G, FEnt& E); void Fill(FEnt& E); void Report(); void Hear(FMemoryReader& R, int32 From); void Puppets(float Dt); void Tell(int32 To, const FString& Op, const FDHJson& J); void Post(TArray<FLetter>& L, const FInternetAddr& To); void Open(int32 From, const FString& Op, const FDHJson& J); void SayJob(); void HearJob(FMemoryReader& R, int32 From); void Help(float Dt); void Share(float Dt);
	uint32 Counter = 1; double Reported = 0., JobSaid = 0., Posted = 0.; float LawIn = 0.f, Away = 0.f; int32 HandAt = -1, MailNext = 0, HostGot = 0; bool bSaid = false; TArray<FLetter> Mail; TSet<ADHCar*> Riding; TMap<int32, double> JobSeen;
	struct FPeer { TSharedPtr<class FInternetAddr> Address; int32 Id = 0; double Seen = 0.; TArray<FLetter> Out; int32 Next = 0, Got = 0; }; TArray<FPeer> Peers; void Letter(FMemoryReader& R, FPeer* P, const FInternetAddr& From); FSocket* Sock = nullptr; FSocket* Ear = nullptr; TSharedPtr<class FInternetAddr> Host; int32 Me = 0, NextId = 1; double Sent = 0., Asked = -10., Shouted = 0., Joined = 0.; bool bBegan = false; void Begin(); void Pack(TArray<uint8>& B); void Read(const uint8* B, int32 N, const FInternetAddr& From); void Send(const TArray<uint8>& B, const FInternetAddr& To); void Show(float Dt); void Drop(int32 Id); FSocket* Make(int32 Port, bool bCast);
};
