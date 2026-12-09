// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTDialogueWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Common/PTOnScreenKeyboard.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Creatures/PTCreatureArt.h"
#include "Components/EditableTextBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

int32 UPTDialogueWidget::NextHighlight(int32 Current, int32 Delta, int32 NumOptions)
{
	return NumOptions <= 0 ? 0 : ((Current + Delta) % NumOptions + NumOptions) % NumOptions;
}

void UPTDialogueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

namespace
{
	/** An answer of the box (".ch" of the canvas): a faint row with a thin edge; gold when it is the one picked. */
	FButtonStyle AnswerStyle(bool bLit)
	{
		const FSlateBrush Plain = PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 10.f, FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f);
		const FSlateBrush Gold = PTUIStyle::Round(PTUIStyle::Gold(0.12f), 10.f, PTUIStyle::Gold(), 1.f);
		FButtonStyle Style;
		Style.SetNormal(bLit ? Gold : Plain);
		Style.SetHovered(Gold);
		Style.SetPressed(Gold);
		Style.SetNormalPadding(FMargin(14.f, 7.f));
		Style.SetPressedPadding(FMargin(14.f, 8.f, 14.f, 6.f));
		return Style;
	}
}

void UPTDialogueWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(760.f);
	if (UOverlaySlot* SizeSlot = Root->AddChildToOverlay(Size))
	{
		SizeSlot->SetHorizontalAlignment(HAlign_Center);
		SizeSlot->SetVerticalAlignment(VAlign_Bottom);
		SizeSlot->SetPadding(FMargin(0.f, 0.f, 0.f, BottomPadding)); // over the whole block of the move bar (268 + 18)
	}
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	// The ".box" of screen 7.3 of the canvas: a dark rounded panel with a thin light edge.
	Panel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x0c, 0x12, 0x24, 0.96f), 18.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
	Panel->SetPadding(FMargin(22.f, 14.f, 22.f, 16.f));
	Size->SetContent(Panel);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Column);

	// Who speaks: the gold plate.
	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Plate"));
	Plate->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 9.f));
	Plate->SetPadding(FMargin(14.f, 3.f, 14.f, 1.f));
	Speaker = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Speaker->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x08, 0x10, 0x1f)));
	PTUIStyle::SetFont(Speaker, EPTFont::Display, 16, TEXT("Bold"));
	Plate->SetContent(Speaker);
	if (UVerticalBoxSlot* PlateSlot = Column->AddChildToVerticalBox(Plate))
	{
		PlateSlot->SetHorizontalAlignment(HAlign_Left);
	}

	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Body->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
	Body->SetAutoWrapText(true);
	PTUIStyle::SetFont(Body, EPTFont::Text, 14, TEXT("Medium"));
	if (UVerticalBoxSlot* BodySlot = Column->AddChildToVerticalBox(Body))
	{
		BodySlot->SetPadding(FMargin(0.f, 8.f, 0.f, 10.f));
	}
	Keyboard = WidgetTree->ConstructWidget<UPTOnScreenKeyboard>(UPTOnScreenKeyboard::StaticClass());
	Keyboard->OnKey = [this](TCHAR Char) { TypeKey(Char); };
	TextBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	TextBox->WidgetStyle.TextStyle.SetFont(PTUIStyle::Font(EPTFont::Text, 13, TEXT("Medium")));
	TextBox->OnTextChanged.AddDynamic(this, &ThisClass::HandleTextChanged);
	if (UVerticalBoxSlot* TextSlot = Column->AddChildToVerticalBox(TextBox))
	{
		TextSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
	}
	if (UVerticalBoxSlot* KeysSlot = Column->AddChildToVerticalBox(Keyboard))
	{
		KeysSlot->SetHorizontalAlignment(HAlign_Center);
		KeysSlot->SetPadding(FMargin(0.f, 2.f, 0.f, 8.f));
	}
	for (int32 Index = 0; Index < MaxOptions; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetJustification(ETextJustify::Left);
		PTUIStyle::SetFont(Label, EPTFont::Text, 13, TEXT("SemiBold"));
		Button->SetStyle(AnswerStyle(false));
		// An answer may show an item's picture before its words (a shop's goods).
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Icon->SetVisibility(ESlateVisibility::Collapsed);
		if (UHorizontalBoxSlot* IconSlot = Line->AddChildToHorizontalBox(Icon))
		{
			IconSlot->SetVerticalAlignment(VAlign_Center);
			IconSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		}
		if (UHorizontalBoxSlot* WordsSlot = Line->AddChildToHorizontalBox(Label))
		{
			WordsSlot->SetVerticalAlignment(VAlign_Center);
		}
		Button->SetContent(Line);
		if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Line->Slot))
		{
			LabelSlot->SetHorizontalAlignment(HAlign_Left);
		}
		OptionIcons.Add(Icon);
		if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Button))
		{
			RowSlot->SetPadding(FMargin(0.f, 3.f));
		}
		Buttons.Add(Button);
		Labels.Add(Label);
		LitButtons.Add(false);
	}
}

void UPTDialogueWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ChangedHandle = Owner->OnDialogueChanged.AddUObject(this, &ThisClass::Refresh);
	}
	Refresh();
}

void UPTDialogueWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnDialogueChanged.Remove(ChangedHandle);
		Owner->PopUiList(this);
	}
	bHasPad = false;
	Super::NativeDestruct();
}

void UPTDialogueWidget::Refresh()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const FPTDialogue* Open = Owner ? Owner->GetDialogue() : nullptr;
	if (!Open)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		if (Owner && bHasPad)
		{
			Owner->PopUiList(this);
			bHasPad = false;
		}
		bInKeys = false;
		return;
	}
	const bool bKeys = Open->bAskText && (Owner->IsUsingGamepad() || FParse::Param(FCommandLine::Get(), TEXT("PTKeyboardPreview")));
	if (!bHasPad)
	{
		// The open box takes the gamepad, like the bag: the right stick picks an answer, Interact gives it.
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta)
		{
			const APTPlayerController* Player = Cast<APTPlayerController>(GetOwningPlayer());
			const FPTDialogue* Current = Player ? Player->GetDialogue() : nullptr;
			const bool bHasKeys = Current && Current->bAskText && Keyboard && Keyboard->IsVisible();
			if (bInKeys)
			{
				// Down past the last row of keys goes to the answers.
				if (!Keyboard->Move(Delta) && Delta > 0)
				{
					bInKeys = false;
					Highlight = 0;
				}
			}
			else if (bHasKeys && Delta < 0 && Highlight == 0)
			{
				bInKeys = true; // up from the first answer goes back to the keys
				Keyboard->Enter(false);
			}
			else
			{
				Highlight = NextHighlight(Highlight, Delta, Current ? FMath::Min(Current->Options.Num(), MaxOptions) : 0);
			}
			Refresh();
		};
		Handler.Side = [this](int32 Delta)
		{
			if (bInKeys && Keyboard)
			{
				Keyboard->Side(Delta);
			}
		};
		Handler.Activate = [this]()
		{
			if (bInKeys && Keyboard)
			{
				Keyboard->Press();
				return;
			}
			HandleClicked(Highlight);
		};
		Owner->PushUiList(this, MoveTemp(Handler));
		bHasPad = true;
		Highlight = 0;
		// A box that asks for a text on the gamepad starts on the keys.
		bInKeys = bKeys;
		if (bKeys && Keyboard)
		{
			Keyboard->Enter(true);
		}
	}
	if (Keyboard)
	{
		Keyboard->SetVisibility(bKeys ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		Keyboard->SetLit(bInKeys);
	}
	Highlight = FMath::Clamp(Highlight, 0, FMath::Max(FMath::Min(Open->Options.Num(), MaxOptions) - 1, 0));
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Speaker->SetText(Open->Speaker.ToUpper());
	if (UWidget* Plate = Speaker->GetParent())
	{
		Plate->SetVisibility(Open->Speaker.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	Body->SetText(Open->Body);
	TextBox->SetVisibility(Open->bAskText ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Open->bAskText)
	{
		TextBox->SetHintText(Open->TextHint);
		if (TextBox->GetText().ToString() != Owner->GetDialogueText())
		{
			TextBox->SetText(FText::FromString(Owner->GetDialogueText()));
		}
	}
	const bool bPad = Owner->IsUsingGamepad();
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		const bool bShown = Open->Options.IsValidIndex(Index);
		Buttons[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShown)
		{
			const bool bLit = bPad && !bInKeys && Index == Highlight;
			Labels[Index]->SetText(Open->Options[Index]);
			UTexture2D* Picture = Open->OptionItemIds.IsValidIndex(Index) && Open->OptionItemIds[Index] > 0
				? PTCreatureArt::GetItemIcon(Open->OptionItemIds[Index]) : nullptr;
			if (OptionIcons.IsValidIndex(Index))
			{
				PTUIStyle::SetPictureFit(OptionIcons[Index], Picture, 28.f);
				OptionIcons[Index]->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			}
			Labels[Index]->SetColorAndOpacity(FSlateColor(bLit ? PTUIStyle::Gold() : PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
			if (LitButtons.IsValidIndex(Index) && LitButtons[Index] != bLit)
			{
				LitButtons[Index] = bLit;
				Buttons[Index]->SetStyle(AnswerStyle(bLit));
			}
		}
	}
}

void UPTDialogueWidget::TypeKey(TCHAR Char)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const FPTDialogue* Open = Owner ? Owner->GetDialogue() : nullptr;
	if (!Open || !Open->bAskText)
	{
		return;
	}
	FString Typed = Owner->GetDialogueText();
	if (Char == 0)
	{
		Typed.LeftChopInline(1);
	}
	else if (Typed.Len() < FMath::Max(Open->TextMaxLen, 1))
	{
		Typed.AppendChar(Char);
	}
	Owner->SetDialogueText(Typed);
	TextBox->SetText(FText::FromString(Typed));
}

void UPTDialogueWidget::HandleTextChanged(const FText& Text)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const FPTDialogue* Open = Owner ? Owner->GetDialogue() : nullptr;
	if (Open && Open->bAskText)
	{
		Owner->SetDialogueText(Text.ToString().Left(FMath::Max(Open->TextMaxLen, 1)));
	}
}

void UPTDialogueWidget::HandleClicked(int32 Index)
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Highlight = 0;
		Owner->PickDialogueOption(Index);
	}
}
