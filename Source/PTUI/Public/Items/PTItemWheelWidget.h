// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Common/PTWheelLook.h"
#include "PTItemWheelWidget.generated.h"

enum class EPTEmoteWheelEvent : uint8;

/**
 * The quick items' wheel (ui.md 4.5, Wheels.dc.html; the gamepad only): D-pad Right held shows the usable items the
 * character carries around a ring; the left stick points, the release uses the item pointed at through the bag's own
 * request (Net.Action.UseItem: the server decides, on the creature out). Releasing with nothing pointed at uses nothing.
 * The controller owns the open state (APTPlayerController::OnItemWheel).
 */
UCLASS()
class PTUI_API UPTItemWheelWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxEntries = 8;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** The stick must be pushed this far to point at an item (0-1). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0", ClampMax = "1"))
	float StickDeadZone = 0.5f;

	/** How often the pointed item is updated while the wheel is open (s). A timer, no tick. */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0.01"))
	float UpdateInterval = 0.033f;

private:
	void HandleWheelEvent(EPTEmoteWheelEvent Event);
	void HandleClicked(int32 Index);
	void Refresh();
	void UpdatePointed();
	void SetPointed(int32 Index);
	void Use(int32 Index);

	UPROPERTY(Transient)
	FPTWheelLook Look;

	TArray<int32> ItemIds;
	int32 Pointed = INDEX_NONE;
	bool bRetried = false;
	FTimerHandle Timer;
	FDelegateHandle WheelHandle;
};
