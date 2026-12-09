// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureScreenWidget.h"
#include "Creatures/PTCreatureDepotWidget.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureScreenLinesTest, "PT.UI.CreatureScreen.Lines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTCreatureScreenLinesTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The team count has both numbers"), UPTCreatureScreenWidget::TeamCountLine(4, 6).ToString().Contains(TEXT("4"))
		&& UPTCreatureScreenWidget::TeamCountLine(4, 6).ToString().Contains(TEXT("6")));
	TestTrue(TEXT("Health rounds and shows current and maximum"), UPTCreatureScreenWidget::HealthLine(42.4f, 100.2f).ToString().Contains(TEXT("42"))
		&& UPTCreatureScreenWidget::HealthLine(42.4f, 100.2f).ToString().Contains(TEXT("100")));
	TestTrue(TEXT("A stat line keeps its label and rounded value"), UPTCreatureScreenWidget::StatLine(FText::FromString(TEXT("Attack")), 27.8f).ToString().Contains(TEXT("28")));
	const FText Growth = UPTCreatureScreenWidget::GrowthLine(4, 20, 6, 3, FText::FromString(TEXT("Fire cube")));
	TestTrue(TEXT("Growth has step, maximum, cost, held count and cube"), Growth.ToString().Contains(TEXT("4")) && Growth.ToString().Contains(TEXT("20"))
		&& Growth.ToString().Contains(TEXT("6")) && Growth.ToString().Contains(TEXT("3")) && Growth.ToString().Contains(TEXT("Fire cube")));
	const FText Equipped = UPTCreatureScreenWidget::MoveLine(FText::FromString(TEXT("Flame")), 2, 3, 8, 5, false);
	const FText Learned = UPTCreatureScreenWidget::MoveLine(FText::FromString(TEXT("Wave")), 1, 0, 12, 10, false);
	TestTrue(TEXT("An equipped move has position and upgrade"), Equipped.ToString().Contains(TEXT("3")) && Equipped.ToString().Contains(TEXT("2")));
	TestTrue(TEXT("A learned move has trainer and growth openings"), Learned.ToString().Contains(TEXT("12")) && Learned.ToString().Contains(TEXT("10")));
	const FText Evolution = UPTCreatureScreenWidget::EvolutionLine(18, 12, FText::FromString(TEXT("Moon stone")), false, 10, 7);
	TestTrue(TEXT("Evolution has level, item and growth requirements"), Evolution.ToString().Contains(TEXT("18")) && Evolution.ToString().Contains(TEXT("12"))
		&& Evolution.ToString().Contains(TEXT("Moon stone")) && Evolution.ToString().Contains(TEXT("10")) && Evolution.ToString().Contains(TEXT("7")));
	TestTrue(TEXT("The depot count has both numbers"), UPTCreatureDepotWidget::CountLine(17, 120).ToString().Contains(TEXT("17"))
		&& UPTCreatureDepotWidget::CountLine(17, 120).ToString().Contains(TEXT("120")));
	TestTrue(TEXT("The depot card's growth number uses its pure formatter"),
		UPTCreatureDepotWidget::CardMetaLine(FText::FromString(TEXT("Species")), 9, true).ToString().Contains(TEXT("9")));
	return true;
}

#endif
