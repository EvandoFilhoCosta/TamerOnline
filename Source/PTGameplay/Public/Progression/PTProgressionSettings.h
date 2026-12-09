// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTProgressionSettings.generated.h"

class UCurveTable;
class UPTTrainerBaseData;

/**
 * Trainer progression data (ADR-005). Values live in DefaultGame.ini [/Script/PTGameplay.PTProgressionSettings].
 * Creatures have no level of their own: their power scales with their trainer's level.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Progression"))
class PTGAMEPLAY_API UPTProgressionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Trainer", meta = (ClampMin = "1"))
	int32 MaxTrainerLevel = 999;

	/** The trainer's base attributes (the first layer; defensive only, ADR-011). */
	UPROPERTY(config, EditAnywhere, Category = "Trainer")
	TSoftObjectPtr<UPTTrainerBaseData> TrainerBaseStats;

	/** Trainer level layer: one row per attribute name, x = level, value = multiplier. A missing row is x1. */
	UPROPERTY(config, EditAnywhere, Category = "Trainer")
	TSoftObjectPtr<UCurveTable> TrainerLevelCurve;

	/** Experience to the next level: the row "XpToNext" (x = level). Source: Tools/unreal/data/trainer_xp.csv (m8_xp_data.py). */
	UPROPERTY(config, EditAnywhere, Category = "Experience")
	TSoftObjectPtr<UCurveTable> TrainerXpCurve;

	/** Defeating a wild creature gives experience to who owns the defeat (off in the battery's server, whose steps count on fixed levels). */
	UPROPERTY(config, EditAnywhere, Category = "Experience")
	bool bKillXp = true;

	/** Experience per point of the defeated creature's maximum health. PROVISIONAL. */
	UPROPERTY(config, EditAnywhere, Category = "Experience", meta = (ClampMin = "0"))
	float KillXpPerMaxHealth = 0.05f;

	/** The part of the experience inside the current level a trainer loses when it faints (PTProgression::XpAfterFaint). */
	UPROPERTY(config, EditAnywhere, Category = "Experience", meta = (ClampMin = "0", ClampMax = "1"))
	float FaintXpLossFraction = 0.05f;

	/** The creature that was out earns one upgrade point for its moves per this much of its own experience. PROVISIONAL. */
	UPROPERTY(config, EditAnywhere, Category = "Experience", meta = (ClampMin = "1"))
	int64 CreatureXpPerMovePoint = 1500;

	int32 ClampTrainerLevel(int32 Level) const { return FMath::Clamp(Level, 1, FMath::Max(1, MaxTrainerLevel)); }

	/** The experience curve, loaded on first use and kept. Null if it is not set or failed to load. */
	const UCurveTable* GetTrainerXpCurve() const;

	/** The trainer level curve, loaded on first use and kept. Null if it is not set or failed to load. */
	const UCurveTable* GetTrainerLevelCurve() const;

	/** The trainer base data, loaded on first use and kept. Null if it is not set or failed to load. */
	const UPTTrainerBaseData* GetTrainerBaseStats() const;

private:
	/** Holds the loaded curve so garbage collection keeps it (settings default objects are never collected). */
	UPROPERTY(Transient)
	TObjectPtr<UCurveTable> LoadedTrainerLevelCurve;

	UPROPERTY(Transient)
	TObjectPtr<UCurveTable> LoadedTrainerXpCurve;

	UPROPERTY(Transient)
	TObjectPtr<UPTTrainerBaseData> LoadedTrainerBaseStats;
};
