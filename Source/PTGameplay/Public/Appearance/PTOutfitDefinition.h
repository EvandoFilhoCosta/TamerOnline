// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Engine/DataAsset.h"
#include "PTOutfitDefinition.generated.h"

class UMaterialInterface;
class USkeletalMesh;

/**
 * A mesh made for one body. Outfits need one entry per body they support; for a look, BodyId 0 means any body.
 * Members are EditAnywhere: the owning property decides where they can be edited (see UPTEmoteSet).
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTBodyMesh
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Appearance")
	uint8 BodyId = 0;

	/** Skinned to the body's skeleton; drawn as a leader-pose follower of the body. Loaded on demand. */
	UPROPERTY(EditAnywhere, Category = "Appearance")
	TSoftObjectPtr<USkeletalMesh> Mesh;
};

namespace PTAppearance
{
	/** The mesh for BodyId, or (if bAllowAnyBody) the entry with BodyId 0. Null path if none. */
	PTGAMEPLAY_API TSoftObjectPtr<USkeletalMesh> FindBodyMesh(TConstArrayView<FPTBodyMesh> Meshes, uint8 BodyId, bool bAllowAnyBody);
}

/**
 * One outfit a trainer can wear (F13). Its id is what the server replicates and the backend stores.
 * Registered in the appearance catalog; the catalog validates ids, slots, meshes and materials.
 */
UCLASS(BlueprintType, Const)
class PTGAMEPLAY_API UPTOutfitDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Stable id (1..65535). Never reuse a retired id: player records point to it. */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit", meta = (ClampMin = "1"))
	uint16 OutfitId = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Outfit")
	FText DisplayName;

	/** Slots this outfit occupies (EPTOutfitSlot bits). Worn outfits never share a slot. */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit", meta = (Bitmask, BitmaskEnum = "/Script/PTGameplay.EPTOutfitSlot"))
	int32 Slots = 0;

	/** Body regions this outfit covers; their body sections are hidden while it is worn (EPTAppearanceRegion bits). */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit", meta = (Bitmask, BitmaskEnum = "/Script/PTGameplay.EPTAppearanceRegion"))
	int32 HidesBodyRegions = 0;

	/** Exact authored body sections covered by this clothing, in addition to the four common regions. */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit")
	TArray<FName> HidesMaterialSlots;

	/** Dye regions its mask uses (mask R/G/B/A = Head/Body/Legs/Feet), so a wardrobe only offers those colors. */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit", meta = (Bitmask, BitmaskEnum = "/Script/PTGameplay.EPTAppearanceRegion"))
	int32 DyeRegions = 0;

	/** Every player owns it (the only ownership rule until entitlements, F16/M5). */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit")
	bool bStarter = false;

	/** One mesh per supported body. */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit")
	TArray<FPTBodyMesh> Meshes;

	/** An instance of the outfit master material holding this outfit's textures and its one RGBA dye mask. */
	UPROPERTY(EditDefaultsOnly, Category = "Outfit")
	TSoftObjectPtr<UMaterialInterface> Material;

	bool OccupiesSlot(EPTOutfitSlot Slot) const { return (Slots & (1 << static_cast<int32>(Slot))) != 0; }
	bool SupportsBody(uint8 BodyId) const { return !PTAppearance::FindBodyMesh(Meshes, BodyId, false).IsNull(); }
};
