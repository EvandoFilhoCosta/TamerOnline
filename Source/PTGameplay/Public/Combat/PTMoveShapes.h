// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureTypes.h"

class AActor;
class UPTMoveData;
class UWorld;

/**
 * The ground a shaped move covers, frozen when the move is cast (Vol. 2 ch. 7.1): what is marked on the floor is what
 * hits, so stepping out of the mark dodges it. Everything is measured on the ground plane (2D).
 */
struct PTGAMEPLAY_API FPTMoveArea
{
	EPTMoveShape Shape = EPTMoveShape::Single;
	/** Cone and Line: the caster's spot. Area: the circle's center. */
	FVector Origin = FVector::ZeroVector;
	/** Cone and Line: the direction, flat and unit length. */
	FVector Forward = FVector::ForwardVector;
	/** Cone and Line: how far it reaches (cm). */
	float Range = 0.f;
	/** Cone: the full angle (degrees). Line: the width (cm). Area: the radius (cm). */
	float Size = 0.f;
};

namespace PTMoveShapes
{
	/**
	 * The area of Move cast from CasterLocation (pure). A Cone or a Line points at Target (or along CasterForward with
	 * none); an Area is centered on Target, no farther than the move's Range from the caster, or on the caster itself
	 * when the move has no Range.
	 */
	PTGAMEPLAY_API FPTMoveArea Make(const UPTMoveData& Move, const FVector& CasterLocation, const FVector& CasterForward, const FVector* Target);

	/** Is a body of BodyRadius standing at Point touched by Area (pure, 2D)? Never for Single and Self. */
	PTGAMEPLAY_API bool Contains(const FPTMoveArea& Area, const FVector& Point, float BodyRadius);

	/**
	 * Server: every living body in Area that Attacker may both target and damage (UPTHostility: so never its own side,
	 * and never a trainer whose creature is out).
	 */
	PTGAMEPLAY_API TArray<AActor*> CollectVictims(const UWorld& World, const AActor& Attacker, const FPTMoveArea& Area);

	/** Does the move need a selected target? A Self move and an Area with no Range (around the caster) don't. */
	PTGAMEPLAY_API bool NeedsTarget(const UPTMoveData& Move);

	/** How close the caster must be to its target to use the move (cm, before body radii): the Range, plus most of an Area's radius. */
	PTGAMEPLAY_API float GetReach(const UPTMoveData& Move);

	/** The seconds of cooldown a miss gives back: Cooldown x MissRefund (0-1), never more than what is left (pure). */
	PTGAMEPLAY_API float MissRefundSeconds(float Cooldown, float MissRefund, float Remaining);

	/** The largest Size or Range the telegraph cue carries (whole units: cm or degrees). */
	inline constexpr int32 MaxPackedUnit = 4095;

	/**
	 * An area's Size and Range as one number for the telegraph cue (pure). A GameplayCue carries two floats, and its
	 * level fields hold 5 bits (a Range of 700 arrived as 0): both are rounded to whole units, clamped to
	 * MaxPackedUnit, and packed so that the result is exact in a float.
	 */
	PTGAMEPLAY_API float PackSizeAndRange(float Size, float Range);
	PTGAMEPLAY_API void UnpackSizeAndRange(float Packed, float& OutSize, float& OutRange);
}
