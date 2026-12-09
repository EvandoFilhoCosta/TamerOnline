// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** What a pointer press means. */
enum class EPTPointerIntent : uint8
{
	None,
	Move,
	Select,
	/** Use it: interact when in range, or walk into range and then interact (ADR-008). */
	Interact,
};

/** Pure click-to-move logic, kept apart from the component so it can be unit-tested (ADR-002). */
namespace PTClickMoveMath
{
	/**
	 * Decides what a pointer press does from what is under the cursor.
	 * An interactable wins, then a selectable target (both even with click-to-move off); any other hit is a move if
	 * click-to-move is on.
	 */
	inline EPTPointerIntent DecidePointerIntent(bool bHit, bool bHitSelectable, bool bClickToMoveEnabled, bool bHitInteractable = false)
	{
		if (!bHit)
		{
			return EPTPointerIntent::None;
		}
		if (bHitInteractable)
		{
			return EPTPointerIntent::Interact;
		}
		if (bHitSelectable)
		{
			return EPTPointerIntent::Select;
		}
		return bClickToMoveEnabled ? EPTPointerIntent::Move : EPTPointerIntent::None;
	}

	/**
	 * Index of the waypoint to walk toward next: skips every waypoint within AcceptRadius (2D, Z ignored) of Location,
	 * starting at Index. Returns Points.Num() once the whole path is done.
	 */
	inline int32 AdvanceWaypoint(const TArray<FVector>& Points, int32 Index, const FVector& Location, float AcceptRadius)
	{
		Index = FMath::Max(Index, 0);
		const double AcceptSq = FMath::Square(static_cast<double>(AcceptRadius));
		while (Index < Points.Num() && FVector::DistSquared2D(Points[Index], Location) <= AcceptSq)
		{
			++Index;
		}
		return Index;
	}

	/** Flat unit direction from From to To, or zero when they are (nearly) at the same 2D spot. */
	inline FVector MoveInputToward(const FVector& From, const FVector& To)
	{
		return FVector(To.X - From.X, To.Y - From.Y, 0.0).GetSafeNormal();
	}
}
