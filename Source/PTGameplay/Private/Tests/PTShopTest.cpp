// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTShop.h"
#include "Framework/PTPlayerController.h"
#include "Items/PTItemTypes.h"
#include "PTGameplay.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTShopTest, "PT.Gameplay.Item.Shop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTShopTest::RunTest(const FString& Parameters)
{
	using namespace PTShop;
	const int64 Cap = 1000000;

	// Prices: buying costs the value; selling pays the factor, rounded down for the whole order.
	TestTrue(TEXT("Five potions of 50 cost 250"), BuyPrice(50, 5) == 250);
	TestTrue(TEXT("Selling 3 of a 15-value item at half pays 22"), SellPrice(15, 3, 0.5f) == 22);
	TestTrue(TEXT("Selling never pays more than buying costs"), SellPrice(50, 5, 2.f) == BuyPrice(50, 5));
	TestTrue(TEXT("A negative count costs nothing"), BuyPrice(50, -3) == 0);

	// Buying.
	TestTrue(TEXT("Enough money, at the counter, in stock: bought"), CheckBuy(true, true, 5, 99, 50, 250) == EPTShopResult::Ok);
	TestTrue(TEXT("One coin short"), CheckBuy(true, true, 5, 99, 50, 249) == EPTShopResult::NotEnoughMoney);
	TestTrue(TEXT("Not in this shop"), CheckBuy(true, false, 1, 99, 50, 1000) == EPTShopResult::NotSold);
	TestTrue(TEXT("An item worth nothing is never sold"), CheckBuy(true, true, 1, 99, 0, 1000) == EPTShopResult::NotSold);
	TestTrue(TEXT("Zero units"), CheckBuy(true, true, 0, 99, 50, 1000) == EPTShopResult::BadCount);
	TestTrue(TEXT("More than an order holds"), CheckBuy(true, true, 100, 99, 50, 100000) == EPTShopResult::BadCount);
	TestTrue(TEXT("Away from the counter"), CheckBuy(false, true, 1, 99, 50, 1000) == EPTShopResult::TooFar);

	// Selling.
	TestTrue(TEXT("Selling what the bag holds"), CheckSell(true, true, 3, 99, 3, 15, 0.5f, 0, Cap) == EPTShopResult::Ok);
	TestTrue(TEXT("Selling more than the bag holds"), CheckSell(true, true, 4, 99, 3, 15, 0.5f, 0, Cap) == EPTShopResult::NotOwned);
	TestTrue(TEXT("A key item or a bound one"), CheckSell(true, false, 1, 99, 1, 15, 0.5f, 0, Cap) == EPTShopResult::NotSellable);
	TestTrue(TEXT("A full wallet takes no more"), CheckSell(true, true, 2, 99, 2, 100, 0.5f, Cap - 50, Cap) == EPTShopResult::WalletFull);
	TestTrue(TEXT("Away from the counter"), CheckSell(false, true, 1, 99, 1, 15, 0.5f, 0, Cap) == EPTShopResult::TooFar);

	FPTItemDefinition Potion;
	Potion.Value = 50;
	TestTrue(TEXT("A free item with a value can be sold"), IsSellable(Potion));
	FPTItemDefinition Relic = Potion;
	Relic.Binding = EPTBinding::Character;
	TestFalse(TEXT("A bound item can't"), IsSellable(Relic));
	FPTItemDefinition Key = Potion;
	Key.Category = EPTItemCategory::KeyItem;
	TestFalse(TEXT("A key item can't"), IsSellable(Key));
	FPTItemDefinition Pack = Potion;
	Pack.Category = EPTItemCategory::Backpack;
	TestFalse(TEXT("A backpack can't (it may hold things)"), IsSellable(Pack));
	FPTItemDefinition Worthless;
	TestFalse(TEXT("An item worth nothing can't"), IsSellable(Worthless));

	// What counts as carried: the bag and its backpacks, not the depot.
	TArray<FPTItemInstance> Items;
	const auto Add = [&Items](int32 ItemId, int32 Count, EPTContainerKind Kind)
	{
		FPTItemInstance& Item = Items.AddDefaulted_GetRef();
		Item.InstanceId = FGuid::NewGuid();
		Item.ItemId = ItemId;
		Item.Count = Count;
		Item.Location = FPTItemLocation(Kind, 0);
	};
	Add(1, 4, EPTContainerKind::Bag);
	Add(1, 3, EPTContainerKind::Backpack);
	Add(1, 20, EPTContainerKind::Depot);
	Add(2, 9, EPTContainerKind::Bag);
	TestEqual(TEXT("Carried potions: the bag and the backpack, not the depot"), APTPlayerController::CountCarried(Items, 1), 7);

	// Every answer an honest player may get has a text; the others are Invalid.
	for (const EPTShopResult Result : { EPTShopResult::NotEnoughMoney, EPTShopResult::NotOwned, EPTShopResult::TooFar, EPTShopResult::WalletFull })
	{
		const FString Key2 = FString::Printf(TEXT("Shop.Result.%s"), LexToString(Result));
		TestTrue(*FString::Printf(TEXT("%s is an honest refusal"), *Key2), IsHonestRefusal(Result));
		TestFalse(*FString::Printf(TEXT("%s has a text"), *Key2), FText::FromStringTable(PTGameplayStringTables::World, Key2).ToString().Contains(TEXT("MISSING")));
	}
	for (const EPTShopResult Result : { EPTShopResult::NotSold, EPTShopResult::BadCount, EPTShopResult::NotSellable })
	{
		TestFalse(*FString::Printf(TEXT("%s is what an honest client never asks"), LexToString(Result)), IsHonestRefusal(Result));
	}
	for (const TCHAR* Key3 : { TEXT("Shop.Greeting"), TEXT("Shop.Buy"), TEXT("Shop.Sell"), TEXT("Shop.Leave"), TEXT("Shop.Back"), TEXT("Shop.BuyWhat"), TEXT("Shop.ItemPrice"),
		TEXT("Shop.HowMany"), TEXT("Shop.Quantity"), TEXT("Shop.SellWhat"), TEXT("Shop.SellItem"), TEXT("Shop.SellHowMany"), TEXT("Shop.SellAll"), TEXT("Shop.NothingToSell"),
		TEXT("Shop.Bought"), TEXT("Shop.Sold"), TEXT("Name.Npc_Shopkeeper"), TEXT("Npc.Shop"), TEXT("Name.Npc_Professor"), TEXT("Starter.Choose"), TEXT("Starter.Done") })
	{
		TestFalse(*FString::Printf(TEXT("%s has a text"), Key3), FText::FromStringTable(PTGameplayStringTables::World, Key3).ToString().Contains(TEXT("MISSING")));
	}

	// The project's first shop.
	const UPTShopSettings* Settings = GetDefault<UPTShopSettings>();
	const FPTShopStock* Mart = Settings->FindShop(TEXT("Mart_Starter"));
	if (TestNotNull(TEXT("The Mart of the first village exists in the config"), Mart))
	{
		TestTrue(TEXT("It sells potions and the three balls (the box shows them in pages)"), Mart->Items.Contains(1) && Mart->Items.Contains(10) && Mart->Items.Contains(12));
	}
	TestNull(TEXT("An unknown shop is no shop"), Settings->FindShop(TEXT("Nowhere")));
	TestTrue(TEXT("A shop pays less than it charges"), Settings->SellFactor > 0.f && Settings->SellFactor < 1.f);
	return true;
}

#endif
