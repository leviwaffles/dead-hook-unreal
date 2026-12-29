#include "DHArms.h"
#include "DHCity.h"
#include "DHGarage.h"
#include "DHNick.h"
#include "DHState.h"
#include "DHStory.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	struct FBook { TMap<FString, FDHArm> List; TMap<FString, TArray<FDHKey>> Moves; TMap<FString, TArray<FVector>> Hold, Seen; TMap<FString, FVector4f> Takes; TMap<FString, FVector> Falls; };
	FVector Vec(const TArray<TSharedPtr<FJsonValue>>& L) { return L.Num() > 2 ? FVector(L[0]->AsNumber(), L[1]->AsNumber(), L[2]->AsNumber()) : FVector(0); }
	const FBook& Book()
	{
		static FBook B; static bool bRead = false; if (bRead) return B; bRead = true; FString T; TSharedPtr<FJsonObject> J; if (!FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Data/arms.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J) || !J) { UE_LOG(LogTemp, Error, TEXT("No arms.json")); return B; }
		for (const auto& K : J->GetObjectField(TEXT("list"))->Values)
		{
			const auto Q = K.Value->AsObject(); FDHArm A; A.Id = FString(K.Key); A.Form = A.Id; Q->TryGetStringField(TEXT("like"), A.Form); Q->TryGetStringField(TEXT("name"), A.Name); if (!Q->TryGetStringField(TEXT("about"), A.About)) A.About = TEXT("Always with you. Opens cars and doors"); FString Z; Q->TryGetStringField(TEXT("size"), Z); A.bBig = Z == TEXT("big"); Q->TryGetBoolField(TEXT("gun"), A.bGun); Q->TryGetBoolField(TEXT("each"), A.bEach);
			auto N = [&](const TCHAR* W, auto& V) { double D; if (Q->TryGetNumberField(W, D)) V = std::remove_reference_t<decltype(V)>(D); }; N(TEXT("hit"), A.Hit); N(TEXT("time"), A.Time); N(TEXT("hurt"), A.Hurt); N(TEXT("far"), A.Far); N(TEXT("tire"), A.Tire); N(TEXT("open"), A.Open); N(TEXT("gap"), A.Gap); N(TEXT("load"), A.Load); N(TEXT("kick"), A.Kick); N(TEXT("wide"), A.Wide); N(TEXT("gone"), A.Gone); N(TEXT("price"), A.Price); N(TEXT("life"), A.Life); N(TEXT("holds"), A.Holds); N(TEXT("shot"), A.Shot);
			const TArray<TSharedPtr<FJsonValue>>* L; if (Q->TryGetArrayField(TEXT("two"), L)) { A.bTwo = true; A.Two = Vec(*L); } B.List.Add(A.Id, A);
		}
		static const TCHAR* Nm[] = { TEXT("L"), TEXT("R"), TEXT("S"), TEXT("hip"), TEXT("chest"), TEXT("drop"), TEXT("fwd"), TEXT("side"), TEXT("lean"), TEXT("tilt") };
		for (const TCHAR* Set : { TEXT("blows"), TEXT("moves") }) for (const auto& K : J->GetObjectField(Set)->Values) { TArray<FDHKey>& Rows = B.Moves.Add(FString(K.Key)); for (const auto& V : K.Value->AsArray()) { const auto& P = V->AsArray(); FDHKey& Y = Rows.AddDefaulted_GetRef(); Y.At = P[0]->AsNumber(); const auto Q = P[1]->AsObject(); for (int32 I = 0; I < 10; I++) { if (I < 3) { const TArray<TSharedPtr<FJsonValue>>* L; if (Q->TryGetArrayField(Nm[I], L)) for (int32 C = 0; C < 3; C++) { Y.S.V[I * 3 + C] = (*L)[C]->AsNumber(); Y.Has |= 1u << (I * 3 + C); } } else { double D; if (Q->TryGetNumberField(Nm[I], D)) { Y.S.V[I + 6] = D; Y.Has |= 1u << (I + 6); } } } { const TArray<TSharedPtr<FJsonValue>>* L; if (Q->TryGetArrayField(TEXT("kick"), L)) for (int32 C = 0; C < 3; C++) { Y.S.V[16 + C] = (*L)[C]->AsNumber(); Y.Has |= 1u << (16 + C); } int32 At1 = 19; for (const TCHAR* W : { TEXT("kw"), TEXT("fl"), TEXT("fr") }) { double D; if (Q->TryGetNumberField(W, D)) { Y.S.V[At1] = D; Y.Has |= 1u << At1; } At1++; } } } }
		for (const auto& K : J->GetObjectField(TEXT("hold"))->Values) for (const auto& V : K.Value->AsArray()) for (const auto& W : V->AsArray()) B.Hold.FindOrAdd(FString(K.Key)).Add(Vec(W->AsArray()));
		for (const auto& K : J->GetObjectField(TEXT("seen"))->Values) for (const auto& W : K.Value->AsArray()) B.Seen.FindOrAdd(FString(K.Key)).Add(Vec(W->AsArray()));
		for (const auto& K : J->GetObjectField(TEXT("takes"))->Values) { const auto& L = K.Value->AsArray(); B.Takes.Add(FString(K.Key), FVector4f(L[0]->AsNumber(), L[1]->AsNumber(), L[2]->AsNumber(), L[3]->AsNumber())); } for (const auto& K : J->GetObjectField(TEXT("falls"))->Values) B.Falls.Add(FString(K.Key), Vec(K.Value->AsArray())); return B;
	}
}
const TArray<FString>& FDHArms::All() { static const TArray<FString> L = { TEXT("crowbar"), TEXT("knuckles"), TEXT("iron"), TEXT("bat"), TEXT("chain"), TEXT("sledge"), TEXT("pan"), TEXT("stick"), TEXT("wrench"), TEXT("club"), TEXT("hockey"), TEXT("shovel"), TEXT("metal"), TEXT("revolver"), TEXT("pump"), TEXT("beanbag") }; return L; }
const FDHArm* FDHArms::Get(const FString& Id) { return Id.IsEmpty() ? nullptr : Book().List.Find(Id); }
const TArray<FDHKey>* FDHArms::Moves(const FString& A) { return Book().Moves.Find(A); }
bool FDHArms::Hold(const FString& F, int32 I, FVector& R, FVector& S) { const TArray<FVector>* L = Book().Hold.Find(F); if (!L || L->Num() < 6) return false; R = (*L)[I * 2]; S = (*L)[I * 2 + 1]; return true; }
bool FDHArms::Seen(const FString& F, FVector& R, FVector& S) { const TArray<FVector>* L = Book().Seen.Find(F); if (!L) return false; R = (*L)[0]; S = (*L)[1]; return true; }
const FVector4f* FDHArms::Takes(const FString& A) { return Book().Takes.Find(A); }
const FVector* FDHArms::Falls(const FString& A) { return Book().Falls.Find(A); }

static void Show(const UObject* On, FDHSheet& Q) { Q.Cancel = [] {}; if (ADHStory* Y = ADHStory::Get(On)) Y->Ask(Q); }
static void Click(const UObject* On, const TCHAR* W, float P) { if (ADHCity* C = ADHCity::Get(On)) if (C->Nick()) C->Sound(W, C->Nick()->Where(), .5f, P); }
void FDHArms::Sell(const UObject* On, const FString& Title, const TArray<FString>& Ids)
{
	UDHState* S = UDHState::Get(On); ADHCity* C = ADHCity::Get(On); if (!S || !C) return; FDHSheet Q; Q.Title = Title; TWeakObjectPtr<const UObject> W = On;
	for (const FString& Id : Ids) if (const FDHArm* A = Get(Id)) { const int32 P = A->Price; Q.Rows.Add({ A->Name, S->HasArm(Id) ? FString(TEXT("you have one")) : TEXT("$") + UDHState::Money(P), A->About, !S->HasArm(Id) && S->Cash >= P, [W, S, C, A, Id, P, Title, Ids] { if (!W.IsValid() || !S->Pay(P)) return; S->GiveArm(Id); if (A->bGun) { S->Stock.FindOrAdd(Id) += 10; S->TakeShots(Id, A->Holds); } const bool bOn = S->Carry.Contains(Id); if (bOn && C->Nick()) S->Hand = Id; C->Tell(FString::Printf(TEXT("%s. %s"), *A->Name, bOn ? TEXT("On your belt") : TEXT("Your hands are full. It goes to the weapons room"))); Click(W.Get(), TEXT("under_chime"), 1.f); S->Keep(); Sell(W.Get(), Title, Ids); } }); }
	for (const FString& Id : Ids) if (const FDHArm* A = Get(Id); A && A->bGun && S->HasArm(Id)) for (int32 N : { 10, 50 }) { const int32 P = A->Shot * N; Q.Rows.Add({ FString::Printf(TEXT("%s for the %s"), N == 10 ? TEXT("Ten") : TEXT("Fifty"), *A->Name.ToLower()), TEXT("$") + UDHState::Money(P), FString::Printf(TEXT("%d on you, %d at home"), S->Shots.FindRef(Id), S->Stock.FindRef(Id)), S->Cash >= P, [W, S, Id, P, N, Title, Ids] { if (!W.IsValid() || !S->Pay(P)) return; S->AddShots(Id, N); Click(W.Get(), TEXT("clank"), 1.8f); S->Keep(); Sell(W.Get(), Title, Ids); } }); }
	Q.Foot = FString::Printf(TEXT("$%s. You carry three, and the rest waits in the weapons room"), *UDHState::Money(S->Cash)); Show(On, Q);
}
void FDHArms::Rack(const UObject* On)
{
	UDHState* S = UDHState::Get(On); if (!S) return; FDHSheet Q; Q.Title = TEXT("The rack"); TWeakObjectPtr<const UObject> W = On; auto Again = [W, S] { S->Keep(); Click(W.Get(), TEXT("clank"), 1.6f); if (UDHGarage* G = UDHGarage::Get(W.Get())) G->Hang(); Rack(W.Get()); };
	for (const FString& Id : All()) if (Id != TEXT("crowbar") && S->HasArm(Id)) if (const FDHArm* A = Get(Id)) { if (S->Carry.Contains(Id)) Q.Rows.Add({ TEXT("Hang up the ") + A->Name.ToLower(), TEXT("on you"), TEXT(""), true, [S, Id, Again] { if (S->Hand == Id) S->Hand.Reset(); S->Carry.Remove(Id); Again(); } }); else { const bool bFit = S->Fits(Id); Q.Rows.Add({ TEXT("Take the ") + A->Name.ToLower(), bFit ? TEXT("") : TEXT("no room for it"), A->About, bFit, [S, Id, Again] { S->Carry.AddUnique(Id); Again(); } }); } }
	for (const FString& Id : All()) if (const FDHArm* A = Get(Id); A && A->bGun && S->HasArm(Id))
	{
		const int32 Left = S->Stock.FindRef(Id), Me = S->Shots.FindRef(Id); Q.Rows.Add({ FString::Printf(TEXT("%s: take %d"), *A->Name, FMath::Clamp(FMath::Min(20, S->MostShots() - S->AllShots()), 0, Left)), FString::Printf(TEXT("%d on you, %d here"), Me, Left), TEXT(""), Left > 0 && S->AllShots() < S->MostShots(), [S, Id, Again] { S->TakeShots(Id, 20); Again(); } });
		if (Me > 0) Q.Rows.Add({ Id == TEXT("revolver") ? FString(TEXT("Put the bullets back")) : FString::Printf(TEXT("Put the %s shells back"), *A->Name.ToLower()), TEXT(""), TEXT(""), true, [S, Id, Again] { S->Stock.FindOrAdd(Id) += S->Shots.FindRef(Id); S->Shots.Add(Id, 0); S->In.Add(Id, 0); Again(); } });
	}
	Q.Foot = Q.Rows.Num() ? FString::Printf(TEXT("One big, one small, and one more. %d of %d shots on you"), S->AllShots(), S->MostShots()) : FString(TEXT("Empty hooks. The pawnshop has things to hang on them")); if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("Nothing here yet"), TEXT(""), TEXT(""), false, nullptr }); Show(On, Q);
}
void FDHArms::Bench(const UObject* On)
{
	UDHState* S = UDHState::Get(On); if (!S) return; FDHSheet Q; Q.Title = TEXT("The workbench"); TWeakObjectPtr<const UObject> W = On;
	static const TMap<FString, FString> Better = { { TEXT("revolver"), TEXT("kicks less, and quicker to load") }, { TEXT("pump"), TEXT("kicks less, and one more shell") }, { TEXT("beanbag"), TEXT("kicks less, and one more shell") }, { TEXT("bat"), TEXT("a harder one that lasts twice as long") }, { TEXT("knuckles"), TEXT("heavier") }, { TEXT("iron"), TEXT("a better edge") }, { TEXT("chain"), TEXT("bigger links") }, { TEXT("sledge"), TEXT("a longer handle") } };
	for (const FString& Id : All()) if (Id != TEXT("crowbar") && S->HasArm(Id)) if (const FDHArm* A = Get(Id))
	{
		if (S->Worn.FindRef(Id) > 0) Q.Rows.Add({ TEXT("Tape up the ") + A->Name.ToLower(), TEXT("$20"), TEXT(""), S->Cash >= 20, [W, S, Id] { if (S->Pay(20)) { S->Worn.Add(Id, 0); Click(W.Get(), TEXT("lock"), .8f); S->Keep(); } Bench(W.Get()); } });
		const int32 L = S->Grade.FindRef(Id), P = FMath::RoundToInt(A->Price * .8f * FMath::Pow(1.6f, L) / 10.f) * 10; const FString* B = Better.Find(Id); if (L >= 2) Q.Rows.Add({ A->Name, TEXT("as good as it gets"), TEXT(""), false, nullptr }); else Q.Rows.Add({ A->Name, TEXT("$") + UDHState::Money(P), B ? *B : A->Life ? FString(TEXT("a harder one that lasts twice as long")) : FString(TEXT("heavier")), S->Cash >= P, [W, S, Id, P, L] { if (S->Pay(P)) { S->Grade.Add(Id, L + 1); Click(W.Get(), TEXT("winch"), 1.6f); S->Keep(); } Bench(W.Get()); } });
	}
	Q.Foot = Q.Rows.Num() ? FString::Printf(TEXT("$%s in your pocket"), *UDHState::Money(S->Cash)) : FString(TEXT("Nothing to work on yet")); if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("An empty bench"), TEXT(""), TEXT(""), false, nullptr }); Show(On, Q);
}
