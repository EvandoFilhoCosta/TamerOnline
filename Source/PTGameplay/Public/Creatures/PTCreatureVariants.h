// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Creatures/PTCreatureTypes.h"

/** Wild creature variants (Vol. 2 ch. 9, ADR-019): pure rules, so the brain, the spawner and the tests agree. */
namespace PTCreatureVariants
{
	/** A Leader is Aggressive; every other wild creature, and any partner, is Passive. */
	PTGAMEPLAY_API EPTTemperament GetTemperament(EPTCreatureVariant Variant, bool bIsPartner);

	/** The gameplay tag of a variant (Variant.Leader...); none for Normal. */
	PTGAMEPLAY_API FGameplayTag GetTag(EPTCreatureVariant Variant);

	/** The name shown for a variant: "{0} (Leader)" from the PTCreatures String Table ("Variant.Leader.Name"). */
	PTGAMEPLAY_API FText FormatName(const FText& Name, EPTCreatureVariant Variant);

	/** The body's visual scale factor (UPTCreatureSettings::LeaderVisualScale for a Leader, else 1). */
	PTGAMEPLAY_API float GetVisualScale(EPTCreatureVariant Variant);

	/** The Variant layer's multipliers (UPTCreatureSettings): false for a variant that has no layer (Normal). */
	PTGAMEPLAY_API bool GetMultipliers(EPTCreatureVariant Variant, float& OutHealth, float& OutOffense);

	/**
	 * A creature sent out by an NPC trainer: no loot, no kill experience, no quest count, and its body leaves at once.
	 * What its fight pays is the trainer's reward (PTTrainerBattle).
	 */
	PTGAMEPLAY_API bool IsTrainerTeam(EPTCreatureVariant Variant);

	/** A shiny's own multipliers (UPTCreatureSettings): one set while it is wild, a smaller one once it is someone's. */
	PTGAMEPLAY_API void GetShinyMultipliers(bool bIsPartner, float& OutHealth, float& OutOffense);

	/**
	 * Everything the Variant layer multiplies by: the variant's and, for a shiny, the shiny's on top. False when there
	 * is nothing to multiply (a common creature that is not shiny).
	 */
	PTGAMEPLAY_API bool GetLayerMultipliers(EPTCreatureVariant Variant, bool bShiny, bool bIsPartner, float& OutHealth, float& OutOffense);

	/** Can a ball take it? A mini-boss, a Shadow captain and a trainer's creature never (Vol. 2 ch. 9). */
	PTGAMEPLAY_API bool IsCapturable(EPTCreatureVariant Variant);

	/** Do its drops use the sheet's bonus rows (the ones marked for Leaders)? Every variant above Normal. */
	PTGAMEPLAY_API bool HasBonusDrops(EPTCreatureVariant Variant);

	/** The MINIBOSS rows of the drop sheet too (drops.csv): a mini-boss and a Shadow captain. */
	PTGAMEPLAY_API bool HasBossDrops(EPTCreatureVariant Variant);
}
