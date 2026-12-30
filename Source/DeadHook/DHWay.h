#pragma once
#include "CoreMinimal.h"
class ADHPerson;

/** The way on foot round walls, fences and parked cars. Looks straight ahead first; only when something is in between does it search a grid, a little of it each frame. */
struct FDHWay
{
	enum EState { Idle, Search, Path, None }; EState State = Idle; TArray<FVector> Corners; int32 Found = 0, Lost = 0;
	void Reset() { State = Idle; Corners.Reset(); Goal = FVector(1e9); Wait = 0.f; }
	/** Where to walk now on the way there; both at the feet. */ FVector Next(ADHPerson* P, const FVector& To, float Dt);
	/** Nothing in between that has to be walked round. */ static bool Clear(const ADHPerson* P, const FVector& A, const FVector& B);
private:
	FVector Goal = FVector(1e9), Base = FVector(0); float Wait = 0.f; FIntPoint Target = FIntPoint(0, 0), Best = FIntPoint(0, 0); struct FNode { float G; FIntPoint C; }; TArray<FNode> Heap; TMap<FIntPoint, float> Cost; TMap<FIntPoint, FIntPoint> Back; TMap<FIntPoint, double> Floor; TSet<FIntPoint> Closed;
	double Guess(const FIntPoint& C) const; bool Stand(const ADHPerson* P, const FIntPoint& C, double Z); FVector Spot(const FIntPoint& C) const; void Begin(ADHPerson* P, const FVector& To); void Look(ADHPerson* P); void Trace(ADHPerson* P, FIntPoint C);
};
