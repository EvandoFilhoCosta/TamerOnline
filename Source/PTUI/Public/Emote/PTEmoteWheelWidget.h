// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Common/PTWheelLook.h"
#include "PTEmoteWheelWidget.generated.h"

class UButton;
class UPTEmoteSet;
class UTextBlock;
enum class EPTEmoteBody : uint8;
enum class EPTEmoteWheelEvent : uint8;

namespace PTEmoteWheel
{
	/**
	 * The entry a direction points at (pure): entry 0 is at the top, the others follow clockwise. Direction is X = right,
	 * Y = up; shorter than DeadZone (or no entries) = INDEX_NONE.
	 */
	PTUI_API int32 IndexFromDirection(const FVector2D& Direction, int32 Count, float DeadZone);
}

/**
 * The emote wheel (M2 S8, emotes.md §2): opened by holding IA_Emote (T, R1, the touch "Emote" button). Two pages, the
 * trainer's emotes and the active creature's; the entries are the body's UPTEmoteSet, named by the PTUI String Table
 * ("Emote.<Id>").
 * - Mouse: point at an entry and release the key, or click it. Gamepad: push the move stick towards it and release.
 *   Touch: tap it (the wheel stays open after the button is released with nothing pointed at).
 * - The other page: the center button, or IA_SwitchTarget (Tab, the gamepad and touch "switch" control).
 * The controller owns the open state (APTPlayerController::OnEmoteWheel) and sends the request; the server decides
 * (Net.Action.Emote). The look is the canvas's wheel (ui.md 4.5, FPTWheelLook).
 */
UCLASS()
class PTUI_API UPTEmoteWheelWidget : public UCommonUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Distance of the entries from the center (px, before DPI scale). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0"))
	float Radius = 186.f;

	/** The mouse must be this far from the center to point at an entry (px, before DPI scale). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0"))
	float MouseDeadZone = 50.f;

	/** The stick must be pushed this far to point at an entry (0-1). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float StickDeadZone = 0.5f;

	/** How often the pointed entry is updated while the wheel is open (s). A timer, no tick. */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0.01"))
	float UpdateInterval = 0.033f;

private:
	static constexpr int32 MaxEntries = 8;

	void BuildLayout();
	void HandleWheelEvent(EPTEmoteWheelEvent Event);
	/** Fills the entries from the page's emote set. */
	void Refresh();
	void UpdatePointed();
	void SetPointed(int32 Index);
	void Pick(int32 Index);
	const UPTEmoteSet* FindEmoteSet(EPTEmoteBody Body) const;

	void HandleClicked(int32 Index);
	void OnPageClicked();

	UPROPERTY(Transient)
	FPTWheelLook Look;

	bool bCreaturePage = false;
	int32 EntryCount = 0;
	int32 Pointed = INDEX_NONE;
	FTimerHandle Timer;
	FDelegateHandle WheelHandle;
};
