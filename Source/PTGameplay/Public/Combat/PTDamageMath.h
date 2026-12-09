// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/** The numbers of the damage formula (from UPTCombatSettings; tests build their own). */
struct FPTDamageTuning
{
	float BaseHitChance = 1.f;
	float MinHitChance = 0.05f;
	float MaxHitChance = 1.f;
	float DamageScale = 0.5f;
	/** Environmental damage (no attacker): Power x this. The same scale of numbers as creature attacks (ADR-025 §11). */
	float WorldDamageScale = 1.f;
	float CritChance = 0.0625f;
	float CritMultiplier = 1.5f;
	float SameTypeBonus = 1.5f;
	float VarianceMin = 0.85f;
	float VarianceMax = 1.f;
	float MinDamage = 1.f;
};

/** One attack, already reduced to numbers. */
struct FPTDamageInputs
{
	float Power = 0.f;
	/** Attack or SpAttack of the attacker (by the move's category). */
	float Attack = 0.f;
	/** Defense or SpDefense of the victim. */
	float Defense = 0.f;
	float Accuracy = 0.f;
	float Evasion = 0.f;
	/** Type chart product for the move's type against the victim's types (0 = immune). */
	float Effectiveness = 1.f;
	/** The attacker has the move's type. */
	bool bSameType = false;
	/**
	 * A creature's attack (Damage.Attack). False = environmental damage with no attacker (traps, status ticks, lava,
	 * debug): no hit roll, no attacker stats, no crit, no same-type bonus. Attack, Defense, Accuracy and Evasion are ignored.
	 */
	bool bAttack = true;
};

struct FPTDamageResult
{
	bool bHit = false;
	bool bCritical = false;
	float HitChance = 0.f;
	float HitRoll = 0.f;
	float Variance = 1.f;
	/** 0 on a miss or against an immune victim. */
	float Damage = 0.f;
};

/**
 * The damage formula (ADR-006), pure so it can be tested without a world. The execution feeds it captured attributes
 * and a server-seeded stream.
 * A creature's attack:
 *   hit chance = clamp(BaseHitChance x Accuracy / Evasion, Min, Max), rolled first
 *   damage     = max(MinDamage, Power x Atk / max(Def, 1) x DamageScale x Effectiveness x SameType x Crit x Variance)
 * Environmental damage (no attacker): always hits;
 *   damage     = max(MinDamage, Power x Effectiveness x Variance)
 * Effectiveness 0 (immune) always deals 0.
 */
namespace PTDamageMath
{
	PTGAMEPLAY_API float HitChance(float Accuracy, float Evasion, const FPTDamageTuning& Tuning);
	PTGAMEPLAY_API FPTDamageResult Resolve(const FPTDamageInputs& Inputs, const FPTDamageTuning& Tuning, FRandomStream& Stream);
}
