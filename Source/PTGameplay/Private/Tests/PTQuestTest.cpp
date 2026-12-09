// Copyright TamerOnline. All Rights Reserved.

#include "Quests/PTQuests.h"
#include "Framework/PTPersistence.h"
#include "Interaction/PTDialogueData.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Quests and achievements (docs/gdd/missoes.md): the pure rules, the project's list, and what a save keeps of them.
 * The path through a running server (a happening moves the quest, the reward is paid, only the owner sees it) is the
 * battery's step Quests.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTQuestRulesTest, "PT.Gameplay.Quests.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTQuestRulesTest::RunTest(const FString& Parameters)
{
	FPTQuestDef Quest;
	Quest.Id = TEXT("Test");
	Quest.Goal = EPTQuestGoal::Defeat;
	Quest.Count = 3;

	TestTrue(TEXT("A quest that requires nothing is open from the start"), PTQuests::IsOpen(Quest, false, false));
	TestFalse(TEXT("A done quest is not open"), PTQuests::IsOpen(Quest, true, false));
	Quest.Requires = TEXT("Before");
	TestFalse(TEXT("It waits for the one before it"), PTQuests::IsOpen(Quest, false, false));
	TestTrue(TEXT("...and opens when that one is done"), PTQuests::IsOpen(Quest, false, true));

	TestTrue(TEXT("With no target any defeat counts"), PTQuests::Matches(Quest, EPTQuestGoal::Defeat, TEXT("16")));
	TestFalse(TEXT("Another kind of happening does not"), PTQuests::Matches(Quest, EPTQuestGoal::Talk, TEXT("16")));
	Quest.Target = TEXT("19");
	TestFalse(TEXT("With a target only that one counts"), PTQuests::Matches(Quest, EPTQuestGoal::Defeat, TEXT("16")));
	TestTrue(TEXT("...the right one does"), PTQuests::Matches(Quest, EPTQuestGoal::Defeat, TEXT("19")));

	bool bCompleted = true;
	TestEqual(TEXT("One of three"), PTQuests::Advance(Quest, 0, 1, bCompleted), 1);
	TestFalse(TEXT("...is not done"), bCompleted);
	TestEqual(TEXT("The count never passes what is asked"), PTQuests::Advance(Quest, 2, 5, bCompleted), 3);
	TestTrue(TEXT("...and that finishes it"), bCompleted);
	TestEqual(TEXT("A negative amount moves nothing"), PTQuests::Advance(Quest, 1, -4, bCompleted), 1);

	TestEqual(TEXT("A place's key is its map"), PTQuests::PlaceKey(TEXT("L_Starter"), false), FString(TEXT("L_Starter")));
	TestEqual(TEXT("...and its town inside the safe area"), PTQuests::PlaceKey(TEXT("L_Starter"), true), FString(TEXT("L_Starter.Town")));
	TestEqual(TEXT("What a save keeps is named after the quest"), PTQuests::SaveKey(TEXT("MeetProfessor")), FName(TEXT("quest.MeetProfessor")));

	// The project's list.
	const UPTQuestSettings* Settings = GetDefault<UPTQuestSettings>();
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTDialogue::TableId);
	const TArray<FString> Problems = Settings->Validate(
		[&Table](const FString& Key) { return Table.IsValid() && Table->FindEntry(FTextKey(Key)).IsValid(); },
		[](int32 ItemId) { return ItemId > 0; }); // the catalog is an asset: here an id only has to be one
	for (const FString& Problem : Problems)
	{
		AddError(Problem);
	}
	int32 Main = 0;
	int32 Achievements = 0;
	for (const FPTQuestDef& Each : Settings->Quests)
	{
		Main += Each.Kind != EPTQuestKind::Achievement ? 1 : 0;
		Achievements += Each.Kind == EPTQuestKind::Achievement ? 1 : 0;
	}
	TestTrue(TEXT("There are at least five quests"), Main >= 5);
	TestTrue(TEXT("...and ten achievements"), Achievements >= 10);
	// Night item 33: two achievements per species of the spawn tables (Tools/unreal/species_achievements.py).
	const FPTQuestDef* CatchOne = Settings->Quests.FindByPredicate([](const FPTQuestDef& Each) { return Each.Id == FName(TEXT("AchCatch_16")); });
	TestTrue(TEXT("Catching one of species 16 is an achievement of its own"), CatchOne && PTQuests::Matches(*CatchOne, EPTQuestGoal::Event, TEXT("Capture.16"))
		&& !PTQuests::Matches(*CatchOne, EPTQuestGoal::Event, TEXT("Capture")) && !PTQuests::Matches(*CatchOne, EPTQuestGoal::Event, TEXT("Capture.19")));
	TestTrue(TEXT("...and defeating a hundred of it another"), Settings->Quests.ContainsByPredicate([](const FPTQuestDef& Each)
		{ return Each.Id == FName(TEXT("AchDefeat_16")) && PTQuests::Matches(Each, EPTQuestGoal::Defeat, TEXT("16")); }));
	const FPTQuestDef* First = Settings->Quests.Num() > 0 ? &Settings->Quests[0] : nullptr;
	TestTrue(TEXT("The first quest is to talk to the professor"), First && First->Kind == EPTQuestKind::Main && First->Goal == EPTQuestGoal::Talk
		&& First->Target == TEXT("Professor") && First->Requires.IsNone());
	const FPTQuestDef* Second = Settings->Find(TEXT("FirstPartner"));
	TestTrue(TEXT("...and the next is to choose the first creature"), Second && Second->Requires == TEXT("MeetProfessor") && Second->Target == TEXT("Starter"));

	// A broken list is caught.
	UPTQuestSettings* Broken = NewObject<UPTQuestSettings>();
	Broken->Quests.Reset();
	FPTQuestDef Bad;
	Bad.Id = TEXT("Bad");
	Bad.Goal = EPTQuestGoal::Deliver;
	Bad.Requires = TEXT("Nowhere");
	Bad.RewardItemId = 999;
	Bad.RewardItemCount = 1;
	Broken->Quests.Add(Bad);
	Broken->Quests.Add(Bad);
	const TArray<FString> Found = Broken->Validate([](const FString&) { return false; }, [](int32) { return false; });
	const auto Has = [&Found](const TCHAR* Part) { return Found.ContainsByPredicate([Part](const FString& Line) { return Line.Contains(Part); }); };
	TestTrue(TEXT("An id used twice"), Has(TEXT("twice")));
	TestTrue(TEXT("A requirement that is not there"), Has(TEXT("requires")));
	TestTrue(TEXT("A goal with no target"), Has(TEXT("needs a target")));
	TestTrue(TEXT("An item that does not exist"), Has(TEXT("does not exist")));
	TestTrue(TEXT("A missing text"), Has(TEXT("no text")));

	// The save: a finished quest is a flag, a count is a number in the same object; an old reader skips the number.
	FPTCharacterSnapshot Snapshot;
	Snapshot.Flags.Add(PTQuests::SaveKey(TEXT("MeetProfessor")));
	Snapshot.Counters.Add(PTQuests::SaveKey(TEXT("RouteCleanup")), 3);
	FPTCharacterSnapshot Back;
	// What the backend answers is what was saved plus the character's own columns.
	FString Stored = PTCharacterSnapshot::ToSaveJson(Snapshot);
	Stored.RemoveFromStart(TEXT("{"));
	Stored = TEXT("{\"id\":\"0f8fad5b-d9cb-469f-a165-708677289510\",\"name\":\"Tester\",\"version\":1,\"staff_role\":0,") + Stored;
	const bool bRead = PTCharacterSnapshot::FromLoadJson(Stored, Back);
	TestTrue(TEXT("The save reads back"), bRead);
	TestTrue(TEXT("The finished quest is there"), Back.Flags.Contains(PTQuests::SaveKey(TEXT("MeetProfessor"))));
	TestEqual(TEXT("...and the count of the one half done"), Back.Counters.FindRef(PTQuests::SaveKey(TEXT("RouteCleanup"))), 3);
	TestFalse(TEXT("A count is never read as a mark"), Back.Flags.Contains(PTQuests::SaveKey(TEXT("RouteCleanup"))));
	return true;
}

#endif
