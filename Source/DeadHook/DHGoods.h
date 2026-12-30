#pragma once
#include "CoreMinimal.h"

/** What small money buys: something to eat now, something for the pocket, things to wear that keep working. G opens the pockets. */
struct FDHGoods
{
	static int32 Count(const UObject* On); static int32 Room(const UObject* On); static bool Use(const UObject* On, const FString& Id); static void Give(const UObject* On, const FString& Id, int32 N = 1);
	/** The pockets; and what each counter sells. */ static void Pockets(const UObject* On); static void Counter(const UObject* On, const FString& Shop);
	/** How much of a blow gets through what he wears. */ static float Soft(const UObject* On);
};
