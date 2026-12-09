// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PTCreatureDepot.generated.h"

/** How a "store" or "withdraw" request for a creature ended (server). Only this enum and the species id go back. */
UENUM()
enum class EPTCreatureMoveResult : uint8
{
	Ok,
	/** The creature depot is only reachable at a depot point. */
	NotAtDepot,
	/** Storing: it is the only creature of the team (a trainer always carries at least one). */
	LastCreature,
	/** Withdrawing: the team already has its six. */
	TeamFull,
	/** Storing: the creature depot has no room. */
	DepotFull,
	/** Not while the trainer or that creature is in combat. */
	InCombat,
	/** Server only: a creature that isn't where the request says. */
	Invalid,
};

/** The facts of one request, gathered by the server from its own state. */
struct FPTCreatureMoveRequest
{
	/** True = from the team to the depot; false = from the depot to the team. */
	bool bToDepot = true;
	/** The record is in the list it would leave. */
	bool bHasRecord = false;
	/** The depot is open for this player and its trainer still stands at the depot point. */
	bool bAtDepot = false;
	bool bInCombat = false;
	int32 TeamCount = 0;
	int32 TeamCapacity = 6;
	int32 DepotCount = 0;
	int32 DepotCapacity = 0;
};

/**
 * The creature depot (the "DP"; M4, Vol. 2 ch. 11.1 and Vol. 3 ch. 8.3): the creatures a character owns beyond its
 * team. A second record list on the PlayerState (APTPlayerState::GetCreatureDepot, owner only). A capture with a full
 * team lands there; storing and withdrawing happen only at a depot point, through Net.Action.MoveCreature, and the
 * team always keeps between one and six creatures. The record moves whole: the same instance, nothing recreated.
 */
namespace PTCreatureDepot
{
	/** The server's checks, in order (pure). */
	PTGAMEPLAY_API EPTCreatureMoveResult Check(const FPTCreatureMoveRequest& Request);
}
