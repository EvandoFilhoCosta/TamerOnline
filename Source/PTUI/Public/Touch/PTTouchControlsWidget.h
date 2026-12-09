// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTTouchControlsWidget.generated.h"

class UCanvasPanel;
class UInputAction;
class UPTTouchActionButton;
class UPTVirtualJoystick;
class UWidget;
enum class ECommonInputType : uint8;

/**
 * One on-screen button: which action it fires and where it sits. Anchor is also the alignment, so (1, 1) puts the
 * button's bottom-right corner at Position from the screen's bottom-right corner (inside the safe zone).
 */
USTRUCT(BlueprintType)
struct FPTTouchButtonSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Touch")
	TObjectPtr<const UInputAction> Action;

	/** Empty = the PTUI String Table entry "Touch.<action name without IA_>". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Touch")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Touch")
	FVector2D Anchor = FVector2D(1.0, 1.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Touch")
	FVector2D Position = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Touch")
	FVector2D Size = FVector2D(100.0, 100.0);

	/** Raw value injected while pressed (see UPTTouchActionButton::PressValue). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Touch")
	FVector PressValue = FVector(1.0, 0.0, 0.0);
};

/**
 * Root of the on-screen controls (joystick, action buttons). Visible only while the input method is Touch.
 * A two-finger pinch on its free area injects the Zoom action.
 * The joystick and the buttons come from data (Buttons, JoystickClass): they are built into ButtonArea, or into a
 * safe-zone canvas created here when the WBP has no layout. A joystick already in the WBP is kept.
 */
UCLASS(Abstract)
class PTUI_API UPTTouchControlsWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	const TArray<FPTTouchButtonSpec>& GetButtonSpecs() const { return Buttons; }

	/** The label a spec shows: its own, or the PTUI String Table entry for its action. */
	static FText GetButtonLabel(const FPTTouchButtonSpec& Spec);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;

	/** Zoom input per widget unit of change in finger distance. Spreading the fingers zooms in. */
	UPROPERTY(EditAnywhere, Category = "Pinch", meta = (ClampMin = "0"))
	float PinchZoomScale = 0.01f;

	/** The action buttons (Tools/unreal/m1c13_touch_controls.py writes the defaults). */
	UPROPERTY(EditAnywhere, Category = "Buttons")
	TArray<FPTTouchButtonSpec> Buttons;

	/** Class of each button. Empty = the native placeholder button. */
	UPROPERTY(EditAnywhere, Category = "Buttons")
	TSubclassOf<UPTTouchActionButton> ButtonClass;

	/** Placed only when the WBP has no joystick of its own. */
	UPROPERTY(EditAnywhere, Category = "Joystick")
	TSubclassOf<UPTVirtualJoystick> JoystickClass;

	UPROPERTY(EditAnywhere, Category = "Joystick")
	FVector2D JoystickAnchor = FVector2D(0.0, 1.0);

	UPROPERTY(EditAnywhere, Category = "Joystick")
	FVector2D JoystickPosition = FVector2D(80.0, -80.0);

	UPROPERTY(EditAnywhere, Category = "Joystick")
	FVector2D JoystickSize = FVector2D(260.0, 260.0);

	/** Where the built controls go. Optional: without it (and without any layout) a safe-zone canvas is created. */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Layout")
	TObjectPtr<UCanvasPanel> ButtonArea;

private:
	void BuildControls();
	void AddToArea(UWidget* Widget, const FVector2D& Anchor, const FVector2D& Position, const FVector2D& Size);
	void HandleInputMethodChanged(ECommonInputType NewInputType);
	float CurrentPinchDistance() const;

	/** Touch positions by pointer index, in local units. Pinch uses the first two. */
	TMap<uint32, FVector2D> Touches;
	float LastPinchDistance = 0.f;
	float PendingZoom = 0.f;
	FDelegateHandle InputMethodChangedHandle;
};
