// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTBagWidget.h"
#include "Items/PTInventoryLogic.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBagFullNavigationTest, "PT.UI.Bag.Full.Navigation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTBagFullNavigationTest::RunTest(const FString& Parameters)
{
	using W = UPTBagWidget;
	TestEqual(TEXT("Right walks one cell"), W::MoveFullSelection(4, 0, 1, 24), 5);
	TestEqual(TEXT("Left stays inside its row"), W::MoveFullSelection(10, 0, -1, 24), 10);
	TestEqual(TEXT("Down walks one grid row"), W::MoveFullSelection(4, 1, 0, 24), 14);
	TestEqual(TEXT("A short last row does not invent a cell"), W::MoveFullSelection(14, 1, 0, 24), 14);
	TestEqual(TEXT("An empty grid has no selection"), W::MoveFullSelection(0, 1, 0, 0), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBagGridTest, "PT.UI.Bag.Grid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTBagGridTest::RunTest(const FString& Parameters)
{
	using W = UPTBagWidget;
	TestEqual(TEXT("Consumables have their tab"), W::CategoryTab(EPTItemCategory::Consumable), 1);
	TestEqual(TEXT("Balls have their tab"), W::CategoryTab(EPTItemCategory::Ball), 2);
	TestEqual(TEXT("Evolution stones have their tab"), W::CategoryTab(EPTItemCategory::EvolutionStone), 3);
	TestEqual(TEXT("TMs have their tab"), W::CategoryTab(EPTItemCategory::TM), 4);
	TestEqual(TEXT("Equipment has its tab"), W::CategoryTab(EPTItemCategory::Equipment), 5);
	TestEqual(TEXT("Materials have their tab"), W::CategoryTab(EPTItemCategory::Material), 6);
	TestEqual(TEXT("Furniture has its tab"), W::CategoryTab(EPTItemCategory::Furniture), 7);
	TestEqual(TEXT("Outfits have their tab"), W::CategoryTab(EPTItemCategory::OutfitToken), 8);
	TestEqual(TEXT("Key items have their tab"), W::CategoryTab(EPTItemCategory::KeyItem), 9);
	TestEqual(TEXT("Backpacks have their tab"), W::CategoryTab(EPTItemCategory::Backpack), 10);

	const TArray<EPTBagCellAction> Usable = W::BuildCellActions(true, true, false);
	TestEqual(TEXT("A usable movable item offers use, three quick slots and move"), Usable.Num(), 5);
	TestTrue(TEXT("Use is the primary action"), Usable[0] == EPTBagCellAction::Use);
	TestTrue(TEXT("Every quick slot is explicit"), Usable[1] == EPTBagCellAction::Quick1 && Usable[2] == EPTBagCellAction::Quick2 && Usable[3] == EPTBagCellAction::Quick3);
	TestTrue(TEXT("The existing row move is preserved"), Usable[4] == EPTBagCellAction::Move);

	const TArray<EPTBagCellAction> Stone = W::BuildCellActions(false, false, true);
	TestTrue(TEXT("An evolution stone offers only the existing evolution request when it cannot move"), Stone.Num() == 1 && Stone[0] == EPTBagCellAction::Evolve);
	TestEqual(TEXT("An item with no existing request has no invented action"), W::BuildCellActions(false, false, false).Num(), 0);
	TestTrue(TEXT("A megaphone offers the announcement box first"), W::BuildCellActions(true, false, false, true, true, false, true)[0] == EPTBagCellAction::Announce);
	const TArray<EPTBagCellAction> Stack = W::BuildCellActions(true, false, false, true, true);
	TestTrue(TEXT("A stack may be split and thrown away, after the move"), Stack.Num() == 3 && Stack[1] == EPTBagCellAction::Split && Stack[2] == EPTBagCellAction::Discard);
	// The side bag is widened by dragging its grip to the left (one column per cell pitch), 4 to 8 columns.
	TestEqual(TEXT("Two cells to the left: two more columns"), W::SideColumnsAfterDrag(5, 132.f, 66.f), 7);
	TestEqual(TEXT("To the right: narrower"), W::SideColumnsAfterDrag(5, -66.f, 66.f), 4);
	TestEqual(TEXT("Never past eight"), W::SideColumnsAfterDrag(5, 2000.f, 66.f), 8);
	TestEqual(TEXT("Never under four"), W::SideColumnsAfterDrag(5, -2000.f, 66.f), 4);
	// F23 (18/10): the "all" page shows the items, the free places and the places still to be bought.
	TestTrue(TEXT("Items first"), W::CellState(1, 3, 20, 40, true) == EPTBagCellState::Item);
	TestTrue(TEXT("Then the free places of the bag"), W::CellState(3, 3, 20, 40, true) == EPTBagCellState::Empty && W::CellState(19, 3, 20, 40, true) == EPTBagCellState::Empty);
	TestTrue(TEXT("Then the locked ones, up to the most a bag can grow to"), W::CellState(20, 3, 20, 40, true) == EPTBagCellState::Locked && W::CellState(39, 3, 20, 40, true) == EPTBagCellState::Locked);
	TestTrue(TEXT("Nothing after that"), W::CellState(40, 3, 20, 40, true) == EPTBagCellState::Hidden);
	TestTrue(TEXT("A category page shows only its items"), W::CellState(3, 3, 20, 40, false) == EPTBagCellState::Hidden);
	// F28 (18/10): two stacks of the same item in the same container can be joined.
	{
		FPTItemInstance A;
		A.InstanceId = FGuid::NewGuid();
		A.ItemId = 1;
		A.Count = 1;
		A.Location = FPTItemLocation(EPTContainerKind::Bag, 0);
		FPTItemInstance B = A;
		B.InstanceId = FGuid::NewGuid();
		B.Location = FPTItemLocation(EPTContainerKind::Bag, 3);
		FPTItemInstance Other = A;
		Other.InstanceId = FGuid::NewGuid();
		Other.ItemId = 2;
		Other.Location = FPTItemLocation(EPTContainerKind::Bag, 5);
		const TArray<FPTItemInstance> Two = { A, B, Other };
		const FPTItemInstance* Target = W::FindMergeTarget(Two, A, 20);
		TestTrue(TEXT("The other stack of the same item is found"), Target && Target->InstanceId == B.InstanceId);
		TestNull(TEXT("An item that does not stack never joins"), W::FindMergeTarget(Two, A, 1));
		TestNull(TEXT("A different item is never a target"), W::FindMergeTarget({ A, Other }, A, 20));
	}
	// F07, F29 (18/10): a ball in the bag can be thrown from there, or put on the ball key.
	const TArray<EPTBagCellAction> Ball = W::BuildCellActions(true, false, false, true, true, /*bIsBall*/ true);
	TestTrue(TEXT("A ball offers the throw first, then the ball key"), Ball.Num() >= 2 && Ball[0] == EPTBagCellAction::Throw && Ball[1] == EPTBagCellAction::SelectBall);

	// Splitting goes to the first empty slot of the same container.
	TArray<FPTItemInstance> Items;
	FPTInventoryRules Rules;
	Rules.BagSlots = 3;
	for (int32 Slot : { 0, 2 })
	{
		FPTItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.ItemId = 1;
		Item.Count = 4;
		Item.Location = FPTItemLocation(EPTContainerKind::Bag, Slot);
		Items.Add(Item);
	}
	TestEqual(TEXT("The free slot between two stacks"), W::FirstFreeSlot(Items, FPTItemLocation(EPTContainerKind::Bag, 0), Rules), 1);
	Rules.BagSlots = 2;
	Items[1].Location.Slot = 1;
	TestEqual(TEXT("No free slot in a full bag"), W::FirstFreeSlot(Items, FPTItemLocation(EPTContainerKind::Bag, 0), Rules), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBagPanesTest, "PT.UI.Bag.Panes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTBagPanesTest::RunTest(const FString& Parameters)
{
	FPTBagRow BagRow;
	BagRow.Pane = EPTBagPane::Bag;
	FPTBagRow DepotRow;
	DepotRow.Pane = EPTBagPane::Depot;
	TestTrue(TEXT("A bag row stays in the bag pane"), UPTBagWidget::PaneForRow(BagRow) == EPTBagPane::Bag);
	TestTrue(TEXT("A depot row stays in the depot pane"), UPTBagWidget::PaneForRow(DepotRow) == EPTBagPane::Depot);
	TestTrue(TEXT("All shows a consumable in the small bag"), UPTBagWidget::ShowsInSmallCategory(EPTBagPane::Bag, EPTItemCategory::Consumable, 0));
	TestTrue(TEXT("Its category shows it too"), UPTBagWidget::ShowsInSmallCategory(EPTBagPane::Bag, EPTItemCategory::Consumable, UPTBagWidget::CategoryTab(EPTItemCategory::Consumable)));
	TestFalse(TEXT("A different category hides it"), UPTBagWidget::ShowsInSmallCategory(EPTBagPane::Bag, EPTItemCategory::Consumable, UPTBagWidget::CategoryTab(EPTItemCategory::Ball)));
	TestTrue(TEXT("The depot pane is not filtered by bag tabs"), UPTBagWidget::ShowsInSmallCategory(EPTBagPane::Depot, EPTItemCategory::Material, 1));
	FPTItemInstance Carried;
	Carried.InstanceId = FGuid::NewGuid();
	Carried.Location = FPTItemLocation(EPTContainerKind::Bag, 0);
	FPTItemInstance Packed;
	Packed.InstanceId = FGuid::NewGuid();
	Packed.Location = FPTItemLocation(EPTContainerKind::Backpack, 0, FGuid::NewGuid());
	FPTItemInstance Stored;
	Stored.InstanceId = FGuid::NewGuid();
	Stored.Location = FPTItemLocation(EPTContainerKind::Depot, 0);
	const TArray<FPTItemInstance> Items = { Carried, Packed, Stored };
	TArray<FPTBagRow> Mixed;
	for (const FPTItemInstance& Item : Items)
	{
		FPTBagRow& Row = Mixed.AddDefaulted_GetRef();
		Row.InstanceId = Item.InstanceId;
	}
	const TArray<FPTBagRow> BagRows = UPTBagWidget::PickPaneRows(Mixed, Items, EPTBagPane::Bag);
	const TArray<FPTBagRow> DepotRows = UPTBagWidget::PickPaneRows(Mixed, Items, EPTBagPane::Depot);
	TestTrue(TEXT("The bag pane picks only bag and backpack items"), BagRows.Num() == 2 && BagRows[0].InstanceId == Carried.InstanceId && BagRows[1].InstanceId == Packed.InstanceId);
	TestTrue(TEXT("The depot pane picks only depot items"), DepotRows.Num() == 1 && DepotRows[0].InstanceId == Stored.InstanceId);
	return true;
}

#endif
