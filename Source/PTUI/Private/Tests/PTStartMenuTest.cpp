// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTStartMenuWidget.h"
#include "PTUI.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTStartMenuTest, "PT.UI.StartMenu.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTStartMenuTest::RunTest(const FString& Parameters)
{
	using W = UPTStartMenuWidget;
	const TArray<FPTStartTile>& Tiles = W::Tiles();
	TestEqual(TEXT("The canvas has twelve tiles"), Tiles.Num(), 12);
	TestTrue(TEXT("The first three open what exists: the team, the bag, the index"), Tiles.Num() >= 3 && Tiles[0].Id == TEXT("Team") && Tiles[0].bWorks
		&& Tiles[1].Id == TEXT("Bag") && Tiles[1].bWorks && Tiles[2].Id == TEXT("Dex") && Tiles[2].bWorks);
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTUIStringTables::UI);
	TSet<FName> Seen;
	for (const FPTStartTile& Tile : Tiles)
	{
		TestFalse(*FString::Printf(TEXT("%s appears once"), *Tile.Id.ToString()), Seen.Contains(Tile.Id));
		Seen.Add(Tile.Id);
		for (const TCHAR* Kind : { TEXT("Tile"), TEXT("Hint") })
		{
			const FString Key = FString::Printf(TEXT("Start.%s.%s"), Kind, *Tile.Id.ToString());
			TestTrue(*FString::Printf(TEXT("%s has a text"), *Key), Table.IsValid() && Table->FindEntry(FTextKey(Key)).IsValid());
		}
	}

	// The gamepad's walk: twelve tiles in rows of six, and three quick slots under them.
	TestEqual(TEXT("Right goes to the next tile"), W::MoveIndex(0, 0, 1, 12, 3), 1);
	TestEqual(TEXT("...and stops at the end of the row"), W::MoveIndex(5, 0, 1, 12, 3), 5);
	TestEqual(TEXT("Left stops at the start of the row"), W::MoveIndex(6, 0, -1, 12, 3), 6);
	TestEqual(TEXT("Down goes to the tile below"), W::MoveIndex(2, 1, 0, 12, 3), 8);
	TestEqual(TEXT("Up from the first row stays"), W::MoveIndex(2, -1, 0, 12, 3), 2);
	TestEqual(TEXT("Down from the last row's left goes to the first quick slot"), W::MoveIndex(6, 1, 0, 12, 3), 12);
	TestEqual(TEXT("...from its right, to the last one"), W::MoveIndex(11, 1, 0, 12, 3), 14);
	TestEqual(TEXT("Down from a quick slot stays"), W::MoveIndex(13, 1, 0, 12, 3), 13);
	TestEqual(TEXT("Right along the quick slots"), W::MoveIndex(12, 0, 1, 12, 3), 13);
	TestEqual(TEXT("...stopping at the last"), W::MoveIndex(14, 0, 1, 12, 3), 14);
	TestEqual(TEXT("Left from the first quick slot stays in its row"), W::MoveIndex(12, 0, -1, 12, 3), 12);
	TestEqual(TEXT("Up from the first quick slot is the last row's first tile"), W::MoveIndex(12, -1, 0, 12, 3), 6);
	TestEqual(TEXT("Up from the last quick slot is a tile of the last row"), W::MoveIndex(14, -1, 0, 12, 3), 10);
	TestEqual(TEXT("With no quick slot, down from the last row stays"), W::MoveIndex(7, 1, 0, 12, 0), 7);
	TestEqual(TEXT("An index out of range is brought back"), W::MoveIndex(99, 0, 0, 12, 3), 14);

	TestEqual(TEXT("64 of 100 experience is 64 %"), W::XpPercent(64, 100), 64);
	TestEqual(TEXT("Never above 100"), W::XpPercent(500, 100), 100);
	TestEqual(TEXT("The last level needs nothing: 0"), W::XpPercent(10, 0), 0);
	return true;
}

#endif
