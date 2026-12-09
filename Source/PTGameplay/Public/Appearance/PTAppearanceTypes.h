// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PTAppearanceTypes.generated.h"

/**
 * Foundation F13: trainer appearance (ADR-007, docs/gdd/aparencia.md).
 * Everything that replicates is a small number from the appearance catalog (UPTAppearanceCatalog), never a name or a
 * path. Id 0 always means "none". Ids are stable forever: the backend stores them (M5), so a retired id is never reused.
 */

/** Where an outfit sits on the body. An outfit may occupy several slots (a full outfit: Top + Bottom + Shoes). */
UENUM(BlueprintType)
enum class EPTOutfitSlot : uint8
{
	Hair,
	Hat,
	Top,
	Bottom,
	Shoes,
	Accessory,
	Count UMETA(Hidden),
};

/**
 * The four Tibia-style dye regions. Each is a channel of an outfit's dye mask (R, G, B, A) and a material slot of the
 * body mesh (hidden while an outfit covers it).
 */
UENUM(BlueprintType)
enum class EPTAppearanceRegion : uint8
{
	Head,
	Body,
	Legs,
	Feet,
	Count UMETA(Hidden),
};

/** The appearance stack, bottom to top. The highest active layer wins; clearing it shows the one below again. */
/** The parts a trainer's body is made of, each chosen from the part catalog (UPTBodyPartCatalog; corpo-base.md). */
UENUM(BlueprintType)
enum class EPTBodyPart : uint8
{
	Head,
	Hair,
	Eyes,
	Brows,
	Underwear,
	Count UMETA(Hidden),
};

UENUM(BlueprintType)
enum class EPTAppearanceLayer : uint8
{
	/** The base body, with skin color. */
	Base,
	/** Worn outfits over the body, with the player's dye. */
	Outfits,
	/** A full transformation: replaces the whole look and scale, never the collision capsule. */
	Transform,
	/** A zone outfit put on by the area (e.g. a diving suit). */
	Zone,
	/** Bike, mount, surf, fly (M9). Reserved: nothing sets it yet. */
	Transport,
};

/** Who asks for an appearance change. Only Player requests are checked for ownership (F16). */
enum class EPTAppearanceChangeSource : uint8
{
	Player,
	Staff,
	System,
};

/** Result of an appearance request on the server. */
enum class EPTAppearanceResult : uint8
{
	Applied,
	/** Unknown ids, overlapping slots, colors outside the palette: an honest client never sends this. */
	Invalid,
	/** Valid, but the player doesn't own an outfit (F16). */
	NotOwned,
	/** Setup problem on the server (no catalog). Never counted against the player. */
	Unavailable,
};

/**
 * The look a player chose: the record kept on the PlayerState and replicated by the trainer's appearance component.
 * 28 bytes of values (18 original + 10 parts/palettes/sliders); see docs/gdd/rede.md for the wire size.
 */
USTRUCT()
struct PTGAMEPLAY_API FPTAppearance
{
	GENERATED_BODY()

	static constexpr int32 MaxWorn = 6;
	static constexpr int32 NumRegions = static_cast<int32>(EPTAppearanceRegion::Count);

	/** Catalog body id (0 = not set yet: the body keeps its Blueprint defaults). */
	UPROPERTY()
	uint8 BodyId = 0;

	/** Index into the catalog's SkinPalette. */
	UPROPERTY()
	uint8 SkinTone = 0;

	/** Worn outfit ids in any order; 0 = empty. No two share a slot. */
	UPROPERTY()
	uint16 Worn[6] = {};

	/** Indices into the catalog's DyePalette, by EPTAppearanceRegion. */
	UPROPERTY()
	uint8 Dye[4] = {};

	/** Part ids of the part catalog, by EPTBodyPart; 0 = the body's own (no part). Small ids only (ADR-007). */
	UPROPERTY()
	uint8 Parts[5] = {};

	/** Indices into the part catalog's HairPalette and EyePalette. */
	UPROPERTY()
	uint8 HairColor = 0;

	UPROPERTY()
	uint8 EyeColor = 0;

	/** Body sliders as small values, 128 = neutral: 0 is the height; 1 and 2 are kept for the build and the head. */
	UPROPERTY()
	uint8 Sliders[3] = { 128, 128, 128 };

	bool IsWearing(uint16 OutfitId) const;
	int32 NumWorn() const;

	bool operator==(const FPTAppearance& Other) const;
	bool operator!=(const FPTAppearance& Other) const { return !(*this == Other); }

	FString ToString() const;
};

static_assert(FPTAppearance::MaxWorn == sizeof(FPTAppearance::Worn) / sizeof(uint16), "Worn size must match MaxWorn");
static_assert(FPTAppearance::NumRegions == sizeof(FPTAppearance::Dye) / sizeof(uint8), "Dye size must match the regions");

/** The upper layers, set by systems on the server (a zone, a transformation). 0 = off. */
USTRUCT()
struct PTGAMEPLAY_API FPTAppearanceOverrides
{
	GENERATED_BODY()

	UPROPERTY()
	uint16 TransformLookId = 0;

	UPROPERTY()
	uint16 ZoneLookId = 0;

	bool operator==(const FPTAppearanceOverrides& Other) const
	{
		return TransformLookId == Other.TransformLookId && ZoneLookId == Other.ZoneLookId;
	}
};

/** What the stack resolves to: which layer is on top, and which look (for Transform and Zone). */
struct PTGAMEPLAY_API FPTResolvedAppearance
{
	EPTAppearanceLayer Layer = EPTAppearanceLayer::Base;
	/** The look of the top layer (Transform or Zone), or 0. */
	uint16 LookId = 0;
};

/** The colors a body and its parts get, from the palettes. Written as Custom Primitive Data (see PTAppearance). */
struct PTGAMEPLAY_API FPTAppearanceColors
{
	FLinearColor Dye[FPTAppearance::NumRegions] = { FLinearColor::White, FLinearColor::White, FLinearColor::White, FLinearColor::White };
	FLinearColor Skin = FLinearColor::White;
};
