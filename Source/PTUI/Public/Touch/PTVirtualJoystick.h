// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTVirtualJoystick.generated.h"

class UWidget;

/**
 * On-screen movement stick. While held, it injects the Move input action every frame, the same action the
 * keyboard and gamepad stick feed, so the trainer can't tell the difference (ADR-002).
 * Layout (background and Thumb) is set in the WBP; behavior is here.
 */
UCLASS(Abstract)
class PTUI_API UPTVirtualJoystick : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Stick value for a pointer offset from the stick's center, in local widget units (screen Y points down).
	 * Returns X = right, Y = forward, length 0-1. Inside the dead zone it is zero; the rest is rescaled to start at 0.
	 */
	static FVector2D ComputeAxis(const FVector2D& OffsetFromCenter, float Radius, float DeadZone);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;

	// Mouse works too, for testing touch mode on PC with pt.Input.ForceTouch.
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** The knob that follows the finger. Optional; the stick works without it. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Thumb;

	/** How far the thumb travels from the center, in widget units. Full deflection at this distance. */
	UPROPERTY(EditAnywhere, Category = "Joystick", meta = (ClampMin = "1"))
	float Radius = 120.f;

	/** Fraction of Radius that reads as zero. */
	UPROPERTY(EditAnywhere, Category = "Joystick", meta = (ClampMin = "0", ClampMax = "0.9"))
	float DeadZone = 0.15f;

	/** Placeholder look (built only when the WBP has no layout): the thumb's size and the colors. */
	UPROPERTY(EditDefaultsOnly, Category = "Joystick|Placeholder", meta = (ClampMin = "1"))
	float PlaceholderThumbSize = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Joystick|Placeholder")
	FLinearColor PlaceholderBaseColor = FLinearColor(0.f, 0.f, 0.f, 0.3f);

	UPROPERTY(EditDefaultsOnly, Category = "Joystick|Placeholder")
	FLinearColor PlaceholderThumbColor = FLinearColor(1.f, 1.f, 1.f, 0.5f);

private:
	FReply BeginPointer(const FGeometry& InGeometry, const FPointerEvent& InEvent);
	FReply MovePointer(const FGeometry& InGeometry, const FPointerEvent& InEvent);
	FReply EndPointer(const FPointerEvent& InEvent);
	void UpdateFromPointer(const FGeometry& InGeometry, const FPointerEvent& InEvent);
	void Release();

	TOptional<uint32> ActivePointer;
	FVector2D CurrentAxis = FVector2D::ZeroVector;
};
