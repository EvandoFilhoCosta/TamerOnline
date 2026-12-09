// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** Pure camera and movement math, kept apart from the actors so it can be unit-tested. */
namespace PTCameraMath
{
	/**
	 * World-space movement direction for a 2D input (X = right, Y = forward), relative to a camera yaw in degrees.
	 * The result is flat (Z = 0). Its length is the input's length, so an analog stick keeps partial speed.
	 */
	inline FVector MoveDirectionFromYaw(float CameraYawDegrees, const FVector2D& Input)
	{
		const FRotator YawOnly(0.f, CameraYawDegrees, 0.f);
		const FVector Forward = YawOnly.RotateVector(FVector::ForwardVector);
		const FVector Right = YawOnly.RotateVector(FVector::RightVector);
		return Forward * Input.Y + Right * Input.X;
	}

	/** Target arm length after a zoom step. Positive input zooms in (shorter arm). */
	inline float ClampZoom(float CurrentTarget, float ZoomInput, float ZoomStep, float MinLength, float MaxLength)
	{
		return FMath::Clamp(CurrentTarget - ZoomInput * ZoomStep, MinLength, MaxLength);
	}
}
