// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTDialogueData.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTInteractionSettings.h"
#include "PTGameplay.h"
#include "World/PTPortal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDialogueDataTest, "PT.Gameplay.Dialogue.Data",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTDialogueDataTest::RunTest(const FString& Parameters)
{
	const auto HasText = [](FName Key)
	{
		// A node's text and an answer's text are PTDialogue entries.
		return !FText::FromStringTable(PTDialogue::TableId, Key.ToString()).ToString().Contains(TEXT("MISSING"));
	};

	// The rules of the data, on a set made here.
	UPTDialogueSet* Made = NewObject<UPTDialogueSet>();
	FPTDialogueNode Start;
	Start.DialogueId = TEXT("T");
	Start.NodeId = UPTDialogueSet::StartNode;
	Start.TextKey = TEXT("Healer.Greeting");
	FPTDialogueOption Yes;
	Yes.TextKey = TEXT("Healer.Yes");
	Yes.NextNode = TEXT("after");
	Yes.Action = TEXT("Heal");
	Start.Options.Add(Yes);
	FPTDialogueNode After = Start;
	After.NodeId = TEXT("after");
	After.Options[0].NextNode = NAME_None;
	After.Options[0].Action = NAME_None;
	Made->Nodes = { Start, After };
	TestEqual(TEXT("A well-formed conversation has no problem"), Made->Validate(HasText, PTDialogue::KnownActions()).Num(), 0);
	TestNotNull(TEXT("A node is found by its two ids"), Made->FindNode(TEXT("T"), TEXT("after")));
	TestNull(TEXT("...and not under another conversation"), Made->FindNode(TEXT("Other"), TEXT("after")));
	Made->Nodes[0].Options[0].NextNode = TEXT("nowhere");
	TestEqual(TEXT("An answer that leads nowhere is a problem"), Made->Validate(HasText, PTDialogue::KnownActions()).Num(), 1);
	Made->Nodes[0].Options[0].NextNode = TEXT("after");
	Made->Nodes[0].Options[0].Action = TEXT("GiveMoney");
	TestEqual(TEXT("An action nobody does is a problem"), Made->Validate(HasText, PTDialogue::KnownActions()).Num(), 1);
	Made->Nodes[0].Options[0].Action = NAME_None;
	Made->Nodes[0].TextKey = TEXT("No.Such.Text");
	TestEqual(TEXT("A text that is not in the table is a problem"), Made->Validate(HasText, PTDialogue::KnownActions()).Num(), 1);
	Made->Nodes[0].TextKey = TEXT("Healer.Greeting");
	for (int32 Extra = 0; Extra < UPTDialogueSet::MaxOptions; ++Extra)
	{
		Made->Nodes[0].Options.Add(After.Options[0]);
	}
	TestEqual(TEXT("More than four answers is a problem"), Made->Validate(HasText, PTDialogue::KnownActions()).Num(), 1);
	Made->Nodes.RemoveAt(0);
	TestTrue(TEXT("A conversation with no start is a problem"), Made->Validate(HasText, PTDialogue::KnownActions()).Num() >= 1);

	// The variable.
	TestTrue(TEXT("{Player} becomes the character's name"), PTDialogue::Resolve(TEXT("Healer.Greeting"), FText::FromString(TEXT("Ana"))).ToString().Contains(TEXT("Ana")));
	TestFalse(TEXT("...and no brace is left"), PTDialogue::Resolve(TEXT("Mom.Greeting"), FText::FromString(TEXT("Ana"))).ToString().Contains(TEXT("{")));

	// The project's own conversations (generated from dialogues.csv).
	const UPTDialogueSet* Project = GetDefault<UPTInteractionSettings>()->Dialogues.LoadSynchronous();
	if (!TestNotNull(TEXT("The project's dialogue data exists (run Tools/unreal/m6_dialogue_data.py)"), Project))
	{
		return false;
	}
	for (const FString& Problem : Project->Validate(HasText, PTDialogue::KnownActions()))
	{
		AddError(Problem);
	}
	for (const TCHAR* Needed : { TEXT("Healer"), TEXT("Depot"), TEXT("Mart"), TEXT("Professor"), TEXT("Rival"), TEXT("Mom"), TEXT("Guard") })
	{
		TestTrue(*FString::Printf(TEXT("The conversation %s exists"), Needed), Project->HasDialogue(Needed));
	}
	const FPTDialogueNode* Healer = Project->FindNode(TEXT("Healer"), UPTDialogueSet::StartNode);
	TestTrue(TEXT("The healer asks first: healing is an answer, and there is a way to say no"), Healer && Healer->Options.Num() >= 2
		&& Healer->Options[0].Action == FName(TEXT("Heal")) && Healer->Options[1].Action.IsNone());
	const FPTDialogueNode* Professor = Project->FindNode(TEXT("Professor"), UPTDialogueSet::StartNode);
	TestTrue(TEXT("The professor answers questions (two to four answers)"), Professor && Professor->Options.Num() >= 3 && Professor->Options.Num() <= UPTDialogueSet::MaxOptions);
	for (const TCHAR* Key : { TEXT("Sign.Town"), TEXT("Sign.Lab"), TEXT("Sign.Mart"), TEXT("Sign.Home"), TEXT("Sign.Mailbox"), TEXT("Rival.Before"), TEXT("Rival.After"), TEXT("Common.Ok") })
	{
		TestTrue(*FString::Printf(TEXT("%s has a text"), Key), HasText(Key));
	}
	for (const TCHAR* Speaker : { TEXT("Name.Npc_Mom"), TEXT("Name.Npc_Healer"), TEXT("Name.Npc_Depot"), TEXT("Name.Npc_Guard"), TEXT("Name.Npc_Rival"), TEXT("Name.Npc_Shopkeeper") })
	{
		TestFalse(*FString::Printf(TEXT("%s has a name"), Speaker), FText::FromStringTable(PTGameplayStringTables::World, Speaker).ToString().Contains(TEXT("MISSING")));
	}

	// The rival's creature, read back from the character's marks.
	TestEqual(TEXT("The rival's species comes from its flag"), APTPlayerController::RivalSpeciesOf({ FName(TEXT("starter")), FName(TEXT("rival_7")) }), 7);
	TestEqual(TEXT("No flag, no rival creature yet"), APTPlayerController::RivalSpeciesOf({ FName(TEXT("starter")) }), 0);

	// Portals.
	TestTrue(TEXT("A door with its other end, in reach, out of combat"), PTPortal::Check(true, true, false, false, 0) == EPTPortalCheck::Ok);
	TestTrue(TEXT("A door whose other end is not in the world"), PTPortal::Check(false, true, false, false, 0) == EPTPortalCheck::NoDestination);
	TestTrue(TEXT("Too far"), PTPortal::Check(true, false, false, false, 0) == EPTPortalCheck::TooFar);
	TestTrue(TEXT("Nobody leaves a fight through a door"), PTPortal::Check(true, true, true, false, 3) == EPTPortalCheck::InCombat);
	TestTrue(TEXT("A way that needs a creature, with none"), PTPortal::Check(true, true, false, true, 0) == EPTPortalCheck::NeedsCreature);
	TestTrue(TEXT("...and with one"), PTPortal::Check(true, true, false, true, 1) == EPTPortalCheck::Ok);

	// Shop pages.
	bool bMore = false;
	const TArray<int32> Stock = { 1, 2, 3, 10, 11, 12 };
	TestTrue(TEXT("The first page of six items has four, and there is more"), APTPlayerController::ShopPage(Stock, 0, 4, bMore) == TArray<int32>({ 1, 2, 3, 10 }) && bMore);
	TestTrue(TEXT("The second page has the other two, and that is all"), APTPlayerController::ShopPage(Stock, 1, 4, bMore) == TArray<int32>({ 11, 12 }) && !bMore);
	TestTrue(TEXT("A page past the end is empty"), APTPlayerController::ShopPage(Stock, 5, 4, bMore).IsEmpty() && !bMore);
	return true;
}

#endif
