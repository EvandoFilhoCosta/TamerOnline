// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTShop.h"
#include "Items/PTItemTypes.h"

const FPTShopStock* UPTShopSettings::FindShop(FName ShopId) const
{
	return ShopId.IsNone() ? nullptr : Shops.FindByPredicate([ShopId](const FPTShopStock& Shop) { return Shop.ShopId == ShopId; });
}

int64 PTShop::BuyPrice(int64 Value, int32 Count)
{
	return FMath::Max<int64>(Value, 0) * FMath::Max(Count, 0);
}

int64 PTShop::SellPrice(int64 Value, int32 Count, float Factor)
{
	return static_cast<int64>(FMath::FloorToDouble(static_cast<double>(BuyPrice(Value, Count)) * FMath::Clamp(Factor, 0.f, 1.f)));
}

bool PTShop::IsSellable(const FPTItemDefinition& Item)
{
	return Item.Value > 0 && Item.Binding == EPTBinding::Free && Item.Category != EPTItemCategory::KeyItem && Item.Category != EPTItemCategory::Backpack;
}

EPTShopResult PTShop::CheckBuy(bool bAtShop, bool bStocked, int32 Count, int32 MaxCount, int64 Value, int64 Balance)
{
	if (!bStocked || Value <= 0)
	{
		return EPTShopResult::NotSold;
	}
	if (Count < 1 || Count > MaxCount)
	{
		return EPTShopResult::BadCount;
	}
	if (!bAtShop)
	{
		return EPTShopResult::TooFar;
	}
	return BuyPrice(Value, Count) <= Balance ? EPTShopResult::Ok : EPTShopResult::NotEnoughMoney;
}

EPTShopResult PTShop::CheckSell(bool bAtShop, bool bSellable, int32 Count, int32 MaxCount, int32 Owned, int64 Value, float Factor, int64 Balance, int64 WalletMax)
{
	if (!bSellable)
	{
		return EPTShopResult::NotSellable;
	}
	if (Count < 1 || Count > MaxCount)
	{
		return EPTShopResult::BadCount;
	}
	if (!bAtShop)
	{
		return EPTShopResult::TooFar;
	}
	if (Count > Owned)
	{
		return EPTShopResult::NotOwned;
	}
	return Balance + SellPrice(Value, Count, Factor) <= WalletMax ? EPTShopResult::Ok : EPTShopResult::WalletFull;
}

bool PTShop::IsHonestRefusal(EPTShopResult Result)
{
	return Result == EPTShopResult::NotEnoughMoney || Result == EPTShopResult::NotOwned || Result == EPTShopResult::TooFar || Result == EPTShopResult::WalletFull;
}

const TCHAR* PTShop::LexToString(EPTShopResult Result)
{
	switch (Result)
	{
	case EPTShopResult::Ok: return TEXT("Ok");
	case EPTShopResult::NotSold: return TEXT("NotSold");
	case EPTShopResult::BadCount: return TEXT("BadCount");
	case EPTShopResult::NotSellable: return TEXT("NotSellable");
	case EPTShopResult::NotEnoughMoney: return TEXT("NotEnoughMoney");
	case EPTShopResult::NotOwned: return TEXT("NotOwned");
	case EPTShopResult::TooFar: return TEXT("TooFar");
	default: return TEXT("WalletFull");
	}
}
