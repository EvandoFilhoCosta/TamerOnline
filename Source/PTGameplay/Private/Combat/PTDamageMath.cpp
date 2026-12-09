// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTDamageMath.h"

float PTDamageMath::HitChance(float Accuracy, float Evasion, const FPTDamageTuning& Tuning)
{
	// No evasion at all can't be dodged; the clamp still applies (Max may be below 1).
	const float Raw = Evasion > UE_KINDA_SMALL_NUMBER ? Tuning.BaseHitChance * Accuracy / Evasion : TNumericLimits<float>::Max();
	return FMath::Clamp(Raw, Tuning.MinHitChance, Tuning.MaxHitChance);
}

FPTDamageResult PTDamageMath::Resolve(const FPTDamageInputs& Inputs, const FPTDamageTuning& Tuning, FRandomStream& Stream)
{
	FPTDamageResult Result;

	// Environmental damage has no attacker: nothing to dodge, no attacker stats (ADR-006). It deals its Power.
	if (!Inputs.bAttack)
	{
		Result.bHit = true;
		Result.HitChance = 1.f;
		Result.Variance = Stream.FRandRange(FMath::Min(Tuning.VarianceMin, Tuning.VarianceMax), FMath::Max(Tuning.VarianceMin, Tuning.VarianceMax));
		if (Inputs.Effectiveness > 0.f)
		{
			Result.Damage = FMath::Max(Inputs.Power * Tuning.WorldDamageScale * Inputs.Effectiveness * Result.Variance, Tuning.MinDamage);
		}
		return Result;
	}

	Result.HitChance = HitChance(Inputs.Accuracy, Inputs.Evasion, Tuning);
	Result.HitRoll = Stream.GetFraction();
	Result.bHit = Result.HitRoll < Result.HitChance;
	if (!Result.bHit)
	{
		return Result;
	}

	Result.bCritical = Stream.GetFraction() < Tuning.CritChance;
	Result.Variance = Stream.FRandRange(FMath::Min(Tuning.VarianceMin, Tuning.VarianceMax), FMath::Max(Tuning.VarianceMin, Tuning.VarianceMax));
	if (Inputs.Effectiveness <= 0.f)
	{
		return Result; // immune: a hit, but no damage
	}

	const float Damage = Inputs.Power * (Inputs.Attack / FMath::Max(Inputs.Defense, 1.f)) * Tuning.DamageScale
		* Inputs.Effectiveness
		* (Inputs.bSameType ? Tuning.SameTypeBonus : 1.f)
		* (Result.bCritical ? Tuning.CritMultiplier : 1.f)
		* Result.Variance;
	Result.Damage = FMath::Max(Damage, Tuning.MinDamage);
	return Result;
}
