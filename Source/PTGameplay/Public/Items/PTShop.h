// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTShop.generated.h"

struct FPTItemDefinition;

/** What one NPC shop sells (the prices are the items' own Value, items.csv). */
USTRUCT()
struct FPTShopStock
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Shop")
	FName ShopId;

	/** Item ids, in the order they are offered. */
	UPROPERTY(config, EditAnywhere, Category = "Shop")
	TArray<int32> Items;
};

/**
 * NPC shops (Vol. 3 ch. 8, docs/gdd/itens.md section "Shops"). Values live in DefaultGame.ini
 * [/Script/PTGameplay.PTShopSettings]; a price is never written here: buying costs the item's Value, selling pays
 * Value x SellFactor.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Shops"))
class PTGAMEPLAY_API UPTShopSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Shops")
	TArray<FPTShopStock> Shops;

	/** A shop pays this fraction of an item's Value. */
	UPROPERTY(config, EditAnywhere, Category = "Shops", meta = (ClampMin = "0", ClampMax = "1"))
	float SellFactor = 0.5f;

	UPROPERTY(config, EditAnywhere, Category = "Shops", meta = (ClampMin = "1"))
	int32 MaxUnitsPerOrder = 99;

	/** How far from the shopkeeper an order is still taken (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Shops", meta = (ClampMin = "100"))
	float AccessDistance = 500.f;

	const FPTShopStock* FindShop(FName ShopId) const;
};

/** How an order ended (server). Everything but Ok changes nothing. */
UENUM()
enum class EPTShopResult : uint8
{
	Ok,
	/** The shop does not sell that (an honest client never asks). */
	NotSold,
	/** A count outside 1..MaxUnitsPerOrder (an honest client never asks). */
	BadCount,
	/** The item can't be sold: bound, a key item, a backpack, or worth nothing (an honest client never asks). */
	NotSellable,
	NotEnoughMoney,
	/** Selling more units than the bag holds. */
	NotOwned,
	/** The player walked away from the counter. */
	TooFar,
	/** The wallet would pass its cap. */
	WalletFull,
};

namespace PTShop
{
	PTGAMEPLAY_API int64 BuyPrice(int64 Value, int32 Count);
	/** Rounded down, per order (not per unit): selling 3 of a 15-value item at half pays 22. */
	PTGAMEPLAY_API int64 SellPrice(int64 Value, int32 Count, float Factor);
	PTGAMEPLAY_API bool IsSellable(const FPTItemDefinition& Item);

	PTGAMEPLAY_API EPTShopResult CheckBuy(bool bAtShop, bool bStocked, int32 Count, int32 MaxCount, int64 Value, int64 Balance);
	PTGAMEPLAY_API EPTShopResult CheckSell(bool bAtShop, bool bSellable, int32 Count, int32 MaxCount, int32 Owned, int64 Value, float Factor, int64 Balance, int64 WalletMax);

	/** Does an honest player get told (true), or is the request simply Invalid (false)? */
	PTGAMEPLAY_API bool IsHonestRefusal(EPTShopResult Result);
	PTGAMEPLAY_API const TCHAR* LexToString(EPTShopResult Result);
}
