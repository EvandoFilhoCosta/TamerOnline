// Copyright TamerOnline. All Rights Reserved.

#include "Characters/PTCreatureCharacter.h"
#include "PTSelectable.h"
#include "Engine/World.h"
#include "Characters/PTTrainerCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "PTGameplayTags.h"
#include "Spawning/PTSpawnTable.h"
#include "Framework/PTPlayerController.h"
#include "World/PTBuildingActors.h"
#include "Targeting/PTTargetableComponent.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "Targeting/PTSelectionRing.h"
#include "Targeting/PTFocusComponent.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tests/PTTestWorld.h"
#include "AbilitySystemComponent.h"
#include "Creatures/PTCreatureVariants.h"
#include "Creatures/PTCreatureSettings.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTTargetingTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;
}

/** M2 S4: a spawn table fills every MinAlive first (the most missing first), then rolls by weight, up to MaxAlive. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSpawnTablePickTest, "PT.Gameplay.SpawnTable.Pick", PTTargetingTest::Flags)

bool FPTSpawnTablePickTest::RunTest(const FString& Parameters)
{
	UPTSpawnTable* Table = NewObject<UPTSpawnTable>(GetTransientPackage());
	Table->Entries = { FPTSpawnEntry{ 6, 1.f, 3 }, FPTSpawnEntry{ 4, 0.f, 1 }, FPTSpawnEntry{ 5, 0.f, 1 } };
	Table->MaxAlive = 5;
	FRandomStream Stream(1234);

	TMap<int32, int32> Alive;
	int32 Total = 0;
	TArray<int32> Order;
	for (int32 Step = 0; Step < 6; ++Step)
	{
		const int32 Species = PTSpawn::PickNext(*Table, Alive, Total, Stream);
		if (Species == 0)
		{
			break;
		}
		Order.Add(Species);
		++Alive.FindOrAdd(Species);
		++Total;
	}
	TestEqual(TEXT("Five spawns, then the table is full"), Order.Num(), 5);
	TestEqual(TEXT("The most missing minimum first (species 6 needs 3)"), Order.IsEmpty() ? 0 : Order[0], 6);
	TestEqual(TEXT("Species 6: 3 alive"), Alive.FindRef(6), 3);
	TestEqual(TEXT("Species 4: 1 alive"), Alive.FindRef(4), 1);
	TestEqual(TEXT("Species 5: 1 alive"), Alive.FindRef(5), 1);

	// Minimums met and room left: only weighted entries are rolled.
	Table->MaxAlive = 8;
	for (int32 Roll = 0; Roll < 20; ++Roll)
	{
		const int32 Species = PTSpawn::PickNext(*Table, Alive, Total, Stream);
		if (Species != 6)
		{
			AddError(FString::Printf(TEXT("Rolled species %d; only species 6 has weight"), Species));
			break;
		}
	}
	// A fainted Creature004: its minimum comes back first.
	Alive.FindOrAdd(4) = 0;
	TestEqual(TEXT("A missing minimum wins over the roll"), PTSpawn::PickNext(*Table, Alive, Total - 1, Stream), 4);
	return true;
}

/** ADR-019: a Leader is rolled per spawn, never above the zone's cap, never with no chance. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSpawnLeaderRollTest, "PT.Gameplay.SpawnTable.LeaderRoll", PTTargetingTest::Flags)

bool FPTSpawnLeaderRollTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(42);
	int32 Leaders = 0;
	for (int32 Roll = 0; Roll < 1000; ++Roll)
	{
		TestFalse(TEXT("No chance: never"), PTSpawn::RollLeader(0.f, 0, 1, Stream));
		TestFalse(TEXT("The cap reached: never"), PTSpawn::RollLeader(1.f, 1, 1, Stream));
		TestTrue(TEXT("Certain and under the cap: always"), PTSpawn::RollLeader(1.f, 0, 1, Stream));
		Leaders += PTSpawn::RollLeader(0.3f, 0, 1, Stream) ? 1 : 0;
	}
	TestTrue(*FString::Printf(TEXT("A 30 %% chance lands near 300 of 1000 (%d)"), Leaders), Leaders > 240 && Leaders < 360);

	// Variants by kill count (Vol. 2 ch. 9): the mini-boss of a species and the Shadow captain of the zone.
	UPTSpawnTable* Counted = NewObject<UPTSpawnTable>(GetTransientPackage());
	TestTrue(TEXT("Counts off (0): never"), PTSpawn::PickCountVariant(*Counted, 999, 999, false, false) == EPTCreatureVariant::Normal);
	Counted->MiniBossKills = 3;
	Counted->CaptainShadowKills = 6;
	TestTrue(TEXT("Two of the species: not yet"), PTSpawn::PickCountVariant(*Counted, 2, 2, false, false) == EPTCreatureVariant::Normal);
	TestTrue(TEXT("Three of the species: its mini-boss"), PTSpawn::PickCountVariant(*Counted, 3, 4, false, false) == EPTCreatureVariant::MiniBoss);
	TestTrue(TEXT("One mini-boss at a time"), PTSpawn::PickCountVariant(*Counted, 3, 4, true, false) == EPTCreatureVariant::Normal);
	TestTrue(TEXT("Six in the zone: the Shadow captain, before the mini-boss"), PTSpawn::PickCountVariant(*Counted, 3, 6, false, false) == EPTCreatureVariant::CaptainShadow);
	TestTrue(TEXT("One captain at a time: the mini-boss then"), PTSpawn::PickCountVariant(*Counted, 3, 6, false, true) == EPTCreatureVariant::MiniBoss);
	TestTrue(TEXT("They are never caught, a Leader is"), !PTCreatureVariants::IsCapturable(EPTCreatureVariant::MiniBoss)
		&& !PTCreatureVariants::IsCapturable(EPTCreatureVariant::CaptainShadow) && PTCreatureVariants::IsCapturable(EPTCreatureVariant::Leader));
	TestTrue(TEXT("Every variant above Normal attacks on sight; a partner never does"),
		PTCreatureVariants::GetTemperament(EPTCreatureVariant::MiniBoss, false) == EPTTemperament::Aggressive
		&& PTCreatureVariants::GetTemperament(EPTCreatureVariant::CaptainShadow, false) == EPTTemperament::Aggressive
		&& PTCreatureVariants::GetTemperament(EPTCreatureVariant::CaptainShadow, true) == EPTTemperament::Passive);
	float Health = 0.f;
	float Offense = 0.f;
	TestTrue(TEXT("The captain is stronger than the mini-boss, which is stronger than the Leader"),
		PTCreatureVariants::GetMultipliers(EPTCreatureVariant::CaptainShadow, Health, Offense) && Health >= GetDefault<UPTCreatureSettings>()->MiniBossHealthMultiplier
		&& GetDefault<UPTCreatureSettings>()->MiniBossHealthMultiplier >= GetDefault<UPTCreatureSettings>()->LeaderHealthMultiplier);
	TestFalse(TEXT("A normal creature has no variant layer"), PTCreatureVariants::GetMultipliers(EPTCreatureVariant::Normal, Health, Offense));
	{
		// Shiny (balanceamento.md): very hard to defeat in the wild, a small edge once it is someone's.
		const UPTCreatureSettings* ShinySettings = GetDefault<UPTCreatureSettings>();
		float H = 0.f;
		float O = 0.f;
		TestFalse(TEXT("A common creature that is not shiny has nothing to multiply"), PTCreatureVariants::GetLayerMultipliers(EPTCreatureVariant::Normal, false, false, H, O));
		TestTrue(TEXT("A wild shiny has its own layer"), PTCreatureVariants::GetLayerMultipliers(EPTCreatureVariant::Normal, true, false, H, O));
		TestEqual(TEXT("...with the wild shiny's health"), H, ShinySettings->ShinyWildHealthMultiplier);
		TestEqual(TEXT("...and offense"), O, ShinySettings->ShinyWildOffenseMultiplier);
		TestTrue(TEXT("A wild shiny is much stronger than a common one"), H >= 3.f && O >= 1.5f);
		TestTrue(TEXT("A shiny Leader multiplies both"), PTCreatureVariants::GetLayerMultipliers(EPTCreatureVariant::Leader, true, false, H, O)
			&& FMath::IsNearlyEqual(H, ShinySettings->LeaderHealthMultiplier * ShinySettings->ShinyWildHealthMultiplier)
			&& FMath::IsNearlyEqual(O, ShinySettings->LeaderOffenseMultiplier * ShinySettings->ShinyWildOffenseMultiplier));
		TestTrue(TEXT("A caught shiny keeps an edge"), PTCreatureVariants::GetLayerMultipliers(EPTCreatureVariant::Normal, true, true, H, O)
			&& H > 1.f && H < ShinySettings->ShinyWildHealthMultiplier && O >= 1.f && O < ShinySettings->ShinyWildOffenseMultiplier);
		TestFalse(TEXT("A caught creature that is not shiny has none, whatever it was in the wild"),
			PTCreatureVariants::GetLayerMultipliers(EPTCreatureVariant::MiniBoss, false, true, H, O));
	}

	// Nothing is selected by walking near it: only an attack command picks the focused creature, and only without a pointer.
	using S = UPTTargetSelectionComponent;
	TestTrue(TEXT("Gamepad or touch, nothing selected, a creature in front: the command picks it"), S::ShouldPickFocused(false, false, true));
	TestFalse(TEXT("With a mouse the player clicks"), S::ShouldPickFocused(true, false, true));
	TestFalse(TEXT("A living selection is kept"), S::ShouldPickFocused(false, true, true));
	TestFalse(TEXT("Nothing in front: nothing"), S::ShouldPickFocused(false, false, false));

	// The ring of a target the partner attacks by itself beats: back to its own size once per beat, never smaller.
	TestEqual(TEXT("A beat starts at the ring's own size"), APTSelectionRing::PulseScale(0.f, 2.f, 0.2f), 1.f, 0.001f);
	TestEqual(TEXT("...peaks in its middle"), APTSelectionRing::PulseScale(0.25f, 2.f, 0.2f), 1.2f, 0.001f);
	TestEqual(TEXT("...and is back at its end"), APTSelectionRing::PulseScale(0.5f, 2.f, 0.2f), 1.f, 0.001f);
	TestTrue(TEXT("Never smaller than the ring"), APTSelectionRing::PulseScale(0.37f, 2.f, 0.2f) >= 1.f);

	// The cursor of the UI pack for what the mouse is over.
	using F = UPTFocusComponent;
	TestTrue(TEXT("Over nothing: the arrow"), F::PickCursor(false, true, false, false, false, true) == EPTCursor::Default);
	TestTrue(TEXT("Over a hostile creature with a creature out: the sword"), F::PickCursor(true, true, false, false, false, false) == EPTCursor::Attack);
	TestTrue(TEXT("...with none out: blocked (the trainer never attacks)"), F::PickCursor(true, false, false, false, false, false) == EPTCursor::Blocked);
	TestTrue(TEXT("Over someone to talk to: talk"), F::PickCursor(false, false, true, true, false, true) == EPTCursor::Talk);
	TestTrue(TEXT("Over a fainted body with a ball: the ball"), F::PickCursor(false, false, true, false, true, true) == EPTCursor::Capture);
	TestTrue(TEXT("...with no ball: the hand (loot)"), F::PickCursor(false, false, true, false, true, false) == EPTCursor::Take);
	using C = APTPlayerController;
	TestTrue(TEXT("The ball key aims with the mouse"), C::ShouldAimBall(true, false, true));
	TestFalse(TEXT("...throws at once on the gamepad"), C::ShouldAimBall(true, true, true));
	TestFalse(TEXT("...and when there is no cursor (touch) or the option is off"), C::ShouldAimBall(true, false, false) || C::ShouldAimBall(false, false, true));
	TestTrue(TEXT("Aiming: a click on a fainted body in reach throws"), C::ResolveAimClick(true, false, 800.f, 1200.f) == C::EAimClick::Throw);
	TestTrue(TEXT("...on one too far says so"), C::ResolveAimClick(true, false, 1500.f, 1200.f) == C::EAimClick::TooFar);
	TestTrue(TEXT("...on the ground, a living creature or a body with a ball on it only puts the ball away"),
		C::ResolveAimClick(false, false, 100.f, 1200.f) == C::EAimClick::Cancel && C::ResolveAimClick(true, true, 100.f, 1200.f) == C::EAimClick::Cancel);
	TestTrue(TEXT("A door opens for a character near it"), APTAutoDoor::ShouldOpen(150.f, 280.f));
	TestFalse(TEXT("...stays shut for one far away, and when its distance is 0"), APTAutoDoor::ShouldOpen(600.f, 280.f) || APTAutoDoor::ShouldOpen(10.f, 0.f));
	TestTrue(TEXT("A roof hides for a player inside the footprint"), APTRoofActor::IsInside(FVector(100.0, -200.0, 90.0), FVector(0.0, 0.0, 320.0), FVector2D(480.0, 350.0)));
	TestFalse(TEXT("...not for one outside the door"), APTRoofActor::IsInside(FVector(0.0, 400.0, 90.0), FVector(0.0, 0.0, 320.0), FVector2D(480.0, 350.0)));
	TestTrue(TEXT("The conversation box closes once the trainer walked away"), C::ShouldCloseDialogue(300.f, 250.f));
	TestFalse(TEXT("...not for a step"), C::ShouldCloseDialogue(60.f, 250.f));
	TestFalse(TEXT("...and never when the distance is 0 (off)"), C::ShouldCloseDialogue(9000.f, 0.f));
	TestTrue(TEXT("Over a chest: the hand"), F::PickCursor(false, true, true, false, false, true) == EPTCursor::Take);
	// The focus ring: what a command would pick, without a pointer, unless it is already selected.
	AActor* RingA = GetMutableDefault<AActor>();
	TestTrue(TEXT("Gamepad, a creature in front, nothing selected: the focus ring marks it"), S::PickFocusRingTarget(false, RingA, nullptr) == RingA);
	TestTrue(TEXT("Already selected: the selection's ring is enough"), S::PickFocusRingTarget(false, RingA, RingA) == nullptr);
	TestTrue(TEXT("With a mouse: no focus ring"), S::PickFocusRingTarget(true, RingA, nullptr) == nullptr);

	// PTSpawnCreature twice: the second one stands beside the first, never on it.
	const FVector Trainer(0.f, 0.f, 0.f);
	const FVector Front(300.f, 0.f, 0.f);
	TestTrue(TEXT("A free spot is used as it is"), PTSpawn::FindFreeSpot(Front, Trainer, {}, 140.f).Equals(Front));
	const FVector Second = PTSpawn::FindFreeSpot(Front, Trainer, { Front }, 140.f);
	TestTrue(TEXT("A taken spot: the next one is at least the gap away"), FVector::Dist2D(Second, Front) >= 140.f);
	TestEqual(TEXT("...and at the same distance from the trainer"), static_cast<float>(FVector::Dist2D(Second, Trainer)), 300.f, 0.5f);
	const FVector Third = PTSpawn::FindFreeSpot(Front, Trainer, { Front, Second }, 140.f);
	TestTrue(TEXT("A third one clears both"), FVector::Dist2D(Third, Front) >= 140.f && FVector::Dist2D(Third, Second) >= 140.f);
	TestEqual(TEXT("PTListTeam says whose team it is"), APTPlayerController::DescribeTeamHeader(TEXT("Ana"), 2), FString(TEXT("Team of Ana: 2 creature(s)")));

	// A zone with no player near goes to sleep after its delay, and wakes with the first one back (book 8.1).
	float Clock = 0.f;
	TestTrue(TEXT("A player near: nothing changes"), PTSpawn::UpdateSleep(true, false, 3.f, Clock) == PTSpawn::EZoneChange::None);
	TestTrue(TEXT("One second alone: still awake"), PTSpawn::UpdateSleep(false, false, 3.f, Clock) == PTSpawn::EZoneChange::None);
	TestTrue(TEXT("Two seconds alone: still awake"), PTSpawn::UpdateSleep(false, false, 3.f, Clock) == PTSpawn::EZoneChange::None);
	TestTrue(TEXT("The delay alone: it sleeps (its creatures are removed)"), PTSpawn::UpdateSleep(false, false, 3.f, Clock) == PTSpawn::EZoneChange::Sleep);
	TestTrue(TEXT("Asleep and alone: it sleeps only once"), PTSpawn::UpdateSleep(false, true, 3.f, Clock) == PTSpawn::EZoneChange::None);
	TestTrue(TEXT("A player comes back: it wakes (and fills up)"), PTSpawn::UpdateSleep(true, true, 3.f, Clock) == PTSpawn::EZoneChange::Wake);
	TestEqual(TEXT("...and its clock starts again"), Clock, 0.f);
	TestTrue(TEXT("A player who leaves and comes back in time resets the clock"), PTSpawn::UpdateSleep(false, false, 3.f, Clock) == PTSpawn::EZoneChange::None
		&& PTSpawn::UpdateSleep(true, false, 3.f, Clock) == PTSpawn::EZoneChange::None && Clock == 0.f);
	return true;
}

/**
 * M2 S4 (ADR-013): who a trainer can select, and selecting never provokes. Alive, within range, UPTHostility::CanTarget;
 * the creature only turns (cosmetic), it gets no State.InCombat.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTargetingSelectRulesTest, "PT.Gameplay.Targeting.SelectRules", PTTargetingTest::Flags)

bool FPTTargetingSelectRulesTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	APTTrainerCharacter* Trainer = TestWorld.World->SpawnActor<APTTrainerCharacter>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
	APTCreatureCharacter* Creature = TestWorld.World->SpawnActor<APTCreatureCharacter>(FVector(500.f, 0.f, 100.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Trainer"), Trainer) || !TestNotNull(TEXT("Creature"), Creature))
	{
		return false;
	}
	constexpr float Range = 2500.f;
	TestEqual(TEXT("A wild creature in range: ok"), PTTargeting::CheckSelect(Trainer, Creature, Range), EPTSelectCheck::Ok);
	TestEqual(TEXT("Nothing: missing"), PTTargeting::CheckSelect(Trainer, nullptr, Range), EPTSelectCheck::Missing);
	TestEqual(TEXT("Too far"), PTTargeting::CheckSelect(Trainer, Creature, 300.f), EPTSelectCheck::OutOfRange);
	TestEqual(TEXT("A body can't choose itself"), PTTargeting::CheckSelect(Creature, Creature, Range), EPTSelectCheck::NotTargetable);

	// Selecting never provokes: the creature turns, nothing else.
	Creature->FaceToward(Trainer);
	TestWorld.TickWorld(0.5f);
	TestFalse(TEXT("Selected and faced: not in combat"), UPTCombatLibrary::IsInCombat(Creature));

	UAbilitySystemComponent* ASC = Creature->GetAbilitySystemComponent();
	ASC->AddLooseGameplayTag(PTTags::State_Dead);
	TestEqual(TEXT("A fainted creature can't be selected"), PTTargeting::CheckSelect(Trainer, Creature, Range), EPTSelectCheck::Dead);
	return true;
}

/**
 * ADR-013 (2026-10-02 update): the hovered creature's rim is CPD Highlight on its mesh (index 1), switched locally,
 * without touching Vitality (index 0).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTargetingHoverHighlightTest, "PT.Gameplay.Targeting.HoverHighlight", PTTargetingTest::Flags)

bool FPTTargetingHoverHighlightTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	APTCreatureCharacter* Creature = TestWorld.World->SpawnActor<APTCreatureCharacter>();
	UPTTargetableComponent* Targetable = Creature ? Creature->FindComponentByClass<UPTTargetableComponent>() : nullptr;
	if (!TestNotNull(TEXT("A creature with a targetable component"), Targetable))
	{
		return false;
	}
	USkeletalMeshComponent* Mesh = Creature->GetMesh();
	Mesh->SetCustomPrimitiveDataFloat(PTCreatureVisuals::VitalityCpdIndex, 0.5f);
	auto Value = [Mesh](int32 Index)
	{
		const TArray<float>& Data = Mesh->GetCustomPrimitiveData().Data;
		return Data.IsValidIndex(Index) ? Data[Index] : 0.f;
	};
	TestEqual(TEXT("Unlit at first"), Value(PTCreatureVisuals::HighlightCpdIndex), 0.f);
	Targetable->SetFocusHighlight(true);
	TestEqual(TEXT("Hovered: CPD Highlight = 1"), Value(PTCreatureVisuals::HighlightCpdIndex), 1.f);
	TestEqual(TEXT("Vitality untouched"), Value(PTCreatureVisuals::VitalityCpdIndex), 0.5f);
	Targetable->SetFocusHighlight(false);
	TestEqual(TEXT("Unlit again"), Value(PTCreatureVisuals::HighlightCpdIndex), 0.f);
	return true;
}

/**
 * The night block 3 check: LMB/RMB pick a creature through the cursor trace (ECC_Visibility, PTClickToMoveComponent and
 * UPTFocusComponent). A trace from the camera side down onto a creature must hit that creature, not pass through it.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTargetingCursorHitsCreatureTest, "PT.Gameplay.Targeting.CursorHitsCreature", PTTargetingTest::Flags)

bool FPTTargetingCursorHitsCreatureTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	const FVector Where(0.f, 0.f, 200.f);
	APTCreatureCharacter* Creature = TestWorld.World->SpawnActor<APTCreatureCharacter>(Where, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("A creature"), Creature))
	{
		return false;
	}
	// The gameplay camera looks down at -52 degrees: come from above and to the side, aimed at the body's center.
	const FVector From = Where + FVector(-1000.f, 0.f, 1300.f);
	FHitResult Hit;
	const bool bHit = TestWorld.World->LineTraceSingleByChannel(Hit, From, Where, ECC_Visibility);
	TestTrue(TEXT("The cursor trace hits something"), bHit);
	TestTrue(*FString::Printf(TEXT("It hits the creature (got %s)"), *GetNameSafe(Hit.GetActor())), Hit.GetActor() == Creature);
	const IPTSelectable* Selectable = Cast<IPTSelectable>(Hit.GetActor());
	TestTrue(TEXT("The hit actor is selectable (LMB selects it)"), Selectable && Selectable->IsSelectable());
	return true;
}

/** Hotfix 2026-10-05: a selection is kept only while the target is alive, hostile, near and relevant; combat facing. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTargetingKeepSelectionTest, "PT.Gameplay.Targeting.KeepSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTTargetingKeepSelectionTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Alive, near, hostile, relevant: kept"), PTTargeting::ShouldKeepSelection(EPTSelectCheck::Ok, true));
	TestFalse(TEXT("Beyond the keep range (about a screen): dropped"), PTTargeting::ShouldKeepSelection(EPTSelectCheck::OutOfRange, true));
	TestFalse(TEXT("No longer relevant to the selector: dropped"), PTTargeting::ShouldKeepSelection(EPTSelectCheck::Ok, false));
	TestFalse(TEXT("Fainted: dropped"), PTTargeting::ShouldKeepSelection(EPTSelectCheck::Dead, true));
	TestFalse(TEXT("Gone: dropped"), PTTargeting::ShouldKeepSelection(EPTSelectCheck::Missing, true));
	TestFalse(TEXT("No longer a legal target: dropped"), PTTargeting::ShouldKeepSelection(EPTSelectCheck::NotTargetable, true));

	// The keep range in the settings is about one screen, not 30 m, and never smaller than the select range.
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	TestTrue(TEXT("The keep range is at least the select range"), Settings->TargetKeepRangeFactor >= 1.f);
	TestTrue(TEXT("The keep range is under 20 m"), Settings->TargetSelectRange * Settings->TargetKeepRangeFactor <= 2000.f);

	// Combat facing: held while the target lives, dropped when it faints.
	FPTTestWorld TestWorld;
	APTCreatureCharacter* Attacker = TestWorld.World->SpawnActor<APTCreatureCharacter>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
	APTCreatureCharacter* Victim = TestWorld.World->SpawnActor<APTCreatureCharacter>(FVector(0.f, 500.f, 100.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Attacker"), Attacker) || !TestNotNull(TEXT("Victim"), Victim))
	{
		return false;
	}
	Attacker->SetCombatFacing(Victim);
	TestTrue(TEXT("The attacker faces its combat target"), Attacker->GetCombatFacing() == Victim);
	TestWorld.TickWorld(Settings->FaceSeconds + 1.f);
	TestTrue(TEXT("...for longer than the selection's short look"), Attacker->GetCombatFacing() == Victim);
	Victim->GetAbilitySystemComponent()->AddLooseGameplayTag(PTTags::State_Dead);
	TestWorld.TickWorld(Settings->TargetCheckInterval * 2.f + 0.2f);
	TestNull(TEXT("The target fainted: the facing is dropped"), Attacker->GetCombatFacing());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
