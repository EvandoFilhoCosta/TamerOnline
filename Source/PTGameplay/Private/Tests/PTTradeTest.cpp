// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTTrade.h"
#include "Items/PTInventoryLogic.h"
#include "Items/PTItemTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTTradeTest
{
	constexpr int32 Potion = 1; // stacks to 20, free
	constexpr int32 Relic = 2;  // a key item, bound

	const TArray<FPTItemDefinition>& Definitions()
	{
		static TArray<FPTItemDefinition> Defs = []()
		{
			TArray<FPTItemDefinition> Made;
			FPTItemDefinition& PotionDef = Made.AddDefaulted_GetRef();
			PotionDef.ItemId = Potion;
			PotionDef.Key = TEXT("Potion");
			PotionDef.Category = EPTItemCategory::Consumable;
			PotionDef.MaxStack = 20;
			FPTItemDefinition& RelicDef = Made.AddDefaulted_GetRef();
			RelicDef.ItemId = Relic;
			RelicDef.Key = TEXT("Relic");
			RelicDef.Category = EPTItemCategory::KeyItem;
			RelicDef.MaxStack = 1;
			RelicDef.Binding = EPTBinding::Character;
			return Made;
		}();
		return Defs;
	}

	FPTInventoryRules Rules(int32 BagSlots)
	{
		FPTInventoryRules Made;
		Made.BagSlots = BagSlots;
		Made.FindItem = [](int32 ItemId) { return Definitions().FindByPredicate([ItemId](const FPTItemDefinition& Def) { return Def.ItemId == ItemId; }); };
		return Made;
	}

	FPTTradeLine Line(const FPTItemInstance& Item, int32 Count)
	{
		FPTTradeLine Made;
		Made.InstanceId = Item.InstanceId;
		Made.ItemId = Item.ItemId;
		Made.Count = Count;
		return Made;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTradeTest, "PT.Gameplay.Social.Trade",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTTradeTest::RunTest(const FString& Parameters)
{
	using namespace PTTradeTest;
	const FPTInventoryRules RulesA = Rules(4);
	const FPTInventoryRules RulesB = Rules(1);
	TArray<FPTItemInstance> A;
	TArray<FPTItemInstance> B;
	PTInventory::AddToBag(A, Potion, 10, EPTBinding::Free, RulesA);
	PTInventory::AddToBag(B, Potion, 20, EPTBinding::Free, RulesB);
	int64 MoneyA = 500;
	int64 MoneyB = 0;

	// A gives 4 potions and 200 coins for nothing: B's one slot is full of potions (20 of 20), so they don't fit.
	TArray<FPTItemInstance> SavedA = A;
	TArray<FPTItemInstance> SavedB = B;
	TestEqual(TEXT("No room on B's side: nothing happens"),
		PTTrade::Execute(A, MoneyA, { Line(A[0], 4) }, 200, RulesA, B, MoneyB, {}, 0, RulesB), EPTTradeCheck::NoRoomB);
	TestTrue(TEXT("...and both sides are as they were"), A.Num() == SavedA.Num() && A[0].Count == 10 && B[0].Count == 20 && MoneyA == 500 && MoneyB == 0);

	// B gives 5 of its potions back for the 4: B's stack makes room, the exchange happens.
	TestEqual(TEXT("A fair exchange happens"),
		PTTrade::Execute(A, MoneyA, { Line(A[0], 4) }, 200, RulesA, B, MoneyB, { Line(B[0], 5) }, 0, RulesB), EPTTradeCheck::Ok);
	TestEqual(TEXT("Nothing is duplicated: the units on both sides add up"),
		PTInventory::CountOf(A, Potion) + PTInventory::CountOf(B, Potion), 30);
	TestEqual(TEXT("A has 10 - 4 + 5"), PTInventory::CountOf(A, Potion), 11);
	TestTrue(TEXT("The money moved once"), MoneyA == 300 && MoneyB == 200);

	// A stack offered twice, money one does not have, an item that is not one's own: refused, nothing changes.
	SavedA = A;
	TestEqual(TEXT("More money than one has"),
		PTTrade::Execute(A, MoneyA, {}, 999, RulesA, B, MoneyB, {}, 0, RulesB), EPTTradeCheck::NotEnoughMoney);
	TestEqual(TEXT("More units than the stack has"),
		PTTrade::Execute(A, MoneyA, { Line(A[0], 50) }, 0, RulesA, B, MoneyB, {}, 0, RulesB), EPTTradeCheck::BadLine);
	TestEqual(TEXT("The other side's stack in one's own offer"),
		PTTrade::Execute(A, MoneyA, { Line(B[0], 1) }, 0, RulesA, B, MoneyB, {}, 0, RulesB), EPTTradeCheck::BadLine);
	TestTrue(TEXT("...nothing changed"), PTInventory::CountOf(A, Potion) == 11 && MoneyA == 300);

	// A key item (bound) is never traded.
	PTInventory::AddToBag(A, Relic, 1, EPTBinding::Character, RulesA);
	const FPTItemInstance* RelicItem = A.FindByPredicate([](const FPTItemInstance& Item) { return Item.ItemId == Relic; });
	TestTrue(TEXT("A key item can't be offered"), RelicItem && PTTrade::Execute(A, MoneyA, { Line(*RelicItem, 1) }, 0, RulesA, B, MoneyB, {}, 0, RulesB) == EPTTradeCheck::BadLine);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTradeCreaturesTest, "PT.Gameplay.Social.TradeCreatures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTTradeCreaturesTest::RunTest(const FString& Parameters)
{
	// Creatures in a trade (the owner, 18/10): a record changes hands whole, once; nothing is duplicated.
	auto Record = [](uint16 Species)
	{
		FPTCreatureInstance Made;
		Made.InstanceId = FGuid::NewGuid();
		Made.SpeciesId = Species;
		return Made;
	};
	const TArray<FPTCreatureInstance> TeamA = { Record(4), Record(16) };
	const TArray<FPTCreatureInstance> TeamB = { Record(7) };
	TArray<FPTCreatureInstance> A = TeamA, DepotA, B = TeamB, DepotB;
	const FGuid ActiveA = TeamA[0].InstanceId;
	TestEqual(TEXT("The one out of its ball stays"), PTTrade::ExecuteCreatures(A, DepotA, { ActiveA }, ActiveA, B, DepotB, {}, FGuid(), 6, 10), EPTTradeCheck::BadCreature);
	TestEqual(TEXT("Nothing changed"), A.Num() + B.Num(), 3);
	TestEqual(TEXT("Not one of its own"), PTTrade::ExecuteCreatures(A, DepotA, { TeamB[0].InstanceId }, ActiveA, B, DepotB, {}, FGuid(), 6, 10), EPTTradeCheck::BadCreature);
	TestEqual(TEXT("The same one twice"), PTTrade::ExecuteCreatures(A, DepotA, { TeamA[1].InstanceId, TeamA[1].InstanceId }, ActiveA, B, DepotB, {}, FGuid(), 6, 10), EPTTradeCheck::BadCreature);
	TestEqual(TEXT("B would keep no creature"), PTTrade::ExecuteCreatures(A, DepotA, {}, ActiveA, B, DepotB, { TeamB[0].InstanceId }, FGuid(), 6, 10), EPTTradeCheck::LastCreature);
	TestEqual(TEXT("One each way"), PTTrade::ExecuteCreatures(A, DepotA, { TeamA[1].InstanceId }, ActiveA, B, DepotB, { TeamB[0].InstanceId }, FGuid(), 6, 10), EPTTradeCheck::Ok);
	TestTrue(TEXT("A has B's creature"), A.ContainsByPredicate([&TeamB](const FPTCreatureInstance& Each) { return Each.InstanceId == TeamB[0].InstanceId; }));
	TestTrue(TEXT("B has A's creature, whole"), B.Num() == 1 && B[0].InstanceId == TeamA[1].InstanceId && B[0].SpeciesId == 16);
	TestFalse(TEXT("And A no longer has it"), A.ContainsByPredicate([&TeamA](const FPTCreatureInstance& Each) { return Each.InstanceId == TeamA[1].InstanceId; }));
	// A full team receives into the depot; a full depot too refuses, and nothing moves.
	TArray<FPTCreatureInstance> Full = { Record(1), Record(2) }, FullDepot, Giver = { Record(3), Record(5) }, GiverDepot;
	TestEqual(TEXT("Into the depot"), PTTrade::ExecuteCreatures(Full, FullDepot, {}, FGuid(), Giver, GiverDepot, { Giver[1].InstanceId }, FGuid(), 2, 1), EPTTradeCheck::Ok);
	TestTrue(TEXT("It is in the depot"), Full.Num() == 2 && FullDepot.Num() == 1);
	TestEqual(TEXT("No room left"), PTTrade::ExecuteCreatures(Full, FullDepot, {}, FGuid(), Giver, GiverDepot, { Giver[0].InstanceId }, FGuid(), 2, 1), EPTTradeCheck::NoRoomA);
	return true;
}

#endif
