// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"

class APlayerController;
class UInputAction;
class UPTInputConfig;

/** Shared helpers for the on-screen controls: they feed the same input actions as keyboard and gamepad (ADR-002). */
namespace PTTouchInput
{
	/** The input config of the widget's owning PTPlayerController, or null. */
	const UPTInputConfig* GetInputConfig(const APlayerController* PlayerController);

	/** Injects one frame of input for Action, as if a key mapped to it produced RawValue. */
	void InjectAction(const APlayerController* PlayerController, const UInputAction* Action, const FInputActionValue& RawValue);
}
