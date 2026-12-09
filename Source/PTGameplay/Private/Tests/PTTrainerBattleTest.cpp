// Copyright TamerOnline. All Rights Reserved.

#include "Trainers/PTTrainerBattle.h"
#include "Combat/PTHostility.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureVariants.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTDialogueData.h"
#include "Interaction/PTNpcActor.h"
#include "PTGameplay.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTrainerBattleTest, "PT.Gameplay.Trainers.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTTrainerBattleTest::RunTest(const FString& Parameters)
{
	using namespace PTTrainerBattle;

	// Who the trainer sends out.
	FPTTrainerDef Trainer;
	Trainer.Id = TEXT("Someone");
	Trainer.Team = { 16, 13 };
	TestEqual(TEXT("A trainer sends out its list, in order"), MakeTeam(Trainer, 7), TArray<int32>({ 16, 13 }));
	Trainer.bLeadsWithRivalCreature = true;
	TestEqual(TEXT("The rival leads with the creature it took"), MakeTeam(Trainer, 7), TArray<int32>({ 7, 16, 13 }));
	TestEqual(TEXT("...and has only its list before the character chose"), MakeTeam(Trainer, 0), TArray<int32>({ 16, 13 }));
	TestEqual(TEXT("A win is a record named after the trainer"), RecordName(TEXT("Rival")), FName(TEXT("trainer.Rival")));

	// The request, as the server checks it.
	TestTrue(TEXT("A character with a creature fights a trainer it never beat"), Check(&Trainer, 2, false, true, false) == EPTTrainerBattleCheck::Ok);
	TestTrue(TEXT("No such trainer"), Check(nullptr, 2, false, true, false) == EPTTrainerBattleCheck::UnknownTrainer);
	TestTrue(TEXT("A trainer with nobody to send out"), Check(&Trainer, 0, false, true, false) == EPTTrainerBattleCheck::UnknownTrainer);
	TestTrue(TEXT("Once per character"), Check(&Trainer, 2, true, true, false) == EPTTrainerBattleCheck::AlreadyBeaten);
	TestTrue(TEXT("One fight at a time"), Check(&Trainer, 2, false, true, true) == EPTTrainerBattleCheck::AlreadyFighting);
	TestTrue(TEXT("Nobody able to fight"), Check(&Trainer, 2, false, false, false) == EPTTrainerBattleCheck::NoCreature);

	// Who can still fight.
	FPTCreatureInstance Out;
	Out.InstanceId = FGuid::NewGuid();
	Out.CurrentHP = 0.f; // the record of the one that is out is stale until it goes back to the ball
	FPTCreatureInstance Bench;
	Bench.InstanceId = FGuid::NewGuid();
	Bench.CurrentHP = 0.f;
	TestTrue(TEXT("The creature that is out and standing counts by its body"), HasAbleCreature({ Out, Bench }, Out.InstanceId, true));
	TestFalse(TEXT("Out and fainted, the rest fainted: nobody"), HasAbleCreature({ Out, Bench }, Out.InstanceId, false));
	Bench.CurrentHP = 5.f;
	TestTrue(TEXT("One on the bench can fight"), HasAbleCreature({ Out, Bench }, Out.InstanceId, false));
	TestTrue(TEXT("...also with none out"), HasAbleCreature({ Bench }, FGuid(), false));
	TestFalse(TEXT("An empty team"), HasAbleCreature({}, FGuid(), false));

	// Losing.
	TestFalse(TEXT("Standing, with a creature, near the trainer: the fight goes on"), HasLost(true, true, 500.f, 3000.f));
	TestTrue(TEXT("The trainer fainted"), HasLost(false, true, 500.f, 3000.f));
	TestTrue(TEXT("Every creature fainted"), HasLost(true, false, 500.f, 3000.f));
	TestTrue(TEXT("Walked away"), HasLost(true, true, 3001.f, 3000.f));

	// The trainer's creature: only its challenger's side, both ways.
	TestTrue(TEXT("A trainer's creature is never caught"), !PTCreatureVariants::IsCapturable(EPTCreatureVariant::TrainerTeam));
	TestTrue(TEXT("...it comes at its challenger"), PTCreatureVariants::GetTemperament(EPTCreatureVariant::TrainerTeam, false) == EPTTemperament::Aggressive);
	TestTrue(TEXT("...and is the only variant that is one"), PTCreatureVariants::IsTrainerTeam(EPTCreatureVariant::TrainerTeam)
		&& !PTCreatureVariants::IsTrainerTeam(EPTCreatureVariant::Leader) && !PTCreatureVariants::IsTrainerTeam(EPTCreatureVariant::Normal));
	const UObject* Challenger = GetDefault<UPTTrainerSettings>(); // any two different objects stand for two players
	const UObject* Stranger = GetDefault<UPTDialogueSet>();
	FPTHostilityInfo Duel;
	Duel.Faction = EPTFaction::Wild;
	Duel.Kind = EPTBodyKind::Creature;
	Duel.bDuelOnly = true;
	Duel.DuelSide = Challenger;
	FPTHostilityInfo Partner;
	Partner.Faction = EPTFaction::Player;
	Partner.Kind = EPTBodyKind::Creature;
	Partner.Side = Challenger;
	FPTHostilityInfo Other = Partner;
	Other.Side = Stranger;
	FPTHostilityInfo Wild;
	Wild.Faction = EPTFaction::Wild;
	Wild.Kind = EPTBodyKind::Creature;
	TestTrue(TEXT("The challenger's creature hits it"), UPTHostility::CanDamageInfo(&Partner, Duel));
	TestTrue(TEXT("...and it hits back"), UPTHostility::CanDamageInfo(&Duel, Partner));
	TestFalse(TEXT("Another player's creature can't hit it"), UPTHostility::CanDamageInfo(&Other, Duel));
	TestFalse(TEXT("...nor be hit by it"), UPTHostility::CanDamageInfo(&Duel, Other));
	TestFalse(TEXT("...nor chosen by it"), UPTHostility::CanTargetInfo(&Duel, Other));
	TestFalse(TEXT("A wild creature and it leave each other alone"), UPTHostility::CanDamageInfo(&Wild, Duel) || UPTHostility::CanDamageInfo(&Duel, Wild));
	FPTHostilityInfo Duel2 = Duel;
	TestFalse(TEXT("Two creatures of trainers never fight each other"), UPTHostility::CanDamageInfo(&Duel, Duel2));
	{
		// A party's dungeon run: the challenger's party members fight the dungeon's creature too; a stranger never.
		FPTHostilityInfo Party = Duel;
		const FPTHostilityInfo& Member = Other;
		TestFalse(TEXT("Before joining, a member is a stranger"), UPTHostility::CanDamageInfo(&Member, Party));
		Party.DuelAllies.Add(Stranger);
		TestTrue(TEXT("A party member hits the dungeon's creature"), UPTHostility::CanDamageInfo(&Member, Party));
		TestTrue(TEXT("And the dungeon's creature hits it"), UPTHostility::CanDamageInfo(&Party, Member));
	}
	Duel.DuelSide = nullptr;
	Wild.Side = nullptr;
	TestFalse(TEXT("One whose challenger left hurts nobody"), UPTHostility::CanDamageInfo(&Duel, Wild) || UPTHostility::CanDamageInfo(&Duel, Partner));
	FPTHostilityInfo Covered = Partner;
	Covered.Kind = EPTBodyKind::Trainer;
	Covered.bHasActiveCreature = true;
	Duel.DuelSide = Challenger;
	TestFalse(TEXT("The challenger with a creature out is never hit"), UPTHostility::CanDamageInfo(&Duel, Covered));
	Covered.bHasActiveCreature = false;
	TestFalse(TEXT("...nor with none out: a trainer's creature never hits a trainer (ADR-033)"), UPTHostility::CanDamageInfo(&Duel, Covered));
	TestTrue(TEXT("The world still hurts it"), UPTHostility::CanDamageInfo(nullptr, Duel));

	// The project's list.
	const UPTTrainerSettings* Settings = GetDefault<UPTTrainerSettings>();
	const FStringTableConstPtr World = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::World);
	const TArray<FString> Problems = Settings->Validate(
		[&World](const FString& Key) { return World.IsValid() && World->FindEntry(FTextKey(Key)).IsValid(); },
		[](int32 SpeciesId) { return SpeciesId > 0; }, // the catalogs are assets: here an id only has to be one
		[](int32 ItemId) { return ItemId > 0; });
	for (const FString& Problem : Problems)
	{
		AddError(Problem);
	}
	const FPTTrainerDef* Rival = Settings->Find(TEXT("Rival"));
	TestTrue(TEXT("The rival is a trainer and leads with its own creature"), Rival && Rival->bLeadsWithRivalCreature && Rival->RewardXp > 0);
	TestTrue(TEXT("There is a test trainer with a team"), Settings->Find(TEXT("Test")) && Settings->Find(TEXT("Test"))->Team.Num() >= 2);
	TestTrue(TEXT("No trainer has no name"), Settings->Find(NAME_None) == nullptr);
	TestEqual(TEXT("A name over an NPC is turned to the camera that looks down at it"), APTNpcActor::LabelRotation(FRotator(-52.0, 0.0, 0.0)), FRotator(52.0, 180.0, 0.0));
	TestEqual(TEXT("A beaten trainer's line is the node 'after'"), PTTrainerBattle::AfterNode, FName(TEXT("after")));
	TestTrue(TEXT("A conversation may ask for a fight"), PTDialogue::KnownActions().Contains(FName(TEXT("Battle"))));

	// A broken list is caught.
	UPTTrainerSettings* Broken = NewObject<UPTTrainerSettings>();
	FPTTrainerDef Bad;
	Bad.Id = TEXT("Bad");
	Bad.Level = 0;
	Bad.RewardItemId = 999;
	Bad.RewardItemCount = 1;
	Broken->Trainers.Add(Bad);
	Bad.Team = { 5 };
	Broken->Trainers.Add(Bad);
	const TArray<FString> Found = Broken->Validate([](const FString&) { return false; }, [](int32) { return false; }, [](int32) { return false; });
	const auto Has = [&Found](const TCHAR* Part) { return Found.ContainsByPredicate([Part](const FString& Line) { return Line.Contains(Part); }); };
	TestTrue(TEXT("An id used twice"), Has(TEXT("twice")));
	TestTrue(TEXT("A missing name"), Has(TEXT("no text")));
	TestTrue(TEXT("A level below 1"), Has(TEXT("level 0")));
	TestTrue(TEXT("An empty team"), Has(TEXT("nobody in its team")));
	TestTrue(TEXT("A species that does not exist"), Has(TEXT("species 5 does not exist")));
	TestTrue(TEXT("An item that does not exist"), Has(TEXT("item 999")));

	// What the player reads.
	FText Title;
	FText Body;
	APTPlayerController::MakeTrainerNotice(static_cast<uint8>(EPTTrainerNotice::Won), TEXT("Rival"), 120, 0, Title, Body);
	TestTrue(TEXT("The win says how much experience it paid"), Body.ToString().Contains(TEXT("120")));
	TestFalse(TEXT("...under the trainer's name"), Title.IsEmpty());
	FText GiftBody;
	APTPlayerController::MakeTrainerNotice(static_cast<uint8>(EPTTrainerNotice::Won), TEXT("Rival"), 120, 1, Title, GiftBody);
	TestFalse(TEXT("A win with a gift reads differently"), GiftBody.EqualTo(Body));
	for (const EPTTrainerNotice Notice : { EPTTrainerNotice::Started, EPTTrainerNotice::Lost, EPTTrainerNotice::AlreadyBeaten, EPTTrainerNotice::NoCreature })
	{
		APTPlayerController::MakeTrainerNotice(static_cast<uint8>(Notice), TEXT("Rival"), 0, 0, Title, Body);
		TestFalse(*FString::Printf(TEXT("Notice %d has a text"), static_cast<int32>(Notice)), Body.IsEmpty() || Body.ToString().Contains(TEXT("MISSING")));
	}
	return true;
}

#endif
