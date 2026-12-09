// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTLootWindowWidget.h"
#include "Items/PTItemTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** ui.md 2.5: the loot window's lines: one per item kind, the money last, each with its mark. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTLootWindowLinesTest, "PT.UI.LootWindow.Lines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTLootWindowLinesTest::RunTest(const FString& Parameters)
{
	const TArray<FPTItemGrant> Items = { FPTItemGrant(50, 2), FPTItemGrant(1, 1) };
	const auto NameOf = [](int32 ItemId)
	{
		return ItemId == 50 ? FText::FromString(TEXT("Flame Scale")) : FText::GetEmpty();
	};
	const TArray<FText> Lines = UPTLootWindowWidget::BuildLines(Items, 9, NameOf);
	TestEqual(TEXT("Two items and the money: three lines"), Lines.Num(), 3);
	if (Lines.Num() == 3)
	{
		TestEqual(TEXT("An item line: the name and the count"), Lines[0].ToString(), FString(TEXT("Flame Scale x2")));
		TestEqual(TEXT("An item not loaded yet shows its number"), Lines[1].ToString(), FString(TEXT("1 x1")));
		TestEqual(TEXT("The money is the last line"), Lines[2].ToString(), FString(TEXT("+9 money")));
		TestEqual(TEXT("A marked line"), UPTLootWindowWidget::FormatLine(Lines[0], true).ToString(), FString(TEXT("[x] Flame Scale x2")));
		TestEqual(TEXT("An unmarked line"), UPTLootWindowWidget::FormatLine(Lines[0], false).ToString(), FString(TEXT("[  ] Flame Scale x2")));
	}
	TestEqual(TEXT("No money: no money line"), UPTLootWindowWidget::BuildLines(Items, 0, NameOf).Num(), 2);
	// The same offer as the rows of the canvas's window (ui.md 2.5): name, how many, the money last and marked as money.
	const TArray<FPTLootRow> Rows = UPTLootWindowWidget::BuildRows(Items, 9, NameOf);
	TestEqual(TEXT("Rows: two items and the money"), Rows.Num(), 3);
	if (Rows.Num() == 3)
	{
		TestTrue(TEXT("An item row: its name and \"x2\" apart"), Rows[0].Name.ToString() == TEXT("Flame Scale") && Rows[0].Count.ToString() == TEXT("x2") && !Rows[0].bMoney);
		TestTrue(TEXT("The money row: no count, says where it goes"), Rows[2].bMoney && Rows[2].Count.IsEmpty() && !Rows[2].Sub.IsEmpty() && Rows[2].Name.ToString() == TEXT("+9 money"));
	}
	TestEqual(TEXT("Rows: no money, no money row"), UPTLootWindowWidget::BuildRows(Items, 0, NameOf).Num(), 2);
	TestEqual(TEXT("Nothing waits: no lines"), UPTLootWindowWidget::BuildLines(TArray<FPTItemGrant>(), 0, NameOf).Num(), 0);
	return true;
}

#endif
