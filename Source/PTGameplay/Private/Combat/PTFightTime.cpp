// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTFightTime.h"
#include "Combat/PTDamageMath.h"

float PTFightTime::ExpectedDamage(const FPTFightTimeSide& Attacker, const FPTFightTimeSide& Defender, const FPTFightTimeMove& Move, const FPTDamageTuning& Tuning)
{
	if (Move.Effectiveness <= 0.f || Move.Power <= 0.f)
	{
		return 0.f;
	}
	// The same terms as PTDamageMath::Resolve, with each roll replaced by its mean.
	const float Attack = Move.bSpecial ? Attacker.SpAttack : Attacker.Attack;
	const float Defense = Move.bSpecial ? Defender.SpDefense : Defender.Defense;
	const float MeanVariance = 0.5f * (Tuning.VarianceMin + Tuning.VarianceMax);
	const float CritFactor = 1.f + Tuning.CritChance * (Tuning.CritMultiplier - 1.f);
	const float Damage = Move.Power * (Attack / FMath::Max(Defense, 1.f)) * Tuning.DamageScale * Move.Effectiveness
		* (Move.bSameType ? Tuning.SameTypeBonus : 1.f) * MeanVariance * CritFactor;
	return PTDamageMath::HitChance(Attacker.Accuracy, Defender.Evasion, Tuning) * FMath::Max(Damage, Tuning.MinDamage);
}

float PTFightTime::EstimateSeconds(const FPTFightTimeSide& Attacker, const TArray<FPTFightTimeMove>& Moves, const FPTFightTimeSide& Defender,
	const FPTDamageTuning& Tuning, const FPTFightTimePacing& Pacing)
{
	constexpr float Epsilon = 1e-3f;
	const float Step = FMath::Max(Pacing.ThinkInterval, 0.01f);
	const float RegenPeriod = FMath::Max(Pacing.RegenTickPeriod, 0.01f);
	TArray<float> ReadyAt;
	ReadyAt.Init(0.f, Moves.Num());
	float Mana = Attacker.MaxMana;
	float NextRegen = RegenPeriod;
	float Dealt = 0.f;
	float NextMoveAt = 0.f;
	for (float Time = 0.f; Time <= Pacing.MaxSeconds; Time += Step)
	{
		while (NextRegen <= Time + Epsilon)
		{
			Mana = FMath::Min(Attacker.MaxMana, Mana + Attacker.ManaRegen);
			NextRegen += RegenPeriod;
		}
		// The same order as the wild brain: from the last move down, the Attack (the first) last.
		for (int32 Index = Moves.Num() - 1; Index >= 0 && NextMoveAt <= Time + Epsilon; --Index)
		{
			const FPTFightTimeMove& Move = Moves[Index];
			if (ReadyAt[Index] <= Time + Epsilon && Mana + Epsilon >= Move.ManaCost)
			{
				Mana -= Move.ManaCost;
				ReadyAt[Index] = Time + Move.Cooldown;
				NextMoveAt = Time + Pacing.GlobalCooldown;
				Dealt += ExpectedDamage(Attacker, Defender, Move, Tuning);
				if (Dealt + Epsilon >= Defender.MaxHealth)
				{
					return Time;
				}
				break; // one move per think
			}
		}
	}
	return Pacing.MaxSeconds;
}
