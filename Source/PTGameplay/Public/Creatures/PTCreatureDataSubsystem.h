// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/PrimaryAssetId.h"
#include "PTCreatureDataSubsystem.generated.h"

struct FStreamableHandle;
class UPTLocalCreatureVisuals;
class UPTMoveData;
class UPTSpeciesData;

/**
 * The creature data catalog (ADR-012): species and moves by id, on every machine.
 * - The id → asset map is built from the Asset Registry (the ids are searchable tags), so finding an id loads nothing.
 * - Loading is always asynchronous, through the Asset Manager (rule 6): a region loads its spawn list, a party its
 *   species; with many species, memory holds only those in use.
 */
UCLASS()
class PTGAMEPLAY_API UPTCreatureDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UPTCreatureDataSubsystem* Get(const UObject* WorldContextObject);

	/** The species asset for an id (unloaded is fine); invalid if no species has it. */
	FPrimaryAssetId FindSpeciesAssetId(int32 SpeciesId);

	/** The move asset for an id; invalid if no move has it. */
	FPrimaryAssetId FindMoveAssetId(int32 MoveId);

	bool HasSpecies(int32 SpeciesId) { return FindSpeciesAssetId(SpeciesId).IsValid(); }
	bool HasMove(int32 MoveId) { return FindMoveAssetId(MoveId).IsValid(); }

	/**
	 * Loads species asynchronously; OnLoaded runs when all of them are in memory (at once if they already are). Unknown
	 * ids are skipped. The Asset Manager keeps them loaded.
	 */
	TSharedPtr<FStreamableHandle> RequestSpecies(const TArray<int32>& SpeciesIds, TFunction<void()> OnLoaded);

	TSharedPtr<FStreamableHandle> RequestMoves(const TArray<int32>& MoveIds, TFunction<void()> OnLoaded);

	/** The species if it is loaded, else null (never loads). */
	const UPTSpeciesData* FindLoadedSpecies(int32 SpeciesId);

	const UPTMoveData* FindLoadedMove(int32 MoveId);

	/** Every species id in the catalog (tests, tools). */
	TArray<int32> GetAllSpeciesIds();

#if !UE_BUILD_SHIPPING
	/**
	 * Loads the local placeholder visuals (M2 S3, docs/pipeline/external-art.md) if this machine has them; OnLoaded gets
	 * null when it doesn't (any other machine, any cooked build). Kept loaded afterwards. Not in Shipping.
	 */
	void RequestLocalVisuals(TFunction<void(const UPTLocalCreatureVisuals*)> OnLoaded);

	/** The local placeholder visuals if they are loaded, else null. */
	const UPTLocalCreatureVisuals* GetLocalVisuals() const;

	/** Loads the visuals asset at Path if the Asset Registry knows it; else OnLoaded(null) at once. Tests use any path. */
	static TSharedPtr<FStreamableHandle> LoadLocalVisualsAt(const FSoftObjectPath& Path, TFunction<void(const UPTLocalCreatureVisuals*)> OnLoaded);
#endif

	/** Drops the id maps; the next query rebuilds them (after new data assets appear in the editor). */
	void InvalidateCatalog() { bCatalogBuilt = false; }

private:
	void EnsureCatalog();
	TSharedPtr<FStreamableHandle> RequestAssets(const TArray<FPrimaryAssetId>& AssetIds, TFunction<void()> OnLoaded);

	TMap<int32, FPrimaryAssetId> SpeciesById;
	TMap<int32, FPrimaryAssetId> MovesById;
	bool bCatalogBuilt = false;

#if !UE_BUILD_SHIPPING
	/** Holds the local visuals in memory once loaded. */
	TSharedPtr<FStreamableHandle> LocalVisualsHandle;

	/** Callbacks waiting for the load in flight. */
	TArray<TFunction<void(const UPTLocalCreatureVisuals*)>> PendingLocalVisuals;
#endif
};
