// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGE_Layer_PartnerTrainerLevel.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "Creatures/PTBallFx.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTPartnerAIController.h"
#include "Creatures/PTPartnerFollow.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTPartnerTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;
}

/**
 * M2 S5 (Vol. 2 ch. 6.2): the follow decision. Hysteresis (start 350, stop 180), no repath unless the trainer moved,
 * a rescue teleport when far or stuck.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerFollowDecideTest, "PT.Gameplay.Partner.FollowDecide", PTPartnerTest::Flags)

bool FPTPartnerFollowDecideTest::RunTest(const FString& Parameters)
{
	FPTFollowRules Rules;
	Rules.StartDistance = 350.f;
	Rules.StopDistance = 180.f;
	Rules.RepathDistance = 100.f;
	Rules.TeleportDistance = 2500.f;
	Rules.StuckSeconds = 3.f;
	using PTPartnerFollow::Decide;

	TestEqual(TEXT("Idle and close: nothing"), Decide(300.f, 0.f, 0.f, false, Rules), EPTFollowAction::None);
	TestEqual(TEXT("Idle, the trainer walks off: move"), Decide(360.f, 0.f, 0.f, false, Rules), EPTFollowAction::Move);
	TestEqual(TEXT("Walking between the thresholds: keep going (hysteresis)"), Decide(250.f, 20.f, 0.f, true, Rules), EPTFollowAction::None);
	TestEqual(TEXT("Walking, close enough: stop"), Decide(170.f, 0.f, 0.f, true, Rules), EPTFollowAction::Stop);
	TestEqual(TEXT("Stopped at 250 doesn't start again (no jitter)"), Decide(250.f, 0.f, 0.f, false, Rules), EPTFollowAction::None);
	TestEqual(TEXT("Walking, the trainer moved far from the goal: repath"), Decide(600.f, 150.f, 0.f, true, Rules), EPTFollowAction::Move);
	TestEqual(TEXT("Walking, the trainer barely moved: no repath"), Decide(600.f, 50.f, 0.f, true, Rules), EPTFollowAction::None);
	TestEqual(TEXT("Too far: rescue teleport"), Decide(2600.f, 0.f, 0.f, false, Rules), EPTFollowAction::Teleport);
	TestEqual(TEXT("Stuck while walking: rescue teleport"), Decide(800.f, 0.f, 3.5f, true, Rules), EPTFollowAction::Teleport);
	return true;
}

/** M2 S5 (book 6.1, ch. 12.2): who can be released. A conscious record, a living trainer, no partner out, level enough. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerReleaseCheckTest, "PT.Gameplay.Partner.ReleaseCheck", PTPartnerTest::Flags)

bool FPTPartnerReleaseCheckTest::RunTest(const FString& Parameters)
{
	FPTCreatureInstance Record;
	Record.InstanceId = FGuid::NewGuid();
	Record.SpeciesId = 6;
	Record.CurrentHP = 50.f;
	using PTPartner::CheckRelease;

	TestEqual(TEXT("All good"), CheckRelease(true, false, false, &Record, 30, 30), EPTReleaseCheck::Ok);
	TestEqual(TEXT("No trainer body"), CheckRelease(false, false, false, &Record, 1, 30), EPTReleaseCheck::NoTrainer);
	TestEqual(TEXT("A dead trainer can't release"), CheckRelease(true, true, false, &Record, 1, 30), EPTReleaseCheck::TrainerDead);
	TestEqual(TEXT("One partner at a time"), CheckRelease(true, false, true, &Record, 1, 30), EPTReleaseCheck::AlreadyOut);
	TestEqual(TEXT("No record"), CheckRelease(true, false, false, nullptr, 1, 30), EPTReleaseCheck::NoConsciousCreature);
	TestEqual(TEXT("Below the species' minimum level (a traded Creature006)"), CheckRelease(true, false, false, &Record, 30, 8), EPTReleaseCheck::LevelTooLow);
	Record.CurrentHP = 0.f;
	TestEqual(TEXT("A fainted record stays in its ball until healed"), CheckRelease(true, false, false, &Record, 1, 30), EPTReleaseCheck::NoConsciousCreature);
	return true;
}

/** M2 S5 (F6): the partner's trainer-level layer scales the creature's own attributes, offense and mana included. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerLevelLayerTest, "PT.Gameplay.Partner.LevelLayer", PTPartnerTest::Flags)

bool FPTPartnerLevelLayerTest::RunTest(const FString& Parameters)
{
	const TArray<FGameplayAttribute>& Scaled = UPTGE_Layer_PartnerTrainerLevel::GetScaledAttributes();
	TestTrue(TEXT("MaxHealth"), Scaled.Contains(UPTVitalSet::GetMaxHealthAttribute()));
	TestTrue(TEXT("MaxMana (creatures have mana)"), Scaled.Contains(UPTManaSet::GetMaxManaAttribute()));
	TestTrue(TEXT("Attack and SpAttack (creatures fight)"), Scaled.Contains(UPTOffenseSet::GetAttackAttribute()) && Scaled.Contains(UPTOffenseSet::GetSpAttackAttribute()));
	TestFalse(TEXT("Never the current Health"), Scaled.Contains(UPTVitalSet::GetHealthAttribute()));
	const UPTGE_Layer_PartnerTrainerLevel* Layer = GetDefault<UPTGE_Layer_PartnerTrainerLevel>();
	TestEqual(TEXT("One modifier per scaled attribute"), Layer->Modifiers.Num(), Scaled.Num());
	TestTrue(TEXT("The trainer-level layer of F6"), Layer->GetLayer() == EPTAttributeLayer::TrainerLevel);
	return true;
}

/** equipe.md §2: a swap waits for the cooldown, except right after the partner fainted. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerSwapRuleTest, "PT.Gameplay.Partner.SwapRule",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTPartnerSwapRuleTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The first swap of a session"), PTPartner::CanSwap(10.0, -1.0e9, 5.f, false));
	TestFalse(TEXT("2 s after a swap, 5 s cooldown: not yet"), PTPartner::CanSwap(12.0, 10.0, 5.f, false));
	TestTrue(TEXT("5 s after: yes"), PTPartner::CanSwap(15.0, 10.0, 5.f, false));
	TestTrue(TEXT("The partner fainted since: at once"), PTPartner::CanSwap(11.0, 10.0, 5.f, true));
	return true;
}

/** Night block 4: it hurries back when far, and never stays far for long unless it went for its trainer's target. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerCatchUpTest, "PT.Gameplay.Partner.CatchUp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTPartnerCatchUpTest::RunTest(const FString& Parameters)
{
	FPTFollowRules Rules;
	TestEqual(TEXT("Near: its own speed"), PTPartnerFollow::SpeedScaleFor(400.f, Rules), 1.f);
	TestEqual(TEXT("Far: it hurries"), PTPartnerFollow::SpeedScaleFor(900.f, Rules), Rules.CatchUpSpeedScale);
	TestFalse(TEXT("Far for a moment: no teleport yet"), PTPartnerFollow::IsOffscreenTooLong(1.f, false, Rules));
	TestTrue(TEXT("Far for long: teleport"), PTPartnerFollow::IsOffscreenTooLong(Rules.OffscreenSeconds, false, Rules));
	TestFalse(TEXT("Gone for its trainer's target: allowed"), PTPartnerFollow::IsOffscreenTooLong(10.f, true, Rules));
	return true;
}

/** Night block 7: the throw starts in the hand, ends on the spot and peaks ArcHeight above the middle. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerBallArcTest, "PT.Gameplay.Partner.BallArc", PTPartnerTest::Flags)

bool FPTPartnerBallArcTest::RunTest(const FString& Parameters)
{
	const FVector Hand(0.f, 0.f, 100.f);
	const FVector Spot(200.f, 0.f, 0.f);
	TestEqual(TEXT("Starts in the hand"), PTBallFx::ArcPoint(Hand, Spot, 120.f, 0.f), Hand);
	TestEqual(TEXT("Ends on the spot"), PTBallFx::ArcPoint(Hand, Spot, 120.f, 1.f), Spot);
	TestEqual(TEXT("Peaks above the middle"), PTBallFx::ArcPoint(Hand, Spot, 120.f, 0.5f), FVector(100.f, 0.f, 170.f));
	TestEqual(TEXT("Clamped past the end"), PTBallFx::ArcPoint(Hand, Spot, 120.f, 2.f), Spot);
	TestEqual(TEXT("The pulse starts at 0"), PTBallFx::Pulse(0.f), 0.f);
	TestEqual(TEXT("The pulse peaks in the middle"), PTBallFx::Pulse(0.5f), 1.f);
	TestTrue(TEXT("The pulse ends at 0"), FMath::IsNearlyZero(PTBallFx::Pulse(1.f), 1.e-4f));
	return true;
}

/** ADR-025 section 2: the partner keeps using its Attack on the engaged target, and only then. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerAutoAttackTest, "PT.Gameplay.Partner.AutoAttack", PTPartnerTest::Flags)

bool FPTPartnerAutoAttackTest::RunTest(const FString& Parameters)
{
	using C = APTPartnerAIController;
	TestTrue(TEXT("Engaged, selected, alive and ready: attack"), C::ShouldAutoAttack(true, false, true, true, false, false, true));
	TestFalse(TEXT("The setting is off"), C::ShouldAutoAttack(false, false, true, true, false, false, true));
	TestFalse(TEXT("A commanded move is being carried out"), C::ShouldAutoAttack(true, true, true, true, false, false, true));
	TestFalse(TEXT("Nothing engaged"), C::ShouldAutoAttack(true, false, false, true, false, false, true));
	TestFalse(TEXT("The player selected something else"), C::ShouldAutoAttack(true, false, true, false, false, false, true));
	TestFalse(TEXT("The target fainted"), C::ShouldAutoAttack(true, false, true, true, true, false, true));
	TestFalse(TEXT("The partner fainted"), C::ShouldAutoAttack(true, false, true, true, false, true, true));
	TestFalse(TEXT("The Attack is cooling down"), C::ShouldAutoAttack(true, false, true, true, false, false, false));
	return true;
}

/** Vol. 2 ch. 6.3: a Stay order holds up to StayMaxDistance and ends beyond it; every notice has its own text key. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartnerStayTest, "PT.Gameplay.Partner.Stay", PTPartnerTest::Flags)

bool FPTPartnerStayTest::RunTest(const FString& Parameters)
{
	FPTFollowRules Rules;
	Rules.StayMaxDistance = 2500.f;
	TestFalse(TEXT("Beside the trainer: it stays"), PTPartnerFollow::StayEnds(100.f, Rules));
	TestFalse(TEXT("Past the follow's own start and catch-up distances: it still stays"), PTPartnerFollow::StayEnds(1500.f, Rules));
	TestFalse(TEXT("At the limit: it stays"), PTPartnerFollow::StayEnds(2500.f, Rules));
	TestTrue(TEXT("Beyond the limit: the order ends"), PTPartnerFollow::StayEnds(2501.f, Rules));
	TestEqual(TEXT("The rules read the setting"), PTPartnerFollow::GetRules().StayMaxDistance, GetDefault<UPTCreatureSettings>()->PartnerStayMaxDistance);
	TSet<FString> Keys;
	for (const EPTPartnerNotice Notice : { EPTPartnerNotice::LevelTooLow, EPTPartnerNotice::Fainted, EPTPartnerNotice::NoConsciousCreature,
		EPTPartnerNotice::SwapCooldown, EPTPartnerNotice::Staying, EPTPartnerNotice::Following, EPTPartnerNotice::NoPartnerOut })
	{
		Keys.Add(PTPartner::LexToString(Notice));
	}
	TestEqual(TEXT("Seven notices, seven text keys"), Keys.Num(), 7);
	// What the party bar shows for the creature that is out.
	using C = APTPartnerAIController;
	TestTrue(TEXT("Following: plain"), C::DescribeOrder(false, false) == EPTPartnerOrder::Follow);
	TestTrue(TEXT("Told to stay: staying"), C::DescribeOrder(true, false) == EPTPartnerOrder::Stay);
	TestTrue(TEXT("Engaged: attacking"), C::DescribeOrder(false, true) == EPTPartnerOrder::Attack);
	TestTrue(TEXT("Staying and commanded to attack: attacking"), C::DescribeOrder(true, true) == EPTPartnerOrder::Attack);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
