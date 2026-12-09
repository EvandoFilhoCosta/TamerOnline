// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class AAIController;

/** What a following partner does this update (Vol. 2 ch. 6.2). */
enum class EPTFollowAction : uint8
{
	None,
	/** Walk toward the trainer (a new path request). */
	Move,
	/** Close enough: stop. */
	Stop,
	/** Too far or stuck: the rescue teleport beside the trainer. */
	Teleport,
};

/** The follow distances (UPTCreatureSettings, provisional numbers). */
struct FPTFollowRules
{
	/** Starts walking when the trainer is this far (cm)... */
	float StartDistance = 350.f;
	/** ...and stops at this distance: different numbers, so it never jitters at one threshold (hysteresis). */
	float StopDistance = 180.f;
	/** While walking, asks for a new path only when the trainer moved this far since the last request. */
	float RepathDistance = 100.f;
	/** Beyond this distance, teleports beside the trainer. */
	float TeleportDistance = 2500.f;
	/** Walking without getting closer for this long (s): teleports too. */
	float StuckSeconds = 3.f;
	/** Farther than this (cm), it walks at CatchUpSpeedScale x its speed to come back (the user's night block 4). */
	float CatchUpDistance = 700.f;
	float CatchUpSpeedScale = 1.6f;
	/** Farther than this (cm) for OffscreenSeconds, it teleports: it never stays off screen for long. */
	float ScreenDistance = 1200.f;
	float OffscreenSeconds = 3.f;
	/** With a target selected by its trainer, it walks to this distance (cm) from the target instead of following. */
	float EngageDistance = 200.f;
	/** A partner told to stay is left alone up to this distance (cm) from its trainer; beyond it the order ends. */
	float StayMaxDistance = 2500.f;
};

/** A partner's follow memory between updates (server). */
struct FPTFollowMemory
{
	bool bMoving = false;
	FVector GoalOwnerLocation = FVector::ZeroVector;
	float LastDistance = 0.f;
	float SecondsWithoutProgress = 0.f;
	/** How long it has been farther than ScreenDistance from its trainer (s). */
	float SecondsFar = 0.f;
	/** The target it is walking to, if any (a selection of its trainer). */
	TWeakObjectPtr<AActor> EngagedTarget;
	/** Rescue teleports so far (the battery checks a normal follow needs none). */
	int32 Teleports = 0;
};

namespace PTPartnerFollow
{
	/**
	 * The decision (pure; PT.Gameplay.Partner.FollowDecide). Distance: partner to trainer (2D, cm). OwnerMovedSinceGoal:
	 * how far the trainer moved since the last path request.
	 */
	PTGAMEPLAY_API EPTFollowAction Decide(float Distance, float OwnerMovedSinceGoal, float SecondsWithoutProgress, bool bMoving, const FPTFollowRules& Rules);

	/** The rules from UPTCreatureSettings. */
	PTGAMEPLAY_API FPTFollowRules GetRules();

	/** The speed scale for a distance to the trainer: CatchUpSpeedScale beyond CatchUpDistance, else 1 (pure). */
	PTGAMEPLAY_API float SpeedScaleFor(float Distance, const FPTFollowRules& Rules);

	/** True when a Stay order ends by itself: the trainer went farther than StayMaxDistance (pure). */
	PTGAMEPLAY_API bool StayEnds(float Distance, const FPTFollowRules& Rules);

	/** True when it has been too far for too long and must teleport back (pure). Engaging a target never counts. */
	PTGAMEPLAY_API bool IsOffscreenTooLong(float SecondsFar, bool bEngaging, const FPTFollowRules& Rules);

	/**
	 * One update for the partner AI (server): measures, decides and acts, through the AI controller's MoveTo (CMC and
	 * pathfinding, rule 2) or a rescue teleport. Shared by the StateTree task and the plan-B component.
	 */
	PTGAMEPLAY_API void Step(AAIController& Controller, FPTFollowMemory& Memory, float DeltaTime);

	/** Rescue teleports on this server since it started (a diagnostic: the battery checks a normal follow needs none). */
	PTGAMEPLAY_API int32 GetTotalRescueTeleports();
}
