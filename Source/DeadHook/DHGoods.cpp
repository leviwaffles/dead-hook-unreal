#include "DHGoods.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHState.h"
#include "DHStory.h"

struct FFare { const TCHAR* Id; const TCHAR* Name; int32 Cost, Hp, Breath, Numb; };
/** Eaten on the spot. Hp: how much better he feels; Breath: seconds in which running tires him less; Numb: seconds in which blows hurt less. */
static const FFare Now[] = {
	{ TEXT("coffee"), TEXT("Coffee"), 3, 10, 60, 0 }, { TEXT("cola"), TEXT("Cola, mostly ice"), 2, 5, 40, 0 }, { TEXT("shake"), TEXT("Chocolate milkshake"), 5, 20, 40, 0 }, { TEXT("soup"), TEXT("Soup of the day. Same as yesterday's"), 5, 30, 40, 0 }, { TEXT("pie"), TEXT("Pie, today's"), 6, 30, 0, 0 },
	{ TEXT("cheese"), TEXT("Grilled cheese"), 7, 40, 0, 0 }, { TEXT("pancakes"), TEXT("Pancakes, a stack"), 9, 55, 90, 0 }, { TEXT("burger"), TEXT("Burger and fries"), 11, 70, 60, 0 }, { TEXT("loaf"), TEXT("Meatloaf. Nobody asks"), 12, 80, 60, 0 }, { TEXT("eggs"), TEXT("Eggs and hash"), 12, 100, 0, 0 }, { TEXT("blue"), TEXT("The Blue Plate: all of it, and coffee"), 18, 100, 180, 0 },
	{ TEXT("ginger"), TEXT("Ginger ale"), 3, 5, 60, 0 }, { TEXT("beer"), TEXT("Beer"), 4, 8, 0, 25 }, { TEXT("whiskey"), TEXT("Whiskey"), 7, 15, 0, 40 }, { TEXT("boiler"), TEXT("Beer and a whiskey in it"), 10, 15, 0, 75 }, { TEXT("nuts"), TEXT("Peanuts. Other hands were in there"), 2, 8, 0, 0 }, { TEXT("egg"), TEXT("Pickled egg, vintage"), 2, 12, 0, 0 }, { TEXT("chili"), TEXT("Chili from the back"), 8, 60, 0, 0 } };
/** Kept in the pocket until it is wanted. */
static const FFare Kept[] = {
	{ TEXT("bandage"), TEXT("Bandages"), 15, 25, 0, 0 }, { TEXT("aid"), TEXT("First aid kit"), 45, 70, 0, 0 }, { TEXT("aspirin"), TEXT("Aspirin"), 8, 5, 0, 60 }, { TEXT("thermos"), TEXT("Thermos of coffee"), 9, 15, 180, 0 }, { TEXT("sub"), TEXT("Sandwich in foil"), 10, 45, 0, 0 }, { TEXT("slice"), TEXT("Pie in a box"), 8, 30, 0, 0 }, { TEXT("donuts"), TEXT("Doughnuts, a bag"), 6, 25, 40, 0 },
	{ TEXT("flask"), TEXT("Hip flask, filled"), 20, 15, 0, 90 }, { TEXT("chips"), TEXT("Potato chips"), 2, 8, 0, 0 }, { TEXT("candy"), TEXT("Candy bar"), 2, 5, 60, 0 }, { TEXT("soda"), TEXT("Can of soda"), 2, 5, 45, 0 }, { TEXT("jerky"), TEXT("Beef jerky"), 4, 15, 30, 0 }, { TEXT("gum"), TEXT("Chewing gum"), 1, 0, 30, 0 } };
struct FWear { const TCHAR* Id; const TCHAR* Name; int32 Cost; const TCHAR* What; };
/** Bought once, works from then on. */
static const FWear Wear[] = { { TEXT("shoes"), TEXT("Running shoes"), 90, TEXT("Sprinting tires you a fifth less") }, { TEXT("belt"), TEXT("Back belt"), 70, TEXT("Run faster with somebody on your shoulder") }, { TEXT("padding"), TEXT("Padded lining"), 120, TEXT("Everything hurts a tenth less") }, { TEXT("pouch"), TEXT("Belt pouch"), 55, TEXT("Ten things in your pockets, not six") }, { TEXT("vest"), TEXT("Ballistic vest"), 650, TEXT("Everything hurts a fifth less") } };

static UDHState* St(const UObject* On) { return UDHState::Get(On); }
static ADHNick* Nk(const UObject* On) { const ADHCity* C = ADHCity::Get(On); return C ? C->Nick() : nullptr; }
static FString Key(const FString& Id) { return TEXT("p_") + Id; }
static FString Does(const FFare& E)
{
	TArray<FString> L; if (E.Hp >= 100) L.Add(TEXT("back to full health")); else if (E.Hp > 0) L.Add(FString::Printf(TEXT("+%d health"), E.Hp)); if (E.Breath > 0) L.Add(FString::Printf(TEXT("run longer for %d s"), E.Breath)); if (E.Numb > 0) L.Add(FString::Printf(TEXT("feel less for %d s"), E.Numb)); return FString::Join(L, TEXT(", "));
}
static void Feel(const UObject* On, const FFare& E)
{
	if (ADHNick* N = Nk(On)) { N->Hp = FMath::Max(N->Hp, FMath::Min(100.f, N->Hp + E.Hp)); N->Stamina = 1.f; N->Breath = FMath::Max(N->Breath, float(E.Breath)); N->Numb = FMath::Max(N->Numb, float(E.Numb)); if (ADHCity* C = ADHCity::Get(On)) C->Sound(TEXT("under_click"), N->Where(), .4f); }
}
int32 FDHGoods::Count(const UObject* On) { int32 N = 0; if (const UDHState* S = St(On)) for (const FFare& E : Kept) N += S->Goods.FindRef(Key(E.Id)); return N; }
int32 FDHGoods::Room(const UObject* On) { const UDHState* S = St(On); return S && S->Goods.Contains(TEXT("pouch")) ? 10 : 6; }
float FDHGoods::Soft(const UObject* On) { const UDHState* S = St(On); return !S ? 1.f : (S->Goods.Contains(TEXT("vest")) ? .8f : 1.f) * (S->Goods.Contains(TEXT("padding")) ? .9f : 1.f); }
void FDHGoods::Give(const UObject* On, const FString& Id, int32 N) { if (UDHState* S = St(On)) { S->Goods.FindOrAdd(Key(Id)) += N; S->Keep(); } }
bool FDHGoods::Use(const UObject* On, const FString& Id)
{
	UDHState* S = St(On); if (!S || S->Goods.FindRef(Key(Id)) <= 0) return false; for (const FFare& E : Kept) if (Id == E.Id) { if (--S->Goods[Key(Id)] <= 0) S->Goods.Remove(Key(Id)); Feel(On, E); S->Keep(); return true; } return false;
}
void FDHGoods::Pockets(const UObject* On)
{
	UDHState* S = St(On); ADHStory* Y = ADHStory::Get(On); ADHNick* N = Nk(On); if (!S || !Y || !N) return; FDHSheet Q; Q.Title = TEXT("Pockets"); const TWeakObjectPtr<const UObject> W(On);
	for (const FFare& E : Kept) if (const int32 M = S->Goods.FindRef(Key(E.Id)); M > 0) { const FString Id = E.Id; Q.Rows.Add({ E.Name, FString::FromInt(M), Does(E), true, [W, Id] { if (W.IsValid()) { Use(W.Get(), Id); Pockets(W.Get()); } } }); }
	if (!Q.Rows.Num()) Q.Rows.Add({ TEXT("Nothing"), TEXT(""), TEXT("The diner, the bar, the pawnshop and the machine by the dryers sell things to carry"), true, [] {} });
	FString Worn; for (const FWear& E : Wear) if (S->Goods.Contains(E.Id)) Worn += (Worn.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(E.Name).ToLower(); Q.Foot = FString::Printf(TEXT("%d of %d. %d%% health. $%s"), Count(On), Room(On), FMath::RoundToInt(N->Hp), *UDHState::Money(S->Cash)); if (!Worn.IsEmpty()) Q.Foot += TEXT(". Always on you: ") + Worn; Q.Cancel = [] {}; Y->Ask(Q);
}
void FDHGoods::Counter(const UObject* On, const FString& Shop)
{
	UDHState* S = St(On); ADHStory* Y = ADHStory::Get(On); ADHNick* N = Nk(On); if (!S || !Y || !N) return; FDHSheet Q; const TWeakObjectPtr<const UObject> W(On); auto Again = [W, Shop] { if (W.IsValid()) Counter(W.Get(), Shop); };
	auto Eat = [&](std::initializer_list<const TCHAR*> L) { for (const TCHAR* X : L) for (const FFare& E : Now) if (!FCString::Strcmp(X, E.Id)) { const FFare* P = &E; Q.Rows.Add({ E.Name, FString::Printf(TEXT("$%d"), E.Cost), Does(E), S->Cash >= E.Cost, [W, P, Again] { if (W.IsValid() && St(W.Get())->Pay(P->Cost)) Feel(W.Get(), *P); Again(); } }); } };
	auto Take = [&](std::initializer_list<const TCHAR*> L) { const bool bRoom = Count(On) < Room(On); for (const TCHAR* X : L) for (const FFare& E : Kept) if (!FCString::Strcmp(X, E.Id)) { const FFare* P = &E; const int32 M = S->Goods.FindRef(Key(E.Id)); Q.Rows.Add({ FString(E.Name) + TEXT(", to take along"), FString::Printf(TEXT("$%d"), E.Cost), Does(E) + (M ? FString::Printf(TEXT(". You have %d"), M) : FString()), bRoom && S->Cash >= E.Cost, [W, P, Again] { if (W.IsValid() && St(W.Get())->Pay(P->Cost)) Give(W.Get(), P->Id); Again(); } }); } };
	auto Once = [&](std::initializer_list<const TCHAR*> L) { for (const TCHAR* X : L) for (const FWear& E : Wear) if (!FCString::Strcmp(X, E.Id)) { const FWear* P = &E; const bool bHas = S->Goods.Contains(E.Id); Q.Rows.Add({ E.Name, bHas ? FString(TEXT("Yours")) : FString::Printf(TEXT("$%d"), E.Cost), E.What, !bHas && S->Cash >= E.Cost, [W, P, Again] { if (W.IsValid()) if (UDHState* Z = St(W.Get()); !Z->Goods.Contains(P->Id) && Z->Pay(P->Cost)) { Z->Goods.Add(P->Id, 1); Z->Keep(); } Again(); } }); } };
	if (Shop == TEXT("diner")) { Q.Title = TEXT("Blue Comet Diner"); Eat({ TEXT("coffee"), TEXT("cola"), TEXT("shake"), TEXT("soup"), TEXT("pie"), TEXT("cheese"), TEXT("pancakes"), TEXT("burger"), TEXT("loaf"), TEXT("eggs"), TEXT("blue") }); }
	else if (Shop == TEXT("road")) { Q.Title = TEXT("To go"); Take({ TEXT("thermos"), TEXT("sub"), TEXT("slice"), TEXT("donuts"), TEXT("candy"), TEXT("gum") }); if (S->bOwn) Q.Rows.Add({ TEXT("Six plates to go, for upstairs"), TEXT("$30"), FString::Printf(TEXT("There are %d"), S->Food), S->Cash >= 30 && S->Food < 60, [W, Again] { if (W.IsValid()) if (UDHState* Z = St(W.Get()); Z->Pay(30)) { Z->Food = FMath::Min(60, Z->Food + 6); Z->Keep(); } Again(); } }); }
	else if (Shop == TEXT("bar")) { Q.Title = TEXT("The Rookery"); Eat({ TEXT("ginger"), TEXT("beer"), TEXT("whiskey"), TEXT("boiler"), TEXT("nuts"), TEXT("egg"), TEXT("chili") }); Take({ TEXT("flask"), TEXT("jerky") }); }
	else if (Shop == TEXT("trader")) { Q.Title = TEXT("A door on two crates"); Take({ TEXT("bandage"), TEXT("thermos"), TEXT("flask"), TEXT("jerky"), TEXT("candy") }); }
	else if (Shop == TEXT("pawn")) { Q.Title = TEXT("Under the counter"); Take({ TEXT("aid") }); }
	else if (Shop == TEXT("clothes")) { Q.Title = TEXT("Shoes and the rest"); Once({ TEXT("shoes"), TEXT("belt"), TEXT("padding"), TEXT("pouch") }); }
	else { Q.Title = TEXT("The machine"); Take({ TEXT("bandage"), TEXT("aspirin"), TEXT("chips"), TEXT("candy"), TEXT("soda"), TEXT("gum") }); Once({ TEXT("vest") }); }
	Q.Foot = FString::Printf(TEXT("$%s in your pocket. %d%% health. You carry %d of %d things. Press G anywhere to use them"), *UDHState::Money(S->Cash), FMath::RoundToInt(N->Hp), Count(On), Room(On)); Q.Cancel = [] {}; Y->Ask(Q);
}
