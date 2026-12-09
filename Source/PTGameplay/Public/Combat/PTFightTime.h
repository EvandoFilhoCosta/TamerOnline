// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

struct FPTDamageTuning;

/**
 * Fight time (time to knock out, docs/gdd/combate.md §10): how long one body takes to bring another to 0 HP, estimated
 * from the data (attributes, moves, cooldowns, MP) and the damage formula's numbers. Pure math, used by the balance
 * test PT.Gameplay.Combat.FightTime.References against the design targets in UPTCombatSettings.
 */

/** One side's numbers, already with its layers applied (species base stats, a trainer's base data x its level). */
struct FPTFightTimeSide
{
	float MaxHealth = 1.f;
	float MaxMana = 0.f;
	/** Mana per regen tick. */
	float ManaRegen = 0.f;
	float Attack = 0.f;
	float SpAttack = 0.f;
	float Defense = 0.f;
	float SpDefense = 0.f;
	float Accuracy = 100.f;
	float Evasion = 100.f;
};

/** One equipped move, as the estimate sees it against one defender. */
struct FPTFightTimeMove
{
	float Power = 0.f;
	float ManaCost = 0.f;
	float Cooldown = 0.f;
	/** Special moves use SpAttack against SpDefense. */
	bool bSpecial = false;
	/** The type chart's multiplier against this defender (0 = immune). */
	float Effectiveness = 1.f;
	/** The attacker shares the move's type. */
	bool bSameType = false;
};

/** How often a body may act, and when mana comes back. */
struct FPTFightTimePacing
{
	/** A move is chosen at most this often (the wild brain's think interval). */
	float ThinkInterval = 0.25f;
	/** After any move, no move for this long (UPTCombatSettings::MoveGlobalCooldown). */
	float GlobalCooldown = 0.f;
	float RegenTickPeriod = 1.f;
	/** Give up here (a fight that can't end, e.g. no damage or no MP). */
	float MaxSeconds = 600.f;
};

namespace PTFightTime
{
	/** The mean damage of one use: hit chance x the formula with the mean variance and the expected critical bonus. */
	PTGAMEPLAY_API float ExpectedDamage(const FPTFightTimeSide& Attacker, const FPTFightTimeSide& Defender, const FPTFightTimeMove& Move, const FPTDamageTuning& Tuning);

	/**
	 * Seconds from the first move until the defender's expected HP is gone. Every ThinkInterval the attacker uses its
	 * first move that is off cooldown and affordable, in slot order (the wild brain's rule, ADR-017), and never two
	 * moves closer than GlobalCooldown. Walking, impact delays and projectile flight are left out: it measures the
	 * exchange, not the approach. MaxSeconds if it never ends.
	 */
	PTGAMEPLAY_API float EstimateSeconds(const FPTFightTimeSide& Attacker, const TArray<FPTFightTimeMove>& Moves, const FPTFightTimeSide& Defender,
		const FPTDamageTuning& Tuning, const FPTFightTimePacing& Pacing);
}
