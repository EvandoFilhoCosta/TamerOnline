// Copyright TamerOnline. All Rights Reserved.

#include "Quests/PTQuestJournalWidget.h"
#include "Quests/PTQuests.h"
#include "Hud/PTAlertsWidget.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTQuestJournalTest, "PT.UI.QuestJournal.Lines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTQuestJournalTest::RunTest(const FString& Parameters)
{
	const auto Make = [](const TCHAR* Id, EPTQuestKind Kind, int32 Count, const TCHAR* Requires)
	{
		FPTQuestDef Quest;
		Quest.Id = Id;
		Quest.Kind = Kind;
		Quest.Count = Count;
		Quest.Requires = Requires;
		return Quest;
	};
	const TArray<FPTQuestDef> Quests = {
		Make(TEXT("A"), EPTQuestKind::Main, 1, TEXT("")),
		Make(TEXT("B"), EPTQuestKind::Main, 5, TEXT("A")),
		Make(TEXT("C"), EPTQuestKind::Main, 1, TEXT("B")),
		Make(TEXT("S"), EPTQuestKind::Side, 2, TEXT("")),
		Make(TEXT("X"), EPTQuestKind::Achievement, 10, TEXT("")),
	};
	const TSet<FName> Done = { TEXT("A") };
	const TMap<FName, int32> Counts = { { TEXT("B"), 3 }, { TEXT("X"), 99 } };
	const auto IsDone = [&Done](FName Id) { return Done.Contains(Id); };
	const auto CountOf = [&Counts](FName Id) { return Counts.FindRef(Id); };

	const TArray<FPTJournalLine> All = UPTQuestJournalWidget::BuildLines(Quests, IsDone, CountOf, 0);
	TestEqual(TEXT("A quest still locked is not shown"), All.Num(), 4);
	TestTrue(TEXT("Open quests come first, the done one last"), All.Num() == 4 && All[0].Id == TEXT("B") && All.Last().Id == TEXT("A") && All.Last().bDone);
	TestTrue(TEXT("A done quest shows full"), All.Num() == 4 && All.Last().Count == All.Last().Needed);
	const FPTJournalLine* Achievement = All.FindByPredicate([](const FPTJournalLine& Line) { return Line.Id == TEXT("X"); });
	TestTrue(TEXT("A count never shows above what is asked"), Achievement && Achievement->Count == 10);

	const TArray<FPTJournalLine> Main = UPTQuestJournalWidget::BuildLines(Quests, IsDone, CountOf, 1);
	TestEqual(TEXT("The main filter keeps main quests"), Main.Num(), 2);
	const TArray<FPTJournalLine> Achievements = UPTQuestJournalWidget::BuildLines(Quests, IsDone, CountOf, 3);
	TestTrue(TEXT("The achievements filter keeps achievements"), Achievements.Num() == 1 && Achievements[0].Id == TEXT("X"));

	// The first minutes' tutorial: a tip per device, only while the trainer is new.
	TestEqual(TEXT("The keyboard tip"), UPTAlertsWidget::HintKey(TEXT("MeetProfessor"), 0), FString(TEXT("Quest.MeetProfessor.Hint.KBM")));
	TestEqual(TEXT("The gamepad tip"), UPTAlertsWidget::HintKey(TEXT("MeetProfessor"), 1), FString(TEXT("Quest.MeetProfessor.Hint.Pad")));
	TestEqual(TEXT("The touch tip"), UPTAlertsWidget::HintKey(TEXT("MeetProfessor"), 2), FString(TEXT("Quest.MeetProfessor.Hint.Touch")));
	TestTrue(TEXT("A new trainer gets tips"), UPTAlertsWidget::ShowsTutorial(1, 3));
	TestFalse(TEXT("Past the first levels the tips stop"), UPTAlertsWidget::ShowsTutorial(4, 3));
	TestFalse(TEXT("Zero turns the tips off"), UPTAlertsWidget::ShowsTutorial(1, 0));
	return true;
}

#endif
