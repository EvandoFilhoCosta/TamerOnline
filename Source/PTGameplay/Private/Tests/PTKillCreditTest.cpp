// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTKillCredit.h"
#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTStatus.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTVitalSet.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Items/PTLootSubsystem.h"
#include "Creatures/PTCreatureVariants.h"
#include "Creatures/PTSpeciesData.h"
#include "Misc/AutomationTest.h"
#include "Abilities/PTCombatEffects.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTDefenseSet.h"
#include "PTTestWorld.h"
#include "Systems/PTRandomSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTKillCreditTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;
}

/** M4 (F10): damage is recorded per side and per group; the owner did the most, ties go to who hit first. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTKillCreditLedgerTest, "PT.Gameplay.Combat.KillCredit", PTKillCreditTest::Flags)

bool FPTKillCreditLedgerTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	const AActor* A = TestWorld.World->SpawnActor<AActor>();
	const AActor* B = TestWorld.World->SpawnActor<AActor>();
	const AActor* C = TestWorld.World->SpawnActor<AActor>();

	FPTContributionLedger Ledger;
	TestNull(TEXT("Nobody hit: no owner"), Ledger.GetOwner());
	Ledger.Add(A, 0, 30.f, 1.0);
	Ledger.Add(B, 0, 50.f, 2.0);
	Ledger.Add(A, 0, 15.f, 3.0);
	TestEqual(TEXT("A's damage adds up"), Ledger.GetDamage(A), 45.f);
	TestEqual(TEXT("The total"), Ledger.GetTotal(), 95.f);
	TestTrue(TEXT("B did the most: B owns it"), Ledger.GetOwner() == B);
	Ledger.Add(A, 0, 5.f, 4.0);
	TestTrue(TEXT("A tie (50 / 50): who hit first owns it"), Ledger.GetOwner() == A);
	Ledger.Add(nullptr, 0, 500.f, 5.0);
	Ledger.Add(C, 0, 0.f, 5.0);
	TestTrue(TEXT("World damage and zero damage claim nothing"), Ledger.GetOwner() == A && !Ledger.HasContributed(C));

	// A group counts together: C and B in party 7 beat A alone, and the top member of the group owns it.
	FPTContributionLedger Grouped;
	Grouped.Add(A, 0, 60.f, 1.0);
	Grouped.Add(B, 7, 40.f, 2.0);
	Grouped.Add(C, 7, 30.f, 3.0);
	TestTrue(TEXT("The group's 70 beats the 60: its top member owns it"), Grouped.GetOwner() == B);
	TestTrue(TEXT("The other member shares the claim"), Grouped.IsOwnerOrGroup(C));
	TestFalse(TEXT("The outsider doesn't"), Grouped.IsOwnerOrGroup(A));

	// The service: only attackers with a side are recorded (a plain actor has none, like a wild creature); Forget.
	UPTKillCreditSubsystem* Credit = UPTKillCreditSubsystem::Get(TestWorld.World);
	if (TestNotNull(TEXT("The kill credit service exists in a game world"), Credit))
	{
		Credit->Record(A, B, 25.f);
		TestNull(TEXT("An attacker without a side leaves no ledger"), Credit->FindLedger(A));
		TestNull(TEXT("...and no owner"), Credit->GetOwner(A));
		Credit->Forget(A);
	}
	return true;
}

/** M4 (F15): rolls that matter are the server's, reproducible from a seed and kept with their odds. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTRandomRollTest, "PT.Gameplay.Systems.RandomRolls", PTKillCreditTest::Flags)

bool FPTRandomRollTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Chance 0 never happens"), PTRandom::Succeeds(0.f, 0.f));
	TestTrue(TEXT("Chance 1 always happens"), PTRandom::Succeeds(1.f, 0.9999f));
	TestTrue(TEXT("A draw under the chance"), PTRandom::Succeeds(0.45f, 0.44f));
	TestFalse(TEXT("A draw over the chance"), PTRandom::Succeeds(0.45f, 0.46f));
	const float Weights[] = { 1.f, 0.f, 3.f };
	TestEqual(TEXT("The first quarter picks index 0"), PTRandom::PickIndex(Weights, 0.2f), 0);
	TestEqual(TEXT("The rest picks index 2 (a zero weight is never picked)"), PTRandom::PickIndex(Weights, 0.3f), 2);
	TestEqual(TEXT("The top of the range still picks a valid index"), PTRandom::PickIndex(Weights, 1.f), 2);
	const float None[] = { 0.f, -1.f };
	TestEqual(TEXT("No positive weight: nothing"), PTRandom::PickIndex(None, 0.5f), static_cast<int32>(INDEX_NONE));

	FPTTestWorld TestWorld;
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(TestWorld.World);
	if (!TestNotNull(TEXT("The random service exists in a game world"), Random))
	{
		return false;
	}
	Random->SetSeed(1234);
	TArray<int32> First;
	for (int32 Index = 0; Index < 20; ++Index)
	{
		First.Add(Random->RollRange(TEXT("Test.Range"), 1, 6, TEXT("unit test")));
	}
	Random->SetSeed(1234);
	bool bSame = true;
	bool bInRange = true;
	for (int32 Index = 0; Index < 20; ++Index)
	{
		const int32 Value = Random->RollRange(TEXT("Test.Range"), 1, 6, TEXT("unit test"));
		bSame &= Value == First[Index];
		bInRange &= Value >= 1 && Value <= 6;
	}
	TestTrue(TEXT("The same seed gives the same rolls"), bSame);
	TestTrue(TEXT("A range roll stays inside the range, ends included"), bInRange);
	TestFalse(TEXT("Chance 0 through the service"), Random->RollChance(TEXT("Test.Never"), 0.f, TEXT("unit test")));
	TestTrue(TEXT("Chance 1 through the service"), Random->RollChance(TEXT("Test.Always"), 1.f, TEXT("unit test")));
	const FPTRollRecord& Last = Random->GetRecentRolls().Last();
	TestTrue(TEXT("The roll is kept with its reason, subject, odds and result"),
		Last.Reason == TEXT("Test.Always") && Last.Subject == TEXT("unit test") && Last.Chance == 1.f && Last.bSuccess && Last.Value >= 0.f && Last.Value < 1.f);
	TestEqual(TEXT("42 rolls were kept"), Random->GetRecentRolls().Num(), 42);
	return true;
}

/** M4 (Vol. 2 ch. 10.3): the drop sheet rolled in order; a Leader's rows only for a Leader; money and items add up. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTLootRollTest, "PT.Gameplay.Items.LootRoll", PTKillCreditTest::Flags)

bool FPTLootRollTest::RunTest(const FString& Parameters)
{
	const auto Entry = [](int32 ItemId, float Chance, int32 Min, int32 Max, bool bLeaderOnly)
	{
		FPTDropEntry Made;
		Made.SpeciesId = 4;
		Made.ItemId = ItemId;
		Made.Chance = Chance;
		Made.Min = Min;
		Made.Max = Max;
		Made.bLeaderOnly = bLeaderOnly;
		return Made;
	};
	const TArray<FPTDropEntry> Sheet = { Entry(0, 1.f, 5, 12, false), Entry(50, 0.45f, 1, 2, false), Entry(1, 0.1f, 1, 1, false), Entry(50, 1.f, 2, 3, true) };
	int32 ChanceRolls = 0;
	// Everything that can drop does, at its maximum.
	const auto Always = [&ChanceRolls](const FPTDropEntry&) { ++ChanceRolls; return true; };
	const auto MaxCount = [](const FPTDropEntry& Made) { return Made.Max; };
	FPTLootResult Normal = PTLoot::Roll(Sheet, /*bLeader*/ false, Always, MaxCount);
	TestEqual(TEXT("A normal creature: the Leader row is skipped without a roll"), ChanceRolls, 3);
	TestEqual(TEXT("Money goes to the money total"), Normal.Money, static_cast<int64>(12));
	TestTrue(TEXT("Two item kinds: 2 scales and 1 potion"), Normal.Items.Num() == 2 && Normal.Items[0].ItemId == 50 && Normal.Items[0].Count == 2 && Normal.Items[1].ItemId == 1);
	FPTLootResult Leader = PTLoot::Roll(Sheet, /*bLeader*/ true, Always, MaxCount);
	TestTrue(TEXT("A Leader: its own row adds to the same item (2 + 3 scales)"), Leader.Items.Num() == 2 && Leader.Items[0].Count == 5);
	// A mini-boss (or a Shadow captain) has its own rows on top: the MINIBOSS condition of drops.csv.
	TArray<FPTDropEntry> BossSheet = Sheet;
	BossSheet.Add(Entry(10, 1.f, 1, 2, false));
	BossSheet.Last().bMiniBossOnly = true;
	TestFalse(TEXT("A Leader doesn't get the mini-boss row"), PTLoot::Roll(BossSheet, true, Always, MaxCount).Items.ContainsByPredicate([](const FPTItemGrant& Grant) { return Grant.ItemId == 10; }));
	const FPTLootResult Boss = PTLoot::Roll(BossSheet, true, Always, MaxCount, /*bMiniBoss*/ true);
	TestTrue(TEXT("A mini-boss: the common rows, the Leader row and its own (2 balls)"), Boss.Items.Num() == 3 && Boss.Items[0].Count == 5
		&& Boss.Items.ContainsByPredicate([](const FPTItemGrant& Grant) { return Grant.ItemId == 10 && Grant.Count == 2; }));
	TestTrue(TEXT("A mini-boss and a Shadow captain have boss drops; a Leader has not"), PTCreatureVariants::HasBossDrops(EPTCreatureVariant::MiniBoss)
		&& PTCreatureVariants::HasBossDrops(EPTCreatureVariant::CaptainShadow) && !PTCreatureVariants::HasBossDrops(EPTCreatureVariant::Leader));
	// The extra move of a boss: the species' starting moves plus the next of its list.
	UPTSpeciesData* BossSpecies = NewObject<UPTSpeciesData>(GetTransientPackage());
	const auto Known = [](int32 MoveId, bool bStarting) { FPTSpeciesMove Move; Move.MoveId = MoveId; Move.bStarting = bStarting; return Move; };
	BossSpecies->Moves = { Known(1, true), Known(2, true), Known(7, false), Known(9, false) };
	TestTrue(TEXT("A normal creature: the two starting moves"), BossSpecies->GetStartingMoves() == TArray<uint16>({ 1, 2 }));
	TestTrue(TEXT("A boss with one extra move: the next of the list"), BossSpecies->GetBossMoves(1) == TArray<uint16>({ 1, 2, 7 }));
	TestTrue(TEXT("No extra: the same as a normal one"), BossSpecies->GetBossMoves(0) == TArray<uint16>({ 1, 2 }));
	TestTrue(TEXT("More extras than the list has: the whole list, no move twice"), BossSpecies->GetBossMoves(5) == TArray<uint16>({ 1, 2, 7, 9 }));
	// A trainer's or a dungeon's creature: what a trainer of its level would have unlocked.
	BossSpecies->Moves[2].MinTrainerLevel = 10;
	BossSpecies->Moves[3].MinTrainerLevel = 30;
	TestTrue(TEXT("At level 1: only the starting moves"), BossSpecies->GetMovesAtLevel(1) == TArray<uint16>({ 1, 2 }));
	TestTrue(TEXT("At level 10: the move of level 10 too"), BossSpecies->GetMovesAtLevel(10) == TArray<uint16>({ 1, 2, 7 }));
	TestTrue(TEXT("At level 99: the whole list"), BossSpecies->GetMovesAtLevel(99) == TArray<uint16>({ 1, 2, 7, 9 }));

	// Nothing happens: no item, no money.
	FPTLootResult Nothing = PTLoot::Roll(Sheet, true, [](const FPTDropEntry&) { return false; }, MaxCount);
	TestTrue(TEXT("Every roll failed: nothing"), Nothing.Items.IsEmpty() && Nothing.Money == 0);
	TestEqual(TEXT("An empty sheet gives nothing"), PTLoot::Roll(TArray<FPTDropEntry>(), true, Always, MaxCount).Items.Num(), 0);

	// The loot window: whole lines are taken or left.
	FPTLootResult Taken;
	FPTLootResult Left;
	PTLoot::Split(Normal, { 1 }, /*bMoney*/ false, /*bAll*/ false, Taken, Left);
	TestTrue(TEXT("Take the marked ones: the potion goes"), Taken.Items.Num() == 1 && Taken.Items[0].ItemId == 1 && Taken.Money == 0);
	TestTrue(TEXT("Take the marked ones: the scales and the money stay"), Left.Items.Num() == 1 && Left.Items[0].ItemId == 50 && Left.Items[0].Count == 2 && Left.Money == 12);
	const FPTLootResult Rest = Left;
	PTLoot::Split(Rest, { 1, 999 }, /*bMoney*/ true, /*bAll*/ false, Taken, Left);
	TestTrue(TEXT("An item that is gone is skipped; the money goes"), Taken.Items.IsEmpty() && Taken.Money == 12 && Left.Items.Num() == 1 && Left.Money == 0);
	PTLoot::Split(Normal, TArray<int32>(), false, /*bAll*/ true, Taken, Left);
	TestTrue(TEXT("Take all: nothing is left"), Taken.Items.Num() == 2 && Taken.Money == 12 && PTLoot::IsEmpty(Left));
	return true;
}

/** M4 (combate.md 12): Poison and Burn tick through the damage execution, Paralysis slows; type immunity; a heal clears. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTStatusEffectsTest, "PT.Gameplay.Combat.StatusEffects", PTKillCreditTest::Flags)

bool FPTStatusEffectsTest::RunTest(const FString& Parameters)
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	TestTrue(TEXT("A paralyzed move fails under the chance"), PTStatus::ParalysisBlocks(0.25f, 0.2f));
	TestFalse(TEXT("...and goes through above it"), PTStatus::ParalysisBlocks(0.25f, 0.3f));
	FGameplayTagContainer Fire;
	Fire.AddTag(PTTags::Type_Fire);
	{
		// Sleep, Freeze and Confusion (2026-10-12).
		TestEqual(TEXT("The game has six statuses"), PTStatus::GetAll().Num(), 6);
		const auto Tags = [](std::initializer_list<FGameplayTag> List) { return FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>(List)); };
		TestTrue(TEXT("A healthy creature's move goes"), PTStatus::MoveBlock(FGameplayTagContainer(), 1.f, 0.f, 1.f, 0.f) == EPTMoveBlock::None);
		TestTrue(TEXT("Asleep: no move, whatever the draws"), PTStatus::MoveBlock(Tags({ PTTags::Status_Sleep }), 0.f, 0.99f, 0.f, 0.99f) == EPTMoveBlock::Sleep);
		TestTrue(TEXT("Frozen: no move"), PTStatus::MoveBlock(Tags({ PTTags::Status_Freeze }), 0.f, 0.99f, 0.f, 0.99f) == EPTMoveBlock::Freeze);
		TestTrue(TEXT("Confused, under the chance: it hurts itself"), PTStatus::MoveBlock(Tags({ PTTags::Status_Confusion }), 0.25f, 0.9f, 0.33f, 0.2f) == EPTMoveBlock::Confusion);
		TestTrue(TEXT("...above it, the move goes"), PTStatus::MoveBlock(Tags({ PTTags::Status_Confusion }), 0.25f, 0.9f, 0.33f, 0.5f) == EPTMoveBlock::None);
		TestTrue(TEXT("Paralysis still fails under its chance"), PTStatus::MoveBlock(Tags({ PTTags::Status_Paralysis }), 0.25f, 0.2f, 0.33f, 0.9f) == EPTMoveBlock::Paralysis);
		TestTrue(TEXT("Sleep comes before confusion"), PTStatus::MoveBlock(Tags({ PTTags::Status_Confusion, PTTags::Status_Sleep }), 1.f, 0.f, 1.f, 0.f) == EPTMoveBlock::Sleep);
		// A status carried in the ball comes back for the seconds it had left; a new one gets the settings' duration.
		TestEqual(TEXT("A stored burn keeps its seconds"), PTStatus::DurationOf(PTTags::Status_Burn, 4.f), 4.f);
		TestEqual(TEXT("A new burn lasts the settings' seconds"), PTStatus::DurationOf(PTTags::Status_Burn, 0.f), GetDefault<UPTCombatSettings>()->BurnSeconds);
		TestTrue(TEXT("Any damage wakes a sleeper"), PTStatus::EndsOnHit(PTTags::Status_Sleep, 1.f, PTTags::Type_Normal));
		TestFalse(TEXT("A miss or an immune hit does not"), PTStatus::EndsOnHit(PTTags::Status_Sleep, 0.f, PTTags::Type_Normal));
		TestTrue(TEXT("Fire thaws"), PTStatus::EndsOnHit(PTTags::Status_Freeze, 5.f, PTTags::Type_Fire));
		TestFalse(TEXT("Water does not"), PTStatus::EndsOnHit(PTTags::Status_Freeze, 5.f, PTTags::Type_Water));
		TestFalse(TEXT("A hit never ends a burn"), PTStatus::EndsOnHit(PTTags::Status_Burn, 5.f, PTTags::Type_Water));
		TestTrue(TEXT("An Ice body is never frozen (settings)"), PTStatus::IsImmune(PTTags::Status_Freeze, Tags({ PTTags::Type_Ice })));
		TestFalse(TEXT("...but it sleeps"), PTStatus::IsImmune(PTTags::Status_Sleep, Tags({ PTTags::Type_Ice })));
	}
	TestTrue(TEXT("A Fire body is immune to Burn (settings)"), PTStatus::IsImmune(PTTags::Status_Burn, Fire));
	TestFalse(TEXT("...but not to Poison"), PTStatus::IsImmune(PTTags::Status_Poison, Fire));

	FPTTestWorld TestWorld;
	UAbilitySystemComponent* Body = TestWorld.SpawnAbilityActor();
	// A body sized for the world damage scale: status ticks are world damage (Power x WorldDamageScale).
	const float StatusPool = 100.f * Settings->WorldDamageScale;
	Body->SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), StatusPool);
	Body->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), StatusPool);
	Body->SetNumericAttributeBase(UPTMovementSet::GetMoveSpeedAttribute(), 400.f);

	{
		// A Self move's buff (2026-10-12): one attribute times a multiplier, one buff at a time.
		const float Defense = Body->GetNumericAttribute(UPTDefenseSet::GetDefenseAttribute());
		const float Attack = Body->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute());
		TestTrue(TEXT("A shield applies"), UPTGE_MoveBuff::Apply(*Body, UPTDefenseSet::GetDefenseAttribute(), 1.5f, 8.f));
		TestEqual(TEXT("Defense is half as much again"), Body->GetNumericAttribute(UPTDefenseSet::GetDefenseAttribute()), Defense * 1.5f, 0.01f);
		TestEqual(TEXT("...and nothing else moved"), Body->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute()), Attack, 0.01f);
		TestTrue(TEXT("Another buff applies"), UPTGE_MoveBuff::Apply(*Body, UPTOffenseSet::GetAttackAttribute(), 1.5f, 8.f));
		TestEqual(TEXT("...in place of the first: Defense is back"), Body->GetNumericAttribute(UPTDefenseSet::GetDefenseAttribute()), Defense, 0.01f);
		TestEqual(TEXT("...and Attack is up"), Body->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute()), Attack * 1.5f, 0.01f);
		TestFalse(TEXT("Health can't be buffed by a move"), UPTGE_MoveBuff::Apply(*Body, UPTVitalSet::GetMaxHealthAttribute(), 2.f, 8.f));
		TestFalse(TEXT("A buff of no time is none"), UPTGE_MoveBuff::Apply(*Body, UPTOffenseSet::GetAttackAttribute(), 1.5f, 0.f));
		TestTrue(TEXT("The data names an attribute by its name"), UPTGE_MoveBuff::FindAttribute(TEXT("Defense")) == UPTDefenseSet::GetDefenseAttribute());
		TestFalse(TEXT("...and an unknown name is refused"), UPTGE_MoveBuff::FindAttribute(TEXT("Health")).IsValid());
		// What an enemy's move does to it (Growl, Leer) is kept apart from its own buff.
		TestTrue(TEXT("A debuff applies"), UPTGE_MoveBuff::Apply(*Body, UPTDefenseSet::GetDefenseAttribute(), 0.7f, 8.f, UPTGE_MoveDebuff::StaticClass()));
		TestEqual(TEXT("Defense is down"), Body->GetNumericAttribute(UPTDefenseSet::GetDefenseAttribute()), Defense * 0.7f, 0.01f);
		TestEqual(TEXT("...and its own Attack buff stays"), Body->GetNumericAttribute(UPTOffenseSet::GetAttackAttribute()), Attack * 1.5f, 0.01f);
		FGameplayEffectQuery All;
		All.EffectDefinition = UPTGE_MoveBuff::StaticClass();
		Body->RemoveActiveEffects(All);
		All.EffectDefinition = UPTGE_MoveDebuff::StaticClass();
		Body->RemoveActiveEffects(All);
	}
	TestTrue(TEXT("A tag that is not a status is refused"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Type_Fire) == EPTStatusResult::UnknownStatus);
	// Sleep and Freeze on a real body: applied, and ended by the hit that ends each.
	TestTrue(TEXT("Sleep applies"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Status_Sleep) == EPTStatusResult::Applied && Body->HasMatchingGameplayTag(PTTags::Status_Sleep));
	TestTrue(TEXT("A sleeping creature's move does not happen"), PTStatus::CheckMove(*Body, nullptr));
	PTStatus::HandleHit(*Body, 0.f, PTTags::Type_Normal);
	TestTrue(TEXT("A hit of no damage leaves it asleep"), Body->HasMatchingGameplayTag(PTTags::Status_Sleep));
	PTStatus::HandleHit(*Body, 3.f, PTTags::Type_Normal);
	TestFalse(TEXT("Damage wakes it"), Body->HasMatchingGameplayTag(PTTags::Status_Sleep));
	TestTrue(TEXT("Freeze applies"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Status_Freeze) == EPTStatusResult::Applied && Body->HasMatchingGameplayTag(PTTags::Status_Freeze));
	PTStatus::HandleHit(*Body, 3.f, PTTags::Type_Water);
	TestTrue(TEXT("Water leaves it frozen"), Body->HasMatchingGameplayTag(PTTags::Status_Freeze));
	PTStatus::HandleHit(*Body, 3.f, PTTags::Type_Fire);
	TestFalse(TEXT("Fire thaws it"), Body->HasMatchingGameplayTag(PTTags::Status_Freeze));
	TestTrue(TEXT("Confusion applies"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Status_Confusion) == EPTStatusResult::Applied && Body->HasMatchingGameplayTag(PTTags::Status_Confusion));
	PTStatus::Clear(*Body);
	TestFalse(TEXT("...and a full heal ends it"), Body->HasAnyMatchingGameplayTags(PTStatus::GetAll()));
	TestTrue(TEXT("Poison applies"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Status_Poison) == EPTStatusResult::Applied);
	TestTrue(TEXT("The body has the Status.Poison tag"), Body->HasMatchingGameplayTag(PTTags::Status_Poison));
	TestEqual(TEXT("No damage at the moment it is applied"), Body->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), StatusPool);
	TestWorld.TickWorld(Settings->StatusTickPeriod * 2.f + 0.3f);
	const float AfterTicks = Body->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
	TestTrue(*FString::Printf(TEXT("Two ticks took Health (%.1f left)"), AfterTicks), AfterTicks < StatusPool && AfterTicks > StatusPool - Settings->PoisonTickPower * Settings->WorldDamageScale * 4.f);
	TestWorld.TickWorld(Settings->PoisonSeconds + 1.f);
	TestFalse(TEXT("Poison ends by itself"), Body->HasMatchingGameplayTag(PTTags::Status_Poison));
	const float AfterPoison = Body->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
	TestWorld.TickWorld(2.f);
	TestEqual(TEXT("...and stops hurting"), Body->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), AfterPoison);

	TestTrue(TEXT("Paralysis applies"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Status_Paralysis) == EPTStatusResult::Applied);
	TestEqual(TEXT("MoveSpeed is multiplied"), Body->GetNumericAttribute(UPTMovementSet::GetMoveSpeedAttribute()), 400.f * Settings->ParalysisSpeedMultiplier);
	TestTrue(TEXT("Burn applies on a body that is not Fire"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Status_Burn) == EPTStatusResult::Applied);
	PTCombat::RestoreVitals(*Body);
	TestFalse(TEXT("A full heal ends every status"), Body->HasAnyMatchingGameplayTags(PTStatus::GetAll()));
	TestEqual(TEXT("...and the speed is back"), Body->GetNumericAttribute(UPTMovementSet::GetMoveSpeedAttribute()), 400.f);

	Body->AddLooseGameplayTag(PTTags::Type_Fire);
	TestTrue(TEXT("A Fire body: Burn is refused as immune"), PTStatus::Apply(nullptr, nullptr, *Body, PTTags::Status_Burn) == EPTStatusResult::Immune);
	TestFalse(TEXT("...and leaves no tag"), Body->HasMatchingGameplayTag(PTTags::Status_Burn));
	return true;
}

#endif
