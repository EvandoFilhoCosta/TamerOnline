// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "Items/PTItemTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PTItemCatalog.generated.h"

struct FStreamableHandle;

/**
 * Every item definition (Vol. 3 ch. 7, ADR-021): one asset, DA_PT_ItemCatalog, generated from
 * Tools/unreal/data/items.csv by Tools/unreal/m3_item_data.py (edit the CSV, never the asset). Definitions are small
 * and hold no hard references (a model and an icon come as soft references with the icon tool), so one asset serves
 * hundreds of items; it can be split per category later without touching the callers (they ask the subsystem by id).
 */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTItemCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Items")
	TArray<FPTItemDefinition> Items;

	const FPTItemDefinition* Find(int32 ItemId) const;

#if WITH_EDITOR
	/** Ids above 0 and unique, keys unique, MaxStack at least 1, a backpack has slots and never stacks. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

/**
 * The drop sheet (Vol. 2 ch. 10.3): DA_PT_DropCatalog, generated from Tools/unreal/data/drops.csv by
 * Tools/unreal/m4_drop_data.py (edit the CSV, never the asset).
 */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTDropCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drops")
	TArray<FPTDropEntry> Entries;

	/** The entries of a species, in sheet order. */
	TArray<FPTDropEntry> FindDrops(int32 SpeciesId) const;
};

/**
 * Item and container numbers (docs/gdd/itens.md). Values live in DefaultGame.ini [/Script/PTGameplay.PTItemSettings].
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Items"))
class PTGAMEPLAY_API UPTItemSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The item catalog (DA_PT_ItemCatalog), loaded asynchronously when the game starts. */
	UPROPERTY(config, EditAnywhere, Category = "Items")
	TSoftObjectPtr<UPTItemCatalog> Catalog;

	/** The drop sheet (DA_PT_DropCatalog), loaded with the item catalog. */
	UPROPERTY(config, EditAnywhere, Category = "Items")
	TSoftObjectPtr<UPTDropCatalog> DropCatalog;

	/** Slots of the main bag before expansions (PROVISIONAL). */
	UPROPERTY(config, EditAnywhere, Category = "Containers", meta = (ClampMin = "1"))
	int32 BagBaseSlots = 20;

	/**
	 * The most slots a bag can grow to with expansions: the bag's "all" page shows the ones not bought yet as locked
	 * (the owner, 18/10: see what is full, what is free and what can still be opened). PROVISIONAL.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Containers", meta = (ClampMin = "1"))
	int32 BagMaxSlots = 40;

	/** Slots of the item depot before expansions (the owner, 19/10: 35). */
	UPROPERTY(config, EditAnywhere, Category = "Containers", meta = (ClampMin = "1"))
	int32 DepotSlots = 35;

	/**
	 * The most slots the item depot can grow to with an expansion item (the owner, 19/10: 35 more, 70 in all); its
	 * pane shows the ones not bought yet as locked.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Containers", meta = (ClampMin = "1"))
	int32 DepotMaxSlots = 70;

	/** The wallet never goes above this (a sanity cap far below int64's limit, so sums can't overflow). */
	UPROPERTY(config, EditAnywhere, Category = "Wallet", meta = (ClampMin = "0"))
	int64 WalletMax = 9000000000000000;

	/** PTGiveItem gives at most this many units at once (the server rejects more). */
	UPROPERTY(config, EditAnywhere, Category = "Debug", meta = (ClampMin = "1"))
	int32 DebugMaxGiveCount = 500;

	/**
	 * A defeated creature's drops wait on its fainted body for the Loot interaction (Vol. 2 ch. 10). False = the
	 * fallback: they go straight to the owner of the defeat.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Loot")
	bool bLootOnBody = true;

	/**
	 * The Loot interaction opens the loot window (ui.md 2.5): the player takes all or the lines it marked. False =
	 * the interaction takes everything at once. Taking everything with no window (auto-loot) is a VIP entitlement
	 * (F16), not built yet.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Loot")
	bool bLootWindow = true;

	/** Seconds between two item uses of one player (PROVISIONAL). */
	UPROPERTY(config, EditAnywhere, Category = "Use", meta = (ClampMin = "0"))
	float ItemUseCooldown = 1.f;

	/** A depot stays open while the player is within this distance of the depot point it was opened at (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Containers", meta = (ClampMin = "0"))
	float DepotAccessDistance = 400.f;
};

/**
 * Finds item definitions by id (like UPTCreatureDataSubsystem for species): loads the catalog asynchronously once, on
 * the server and on clients; FindItem answers null until it is in memory (a moment after the game starts).
 */
UCLASS()
class PTGAMEPLAY_API UPTItemSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UPTItemSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool IsReady() const { return Catalog != nullptr; }
	const FPTItemDefinition* FindItem(int32 ItemId) const;
	const UPTItemCatalog* GetCatalog() const { return Catalog; }

	/** The drop sheet's entries of a species (empty until it loads, or for a species without drops). */
	TArray<FPTDropEntry> FindDrops(int32 SpeciesId) const;
	/**
	 * Fixtures only (the acceptance battery): Entries take the place of the sheet's rows for SpeciesId, so a step that
	 * needs a body with known lines does not depend on the game's drop numbers. ClearDropOverrides puts the sheet back.
	 */
	void SetDropOverride(int32 SpeciesId, const TArray<FPTDropEntry>& Entries) { DropOverrides.Add(SpeciesId, Entries); }
	void ClearDropOverrides() { DropOverrides.Reset(); }

private:
	TMap<int32, TArray<FPTDropEntry>> DropOverrides;

public:

private:
	UPROPERTY(Transient)
	TObjectPtr<const UPTItemCatalog> Catalog;

	UPROPERTY(Transient)
	TObjectPtr<const UPTDropCatalog> Drops;

	TSharedPtr<FStreamableHandle> Handle;
	TSharedPtr<FStreamableHandle> DropsHandle;
};
