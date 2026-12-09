// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTHudSettings.generated.h"

class UUserWidget;

/** A system button of the HUD's corner (screen 2.1): which panel it opens and what its key reads on each device. */
USTRUCT()
struct FPTHudButton
{
	GENERATED_BODY()

	/** "Bag", "Moves" or "Dex": the panel, and the PTUI text key "Hud.Button.<Id>". */
	UPROPERTY(config, EditAnywhere, Category = "HUD")
	FName Id;

	UPROPERTY(config, EditAnywhere, Category = "HUD")
	FString Keyboard;

	UPROPERTY(config, EditAnywhere, Category = "HUD")
	FString Gamepad;
};

/**
 * Widgets built in code that every local player's controller creates at the start (DefaultGame.ini): a new screen
 * needs a line here, not a Blueprint edit. The widgets that have a Blueprint shell keep their own class reference on
 * the controller.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT HUD"))
class PTGAMEPLAY_API UPTHudSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Widgets")
	TArray<TSoftClassPtr<UUserWidget>> ExtraWidgets;

	/**
	 * The first minutes' tutorial: the tracked quest's card says how to do it on the device in use (PTDialogue
	 * "Quest.<Id>.Hint.KBM" / ".Pad" / ".Touch") while the trainer's level is at most this (0: never).
	 */
	UPROPERTY(config, EditAnywhere, Category = "HUD", meta = (ClampMin = "0"))
	int32 TutorialMaxLevel = 3;

	/**
	 * Widgets built in code that sit in front of everything else of the HUD (the conversation box, the login screens):
	 * the user's test of 2026-10-22, a box was partly behind the move bar's pieces.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Widgets")
	TArray<TSoftClassPtr<UUserWidget>> FrontWidgets;

	/** HUD widgets that remain visible over a Full panel (the chat invite and transient toasts). */
	UPROPERTY(config, EditAnywhere, Category = "Widgets")
	TArray<TSoftClassPtr<UUserWidget>> FullScreenPersistentWidgets;

	/**
	 * What the key of each move slot reads while the player is on the gamepad, in slot order (the user's layout,
	 * ADR-025 sections 3 and 18: A, Y, X, B, and the same with LT held). Keep it in step with IMC_Gamepad
	 * (Tools/unreal/m1_create_input_assets.py). On the keyboard the key is the slot's number.
	 */
	UPROPERTY(config, EditAnywhere, Category = "HUD")
	TArray<FString> GamepadSkillLabels;

	/** The buttons of the bottom right corner, in order. Keep the keys in step with the input script. */
	UPROPERTY(config, EditAnywhere, Category = "HUD")
	TArray<FPTHudButton> SystemButtons;

	/** The key of IA_ThrowBall on each device, beside the ball of the corner. */
	UPROPERTY(config, EditAnywhere, Category = "HUD")
	FPTHudButton BallButton;

	/** The key of IA_QuickItem on each device, beside the second quick item (the potion the game picks by itself). */
	UPROPERTY(config, EditAnywhere, Category = "HUD")
	FPTHudButton QuickItemButton;

	/**
	 * Item ids shown as quick items after the ball. The first is used by IA_QuickItem; the next ones by the keys of the
	 * move slots that are not in play (7 and 8; LT + X and LT + B), the user's answer of 2026-10-21, provisional.
	 */
	UPROPERTY(config, EditAnywhere, Category = "HUD")
	TArray<int32> QuickItemIds;

	/** How far the minimap sees (cm). */
	UPROPERTY(config, EditAnywhere, Category = "HUD", meta = (ClampMin = "500"))
	float MinimapRange = 3000.f;
};
