// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTOutfitDefinition.h"
#include "PTLookDefinition.generated.h"

class UAnimInstance;
class UMaterialInterface;

/**
 * A full look for an upper layer of the appearance stack (F13): a transformation or a zone outfit.
 * It replaces the body and hides the worn outfits while active. Its scale is visual only: the capsule never changes.
 */
UCLASS(BlueprintType, Const)
class PTGAMEPLAY_API UPTLookDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Stable id (1..65535), used by the replicated overrides. */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (ClampMin = "1"))
	uint16 LookId = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	FText DisplayName;

	/** The layer that may use this look: Transform or Zone. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	EPTAppearanceLayer AllowedLayer = EPTAppearanceLayer::Transform;

	/** Mesh per body (BodyId 0 = any body). None: the look keeps the body mesh (e.g. only scale and material change). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TArray<FPTBodyMesh> Meshes;

	/** Replaces every material of the look's mesh. None: the mesh's own materials. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TSoftObjectPtr<UMaterialInterface> Material;

	/** Animation Blueprint for a look on another skeleton. None: the body's own. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TSoftClassPtr<UAnimInstance> AnimClass;

	/** Visual scale of the mesh. The collision capsule never changes. */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (ClampMin = "0.1", ClampMax = "5"))
	float VisualScale = 1.f;

	/** Keeps the player's dye colors (the material reads them); off gives the look its own colors. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	bool bKeepsDye = true;
};
