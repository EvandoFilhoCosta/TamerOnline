// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTMovesWidget.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTSpeciesData.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** golpes.md: the moves panel's lines: what the creature knows, the bar, the lock, and the selected move's own lines. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMovesWidgetRowsTest, "PT.UI.Moves.Rows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTMovesWidgetRowsTest::RunTest(const FString& Parameters)
{
	UPTMoveUpgradeSettings* Settings = DuplicateObject(GetDefault<UPTMoveUpgradeSettings>(), GetTransientPackage());
	Settings->bFirstSlotFixed = true;
	Settings->RefundCostPerLevel = 200;
	const auto Known = [](int32 MoveId, int32 MinLevel)
	{
		FPTSpeciesMove Move;
		Move.MoveId = static_cast<uint16>(MoveId);
		Move.MinTrainerLevel = MinLevel;
		return Move;
	};
	const TArray<FPTSpeciesMove> Moves = { Known(1, 1), Known(2, 1), Known(7, 20), Known(9, 1) };
	const auto NameOf = [](int32 MoveId) { return FText::FromString(FString::Printf(TEXT("Move%d"), MoveId)); };
	const auto CountOf = [](const TArray<FPTMovesRow>& Rows, EPTMovesRowAction Action)
	{
		return Rows.FilterByPredicate([Action](const FPTMovesRow& Row) { return Row.Action == Action; }).Num();
	};
	FPTCreatureInstance Record;
	Record.EquippedMoves[0] = 1;
	Record.EquippedMoves[1] = 2;
	const int32 TrainerLevel = 5;
	const int32 UpgradeLines = PTMoveUpgrades::HasChoice(1, *Settings) ? 2 : 1;

	// Nothing selected: one line per move.
	TArray<FPTMovesRow> Rows = UPTMovesWidget::BuildRows(Record, Moves, TrainerLevel, 0, /*bSeveralCreatures*/ false, *Settings, NameOf);
	TestEqual(TEXT("One line per known move"), Rows.Num(), 4);
	if (Rows.Num() == 4)
	{
		TestEqual(TEXT("An equipped move shows its slot"), Rows[0].Label.ToString(), FString(TEXT("[1] Move1")));
		TestEqual(TEXT("A known move that is not on the bar"), Rows[3].Label.ToString(), FString(TEXT("[  ] Move9")));
		TestTrue(TEXT("A move above the trainer's level is locked, with the level it needs"),
			Rows[2].bLocked && Rows[2].Label.ToString() == TEXT("[  ] Move7 (trainer level 20)"));
		TestTrue(TEXT("The slots are the record's"), Rows[0].Slot == 0 && Rows[1].Slot == 1 && Rows[3].Slot == INDEX_NONE);
	}

	// A known move off the bar: upgrade, and the five free slots (2 to 6); nothing to undo, nothing to take off.
	Rows = UPTMovesWidget::BuildRows(Record, Moves, TrainerLevel, 9, false, *Settings, NameOf);
	TestEqual(TEXT("Off the bar: it may go to every slot but the first"), CountOf(Rows, EPTMovesRowAction::Equip), UPTMoveUpgradeSettings::NumEquippedSlots() - 1);
	TestTrue(TEXT("Slot 1 is never offered"), !Rows.ContainsByPredicate([](const FPTMovesRow& Row) { return Row.Action == EPTMovesRowAction::Equip && Row.Slot == 0; }));
	TestEqual(TEXT("The upgrade line, or the two paths"), CountOf(Rows, EPTMovesRowAction::Upgrade) + CountOf(Rows, EPTMovesRowAction::UpgradeA) + CountOf(Rows, EPTMovesRowAction::UpgradeB), UpgradeLines);
	TestEqual(TEXT("No upgrade: nothing to undo"), CountOf(Rows, EPTMovesRowAction::Refund), 0);
	TestEqual(TEXT("Not on the bar: nothing to take off"), CountOf(Rows, EPTMovesRowAction::Unequip), 0);

	// The basic attack (slot 1) stays where it is; a move on the bar may change slot or leave it.
	Rows = UPTMovesWidget::BuildRows(Record, Moves, TrainerLevel, 1, false, *Settings, NameOf);
	TestEqual(TEXT("The basic attack is not offered another slot"), CountOf(Rows, EPTMovesRowAction::Equip) + CountOf(Rows, EPTMovesRowAction::Unequip), 0);
	Rows = UPTMovesWidget::BuildRows(Record, Moves, TrainerLevel, 2, false, *Settings, NameOf);
	TestTrue(TEXT("A move in slot 2 may go to any slot after the first but its own, or leave the bar"), CountOf(Rows, EPTMovesRowAction::Equip) == UPTMoveUpgradeSettings::NumEquippedSlots() - 2 && CountOf(Rows, EPTMovesRowAction::Unequip) == 1);

	// A locked move can be looked at, not equipped.
	Rows = UPTMovesWidget::BuildRows(Record, Moves, TrainerLevel, 7, false, *Settings, NameOf);
	TestEqual(TEXT("A locked move is offered no slot"), CountOf(Rows, EPTMovesRowAction::Equip), 0);

	// Upgrades show on the line and can be undone for the table's price.
	FPTMoveProgress& Progress = Record.MoveProgress.AddDefaulted_GetRef();
	Progress.MoveId = 2;
	Progress.UpgradeLevel = 2;
	Rows = UPTMovesWidget::BuildRows(Record, Moves, TrainerLevel, 2, /*bSeveralCreatures*/ true, *Settings, NameOf);
	const FPTMovesRow* Upgraded = Rows.FindByPredicate([](const FPTMovesRow& Row) { return Row.Action == EPTMovesRowAction::SelectMove && Row.MoveId == 2; });
	const FPTMovesRow* Refund = Rows.FindByPredicate([](const FPTMovesRow& Row) { return Row.Action == EPTMovesRowAction::Refund; });
	TestTrue(TEXT("The line shows the upgrades"), Upgraded && Upgraded->Label.ToString() == TEXT("[2] Move2 +2"));
	TestTrue(TEXT("Undoing two levels costs two levels"), Refund && Refund->Label.ToString().Contains(TEXT("400")));
	// An evolution that needs only the trainer's level.
	const FPTMovesRow Ready = UPTMovesWidget::MakeEvolveRow(18, 18);
	const FPTMovesRow Early = UPTMovesWidget::MakeEvolveRow(18, 17);
	TestTrue(TEXT("At the level, the line evolves"), Ready.Action == EPTMovesRowAction::Evolve && !Ready.bLocked && !Ready.Label.IsEmpty());
	TestTrue(TEXT("Below it, the line only says the level"), Early.Action == EPTMovesRowAction::None && Early.bLocked && Early.Label.ToString().Contains(TEXT("18")));
	const FPTMovesRow Growth = UPTMovesWidget::MakeGrowthRow(4, 20, 6, 3, FText::FromString(TEXT("Basic Fire Cube")));
	const FPTMovesRow Complete = UPTMovesWidget::MakeGrowthRow(20, 20, 0, 0, FText::GetEmpty());
	TestTrue(TEXT("Growth names the step, cost, cube and amount carried"), Growth.Action == EPTMovesRowAction::Grow
		&& Growth.Label.ToString().Contains(TEXT("4/20")) && Growth.Label.ToString().Contains(TEXT("6"))
		&& Growth.Label.ToString().Contains(TEXT("Basic Fire Cube")) && Growth.Label.ToString().Contains(TEXT("3")));
	TestTrue(TEXT("Complete growth is not clickable"), Complete.Action == EPTMovesRowAction::None && Complete.Label.ToString().Contains(TEXT("complete")));
	TestTrue(TEXT("Several creatures: the last two lines change the creature"), Rows.Num() >= 2
		&& Rows[Rows.Num() - 2].Action == EPTMovesRowAction::PreviousCreature && Rows.Last().Action == EPTMovesRowAction::NextCreature);
	return true;
}

#endif
