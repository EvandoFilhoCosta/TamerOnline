// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTAppearanceTypes.h"

class UPTAppearanceCatalog;
class UPTBodyPartCatalog;
struct FPTNpcLook;

/** The pieces offered for one clothing slot, in catalog order. Outfit id 0 means no piece in this slot. */
struct FPTCreationSlot
{
	EPTOutfitSlot Slot = EPTOutfitSlot::Top;
	TArray<uint16> OutfitIds;
};

/** What the player picked on the character creation screen (ui.md 1.4). */
struct FPTCreationChoice
{
	uint8 BodyId = 0;
	uint8 SkinTone = 0;
	/** A part id of type Hair (0 = none). */
	uint8 HairPart = 0;
	uint8 HairColor = 0;
	/** Outfit id by EPTOutfitSlot (0 = none). */
	uint16 Outfits[static_cast<int32>(EPTOutfitSlot::Count)] = {};
	/** Dye palette index by EPTAppearanceRegion. */
	uint8 Dye[FPTAppearance::NumRegions] = {};
};

/**
 * The pure rules of the creation screen: what it may offer and the look a choice makes. The screen only shows these
 * lists; the look it sends is checked again by the backend client and by the game server when it loads the character.
 */
namespace PTCharacterCreation
{
	/** The bodies a new character may have: the catalog's CreationBodies that exist, or every body when that is empty. */
	PTGAMEPLAY_API TArray<uint8> Bodies(const UPTAppearanceCatalog& Catalog);

	/** The hair parts made for this body (or for any), in catalog order, then 0 ("no hair"). Only 0 with no catalog. */
	PTGAMEPLAY_API TArray<uint8> HairParts(const UPTBodyPartCatalog* Parts, uint8 BodyId);

	/** Each clothing slot represented by a starter preset, and every piece presets offer for it. */
	PTGAMEPLAY_API TArray<FPTCreationSlot> Slots(const UPTAppearanceCatalog& Catalog, uint8 BodyId);

	/** Dye palette indices offered for a region, in palette order. */
	PTGAMEPLAY_API TArray<uint8> Colours(const UPTAppearanceCatalog& Catalog, EPTAppearanceRegion Region);
	/** The swatches the screen has room for under one piece: two rows. */
	inline constexpr int32 ShownColourCount = 12;
	/**
	 * The colours the screen SHOWS for a region: the catalog's default for it first, then the palette spread evenly, at
	 * most Max. Every colour of Colours stays valid for a new character; the screen just does not list them all.
	 */
	PTGAMEPLAY_API TArray<uint8> ShownColours(const UPTAppearanceCatalog& Catalog, EPTAppearanceRegion Region, int32 Max = ShownColourCount);

	/** The shared dye region edited by a clothing slot's colour row. */
	PTGAMEPLAY_API EPTAppearanceRegion RegionForSlot(EPTOutfitSlot Slot);

	/** The first choice of a body: its defaults (skin, the default hair when it has one, the first set of clothes). */
	PTGAMEPLAY_API FPTCreationChoice DefaultChoice(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, uint8 BodyId);

	/**
	 * The look of a choice. Anything the catalogs don't offer falls back to the first offered value, so the result is always
	 * a look PTAppearance::Validate and PTBodyParts::Validate accept (BodyId 0 if the body doesn't exist).
	 */
	PTGAMEPLAY_API FPTAppearance MakeAppearance(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, const FPTCreationChoice& Choice);

	/** True when every worn piece and dye colour was offered by character creation for this body. */
	PTGAMEPLAY_API bool IsCreationLook(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, const FPTAppearance& Appearance);

	/**
	 * The look of an NPC from its data. BodyId 0 when the look can't be worn as it is written (an unknown body, a
	 * piece of clothing not made for it): the NPC then keeps its own shapes instead of a half-dressed figure.
	 */
	PTGAMEPLAY_API FPTAppearance MakeNpcAppearance(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, const FPTNpcLook& Look);
}
