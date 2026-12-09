// Copyright TamerOnline. All Rights Reserved.

#include "Touch/PTTouchInput.h"
#include "Framework/PTPlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"

namespace PTTouchInput
{
	const UPTInputConfig* GetInputConfig(const APlayerController* PlayerController)
	{
		const APTPlayerController* PTController = Cast<APTPlayerController>(PlayerController);
		return PTController ? PTController->GetInputConfig() : nullptr;
	}

	void InjectAction(const APlayerController* PlayerController, const UInputAction* Action, const FInputActionValue& RawValue)
	{
		if (!PlayerController || !Action)
		{
			return;
		}
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			// Injection goes through the action's own modifiers and triggers, like a real key (EnhancedPlayerInput.cpp).
			Subsystem->InjectInputForAction(Action, RawValue, {}, {});
		}
	}
}
