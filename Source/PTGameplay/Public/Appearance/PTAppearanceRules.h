// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTAppearanceTypes.h"

class APTPlayerState;
class UPrimitiveComponent;
class UPTAppearanceCatalog;
class UPTOutfitDefinition;
class UPTBodyPartCatalog;

/**
 * The appearance rules (F13, ADR-007). Pure functions, so they are testable without a world.
 * The server's only entry point for a change is APTPlayerState::TryApplyAppearance, which calls CheckRequest.
 */
namespace PTAppearance
{
	/**
	 * Custom Primitive Data layout shared with the outfit master material (M_PT_Outfit): one float4 per color.
	 * Dye region R at DyeIndex(R), skin at SkinIndex. 20 of the 36 floats.
	 */
	constexpr int32 DyeIndex(EPTAppearanceRegion Region) { return static_cast<int32>(Region) * 4; }
	constexpr int32 SkinIndex = FPTAppearance::NumRegions * 4;

	/** The stack: Zone above Transform above the worn outfits above the base body. Recomputed from both structs. */
	PTGAMEPLAY_API FPTResolvedAppearance Resolve(const FPTAppearance& Appearance, const FPTAppearanceOverrides& Overrides);

	/**
	 * Is Appearance possible with this catalog? The body exists; each worn id exists, is unique, supports the body and
	 * shares no slot with another; dye and skin indices are inside the palettes. Never loads a mesh.
	 */
	PTGAMEPLAY_API bool Validate(const FPTAppearance& Appearance, const UPTAppearanceCatalog& Catalog, FString& OutReason);

	/** Does this player own the outfit? Stub until entitlements (F16, M5): starter outfits only. */
	PTGAMEPLAY_API bool OwnsOutfit(const APTPlayerState* Player, const UPTOutfitDefinition& Outfit);

	/** Validate, then (Player requests only) ownership of every worn outfit. Staff and System skip ownership. */
	PTGAMEPLAY_API EPTAppearanceResult CheckRequest(const FPTAppearance& Requested, const UPTAppearanceCatalog& Catalog,
		EPTAppearanceChangeSource Source, const APTPlayerState* Player, FString& OutReason);

	/** Puts Outfit on, taking off every worn outfit that shares a slot with it. False if there is no free place. */
	PTGAMEPLAY_API bool Wear(FPTAppearance& Appearance, const UPTOutfitDefinition& Outfit, const UPTAppearanceCatalog& Catalog);

	/** Takes an outfit off. False if it wasn't worn. */
	PTGAMEPLAY_API bool Unwear(FPTAppearance& Appearance, uint16 OutfitId);

	/**
	 * Changes the body, keeping the colors and the outfits made for the new body (the starter ones if none is left).
	 * A part stays only if Parts knows it and it fits the new body; an emptied part takes the new body's default.
	 */
	PTGAMEPLAY_API FPTAppearance WithBody(const FPTAppearance& Appearance, uint8 NewBodyId, const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts = nullptr);

	/** Writes the colors as Custom Primitive Data. The material instance is never touched (no dynamic instance). */
	PTGAMEPLAY_API void WriteColors(UPrimitiveComponent& Component, const FPTAppearanceColors& Colors);
}
