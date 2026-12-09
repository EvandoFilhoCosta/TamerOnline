// Copyright TamerOnline. All Rights Reserved.

#include "Online/PTLoginWidget.h"
#include "Online/PTCharacterCreateWidget.h"
#include "Online/PTLoadingWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "PTOnlineSubsystem.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Framework/PTSessionNotice.h"
#include "PTOnlineTypes.h"
#include "Localization/PTLocalization.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace PTLoginPrivate
{
	const FVector2D Design(1600.0, 900.0);

	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FPTLoginRow Row(const FText& Label, EPTLoginAction Action, int32 Index = INDEX_NONE, bool bSelected = false)
	{
		FPTLoginRow Made;
		Made.Label = Label;
		Made.Action = Action;
		Made.Index = Index;
		Made.bSelected = bSelected;
		return Made;
	}

	FButtonStyle Flat(const FSlateBrush& Normal, const FSlateBrush& Hovered)
	{
		FButtonStyle Style;
		Style.SetNormal(Normal);
		Style.SetHovered(Hovered);
		Style.SetPressed(Hovered);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	FButtonStyle ActionStyle(bool bMain, bool bSelected, bool bLit)
	{
		const FLinearColor Fill = bMain ? PTUIStyle::Gold() : bSelected ? PTUIStyle::Cyan(0.12f) : FLinearColor(1.f, 1.f, 1.f, 0.045f);
		const FLinearColor Edge = bLit ? FLinearColor::White : bMain ? PTUIStyle::Gold() : bSelected ? PTUIStyle::Cyan(0.75f) : FLinearColor(1.f, 1.f, 1.f, 0.16f);
		const FSlateBrush Normal = PTUIStyle::Round(Fill, 14.f, Edge, bLit ? 2.f : 1.f);
		return Flat(Normal, PTUIStyle::Round(bMain ? PTUIStyle::Gold() : PTUIStyle::Cyan(0.12f), 14.f, FLinearColor::White, 1.f));
	}
}

TArray<FPTLoginRow> UPTLoginWidget::BuildRows(EPTLoginScreen Screen, TConstArrayView<FString> Worlds, TConstArrayView<FString> Characters, int32 MaxCharacters,
	int32 Selected, bool bConfirmDelete, bool bOfferResend)
{
	using namespace PTLoginPrivate;
	TArray<FPTLoginRow> Rows;
	switch (Screen)
	{
	case EPTLoginScreen::Login:
		Rows.Add(Row(Text(TEXT("Login.SignIn")), EPTLoginAction::SignIn));
		Rows.Add(Row(Text(TEXT("Login.SignUp")), EPTLoginAction::SignUp));
		Rows.Add(Row(Text(TEXT("Login.Forgot")), EPTLoginAction::ForgotPassword));
		if (bOfferResend)
		{
			Rows.Add(Row(Text(TEXT("Login.Resend")), EPTLoginAction::ResendConfirmation));
		}
		Rows.Add(Row(Text(TEXT("Login.Language")), EPTLoginAction::Language));
		Rows.Add(Row(Text(TEXT("Login.Close")), EPTLoginAction::Close));
		break;
	case EPTLoginScreen::Worlds:
		for (int32 Index = 0; Index < Worlds.Num(); ++Index)
		{
			Rows.Add(Row(FText::FromString(Worlds[Index]), EPTLoginAction::PickWorld, Index));
		}
		Rows.Add(Row(Text(TEXT("Login.SignOut")), EPTLoginAction::SignOut));
		break;
	case EPTLoginScreen::Characters:
		for (int32 Index = 0; Index < Characters.Num(); ++Index)
		{
			Rows.Add(Row(FText::FromString(Characters[Index]), EPTLoginAction::PickCharacter, Index, Index == Selected));
		}
		if (Characters.IsValidIndex(Selected))
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Name"), FText::FromString(Characters[Selected]));
			if (bConfirmDelete)
			{
				Rows.Add(Row(FText::Format(Text(TEXT("Login.ConfirmDelete")), Args), EPTLoginAction::ConfirmDelete, Selected));
			}
			else
			{
				Rows.Add(Row(FText::Format(Text(TEXT("Login.Play")), Args), EPTLoginAction::Play, Selected));
				Rows.Add(Row(FText::Format(Text(TEXT("Login.Delete")), Args), EPTLoginAction::DeleteCharacter, Selected));
			}
		}
		// A new one only while a slot is free.
		if (Characters.Num() < MaxCharacters)
		{
			Rows.Add(Row(Text(TEXT("Login.NewCharacter")), EPTLoginAction::NewCharacter));
		}
		Rows.Add(Row(Text(TEXT("Login.Back")), EPTLoginAction::Back));
		break;
	case EPTLoginScreen::CreateCharacter:
		Rows.Add(Row(Text(TEXT("Login.Create")), EPTLoginAction::Create));
		Rows.Add(Row(Text(TEXT("Login.Back")), EPTLoginAction::Back));
		break;
	}
	return Rows;
}

void UPTLoginWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTLoginWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	using namespace PTLoginPrivate;
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
	Backdrop->SetBrushColor(PTUIStyle::Hex(0x0d, 0x14, 0x30));
	if (UOverlaySlot* BackSlot = Root->AddChildToOverlay(Backdrop))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	// A second translucent field gives the canvas's cyan glow without a bespoke material.
	UBorder* Glow = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Glow"));
	Glow->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(0.055f), 300.f));
	Glow->SetRenderTransformPivot(FVector2D(0.5, 0.5));
	if (UOverlaySlot* GlowSlot = Root->AddChildToOverlay(Glow))
	{
		GlowSlot->SetPadding(FMargin(0.f, 100.f, 800.f, 160.f));
		GlowSlot->SetHorizontalAlignment(HAlign_Fill);
		GlowSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	Scale->SetStretch(EStretch::ScaleToFit);
	if (UOverlaySlot* ScaleSlot = Root->AddChildToOverlay(Scale))
	{
		ScaleSlot->SetHorizontalAlignment(HAlign_Fill);
		ScaleSlot->SetVerticalAlignment(VAlign_Fill);
	}
	USizeBox* DesignSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DesignSize->SetWidthOverride(Design.X);
	DesignSize->SetHeightOverride(Design.Y);
	Scale->AddChild(DesignSize);
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	DesignSize->AddChild(Canvas);
	const auto Place = [Canvas](UWidget* Widget, FVector2D At, FVector2D Size)
	{
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
		Slot->SetPosition(At);
		Slot->SetSize(Size);
		return Slot;
	};
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};

	// Left side is the shared identity canvas from Login.dc.html.
	UVerticalBox* Identity = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(Identity, FVector2D(90.f, 145.f), FVector2D(560.f, 620.f));
	UTextBlock* Brand = MakeText(Text(TEXT("Login.Brand")).ToUpper(), EPTFont::Display, 58, FLinearColor::White, TEXT("Bold"));
	Identity->AddChildToVerticalBox(Brand);
	UTextBlock* Online = MakeText(Text(TEXT("Login.Brand.Online")).ToUpper(), EPTFont::Mono, 13, PTUIStyle::Cyan(), TEXT("Bold"));
	if (UVerticalBoxSlot* BrandSlot = Identity->AddChildToVerticalBox(Online)) BrandSlot->SetPadding(FMargin(4.f, -8.f, 0.f, 24.f));
	UTextBlock* Pitch = MakeText(Text(TEXT("Login.Pitch")), EPTFont::Text, 14, PTUIStyle::Hex(0xdb, 0xe1, 0xee), TEXT("Regular"));
	Pitch->SetAutoWrapText(true);
	Identity->AddChildToVerticalBox(Pitch);
	UBorder* News = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	News->SetBrush(PTUIStyle::GlassPanel(20.f, PTUIStyle::Cyan(0.3f)));
	News->SetPadding(FMargin(20.f, 16.f));
	if (UVerticalBoxSlot* NewsSlot = Identity->AddChildToVerticalBox(News)) NewsSlot->SetPadding(FMargin(0.f, 28.f, 0.f, 0.f));
	UVerticalBox* NewsLines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	News->SetContent(NewsLines);
	NewsLines->AddChildToVerticalBox(MakeText(Text(TEXT("Login.News")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Gold(), TEXT("Bold")));
	if (UVerticalBoxSlot* FirstNewsSlot = NewsLines->AddChildToVerticalBox(MakeText(Text(TEXT("Login.News.1")), EPTFont::Text, 11, FLinearColor::White, TEXT("SemiBold")))) FirstNewsSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	if (UVerticalBoxSlot* SecondNewsSlot = NewsLines->AddChildToVerticalBox(MakeText(Text(TEXT("Login.News.2")), EPTFont::Text, 11, PTUIStyle::Hex(0xc7, 0xd2, 0xec), TEXT("SemiBold")))) SecondNewsSlot->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));

	PanelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	PanelSize->SetWidthOverride(600.f);
	PanelSize->SetHeightOverride(610.f);
	PanelSlot = Place(PanelSize, FVector2D(860.f, 145.f), FVector2D(600.f, 610.f));
	Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	Panel->SetBrush(PTUIStyle::GlassPanel(26.f, PTUIStyle::Cyan(0.3f)));
	Panel->SetPadding(FMargin(30.f));
	PanelSize->SetContent(Panel);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Column);
	StepText = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, PTUIStyle::Gold(), TEXT("Bold"));
	Column->AddChildToVerticalBox(StepText);
	Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	PTUIStyle::SetFont(Title, EPTFont::Display, 36, TEXT("Bold"));
	if (UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(Title))
	{
		TitleSlot->SetPadding(FMargin(0.f, 3.f, 0.f, 10.f));
	}
	ContextText = MakeText(FText::GetEmpty(), EPTFont::Text, 10, PTUIStyle::Label(), TEXT("Regular"));
	ContextText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* ContextSlot = Column->AddChildToVerticalBox(ContextText)) ContextSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));

	const auto AddBox = [this, Column](const TCHAR* HintKey, bool bPassword)
	{
		UEditableTextBox* Box = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
		Box->SetHintText(PTLoginPrivate::Text(HintKey));
		Box->SetIsPassword(bPassword);
		FEditableTextBoxStyle Style = Box->WidgetStyle;
		const FSlateBrush Field = PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 14.f, FLinearColor(1.f, 1.f, 1.f, 0.16f), 1.f);
		Style.SetBackgroundImageNormal(Field);
		Style.SetBackgroundImageHovered(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 14.f, PTUIStyle::Cyan(0.5f), 1.f));
		Style.SetBackgroundImageFocused(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 14.f, PTUIStyle::Gold(), 2.f));
		Style.SetForegroundColor(FLinearColor::White);
		Style.SetFocusedForegroundColor(FLinearColor::White);
		Style.SetPadding(FMargin(16.f, 10.f));
		Style.TextStyle.SetFont(PTUIStyle::Font(EPTFont::Text, 12, TEXT("Medium")));
		Box->WidgetStyle = Style;
		if (UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(Box))
		{
			BoxSlot->SetPadding(FMargin(0.f, 4.f));
		}
		return Box;
	};
	EmailBox = AddBox(TEXT("Login.Email"), false);
	PasswordBox = AddBox(TEXT("Login.Password"), true);
	NameBox = AddBox(TEXT("Login.CharacterName"), false);

	Message = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Message->SetAutoWrapText(true);
	PTUIStyle::SetFont(Message, EPTFont::Text, 10, TEXT("Regular"));
	if (UVerticalBoxSlot* MessageSlot = Column->AddChildToVerticalBox(Message))
	{
		MessageSlot->SetPadding(FMargin(0.f, 6.f));
	}

	// The on-screen keyboard (gamepad: A on a text box opens it; mouse and touch click its keys). Closed by default.
	KeyboardPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Keyboard"));
	Column->AddChildToVerticalBox(KeyboardPanel);
	KeyboardTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	KeyboardTitle->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.85f, 0.4f)));
	PTUIStyle::SetFontSize(KeyboardTitle, PTUIStyle::Small);
	KeyboardPanel->AddChildToVerticalBox(KeyboardTitle);
	const TArray<FString>& KeyRows = KeyboardRows();
	const TCHAR* SpecialKeys[NumSpecialKeys] = { TEXT("Login.Keyboard.Shift"), TEXT("Login.Keyboard.Space"), TEXT("Login.Keyboard.Back"), TEXT("Login.Keyboard.Done") };
	for (int32 RowIndex = 0; RowIndex <= KeyRows.Num(); ++RowIndex)
	{
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		KeyboardPanel->AddChildToVerticalBox(Line);
		const int32 NumKeys = KeyRows.IsValidIndex(RowIndex) ? KeyRows[RowIndex].Len() : NumSpecialKeys;
		for (int32 Col = 0; Col < NumKeys; ++Col)
		{
			UPTIndexedButton* Key = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Key->Setup(KeyCode(FIntPoint(RowIndex, Col)), FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleKeyClicked));
			UTextBlock* KeyLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			KeyLabel->SetJustification(ETextJustify::Center);
			PTUIStyle::SetFont(KeyLabel, EPTFont::Mono, 9, TEXT("Bold"));
			KeyLabel->SetText(KeyRows.IsValidIndex(RowIndex) ? FText::FromString(KeyRows[RowIndex].Mid(Col, 1)) : PTLoginPrivate::Text(SpecialKeys[Col]));
			Key->SetContent(KeyLabel);
			if (UHorizontalBoxSlot* KeySlot = Line->AddChildToHorizontalBox(Key))
			{
				KeySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				KeySlot->SetPadding(FMargin(1.f));
			}
			KeyButtons.Add(Key);
			KeyLabels.Add(KeyLabel);
		}
	}
	KeyboardPanel->SetVisibility(ESlateVisibility::Collapsed);
	RowsPanel = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), TEXT("Rows"));
	RowsPanel->SetInnerSlotPadding(FVector2D(10.f, 10.f));
	if (UVerticalBoxSlot* RowsSlot = Column->AddChildToVerticalBox(RowsPanel))
	{
		RowsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	for (int32 Index = 0; Index < MaxRows; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleRowClicked));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetJustification(ETextJustify::Center);
		PTUIStyle::SetFont(Label, EPTFont::Text, 12, TEXT("Bold"));
		UBorder* Pad = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pad->SetBrushColor(FLinearColor::Transparent);
		Pad->SetPadding(FMargin(14.f, 12.f));
		Pad->SetContent(Label);
		Button->SetContent(Pad);
		USizeBox* RowSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		RowSize->SetHeightOverride(54.f);
		RowSize->SetContent(Button);
		RowsPanel->AddChildToWrapBox(RowSize);
		RowButtons.Add(Button);
		RowLabels.Add(Label);
		RowSizes.Add(RowSize);
	}
}

void UPTLoginWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnLoginScreenRequested.AddUObject(this, &ThisClass::Open);
	}
	FString Preview;
	if (FParse::Value(FCommandLine::Get(), TEXT("PTLoginPreview="), Preview))
	{
		bPreviewOnly = true;
		bOpen = true;
		SetVisibility(ESlateVisibility::Visible);
		MaxCharacters = 5;
		Selected = 0;
		Show(Preview.Equals(TEXT("Worlds"), ESearchCase::IgnoreCase) ? EPTLoginScreen::Worlds
			: Preview.Equals(TEXT("Characters"), ESearchCase::IgnoreCase) ? EPTLoginScreen::Characters : EPTLoginScreen::Login);
		return;
	}
	// At the start when the project asks for it: a standalone or packaged game that is in no server yet. Never in PIE and
	// never in an unattended run (the acceptance battery, a headless script), nor with -PTSkipLogin (a local test build
	// that opens straight on a map).
	const UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	const UWorld* World = GetWorld();
	if (Online && Online->IsConfigured() && World && !FParse::Param(FCommandLine::Get(), TEXT("PTSkipLogin")) && ShouldOpenAtStart(GetDefault<UPTOnlineSettings>()->bStartAtLogin, FApp::IsUnattended(),
		World->WorldType == EWorldType::PIE, World->GetNetMode() == NM_Standalone))
	{
		Open();
	}
}

void UPTLoginWidget::Open()
{
	if (bOpen)
	{
		Close();
		return;
	}
	bOpen = true;
	SetVisibility(ESlateVisibility::Visible);
	PadIndex = 0;
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->SetAccountScreensOpen(true); // nothing of the game's own screens shows (or takes the keyboard) under these
		// The open screen takes the gamepad as a list panel: the stick walks the boxes and the lines, A uses them.
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { MovePad(Delta); };
		Handler.Side = [this](int32 Delta) { SidePad(Delta); };
		Handler.Activate = [this]() { ActivatePad(); };
		Owner->PushUiList(this, MoveTemp(Handler));
	}
	const UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (!Online || !Online->IsConfigured())
	{
		Show(EPTLoginScreen::Login);
		SetMessage(PTLoginPrivate::Text(TEXT("Login.NotConfigured")), true);
		return;
	}
	// A session kept from the last run may still be on its way back: the first screen is chosen when that is known.
	Show(EPTLoginScreen::Login);
	// The server sent the player here (the account logged in elsewhere...): say why, once.
	if (UPTSessionNotice* Notice = UPTSessionNotice::Get(this); Notice && Notice->HasNotice())
	{
		SetMessage(Notice->Take(), true);
	}
	UPTOnlineSubsystem* Service = UPTOnlineSubsystem::Get(this);
	Service->WhenSessionRestored([WeakThis = TWeakObjectPtr<ThisClass>(this), Service]()
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self || !Self->bOpen || !Service->IsLoggedIn() || Self->Screen != EPTLoginScreen::Login)
		{
			return;
		}
		// Back from "change character" in the Start menu: straight to the characters of the world just played.
		if (const int32 ReturnWorld = Service->TakeReturnWorld(); ReturnWorld > 0)
		{
			Self->Screen = EPTLoginScreen::Worlds;
			Service->FetchWorlds(Self->Answer([Self, Service, ReturnWorld]()
			{
				const FPTOnlineWorld* World = Service->GetWorlds().FindByPredicate([ReturnWorld](const FPTOnlineWorld& Each) { return Each.Id == ReturnWorld; });
				if (World)
				{
					Self->WorldId = World->Id;
					Self->MaxCharacters = World->MaxCharacters;
					Self->Show(EPTLoginScreen::Characters);
				}
				else
				{
					Self->Refresh();
				}
			}));
			return;
		}
		Self->Show(EPTLoginScreen::Worlds);
	});
}

bool UPTLoginWidget::ShouldOpenAtStart(bool bStartAtLogin, bool bUnattended, bool bPlayInEditor, bool bStandalone)
{
	return bStartAtLogin && !bUnattended && !bPlayInEditor && bStandalone;
}

void UPTLoginWidget::Close()
{
	bOpen = false;
	CloseKeyboard();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->PopUiList(this);
		Owner->SetAccountScreensOpen(false);
	}
}

// --- The gamepad's way through the screen, and the on-screen keyboard -----------------------------------------------

const TArray<FString>& UPTLoginWidget::KeyboardRows()
{
	static const TArray<FString> KeyRows = { TEXT("1234567890"), TEXT("qwertyuiop"), TEXT("asdfghjkl@"), TEXT("zxcvbnm._-") };
	return KeyRows;
}

FString UPTLoginWidget::TypeKey(const FString& Current, const FString& Key, bool bShift, int32 MaxLen)
{
	if (Key == TEXT("erase"))
	{
		return Current.LeftChop(1);
	}
	const FString Added = Key == TEXT("space") ? FString(TEXT(" ")) : (bShift ? Key.ToUpper() : Key);
	return Current.Len() + Added.Len() > MaxLen ? Current : Current + Added;
}

FIntPoint UPTLoginWidget::MoveKey(FIntPoint From, int32 DeltaRow, int32 DeltaCol)
{
	const TArray<FString>& KeyRows = KeyboardRows();
	const int32 NumRows = KeyRows.Num() + 1;
	const auto RowLen = [&KeyRows](int32 Row) { return KeyRows.IsValidIndex(Row) ? KeyRows[Row].Len() : NumSpecialKeys; };
	FIntPoint To = From;
	To.X = ((From.X + DeltaRow) % NumRows + NumRows) % NumRows;
	if (DeltaRow != 0)
	{
		// Changing rows keeps the place across the width (the special keys are four wide ones).
		To.Y = FMath::Clamp(FMath::FloorToInt32((From.Y + 0.5f) * RowLen(To.X) / RowLen(From.X)), 0, RowLen(To.X) - 1);
	}
	To.Y = ((To.Y + DeltaCol) % RowLen(To.X) + RowLen(To.X)) % RowLen(To.X);
	return To;
}

int32 UPTLoginWidget::KeyCode(FIntPoint Key)
{
	return Key.X * 100 + Key.Y;
}

FIntPoint UPTLoginWidget::KeyFromCode(int32 Code)
{
	return FIntPoint(Code / 100, Code % 100);
}

TArray<UEditableTextBox*> UPTLoginWidget::VisibleBoxes() const
{
	TArray<UEditableTextBox*> Boxes;
	for (UEditableTextBox* Box : { EmailBox.Get(), PasswordBox.Get(), NameBox.Get() })
	{
		if (Box && Box->GetVisibility() == ESlateVisibility::Visible)
		{
			Boxes.Add(Box);
		}
	}
	return Boxes;
}

void UPTLoginWidget::MovePad(int32 Delta)
{
	if (KeyboardTarget)
	{
		PadKey = MoveKey(PadKey, Delta, 0);
		RefreshKeyboard();
		return;
	}
	const int32 Count = VisibleBoxes().Num() + Rows.Num();
	PadIndex = Count > 0 ? ((PadIndex + Delta) % Count + Count) % Count : 0;
	Refresh();
}

void UPTLoginWidget::SidePad(int32 Delta)
{
	if (KeyboardTarget)
	{
		PadKey = MoveKey(PadKey, 0, Delta);
		RefreshKeyboard();
	}
}

void UPTLoginWidget::ActivatePad()
{
	if (KeyboardTarget)
	{
		HandleKeyClicked(KeyCode(PadKey));
		return;
	}
	const TArray<UEditableTextBox*> Boxes = VisibleBoxes();
	if (Boxes.IsValidIndex(PadIndex))
	{
		OpenKeyboard(Boxes[PadIndex]);
	}
	else
	{
		HandleRowClicked(PadIndex - Boxes.Num());
	}
}

void UPTLoginWidget::OpenKeyboard(UEditableTextBox* Target)
{
	KeyboardTarget = Target;
	PadKey = FIntPoint(1, 0);
	bShift = false;
	KeyboardPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	RefreshKeyboard();
}

void UPTLoginWidget::CloseKeyboard()
{
	KeyboardTarget = nullptr;
	if (KeyboardPanel)
	{
		KeyboardPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UPTLoginWidget::HandleKeyClicked(int32 Code)
{
	if (!KeyboardTarget)
	{
		return;
	}
	const FIntPoint Key = KeyFromCode(Code);
	const TArray<FString>& KeyRows = KeyboardRows();
	const FString Current = KeyboardTarget->GetText().ToString();
	if (KeyRows.IsValidIndex(Key.X))
	{
		KeyboardTarget->SetText(FText::FromString(TypeKey(Current, KeyRows[Key.X].Mid(Key.Y, 1), bShift, 64)));
	}
	else if (Key.Y == 0)
	{
		bShift = !bShift;
	}
	else if (Key.Y == 1 || Key.Y == 2)
	{
		KeyboardTarget->SetText(FText::FromString(TypeKey(Current, Key.Y == 1 ? TEXT("space") : TEXT("erase"), false, 64)));
	}
	else
	{
		CloseKeyboard();
		Refresh();
		return;
	}
	RefreshKeyboard();
}

void UPTLoginWidget::RefreshKeyboard()
{
	if (!KeyboardTarget)
	{
		return;
	}
	KeyboardTitle->SetText(FText::Format(PTLoginPrivate::Text(TEXT("Login.Keyboard.Typing")), KeyboardTarget->GetHintText()));
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const bool bPad = Owner && Owner->IsUsingGamepad();
	const TArray<FString>& KeyRows = KeyboardRows();
	int32 Flat = 0;
	for (int32 RowIndex = 0; RowIndex <= KeyRows.Num(); ++RowIndex)
	{
		const int32 NumKeys = KeyRows.IsValidIndex(RowIndex) ? KeyRows[RowIndex].Len() : NumSpecialKeys;
		for (int32 Col = 0; Col < NumKeys; ++Col, ++Flat)
		{
			const bool bLit = (bPad && PadKey == FIntPoint(RowIndex, Col)) || (!KeyRows.IsValidIndex(RowIndex) && Col == 0 && bShift);
			if (KeyRows.IsValidIndex(RowIndex))
			{
				const FString Char = KeyRows[RowIndex].Mid(Col, 1);
				KeyLabels[Flat]->SetText(FText::FromString(bShift ? Char.ToUpper() : Char));
			}
			KeyButtons[Flat]->SetBackgroundColor(bLit ? FLinearColor(0.3f, 0.3f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.14f, 0.24f, 0.95f));
		}
	}
}

void UPTLoginWidget::SetMessage(const FText& Text, bool bError)
{
	Message->SetText(Text);
	Message->SetColorAndOpacity(FSlateColor(bError ? FLinearColor(1.f, 0.45f, 0.4f) : FLinearColor(0.7f, 0.9f, 1.f)));
}

TFunction<void(bool, const FString&)> UPTLoginWidget::Answer(TFunction<void()> Then)
{
	bBusy = true;
	SetMessage(PTLoginPrivate::Text(TEXT("Login.Wait")), false);
	return [WeakThis = TWeakObjectPtr<ThisClass>(this), Then = MoveTemp(Then)](bool bOk, const FString& ErrorKey)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		Self->bBusy = false;
		if (!bOk)
		{
			Self->SetMessage(FText::FromStringTable(PTUIStringTables::UI, ErrorKey), true);
			return;
		}
		Self->SetMessage(FText::GetEmpty(), false);
		Then();
	};
}

void UPTLoginWidget::Show(EPTLoginScreen NewScreen)
{
	Screen = NewScreen;
	bConfirmDelete = false;
	SetMessage(FText::GetEmpty(), false);
	UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (!bPreviewOnly && Online && Screen == EPTLoginScreen::Worlds)
	{
		Online->FetchWorlds(Answer([this]() { Refresh(); }));
	}
	else if (!bPreviewOnly && Online && Screen == EPTLoginScreen::Characters)
	{
		Selected = INDEX_NONE;
		Online->FetchCharacters(WorldId, Answer([this]() { Refresh(); }));
	}
	Refresh();
}

void UPTLoginWidget::Refresh()
{
	using namespace PTLoginPrivate;
	const UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	TArray<FString> WorldNames;
	TArray<FString> CharacterNames;
	if (bPreviewOnly)
	{
		WorldNames = { TEXT("Brasil 1"), TEXT("Brasil 2"), TEXT("Américas"), TEXT("Mundo de teste") };
		CharacterNames = { TEXT("Kai  (nível 16)"), TEXT("Lia  (nível 4)") };
	}
	for (const FPTOnlineWorld& World : Online ? Online->GetWorlds() : TArray<FPTOnlineWorld>())
	{
		WorldNames.Add(World.Name);
	}
	for (const FPTOnlineCharacter& Character : Online ? Online->GetCharacters() : TArray<FPTOnlineCharacter>())
	{
		CharacterNames.Add(FString::Printf(TEXT("%s  (%s %d)"), *Character.Name, *Text(TEXT("Login.Level")).ToString(), Character.TrainerLevel));
	}
	Rows = BuildRows(Screen, WorldNames, CharacterNames, MaxCharacters, Selected, bConfirmDelete, bOfferResend);

	const TCHAR* TitleKey = Screen == EPTLoginScreen::Login ? TEXT("Login.Title.Login") : Screen == EPTLoginScreen::Worlds ? TEXT("Login.Title.Worlds")
		: Screen == EPTLoginScreen::Characters ? TEXT("Login.Title.Characters") : TEXT("Login.Title.Create");
	Title->SetText(Text(TitleKey));
	StepText->SetText(Text(Screen == EPTLoginScreen::Login ? TEXT("Login.Step.Login") : Screen == EPTLoginScreen::Worlds ? TEXT("Login.Step.Worlds") : TEXT("Login.Step.Characters")));
	ContextText->SetText(Text(Screen == EPTLoginScreen::Login ? TEXT("Login.Context.Login") : Screen == EPTLoginScreen::Worlds ? TEXT("Login.Context.Worlds") : TEXT("Login.Context.Characters")));
	const bool bCharacters = Screen == EPTLoginScreen::Characters;
	PanelSize->SetWidthOverride(bCharacters ? 840.f : 600.f);
	PanelSize->SetHeightOverride(bCharacters ? 650.f : 610.f);
	PanelSlot->SetPosition(bCharacters ? FVector2D(700.f, 120.f) : FVector2D(860.f, 145.f));
	PanelSlot->SetSize(bCharacters ? FVector2D(840.f, 650.f) : FVector2D(600.f, 610.f));
	const bool bLogin = Screen == EPTLoginScreen::Login;
	EmailBox->SetVisibility(bLogin ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	PasswordBox->SetVisibility(bLogin ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	NameBox->SetVisibility(Screen == EPTLoginScreen::CreateCharacter ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	for (int32 Index = 0; Index < RowButtons.Num(); ++Index)
	{
		const bool bShown = Rows.IsValidIndex(Index);
		RowSizes[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShown)
		{
			const EPTLoginAction Action = Rows[Index].Action;
			const bool bPrimary = Action == EPTLoginAction::SignIn || Action == EPTLoginAction::Play || Action == EPTLoginAction::ConfirmDelete;
			const bool bCard = Action == EPTLoginAction::PickCharacter;
			const bool bWorld = Action == EPTLoginAction::PickWorld;
			RowSizes[Index]->SetWidthOverride(bCard ? 138.f : bWorld ? 520.f : bPrimary ? (bCharacters ? 350.f : 520.f) : bCharacters ? 200.f : 250.f);
			RowSizes[Index]->SetHeightOverride(bCard ? 250.f : bWorld ? 70.f : 54.f);
			RowLabels[Index]->SetText(Rows[Index].Label);
			RowLabels[Index]->SetColorAndOpacity(FSlateColor(bPrimary ? PTUIStyle::Hex(0x1d, 0x15, 0x00) : Rows[Index].bSelected ? PTUIStyle::Cyan() : FLinearColor::White));
			PTUIStyle::SetFont(RowLabels[Index], bCard ? EPTFont::Display : EPTFont::Text, bCard ? 16 : 12, TEXT("Bold"));
			RowButtons[Index]->SetStyle(ActionStyle(bPrimary, Rows[Index].bSelected, false));
		}
	}
	// On the gamepad the line (or the text box) the stick is on is marked.
	const APTPlayerController* PadOwner = Cast<APTPlayerController>(GetOwningPlayer());
	if (PadOwner && PadOwner->IsUsingGamepad() && !KeyboardTarget)
	{
		const TArray<UEditableTextBox*> Boxes = VisibleBoxes();
		PadIndex = FMath::Clamp(PadIndex, 0, FMath::Max(Boxes.Num() + Rows.Num() - 1, 0));
		for (int32 Index = 0; Index < Boxes.Num(); ++Index)
		{
			Boxes[Index]->SetForegroundColor(Index == PadIndex ? FLinearColor(0.75f, 0.5f, 0.f) : FLinearColor::Black);
		}
		const int32 RowIndex = PadIndex - Boxes.Num();
		if (RowButtons.IsValidIndex(RowIndex) && Rows.IsValidIndex(RowIndex))
		{
			const bool bPrimary = Rows[RowIndex].Action == EPTLoginAction::SignIn || Rows[RowIndex].Action == EPTLoginAction::Play || Rows[RowIndex].Action == EPTLoginAction::ConfirmDelete;
			RowButtons[RowIndex]->SetStyle(ActionStyle(bPrimary, Rows[RowIndex].bSelected, true));
		}
	}
}

void UPTLoginWidget::HandleRowClicked(int32 Index)
{
	UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (!Rows.IsValidIndex(Index) || bBusy)
	{
		return;
	}
	const FPTLoginRow Row = Rows[Index];
	if (bPreviewOnly)
	{
		if (Row.Action == EPTLoginAction::SignIn) Show(EPTLoginScreen::Worlds);
		else if (Row.Action == EPTLoginAction::PickWorld) Show(EPTLoginScreen::Characters);
		else if (Row.Action == EPTLoginAction::PickCharacter) { Selected = Row.Index; Refresh(); }
		else if (Row.Action == EPTLoginAction::Back) Show(EPTLoginScreen::Worlds);
		return;
	}
	if (Row.Action == EPTLoginAction::Close)
	{
		Close();
		return;
	}
	if (Row.Action == EPTLoginAction::Language)
	{
		PTLocalization::SetCulture(PTLocalization::NextCulture(GetDefault<UPTLanguageSettings>()->Cultures, PTLocalization::GetCulture()));
		Refresh();
		return;
	}
	if (!Online || !Online->IsConfigured())
	{
		SetMessage(PTLoginPrivate::Text(TEXT("Login.NotConfigured")), true);
		return;
	}
	const FString Email = EmailBox->GetText().ToString().TrimStartAndEnd();
	const FString Password = PasswordBox->GetText().ToString();
	switch (Row.Action)
	{
	case EPTLoginAction::SignIn:
		bOfferResend = true; // if the answer is "confirm your e-mail first", the line to send it again is there
		Online->SignIn(Email, Password, Answer([this]()
		{
			bOfferResend = false;
			PasswordBox->SetText(FText::GetEmpty());
			Show(EPTLoginScreen::Worlds);
		}));
		Refresh();
		break;
	case EPTLoginAction::ForgotPassword:
		if (Email.IsEmpty())
		{
			SetMessage(PTLoginPrivate::Text(TEXT("Login.Error.NeedEmail")), true);
			break;
		}
		Online->ResetPassword(Email, Answer([this]() { SetMessage(PTLoginPrivate::Text(TEXT("Login.ForgotSent")), false); }));
		break;
	case EPTLoginAction::ResendConfirmation:
		if (Email.IsEmpty())
		{
			SetMessage(PTLoginPrivate::Text(TEXT("Login.Error.NeedEmail")), true);
			break;
		}
		Online->ResendConfirmation(Email, Answer([this]() { SetMessage(PTLoginPrivate::Text(TEXT("Login.ResendSent")), false); }));
		break;
	case EPTLoginAction::SignUp:
		Online->SignUp(Email, Password, Answer([this, Online]()
		{
			PasswordBox->SetText(FText::GetEmpty());
			if (Online->IsLoggedIn())
			{
				Show(EPTLoginScreen::Worlds);
			}
			else
			{
				bOfferResend = true;
				Refresh();
				SetMessage(PTLoginPrivate::Text(TEXT("Login.ConfirmEmail")), false); // the project asks to confirm the e-mail first
			}
		}));
		break;
	case EPTLoginAction::SignOut:
		Online->SignOut();
		Show(EPTLoginScreen::Login);
		break;
	case EPTLoginAction::PickWorld:
		if (Online->GetWorlds().IsValidIndex(Row.Index))
		{
			WorldId = Online->GetWorlds()[Row.Index].Id;
			MaxCharacters = Online->GetWorlds()[Row.Index].MaxCharacters;
			Show(EPTLoginScreen::Characters);
		}
		break;
	case EPTLoginAction::PickCharacter:
		Selected = Row.Index;
		bConfirmDelete = false;
		Refresh();
		break;
	case EPTLoginAction::NewCharacter:
	{
		// The creation screen (ui.md 1.4) takes the whole view; this screen comes back when it leaves.
		UPTCharacterCreateWidget* Creation = CreateWidget<UPTCharacterCreateWidget>(GetOwningPlayer());
		if (!Creation)
		{
			break;
		}
		Creation->Setup(WorldId, [WeakThis = TWeakObjectPtr<ThisClass>(this)](bool bCreated)
		{
			ThisClass* Self = WeakThis.Get();
			if (Self && Self->bOpen)
			{
				Self->SetVisibility(ESlateVisibility::Visible);
				Self->Show(EPTLoginScreen::Characters);
			}
		});
		SetVisibility(ESlateVisibility::Collapsed);
		Creation->AddToViewport(100);
		break;
	}
	case EPTLoginAction::Create:
		Online->CreateCharacter(WorldId, NameBox->GetText().ToString(), 0, Answer([this]() { Show(EPTLoginScreen::Characters); }));
		break;
	case EPTLoginAction::DeleteCharacter:
		bConfirmDelete = true;
		Refresh();
		break;
	case EPTLoginAction::ConfirmDelete:
		if (Online->GetCharacters().IsValidIndex(Row.Index))
		{
			Online->DeleteCharacter(Online->GetCharacters()[Row.Index].Id, Answer([this]() { Show(EPTLoginScreen::Characters); }));
		}
		break;
	case EPTLoginAction::Play:
		if (Online->GetCharacters().IsValidIndex(Row.Index))
		{
			Online->SetPlayedWorld(WorldId);
			Online->RequestPlay(Online->GetCharacters()[Row.Index].Id, Answer([this, Online]()
			{
				FFormatNamedArguments Args;
				Args.Add(TEXT("Address"), FText::FromString(Online->GetLastAddress()));
				SetMessage(FText::Format(PTLoginPrivate::Text(TEXT("Login.TicketReady")), Args), false);
				UPTLoadingWidget::BeginTravel(this);
				if (!Online->TravelToServer(GetOwningPlayer()))
				{
					SetMessage(PTLoginPrivate::Text(TEXT("Login.Error.NoServer")), true);
				}
			}));
		}
		break;
	case EPTLoginAction::Back:
		Show(Screen == EPTLoginScreen::CreateCharacter ? EPTLoginScreen::Characters : EPTLoginScreen::Worlds);
		break;
	default:
		break;
	}
}
