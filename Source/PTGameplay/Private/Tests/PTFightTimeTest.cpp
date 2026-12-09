// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTFightTime.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTTrainerBaseData.h"
#include "Attributes/PTVitalSet.h"
#include "Abilities/PTGE_Layer_TrainerLevel.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTDamageMath.h"
#include "Combat/PTTypeChart.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"
#include "Items/PTItemCatalog.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "Progression/PTProgressionSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * combate.md §10: the fight-time estimate itself, on numbers small enough to check by hand. One move per think, in slot
 * order; cooldowns land on the think grid; MP runs out; hit chance and the formula's means scale the damage.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFightTimeMathTest, "PT.Gameplay.Combat.FightTime.Math",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTFightTimeMathTest::RunTest(const FString& Parameters)
{
	FPTDamageTuning Tuning;
	Tuning.DamageScale = 0.5f;
	Tuning.CritChance = 0.f;
	Tuning.VarianceMin = 1.f;
	Tuning.VarianceMax = 1.f;

	FPTFightTimeSide Side;
	Side.MaxHealth = 100.f;
	Side.Attack = 10.f;
	Side.Defense = 10.f;
	FPTFightTimeMove Hit;
	Hit.Power = 40.f; // 40 x 1 x 0.5 = 20 per use
	Hit.Cooldown = 1.f;

	TestEqual(TEXT("Expected damage of a plain hit"), PTFightTime::ExpectedDamage(Side, Side, Hit, Tuning), 20.f);
	FPTFightTimePacing Pacing;
	TestEqual(TEXT("100 HP, 20 per use, every 1 s: the fifth use at 4 s"), PTFightTime::EstimateSeconds(Side, { Hit }, Side, Tuning, Pacing), 4.f);

	FPTFightTimeMove Slow = Hit;
	Slow.Cooldown = 1.1f;
	TestEqual(TEXT("A 1.1 s cooldown waits for the next think (1.25 s)"), PTFightTime::EstimateSeconds(Side, { Slow }, Side, Tuning, Pacing), 5.f);

	FPTFightTimeMove Costly = Hit;
	Costly.ManaCost = 10.f;
	FPTFightTimeSide Caster = Side;
	Caster.MaxMana = 20.f;
	TestEqual(TEXT("Two uses of MP, no regen: it never ends"), PTFightTime::EstimateSeconds(Caster, { Costly }, Side, Tuning, Pacing), Pacing.MaxSeconds);

	FPTFightTimeMove Second = Hit;
	Second.Power = 20.f; // 10 per use
	Second.Cooldown = 2.f;
	// t0 Hit 20, t0.25 Second 30, t1 Hit 50, t2 Hit 70, t2.25 Second 80, t3 Hit 100.
	TestEqual(TEXT("The first ready move from the last slot down, one per think"), PTFightTime::EstimateSeconds(Side, { Second, Hit }, Side, Tuning, Pacing), 3.f);

	FPTFightTimePacing Gapped;
	Gapped.GlobalCooldown = 1.f;
	// The same two moves, one per second at most: t0 Hit 20, t1 Hit 40, t2 Hit 60, t3 Hit 80, t4 Hit 100.
	TestEqual(TEXT("The global cooldown spaces every move"), PTFightTime::EstimateSeconds(Side, { Second, Hit }, Side, Tuning, Gapped), 4.f);

	FPTFightTimeSide Dodgy = Side;
	Dodgy.Evasion = 200.f; // half the hits land
	TestEqual(TEXT("Hit chance scales the expected damage"), PTFightTime::ExpectedDamage(Side, Dodgy, Hit, Tuning), 10.f);

	FPTFightTimeMove Immune = Hit;
	Immune.Effectiveness = 0.f;
	TestEqual(TEXT("An immune defender takes nothing"), PTFightTime::ExpectedDamage(Side, Side, Immune, Tuning), 0.f);
	return true;
}

namespace PTFightTimeTest
{
	template <typename T>
	TArray<T*> LoadAll(const FString& Path)
	{
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
		Registry.ScanPathsSynchronous({ Path }, /*bForceRescan*/ false);
		TArray<FAssetData> Assets;
		Registry.GetAssetsByClass(T::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
		TArray<T*> Loaded;
		for (const FAssetData& Asset : Assets)
		{
			if (T* Object = Cast<T>(Asset.GetAsset()))
			{
				Loaded.Add(Object);
			}
		}
		return Loaded;
	}

	FPTFightTimeSide FromSpecies(const UPTSpeciesData& Species)
	{
		const FPTSpeciesBaseStats& Stats = Species.BaseStats;
		FPTFightTimeSide Side;
		Side.MaxHealth = Stats.MaxHealth;
		Side.MaxMana = Stats.MaxMana;
		Side.ManaRegen = Stats.ManaRegen;
		Side.Attack = Stats.Attack;
		Side.SpAttack = Stats.SpAttack;
		Side.Defense = Stats.Defense;
		Side.SpDefense = Stats.SpDefense;
		Side.Accuracy = Stats.Accuracy;
		Side.Evasion = Stats.Evasion;
		return Side;
	}

	/** A trainer: its base data times its level layer (no MP, no offense; ADR-011). */
	FPTFightTimeSide FromTrainer(const UPTTrainerBaseData& Data, const UCurveTable* Curve, int32 Level)
	{
		FPTFightTimeSide Side;
		Side.MaxHealth = Data.Base.MaxHealth * UPTGE_Layer_TrainerLevel::GetMultiplier(Curve, UPTVitalSet::GetMaxHealthAttribute(), Level);
		Side.Defense = Data.Base.Defense * UPTGE_Layer_TrainerLevel::GetMultiplier(Curve, UPTDefenseSet::GetDefenseAttribute(), Level);
		Side.SpDefense = Data.Base.SpDefense * UPTGE_Layer_TrainerLevel::GetMultiplier(Curve, UPTDefenseSet::GetSpDefenseAttribute(), Level);
		Side.Evasion = Data.Base.Evasion * UPTGE_Layer_TrainerLevel::GetMultiplier(Curve, UPTDefenseSet::GetEvasionAttribute(), Level);
		return Side;
	}
}

/**
 * combate.md §10: the design's reference fights (UPTCombatSettings::FightTimeReferences), estimated from the real data
 * (species, moves, the trainer's base data and level curve, the type chart, the damage numbers). A gated reference
 * fails when it is off its target by more than FightTimeTolerance. The table goes to the log either way.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFightTimeReferencesTest, "PT.Gameplay.Combat.FightTime.References",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTFightTimeReferencesTest::RunTest(const FString& Parameters)
{
	const UPTCombatSettings* Combat = GetDefault<UPTCombatSettings>();
	const UPTProgressionSettings* Progression = GetDefault<UPTProgressionSettings>();
	if (!TestTrue(TEXT("There are reference fights"), Combat->FightTimeReferences.Num() > 0))
	{
		return false;
	}

	TMap<int32, const UPTSpeciesData*> SpeciesById;
	for (const UPTSpeciesData* Species : PTFightTimeTest::LoadAll<UPTSpeciesData>(TEXT("/Game/TamerOnline/Data/Creatures")))
	{
		SpeciesById.Add(Species->SpeciesId, Species);
	}
	TMap<int32, const UPTMoveData*> MovesById;
	for (const UPTMoveData* Move : PTFightTimeTest::LoadAll<UPTMoveData>(TEXT("/Game/TamerOnline/Data/Creatures")))
	{
		MovesById.Add(Move->MoveId, Move);
	}
	const UDataTable* ChartTable = Combat->TypeChart.LoadSynchronous();
	const FPTTypeChart Chart = ChartTable ? FPTTypeChart::Build(*ChartTable) : FPTTypeChart();
	const UPTTrainerBaseData* TrainerData = Progression->GetTrainerBaseStats();
	const UCurveTable* LevelCurve = Progression->GetTrainerLevelCurve();

	const FPTDamageTuning Tuning = Combat->MakeTuning();
	FPTFightTimePacing Pacing;
	Pacing.ThinkInterval = GetDefault<UPTCreatureSettings>()->WildThinkInterval;
	Pacing.RegenTickPeriod = Combat->RegenTickPeriod;
	Pacing.GlobalCooldown = Combat->MoveGlobalCooldown;

	AddInfo(FString::Printf(TEXT("Fight times (DamageScale %.3f, a move every >= %.2f s, tolerance +-%.0f %%):"), Tuning.DamageScale,
		Pacing.GlobalCooldown, Combat->FightTimeTolerance * 100.f));
	for (const FPTFightTimeReference& Reference : Combat->FightTimeReferences)
	{
		const UPTSpeciesData* Attacker = SpeciesById.FindRef(Reference.AttackerSpeciesId);
		const UPTSpeciesData* Defender = Reference.DefenderSpeciesId > 0 ? SpeciesById.FindRef(Reference.DefenderSpeciesId) : nullptr;
		if (!TestNotNull(*FString::Printf(TEXT("%s: attacker species %d"), *Reference.Label, Reference.AttackerSpeciesId), Attacker)
			|| (Reference.DefenderSpeciesId > 0 && !TestNotNull(*FString::Printf(TEXT("%s: defender species %d"), *Reference.Label, Reference.DefenderSpeciesId), Defender))
			|| (Reference.DefenderSpeciesId == 0 && !TestNotNull(TEXT("The trainer's base data"), TrainerData)))
		{
			continue;
		}
		const FPTFightTimeSide AttackerSide = PTFightTimeTest::FromSpecies(*Attacker);
		const FPTFightTimeSide DefenderSide = Defender ? PTFightTimeTest::FromSpecies(*Defender)
			: PTFightTimeTest::FromTrainer(*TrainerData, LevelCurve, Reference.TrainerLevel);
		const FGameplayTagContainer DefenderTypes = Defender ? Defender->Types : FGameplayTagContainer();

		TArray<FPTFightTimeMove> Moves;
		TArray<FString> MoveNames;
		for (const uint16 MoveId : Attacker->GetStartingMoves())
		{
			const UPTMoveData* Data = MovesById.FindRef(MoveId);
			if (!TestNotNull(*FString::Printf(TEXT("%s: move %d"), *Reference.Label, MoveId), Data))
			{
				continue;
			}
			FPTFightTimeMove Move;
			Move.Power = Data->Power;
			Move.ManaCost = Data->ManaCost;
			Move.Cooldown = Data->Cooldown;
			Move.bSpecial = Data->Category == EPTMoveCategory::Special;
			Move.Effectiveness = Data->Type.IsValid() ? Chart.GetEffectiveness(Data->Type, DefenderTypes) : 1.f;
			Move.bSameType = Data->Type.IsValid() && Attacker->Types.HasTagExact(Data->Type);
			Moves.Add(Move);
			MoveNames.Add(Data->Key.ToString());
		}

		const float Seconds = PTFightTime::EstimateSeconds(AttackerSide, Moves, DefenderSide, Tuning, Pacing);
		const float Off = Reference.TargetSeconds > 0.f ? Seconds / Reference.TargetSeconds - 1.f : 0.f;
		const bool bWithin = FMath::Abs(Off) <= Combat->FightTimeTolerance;
		AddInfo(FString::Printf(TEXT("  %-40s %6.2f s  target %5.1f s  (%+.0f %%)  %s  [%s]"), *Reference.Label, Seconds, Reference.TargetSeconds,
			Off * 100.f, bWithin ? TEXT("ok") : (Reference.bGate ? TEXT("OFF TARGET") : TEXT("off target, reported only")),
			*FString::Join(MoveNames, TEXT(", "))));
		if (Reference.bGate)
		{
			TestTrue(*FString::Printf(TEXT("%s: %.2f s within +-%.0f %% of %.1f s"), *Reference.Label, Seconds, Combat->FightTimeTolerance * 100.f, Reference.TargetSeconds), bWithin);
		}
	}
	return true;
}

/**
 * ADR-025 section 11 (combate.md 10a): the health pools, the healing items and both damage scales move together. The
 * pools are never written here: each is the design's number before the scaling (90, 105, 135, a trainer of 150, a
 * potion of 40) times the scale in use, so a new scale changes this test's numbers with the data, or fails it.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTBigNumbersTest, "PT.Gameplay.Combat.BigNumbers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTBigNumbersTest::RunTest(const FString& Parameters)
{
	const UPTCombatSettings* Combat = GetDefault<UPTCombatSettings>();
	const float Scale = Combat->WorldDamageScale;
	TestTrue(TEXT("The world damage scale is set"), Scale > 0.f);
	// 0.15 is the calibrated attack scale of 2026-10-02 (combate.md 10): the two scales keep that ratio.
	TestEqual(TEXT("Attack damage and world damage are scaled together"), Combat->DamageScale / Scale, 0.15f, 0.0001f);

	TMap<int32, const UPTSpeciesData*> SpeciesById;
	for (const UPTSpeciesData* Species : PTFightTimeTest::LoadAll<UPTSpeciesData>(TEXT("/Game/TamerOnline/Data/Creatures")))
	{
		SpeciesById.Add(Species->SpeciesId, Species);
	}
	const TPair<int32, float> Pools[] = { { 4, 90.f }, { 5, 105.f }, { 6, 135.f } };
	for (const TPair<int32, float>& Pool : Pools)
	{
		const UPTSpeciesData* Species = SpeciesById.FindRef(Pool.Key);
		if (TestNotNull(*FString::Printf(TEXT("Species %d"), Pool.Key), Species))
		{
			TestEqual(*FString::Printf(TEXT("Species %d: health is %.0f x the scale"), Pool.Key, Pool.Value), Species->BaseStats.MaxHealth, Pool.Value * Scale, 0.01f);
		}
	}
	const UPTTrainerBaseData* Trainer = GetDefault<UPTProgressionSettings>()->GetTrainerBaseStats();
	if (TestNotNull(TEXT("The trainer's base data"), Trainer))
	{
		TestEqual(TEXT("The trainer: health is 150 x the scale"), Trainer->Base.MaxHealth, 150.f * Scale, 0.01f);
	}
	const UPTItemCatalog* Items = GetDefault<UPTItemSettings>()->Catalog.LoadSynchronous();
	if (TestNotNull(TEXT("The item catalog"), Items))
	{
		const FPTItemDefinition* Potion = Items->Find(1);
		const FPTItemDefinition* SuperPotion = Items->Find(2);
		if (TestNotNull(TEXT("The Potion"), Potion) && TestNotNull(TEXT("The Super Potion"), SuperPotion))
		{
			TestEqual(TEXT("The Potion heals 40 x the scale"), Potion->UseAmount, 40.f * Scale, 0.01f);
			TestEqual(TEXT("The Super Potion heals 100 x the scale"), SuperPotion->UseAmount, 100.f * Scale, 0.01f);
		}
	}
	return true;
}

#endif
