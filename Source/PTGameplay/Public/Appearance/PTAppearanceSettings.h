// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Engine/DeveloperSettings.h"
#include "PTAppearanceSettings.generated.h"

class UMaterialInterface;
class UPTAppearanceCatalog;

/**
 * Trainer appearance setup (F13, ADR-007). Values live in DefaultGame.ini [/Script/PTGameplay.PTAppearanceSettings].
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Appearance"))
class PTGAMEPLAY_API UPTAppearanceSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPTAppearanceSettings();

	/** The registry of bodies, outfits, looks and palettes. Created by Tools/unreal/m1_appearance_assets.py. */
	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	TSoftObjectPtr<UPTAppearanceCatalog> Catalog;

	/** The parts of the body and the hair and eye palettes. Created by Tools/unreal/m9_body_parts.py. */
	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	TSoftObjectPtr<class UPTBodyPartCatalog> BodyParts;

	/**
	 * The character pack that lives only on this machine (/Game/_LocalModularCharacter, git-ignored, never cooked;
	 * Tools/unreal/build_modular_studio_assets.py): when its catalogs exist they are the game's catalogs, so the
	 * server and the clients of this machine agree. Off in unattended runs (the tests and the battery keep the
	 * project's own trainer) unless -PTModularCatalog asks for it; -PTGrayTrainer turns it off anywhere.
	 */
	static bool IsLocalCatalogActive();

	/** The part catalog, loaded on first use and kept (small: its meshes stay soft). Null if it is not set. */
	const class UPTBodyPartCatalog* GetBodyParts() const;

	/** An NPC plays one of its body's IdleGestures every so often: between these many seconds, at random (cosmetic). */
	UPROPERTY(config, EditAnywhere, Category = "Npc", meta = (ClampMin = "1"))
	float NpcGestureMinSeconds = 8.f;

	UPROPERTY(config, EditAnywhere, Category = "Npc", meta = (ClampMin = "1"))
	float NpcGestureMaxSeconds = 16.f;

	/** Every outfit material must be an instance of this (checked by the catalog validation). */
	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	TSoftObjectPtr<UMaterialInterface> OutfitMasterMaterial;

	/** Material slot names of a body mesh, by EPTAppearanceRegion (Head, Body, Legs, Feet). */
	UPROPERTY(config, EditAnywhere, Category = "Appearance", EditFixedSize)
	TArray<FName> RegionMaterialSlots;

	/** The catalog, loaded on first use and kept (small: no meshes). Null if it is not set or failed to load. */
	const UPTAppearanceCatalog* GetCatalog() const;

	/** The body material slot of a region, or NAME_None. */
	FName GetRegionMaterialSlot(EPTAppearanceRegion Region) const;

private:
	/** Holds the loaded catalog so garbage collection keeps it (settings default objects are never collected). */
	UPROPERTY(Transient)
	TObjectPtr<UPTAppearanceCatalog> LoadedCatalog;

	UPROPERTY(Transient)
	TObjectPtr<class UPTBodyPartCatalog> LoadedBodyParts;
};
