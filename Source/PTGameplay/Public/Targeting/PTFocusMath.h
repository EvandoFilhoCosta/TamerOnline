// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** The numbers of one focus pick (from UPTInteractionSettings). */
struct FPTFocusRules
{
	float FrontConeHalfAngleDeg = 70.f;
	float CloseRadius = 120.f;
	float AnglePenalty = 1.f;
	float SwitchMargin = 0.2f;
};

/** Pure focus scoring (ADR-008), kept apart from the component so it can be unit-tested. Lower score = better. */
namespace PTFocusMath
{
	/**
	 * Score of a candidate at Target for a trainer at Origin facing Forward, or a negative value if it can't be
	 * focused: farther than Range, or outside the front cone while farther than CloseRadius. The angle is flat (2D);
	 * the distance is 3D, so a candidate on another floor is out of range.
	 */
	inline float Score(const FVector& Origin, const FVector& Forward, const FVector& Target, float Range, const FPTFocusRules& Rules)
	{
		const FVector Delta = Target - Origin;
		const float Distance = Delta.Size();
		if (Distance > Range)
		{
			return -1.f;
		}
		const FVector Flat = FVector(Delta.X, Delta.Y, 0.0).GetSafeNormal();
		const FVector FlatForward = FVector(Forward.X, Forward.Y, 0.0).GetSafeNormal();
		const float Cos = (Flat.IsNearlyZero() || FlatForward.IsNearlyZero()) ? 1.f : static_cast<float>(FVector::DotProduct(Flat, FlatForward));
		if (Distance > Rules.CloseRadius && Cos < FMath::Cos(FMath::DegreesToRadians(Rules.FrontConeHalfAngleDeg)))
		{
			return -1.f;
		}
		return Distance * (1.f + Rules.AnglePenalty * (1.f - Cos) * 0.5f);
	}

	/**
	 * Whether the focus moves from the current candidate to the best one. CurrentScore < 0 means the current one is
	 * gone or no longer valid, so any valid best wins; otherwise the best must beat it by the margin (no flicker).
	 */
	inline bool ShouldSwitch(float CurrentScore, float BestScore, float SwitchMargin)
	{
		if (BestScore < 0.f)
		{
			return CurrentScore < 0.f;
		}
		return CurrentScore < 0.f || BestScore < CurrentScore * (1.f - SwitchMargin);
	}

	/** The entry after Current in a list sorted best first, wrapping around; the first one if Current isn't in it. */
	template <typename T>
	int32 NextInCycle(const TArray<T>& Sorted, const T& Current)
	{
		if (Sorted.IsEmpty())
		{
			return INDEX_NONE;
		}
		const int32 Index = Sorted.IndexOfByKey(Current);
		return Index == INDEX_NONE ? 0 : (Index + 1) % Sorted.Num();
	}
}
