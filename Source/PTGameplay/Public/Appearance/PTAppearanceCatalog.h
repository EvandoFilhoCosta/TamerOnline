// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Engine/DataAsset.h"
#include "PTAppearanceCatalog.generated.h"

class UMaterialInterface;
class UAnimInstance;
class UAnimSequenceBase;
class UPTLookDefinition;
class UPTOutfitDefinition;
class USkeletalMesh;

/** A base body (male, female, ...). Its mesh has one material slot per EPTAppearanceRegion (Head, Body, Legs, Feet). */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTBodyEntry
{
	GENERATED_BODY()

	/** Stable id (1..255). */
	UPROPERTY(EditAnywhere, Category = "Body", meta = (ClampMin = "1"))
	uint8 BodyId = 0;

	UPROPERTY(EditAnywhere, Category = "Body")
	FText DisplayName;

	UPROPERTY(EditAnywhere, Category = "Body")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	/** Optional animation for an isolated body skeleton; null keeps the trainer default. */
	UPROPERTY(EditAnywhere, Category = "Body")
	TSoftClassPtr<UAnimInstance> AnimClass;

	/** What a figure of this body that never walks plays, looping (an NPC); null leaves it in its reference pose. */
	UPROPERTY(EditAnywhere, Category = "Body")
	TSoftObjectPtr<UAnimSequenceBase> IdleAnimation;

	/** Gestures a figure of this body that never walks plays now and then between its idle loops (an NPC). */
	UPROPERTY(EditAnywhere, Category = "Body")
	TArray<TSoftObjectPtr<UAnimSequenceBase>> IdleGestures;

	/** The emotes a trainer of this body plays (its skeleton's montages); null keeps the trainer's default set. */
	UPROPERTY(EditAnywhere, Category = "Body")
	TSoftObjectPtr<class UPTEmoteSet> EmoteSet;

	/** The part ids a new character of this body starts with, by EPTBodyPart (missing entries = 0, the body's own). */
	UPROPERTY(EditAnywhere, Category = "Body")
	TArray<uint8> DefaultParts;

	/** Put on every body section; tinted by the skin color. */
	UPROPERTY(EditAnywhere, Category = "Body")
	TSoftObjectPtr<UMaterialInterface> SkinMaterial;

	/** What a new trainer with this body wears. */
	UPROPERTY(EditAnywhere, Category = "Body")
	TArray<TObjectPtr<UPTOutfitDefinition>> StarterOutfits;
};

/** A legacy starter look. Character creation uses these as the catalog of starter pieces and colours. */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTStarterPreset
{
	GENERATED_BODY()

	/** Stable authoring label; no ready-made look is shown to the player. */
	UPROPERTY(EditAnywhere, Category = "Preset")
	FName NameKey;

	/** Starter outfits of the catalog; a body is offered this set only when every one of them supports it. */
	UPROPERTY(EditAnywhere, Category = "Preset")
	TArray<TObjectPtr<UPTOutfitDefinition>> Outfits;

	/** Dye palette index by region (Head, Body, Legs, Feet). */
	UPROPERTY(EditAnywhere, Category = "Preset")
	uint8 Dye[4] = {};
};

/**
 * How one NPC looks (dialogo.md): a body of the catalog with its hair, clothes and colours. The key is the NPC's
 * DialogueId (or its LookKey). What the NPC does is not here: this is only what is drawn.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTNpcLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Npc")
	FName Key;

	UPROPERTY(EditAnywhere, Category = "Npc")
	uint8 BodyId = 0;

	UPROPERTY(EditAnywhere, Category = "Npc")
	uint8 SkinTone = 0;

	/** A hair part of that body (0 = the body's default hair). */
	UPROPERTY(EditAnywhere, Category = "Npc")
	uint8 HairPart = 0;

	UPROPERTY(EditAnywhere, Category = "Npc")
	uint8 HairColor = 0;

	UPROPERTY(EditAnywhere, Category = "Npc")
	uint8 EyeColor = 0;

	/** What it wears (any outfit of the catalog that supports the body: an NPC owns nothing). Empty = the body's starter clothes. */
	UPROPERTY(EditAnywhere, Category = "Npc")
	TArray<TObjectPtr<UPTOutfitDefinition>> Outfits;

	/** Dye palette index by region (Head, Body, Legs, Feet). */
	UPROPERTY(EditAnywhere, Category = "Npc")
	uint8 Dye[4] = {};

	/** How this NPC stands (a relaxed idle, a pose with the arms crossed...); null = the body's own IdleAnimation. */
	UPROPERTY(EditAnywhere, Category = "Npc")
	TSoftObjectPtr<UAnimSequenceBase> Idle;
};

/**
 * The appearance registry (F13, ADR-007): every body, outfit and look with its stable id, and the color palettes.
 * Loaded once on server and clients (UPTAppearanceSettings::GetCatalog). Outfit and look definitions are small and
 * loaded with it; their meshes and materials stay soft and load only on clients that draw them.
 */
UCLASS(BlueprintType, Const)
class PTGAMEPLAY_API UPTAppearanceCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Bodies")
	TArray<FPTBodyEntry> Bodies;

	/** A new trainer starts with this body until the player picks one. */
	UPROPERTY(EditDefaultsOnly, Category = "Bodies", meta = (ClampMin = "1"))
	uint8 DefaultBodyId = 1;

	/** The bodies the creation screen offers (PTCharacterCreation::Bodies); empty = every body. */
	UPROPERTY(EditDefaultsOnly, Category = "Bodies")
	TArray<uint8> CreationBodies;

	UPROPERTY(EditDefaultsOnly, Category = "Outfits")
	TArray<TObjectPtr<UPTOutfitDefinition>> Outfits;

	/** The look of each NPC that has one, by key; an NPC with none keeps its Blueprint's shapes. */
	UPROPERTY(EditDefaultsOnly, Category = "Npcs")
	TArray<FPTNpcLook> NpcLooks;

	const FPTNpcLook* FindNpcLook(FName Key) const;

	/** Starter-piece lists for character creation; empty = each body's own starter outfits. */
	UPROPERTY(EditDefaultsOnly, Category = "Outfits")
	TArray<FPTStarterPreset> StarterPresets;

	UPROPERTY(EditDefaultsOnly, Category = "Looks")
	TArray<TObjectPtr<UPTLookDefinition>> Looks;

	/** Dye colors; FPTAppearance::Dye holds indices into it. Source: Tools/unreal/data/dye_palette.csv. */
	UPROPERTY(EditDefaultsOnly, Category = "Colors")
	TArray<FLinearColor> DyePalette;

	/** Skin tones; FPTAppearance::SkinTone indexes it. Source: Tools/unreal/data/skin_palette.csv. */
	UPROPERTY(EditDefaultsOnly, Category = "Colors")
	TArray<FLinearColor> SkinPalette;

	/** Dye of a new trainer, by region (Head, Body, Legs, Feet). */
	UPROPERTY(EditDefaultsOnly, Category = "Colors")
	uint8 DefaultDye[4] = {};

	UPROPERTY(EditDefaultsOnly, Category = "Colors")
	uint8 DefaultSkinTone = 0;

	const FPTBodyEntry* FindBody(uint8 BodyId) const;
	const UPTOutfitDefinition* FindOutfit(uint16 OutfitId) const;
	const UPTLookDefinition* FindLook(uint16 LookId) const;

	bool IsValidDye(uint8 Index) const { return DyePalette.IsValidIndex(Index); }
	bool IsValidSkinTone(uint8 Index) const { return SkinPalette.IsValidIndex(Index); }

	/** The look of a new trainer with this body: its starter outfits and the default colors. BodyId 0 if unknown. */
	FPTAppearance MakeStarterAppearance(uint8 BodyId) const;

	/** Palette colors for an appearance (white for an index outside the palette). */
	FPTAppearanceColors ResolveColors(const FPTAppearance& Appearance) const;

#if WITH_EDITOR
	/**
	 * Unique non-zero ids; palettes of 1..255 colors; default colors inside them; starter outfits registered, supporting
	 * their body and not overlapping; body meshes with one material slot per region; outfit and look meshes on the
	 * body's skeleton; outfit materials that are instances of the outfit master material.
	 */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
