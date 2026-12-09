// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UCurveTable;

/** What adding experience did (pure). */
struct FPTXpResult
{
	int32 Level = 1;
	/** Experience inside Level, toward the next one (0 at the last level). */
	int64 Xp = 0;
	int32 LevelsGained = 0;
};

/**
 * Experience and levels (docs/gdd/progressao.md). The trainer has the level (1 to MaxTrainerLevel) and it is the level
 * that strengthens the partner (the trainer level layer, ADR-005): a creature has no level of its own. Experience
 * comes from the creatures a player owns the defeat of (F10). The creature that was out also keeps its own experience
 * in its record, and every CreatureXpPerMovePoint of it is one more upgrade point for its moves (ADR-024). Pure rules;
 * every number is data (trainer_xp.csv, UPTProgressionSettings).
 */
namespace PTProgression
{
	/** The row of the experience curve table (Tools/unreal/data/trainer_xp.csv): x = level, value = experience to the next. */
	PTGAMEPLAY_API extern const FName XpToNextRow;

	/** Experience from Level to Level + 1, from the curve (rounded, at least 1); 0 at or above MaxLevel. */
	PTGAMEPLAY_API int64 XpToNext(const UCurveTable* Curve, int32 Level, int32 MaxLevel);

	/** Adds Gained to (Level, Xp): levels go up while there is enough, and stop at MaxLevel with no experience left over. */
	PTGAMEPLAY_API FPTXpResult AddXp(int32 Level, int64 Xp, int64 Gained, int32 MaxLevel, TFunctionRef<int64(int32)> NeedOf);

	/** What defeating a creature is worth: its maximum health x PerHealth, at least 1 (a variant's bigger pool pays more by itself). */
	PTGAMEPLAY_API int64 KillXp(float VictimMaxHealth, float PerHealth);

	/**
	 * The trainer's experience inside its level after a faint (progressao.md): LossFraction of it goes, rounded down,
	 * so the level itself is never lost and nothing goes below zero.
	 */
	PTGAMEPLAY_API int64 XpAfterFaint(int64 Xp, float LossFraction);

	/** Upgrade points a creature earns going from OldXp to NewXp, one per PerPoint. */
	PTGAMEPLAY_API int32 MovePointsEarned(int64 OldXp, int64 NewXp, int64 PerPoint);

	/** How far into the level, 0 to 1 (1 at the last level). */
	PTGAMEPLAY_API float Fraction(int64 Xp, int64 Need);
}
