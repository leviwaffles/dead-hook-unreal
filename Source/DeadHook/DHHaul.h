#pragma once
#include "CoreMinimal.h"
class ADHBin; class ADHCar; class ADHPerson; class ADHThing; class ADHNick; struct FDHOffer; struct FReferenceSkeleton;

/** Somebody out cold, as directions of the parts of the body, in the old space of a car: right, up, back. */
struct FDHLimp { enum { Up, Front, Spine, Head, Lu, Lf, Ru, Rf, Lt, Lc, Rt, Rc, Num }; FVector Hip = FVector(0), V[Num]; };
/** Lids and doors of cars, and where people go behind them: a truck bed, a trunk, the footwell and the back seat, the seat in front. How many depends on the measures of the car. */
struct FDHHaul
{
	enum EHow { Flat, Curl, Well, OnSeat, Slump }; struct FPlace { EHow How = Flat; FVector Hip = FVector(0); double Yaw = 0., Low = 0.; bool bFlip = false, bTight = false; };
	/** Part of a car within reach. */ struct FSpot { ADHCar* Car = nullptr; FString Where, Name; TArray<FString> Parts; };
	static TArray<FPlace> Places(const ADHCar* C, const FString& Where); static int32 Free(const ADHCar* C, const FString& Where); static int32 Many(const ADHCar* C, const FString& Where); static TArray<ADHPerson*> In(const ADHCar* C, const FString& Where);
	/** Places left in all of it. */ static int32 Room(const ADHCar* C); /** Lays somebody in: there, or where there is room. False when it is full. */ static bool Put(ADHPerson* P, ADHCar* C, const FString& Where = FString(), const TArray<FTransform>* Was = nullptr); /** Where the bones are now. */ static TArray<FTransform> Read(const ADHPerson* P); /** Somebody thrown: knocks people over, dents cars, and lands in whatever stands open. */ static bool Caught(ADHPerson* P); /** Opens what the next one goes in by; true when it was shut. */ static bool Ready(ADHCar* C);
	/** The same for a dumpster and the wagon: the next free place, or -1. */ static int32 Free(const ADHBin* B); static bool Put(ADHPerson* P, ADHBin* B, const TArray<FTransform>* Was); /** Somewhere for a thing among whatever lies there already; false when there is no room. */ static bool Set(ADHThing* T, ADHCar* C); static bool Set(ADHThing* T, ADHBin* B); /** The lid or the doors at the back, without those of the seats. */ static bool Back(ADHCar* C, bool bOpen);
	static void Glide(ADHPerson* P, const FVector& By, const TArray<FTransform>* Was, float High);
	static FSpot Near(const ADHNick* N, bool bCarrying); static void Offers(ADHNick* N, TArray<FDHOffer>& E, TArray<FDHOffer>& F); static bool IsOpen(const FSpot& S); static void Swing(const FSpot& S, bool bOpen); static bool Seen(const ADHCar* C); /** For tests: how far the last one sticks out, in metres. */ static double Juts;
	/** The bones for a pose, each in the frame of its parent. */ static TArray<FTransform> Bones(const FReferenceSkeleton& R, const FDHLimp& P, TArray<FTransform>* World = nullptr);
};
