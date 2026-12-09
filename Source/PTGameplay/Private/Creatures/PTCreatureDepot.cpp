// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureDepot.h"

EPTCreatureMoveResult PTCreatureDepot::Check(const FPTCreatureMoveRequest& Request)
{
	if (!Request.bHasRecord)
	{
		return EPTCreatureMoveResult::Invalid;
	}
	if (!Request.bAtDepot)
	{
		return EPTCreatureMoveResult::NotAtDepot;
	}
	if (Request.bInCombat)
	{
		return EPTCreatureMoveResult::InCombat;
	}
	if (Request.bToDepot)
	{
		if (Request.TeamCount <= 1)
		{
			return EPTCreatureMoveResult::LastCreature;
		}
		return Request.DepotCount < Request.DepotCapacity ? EPTCreatureMoveResult::Ok : EPTCreatureMoveResult::DepotFull;
	}
	return Request.TeamCount < Request.TeamCapacity ? EPTCreatureMoveResult::Ok : EPTCreatureMoveResult::TeamFull;
}
