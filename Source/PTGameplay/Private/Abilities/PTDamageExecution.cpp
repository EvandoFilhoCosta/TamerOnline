// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTDamageExecution.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTDamageMath.h"
#include "Combat/PTHostility.h"
#include "Combat/PTTypeChart.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Engine/GameInstance.h"

namespace PTDamageExecutionPrivate
{
	/** Attacker stats are captured when the attack is made; the victim's are read when it lands. */
	struct FCaptures
	{
		FGameplayEffectAttributeCaptureDefinition Attack{ UPTOffenseSet::GetAttackAttribute(), EGameplayEffectAttributeCaptureSource::Source, true };
		FGameplayEffectAttributeCaptureDefinition SpAttack{ UPTOffenseSet::GetSpAttackAttribute(), EGameplayEffectAttributeCaptureSource::Source, true };
		FGameplayEffectAttributeCaptureDefinition Accuracy{ UPTOffenseSet::GetAccuracyAttribute(), EGameplayEffectAttributeCaptureSource::Source, true };
		FGameplayEffectAttributeCaptureDefinition Defense{ UPTDefenseSet::GetDefenseAttribute(), EGameplayEffectAttributeCaptureSource::Target, false };
		FGameplayEffectAttributeCaptureDefinition SpDefense{ UPTDefenseSet::GetSpDefenseAttribute(), EGameplayEffectAttributeCaptureSource::Target, false };
		FGameplayEffectAttributeCaptureDefinition Evasion{ UPTDefenseSet::GetEvasionAttribute(), EGameplayEffectAttributeCaptureSource::Target, false };

		static const FCaptures& Get()
		{
			static const FCaptures Captures;
			return Captures;
		}
	};

	float Capture(const FGameplayEffectCustomExecutionParameters& Params, const FGameplayEffectAttributeCaptureDefinition& Def,
		const FAggregatorEvaluateParameters& Eval)
	{
		float Value = 0.f;
		Params.AttemptCalculateCapturedAttributeMagnitude(Def, Eval, Value);
		return FMath::Max(Value, 0.f);
	}

	float GetEffectiveness(const AActor* Victim, const FGameplayTag& MoveType, const FGameplayTagContainer& VictimTags)
	{
		if (!MoveType.IsValid())
		{
			return 1.f; // typeless damage
		}
		const UGameInstance* GameInstance = Victim ? Victim->GetGameInstance() : nullptr;
		UPTCombatDataSubsystem* CombatData = GameInstance ? GameInstance->GetSubsystem<UPTCombatDataSubsystem>() : nullptr;
		return CombatData ? CombatData->GetTypeChart().GetEffectiveness(MoveType, VictimTags) : 1.f;
	}
}

UPTDamageExecution::UPTDamageExecution()
{
	using namespace PTDamageExecutionPrivate;
	const FCaptures& Captures = FCaptures::Get();
	RelevantAttributesToCapture.Add(Captures.Attack);
	RelevantAttributesToCapture.Add(Captures.SpAttack);
	RelevantAttributesToCapture.Add(Captures.Accuracy);
	RelevantAttributesToCapture.Add(Captures.Defense);
	RelevantAttributesToCapture.Add(Captures.SpDefense);
	RelevantAttributesToCapture.Add(Captures.Evasion);
}

void UPTDamageExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	using namespace PTDamageExecutionPrivate;

	UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();
	UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
	AActor* Victim = TargetASC ? TargetASC->GetAvatarActor() : nullptr;
	if (!Victim)
	{
		return;
	}
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	const FGameplayEffectContextHandle Context = Spec.GetContext();
	// By source (combate.md §8): the instigator's body attacks; no instigator is a level hazard (the world).
	const AActor* Attacker = PTCombat::GetAttacker(Context);

	// 1. Who may hurt whom (F9): always the first question.
	if (!UPTHostility::CanDamage(Attacker, Victim))
	{
		UE_LOG(LogPTGameplay, Verbose, TEXT("Damage: %s may not damage %s"), *GetNameSafe(Attacker), *GetNameSafe(Victim));
		return;
	}
	// 2. The dead take nothing.
	if (TargetASC->HasMatchingGameplayTag(PTTags::State_Dead))
	{
		return;
	}

	// 3. Numbers.
	const FCaptures& Captures = FCaptures::Get();
	FAggregatorEvaluateParameters Eval;
	Eval.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	Eval.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	FGameplayTagContainer AssetTags;
	Spec.GetAllAssetTags(AssetTags);
	const bool bSpecial = AssetTags.HasTagExact(PTTags::Damage_Special);
	const FGameplayTag MoveType = PTCombat::GetMoveType(Spec);

	FPTDamageInputs Inputs;
	Inputs.Power = FMath::Max(Spec.GetSetByCallerMagnitude(PTTags::SetByCaller_Damage_Power, /*WarnIfNotFound*/ true, 0.f), 0.f);
	Inputs.Attack = Capture(ExecutionParams, bSpecial ? Captures.SpAttack : Captures.Attack, Eval);
	Inputs.Defense = Capture(ExecutionParams, bSpecial ? Captures.SpDefense : Captures.Defense, Eval);
	Inputs.Accuracy = Capture(ExecutionParams, Captures.Accuracy, Eval);
	Inputs.Evasion = Capture(ExecutionParams, Captures.Evasion, Eval);
	Inputs.Effectiveness = GetEffectiveness(Victim, MoveType, TargetASC->GetOwnedGameplayTags());
	Inputs.bSameType = MoveType.IsValid() && SourceASC && SourceASC->HasMatchingGameplayTag(MoveType);
	// Only a creature's attack rolls accuracy vs evasion; anything else is environmental and always hits (ADR-006).
	Inputs.bAttack = AssetTags.HasTagExact(PTTags::Damage_Attack);

	// Randomness that matters is rolled on the server and logged (CLAUDE.md; F15 adds a persistent log in M4).
	FRandomStream Stream(FMath::Rand());
	const FPTDamageResult Result = PTDamageMath::Resolve(Inputs, GetDefault<UPTCombatSettings>()->MakeTuning(), Stream);
	UE_LOG(LogPTGameplay, Verbose, TEXT("Damage roll: %s -> %s (%s) type %s power %.0f hit %.3f/%.3f %s crit %d var %.3f eff %.2f stab %d = %.1f"),
		Attacker ? *Attacker->GetName() : TEXT("world"), *Victim->GetName(), Inputs.bAttack ? TEXT("attack") : TEXT("environment"),
		*MoveType.ToString(), Inputs.Power,
		Result.HitRoll, Result.HitChance, Result.bHit ? TEXT("HIT") : TEXT("MISS"), Result.bCritical, Result.Variance,
		Inputs.Effectiveness, Inputs.bSameType, Result.Damage);

	// 4. A hit goes through Health (the vital set resolves it once Health is final); anything else resolves here.
	if (Result.Damage > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(UPTVitalSet::GetIncomingDamageAttribute(), EGameplayModOp::AddBase, Result.Damage));
		return;
	}
	FPTAttackOutcome Outcome;
	Outcome.Victim = TargetASC;
	Outcome.Context = Context;
	Outcome.MoveType = MoveType;
	Outcome.bMiss = !Result.bHit;
	Outcome.Effectiveness = Inputs.Effectiveness;
	PTCombat::ResolveAttack(Outcome);
}
