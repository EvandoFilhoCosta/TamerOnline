// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PTInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

/** The three input device families (ADR-002). Each has its own mapping context; touch uses on-screen controls. */
UENUM(BlueprintType)
enum class EPTInputDevice : uint8
{
	KeyboardMouse,
	Gamepad,
	Touch,
};

/**
 * An action that has no binding on one device, and why (CLAUDE.md "Input on every device"). Written by
 * Tools/unreal/m1_create_input_assets.py; PT.UI.Input.DeviceCoverage fails on a gap without one.
 */
USTRUCT(BlueprintType)
struct FPTInputDeviceException
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coverage")
	TObjectPtr<UInputAction> Action;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coverage")
	EPTInputDevice Device = EPTInputDevice::KeyboardMouse;

	/** Not applicable, or covered by a dedicated control (joystick, pinch, the interaction prompt). Never empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coverage")
	FString Reason;
};

/**
 * Every input action the player uses, plus one mapping context per input device (ADR-002).
 * Key bindings live in the mapping context assets; this asset only says which actions and contexts exist.
 */
UCLASS(BlueprintType, Const)
class PTGAMEPLAY_API UPTInputConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// --- Mapping contexts: exactly one is active, chosen by the last input device ---
	UPROPERTY(EditDefaultsOnly, Category = "Contexts")
	TObjectPtr<UInputMappingContext> KeyboardMouseContext;

	UPROPERTY(EditDefaultsOnly, Category = "Contexts")
	TObjectPtr<UInputMappingContext> GamepadContext;

	UPROPERTY(EditDefaultsOnly, Category = "Contexts")
	TObjectPtr<UInputMappingContext> TouchContext;

	UPROPERTY(EditDefaultsOnly, Category = "Contexts")
	int32 ContextPriority = 0;

	// --- Actions ---
	/** Axis2D. X = right, Y = forward. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Movement")
	TObjectPtr<UInputAction> Move;

	/** Axis1D. Positive zooms in. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Movement")
	TObjectPtr<UInputAction> Zoom;

	UPROPERTY(EditDefaultsOnly, Category = "Actions|Targeting")
	TObjectPtr<UInputAction> SelectTarget;

	/** Axis2D. Gamepad right-stick flick. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Targeting")
	TObjectPtr<UInputAction> SwitchTarget;

	UPROPERTY(EditDefaultsOnly, Category = "Actions|World")
	TObjectPtr<UInputAction> Interact;

	/** Skill slots 1-6, in order. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Combat")
	TArray<TObjectPtr<UInputAction>> Skills;

	UPROPERTY(EditDefaultsOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> ThrowBall;

	/** The next kind of ball the player carries becomes the one IA_ThrowBall throws (2026-10-11). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> CycleBall;

	UPROPERTY(EditDefaultsOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> QuickItem;

	/** Gamepad (ui.md 4.5): held, the quick items' wheel; the stick points, the release uses the item on the creature out. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> ItemWheel;

	UPROPERTY(EditDefaultsOnly, Category = "Actions|Party")
	TObjectPtr<UInputAction> TogglePartner;

	/** The partner stays where it is, or comes back to following (Vol. 2 ch. 6.3). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Party")
	TObjectPtr<UInputAction> PartnerStay;

	/** Gamepad (ADR-025): the previous / next creature on the party bar; IA_TogglePartner then releases or swaps to it. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Party")
	TObjectPtr<UInputAction> TeamPrevious;

	UPROPERTY(EditDefaultsOnly, Category = "Actions|Party")
	TObjectPtr<UInputAction> TeamNext;

	/** Gamepad (ADR-025): held, it turns the face buttons into attacks 5 and up (a chord; it does nothing by itself). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> SkillModifier;

	/** Party slots 1-6, in order. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Party")
	TArray<TObjectPtr<UInputAction>> PartySlots;

	/** Tap: the quick emote. Hold: the emote wheel, when it exists (docs/gdd/emotes.md). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Social")
	TObjectPtr<UInputAction> Emote;

	/** Opens and closes the bag panel (M3, docs/gdd/itens.md). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|UI")
	TObjectPtr<UInputAction> Bag;

	/** Opens and closes the creature index panel (M4, docs/gdd/bestiary.md). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|UI")
	TObjectPtr<UInputAction> Dex;

	/** The menu (Esc, Start): its tiles open the panels; on the gamepad the bag is reached from it (2026-10-22). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|UI")
	TObjectPtr<UInputAction> Menu;

	/** The map (M). On the gamepad the map is Dex held, so this one has no gamepad key. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|UI")
	TObjectPtr<UInputAction> Map;

	/** Opens and closes the moves panel of a creature of the team (M4, docs/gdd/golpes.md). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|UI")
	TObjectPtr<UInputAction> Moves;

	/** The top-down game camera or the third-person one (the owner, 26/10). Local. */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Camera")
	TObjectPtr<UInputAction> ToggleCamera;

	/** The trainer hides in the creature out and the player steers it, anywhere (the owner, 26/10; masmorras.md). */
	UPROPERTY(EditDefaultsOnly, Category = "Actions|Party")
	TObjectPtr<UInputAction> DirectControl;

	// --- Coverage (CLAUDE.md "Input on every device") ---
	/** Every action above that a device doesn't bind, with the reason. */
	UPROPERTY(EditDefaultsOnly, Category = "Coverage")
	TArray<FPTInputDeviceException> DeviceExceptions;

	/** Every action this config lists, without nulls. */
	TArray<const UInputAction*> GetAllActions() const
	{
		TArray<const UInputAction*> All = { Move, Zoom, SelectTarget, SwitchTarget, Interact, ThrowBall, CycleBall, QuickItem, ItemWheel, TogglePartner, PartnerStay, Emote, Bag, Dex, Moves, TeamPrevious, TeamNext, SkillModifier, ToggleCamera, DirectControl };
		All.Append(Skills);
		All.Append(PartySlots);
		All.RemoveAll([](const UInputAction* Action) { return Action == nullptr; });
		return All;
	}

	/** The exception for this action on this device, or null. */
	const FPTInputDeviceException* FindDeviceException(const UInputAction* Action, EPTInputDevice Device) const
	{
		return DeviceExceptions.FindByPredicate([Action, Device](const FPTInputDeviceException& Entry)
		{
			return Entry.Action == Action && Entry.Device == Device;
		});
	}
};
