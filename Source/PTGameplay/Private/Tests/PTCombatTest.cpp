// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTCombatEffects.h"
#include "Characters/PTTrainerCharacter.h"
#include "Framework/PTGameMode.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTDamageMath.h"
#include "Combat/PTHostility.h"
#include "Combat/PTTypeChart.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "PTGameplayTags.h"
#include "Tests/PTTestWorld.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Pawn.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTCombatTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	/** Deterministic tuning: no crit, no variance. */
	FPTDamageTuning FixedTuning()
	{
		FPTDamageTuning Tuning;
		Tuning.CritChance = 0.f;
		Tuning.VarianceMin = 1.f;
		Tuning.VarianceMax = 1.f;
		Tuning.MinHitChance = 1.f; // always hit
		return Tuning;
	}

	/** Changes the combat settings for one test and puts them back afterwards. */
	struct FScopedCombatSettings
	{
		FScopedCombatSettings() : Saved(*GetDefault<UPTCombatSettings>()) {}
		~FScopedCombatSettings()
		{
			UPTCombatSettings* Settings = GetMutableDefault<UPTCombatSettings>();
			Settings->BaseHitChance = Saved.BaseHitChance;
			Settings->MinHitChance = Saved.MinHitChance;
			Settings->MaxHitChance = Saved.MaxHitChance;
			Settings->CritChance = Saved.CritChance;
			Settings->VarianceMin = Saved.VarianceMin;
			Settings->VarianceMax = Saved.VarianceMax;
			Settings->DamageScale = Saved.DamageScale;
			Settings->MinDamage = Saved.MinDamage;
		}
		UPTCombatSettings* operator->() const { return GetMutableDefault<UPTCombatSettings>(); }

		struct FSaved
		{
			explicit FSaved(const UPTCombatSettings& S)
				: BaseHitChance(S.BaseHitChance), MinHitChance(S.MinHitChance), MaxHitChance(S.MaxHitChance), CritChance(S.CritChance)
				, VarianceMin(S.VarianceMin), VarianceMax(S.VarianceMax), DamageScale(S.DamageScale), MinDamage(S.MinDamage) {}
			float BaseHitChance, MinHitChance, MaxHitChance, CritChance, VarianceMin, VarianceMax, DamageScale, MinDamage;
		} Saved;
	};

	void SetStat(UAbilitySystemComponent* ASC, const FGameplayAttribute& Attribute, float Value)
	{
		ASC->SetNumericAttributeBase(Attribute, Value);
	}

	void SetupFighter(UAbilitySystemComponent* ASC)
	{
		SetStat(ASC, UPTVitalSet::GetMaxHealthAttribute(), 100.f);
		SetStat(ASC, UPTVitalSet::GetHealthAttribute(), 100.f);
		SetStat(ASC, UPTOffenseSet::GetAttackAttribute(), 20.f);
		SetStat(ASC, UPTDefenseSet::GetDefenseAttribute(), 20.f);
		SetStat(ASC, UPTOffenseSet::GetAccuracyAttribute(), 100.f);
		SetStat(ASC, UPTDefenseSet::GetEvasionAttribute(), 100.f);
	}

	/** A trainer (the player side) in the test world: controller, PlayerState, body. Returns its ability system. */
	UAbilitySystemComponent* SpawnTrainer(FPTTestWorld& TestWorld)
	{
		APTPlayerController* Controller = TestWorld.World->SpawnActor<APTPlayerController>();
		FActorSpawnParameters StateParams;
		StateParams.Owner = Controller;
		APTPlayerState* PlayerState = TestWorld.World->SpawnActor<APTPlayerState>(StateParams);
		Controller->SetPlayerState(PlayerState);
		APTTrainerCharacter* Trainer = TestWorld.World->SpawnActor<APTTrainerCharacter>();
		Controller->Possess(Trainer);
		return Trainer->GetAbilitySystemComponent();
	}

	/**
	 * Attacker hits Victim with a creature-style attack (Damage.Attack: rolls accuracy vs evasion, uses Attack/Defense).
	 * The causer is left empty so the hostility rule lets two plain test actors fight.
	 */
	void Attack(UAbilitySystemComponent* Attacker, UAbilitySystemComponent* Victim, float Power, const FGameplayTag& Type)
	{
		FGameplayEffectContextHandle Context(UAbilitySystemGlobals::Get().AllocGameplayEffectContext());
		Context.AddInstigator(Attacker->GetOwner(), nullptr); // the instigator attacks (hostility, InCombat); no causer
		const FGameplayEffectSpecHandle Spec = Attacker->MakeOutgoingSpec(UPTGE_Damage::StaticClass(), 1.f, Context);
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Damage_Power, Power);
		Spec.Data->AddDynamicAssetTag(Type);
		Spec.Data->AddDynamicAssetTag(PTTags::Damage_Attack);
		Attacker->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), Victim);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTypeChartTest, "PT.Gameplay.Combat.TypeChart", PTCombatTest::Flags)

bool FPTTypeChartTest::RunTest(const FString& Parameters)
{
	// The CSV is the source of truth for DT_PT_TypeChart; testing it directly works before the asset exists.
	FString Csv;
	const FString Path = FPaths::ProjectDir() / TEXT("Tools/unreal/data/type_chart.csv");
	if (!TestTrue(TEXT("type_chart.csv loads"), FFileHelper::LoadFileToString(Csv, *Path)))
	{
		return false;
	}
	UDataTable* Table = NewObject<UDataTable>(GetTransientPackage());
	Table->RowStruct = FPTTypeMatchupRow::StaticStruct();
#if WITH_EDITOR
	const TArray<FString> Problems = Table->CreateTableFromCSVString(Csv);
	for (const FString& Problem : Problems)
	{
		AddError(FString::Printf(TEXT("type_chart.csv: %s"), *Problem));
	}
#endif
	TestEqual(TEXT("120 non-neutral matchups: the full chart of 18 types (M4)"), Table->GetRowMap().Num(), 120);

	const FPTTypeChart Chart = FPTTypeChart::Build(*Table);
	TestEqual(TEXT("Every row uses Type.* tags"), Chart.Num(), Table->GetRowMap().Num());
	TestEqual(TEXT("Fire vs Grass = 2x"), Chart.GetMultiplier(PTTags::Type_Fire, PTTags::Type_Grass), 2.f);
	TestEqual(TEXT("Fire vs Water = 0.5x"), Chart.GetMultiplier(PTTags::Type_Fire, PTTags::Type_Water), 0.5f);
	TestEqual(TEXT("Water vs Fire = 2x"), Chart.GetMultiplier(PTTags::Type_Water, PTTags::Type_Fire), 2.f);
	TestEqual(TEXT("A missing pair (Normal vs Fire) is 1x"), Chart.GetMultiplier(PTTags::Type_Normal, PTTags::Type_Fire), 1.f);
	TestEqual(TEXT("An immunity: Normal vs Ghost = 0x"), Chart.GetMultiplier(PTTags::Type_Normal, PTTags::Type_Ghost), 0.f);
	TestEqual(TEXT("Ground vs Flying = 0x"), Chart.GetMultiplier(PTTags::Type_Ground, PTTags::Type_Flying), 0.f);
	TestEqual(TEXT("Dragon vs Fairy = 0x"), Chart.GetMultiplier(PTTags::Type_Dragon, PTTags::Type_Fairy), 0.f);
	TestEqual(TEXT("Electric vs Water = 2x"), Chart.GetMultiplier(PTTags::Type_Electric, PTTags::Type_Water), 2.f);
	TestEqual(TEXT("Steel vs Fairy = 2x"), Chart.GetMultiplier(PTTags::Type_Steel, PTTags::Type_Fairy), 2.f);
	TestEqual(TEXT("Fire vs Dragon = 0.5x"), Chart.GetMultiplier(PTTags::Type_Fire, PTTags::Type_Dragon), 0.5f);
	FGameplayTagContainer FireFlying;
	FireFlying.AddTag(PTTags::Type_Fire);
	FireFlying.AddTag(PTTags::Type_Flying);
	TestEqual(TEXT("Rock vs Fire+Flying = 4x"), Chart.GetEffectiveness(PTTags::Type_Rock, FireFlying), 4.f);
	TestEqual(TEXT("Ground vs Fire+Flying = 0x (an immunity wins)"), Chart.GetEffectiveness(PTTags::Type_Ground, FireFlying), 0.f);

	FGameplayTagContainer GrassWater;
	GrassWater.AddTag(PTTags::Type_Grass);
	GrassWater.AddTag(PTTags::Type_Water);
	TestEqual(TEXT("Dual types multiply: Fire vs Grass+Water = 2 x 0.5"), Chart.GetEffectiveness(PTTags::Type_Fire, GrassWater), 1.f);
	TestEqual(TEXT("A defender without types takes 1x"), Chart.GetEffectiveness(PTTags::Type_Fire, FGameplayTagContainer()), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDamageMathTest, "PT.Gameplay.Combat.DamageMath", PTCombatTest::Flags)

bool FPTDamageMathTest::RunTest(const FString& Parameters)
{
	const FPTDamageTuning Tuning = PTCombatTest::FixedTuning();
	FRandomStream Stream(1234);

	FPTDamageInputs Neutral;
	Neutral.Power = 40.f;
	Neutral.Attack = 20.f;
	Neutral.Defense = 20.f;
	Neutral.Accuracy = 100.f;
	Neutral.Evasion = 100.f;
	const float Base = PTDamageMath::Resolve(Neutral, Tuning, Stream).Damage;
	TestEqual(TEXT("Neutral: 40 x 20/20 x 0.5 = 20"), Base, 20.f);

	FPTDamageInputs FireVsGrass = Neutral;
	FireVsGrass.Effectiveness = 2.f;
	TestEqual(TEXT("Fire vs Grass deals 2x"), PTDamageMath::Resolve(FireVsGrass, Tuning, Stream).Damage, Base * 2.f);

	FPTDamageInputs FireVsWater = Neutral;
	FireVsWater.Effectiveness = 0.5f;
	TestEqual(TEXT("Fire vs Water deals 0.5x"), PTDamageMath::Resolve(FireVsWater, Tuning, Stream).Damage, Base * 0.5f);

	FPTDamageInputs SameType = Neutral;
	SameType.bSameType = true;
	TestEqual(TEXT("Same-type bonus 1.5x"), PTDamageMath::Resolve(SameType, Tuning, Stream).Damage, Base * Tuning.SameTypeBonus);

	FPTDamageInputs Immune = Neutral;
	Immune.Effectiveness = 0.f;
	const FPTDamageResult ImmuneResult = PTDamageMath::Resolve(Immune, Tuning, Stream);
	TestTrue(TEXT("Immune is still a hit"), ImmuneResult.bHit);
	TestEqual(TEXT("Immune deals 0 (not MinDamage)"), ImmuneResult.Damage, 0.f);

	FPTDamageInputs Weak = Neutral;
	Weak.Power = 1.f;
	Weak.Defense = 1000.f;
	TestEqual(TEXT("A tiny hit deals MinDamage"), PTDamageMath::Resolve(Weak, Tuning, Stream).Damage, Tuning.MinDamage);

	FPTDamageTuning AlwaysCrit = Tuning;
	AlwaysCrit.CritChance = 1.f;
	TestEqual(TEXT("A crit multiplies"), PTDamageMath::Resolve(Neutral, AlwaysCrit, Stream).Damage, Base * AlwaysCrit.CritMultiplier);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMissChanceTest, "PT.Gameplay.Combat.MissChance", PTCombatTest::Flags)

bool FPTMissChanceTest::RunTest(const FString& Parameters)
{
	FPTDamageTuning Tuning; // project defaults: base 1, min 0.05, max 1
	TestEqual(TEXT("Equal accuracy and evasion: the base chance"), PTDamageMath::HitChance(100.f, 100.f, Tuning), 1.f);
	TestEqual(TEXT("Evasion 10x: 10% to hit"), PTDamageMath::HitChance(100.f, 1000.f, Tuning), 0.1f);
	TestEqual(TEXT("Evasion 100x: clamped to the minimum"), PTDamageMath::HitChance(100.f, 10000.f, Tuning), Tuning.MinHitChance);
	TestEqual(TEXT("Accuracy 10x: clamped to the maximum"), PTDamageMath::HitChance(1000.f, 100.f, Tuning), Tuning.MaxHitChance);

	// High evasion misses most of the time, at the rate the formula says.
	Tuning.CritChance = 0.f;
	FPTDamageInputs Inputs;
	Inputs.Power = 40.f;
	Inputs.Attack = 20.f;
	Inputs.Defense = 20.f;
	Inputs.Accuracy = 100.f;
	Inputs.Evasion = 1000.f;
	FRandomStream Stream(42);
	constexpr int32 Rolls = 2000;
	int32 Misses = 0;
	for (int32 Roll = 0; Roll < Rolls; ++Roll)
	{
		const FPTDamageResult Result = PTDamageMath::Resolve(Inputs, Tuning, Stream);
		if (!Result.bHit)
		{
			++Misses;
			TestEqual(TEXT("A miss deals nothing"), Result.Damage, 0.f);
		}
	}
	const float MissRate = static_cast<float>(Misses) / Rolls;
	TestTrue(FString::Printf(TEXT("Miss rate %.3f is 0.9 +- 0.03"), MissRate), FMath::IsNearlyEqual(MissRate, 0.9f, 0.03f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTHostilityTest, "PT.Gameplay.Combat.Hostility", PTCombatTest::Flags)

bool FPTHostilityTest::RunTest(const FString& Parameters)
{
	// Stand-in objects for bodies and players: only their identity matters to the rule.
	const UObject* PlayerA = GetDefault<UPTCombatSettings>();
	const UObject* PlayerB = GetDefault<UPTGE_Damage>();
	const AActor* BodyA = GetDefault<AActor>();
	const AActor* BodyB = GetDefault<APawn>();

	FPTHostilityInfo TrainerA{ BodyA, EPTFaction::Player, PlayerA, 0 };
	FPTHostilityInfo TrainerB{ BodyB, EPTFaction::Player, PlayerB, 0 };
	FPTHostilityInfo Wild{ nullptr, EPTFaction::Wild, nullptr, 0 };
	FPTHostilityInfo PartnerOfA{ nullptr, EPTFaction::Player, PlayerA, 0 };

	TestTrue(TEXT("The world can hurt anyone"), UPTHostility::CanDamageInfo(nullptr, TrainerA));
	TestFalse(TEXT("A body never hurts itself"), UPTHostility::CanDamageInfo(&TrainerA, TrainerA));
	TestTrue(TEXT("A trainer can hurt a wild creature"), UPTHostility::CanDamageInfo(&TrainerA, Wild));
	TestTrue(TEXT("A wild creature can hurt a trainer"), UPTHostility::CanDamageInfo(&Wild, TrainerA));
	TestFalse(TEXT("A trainer can't hurt its own partner (same side)"), UPTHostility::CanDamageInfo(&TrainerA, PartnerOfA));
	TestFalse(TEXT("Players can't hurt each other without a duel, arena or ranked"), UPTHostility::CanDamageInfo(&TrainerA, TrainerB));
	TestFalse(TEXT("Wild creatures don't fight each other"), UPTHostility::CanDamageInfo(&Wild, Wild));

	// Same group = no, even where the factions would allow it.
	FPTHostilityInfo GroupedTrainer = TrainerA;
	GroupedTrainer.GroupId = 7;
	FPTHostilityInfo GroupedWild = Wild;
	GroupedWild.GroupId = 7;
	TestFalse(TEXT("Members of the same group can't hurt each other"), UPTHostility::CanDamageInfo(&GroupedTrainer, GroupedWild));
	GroupedWild.GroupId = 8;
	TestTrue(TEXT("...but different groups can"), UPTHostility::CanDamageInfo(&GroupedTrainer, GroupedWild));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTargetingRuleTest, "PT.Gameplay.Combat.TargetingRule", PTCombatTest::Flags)

bool FPTTargetingRuleTest::RunTest(const FString& Parameters)
{
	// combate.md §8: a trainer is a target only with no creature in the field, and attacks never reach a covered one.
	const UObject* PlayerA = GetDefault<UPTCombatSettings>();
	const UObject* PlayerB = GetDefault<UPTGE_Damage>();
	const AActor* BodyA = GetDefault<AActor>();
	const AActor* BodyB = GetDefault<APawn>();

	FPTHostilityInfo BareTrainer{ BodyA, EPTFaction::Player, PlayerA, 0 };
	BareTrainer.Kind = EPTBodyKind::Trainer;
	FPTHostilityInfo CoveredTrainer = BareTrainer;
	CoveredTrainer.bHasActiveCreature = true;
	FPTHostilityInfo PartnerOfA{ nullptr, EPTFaction::Player, PlayerA, 0 };
	PartnerOfA.Kind = EPTBodyKind::Creature;
	FPTHostilityInfo CreatureOfB{ BodyB, EPTFaction::Player, PlayerB, 0 };
	CreatureOfB.Kind = EPTBodyKind::Creature;
	FPTHostilityInfo Wild{ nullptr, EPTFaction::Wild, nullptr, 0 };
	Wild.Kind = EPTBodyKind::Creature;

	TestTrue(TEXT("A wild creature can target a trainer with no creature out"), UPTHostility::CanTargetInfo(&Wild, BareTrainer));
	TestFalse(TEXT("...but not a trainer whose creature is out"), UPTHostility::CanTargetInfo(&Wild, CoveredTrainer));
	TestTrue(TEXT("A wild creature can target a partner"), UPTHostility::CanTargetInfo(&Wild, PartnerOfA));
	TestTrue(TEXT("A partner can target a wild creature"), UPTHostility::CanTargetInfo(&PartnerOfA, Wild));
	TestFalse(TEXT("Another player's creature can't target a trainer (no PvP yet)"), UPTHostility::CanTargetInfo(&CreatureOfB, BareTrainer));
	TestFalse(TEXT("Targeting needs a chooser"), UPTHostility::CanTargetInfo(nullptr, BareTrainer));

	TestFalse(TEXT("Attacks never reach a covered trainer"), UPTHostility::CanDamageInfo(&Wild, CoveredTrainer));
	TestTrue(TEXT("World damage still reaches a covered trainer (open, combate.md §8)"), UPTHostility::CanDamageInfo(nullptr, CoveredTrainer));
	FPTHostilityInfo CoveredCreature = Wild;
	CoveredCreature.bHasActiveCreature = true;
	TestTrue(TEXT("The flag only shields trainers"), UPTHostility::CanDamageInfo(&PartnerOfA, CoveredCreature));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTHazardSourceTest, "PT.Gameplay.Combat.HazardSource", PTCombatTest::Flags)

bool FPTHazardSourceTest::RunTest(const FString& Parameters)
{
	// combate.md §8: the source decides. A creature's damage is an attack even through a field it cast; damage with no
	// instigator is a level hazard and hits anyone on it, a covered trainer included.
	FPTTestWorld TestWorld;
	AActor* Creature = TestWorld.SpawnAbilityActor()->GetOwner();
	AActor* FireField = TestWorld.World->SpawnActor<AActor>(); // the actor the creature's move left on the ground
	AActor* Lava = TestWorld.World->SpawnActor<AActor>();      // a hazard placed in the map

	FPTHostilityInfo CoveredTrainer{ GetDefault<AActor>(), EPTFaction::Player, GetDefault<UPTCombatSettings>(), 0 };
	CoveredTrainer.Kind = EPTBodyKind::Trainer;
	CoveredTrainer.bHasActiveCreature = true;

	FGameplayEffectContextHandle FieldContext(UAbilitySystemGlobals::Get().AllocGameplayEffectContext());
	FieldContext.AddInstigator(Creature, FireField);
	const AActor* FieldAttacker = PTCombat::GetAttacker(FieldContext);
	TestEqual(TEXT("A creature's fire field attacks as that creature"), FieldAttacker, static_cast<const AActor*>(Creature));
	const FPTHostilityInfo FieldInfo = UPTHostility::GetInfo(FieldAttacker);
	TestFalse(TEXT("A creature-instigated field never hits a covered trainer"),
		UPTHostility::CanDamageInfo(FieldAttacker ? &FieldInfo : nullptr, CoveredTrainer));

	FGameplayEffectContextHandle LavaContext(UAbilitySystemGlobals::Get().AllocGameplayEffectContext());
	LavaContext.AddInstigator(nullptr, Lava);
	const AActor* LavaAttacker = PTCombat::GetAttacker(LavaContext);
	TestNull(TEXT("A placed hazard has no attacker (the world)"), LavaAttacker);
	TestTrue(TEXT("A level hazard hits a covered trainer"), UPTHostility::CanDamageInfo(nullptr, CoveredTrainer));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTInCombatExpiresTest, "PT.Gameplay.Combat.InCombatExpires", PTCombatTest::Flags)

bool FPTInCombatExpiresTest::RunTest(const FString& Parameters)
{
	const float Duration = GetDefault<UPTCombatSettings>()->InCombatDuration;
	FPTTestWorld TestWorld;
	UAbilitySystemComponent* ASC = TestWorld.SpawnAbilityActor();
	AActor* Body = ASC->GetOwner();

	TestFalse(TEXT("Not in combat at first"), UPTCombatLibrary::IsInCombat(Body));
	PTCombat::ApplyInCombat(*ASC);
	TestTrue(TEXT("In combat after an attack"), UPTCombatLibrary::IsInCombat(Body));

	TestWorld.TickWorld(Duration * 0.5f);
	PTCombat::ApplyInCombat(*ASC); // a second attack restarts the timer
	TestEqual(TEXT("One stack only"), ASC->GetGameplayEffectCount(UPTGE_InCombat::StaticClass(), nullptr), 1);

	TestWorld.TickWorld(Duration * 0.9f);
	TestTrue(TEXT("Still in combat: the second attack refreshed the duration"), UPTCombatLibrary::IsInCombat(Body));

	TestWorld.TickWorld(Duration * 0.2f);
	TestFalse(TEXT("Out of combat after the duration"), UPTCombatLibrary::IsInCombat(Body));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDamagePipelineTest, "PT.Gameplay.Combat.Pipeline", PTCombatTest::Flags)

bool FPTDamagePipelineTest::RunTest(const FString& Parameters)
{
	using namespace PTCombatTest;
	FScopedCombatSettings Settings;
	Settings->BaseHitChance = 1.f;
	Settings->MaxHitChance = 1.f;
	Settings->MinHitChance = 0.f;
	Settings->CritChance = 0.f;
	Settings->VarianceMin = 1.f;
	Settings->VarianceMax = 1.f;
	Settings->DamageScale = 0.5f;

	FPTTestWorld TestWorld;
	// A wild body attacks a trainer: hostility is decided by the instigator (combate.md §8), so the pair must be enemies.
	UAbilitySystemComponent* Attacker = TestWorld.SpawnAbilityActor();
	UAbilitySystemComponent* Victim = SpawnTrainer(TestWorld);
	if (!TestNotNull(TEXT("The trainer has an ability system"), Victim))
	{
		return false;
	}
	SetupFighter(Attacker);
	SetStat(Victim, UPTVitalSet::GetMaxHealthAttribute(), 100.f);
	SetStat(Victim, UPTVitalSet::GetHealthAttribute(), 100.f);
	SetStat(Victim, UPTDefenseSet::GetDefenseAttribute(), 20.f);
	SetStat(Victim, UPTDefenseSet::GetEvasionAttribute(), 100.f);

	TArray<FPTDamagedEvent> Damaged;
	TArray<FPTDefeatedEvent> Defeated;
	UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(TestWorld.World);
	if (!TestNotNull(TEXT("The event bus exists in a game world"), Events))
	{
		return false;
	}
	const FDelegateHandle DamagedHandle = Events->OnDamaged().AddLambda([&Damaged](const FPTDamagedEvent& Event) { Damaged.Add(Event); });
	const FDelegateHandle DefeatedHandle = Events->OnDefeated().AddLambda([&Defeated](const FPTDefeatedEvent& Event) { Defeated.Add(Event); });

	// A sure hit: 40 x 20/20 x 0.5 = 20 (no type chart in a bare world: x1).
	Attack(Attacker, Victim, 40.f, PTTags::Type_Fire);
	TestEqual(TEXT("A hit lowers Health"), Victim->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 80.f);
	TestEqual(TEXT("IncomingDamage is reset"), Victim->GetNumericAttribute(UPTVitalSet::GetIncomingDamageAttribute()), 0.f);
	TestTrue(TEXT("The victim is in combat"), UPTCombatLibrary::IsInCombat(Victim->GetOwner()));
	TestTrue(TEXT("The attacker is in combat"), UPTCombatLibrary::IsInCombat(Attacker->GetOwner()));
	if (TestEqual(TEXT("One Damaged event"), Damaged.Num(), 1))
	{
		TestFalse(TEXT("...a hit"), Damaged[0].bMiss);
		TestEqual(TEXT("...of 20"), Damaged[0].Damage, 20.f);
		TestTrue(TEXT("...with the move type"), Damaged[0].MoveType == PTTags::Type_Fire);
	}

	// A sure miss: no accuracy.
	SetStat(Attacker, UPTOffenseSet::GetAccuracyAttribute(), 0.f);
	Attack(Attacker, Victim, 40.f, PTTags::Type_Fire);
	TestEqual(TEXT("A miss leaves Health alone"), Victim->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 80.f);
	if (TestEqual(TEXT("A second Damaged event"), Damaged.Num(), 2))
	{
		TestTrue(TEXT("...a miss"), Damaged[1].bMiss);
	}
	TestTrue(TEXT("A miss still counts as combat"), UPTCombatLibrary::IsInCombat(Victim->GetOwner()));
	TestEqual(TEXT("No defeat yet"), Defeated.Num(), 0);

	// A lethal hit.
	SetStat(Attacker, UPTOffenseSet::GetAccuracyAttribute(), 100.f);
	Attack(Attacker, Victim, 1000.f, PTTags::Type_Fire);
	TestEqual(TEXT("Health stops at 0"), Victim->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 0.f);
	TestEqual(TEXT("Defeated is published once"), Defeated.Num(), 1);

	// The dead take nothing.
	Victim->AddLooseGameplayTag(PTTags::State_Dead);
	const int32 EventsBefore = Damaged.Num();
	Attack(Attacker, Victim, 40.f, PTTags::Type_Fire);
	TestEqual(TEXT("No attack resolves against the dead"), Damaged.Num(), EventsBefore);

	Events->OnDamaged().Remove(DamagedHandle);
	Events->OnDefeated().Remove(DefeatedHandle);
	return true;
}

/**
 * ADR-006: damage with no attacker (traps, status ticks, lava, debug) never rolls accuracy and always hits for its
 * Power; only a creature's attack (Damage.Attack) rolls accuracy vs evasion. Reaching 0 Health kills the trainer.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTWorldDamageTest, "PT.Gameplay.Combat.WorldDamage", PTCombatTest::Flags)

bool FPTWorldDamageTest::RunTest(const FString& Parameters)
{
	using namespace PTCombatTest;

	// 1. The formula: nothing to dodge, no attacker stats.
	FPTDamageTuning Tuning = FixedTuning();
	Tuning.MinHitChance = 0.f;
	FPTDamageInputs World;
	World.bAttack = false;
	World.Power = 40.f;
	World.Accuracy = 0.f;       // no attacker: nothing captured
	World.Evasion = 100000.f;   // an attack would never land
	World.Attack = 0.f;
	World.Defense = 500.f;
	FRandomStream Stream(1234);
	bool bAlwaysHit = true;
	for (int32 Roll = 0; Roll < 100; ++Roll)
	{
		const FPTDamageResult Result = PTDamageMath::Resolve(World, Tuning, Stream);
		bAlwaysHit &= Result.bHit && FMath::IsNearlyEqual(Result.Damage, 40.f);
	}
	TestTrue(TEXT("World damage always hits for its Power (100 rolls, huge evasion, no accuracy)"), bAlwaysHit);
	World.Effectiveness = 2.f;
	TestEqual(TEXT("The type chart still applies"), PTDamageMath::Resolve(World, Tuning, Stream).Damage, 80.f);
	World.Effectiveness = 0.f;
	const FPTDamageResult Immune = PTDamageMath::Resolve(World, Tuning, Stream);
	TestTrue(TEXT("Immune: a hit that deals 0"), Immune.bHit && Immune.Damage == 0.f);

	FPTDamageInputs AttackInputs = World;
	AttackInputs.bAttack = true;
	AttackInputs.Effectiveness = 1.f;
	TestFalse(TEXT("The same numbers as an attack roll accuracy (and miss)"), PTDamageMath::Resolve(AttackInputs, Tuning, Stream).bHit);

	// 2. A real trainer in a game world: the world spec, the vital set, the Defeated event and the game mode's death.
	FScopedCombatSettings Settings;
	Settings->VarianceMin = 1.f;
	Settings->VarianceMax = 1.f;
	FPTTestWorld TestWorld;
	// The game mode listens to Defeated from BeginPlay. The bare test world has no authority game mode, so its world
	// settings never announce begin play and spawned actors don't get it by themselves (the real game: AGameMode::StartPlay).
	APTGameMode* GameMode = TestWorld.World->SpawnActor<APTGameMode>();
	if (GameMode && !GameMode->HasActorBegunPlay())
	{
		GameMode->DispatchBeginPlay();
	}
	TestTrue(TEXT("The game mode has begun play (it subscribes to Defeated there)"), GameMode && GameMode->HasActorBegunPlay());
	int32 DefeatedCount = 0;
	UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(TestWorld.World);
	const FDelegateHandle DefeatedHandle = Events ? Events->OnDefeated().AddLambda([&DefeatedCount](const FPTDefeatedEvent&) { ++DefeatedCount; }) : FDelegateHandle();
	ON_SCOPE_EXIT
	{
		if (Events)
		{
			Events->OnDefeated().Remove(DefeatedHandle);
		}
	};
	APTPlayerController* Controller = TestWorld.World->SpawnActor<APTPlayerController>();
	FActorSpawnParameters StateParams;
	StateParams.Owner = Controller;
	APTPlayerState* PlayerState = TestWorld.World->SpawnActor<APTPlayerState>(StateParams);
	Controller->SetPlayerState(PlayerState);
	APTTrainerCharacter* Trainer = TestWorld.World->SpawnActor<APTTrainerCharacter>();
	Controller->Possess(Trainer);

	UAbilitySystemComponent* ASC = Trainer->GetAbilitySystemComponent();
	if (!TestNotNull(TEXT("The trainer uses its PlayerState's ability system"), ASC) || !TestTrue(TEXT("...the PlayerState's"), ASC == PlayerState->GetAbilitySystemComponent()))
	{
		return false;
	}
	SetStat(ASC, UPTDefenseSet::GetEvasionAttribute(), 100000.f);
	const float StartHealth = ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
	TestTrue(TEXT("The trainer starts alive"), StartHealth > 30.f * GetDefault<UPTCombatSettings>()->WorldDamageScale && !UPTCombatLibrary::IsDead(Trainer));

	for (int32 Hit = 0; Hit < 3; ++Hit)
	{
		const FGameplayEffectSpecHandle Spec = PTCombat::MakeWorldDamageSpec(*ASC, 10.f, PTTags::Type_Normal, false);
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
	// World damage is Power x WorldDamageScale (the scale that keeps it in step with the health pools).
	const float WorldScale = GetDefault<UPTCombatSettings>()->WorldDamageScale;
	TestEqual(TEXT("Three world hits of 10 all land, whatever the evasion"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), StartHealth - 30.f * WorldScale);
	TestFalse(TEXT("Still alive"), UPTCombatLibrary::IsDead(Trainer));

	const FGameplayEffectSpecHandle Lethal = PTCombat::MakeWorldDamageSpec(*ASC, 10000.f, PTTags::Type_Normal, false);
	ASC->ApplyGameplayEffectSpecToSelf(*Lethal.Data.Get());
	TestEqual(TEXT("Health stops at 0"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 0.f);
	TestEqual(TEXT("Defeated is published once"), DefeatedCount, 1);
	TestTrue(TEXT("Reaching 0 Health kills the trainer (State.Dead)"), UPTCombatLibrary::IsDead(Trainer));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTEventBusTest, "PT.Gameplay.Events.Bus", PTCombatTest::Flags)

bool FPTEventBusTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(TestWorld.World);
	if (!TestNotNull(TEXT("The event bus exists"), Events))
	{
		return false;
	}
	int32 Received = 0;
	const FDelegateHandle Handle = Events->OnDefeated().AddLambda([&Received](const FPTDefeatedEvent&) { ++Received; });
	Events->Publish(FPTDefeatedEvent());
	TestEqual(TEXT("A subscriber receives the event"), Received, 1);

	int32 OtherType = 0;
	const FDelegateHandle OtherHandle = Events->OnDamaged().AddLambda([&OtherType](const FPTDamagedEvent&) { ++OtherType; });
	Events->Publish(FPTDefeatedEvent());
	TestEqual(TEXT("Events are typed: a Damaged subscriber doesn't hear Defeated"), OtherType, 0);

	Events->OnDefeated().Remove(Handle);
	Events->Publish(FPTDefeatedEvent());
	TestEqual(TEXT("After unsubscribing, nothing arrives"), Received, 2);
	Events->OnDamaged().Remove(OtherHandle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTManaRegenTest, "PT.Gameplay.GAS.ManaRegen", PTCombatTest::Flags)

bool FPTManaRegenTest::RunTest(const FString& Parameters)
{
	const float Period = GetDefault<UPTCombatSettings>()->RegenTickPeriod;
	FPTTestWorld TestWorld;
	UAbilitySystemComponent* ASC = TestWorld.SpawnAbilityActor();
	ASC->SetNumericAttributeBase(UPTManaSet::GetMaxManaAttribute(), 50.f);
	ASC->SetNumericAttributeBase(UPTManaSet::GetManaAttribute(), 10.f);
	ASC->SetNumericAttributeBase(UPTManaSet::GetManaRegenAttribute(), 5.f);

	PTCombat::ApplyPassiveEffects(*ASC);
	TestEqual(TEXT("No regen on application"), ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()), 10.f);

	// Mid-period check: independent of when in the first frame the period timer starts.
	TestWorld.TickWorld(Period * 3.5f);
	TestEqual(TEXT("3 ticks of 5 mana"), ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()), 25.f);

	TestWorld.TickWorld(Period * 20.f);
	TestEqual(TEXT("Regen stops at MaxMana"), ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()), 50.f);

	// A trainer has no MP (combate.md §7, ADR-011): no regen effect, and a heal touches Health only.
	UAbilitySystemComponent* Trainer = TestWorld.SpawnTrainerAbilityActor();
	PTCombat::ApplyPassiveEffects(*Trainer);
	TestEqual(TEXT("No mana regen on a body without a mana set"), Trainer->GetActiveEffects(FGameplayEffectQuery::MakeQuery_MatchAnyEffectTags(FGameplayTagContainer())).FilterByPredicate([Trainer](const FActiveGameplayEffectHandle& Handle) { const FActiveGameplayEffect* Active = Trainer->GetActiveGameplayEffect(Handle); return Active && Active->Spec.Def && Active->Spec.Def->IsA<UPTGE_ManaRegen>(); }).Num(), 0);
	Trainer->SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), 100.f);
	PTCombat::RestoreVitals(*Trainer);
	TestEqual(TEXT("A heal fills Health without a mana set"), Trainer->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 100.f);

	// Health comes back out of combat (night item 42) and waits while fighting.
	const float PerTick = 100.f * GetDefault<UPTCombatSettings>()->HealthRegenPerTick;
	Trainer->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), 50.f);
	TestWorld.TickWorld(Period * 3.5f);
	TestEqual(TEXT("3 ticks out of combat"), Trainer->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 50.f + 3.f * PerTick);
	Trainer->AddLooseGameplayTag(PTTags::State_InCombat);
	const float InFight = Trainer->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
	TestWorld.TickWorld(Period * 3.f);
	TestEqual(TEXT("Nothing comes back in combat"), Trainer->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), InFight);
	Trainer->RemoveLooseGameplayTag(PTTags::State_InCombat);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
