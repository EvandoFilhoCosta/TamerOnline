// Copyright TamerOnline. All Rights Reserved.

#include "PTUI.h"
#include "Creatures/PTPartner.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * The exact text of every answer the manual checks expect on screen (docs/testes-pendentes.md): a text that changes
 * here must change there too. The rules behind each answer have their own tests; this one guards the words.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTAnswerTextsTest, "PT.UI.Text.Answers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTAnswerTextsTest::RunTest(const FString& Parameters)
{
	const TPair<const TCHAR*, const TCHAR*> Expected[] = {
		// The partner (equipe.md 6 and 6b).
		{ TEXT("Partner.LevelTooLow"), TEXT("Your trainer level is too low for that creature.") },
		{ TEXT("Partner.Fainted"), TEXT("That creature is fainted.") },
		{ TEXT("Partner.NoConsciousCreature"), TEXT("All your creatures are fainted.") },
		{ TEXT("Partner.SwapCooldown"), TEXT("Wait a moment before swapping again.") },
		{ TEXT("Partner.Staying"), TEXT("Your creature stays here.") },
		{ TEXT("Partner.Following"), TEXT("Your creature follows you again.") },
		{ TEXT("Partner.NoPartnerOut"), TEXT("No creature is out.") },
		{ TEXT("PartyBar.Out"), TEXT("ACTIVE") },
		{ TEXT("PartyBar.Staying"), TEXT("Staying") },
		{ TEXT("PartyBar.Ball"), TEXT("Ball: {Name} x{Count}") },
		{ TEXT("PartyBar.Attacking"), TEXT("Attacking") },
		// Capture (captura.md).
		{ TEXT("Capture.Captured"), TEXT("Gotcha! {Name} joined your team.") },
		{ TEXT("Capture.CapturedToDepot"), TEXT("Gotcha! Your team is full: {Name} went to the creature depot (the computer at the healing centre).") },
		{ TEXT("Capture.Failed"), TEXT("The ball broke! {Name} got away.") },
		{ TEXT("Capture.NoBall"), TEXT("You have no ball.") },
		{ TEXT("Capture.NoBody"), TEXT("No fainted creature in reach.") },
		{ TEXT("Capture.NotYours"), TEXT("Someone else defeated it: wait a moment.") },
		{ TEXT("Capture.Busy"), TEXT("A ball is already on it.") },
		// Evolution (evolucao.md).
		{ TEXT("Evolve.Evolved"), TEXT("{From} evolved into {To}!") },
		{ TEXT("Evolve.NothingToEvolve"), TEXT("None of your creatures evolves with this.") },
		{ TEXT("Evolve.LevelTooLow"), TEXT("Your trainer level is too low for this evolution.") },
		{ TEXT("Evolve.InCombat"), TEXT("Not during a fight.") },
		{ TEXT("Evolve.NeedsGrowth"), TEXT("Its growth is at step {Step}: it needs step {Needed} to evolve.") },
		// Moves: upgrade, refund, the bar (golpes.md).
		{ TEXT("MoveChange.Ok"), TEXT("Done.") },
		{ TEXT("MoveChange.MaxLevel"), TEXT("That move already has every upgrade.") },
		{ TEXT("MoveChange.NoPoints"), TEXT("This creature has no upgrade point left.") },
		{ TEXT("MoveChange.InCombat"), TEXT("Not during a fight.") },
		{ TEXT("MoveChange.NoMoney"), TEXT("Not enough money to undo those upgrades.") },
		{ TEXT("MoveChange.LevelTooLow"), TEXT("Your trainer level is too low for that move.") },
		{ TEXT("MoveChange.FixedSlot"), TEXT("Slot 1 is the basic attack: it stays as it is.") },
		// The creature depot (equipe.md 5).
		{ TEXT("CreatureMove.NotAtDepot"), TEXT("Only at a depot.") },
		{ TEXT("CreatureMove.LastCreature"), TEXT("You always keep one creature with you.") },
		{ TEXT("CreatureMove.TeamFull"), TEXT("Your team is full.") },
		{ TEXT("CreatureMove.DepotFull"), TEXT("The creature depot is full.") },
		{ TEXT("CreatureMove.InCombat"), TEXT("Not during a fight.") },
		{ TEXT("Bag.CreatureDepot"), TEXT("Creature depot ({Count}/{Capacity})") },
		// The index (bestiary.md) and the loot window.
		{ TEXT("Dex.Title"), TEXT("Bestiary: {Caught} caught, {Seen} seen") },
		{ TEXT("Dex.Line"), TEXT("No. {Number} {Name}: {State}") },
		{ TEXT("Dex.Seen"), TEXT("seen") },
		{ TEXT("Dex.Caught"), TEXT("caught") },
		{ TEXT("Dex.CaughtShiny"), TEXT("caught (shiny too)") },
		{ TEXT("LootWindow.Title"), TEXT("Loot") },
		{ TEXT("LootWindow.TakeAll"), TEXT("Take all") },
		{ TEXT("LootWindow.TakeMarked"), TEXT("Take the marked ones") },
		{ TEXT("Loot.Line"), TEXT("Loot: {List}") },
	};
	for (const TPair<const TCHAR*, const TCHAR*>& Pair : Expected)
	{
		const FText Text = FText::FromStringTable(PTUIStringTables::UI, Pair.Key);
		TestEqual(*FString::Printf(TEXT("%s"), Pair.Key), Text.ToString(), FString(Pair.Value));
	}

	// Every partner notice the server can send has its text: the HUD builds the key from the notice's name.
	for (const EPTPartnerNotice Notice : { EPTPartnerNotice::LevelTooLow, EPTPartnerNotice::Fainted, EPTPartnerNotice::NoConsciousCreature,
		EPTPartnerNotice::SwapCooldown, EPTPartnerNotice::Staying, EPTPartnerNotice::Following, EPTPartnerNotice::NoPartnerOut,
		EPTPartnerNotice::NeedPartnerFirst, EPTPartnerNotice::StarterAlreadyHave, EPTPartnerNotice::NeedSurf, EPTPartnerNotice::NeedRide, EPTPartnerNotice::RideForbidden,
		EPTPartnerNotice::RideBusy, EPTPartnerNotice::Riding, EPTPartnerNotice::Flying, EPTPartnerNotice::OnFoot,
		EPTPartnerNotice::FishCast, EPTPartnerNotice::FishBite, EPTPartnerNotice::FishCaught, EPTPartnerNotice::FishEscaped, EPTPartnerNotice::NeedRod, EPTPartnerNotice::FishSpotTaken, EPTPartnerNotice::HeadbuttNothing, EPTPartnerNotice::HeadbuttFell, EPTPartnerNotice::CitizenBought, EPTPartnerNotice::CitizenNoMoney })
	{
		const FString Key = FString::Printf(TEXT("Partner.%s"), PTPartner::LexToString(Notice));
		TestFalse(*FString::Printf(TEXT("%s has a text"), *Key), FText::FromStringTable(PTUIStringTables::UI, Key).IsEmpty()
			|| FText::FromStringTable(PTUIStringTables::UI, Key).ToString().Contains(TEXT("MISSING")));
	}
	return true;
}

#endif
