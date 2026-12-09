// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

/** What the server makes of an interaction request before the target runs it (ADR-003, ADR-008). */
enum class EPTInteractCheck : uint8
{
	Ok,
	/** Honest races, dropped at Verbose: the target is gone, no body right now, or the trainer is dead. */
	DropNoTarget,
	DropNoPawn,
	DropDead,
	/** Invalid: an honest client never sends these (no prompt is shown for them). */
	InvalidNotInteractable,
	InvalidDisabled,
	InvalidOutOfRange,
	/** Blocked sight: lag can disagree at a corner, so it is logged and dropped, not counted as Invalid. */
	BlockedLineOfSight,
};

/** The facts the server gathers about one request. Kept apart from the world so the rules are unit-tested. */
struct FPTInteractRequest
{
	bool bTargetExists = false;
	bool bHasPawn = false;
	bool bTrainerDead = false;
	bool bHasHandler = false;
	bool bEnabled = false;
	float Distance = 0.f;
	float Range = 0.f;
	float Tolerance = 0.f;
	bool bNeedsLineOfSight = false;
	bool bHasLineOfSight = false;
};

namespace PTInteraction
{
	/** The server's checks, in order (docs/gdd/interacao.md §3). Line of sight is only looked at when needed. */
	inline EPTInteractCheck CheckRequest(const FPTInteractRequest& Request)
	{
		if (!Request.bTargetExists)
		{
			return EPTInteractCheck::DropNoTarget;
		}
		if (!Request.bHasPawn)
		{
			return EPTInteractCheck::DropNoPawn;
		}
		// Fainted joins Dead here when it exists (Vol. 2).
		if (Request.bTrainerDead)
		{
			return EPTInteractCheck::DropDead;
		}
		if (!Request.bHasHandler)
		{
			return EPTInteractCheck::InvalidNotInteractable;
		}
		if (!Request.bEnabled)
		{
			return EPTInteractCheck::InvalidDisabled;
		}
		if (Request.Distance > Request.Range + Request.Tolerance)
		{
			return EPTInteractCheck::InvalidOutOfRange;
		}
		if (Request.bNeedsLineOfSight && !Request.bHasLineOfSight)
		{
			return EPTInteractCheck::BlockedLineOfSight;
		}
		return EPTInteractCheck::Ok;
	}

	/**
	 * True if nothing blocks the Visibility channel between From and To, ignoring the viewer and the target actor
	 * (the target's own mesh may hold the interaction point). The client's focus and the server use the same test.
	 */
	PTGAMEPLAY_API bool HasLineOfSight(const UWorld* World, const FVector& From, const FVector& To, const AActor* Viewer, const AActor* Target);
}
