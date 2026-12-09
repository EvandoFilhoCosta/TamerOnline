// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTOptionsWidget.h"
#include "Common/PTIndexedButton.h"
#include "Input/PTInputConfig.h"
#include "Interaction/PTInteractionWidget.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"
#include "Components/ScrollBox.h"
#include "Framework/Application/IInputProcessor.h"
#include "Input/Events.h"
#include "Framework/PTPlayerController.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
	class FPTOptionsInput final : public IInputProcessor
	{
	public:
		TWeakObjectPtr<UPTOptionsWidget> Widget;
		TSet<FKey> HeldAxes;
		TSet<FKey> ConsumedKeys;
		explicit FPTOptionsInput(UPTOptionsWidget* InWidget) : Widget(InWidget) {}
		virtual void Tick(float, FSlateApplication&, TSharedRef<ICursor>) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
		{
			if (Widget.IsValid() && Widget->HandleControlKey(Event.GetKey()))
			{
				ConsumedKeys.Add(Event.GetKey());
				return true;
			}
			return false;
		}
		virtual bool HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& Event) override
		{
			return ConsumedKeys.Remove(Event.GetKey()) > 0;
		}
		virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& Event) override
		{
			if (Widget.IsValid() && Widget->IsWaitingForKey())
			{
				if (Event.IsTouchEvent())
				{
					return true;
				}
				ConsumedKeys.Add(Event.GetEffectingButton());
				return Widget->HandleControlKey(Event.GetEffectingButton());
			}
			return false;
		}
		virtual bool HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent& Event) override
		{
			return ConsumedKeys.Remove(Event.GetEffectingButton()) > 0;
		}
		virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent& Event, const FPointerEvent* Gesture) override
		{
			if (!Widget.IsValid() || !Widget->IsWaitingForKey())
			{
				return false;
			}
			if (Gesture || Event.IsTouchEvent())
			{
				return true;
			}
			return Widget->HandleControlKey(EKeys::MouseWheelAxis);
		}
		virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& Event) override
		{
			if (!Widget.IsValid() || Widget->GetVisibility() == ESlateVisibility::Collapsed)
			{
				return false;
			}
			if (Widget->IsWaitingForKey())
			{
				return true;
			}
			if (Event.GetKey() == EKeys::Gamepad_LeftY || Event.GetKey() == EKeys::Gamepad_RightY)
			{
				if (FMath::Abs(Event.GetAnalogValue()) < 0.3f)
				{
					HeldAxes.Remove(Event.GetKey());
				}
				else if (!HeldAxes.Contains(Event.GetKey()) && FMath::Abs(Event.GetAnalogValue()) > 0.6f)
				{
					HeldAxes.Add(Event.GetKey());
					Widget->HandleControlKey(Event.GetAnalogValue() > 0.f ? EKeys::Gamepad_DPad_Up : EKeys::Gamepad_DPad_Down);
				}
			}
			return true;
		}
	};
}

namespace PTOptionsPanel
{
	constexpr int32 ApplyButton = 100;
	constexpr int32 CloseButton = 101;
	const TCHAR* const LabelKeys[] = { TEXT("Options.Quality"), TEXT("Options.MasterVolume"), TEXT("Options.MusicVolume"),
		TEXT("Options.EffectsVolume"), TEXT("Options.Language"), TEXT("Options.UiScale"), TEXT("Options.CameraShake") };
	const TCHAR* const QualityKeys[] = { TEXT("Options.Quality.Low"), TEXT("Options.Quality.Medium"), TEXT("Options.Quality.High"), TEXT("Options.Quality.Epic") };

	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FButtonStyle ClearButton()
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(None);
		Style.SetHovered(None);
		Style.SetPressed(None);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
		return Style;
	}
}

int32 UPTOptionsWidget::MoveRow(int32 Row, int32 Delta)
{
	return FMath::Clamp(Row + FMath::Sign(Delta), 0, NumRows - 1);
}

void UPTOptionsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTOptionsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (FSlateApplication::IsInitialized())
	{
		InputCapture = MakeShared<FPTOptionsInput>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(InputCapture, 0);
	}
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToggleHandle = Owner->OnOptionsToggle.AddUObject(this, &ThisClass::Toggle);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("PTOptionsPreview")))
	{
		SetOpen(true);
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/Options/0.png"), true, false);
		}), 6.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 9.f, false);
	}
}

void UPTOptionsWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnOptionsToggle.Remove(ToggleHandle);
		Owner->OnPanelShouldClose.Remove(PanelCloseHandle);
		Owner->PopUiList(this);
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
	}
	if (InputCapture.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputCapture);
	}
	InputCapture.Reset();
	Super::NativeDestruct();
}

void UPTOptionsWidget::BuildLayout()
{
	using namespace PTOptionsPanel;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Size, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Size, Weight);
		return Block;
	};
	const auto MakeSize = [this](float Width, float Height, UWidget* Content)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f) Box->SetWidthOverride(Width);
		if (Height > 0.f) Box->SetHeightOverride(Height);
		if (Content) Box->AddChild(Content);
		return Box;
	};
	const auto MakeButton = [this, &MakeText](int32 Index, const FText& Label, const FLinearColor& Fill)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(Fill, 10.f, PTUIStyle::Cyan(0.28f), 1.f));
		Frame->SetPadding(FMargin(14.f, 8.f));
		Frame->SetHorizontalAlignment(HAlign_Center);
		Frame->SetVerticalAlignment(VAlign_Center);
		Frame->SetContent(MakeText(Label, EPTFont::Text, 11, PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
		Button->SetContent(Frame);
		return Button;
	};

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Veil = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Veil->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.62f));
	if (UOverlaySlot* PlacedSlot = Root->AddChildToOverlay(Veil))
	{
		PlacedSlot->SetHorizontalAlignment(HAlign_Fill);
		PlacedSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(PTUIStyle::GlassPanel(22.f, PTUIStyle::Cyan(0.3f)));
	Panel->SetPadding(FMargin(30.f, 24.f));
	if (UOverlaySlot* PlacedSlot = Root->AddChildToOverlay(MakeSize(1040.f, 0.f, Panel)))
	{
		PlacedSlot->SetHorizontalAlignment(HAlign_Right);
		PlacedSlot->SetVerticalAlignment(VAlign_Fill);
		PlacedSlot->SetPadding(FMargin(0.f, 60.f, 60.f, 60.f));
	}
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Page);
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UHorizontalBoxSlot* TitlePlacement = Header->AddChildToHorizontalBox(MakeText(Text(TEXT("Options.Title")).ToUpper(), EPTFont::Display, 40, PTUIStyle::Hex(0xf1, 0xf3, 0xf8), TEXT("Bold"))))
	{
		TitlePlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	Header->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButton, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked)));
	Page->AddChildToVerticalBox(Header);

	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	Tabs->AddChildToHorizontalBox(MakeButton(102, Text(TEXT("Options.General")), PTUIStyle::Ink()));
	Tabs->AddChildToHorizontalBox(MakeButton(103, Text(TEXT("Options.Controls")), PTUIStyle::Ink()));
	Page->AddChildToVerticalBox(Tabs);
	SettingsPage = WidgetTree->ConstructWidget<UVerticalBox>();
	ControlsPage = WidgetTree->ConstructWidget<UVerticalBox>();
	Page->AddChildToVerticalBox(SettingsPage)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Page->AddChildToVerticalBox(ControlsPage)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ControlsPage->SetVisibility(ESlateVisibility::Collapsed);
	for (int32 Row = 0; Row < NumRows; ++Row)
	{
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(18.f, 10.f));
		if (UVerticalBoxSlot* PlacedSlot = SettingsPage->AddChildToVerticalBox(Frame))
		{
			PlacedSlot->SetPadding(FMargin(0.f, 7.f, 0.f, 0.f));
		}
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Frame->SetContent(Line);
		if (UHorizontalBoxSlot* PlacedSlot = Line->AddChildToHorizontalBox(MakeText(Text(LabelKeys[Row]), EPTFont::Text, 12, PTUIStyle::Hex(0xf1, 0xf3, 0xf8))))
		{
			PlacedSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			PlacedSlot->SetVerticalAlignment(VAlign_Center);
		}
		Line->AddChildToHorizontalBox(MakeButton(Row * 2, FText::AsCultureInvariant(TEXT("<")), PTUIStyle::Ink()));
		USlider* Slider = nullptr;
		if (Row == 1 || Row == 2 || Row == 3 || Row == 5)
		{
			Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
			Slider->SetMinValue(Row == 5 ? 0.8f : 0.f);
			Slider->SetMaxValue(Row == 5 ? 1.3f : 1.f);
			Slider->SetStepSize(0.1f);
			Slider->SetSliderBarColor(PTUIStyle::Cyan());
			Slider->SetSliderHandleColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8));
			if (UHorizontalBoxSlot* PlacedSlot = Line->AddChildToHorizontalBox(MakeSize(170.f, 28.f, Slider)))
			{
				PlacedSlot->SetVerticalAlignment(VAlign_Center);
				PlacedSlot->SetPadding(FMargin(12.f));
			}
			if (Row == 1) MasterSlider = Slider;
			else if (Row == 2) MusicSlider = Slider;
			else if (Row == 3) EffectsSlider = Slider;
			else UiScaleSlider = Slider;
		}
		UTextBlock* Value = MakeText(FText::GetEmpty(), EPTFont::Mono, 10, PTUIStyle::Hex(0xc7, 0xd2, 0xec));
		if (UHorizontalBoxSlot* PlacedSlot = Line->AddChildToHorizontalBox(MakeSize(Slider ? 74.f : 244.f, 0.f, Value)))
		{
			PlacedSlot->SetVerticalAlignment(VAlign_Center);
			PlacedSlot->SetHorizontalAlignment(HAlign_Center);
		}
		Line->AddChildToHorizontalBox(MakeButton(Row * 2 + 1, FText::AsCultureInvariant(TEXT(">")), PTUIStyle::Ink()));
		RowFrames.Add(Frame);
		ValueTexts.Add(Value);
	}
	MasterSlider->OnValueChanged.AddDynamic(this, &ThisClass::HandleMasterChanged);
	MusicSlider->OnValueChanged.AddDynamic(this, &ThisClass::HandleMusicChanged);
	EffectsSlider->OnValueChanged.AddDynamic(this, &ThisClass::HandleEffectsChanged);
	UiScaleSlider->OnValueChanged.AddDynamic(this, &ThisClass::HandleUiScaleChanged);

	if (UVerticalBoxSlot* PlacedSlot = SettingsPage->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass())))
	{
		PlacedSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	SettingsPage->AddChildToVerticalBox(Actions);
	if (UHorizontalBoxSlot* PlacedSlot = Actions->AddChildToHorizontalBox(MakeButton(ApplyButton, Text(TEXT("Options.Apply")), PTUIStyle::Gold())))
	{
		PlacedSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
}

void UPTOptionsWidget::Toggle()
{
	SetOpen(GetVisibility() == ESlateVisibility::Collapsed);
}

void UPTOptionsWidget::SetOpen(bool bOpen)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UPTOptionsSubsystem* Options = UPTOptionsSubsystem::Get(this);
	if (!Owner || !Options)
	{
		return;
	}
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		Owner->SetFullScreenUi(this, true);
		Draft = Options->Load();
		WaitingRow = INDEX_NONE;
		Highlight = 0;
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta)
		{
			if (bControlsPage)
			{
				if (WaitingRow == INDEX_NONE)
				{
					ControlHighlight = FMath::Clamp(ControlHighlight + FMath::Sign(Delta), 0, ControlKeys.Num() - 1);
					PaintControls();
				}
			}
			else
			{
				Highlight = MoveRow(Highlight, Delta);
				Paint();
			}
		};
		Handler.Side = [this](int32 Delta)
		{
			if (!bControlsPage)
			{
				ChangeRow(Highlight, Delta);
			}
		};
		Handler.Activate = [this]()
		{
			if (bControlsPage)
			{
				if (WaitingRow == INDEX_NONE)
				{
					PickControl(ControlHighlight, true);
				}
			}
			else
			{
				ApplyOptions();
			}
		};
		Owner->PushUiList(this, MoveTemp(Handler));
		SelectPage(bControlsPage);
		Paint();
	}
	else
	{
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
		WaitingRow = INDEX_NONE;
		Owner->PopUiList(this);
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
}

void UPTOptionsWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && GetVisibility() != ESlateVisibility::Collapsed)
	{
		SetOpen(false);
	}
}

void UPTOptionsWidget::ChangeRow(int32 Row, int32 Direction)
{
	switch (Row)
	{
	case 0: Draft.QualityPreset = UPTOptionsSubsystem::NextPreset(Draft.QualityPreset, Direction); break;
	case 1: Draft.MasterVolume = UPTOptionsSubsystem::StepValue(Draft.MasterVolume, Direction); break;
	case 2: Draft.MusicVolume = UPTOptionsSubsystem::StepValue(Draft.MusicVolume, Direction); break;
	case 3: Draft.EffectsVolume = UPTOptionsSubsystem::StepValue(Draft.EffectsVolume, Direction); break;
	case 4: Draft.Culture = UPTOptionsSubsystem::NextCulture(Draft.Culture, Direction); break;
	case 5: Draft.UiScale = FMath::Clamp(Draft.UiScale + 0.1f * FMath::Sign(Direction), 0.8f, 1.3f); break;
	case 6: Draft.bCameraShake = !Draft.bCameraShake; break;
	default: break;
	}
	Paint();
}

void UPTOptionsWidget::HandleClicked(int32 Index)
{
	if (Index == 102 || Index == 103)
	{
		SelectPage(Index == 103);
		return;
	}
	if (Index >= 1000)
	{
		PickControl(Index - 1000);
		return;
	}
	if (Index == PTOptionsPanel::ApplyButton)
	{
		ApplyOptions();
		return;
	}
	if (Index == PTOptionsPanel::CloseButton)
	{
		SetOpen(false);
		return;
	}
	Highlight = FMath::Clamp(Index / 2, 0, NumRows - 1);
	ChangeRow(Highlight, Index % 2 == 0 ? -1 : 1);
}

void UPTOptionsWidget::ApplyOptions()
{
	if (UPTOptionsSubsystem* Options = UPTOptionsSubsystem::Get(this))
	{
		Options->Save(Draft);
		Options->Apply(Draft);
		Draft = Options->GetOptions();
		Paint();
	}
}

void UPTOptionsWidget::Paint()
{
	using namespace PTOptionsPanel;
	if (ValueTexts.Num() != NumRows)
	{
		return;
	}
	bPainting = true;
	ValueTexts[0]->SetText(Text(QualityKeys[FMath::Clamp(Draft.QualityPreset, 0, 3)]));
	ValueTexts[1]->SetText(FText::AsPercent(Draft.MasterVolume));
	ValueTexts[2]->SetText(FText::AsPercent(Draft.MusicVolume));
	ValueTexts[3]->SetText(FText::AsPercent(Draft.EffectsVolume));
	ValueTexts[4]->SetText(Text(Draft.Culture == TEXT("en") ? TEXT("Options.Language.English") : TEXT("Options.Language.Portuguese")));
	ValueTexts[5]->SetText(FText::AsPercent(Draft.UiScale));
	ValueTexts[6]->SetText(Text(Draft.bCameraShake ? TEXT("Options.On") : TEXT("Options.Off")));
	MasterSlider->SetValue(Draft.MasterVolume);
	MusicSlider->SetValue(Draft.MusicVolume);
	EffectsSlider->SetValue(Draft.EffectsVolume);
	UiScaleSlider->SetValue(Draft.UiScale);
	for (int32 Row = 0; Row < RowFrames.Num(); ++Row)
	{
		RowFrames[Row]->SetBrush(PTUIStyle::Round(Row == Highlight ? PTUIStyle::Cyan(0.12f) : FLinearColor(1.f, 1.f, 1.f, 0.03f), 14.f,
			Row == Highlight ? PTUIStyle::Cyan(0.45f) : FLinearColor::Transparent, Row == Highlight ? 1.f : 0.f));
	}
	bPainting = false;
}

void UPTOptionsWidget::HandleMasterChanged(float Value) { if (!bPainting) { Draft.MasterVolume = Value; Paint(); } }
void UPTOptionsWidget::HandleMusicChanged(float Value) { if (!bPainting) { Draft.MusicVolume = Value; Paint(); } }
void UPTOptionsWidget::HandleEffectsChanged(float Value) { if (!bPainting) { Draft.EffectsVolume = Value; Paint(); } }
void UPTOptionsWidget::HandleUiScaleChanged(float Value) { if (!bPainting) { Draft.UiScale = Value; Paint(); } }

void UPTOptionsWidget::ShowControls(bool bOpen)
{
	SetOpen(bOpen);
	if (bOpen)
	{
		SelectPage(true);
	}
}

void UPTOptionsWidget::SelectPage(bool bControls)
{
	WaitingRow = INDEX_NONE;
	bControlsPage = bControls;
	SettingsPage->SetVisibility(bControls ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	ControlsPage->SetVisibility(bControls ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bControls && ControlKeys.IsEmpty())
	{
		BuildControls();
	}
	PaintControls();
}

void UPTOptionsWidget::BuildControls()
{
	using namespace PTOptionsPanel;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const UPTInputConfig* Config = Owner ? Owner->GetInputConfig() : nullptr;
	const UInputMappingContext* Context = Owner ? Owner->GetKeyboardContext() : nullptr;
	if (!Config || !Context)
	{
		return;
	}
	const auto Cell = [this](UHorizontalBox* Row, FText Label, float Width, bool bHeader = false)
	{
		UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>();
		TextBlock->SetText(Label);
		TextBlock->SetAutoWrapText(true);
		TextBlock->SetWrapTextAt(Width - 12.f);
		PTUIStyle::SetFont(TextBlock, bHeader ? EPTFont::Mono : EPTFont::Text, bHeader ? 9 : 11, TEXT("SemiBold"));
		TextBlock->SetColorAndOpacity(bHeader ? PTUIStyle::Label() : PTUIStyle::Hex(0xc7, 0xd2, 0xec));
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(Width);
		Size->SetContent(TextBlock);
		Row->AddChildToHorizontalBox(Size)->SetVerticalAlignment(VAlign_Center);
		return TextBlock;
	};
	UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>();
	Cell(Head, Text(TEXT("Options.Action")), 250.f, true);
	Cell(Head, Text(TEXT("Options.Keyboard")), 220.f, true);
	Cell(Head, Text(TEXT("Options.Gamepad")), 220.f, true);
	Cell(Head, Text(TEXT("Options.Touch")), 220.f, true);
	ControlsPage->AddChildToVerticalBox(Head)->SetPadding(FMargin(16.f, 18.f, 0.f, 12.f));
	ControlsScroll = WidgetTree->ConstructWidget<UScrollBox>();
	ControlsPage->AddChildToVerticalBox(ControlsScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	const auto& Defaults = Config->KeyboardMouseContext->GetMappings();
	for (int32 Index = 0; Index < Context->GetMappings().Num(); ++Index)
	{
		const FEnhancedActionKeyMapping& Mapping = Context->GetMappings()[Index];
		const FString ActionName = Mapping.Action->GetName();
		const FString LabelKey = TEXT("Options.Action.") + ActionName
			+ (Mapping.Action == Config->Move ? TEXT(".") + Defaults[Index].Key.GetFName().ToString() : FString());
		const FText Action = FText::FromStringTable(PTUIStringTables::UI, LabelKey);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
		Frame->SetPadding(FMargin(16.f, 7.f));
		ControlsScroll->AddChild(Frame);
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		Frame->SetContent(Row);
		Cell(Row, Action, 250.f);
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>();
		Button->Setup(1000 + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Keycap = WidgetTree->ConstructWidget<UBorder>();
		Keycap->SetBrush(PTUIStyle::Round(PTUIStyle::Ink(), 8.f, PTUIStyle::Cyan(0.3f), 1.f));
		Keycap->SetPadding(FMargin(8.f, 4.f));
		UHorizontalBox* KeyRow = WidgetTree->ConstructWidget<UHorizontalBox>();
		Keycap->SetContent(KeyRow);
		UTextBlock* KeyText = Cell(KeyRow, UPTInteractionWidget::GetKeyLabel(Mapping.Key), 190.f);
		PTUIStyle::SetFont(KeyText, EPTFont::Mono, 9, TEXT("Bold"));
		ControlKeys.Add(KeyText);
		Button->SetContent(Keycap);
		Button->SetIsEnabled(Defaults[Index].Key != EKeys::Escape);
		Row->AddChildToHorizontalBox(Button)->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
		FText Pad = Text(TEXT("Options.NotApplicable"));
		if (Config->GamepadContext)
		{
			for (const FEnhancedActionKeyMapping& PadMapping : Config->GamepadContext->GetMappings())
			{
				if (PadMapping.Action == Mapping.Action)
				{
					Pad = UPTInteractionWidget::GetKeyLabel(PadMapping.Key);
					for (const UInputTrigger* Trigger : PadMapping.Triggers)
					{
						if (const UInputTriggerChordAction* Chord = Cast<UInputTriggerChordAction>(Trigger))
						{
							for (const FEnhancedActionKeyMapping& Modifier : Config->GamepadContext->GetMappings())
							{
								if (Modifier.Action == Chord->ChordAction)
								{
									Pad = FText::Format(Text(TEXT("Options.Chord")), UPTInteractionWidget::GetKeyLabel(Modifier.Key), Pad);
								}
							}
						}
					}
					break;
				}
			}
		}
		if (Mapping.Action == Config->Bag || ActionName.StartsWith(TEXT("IA_Party")))
		{
			Pad = Text(Mapping.Action == Config->Bag ? TEXT("Options.ViaMenu") : TEXT("Options.PartyPad"));
		}
		if (Mapping.Action == Config->Map)
		{
			Pad = Text(TEXT("Options.MapPad"));
		}
		Cell(Row, Pad, 220.f);
		const TCHAR* TouchKey = Mapping.Action == Config->Move ? TEXT("Options.TouchStick")
			: Mapping.Action == Config->Zoom ? TEXT("Options.TouchPinch")
			: Mapping.Action == Config->SelectTarget ? TEXT("Options.NotApplicable")
			: Mapping.Action == Config->Interact ? TEXT("Options.TouchPrompt")
			: ActionName.StartsWith(TEXT("IA_Party")) ? TEXT("Options.TouchParty") : TEXT("Options.TouchButton");
		Cell(Row, Text(TouchKey), 220.f);
		ControlFrames.Add(Frame);
	}
	ControlsHint = WidgetTree->ConstructWidget<UTextBlock>();
	PTUIStyle::SetFont(ControlsHint, EPTFont::Text, 10, TEXT("Medium"));
	ControlsHint->SetColorAndOpacity(PTUIStyle::Label());
	ControlsHint->SetAutoWrapText(true);
	ControlsPage->AddChildToVerticalBox(ControlsHint)->SetPadding(FMargin(0.f, 14.f, 0.f, 0.f));
}

void UPTOptionsWidget::PickControl(int32 Row, bool bKeyboardOnly)
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const UInputMappingContext* Context = Owner ? Owner->GetKeyboardContext() : nullptr;
	if (Context && Context->GetMappings().IsValidIndex(Row) && Context->GetMappings()[Row].Key != EKeys::Escape)
	{
		ControlHighlight = Row;
		bKeyboardOnlyWaiting = bKeyboardOnly;
		WaitingRow = Row;
		PaintControls();
	}
}

void UPTOptionsWidget::PaintControls()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const UInputMappingContext* Context = Owner ? Owner->GetKeyboardContext() : nullptr;
	if (!Context || !ControlsHint)
	{
		return;
	}
	for (int32 Index = 0; Index < ControlKeys.Num(); ++Index)
	{
		ControlKeys[Index]->SetText(Index == WaitingRow ? PTOptionsPanel::Text(TEXT("Options.Waiting")) : UPTInteractionWidget::GetKeyLabel(Context->GetMappings()[Index].Key));
		ControlFrames[Index]->SetBrush(PTUIStyle::Round(Index == ControlHighlight ? PTUIStyle::Cyan(0.12f) : FLinearColor(1.f, 1.f, 1.f, 0.03f), 12.f));
	}
	ControlsHint->SetText(PTOptionsPanel::Text(WaitingRow == INDEX_NONE ? TEXT("Options.RemapHint") : bKeyboardOnlyWaiting ? TEXT("Options.WaitKeyboardHint") : TEXT("Options.WaitHint")));
	if (ControlFrames.IsValidIndex(ControlHighlight))
	{
		ControlsScroll->ScrollWidgetIntoView(ControlFrames[ControlHighlight], true);
	}
}

bool UPTOptionsWidget::HandleControlKey(FKey Key)
{
	if (GetVisibility() == ESlateVisibility::Collapsed)
	{
		return false;
	}
	if (WaitingRow != INDEX_NONE)
	{
		if (Key == EKeys::Escape)
		{
			WaitingRow = INDEX_NONE;
		}
		else if (!Key.IsGamepadKey() && (!bKeyboardOnlyWaiting || (!Key.IsMouseButton() && Key != EKeys::MouseWheelAxis)))
		{
			if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()); Owner && Owner->RemapKeyboard(WaitingRow, Key))
			{
				WaitingRow = INDEX_NONE;
			}
		}
		PaintControls();
		return true;
	}
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right)
	{
		SetOpen(false);
		return true;
	}
	if (Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_RightShoulder || Key == EKeys::Tab)
	{
		SelectPage(!bControlsPage);
		return true;
	}
	if (bControlsPage && (Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Up || Key == EKeys::Down))
	{
		ControlHighlight = FMath::Clamp(ControlHighlight + ((Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Up) ? -1 : 1), 0, ControlKeys.Num() - 1);
		PaintControls();
		return true;
	}
	if (bControlsPage && (Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Enter))
	{
		PickControl(ControlHighlight, Key.IsGamepadKey());
		return true;
	}
	if (!bControlsPage && (Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_DPad_Down))
	{
		Highlight = MoveRow(Highlight, Key == EKeys::Gamepad_DPad_Up ? -1 : 1);
		Paint();
		return true;
	}
	if (!bControlsPage && (Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_DPad_Right))
	{
		ChangeRow(Highlight, Key == EKeys::Gamepad_DPad_Left ? -1 : 1);
		return true;
	}
	if (!bControlsPage && Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		ApplyOptions();
		return true;
	}
	return Key.IsGamepadKey();
}
