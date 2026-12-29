#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "DHPaper.generated.h"

/** One issue. */
struct FDHPaper { int32 No = 0, Night = 0; FString Head, Text, More, Small, Photo; };
/** What the city makes of the night, the few words about a key when it is first of use, and the raid switch in the office. */
UCLASS()
class UDHPaper : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UDHPaper* Get(const UObject* On); virtual void Tick(float Dt) override; virtual void Deinitialize() override; virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UDHPaper, STATGROUP_Tickables); }
	void Note(const FString& Kind, int32 Sum = 0, const FString& Place = FString()); void Snap(const FString& Why); int32 Taken = 0, Freed = 0, Raids = 0, Shots = 0;
	void Roam(); void Story(int32 Night); void Archive(); /** The one that lies on the table; the picture in it, coarse and gray. */ bool bOpen = false; FDHPaper Now; UPROPERTY() TObjectPtr<class UTexture2D> Picture; int32 Told = 0;
	bool Hint(const FString& What, bool bNow = false); void Known(const FString& What); FString Tip; float TipFor = 0.f;
	bool Dark() const { return bDark && DarkT > 1.f; } bool IsDown() const { return bDark; } void Pull(bool bOn); float Cover = 0.f; int32 Out() const;
private:
	struct FShot { int32 Worth = 0; TArray<FColor> Px; }; TArray<FShot> Film; float Cool = 0.f; bool bSnapping = false; FDelegateHandle Taking; struct FNews { FString Kind, Place; int32 Sum = 0; }; TArray<FNews> News; TArray<FDHPaper> Old; TArray<int32> Heads; bool bRead = false; int32 Serial = 0, PeakWas = 0; float Alive = 0.f; bool bFirst = false;
	void Read(); void Write(); void Print(const FString& H, const FString& T, int32 Night); void Lay(const FDHPaper& P); TMap<FString, FString> Facts(TSet<FString>& Tags); FString Dir() const; void Fresh(); float Gap = 6.f, Beat = 0.f, Idle = 0.f; void Watch();
	struct FLamp { TWeakObjectPtr<class USceneComponent> C; int32 Slot = -1; TWeakObjectPtr<class UMaterialInterface> Was; float At = 0.f; bool bOff = false; }; TArray<FLamp> All; bool bDark = false, bSeen = false; float Arm = 0.f, Cage = 0.f; TWeakObjectPtr<class UStaticMeshComponent> ArmC, CageC; FQuat ArmQ = FQuat::Identity, CageQ = FQuat::Identity; float DarkT = 99.f, Again = 0.f, Shelf = 0.f; void Gather(); void Set(FLamp& L, bool bOff); void Night(float Dt); UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> Exits; TMap<TWeakObjectPtr<class ADHPerson>, TWeakObjectPtr<class USpotLightComponent>> Torches;
};
