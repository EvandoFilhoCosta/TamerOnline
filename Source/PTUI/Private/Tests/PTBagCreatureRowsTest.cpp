// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTBagWidget.h"
#include "Creatures/PTCreatureInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** M4: the creature depot's lines in the bag panel at a depot point: what can be stored and what can be withdrawn. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBagCreatureRowsTest, "PT.UI.Bag.CreatureDepotRows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTBagCreatureRowsTest::RunTest(const FString& Parameters)
{
	const auto Record = [](int32 SpeciesId)
	{
		FPTCreatureInstance Result;
		Result.InstanceId = FGuid::NewGuid();
		Result.SpeciesId = static_cast<uint16>(SpeciesId);
		return Result;
	};
	const auto NameOf = [](int32 SpeciesId) { return FText::FromString(SpeciesId == 4 ? TEXT("Creature004") : SpeciesId == 5 ? TEXT("Creature005") : TEXT("Creature006")); };
	const TArray<FPTCreatureInstance> Team = { Record(4), Record(5) };
	const TArray<FPTCreatureInstance> Depot = { Record(6) };

	const TArray<FPTBagRow> Rows = UPTBagWidget::BuildCreatureRows(Team, Depot, 120, NameOf);
	if (!TestEqual(TEXT("A title, a line per creature of the team, a line per stored one"), Rows.Num(), 4))
	{
		return false;
	}
	TestTrue(TEXT("The title is not clickable and says how full the depot is"), Rows[0].bHeader && !Rows[0].bClickable && Rows[0].Label.ToString() == TEXT("Creature depot (1/120)"));
	TestTrue(TEXT("A creature of the team can be stored"), Rows[1].bClickable && Rows[1].bStoreCreature && Rows[1].CreatureId == Team[0].InstanceId
		&& Rows[1].Label.ToString() == TEXT("> store Creature004"));
	TestTrue(TEXT("...each of them"), Rows[2].bStoreCreature && Rows[2].CreatureId == Team[1].InstanceId);
	TestTrue(TEXT("A stored creature can be withdrawn"), Rows[3].bClickable && !Rows[3].bStoreCreature && Rows[3].CreatureId == Depot[0].InstanceId
		&& Rows[3].Label.ToString() == TEXT("> withdraw Creature006"));

	const TArray<FPTBagRow> Alone = UPTBagWidget::BuildCreatureRows({ Team[0] }, Depot, 120, NameOf);
	TestTrue(TEXT("The only creature of the team has no store line"), Alone.Num() == 2 && !Alone[1].bStoreCreature);
	return true;
}

#endif
