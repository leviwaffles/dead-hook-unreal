#pragma once
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformProcess.h"
#include "DHNews.generated.h"

/** Looks on GitHub for a newer release, fetches it, checks it against the checksum GitHub gives for it, and puts it in place of this one.
    It only asks: nothing is downloaded or installed until the player says so. The question carries nothing about the player. */
UCLASS()
class UDHNews : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	enum EState { Idle, Asking, Newest, Found, Loading, Checking, Unpacking, Ready, Failed };
	EState State = Idle; FString Version, Why, Last; int64 Big = 0;
	virtual void Initialize(FSubsystemCollectionBase& C) override; virtual void Deinitialize() override; static UDHNews* Get(const UObject* O);
	void Ask(); void Fetch(); void Stop(); void Install(); double Got() const; bool Busy() const { return State == Asking || State == Loading || State == Checking || State == Unpacking; } bool Again() const { return !Link.IsEmpty(); }
	static FString Here(); static bool Newer(const FString& A, const FString& B);
private:
	bool Tick(float Dt); void Read(const FString& Json); void Go(EState S, const FString& W = FString()); bool Run(const TCHAR* Exe, const FString& Args, bool bHear = false); void Hush(); void Drop(const FString& W); FString Root() const; FString Stage() const; FString Local() const; void Tried();
	FString Sum, Link, Heard; FProcHandle Proc; void* Out = nullptr; void* In = nullptr; FTSTicker::FDelegateHandle Beat; float Wait = 1.5f, For = 0.f; bool bAsked = false; int32 Test = 0;
};
