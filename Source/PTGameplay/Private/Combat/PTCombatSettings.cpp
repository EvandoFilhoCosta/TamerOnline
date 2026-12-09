// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTCombatSettings.h"
#include "Combat/PTDamageMath.h"

FPTDamageTuning UPTCombatSettings::MakeTuning() const
{
	FPTDamageTuning Tuning;
	Tuning.BaseHitChance = BaseHitChance;
	Tuning.MinHitChance = MinHitChance;
	Tuning.MaxHitChance = MaxHitChance;
	Tuning.DamageScale = DamageScale;
	Tuning.WorldDamageScale = WorldDamageScale;
	Tuning.CritChance = CritChance;
	Tuning.CritMultiplier = CritMultiplier;
	Tuning.SameTypeBonus = SameTypeBonus;
	Tuning.VarianceMin = VarianceMin;
	Tuning.VarianceMax = VarianceMax;
	Tuning.MinDamage = MinDamage;
	return Tuning;
}
