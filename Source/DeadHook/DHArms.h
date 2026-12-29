#pragma once
#include "CoreMinimal.h"

/** How somebody stands and holds a thing, as twenty-two numbers: left hand, right hand, the way the thing points (right, up, ahead), hip, chest, drop, fwd, side, lean, tilt, the kicking foot, how far it kicks, how far ahead the feet stand. */
struct FDHStance { float V[22] = {}; FVector At(int32 I) const { return FVector(V[I], V[I + 1], V[I + 2]); } };
struct FDHKey { float At = 0.f; uint32 Has = 0; FDHStance S; };
/** One of the sixteen things Nick fights with. */
struct FDHArm
{
	FString Id, Name, About, Form; bool bBig = false, bGun = false, bEach = false, bTwo = false; FVector Two = FVector(0);
	float Hit = .23f, Time = .62f, Hurt = 1.f, Far = 2.f, Tire = .09f, Gap = 1.f, Load = 1.f, Kick = 0.f, Wide = 0.f, Gone = 0.f, Open = 2.3f; int32 Price = 0, Life = 0, Holds = 0, Shot = 0;
};
/** The tables out of the original (Content/Data/arms.json). */
struct FDHArms
{
	static const TArray<FString>& All(); static const FDHArm* Get(const FString& Id); static bool Gun(const FString& Id) { const FDHArm* A = Get(Id); return A && A->bGun; }
	static const TArray<FDHKey>* Moves(const FString& Act); /** 0 ready, 1 guard, 2 carried. */ static bool Hold(const FString& Form, int32 I, FVector& R, FVector& S); static bool Seen(const FString& Form, FVector& R, FVector& S);
	/** Twist, pitch, how hard it throws, seconds until they are themselves again. */ static const FVector4f* Takes(const FString& Act); static const FVector* Falls(const FString& Act);
	/** Puts it into the right hand of somebody. */ static void Put(class USkeletalMeshComponent* M, class UStaticMeshComponent* Tool, const FString& Id); /** The counters and the wall they hang on. */ static void Sell(const UObject* On, const FString& Title, const TArray<FString>& Ids); static void Rack(const UObject* On); static void Bench(const UObject* On);
};
