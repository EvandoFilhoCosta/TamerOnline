// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "PTGrowth.generated.h"

/** Why a creature cannot take its next growth step. */
UENUM()
enum class EPTGrowthCheck : uint8
{
	Ok,
	NotYours,
	AtMaximum,
	NotEnoughCubes,
};

/** What the server tells the owner after a growth request. */
UENUM()
enum class EPTGrowthNotice : uint8
{
	Grew,
	AtMaximum,
	NotEnoughCubes,
};

/** The creature growth numbers (ADR-033 section 3). */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Growth"))
class PTGAMEPLAY_API UPTGrowthSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Growth", meta = (ClampMin = "1", ClampMax = "255"))
	int32 MaxSteps = 20;

	UPROPERTY(config, EditAnywhere, Category = "Growth", meta = (ClampMin = "1"))
	int32 StepsPerBand = 5;

	/** The cube cost of the first, second... step inside every band. */
	UPROPERTY(config, EditAnywhere, Category = "Growth")
	TArray<int32> CubesPerStep;

	UPROPERTY(config, EditAnywhere, Category = "Growth", meta = (ClampMin = "0"))
	float StatBonusPerStep = 0.02f;

	/** Growth required to evolve into stage 2, then stage 3. */
	UPROPERTY(config, EditAnywhere, Category = "Evolution")
	TArray<int32> EvolveSteps;

	/**
	 * Growth opens moves too (ADR-033; the trainer's level still opens them its own way): the first move a species
	 * learns after its starting ones is open at the first step of this list, the second at the second, and so on.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Growth")
	TArray<int32> MoveUnlockSteps;

	UPROPERTY(config, EditAnywhere, Category = "Evolution")
	bool bEvolutionNeedsGrowth = true;

	UPROPERTY(config, EditAnywhere, Category = "Cubes", meta = (ClampMin = "1"))
	int32 FirstCubeItemId = 2000;

	/** Type.* leaf names in their stable cube id order. */
	UPROPERTY(config, EditAnywhere, Category = "Cubes")
	TArray<FName> ElementOrder;

	/** The cube tiers' names, in tier order (Basic, Medium, Ultra, Mega): the icons are named after them. */
	UPROPERTY(config, EditAnywhere, Category = "Cubes")
	TArray<FName> TierNames;

	/** Where the cube icons are (Tools/unreal/ui_cube_icons.py): T_PT_Cube_<Element>_<Tier> in this folder. */
	UPROPERTY(config, EditAnywhere, Category = "Cubes")
	FString CubeIconFolder;
};

namespace PTGrowth
{
	/** The zero-based band of a one-based step: steps 1..5 are band 0. */
	PTGAMEPLAY_API int32 BandOf(int32 Step, int32 StepsPerBand);
	/** The cube cost to move from CurrentStep to the next one; zero at the maximum or for invalid settings. */
	PTGAMEPLAY_API int32 CostOfNextStep(int32 CurrentStep, const UPTGrowthSettings& Settings);
	/** Stable cube item id from the zero-based element and tier. */
	PTGAMEPLAY_API int32 CubeItemId(int32 ElementIndex, int32 Tier, int32 FirstCubeItemId);
	/** The element index and tier of a cube item (the inverse of CubeItemId); false for an item that is no cube. */
	PTGAMEPLAY_API bool CubeOfItem(int32 ItemId, int32 FirstCubeItemId, int32 NumElements, int32 NumTiers, int32& OutElement, int32& OutTier);
	/** The icon of a cube item ("<folder>/T_PT_Cube_<Element>_<Tier>.T_PT_Cube_<Element>_<Tier>"), or an empty path. */
	PTGAMEPLAY_API FSoftObjectPath CubeIconPath(int32 ItemId, const UPTGrowthSettings& Settings);
	/** Index of the species' first Type.* tag in ElementOrder, or INDEX_NONE. */
	PTGAMEPLAY_API int32 ElementIndex(const FGameplayTagContainer& Types, const TArray<FName>& ElementOrder);
	/** Health, attack and defense multiplier at Step. */
	PTGAMEPLAY_API float StatMultiplier(int32 Step, float BonusPerStep);
	PTGAMEPLAY_API EPTGrowthCheck Check(bool bOwnsCreature, int32 CurrentStep, int32 MaxSteps, int32 CubesHeld, int32 Cost);
	PTGAMEPLAY_API bool CanEvolve(int32 Step, int32 TargetStage, const TArray<int32>& EvolveSteps, bool bNeeded);
	/** Whether growth step Step opens the MoveOrder-th (0 first) move a species learns after its starting ones. */
	PTGAMEPLAY_API bool UnlocksMove(int32 Step, int32 MoveOrder, const TArray<int32>& MoveUnlockSteps);
}
