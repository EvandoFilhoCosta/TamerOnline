// Copyright TamerOnline. All Rights Reserved.

#include "Touch/PTTouchControlsWidget.h"
#include "Touch/PTTouchActionButton.h"
#include "Touch/PTTouchInput.h"
#include "Touch/PTVirtualJoystick.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "CommonInputSubsystem.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SafeZone.h"
#include "InputAction.h"
#include "Input/PTInputConfig.h"

FText UPTTouchControlsWidget::GetButtonLabel(const FPTTouchButtonSpec& Spec)
{
	if (!Spec.Label.IsEmpty() || !Spec.Action)
	{
		return Spec.Label;
	}
	FString Key = Spec.Action->GetName();
	Key.RemoveFromStart(TEXT("IA_"));
	return FText::FromStringTable(PTUIStringTables::UI, TEXT("Touch.") + Key);
}

void UPTTouchControlsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildControls();
}

void UPTTouchControlsWidget::BuildControls()
{
	if (!WidgetTree)
	{
		return;
	}
	// A WBP without a layout (or the native class) gets a safe-zone canvas; it must exist before the first Slate build.
	if (!ButtonArea && !WidgetTree->RootWidget)
	{
		USafeZone* SafeZone = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("SafeZone"));
		WidgetTree->RootWidget = SafeZone;
		ButtonArea = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ButtonArea"));
		SafeZone->AddChild(ButtonArea);
	}
	if (!ButtonArea)
	{
		UE_LOG(LogPTUI, Warning, TEXT("%s: the layout has no ButtonArea canvas; touch buttons are not built"), *GetName());
		return;
	}

	bool bHasJoystick = false;
	WidgetTree->ForEachWidget([&bHasJoystick](UWidget* Widget) { bHasJoystick |= Widget && Widget->IsA<UPTVirtualJoystick>(); });
	if (!bHasJoystick)
	{
		if (JoystickClass)
		{
			UPTVirtualJoystick* Joystick = WidgetTree->ConstructWidget<UPTVirtualJoystick>(JoystickClass, TEXT("Joystick"));
			AddToArea(Joystick, JoystickAnchor, JoystickPosition, JoystickSize);
		}
		else
		{
			UE_LOG(LogPTUI, Warning, TEXT("%s: no joystick in the layout and no JoystickClass"), *GetName());
		}
	}

	const TSubclassOf<UPTTouchActionButton> Class = ButtonClass ? ButtonClass : TSubclassOf<UPTTouchActionButton>(UPTTouchActionButton::StaticClass());
	for (const FPTTouchButtonSpec& Spec : Buttons)
	{
		if (!Spec.Action)
		{
			continue;
		}
		const FName Name(*FString::Printf(TEXT("Button_%s"), *Spec.Action->GetName()));
		UPTTouchActionButton* Button = WidgetTree->ConstructWidget<UPTTouchActionButton>(Class, Name);
		Button->Setup(Spec.Action, GetButtonLabel(Spec), Spec.PressValue);
		AddToArea(Button, Spec.Anchor, Spec.Position, Spec.Size);
	}
}

void UPTTouchControlsWidget::AddToArea(UWidget* Widget, const FVector2D& Anchor, const FVector2D& Position, const FVector2D& Size)
{
	if (!Widget)
	{
		return;
	}
	if (UCanvasPanelSlot* CanvasSlot = ButtonArea->AddChildToCanvas(Widget))
	{
		CanvasSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
		CanvasSlot->SetAlignment(Anchor);
		CanvasSlot->SetPosition(Position);
		CanvasSlot->SetSize(Size);
	}
}

void UPTTouchControlsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputMethodChangedHandle = CommonInput->OnInputMethodChangedNative.AddUObject(this, &ThisClass::HandleInputMethodChanged);
		HandleInputMethodChanged(CommonInput->GetCurrentInputType());
	}
	else
	{
		HandleInputMethodChanged(ECommonInputType::MouseAndKeyboard);
	}
}

void UPTTouchControlsWidget::NativeDestruct()
{
	if (UCommonInputSubsystem* CommonInput = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		CommonInput->OnInputMethodChangedNative.Remove(InputMethodChangedHandle);
	}
	InputMethodChangedHandle.Reset();

	Super::NativeDestruct();
}

void UPTTouchControlsWidget::HandleInputMethodChanged(ECommonInputType NewInputType)
{
	const bool bTouch = NewInputType == ECommonInputType::Touch;
	SetVisibility(bTouch ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!bTouch)
	{
		Touches.Reset();
		PendingZoom = 0.f;
	}
}

void UPTTouchControlsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Pinch moves arrive as several events per frame; send their sum once.
	if (!FMath::IsNearlyZero(PendingZoom))
	{
		if (const UPTInputConfig* Config = PTTouchInput::GetInputConfig(GetOwningPlayer()))
		{
			PTTouchInput::InjectAction(GetOwningPlayer(), Config->Zoom, FInputActionValue(PendingZoom));
		}
		PendingZoom = 0.f;
	}
}

FReply UPTTouchControlsWidget::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	Touches.Add(InGestureEvent.GetPointerIndex(), InGeometry.AbsoluteToLocal(InGestureEvent.GetScreenSpacePosition()));
	LastPinchDistance = CurrentPinchDistance();
	return FReply::Handled();
}

FReply UPTTouchControlsWidget::NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	FVector2D* Position = Touches.Find(InGestureEvent.GetPointerIndex());
	if (!Position)
	{
		return FReply::Unhandled();
	}
	*Position = InGeometry.AbsoluteToLocal(InGestureEvent.GetScreenSpacePosition());

	const float Distance = CurrentPinchDistance();
	if (Distance > 0.f && LastPinchDistance > 0.f)
	{
		PendingZoom += (Distance - LastPinchDistance) * PinchZoomScale;
	}
	LastPinchDistance = Distance;
	return FReply::Handled();
}

FReply UPTTouchControlsWidget::NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	Touches.Remove(InGestureEvent.GetPointerIndex());
	LastPinchDistance = CurrentPinchDistance();
	return FReply::Handled();
}

float UPTTouchControlsWidget::CurrentPinchDistance() const
{
	if (Touches.Num() < 2)
	{
		return 0.f;
	}
	auto It = Touches.CreateConstIterator();
	const FVector2D First = It.Value();
	++It;
	return FVector2D::Distance(First, It.Value());
}
