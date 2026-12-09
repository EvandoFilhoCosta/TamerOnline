// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PTTypeChart.generated.h"

/**
 * One non-neutral matchup of the type chart (DT_PT_TypeChart). A pair without a row is x1, so the table holds only
 * what differs; the format covers all 18 types. Source of truth: Tools/unreal/data/type_chart.csv.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTTypeMatchupRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type", meta = (Categories = "Type"))
	FGameplayTag AttackType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type", meta = (Categories = "Type"))
	FGameplayTag DefenseType;

	/** 2 = super effective, 0.5 = not very effective, 0 = immune. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type", meta = (ClampMin = "0"))
	float Multiplier = 1.f;
};

/** The type chart as a lookup, built once from the data table. */
struct PTGAMEPLAY_API FPTTypeChart
{
	/** Reads every FPTTypeMatchupRow. Rows whose tags aren't Type.* are skipped with a warning. */
	static FPTTypeChart Build(const UDataTable& Table);

	/** One attacker type against one defender type (1 without a row). */
	float GetMultiplier(const FGameplayTag& AttackType, const FGameplayTag& DefenseType) const;

	/** The product over every Type.* tag of the defender (dual types multiply). 1 for a defender without types. */
	float GetEffectiveness(const FGameplayTag& AttackType, const FGameplayTagContainer& DefenderTags) const;

	int32 Num() const { return Multipliers.Num(); }

private:
	TMap<TPair<FGameplayTag, FGameplayTag>, float> Multipliers;
};

/**
 * Loads combat data once per game instance (server and clients alike), when the game instance starts, and serves it
 * to the damage execution. The type chart comes from UPTCombatSettings::TypeChart.
 */
UCLASS()
class PTGAMEPLAY_API UPTCombatDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** The chart, built in Initialize. Empty (everything x1) if the table is missing, with an error logged once. */
	const FPTTypeChart& GetTypeChart();

private:
	void BuildTypeChart();

	TOptional<FPTTypeChart> TypeChart;
};
