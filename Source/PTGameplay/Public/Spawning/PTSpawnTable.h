// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Creatures/PTCreatureTypes.h"
#include "PTSpawnTable.generated.h"

/** One species a spawn zone can produce (Vol. 2 ch. 8.1). */
USTRUCT(BlueprintType)
struct FPTSpawnEntry
{
	GENERATED_BODY()

	/** UPTSpeciesData::SpeciesId (ADR-012). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "1"))
	int32 SpeciesId = 0;

	/** Relative chance once every entry's MinAlive is met. 0 = only its MinAlive. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/** At least this many alive at any time (filled first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MinAlive = 0;

	/** Chance (0-1) that a new one of this species is a Leader (ADR-019), while the zone has fewer than MaxLeaders. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "1"))
	float LeaderChance = 0.f;
};

/**
 * What a spawn zone produces (Vol. 2 ch. 8.1, docs/gdd/criaturas.md §11): species with weights and minimums, how many
 * stay alive, how fast a fainted one is replaced. Data, read by APTSpawnZone on the server.
 * Empty zones sleep (M2 S7, ch. 8.1): with no player within WakeDistance for SleepDelay, the zone removes its creatures;
 * it refills when a player comes back. The leash is the brain's (UPTCreatureSettings). Each entry has its Leader chance,
 * the table a cap on Leaders (ADR-019); the other variants come later.
 * No level range: creatures have no level.
 */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTSpawnTable : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TArray<FPTSpawnEntry> Entries;

	/** The most creatures of this zone alive at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "1"))
	int32 MaxAlive = 5;

	/** The most Leaders of this zone alive at once (ADR-019). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MaxLeaders = 1;

	/**
	 * Variants by kill count (Vol. 2 ch. 9): after this many defeats **of one species** in this zone, the next creature
	 * of that species it makes is a mini-boss (0 = never). One alive at a time; the count starts again when it is born.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MiniBossKills = 0;

	/** After this many defeats **of any species** in this zone, the next creature it makes is a Shadow captain (0 = never). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 CaptainShadowKills = 0;

	/**
	 * Chance (0-1) that a creature of this zone spawns shiny (Vol. 2 ch. 9: a small chance set per spawn area). Rolled
	 * on the server and logged (F15).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "1"))
	float ShinyChance = 0.f;

	/** Seconds from a creature fainting to its replacement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float RespawnDelay = 8.f;

	/** A player this close (cm) keeps the zone awake. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float WakeDistance = 3000.f;

	/** With no player near for this long (s), the zone sleeps: its creatures are removed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float SleepDelay = 10.f;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

namespace PTSpawn
{
	/**
	 * The species to spawn next, or 0 for none: first the entry furthest below its MinAlive (in list order), then a
	 * weighted roll with Stream, as long as TotalAlive < MaxAlive.
	 */
	PTGAMEPLAY_API int32 PickNext(const UPTSpawnTable& Table, const TMap<int32, int32>& AliveBySpecies, int32 TotalAlive, FRandomStream& Stream);

	/** True when the new creature is a Leader: under MaxLeaders, then one roll of Stream against LeaderChance. */
	PTGAMEPLAY_API bool RollLeader(float LeaderChance, int32 LeadersAlive, int32 MaxLeaders, FRandomStream& Stream);

	/**
	 * The variant a kill count asks for (pure): a Shadow captain when the zone's defeats reached CaptainShadowKills and
	 * none is alive; else a mini-boss when this species' defeats reached MiniBossKills and none is alive; else Normal.
	 * The captain comes first: it is the rarer one.
	 */
	PTGAMEPLAY_API EPTCreatureVariant PickCountVariant(const UPTSpawnTable& Table, int32 SpeciesKills, int32 ZoneKills, bool bMiniBossAlive, bool bCaptainAlive);

	/**
	 * A spot for a creature spawned by command (pure): Desired, unless something in Taken stands within MinGap of it;
	 * then it steps around Center (40 degrees at a time, at most eight times) until the spot is free.
	 */
	PTGAMEPLAY_API FVector FindFreeSpot(const FVector& Desired, const FVector& Center, TConstArrayView<FVector> Taken, float MinGap);

	/** What a zone does after one more second of looking for players (book 8.1). */
	enum class EZoneChange : uint8 { None, Wake, Sleep };

	/**
	 * A zone's sleep rule (pure): a player within its wake distance keeps it awake (and wakes it); SleepDelay seconds
	 * with none puts it to sleep, once. SecondsWithoutPlayers is the zone's own clock, advanced here by one second.
	 */
	PTGAMEPLAY_API EZoneChange UpdateSleep(bool bPlayerNear, bool bAsleep, float SleepDelay, float& SecondsWithoutPlayers);
}
