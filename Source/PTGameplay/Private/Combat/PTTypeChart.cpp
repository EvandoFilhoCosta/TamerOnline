// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTTypeChart.h"
#include "Combat/PTCombatSettings.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"

FPTTypeChart FPTTypeChart::Build(const UDataTable& Table)
{
	FPTTypeChart Chart;
	if (Table.GetRowStruct() != FPTTypeMatchupRow::StaticStruct())
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s does not use FPTTypeMatchupRow; the type chart is empty (all x1)"), *Table.GetName());
		return Chart;
	}

	Table.ForeachRow<FPTTypeMatchupRow>(TEXT("FPTTypeChart::Build"), [&Chart, &Table](const FName& RowName, const FPTTypeMatchupRow& Row)
	{
		if (!Row.AttackType.MatchesTag(PTTags::Type) || !Row.DefenseType.MatchesTag(PTTags::Type))
		{
			UE_LOG(LogPTGameplay, Warning, TEXT("%s row %s: AttackType and DefenseType must be Type.* tags; row skipped"), *Table.GetName(), *RowName.ToString());
			return;
		}
		Chart.Multipliers.Add(MakeTuple(Row.AttackType, Row.DefenseType), FMath::Max(Row.Multiplier, 0.f));
	});
	return Chart;
}

float FPTTypeChart::GetMultiplier(const FGameplayTag& AttackType, const FGameplayTag& DefenseType) const
{
	const float* Found = Multipliers.Find(MakeTuple(AttackType, DefenseType));
	return Found ? *Found : 1.f;
}

float FPTTypeChart::GetEffectiveness(const FGameplayTag& AttackType, const FGameplayTagContainer& DefenderTags) const
{
	float Product = 1.f;
	for (const FGameplayTag& Tag : DefenderTags)
	{
		if (Tag.MatchesTag(PTTags::Type) && Tag != PTTags::Type)
		{
			Product *= GetMultiplier(AttackType, Tag);
		}
	}
	return Product;
}

void UPTCombatDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Preloaded when the game instance starts, so the first hit of a session never waits for a load.
	BuildTypeChart();
}

const FPTTypeChart& UPTCombatDataSubsystem::GetTypeChart()
{
	if (!TypeChart.IsSet())
	{
		BuildTypeChart(); // only if asked before Initialize
	}
	return TypeChart.GetValue();
}

void UPTCombatDataSubsystem::BuildTypeChart()
{
	// Small table, loaded once per game instance.
	const UDataTable* Table = GetDefault<UPTCombatSettings>()->TypeChart.LoadSynchronous();
	if (Table)
	{
		TypeChart = FPTTypeChart::Build(*Table);
		UE_LOG(LogPTGameplay, Log, TEXT("Type chart %s: %d non-neutral matchups"), *Table->GetName(), TypeChart->Num());
	}
	else
	{
		UE_LOG(LogPTGameplay, Error, TEXT("UPTCombatSettings::TypeChart is not set or failed to load (run Tools/unreal/m1_combat_assets.py); every matchup is x1"));
		TypeChart = FPTTypeChart();
	}
}
