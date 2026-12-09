// Copyright TamerOnline. All Rights Reserved.

#include "Touch/PTTouchActionButton.h"
#include "Touch/PTTouchInput.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "InputAction.h"

void UPTTouchActionButton::Setup(const UInputAction* InAction, const FText& InLabel, const FVector& InPressValue)
{
	Action = InAction;
	LabelText = InLabel;
	PressValue = InPressValue;
	if (Label)
	{
		Label->SetText(LabelText);
	}
}

void UPTTouchActionButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!Background && !Label)
	{
		BuildPlaceholderLayout();
	}
	if (Label)
	{
		Label->SetText(LabelText);
	}
	RefreshLook();
}

void UPTTouchActionButton::BuildPlaceholderLayout()
{
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Label"));
	Label->SetJustification(ETextJustify::Center);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Background->SetContent(Label);
}

void UPTTouchActionButton::RefreshLook()
{
	if (Background)
	{
		Background->SetBrushColor(ActivePointer.IsSet() ? PressedColor : IdleColor);
	}
}

void UPTTouchActionButton::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Held like a key: inject every frame while pressed, so hold-type triggers work later.
	if (ActivePointer.IsSet() && Action)
	{
		PTTouchInput::InjectAction(GetOwningPlayer(), Action, FInputActionValue(Action->ValueType, PressValue));
	}
}

void UPTTouchActionButton::NativeDestruct()
{
	ActivePointer.Reset();
	Super::NativeDestruct();
}

FReply UPTTouchActionButton::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	return Press(InGestureEvent);
}

FReply UPTTouchActionButton::NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	return Unpress(InGestureEvent);
}

FReply UPTTouchActionButton::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return Press(InMouseEvent);
}

FReply UPTTouchActionButton::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return Unpress(InMouseEvent);
}

FReply UPTTouchActionButton::Press(const FPointerEvent& InEvent)
{
	if (ActivePointer.IsSet() || !Action)
	{
		return FReply::Unhandled();
	}
	ActivePointer = InEvent.GetPointerIndex();
	RefreshLook();
	return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply UPTTouchActionButton::Unpress(const FPointerEvent& InEvent)
{
	if (!ActivePointer.IsSet() || ActivePointer.GetValue() != InEvent.GetPointerIndex())
	{
		return FReply::Unhandled();
	}
	ActivePointer.Reset();
	RefreshLook();
	return FReply::Handled().ReleaseMouseCapture();
}
