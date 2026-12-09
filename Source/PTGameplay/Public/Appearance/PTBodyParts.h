// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Engine/DataAsset.h"
#include "PTBodyParts.generated.h"

class USkeletalMesh;
class UStaticMesh;
class UMaterialInterface;

/**
 * One part of a trainer's body, as data (ADR-007; docs/pipeline/corpo-base.md): a head, a hair, eyes, brows,
 * underwear. A new base body pack enters the game as rows of this catalog, with no code change.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTBodyPartEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	EPTBodyPart Type = EPTBodyPart::Hair;

	/** Small, stable forever, never reused; 0 is "the body's own" and is never an entry. Unique within its type. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	uint8 PartId = 0;

	/** The name's key in the PTUI String Table ("Part.<Key>"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FName NameKey;

	/** The body this part was made for; 0 = any body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	uint8 BodyId = 0;

	/** A part skinned to the body's skeleton: it follows the pose. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	/** Or a rigid part that rides one bone (a hair that is one piece, a pair of glasses). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	TSoftObjectPtr<UStaticMesh> RigidMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FName Bone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FTransform Offset;

	/** Put on every slot of the part; it reads its colour from Custom Primitive Data (PTBodyParts::TintIndex). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	TSoftObjectPtr<UMaterialInterface> Material;

	/**
	 * A hair: the hair drawn instead while a hat is worn (a short one that stays under it; 0 = this one). Only the
	 * look changes: the character keeps its hair (the owner, 18/10: curly hair went through the cap).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	uint8 UnderHatPart = 0;

	bool HasVisual() const { return !Mesh.IsNull() || !RigidMesh.IsNull(); }
};

/** The parts of the trainer and the palettes of hair and eyes. Generated from Tools/unreal/data/body_parts.csv. */
UCLASS()
class PTGAMEPLAY_API UPTBodyPartCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parts")
	TArray<FPTBodyPartEntry> Parts;

	/** FPTAppearance::HairColor indexes it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colours")
	TArray<FLinearColor> HairPalette;

	/** FPTAppearance::EyeColor indexes it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colours")
	TArray<FLinearColor> EyePalette;

	const FPTBodyPartEntry* FindPart(EPTBodyPart Type, uint8 PartId) const;
	/** What is wrong with the data, one line each (empty = fine). */
	TArray<FString> ValidateData() const;
};

/** The pure rules of the parts (the server, the component and the tests share them). */
namespace PTBodyParts
{
	/**
	 * Custom Primitive Data of a part: its tint, three floats from here (skin occupies 16 through 19,
	 * aparencia.md). A hair and the brows get the hair colour, eyes the eye colour, the rest white. The body and every
	 * follower also get both palette colours (hair at TintIndex, eyes at EyeTintIndex) for materials that paint them.
	 */
	inline constexpr int32 TintIndex = 20;
	inline constexpr int32 EyeTintIndex = 24;
	static_assert(TintIndex >= 20 && EyeTintIndex >= TintIndex + 4);

	/** The neutral value of a body slider. */
	inline constexpr uint8 NeutralSlider = 128;

	/**
	 * May this look be worn? Every part is 0 or an entry of its type made for this body (or for any), and both colours
	 * are in their palettes. With no catalog only "no part at all" is valid.
	 */
	PTGAMEPLAY_API bool Validate(const FPTAppearance& Appearance, const UPTBodyPartCatalog* Catalog, FString& OutReason);

	/** How tall the first slider makes the body: 0.92 at 0, 1 at the neutral value, 1.08 at 255. */
	PTGAMEPLAY_API float HeightScale(uint8 Slider);

	/** The tint of a part of Type for this look (white when the palette has no such colour). */
	PTGAMEPLAY_API FLinearColor TintOf(EPTBodyPart Type, const FPTAppearance& Appearance, const UPTBodyPartCatalog* Catalog);

	/** "Hair", "Head"... to the type; false for anything else (the staff command). */
	PTGAMEPLAY_API bool ParseType(const FString& Name, EPTBodyPart& OutType);
}
