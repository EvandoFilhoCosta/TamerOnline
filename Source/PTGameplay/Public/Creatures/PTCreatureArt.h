// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTSpeciesData.h"
#include "Engine/DataAsset.h"
#include "PTCreatureArt.generated.h"

class UTexture2D;

/** Which picture of a species a screen asks for. */
enum class EPTCreatureArt : uint8
{
	/** Small: the party bar, the team, the depot, the starter choice, loot. */
	Icon,
	/** Large: the orb, the index, the creature's screen. */
	Portrait,
};

/**
 * The pictures of the creatures that live only on this machine (the user's rule of 2026-10-20: sprites of another
 * company's characters never go to git and are never published, like the placeholder models). Written by
 * Tools/unreal/local_creature_sprites.py into /Game/_LocalPlaceholder; the game works without it.
 */
UCLASS()
class PTGAMEPLAY_API UPTLocalCreatureSprites : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Where the import script writes the asset. */
	static const FSoftObjectPath AssetPath;

	/** Species id to its pictures. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sprites")
	TMap<int32, FPTSpeciesSprites> Species;

	/** Item id to its small picture (the same folder's item sprites: local too). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sprites")
	TMap<int32, TSoftObjectPtr<UTexture2D>> Items;
};

/**
 * A species' icon and portrait, found by species id and loaded on demand (rule 6). The order: the local sprite, else
 * the species' own picture (UPTSpeciesData::Sprites, the generic art that may be committed), else nothing: the screen
 * keeps its generic look (the type's icon and colour), which is always in the repository.
 */
namespace PTCreatureArt
{
	/** Pure: which picture is shown. A null result means "the generic look". */
	PTGAMEPLAY_API TSoftObjectPtr<UTexture2D> Pick(const FPTSpeciesSprites* Local, const FPTSpeciesSprites* Own, EPTCreatureArt Kind);

	/**
	 * Client: the picture if it is in memory; otherwise null, and its load is asked for (a screen that refreshes on a
	 * timer gets it a moment later). Species may be null (only the local sprite is looked for). Never blocks.
	 */
	PTGAMEPLAY_API UTexture2D* Get(int32 SpeciesId, const UPTSpeciesData* Species, EPTCreatureArt Kind);

	/** Client: an item's local picture if it is in memory; otherwise null and its load is asked for. Null when there is none. */
	PTGAMEPLAY_API UTexture2D* GetItemIcon(int32 ItemId);

	/** The local asset, once it was loaded (tests and tools); null before that or when this machine has none. */
	PTGAMEPLAY_API const UPTLocalCreatureSprites* GetLocal();
}
