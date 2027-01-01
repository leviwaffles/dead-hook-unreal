#include "DHCity.h"
#include "DHBike.h"
#include "DHCar.h"
#include "DHGarage.h"
#include "DHNick.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHTown.h"

// The computer in the office and the one in the bus: pick a type of car, and it knows where some stand parked in the city. Which car stands at which
// parking place is settled by its number, so the whole city can be asked without anybody having been there. Marks are kept with the save.
static constexpr int32 MostFound = 12; static constexpr double PX = 132., PZ = 80.;
static FString MarkKey(uint32 Id) { return FString::Printf(TEXT("cm_%u"), Id); }

/** Every place in one block where a car or a motorcycle stands tonight. */
void ADHCity::Places(FIntPoint K, TArray<TPair<FTransform, uint32>>& Out)
{
	const ADHTown* T = ADHTown::Get(this); if (!T) return; TArray<FTransform> A; T->Parks(K, A); for (int32 I = 0; I < A.Num(); I++) { const uint32 H = HashCombine(HashCombine(GetTypeHash(K.X * 131 + K.Y), GetTypeHash(I * 7919)), GetTypeHash(Night)); if (H % 100 < 90) Out.Add({ A[I], H }); }
	for (int32 I = 0; I < 3; I++) // motorcycles: on the sidewalk by the curb, nose to the road
	{
		FRandomStream R(HashCombine(GetTypeHash(K.X * 977 + K.Y * 31 + I), GetTypeHash(Night * 53 + 7))); if (R.FRand() < .42f) continue; const double Sd = R.FRand() < .5f ? 1. : -1., Al = R.FRandRange(-46.f, 46.f); const bool bLong = R.FRand() < .6f; const FVector2D Q(K.X * PX + (bLong ? Al : Sd * 59.), K.Y * PZ + (bLong ? Sd * 33. : FMath::Clamp(Al * .5, -24., 24.))); if (!Inside(Q)) continue;
		const FVector2D W = bLong ? FVector2D(0., Sd) : FVector2D(Sd, 0.); const uint32 H = HashCombine(HashCombine(GetTypeHash(K.X * 131 + K.Y), GetTypeHash(I * 7919 + 5)), GetTypeHash(Night)); const int32 Pk = R.RandRange(0, 22); BikeAt.Add(H, Pk < 9 ? TEXT("scooter") : Pk < 16 ? TEXT("courier") : Pk < 20 ? TEXT("cruiser") : TEXT("sport")); Out.Add({ FTransform(FRotator(0., FMath::RadiansToDegrees(FMath::Atan2(W.Y, W.X)) + 90. + R.FRandRange(-28.f, 28.f), 0.), FVector(Q.X, Q.Y, .16) * 100.), H });
	}
}
FString ADHCity::KindAt(const TPair<FTransform, uint32>& S) const { const FString* B = BikeAt.Find(S.Value); return B ? *B : Common(S.Value >> 8, S.Key.GetLocation().Z > 10. ? 5.6 : 99.); }

/** Where a kind stands parked, the nearest first. */
TArray<ADHCity::FFound> ADHCity::Find(const FString& Kind)
{
	if (AllAt != Night) { AllAt = Night; All.Reset(); for (int32 X = -ADHTown::Edge; X <= ADHTown::Edge; X++) for (int32 Y = -ADHTown::Edge; Y <= ADHTown::Edge; Y++) Places(FIntPoint(X, Y), All); }
	const FVector Me = Nick()->Where(); TArray<FFound> L; for (const auto& S : All)
	{
		if (Gone.Contains(S.Value) || KindAt(S) != Kind) continue; const FVector P = S.Key.GetLocation(); if (FVector::Dist2D(P, FVector(1800., -3700., 0.)) < 900.) continue; const TWeakObjectPtr<ADHCar>* V = Stand.Find(S.Value); if (V && (!V->IsValid() || V->Get()->bStolen || V->Get()->Kind != Kind)) continue;
		if (!V && FVector::Dist2D(P, Me) < 6500.) continue; /* it would be standing there by now */ L.Add({ S.Value, Kind, V ? V->Get()->GetActorLocation() : P });
	}
	L.Sort([&](const FFound& A, const FFound& B) { const bool Ma = Found.Contains(A.Id), Mb = Found.Contains(B.Id); return Ma != Mb ? Ma : FVector::DistSquared2D(A.At, Me) < FVector::DistSquared2D(B.At, Me); }); if (L.Num() > 9) L.SetNum(9); return L;
}
bool ADHCity::MarkCar(const FFound& F, bool bOn)
{
	UDHState* S = UDHState::Get(this); if (!bOn) { Found.Remove(F.Id); S->Prep.Remove(MarkKey(F.Id)); if (FVector::Dist2D(Picked, F.At) < 60.) Picked = FVector(0); S->Keep(); return true; }
	if (Found.Num() >= MostFound) { Tell(FString::Printf(TEXT("The map has room for %d marks"), MostFound)); return false; } Found.Add(F.Id, F); S->Prep.Add(MarkKey(F.Id), 1); S->Keep(); return true;
}
/** Marks from the last time come back; one goes when its car has been taken. */
void ADHCity::MindMarks()
{
	UDHState* S = UDHState::Get(this); if (!S || !Nick()) return; if (!bMarksBack)
	{
		bMarksBack = true; bool bAny = false; for (const auto& K : S->Prep) bAny |= K.Key.StartsWith(TEXT("cm_")); if (bAny) { Find(TEXT("")); for (const auto& P : All) if (S->Prep.Contains(MarkKey(P.Value))) Found.Add(P.Value, { P.Value, KindAt(P), P.Key.GetLocation() }); TArray<FString> Old; for (const auto& K : S->Prep) if (K.Key.StartsWith(TEXT("cm_"))) { bool b = false; for (const auto& F : Found) b |= MarkKey(F.Key) == K.Key; if (!b) Old.Add(K.Key); } for (const FString& K : Old) S->Prep.Remove(K); }
	}
	for (auto It = Found.CreateIterator(); It; ++It) { const TWeakObjectPtr<ADHCar>* V = Stand.Find(It.Key()); if (V && V->IsValid()) { if (!V->Get()->bStolen && !V->Get()->bPlayer && !V->Get()->bHitched) { It.Value().At = V->Get()->GetActorLocation(); continue; } } else if (!Gone.Contains(It.Key())) continue; if (FVector::Dist2D(Picked, It.Value().At) < 900.) Picked = FVector(0); S->Prep.Remove(MarkKey(It.Key())); It.RemoveCurrent(); S->Keep(); }
}

// ---- at the desk -----------------------------------------------------------------------------------------------------------------------
static FString Capital(FString S) { S.ToLowerInline(); bool bUp = true; for (TCHAR& C : S) { if (bUp) C = FChar::ToUpper(C); bUp = C == ' '; } return S; }
FString ADHCity::Street(const FVector& P) const
{
	if (P.Y > 53100.) return TEXT("South Pier"); const FIntPoint C = ADHTown::CellOf(P); const int32 Z = P.Y * .01 > C.Y * PZ ? C.Y : C.Y - 1; const FString St = Z == 0 ? FString(TEXT("Mercer St")) : FString::Printf(TEXT("W %d St"), 93 - Z); const TArray<TSharedPtr<FJsonValue>>* Av = nullptr; if (const ADHTown* T = ADHTown::Get(this)) if (T->Book) T->Book->TryGetArrayField(TEXT("avenues"), Av);
	return Av && Av->Num() ? St + TEXT(" near ") + Capital((*Av)[((C.X % Av->Num()) + Av->Num()) % Av->Num()]->AsString()) : St;
}
static bool Spec(const FString& K, FString& Type, int32& Pay) { const TSharedPtr<FJsonObject> D = ADHCar::Data(K); if (!D) return false; const auto S = D->GetObjectField(TEXT("spec")); double P = 0.; S->TryGetNumberField(TEXT("pay"), P); S->TryGetStringField(TEXT("type"), Type); Pay = FMath::RoundToInt32(P * .35 / 10.) * 10; return true; }
void ADHCity::Finder(TFunction<void()> Back)
{
	FDHSheet Q; Q.Title = TEXT("Which type of car?"); TArray<FString> Ks; Common(0, -1.).ParseIntoArray(Ks, TEXT(",")); for (const TCHAR* K : { TEXT("scooter"), TEXT("courier"), TEXT("cruiser"), TEXT("sport") }) Ks.Add(K); struct FT { FString K, Type; int32 Pay; }; TArray<FT> L; for (const FString& K : Ks) { FT X; X.K = K; if (Spec(K, X.Type, X.Pay)) L.Add(X); } L.Sort([](const FT& A, const FT& B) { return A.Type == B.Type ? A.K < B.K : A.Type < B.Type; });
	if (Found.Num()) Q.Rows.Add({ Found.Num() > 1 ? FString::Printf(TEXT("Take all %d marks off the map"), Found.Num()) : FString(TEXT("Take the mark off the map")), TEXT(""), TEXT(""), true, [this, Back] { TArray<FFound> A; Found.GenerateValueArray(A); for (const FFound& F : A) MarkCar(F, false); Finder(Back); } });
	for (const FT& X : L) { int32 M = 0; for (const auto& F : Found) M += F.Value.Kind == X.K; const FString K = X.K; Q.Rows.Add({ Capital(X.Type.Left(1)) + X.Type.Mid(1), ADHCar::NameOf(K), FString::Printf(TEXT("Kessler pays up to $%s"), *UDHState::Money(X.Pay)) + (M ? FString::Printf(TEXT(", %d marked"), M) : FString()), true, [this, K, Back] { FinderKind(K, Back); } }); }
	Q.Foot = FString::Printf(TEXT("It knows where they are parked tonight. Mark up to %d of them, of any type"), MostFound); Q.Cancel = [Back] { if (Back) Back(); }; ADHStory::Get(this)->Ask(Q);
}
void ADHCity::FinderKind(const FString& Kind, TFunction<void()> Back)
{
	FString Type; int32 Pay = 0; Spec(Kind, Type, Pay); FDHSheet Q; Q.Title = Type + TEXT(": ") + ADHCar::NameOf(Kind); const TArray<FFound> L = Find(Kind); const FVector Me = Nick()->Where(); bool bLeft = false;
	for (const FFound& F : L) { const bool bOn = Found.Contains(F.Id); bLeft |= !bOn; const double D = FVector::Dist2D(F.At, Me) * .01; Q.Rows.Add({ (bOn ? TEXT("[ X ]  ") : TEXT("[    ]  ")) + Street(F.At), D < 1000. ? FString::Printf(TEXT("%d m"), FMath::RoundToInt32(D / 10.) * 10) : FString::Printf(TEXT("%.1f km"), D * .001), TEXT(""), true, [this, F, bOn, Kind, Back] { MarkCar(F, !bOn); FinderKind(Kind, Back); } }); }
	if (!L.Num()) Q.Rows.Add({ TEXT("None parked anywhere right now"), TEXT(""), TEXT(""), false, [] {} }); else if (bLeft) Q.Rows.Add({ TEXT("Mark all of them"), TEXT(""), TEXT(""), true, [this, L, Kind, Back] { for (const FFound& F : L) if (!Found.Contains(F.Id) && !MarkCar(F, true)) break; FinderKind(Kind, Back); } });
	Q.Rows.Add({ TEXT("Another type"), TEXT(""), TEXT(""), true, [this, Back] { Finder(Back); } }); Q.Foot = FString::Printf(TEXT("%d of %d marks used. On the map, click one and arrows lead you there"), Found.Num(), MostFound); Q.Cancel = [this, Back] { Finder(Back); }; ADHStory::Get(this)->Ask(Q);
}
