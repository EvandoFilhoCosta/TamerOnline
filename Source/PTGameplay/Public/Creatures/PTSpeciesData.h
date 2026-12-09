// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureTypes.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "PTSpeciesData.generated.h"

class UAbilitySystemComponent;
class UAnimInstance;
class UMaterialInterface;
class UPTCreatureArchetype;
class USkeletalMesh;
class UTexture2D;

/** The two pictures of a species the UI shows (soft: loaded on demand, PTCreatureArt). */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTSpeciesSprites
{
	GENERATED_BODY()

	/** Small: the party bar, the team, the depot, loot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sprites")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Large: the orb, the index, the creature's screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sprites")
	TSoftObjectPtr<UTexture2D> Portrait;
};

/**
 * A species' base values: the first layer of F6 (ADR-005), written as attribute base values. From
 * Tools/unreal/data/species.csv; placeholders until balancing.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTSpeciesBaseStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "1"))
	float MaxHealth = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float MaxMana = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float ManaRegen = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Attack = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Defense = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float SpAttack = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float SpDefense = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Speed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Evasion = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float Accuracy = 100.f;

	/** Walk speed in cm/s (drives CharacterMovement MaxWalkSpeed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float MoveSpeed = 450.f;

	/** Server: writes these as base values into a creature's attribute sets (ADR-011), then fills Health and Mana. */
	void ApplyTo(UAbilitySystemComponent& ASC) const;
};

/** A move the species can learn, and the trainer level it needs (moves above the trainer level show a lock). */
USTRUCT(BlueprintType)
struct FPTSpeciesMove
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Moves")
	uint16 MoveId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moves", meta = (ClampMin = "1"))
	int32 MinTrainerLevel = 1;

	/** Equipped on a new record (PTGiveCreature, starters, capture), in list order, up to the six slots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moves")
	bool bStarting = false;
};

/** One evolution: the instance keeps its id and only changes SpeciesId (Vol. 2 ch. 12). */
USTRUCT(BlueprintType)
struct FPTEvolution
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Evolution")
	uint16 ToSpeciesId = 0;

	/** The stone (item id, M3); 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Evolution")
	int32 RequiredItemId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Evolution", meta = (ClampMin = "1"))
	int32 MinTrainerLevel = 1;
};

/**
 * The look, as soft references loaded on demand on machines that draw (rule 6). Empty in the repository until our own
 * art exists; placeholder art fills it only locally (M2 S3, never committed).
 */
USTRUCT(BlueprintType)
struct FPTCreatureVisual
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSoftClassPtr<UAnimInstance> AnimClass;

	/** Per material slot; empty = the mesh's own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TArray<TSoftObjectPtr<UMaterialInterface>> Materials;

	/** Per material slot; empty = no texture-based shiny look, null = keep that slot's normal material. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TArray<TSoftObjectPtr<UMaterialInterface>> ShinyMaterials;

	/** Visual scale of the mesh around its feet; never the collision capsule. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "0.01"))
	float Scale = 1.f;

	/** Turns the mesh so it faces +X (degrees; e.g. -90 for a model that faces +Y). 0 for our own exports. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	float YawOffset = 0.f;
};

/**
 * One species (Vol. 2 ch. 4.1, ADR-012). Generated from Tools/unreal/data/species.csv and species_moves.csv by
 * Tools/unreal/m2s2_creature_data.py: edit the CSVs, not the asset. Code never names a species: it reads these assets.
 */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTSpeciesData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Asset Manager type; the catalog finds species by it (UPTCreatureDataSubsystem). */
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable forever, never reused (ADR-012: the national dex number). Searchable: the catalog reads it unloaded. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, AssetRegistrySearchable, Category = "Identity")
	int32 SpeciesId = 0;

	/** The name key: the display name is PTCreatures "Species.<Key>" (Content/Localization/StringTables). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FName Key;

	/** One or two Type.* tags: granted to the creature (same-type bonus, type chart). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (Categories = "Type"))
	FGameplayTagContainer Types;

	/** The body kind: rig and animation slots shared between similar species (Vol. 2 ch. 1.1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	TSoftObjectPtr<UPTCreatureArchetype> Archetype;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	FPTSpeciesBaseStats BaseStats;

	/** The trainer level needed to use this species (combate.md §7, ideias-backlog.md #8). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression", meta = (ClampMin = "1"))
	int32 MinTrainerLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression")
	TArray<FPTEvolution> Evolutions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moves")
	TArray<FPTSpeciesMove> Moves;

	/**
	 * What the species can do in the field (foundation F12): Capability.* tags (Ride, Surf, Fly, Cut, RockSmash,
	 * Headbutt, Dig, Teleport, Dive). Asked through PTCapabilities, together with the rules of the zone.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Capabilities", meta = (Categories = "Capability"))
	FGameplayTagContainer Capabilities;

	/** Capability.Ride only: the mount's walk speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Capabilities", meta = (ClampMin = "0"))
	float RideSpeed = 0.f;

	/** False = a ball never catches it, whatever its catch rate (Vol. 2 ch. 4: IsCapturable). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Capabilities")
	bool bCapturable = true;

	/** It only exists as a boss: never in a team (Vol. 2 ch. 4: IsBossOnly). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Capabilities")
	bool bBossOnly = false;

	/** May a ball catch this species at all? */
	bool CanBeCaught() const { return bCapturable && !bBossOnly && CatchRate > 0.f; }

	/** The species' part of the capture chance (0-1; Vol. 2 ch. 11.2). 0 = it can't be caught. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression", meta = (ClampMin = "0", ClampMax = "1"))
	float CatchRate = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FPTCreatureVisual Visual;

	/**
	 * The species' own icon and portrait: generic art that may be committed (empty for now). A machine's local sprites
	 * (UPTLocalCreatureSprites) come first; with neither, the UI shows the type's icon. Ask PTCreatureArt, not this.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FPTSpeciesSprites Sprites;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** Its size, for the index's scan window (species.csv height_m, weight_kg; night item 35). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Index", meta = (ClampMin = "0"))
	float HeightMeters = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Index", meta = (ClampMin = "0"))
	float WeightKg = 0.f;

	/** The display name from the PTCreatures string table. */
	FText GetDisplayName() const;
	/** What kind of creature it is ("Species.<Key>.Kind") and its line of the index ("Species.<Key>.Desc"). */
	FText GetKindText() const;
	FText GetDescription() const;

	/** The moves a new record starts with (bStarting, in list order, at most PTCreature::NumMoveSlots). */
	TArray<uint16> GetStartingMoves() const;

	/**
	 * The moves of a wild boss of this species (a mini-boss, a Shadow captain; 2026-10-11): the starting ones plus the
	 * next ExtraMoves of the species' list (the ones a player unlocks later), in list order, at most the bar's size.
	 */
	TArray<uint16> GetBossMoves(int32 ExtraMoves) const;

	/**
	 * The moves of a creature of an NPC trainer or of a dungeon (2026-10-12): the starting ones, then every move of
	 * the list a trainer of TrainerLevel has unlocked, in list order, at most the bar's size.
	 */
	TArray<uint16> GetMovesAtLevel(int32 TrainerLevel) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
