// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTTouchActionButton.generated.h"

class UBorder;
class UInputAction;
class UTextBlock;

/**
 * On-screen button that fires an input action while pressed, through the same action a key or gamepad button would.
 * Layout: a WBP child can provide Background and Label. Without one, a placeholder look is built in code.
 * Icons and cooldown display come with the combat HUD.
 */
UCLASS()
class PTUI_API UPTTouchActionButton : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Set by UPTTouchControlsWidget when it builds the buttons from its data. */
	void Setup(const UInputAction* InAction, const FText& InLabel, const FVector& InPressValue);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** The action this button fires (a data reference, set per button in the WBP or by the touch controls). */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<const UInputAction> Action;

	/**
	 * Raw value injected while pressed, read as the action's value type: X for a bool or Axis1D action, (X, Y) for
	 * Axis2D. (1, 0, 0) is "pressed" for a button and "next" for IA_SwitchTarget.
	 */
	UPROPERTY(EditAnywhere, Category = "Input")
	FVector PressValue = FVector(1.0, 0.0, 0.0);

	/** Text on the button (from the PTUI String Table, or set in the WBP). */
	UPROPERTY(EditAnywhere, Category = "Input")
	FText LabelText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Layout")
	TObjectPtr<UBorder> Background;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Layout")
	TObjectPtr<UTextBlock> Label;

	/** Placeholder look (used only without a WBP layout). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout|Placeholder")
	FLinearColor IdleColor = FLinearColor(0.f, 0.f, 0.f, 0.45f);

	UPROPERTY(EditDefaultsOnly, Category = "Layout|Placeholder")
	FLinearColor PressedColor = FLinearColor(1.f, 1.f, 1.f, 0.45f);

private:
	void BuildPlaceholderLayout();
	void RefreshLook();
	FReply Press(const FPointerEvent& InEvent);
	FReply Unpress(const FPointerEvent& InEvent);

	TOptional<uint32> ActivePointer;
};
