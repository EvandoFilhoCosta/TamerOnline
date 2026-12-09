// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureInstance.h"
#include "PTEvolution.generated.h"

class APTPlayerController;
class UPTSpeciesData;
struct FPTEvolution;

/** How an evolution request ended (server). Only this enum and two species ids go back to the player. */
UENUM()
enum class EPTEvolveResult : uint8
{
	/** The creature is now the new species: the same instance, a new SpeciesId. */
	Evolved,
	/** None of the player's creatures (or not the one named) evolves this way. Nothing is consumed. */
	NothingToEvolve,
	/** The evolution needs a higher trainer level (species data). Nothing is consumed. */
	LevelTooLow,
	/** Not while the trainer or the creature is in combat. Nothing is consumed. */
	InCombat,
	/** The creature has not reached the growth step needed for the target stage. Nothing is consumed. */
	NeedsGrowth,
	/** Server only: a request an honest client never sends (an item or a creature the player doesn't have). */
	Invalid,
};

/** The facts of one evolution request, gathered by the server from its own state. */
struct FPTEvolveRequest
{
	/** The creature's record exists in the player's team. */
	bool bHasRecord = false;
	/** The evolution its species has for the item used (or for "no item"), or null. */
	const FPTEvolution* Evolution = nullptr;
	/** The species it evolves into exists in the catalog. */
	bool bTargetKnown = false;
	int32 TrainerLevel = 1;
	bool bInCombat = false;
	/** Pure fact gathered from PTGrowth and the target's dex stage. */
	bool bMeetsGrowth = true;
};

/**
 * Evolution (M4, Vol. 2 ch. 12.3): by stone and trainer level, both from the species data (`evolve_item`,
 * `evolve_min_trainer_level`; an evolution with no item is by trainer level alone). The player chooses when. Evolving
 * changes SpeciesId **inside the same instance**: InstanceId, potential, enhancement, shiny, held item, binding and move
 * upgrades stay; the creature keeps its moves and gains the new species' starting moves in its empty slots.
 */
namespace PTEvolution
{
	/**
	 * The evolution of Species that ItemId triggers (pure): the one that requires exactly that item; with ItemId 0, the
	 * one that requires no item (by trainer level alone). Null if there is none.
	 */
	PTGAMEPLAY_API const FPTEvolution* FindEvolution(const UPTSpeciesData& Species, int32 ItemId);

	/** The server's checks, in order (pure). Evolved = go ahead. */
	PTGAMEPLAY_API EPTEvolveResult Check(const FPTEvolveRequest& Request);

	/**
	 * Turns Record into a creature of To (pure): the new SpeciesId; the equipped moves the new species still knows stay
	 * in their slots, the others leave, and the empty slots take the new species' starting moves in list order; Health
	 * and Mana keep their fractions of the new maximums (a fainted creature stays fainted). Everything else is untouched.
	 */
	PTGAMEPLAY_API void Apply(FPTCreatureInstance& Record, const UPTSpeciesData& From, const UPTSpeciesData& To);

	/**
	 * Server: Player evolves a creature of its team with the item ItemInstanceId (an invalid id = an evolution that
	 * needs no item). CreatureInstanceId names the creature; invalid = the server picks: the creature that is out if
	 * this evolves it, else the first of the team it evolves. The species load asynchronously; OnDone gets the result
	 * and the species ids before and after (0 when unknown). One unit of the item is consumed only when it happens. A
	 * creature that is out goes back to its ball and comes out again as the new species.
	 */
	PTGAMEPLAY_API void TryEvolve(APTPlayerController& Player, const FGuid& ItemInstanceId, const FGuid& CreatureInstanceId,
		TFunction<void(EPTEvolveResult, int32, int32)> OnDone);
}
