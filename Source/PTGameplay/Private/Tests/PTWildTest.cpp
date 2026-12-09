// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTWildAIController.h"
#include "Creatures/PTCreatureVariants.h"
#include "PTGameplayTags.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTWildEffectMovesTest, "PT.Gameplay.Wild.EffectMoves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTWildEffectMovesTest::RunTest(const FString& Parameters)
{
	using namespace PTWild;
	TestTrue(TEXT("A heal when it is hurt"), ShouldUseSelfMove(true, true, false, false));
	TestFalse(TEXT("...not when it is well"), ShouldUseSelfMove(true, false, false, false));
	TestTrue(TEXT("A buff when it has none"), ShouldUseSelfMove(false, false, true, false));
	TestFalse(TEXT("...not while one runs"), ShouldUseSelfMove(false, false, true, true));
	TestFalse(TEXT("A self move that does nothing is never used"), ShouldUseSelfMove(false, true, false, false));
	TestFalse(TEXT("A real attack is never wasted"), IsWastedEffectMove(40.f, 1.f, true, true, false, false));
	TestFalse(TEXT("A status move on a healthy target is worth it"), IsWastedEffectMove(1.f, 1.f, true, false, false, false));
	TestTrue(TEXT("...not on one that already sleeps"), IsWastedEffectMove(1.f, 1.f, true, true, false, false));
	TestTrue(TEXT("Growl on a target already weakened is wasted"), IsWastedEffectMove(1.f, 1.f, false, false, true, true));
	TestFalse(TEXT("A move with two effects goes while one is missing"), IsWastedEffectMove(1.f, 1.f, true, true, true, false));
	TestFalse(TEXT("A weak attack with no effect is just an attack"), IsWastedEffectMove(1.f, 1.f, false, false, false, false));
	return true;
}

/**
 * M2 S7 (Vol. 2 ch. 8.2): who a wild creature goes for. Only allowed targets (CanTarget: never a covered trainer),
 * within its temperament's radius and one floor; the partner before the trainer, then the nearest. Passive looks for
 * nobody on its own; the leash gives up far from home or after too long without a move.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTWildRulesTest, "PT.Gameplay.Wild.PickTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTWildRulesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Passive looks for nobody"), PTWild::ReactRadius(EPTTemperament::Passive, 1000.f), 0.f);
	TestEqual(TEXT("Aggressive"), PTWild::ReactRadius(EPTTemperament::Aggressive, 1000.f), 1000.f);

	// ADR-019: the variant decides, not the species.
	TestEqual(TEXT("A normal wild creature is Passive"), PTCreatureVariants::GetTemperament(EPTCreatureVariant::Normal, false), EPTTemperament::Passive);
	TestEqual(TEXT("A Leader is Aggressive"), PTCreatureVariants::GetTemperament(EPTCreatureVariant::Leader, false), EPTTemperament::Aggressive);
	TestEqual(TEXT("A partner never hunts"), PTCreatureVariants::GetTemperament(EPTCreatureVariant::Leader, true), EPTTemperament::Passive);
	TestTrue(TEXT("A Leader carries Variant.Leader"), PTCreatureVariants::GetTag(EPTCreatureVariant::Leader) == PTTags::Variant_Leader);
	TestFalse(TEXT("A normal one has no variant tag"), PTCreatureVariants::GetTag(EPTCreatureVariant::Normal).IsValid());

	// Block 4: the name over a Leader carries the String Table suffix; a normal one is just the species name.
	const FText Name = FText::AsCultureInvariant(TEXT("Creature006"));
	TestEqual(TEXT("A normal creature shows its species name"), PTCreatureVariants::FormatName(Name, EPTCreatureVariant::Normal).ToString(), FString(TEXT("Creature006")));
	TestEqual(TEXT("A Leader shows the suffix"), PTCreatureVariants::FormatName(Name, EPTCreatureVariant::Leader).ToString(), FString(TEXT("Creature006 (Leader)")));

	auto Make = [](float Distance, float Height, bool bCreature, bool bCanTarget)
	{
		FPTWildCandidate Candidate;
		Candidate.Distance = Distance;
		Candidate.HeightDelta = Height;
		Candidate.bIsCreature = bCreature;
		Candidate.bCanTarget = bCanTarget;
		return Candidate;
	};
	const TArray<FPTWildCandidate> TrainerAndPartner = { Make(200.f, 0.f, false, true), Make(500.f, 0.f, true, true) };
	TestEqual(TEXT("The partner before the (nearer) trainer"), PTWild::PickTarget(TrainerAndPartner, 1000.f, 250.f), 1);
	const TArray<FPTWildCandidate> CoveredTrainer = { Make(200.f, 0.f, false, false) };
	TestEqual(TEXT("A covered trainer is never chosen"), PTWild::PickTarget(CoveredTrainer, 1000.f, 250.f), INDEX_NONE);
	const TArray<FPTWildCandidate> TwoTrainers = { Make(800.f, 0.f, false, true), Make(300.f, 0.f, false, true) };
	TestEqual(TEXT("Then the nearest"), PTWild::PickTarget(TwoTrainers, 1000.f, 250.f), 1);
	const TArray<FPTWildCandidate> Upstairs = { Make(300.f, 300.f, false, true) };
	TestEqual(TEXT("A floor up doesn't exist for it"), PTWild::PickTarget(Upstairs, 1000.f, 250.f), INDEX_NONE);
	const TArray<FPTWildCandidate> Far = { Make(1200.f, 0.f, true, true) };
	TestEqual(TEXT("Outside the radius"), PTWild::PickTarget(Far, 1000.f, 250.f), INDEX_NONE);

	TestFalse(TEXT("Close to home, fighting: stay"), PTWild::ShouldLeash(800.f, 2.f, 1500.f, 12.f));
	TestTrue(TEXT("Too far from home: leash"), PTWild::ShouldLeash(1600.f, 2.f, 1500.f, 12.f));
	TestTrue(TEXT("Too long without a move: leash"), PTWild::ShouldLeash(300.f, 13.f, 1500.f, 12.f));
	// F03 and F10 (18/10): the rival's creature healed to full when the partner fainted (it went home and healed), and the
	// dungeon's boss walked off. An encounter creature (a trainer's team, a dungeon wave) never gives up nor heals.
	TestTrue(TEXT("Wild, too long without a move: gives up"), PTWild::ShouldGiveUp(false, 300.f, 13.f, 1500.f, 12.f));
	TestFalse(TEXT("Encounter, too long without a move: keeps fighting"), PTWild::ShouldGiveUp(true, 300.f, 13.f, 1500.f, 12.f));
	TestFalse(TEXT("Encounter, far from home: keeps fighting"), PTWild::ShouldGiveUp(true, 5000.f, 0.f, 1500.f, 12.f));
	TestFalse(TEXT("Wild, nobody left on that side: goes home"), PTWild::HoldsWithoutTarget(false, EPTWildSideTarget::None));
	TestTrue(TEXT("Wild, a fainted partner on its way back: holds"), PTWild::HoldsWithoutTarget(false, EPTWildSideTarget::Wait));
	TestTrue(TEXT("Encounter, the partner fainted and the trainer may not be hit: holds for the next one"), PTWild::HoldsWithoutTarget(true, EPTWildSideTarget::None));
	TestTrue(TEXT("Wild heals at home"), PTWild::HealsAtHome(false));
	TestFalse(TEXT("An encounter creature keeps its wounds"), PTWild::HealsAtHome(true));
	return true;
}

/** The hostility hotfix (2026-10-03): the partner first, the trainer when it is uncovered, home when the trainer is dead. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTWildSideTargetTest, "PT.Gameplay.Wild.SideTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTWildSideTargetTest::RunTest(const FString& Parameters)
{
	using PTWild::PickSideTarget;
	TestTrue(TEXT("A partner out: the partner (the covered trainer can't be chosen)"), PickSideTarget(true, false, true, true) == EPTWildSideTarget::Partner);
	TestTrue(TEXT("No partner: the trainer"), PickSideTarget(false, true, true, false) == EPTWildSideTarget::Trainer);
	TestTrue(TEXT("The partner was recalled or disappeared: the trainer"), PickSideTarget(false, true, true, false) == EPTWildSideTarget::Trainer);
	TestTrue(TEXT("The partner fainted and is still out: wait for it to go back"), PickSideTarget(false, false, true, true) == EPTWildSideTarget::Wait);
	TestTrue(TEXT("The trainer died: the fight is over"), PickSideTarget(false, false, false, false) == EPTWildSideTarget::None);
	TestTrue(TEXT("The trainer died with a fainted partner out: over too"), PickSideTarget(false, false, false, true) == EPTWildSideTarget::None);
	TestTrue(TEXT("The trainer is on another floor and uncovered: over"), PickSideTarget(false, false, true, false) == EPTWildSideTarget::None);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
