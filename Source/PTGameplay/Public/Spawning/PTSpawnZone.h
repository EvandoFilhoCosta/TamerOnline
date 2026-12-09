// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Creatures/PTCreatureTypes.h"
#include "PTSpawnZone.generated.h"

class APTCreatureCharacter;
class UPTSpawnTable;
struct FPTDefeatedEvent;
struct FStreamableHandle;

/**
 * A place where wild creatures live (Vol. 2 ch. 8.1, docs/gdd/criaturas.md §11). Server only: keeps its table's
 * creatures alive inside Radius, on the navmesh, and replaces each one RespawnDelay seconds after it faints (the body
 * itself is removed by the game mode, ADR-013). The rolls are made on the server and logged.
 * The brain, the leash and sleeping came in M2 S7; Leaders (ADR-019) are rolled per spawn from the table.
 */
UCLASS()
class PTGAMEPLAY_API APTSpawnZone : public AActor
{
	GENERATED_BODY()

public:
	APTSpawnZone();

	/** The creatures of this zone that are alive now (server). */
	int32 GetAliveCount() const;

	/** Server: no player near for SleepDelay, so its creatures are gone (M2 S7). */
	bool IsAsleep() const { return bAsleep; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TSoftObjectPtr<UPTSpawnTable> Table;

	/** The body that is spawned (a creature Blueprint shell); its species comes from the table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TSoftClassPtr<APTCreatureCharacter> CreatureClass;

	/** Creatures appear within this distance of the zone (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float Radius = 600.f;

private:
	void OnAssetsLoaded();
	/** Spawns until the table is satisfied (or a spawn fails). */
	void FillUp();
	bool SpawnOne(int32 SpeciesId, EPTCreatureVariant Variant, bool bShiny);
	int32 CountLeaders() const;
	FVector PickSpawnPoint();
	void HandleDefeated(const FPTDefeatedEvent& Event);
	/** Every second: a player within WakeDistance keeps it awake; SleepDelay without one puts it to sleep. */
	void CheckPlayersNear();
	void Sleep();
	bool bAsleep = false;
	float SecondsWithoutPlayers = 0.f;
	FTimerHandle WakeTimer;

	UPROPERTY(Transient)
	TObjectPtr<const UPTSpawnTable> LoadedTable;

	UPROPERTY(Transient)
	TSubclassOf<APTCreatureCharacter> LoadedClass;

	/** This zone's living creatures and their species. */
	TMap<TWeakObjectPtr<APTCreatureCharacter>, int32> Alive;
	/** Defeats in this zone since its last Shadow captain, and per species since that species' last mini-boss. */
	int32 KillsInZone = 0;
	TMap<int32, int32> KillsBySpecies;
	int32 CountVariant(EPTCreatureVariant Variant) const;

	FRandomStream Stream;
	TSharedPtr<FStreamableHandle> LoadHandle;
	FDelegateHandle DefeatedHandle;
};
