// Copyright TamerOnline. All Rights Reserved.

#include "Touch/PTVirtualJoystick.h"
#include "Touch/PTTouchInput.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Widget.h"
#include "Input/PTInputConfig.h"

void UPTVirtualJoystick::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Placeholder look for a WBP without a layout: a translucent base with a thumb in the middle.
	if (Thumb || !WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	UBorder* Base = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Base"));
	Base->SetBrushColor(PlaceholderBaseColor);
	if (UOverlaySlot* BaseSlot = Root->AddChildToOverlay(Base))
	{
		BaseSlot->SetHorizontalAlignment(HAlign_Fill);
		BaseSlot->SetVerticalAlignment(VAlign_Fill);
	}

	USizeBox* ThumbBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Thumb"));
	ThumbBox->SetWidthOverride(PlaceholderThumbSize);
	ThumbBox->SetHeightOverride(PlaceholderThumbSize);
	UBorder* ThumbFill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ThumbFill"));
	ThumbFill->SetBrushColor(PlaceholderThumbColor);
	ThumbBox->AddChild(ThumbFill);
	if (UOverlaySlot* ThumbSlot = Root->AddChildToOverlay(ThumbBox))
	{
		ThumbSlot->SetHorizontalAlignment(HAlign_Center);
		ThumbSlot->SetVerticalAlignment(VAlign_Center);
	}
	Thumb = ThumbBox;
}

FVector2D UPTVirtualJoystick::ComputeAxis(const FVector2D& OffsetFromCenter, float Radius, float DeadZone)
{
	if (Radius <= 0.f)
	{
		return FVector2D::ZeroVector;
	}

	// Screen Y grows downward; pushing the stick up means forward.
	FVector2D Axis(OffsetFromCenter.X / Radius, -OffsetFromCenter.Y / Radius);
	const float Length = Axis.Size();
	if (Length <= DeadZone || Length <= UE_KINDA_SMALL_NUMBER)
	{
		return FVector2D::ZeroVector;
	}

	const float Clamped = FMath::Min(Length, 1.f);
	const float Rescaled = (Clamped - DeadZone) / (1.f - DeadZone);
	return Axis / Length * Rescaled;
}

void UPTVirtualJoystick::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Injected input lasts one frame, so a held stick injects every frame (same as a held key).
	if (ActivePointer.IsSet() && !CurrentAxis.IsZero())
	{
		if (const UPTInputConfig* Config = PTTouchInput::GetInputConfig(GetOwningPlayer()))
		{
			PTTouchInput::InjectAction(GetOwningPlayer(), Config->Move, FInputActionValue(CurrentAxis));
		}
	}
}

void UPTVirtualJoystick::NativeDestruct()
{
	Release();
	Super::NativeDestruct();
}

FReply UPTVirtualJoystick::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	return BeginPointer(InGeometry, InGestureEvent);
}

FReply UPTVirtualJoystick::NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	return MovePointer(InGeometry, InGestureEvent);
}

FReply UPTVirtualJoystick::NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	return EndPointer(InGestureEvent);
}

FReply UPTVirtualJoystick::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return BeginPointer(InGeometry, InMouseEvent);
}

FReply UPTVirtualJoystick::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return MovePointer(InGeometry, InMouseEvent);
}

FReply UPTVirtualJoystick::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return EndPointer(InMouseEvent);
}

FReply UPTVirtualJoystick::BeginPointer(const FGeometry& InGeometry, const FPointerEvent& InEvent)
{
	if (ActivePointer.IsSet())
	{
		return FReply::Unhandled();
	}
	ActivePointer = InEvent.GetPointerIndex();
	UpdateFromPointer(InGeometry, InEvent);
	return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply UPTVirtualJoystick::MovePointer(const FGeometry& InGeometry, const FPointerEvent& InEvent)
{
	if (!ActivePointer.IsSet() || ActivePointer.GetValue() != InEvent.GetPointerIndex())
	{
		return FReply::Unhandled();
	}
	UpdateFromPointer(InGeometry, InEvent);
	return FReply::Handled();
}

FReply UPTVirtualJoystick::EndPointer(const FPointerEvent& InEvent)
{
	if (!ActivePointer.IsSet() || ActivePointer.GetValue() != InEvent.GetPointerIndex())
	{
		return FReply::Unhandled();
	}
	Release();
	return FReply::Handled().ReleaseMouseCapture();
}

void UPTVirtualJoystick::UpdateFromPointer(const FGeometry& InGeometry, const FPointerEvent& InEvent)
{
	const FVector2D Center = InGeometry.GetLocalSize() * 0.5f;
	const FVector2D Offset = InGeometry.AbsoluteToLocal(InEvent.GetScreenSpacePosition()) - Center;
	CurrentAxis = ComputeAxis(Offset, Radius, DeadZone);

	if (Thumb)
	{
		Thumb->SetRenderTranslation(Offset.GetClampedToMaxSize(Radius));
	}
}

void UPTVirtualJoystick::Release()
{
	ActivePointer.Reset();
	CurrentAxis = FVector2D::ZeroVector;
	if (Thumb)
	{
		Thumb->SetRenderTranslation(FVector2D::ZeroVector);
	}
}
