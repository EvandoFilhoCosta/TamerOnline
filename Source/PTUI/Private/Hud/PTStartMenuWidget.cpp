// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTStartMenuWidget.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTDexComponent.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Hud/PTHudFrameWidget.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTQuickItems.h"
#include "Items/PTWalletComponent.h"
#include "PTOnlineSubsystem.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Quests/PTQuests.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace PTStartPrivate
{
	// The colours of Start.dc.html.
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);
	const FLinearColor TileFill = PTUIStyle::Hex(0x14, 0x1c, 0x36, 0.92f); // the middle of the tile's gradient

	FText Text(const FString& Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FSlateBrush TileBrush(bool bOn)
	{
		return PTUIStyle::Round(TileFill, 22.f, bOn ? PTUIStyle::Gold() : PTUIStyle::Cyan(0.22f), bOn ? 2.f : 1.f);
	}

	FSlateBrush QuickBrush(bool bOn)
	{
		return PTUIStyle::Round(TileFill, 14.f, bOn ? PTUIStyle::Gold() : PTUIStyle::Cyan(0.22f), bOn ? 2.f : 1.f);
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

const TArray<FPTStartTile>& UPTStartMenuWidget::Tiles()
{
	static const TArray<FPTStartTile> List = {
		{ TEXT("Team"), EPTUIIcon::Team, true }, { TEXT("Bag"), EPTUIIcon::Bag, true }, { TEXT("Dex"), EPTUIIcon::Dex, true },
		{ TEXT("Quests"), EPTUIIcon::Quests, true }, { TEXT("Map"), EPTUIIcon::Map, false }, { TEXT("Events"), EPTUIIcon::Events, false },
		{ TEXT("Social"), EPTUIIcon::Social, true }, { TEXT("Pass"), EPTUIIcon::Pass, true }, { TEXT("Profile"), EPTUIIcon::Trainer, false },
		{ TEXT("Shop"), EPTUIIcon::Shop, false }, { TEXT("Achievements"), EPTUIIcon::Trophy, true }, { TEXT("Settings"), EPTUIIcon::Settings, true } };
	return List;
}

int32 UPTStartMenuWidget::MoveIndex(int32 Index, int32 DeltaRow, int32 DeltaColumn, int32 NumTiles, int32 NumQuick)
{
	const int32 Total = NumTiles + NumQuick;
	if (Total <= 0)
	{
		return 0;
	}
	Index = FMath::Clamp(Index, 0, Total - 1);
	const bool bQuick = Index >= NumTiles;
	if (DeltaColumn != 0)
	{
		// Along the row, stopping at its ends.
		const int32 First = bQuick ? NumTiles : (Index / Columns) * Columns;
		const int32 Last = bQuick ? Total - 1 : FMath::Min(First + Columns, NumTiles) - 1;
		return FMath::Clamp(Index + FMath::Sign(DeltaColumn), First, Last);
	}
	if (DeltaRow > 0)
	{
		if (bQuick)
		{
			return Index;
		}
		if (Index + Columns < NumTiles)
		{
			return Index + Columns;
		}
		// The last tile row: the quick slot under this column (the row is shorter than the grid).
		return NumQuick > 0 ? NumTiles + FMath::Min((Index % Columns) * NumQuick / Columns, NumQuick - 1) : Index;
	}
	if (DeltaRow < 0)
	{
		if (!bQuick)
		{
			return Index >= Columns ? Index - Columns : Index;
		}
		// Back to the tile above: the last row's column that this quick slot sits under.
		const int32 LastRowFirst = NumTiles > 0 ? ((NumTiles - 1) / Columns) * Columns : 0;
		const int32 Column = NumQuick > 0 ? (Index - NumTiles) * Columns / NumQuick : 0;
		return NumTiles > 0 ? FMath::Min(LastRowFirst + Column, NumTiles - 1) : Index;
	}
	return Index;
}

int32 UPTStartMenuWidget::XpPercent(int64 Xp, int64 XpToNext)
{
	return XpToNext > 0 ? static_cast<int32>(FMath::Clamp<int64>(Xp * 100 / XpToNext, 0, 100)) : 0;
}

void UPTStartMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTStartMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		MenuHandle = Owner->OnMenuRequested.AddUObject(this, &ThisClass::Toggle);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// -PTStartPreview: the menu by itself, to look at it (a local picture, then the game closes).
	if (FParse::Param(FCommandLine::Get(), TEXT("PTStartPreview")))
	{
		FTimerHandle OpenTimer;
		GetWorld()->GetTimerManager().SetTimer(OpenTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { SetOpen(true); }), 12.f, false);
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/Start/0.png"), true, false);
		}), 15.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 18.f, false);
	}
}

void UPTStartMenuWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnMenuRequested.Remove(MenuHandle);
		Owner->OnPanelShouldClose.Remove(PanelCloseHandle);
		Owner->PopUiList(this);
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTStartMenuWidget::BuildLayout()
{
	using namespace PTStartPrivate;
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto MakeBox = [this](float Width, float Height, UWidget* Content)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f)
		{
			Box->SetWidthOverride(Width);
		}
		if (Height > 0.f)
		{
			Box->SetHeightOverride(Height);
		}
		if (Content)
		{
			Box->AddChild(Content);
		}
		return Box;
	};

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	// The canvas blurs the game behind and darkens it; a dark veil here.
	UBorder* Veil = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Veil"));
	Veil->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.93f));
	if (UOverlaySlot* VeilSlot = Root->AddChildToOverlay(Veil))
	{
		VeilSlot->SetHorizontalAlignment(HAlign_Fill);
		VeilSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UBorder* TopLine = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	TopLine->SetBrushColor(PTUIStyle::Cyan(0.7f));
	if (UOverlaySlot* LineSlot = Root->AddChildToOverlay(MakeBox(0.f, 2.f, TopLine)))
	{
		LineSlot->SetHorizontalAlignment(HAlign_Fill);
		LineSlot->SetVerticalAlignment(VAlign_Top);
	}

	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UOverlaySlot* PageSlot = Root->AddChildToOverlay(Page))
	{
		PageSlot->SetHorizontalAlignment(HAlign_Fill);
		PageSlot->SetVerticalAlignment(VAlign_Fill);
		PageSlot->SetPadding(FMargin(70.f, 48.f, 70.f, 44.f));
	}

	// --- Who the trainer is ---
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Page->AddChildToVerticalBox(Header);
	UBorder* Avatar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Avatar->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x3a, 0x46, 0x68), 38.f, PTUIStyle::Hex(0xff, 0x9a, 0x5a), 3.f));
	Avatar->SetHorizontalAlignment(HAlign_Center);
	Avatar->SetVerticalAlignment(VAlign_Center);
	if (UTexture2D* Person = PTUIStyle::LineIcon(EPTUIIcon::Trainer))
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Picture->SetBrushFromTexture(Person, false);
		Picture->SetDesiredSizeOverride(FVector2D(40.f, 40.f));
		Picture->SetColorAndOpacity(PTUIStyle::Hex(0xff, 0xd2, 0xb3));
		Avatar->SetContent(Picture);
	}
	if (UHorizontalBoxSlot* AvatarSlot = Header->AddChildToHorizontalBox(MakeBox(76.f, 76.f, Avatar)))
	{
		AvatarSlot->SetVerticalAlignment(VAlign_Center);
	}
	UVerticalBox* Who = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* WhoSlot = Header->AddChildToHorizontalBox(Who))
	{
		WhoSlot->SetVerticalAlignment(VAlign_Center);
		WhoSlot->SetPadding(FMargin(18.f, 0.f, 0.f, 0.f));
		WhoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	NameText = MakeText(FText::GetEmpty(), EPTFont::Display, 30, White);
	Who->AddChildToVerticalBox(NameText);
	UHorizontalBox* LevelRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Who->AddChildToVerticalBox(LevelRow);
	LevelText = MakeText(FText::GetEmpty(), EPTFont::Mono, 10, Soft);
	LevelRow->AddChildToHorizontalBox(LevelText);
	UOverlay* Bar = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UBorder* BarBack = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	BarBack->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.12f), 3.f));
	if (UOverlaySlot* BackSlot = Bar->AddChildToOverlay(BarBack))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UBorder* BarFill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	BarFill->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(), 3.f));
	XpFill = MakeBox(0.f, 6.f, BarFill);
	if (UOverlaySlot* FillSlot = Bar->AddChildToOverlay(XpFill))
	{
		FillSlot->SetHorizontalAlignment(HAlign_Left);
	}
	if (UHorizontalBoxSlot* BarSlot = LevelRow->AddChildToHorizontalBox(MakeBox(180.f, 6.f, Bar)))
	{
		BarSlot->SetVerticalAlignment(VAlign_Center);
		BarSlot->SetPadding(FMargin(14.f, 0.f));
	}
	XpText = MakeText(FText::GetEmpty(), EPTFont::Mono, 10, PTUIStyle::Label());
	LevelRow->AddChildToHorizontalBox(XpText);

	UBorder* Coin = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Coin->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0xf2, 0xc4, 0x3a), 11.f, PTUIStyle::Hex(0xb9, 0x8a, 0x00), 3.f));
	if (UHorizontalBoxSlot* CoinSlot = Header->AddChildToHorizontalBox(MakeBox(22.f, 22.f, Coin)))
	{
		CoinSlot->SetVerticalAlignment(VAlign_Center);
	}
	MoneyText = MakeText(FText::GetEmpty(), EPTFont::Display, 17, White);
	if (UHorizontalBoxSlot* MoneySlot = Header->AddChildToHorizontalBox(MoneyText))
	{
		MoneySlot->SetVerticalAlignment(VAlign_Center);
		MoneySlot->SetPadding(FMargin(8.f, 0.f, 26.f, 0.f));
	}
	PlaceText = MakeText(FText::GetEmpty(), EPTFont::Display, 17, PTUIStyle::Label());
	if (UHorizontalBoxSlot* PlaceSlot = Header->AddChildToHorizontalBox(PlaceText))
	{
		PlaceSlot->SetVerticalAlignment(VAlign_Center);
		PlaceSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	Header->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButtonIndex,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked)));

	// --- The tiles: two rows of six ---
	const TArray<FPTStartTile>& List = Tiles();
	UHorizontalBox* Row = nullptr;
	for (int32 Index = 0; Index < List.Num(); ++Index)
	{
		if (Index % Columns == 0)
		{
			Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* RowSlot = Page->AddChildToVerticalBox(Row))
			{
				RowSlot->SetPadding(FMargin(-10.f, Index == 0 ? 66.f : 20.f, -10.f, 0.f));
			}
		}
		const FPTStartTile& Tile = List[Index];
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(TileBrush(false));
		Frame->SetPadding(FMargin(22.f));
		Frame->SetRenderOpacity(Tile.bWorks ? 1.f : 0.6f);
		Button->SetContent(MakeBox(0.f, 200.f, Frame));
		if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(Button->GetContentSlot()))
		{
			ContentSlot->SetHorizontalAlignment(HAlign_Fill);
			ContentSlot->SetPadding(FMargin(0.f));
		}
		UVerticalBox* Inside = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Frame->SetContent(Inside);
		UBorder* IconBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		IconBox->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(0.12f), 16.f, PTUIStyle::Cyan(0.45f), 1.f));
		IconBox->SetHorizontalAlignment(HAlign_Center);
		IconBox->SetVerticalAlignment(VAlign_Center);
		if (UTexture2D* Drawing = PTUIStyle::LineIcon(Tile.Icon))
		{
			UImage* Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Picture->SetBrushFromTexture(Drawing, false);
			Picture->SetDesiredSizeOverride(FVector2D(30.f, 30.f));
			Picture->SetColorAndOpacity(PTUIStyle::Cyan());
			IconBox->SetContent(Picture);
		}
		if (UVerticalBoxSlot* IconSlot = Inside->AddChildToVerticalBox(MakeBox(58.f, 58.f, IconBox)))
		{
			IconSlot->SetHorizontalAlignment(HAlign_Left);
		}
		if (UVerticalBoxSlot* GapSlot = Inside->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass())))
		{
			GapSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		Inside->AddChildToVerticalBox(MakeText(Text(FString::Printf(TEXT("Start.Tile.%s"), *Tile.Id.ToString())).ToUpper(), EPTFont::Display, 22, White));
		UTextBlock* Sub = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, PTUIStyle::Label());
		Inside->AddChildToVerticalBox(Sub);
		if (UHorizontalBoxSlot* TileSlot = Row->AddChildToHorizontalBox(Button))
		{
			TileSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TileSlot->SetPadding(FMargin(10.f, 0.f));
		}
		Buttons.Add(Button);
		Frames.Add(Frame);
		SubTexts.Add(Sub);
	}

	// --- The quick items line (not on the canvas: the user's answer of 2026-10-12) ---
	UHorizontalBox* Quick = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	// The owner asked for the quick items line to leave this menu (2026-10-13): it is built and kept hidden so the
	// rest of the widget, which counts its slots, stays as it was. The bag's card sets a quick slot.
	Quick->SetVisibility(ESlateVisibility::Collapsed);
	if (UVerticalBoxSlot* QuickSlot = Page->AddChildToVerticalBox(Quick))
	{
		QuickSlot->SetPadding(FMargin(0.f, 24.f, 0.f, 0.f));
	}
	if (UHorizontalBoxSlot* LabelSlot = Quick->AddChildToHorizontalBox(MakeText(Text(TEXT("Start.Quick.Label")).ToUpper(), EPTFont::Mono, 9, PTUIStyle::Label())))
	{
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		LabelSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
	}
	for (int32 SlotNumber = 1; SlotNumber <= PTQuickItems::NumSlots; ++SlotNumber)
	{
		const int32 Index = Buttons.Num();
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(QuickBrush(false));
		Frame->SetPadding(FMargin(16.f, 10.f));
		Button->SetContent(MakeBox(260.f, 0.f, Frame));
		UTextBlock* Label = MakeText(FText::GetEmpty(), EPTFont::Text, 11, White);
		Frame->SetContent(Label);
		if (UHorizontalBoxSlot* ButtonSlot = Quick->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		}
		Buttons.Add(Button);
		Frames.Add(Frame);
		SubTexts.Add(Label);
	}

	// --- The foot: what the highlighted tile is, and the keys ---
	if (UVerticalBoxSlot* GapSlot = Page->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass())))
	{
		GapSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	UHorizontalBox* Foot = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Page->AddChildToVerticalBox(Foot);
	HintText = MakeText(FText::GetEmpty(), EPTFont::Text, 12, Soft, TEXT("Medium"));
	HintText->SetAutoWrapText(true);
	if (UHorizontalBoxSlot* HintSlot = Foot->AddChildToHorizontalBox(HintText))
	{
		HintSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		HintSlot->SetVerticalAlignment(VAlign_Center);
	}
	const auto AddKey = [this, Foot, &MakeText, &MakeBox](const TCHAR* Letter, const FLinearColor& Color, const TCHAR* LabelKey)
	{
		UBorder* Key = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Key->SetBrush(PTUIStyle::Round(Color, 13.f));
		Key->SetHorizontalAlignment(HAlign_Center);
		Key->SetVerticalAlignment(VAlign_Center);
		Key->SetContent(MakeText(FText::AsCultureInvariant(Letter), EPTFont::Mono, 9, PTUIStyle::Hex(0x08, 0x10, 0x1f), TEXT("Bold")));
		if (UHorizontalBoxSlot* KeySlot = Foot->AddChildToHorizontalBox(MakeBox(26.f, 26.f, Key)))
		{
			KeySlot->SetVerticalAlignment(VAlign_Center);
			KeySlot->SetPadding(FMargin(22.f, 0.f, 8.f, 0.f));
		}
		if (UHorizontalBoxSlot* LabelSlot = Foot->AddChildToHorizontalBox(MakeText(PTStartPrivate::Text(LabelKey), EPTFont::Text, 11, PTStartPrivate::Soft)))
		{
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}
	};
	AddKey(TEXT("A"), PTUIStyle::HealthGreen(), TEXT("Start.Key.Open"));
	AddKey(TEXT("≡"), PTUIStyle::Hex(0xc9, 0xd3, 0xea), TEXT("Start.Key.Back"));

	// Leaving (F25 of 18/10): back to the characters of this account, or out of the game.
	const auto AddLeave = [this, Foot, &MakeText](int32 Index, const TCHAR* LabelKey)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(QuickBrush(false));
		Frame->SetPadding(FMargin(16.f, 8.f));
		Frame->SetContent(MakeText(PTStartPrivate::Text(LabelKey), EPTFont::Text, 11, PTStartPrivate::Soft));
		Button->SetContent(Frame);
		if (UHorizontalBoxSlot* LeaveSlot = Foot->AddChildToHorizontalBox(Button))
		{
			LeaveSlot->SetVerticalAlignment(VAlign_Center);
			LeaveSlot->SetPadding(FMargin(22.f, 0.f, 0.f, 0.f));
		}
	};
	AddLeave(ChangeCharacterIndex, TEXT("Start.Leave.Character"));
	AddLeave(QuitIndex, TEXT("Start.Leave.Quit"));
}

void UPTStartMenuWidget::LeaveGame(bool bToCharacters)
{
	APlayerController* Owner = GetOwningPlayer();
	if (!Owner)
	{
		return;
	}
	if (!bToCharacters)
	{
		UKismetSystemLibrary::QuitGame(this, Owner, EQuitPreference::Quit, false);
		return;
	}
	// The server saves the character when the connection ends; the login screen then opens on this world's characters.
	if (UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this))
	{
		Online->AskReturnToCharacters();
	}
	Owner->ConsoleCommand(TEXT("disconnect"));
}

void UPTStartMenuWidget::Toggle()
{
	SetOpen(!bOpen);
}

void UPTStartMenuWidget::SetOpen(bool bInOpen)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!Owner || !World || bOpen == bInOpen || (bInOpen && !Owner->GetPawn()))
	{
		return;
	}
	bOpen = bInOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	// The menu covers the whole game: while it is open a click or the stick never reaches the world.
	Owner->SetFullScreenUi(this, bOpen);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		Highlight = 0;
		FPTUiListHandler Handler;
		const int32 NumTiles = Tiles().Num();
		Handler.Move = [this, NumTiles](int32 Delta) { Highlight = MoveIndex(Highlight, Delta, 0, NumTiles, 0); Paint(); };
		Handler.Side = [this, NumTiles](int32 Delta) { Highlight = MoveIndex(Highlight, 0, Delta, NumTiles, 0); Paint(); };
		Handler.Activate = [this]() { Activate(Highlight); };
		Owner->PushUiList(this, MoveTemp(Handler));
		World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, 0.1f, true, 0.f);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		World->GetTimerManager().ClearTimer(Timer);
	}
}

void UPTStartMenuWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		SetOpen(false);
	}
}

void UPTStartMenuWidget::HandleClicked(int32 Index)
{
	if (Index == CloseButtonIndex)
	{
		SetOpen(false);
		return;
	}
	if (Index == ChangeCharacterIndex || Index == QuitIndex)
	{
		LeaveGame(Index == ChangeCharacterIndex);
		return;
	}
	Highlight = Index;
	Activate(Index);
}

void UPTStartMenuWidget::Activate(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const TArray<FPTStartTile>& List = Tiles();
	if (!Owner || !bOpen)
	{
		return;
	}
	if (Index >= List.Num())
	{
		// A quick slot: the next thing it may use (the same request as the right click on the bar).
		Owner->CycleQuickItem(Index - List.Num() + 1);
		Paint();
		return;
	}
	if (!List.IsValidIndex(Index) || !List[Index].bWorks)
	{
		Paint(); // its line under the tiles already says it waits for its screen
		return;
	}
	const FName Id = List[Index].Id;
	SetOpen(false);
	// The same delegates the keys fire.
	if (Id == TEXT("Bag"))
	{
		Owner->OnBagFullToggle.Broadcast();
	}
	else if (Id == TEXT("Team"))
	{
		Owner->OnCreatureScreenToggle.Broadcast();
	}
	else if (Id == TEXT("Dex"))
	{
		Owner->OnDexToggle.Broadcast();
	}
	else if (Id == TEXT("Quests") || Id == TEXT("Achievements"))
	{
		Owner->OnQuestJournal.Broadcast(Id == TEXT("Quests") ? 0 : 3);
	}
	else if (Id == TEXT("Social"))
	{
		Owner->OnSocialToggle.Broadcast();
	}
	else if (Id == TEXT("Pass"))
	{
		Owner->OnSeasonPass.Broadcast();
	}
	else if (Id == TEXT("Settings"))
	{
		Owner->OnOptionsToggle.Broadcast();
	}
}

void UPTStartMenuWidget::Refresh()
{
	// The mouse: the tile under it is the highlighted one.
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		if (Buttons[Index] && Buttons[Index]->IsHovered())
		{
			Highlight = Index;
		}
	}
	Paint();
}

void UPTStartMenuWidget::Paint()
{
	using namespace PTStartPrivate;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const APawn* Body = Owner ? Owner->GetPawn() : nullptr;
	const UWorld* World = GetWorld();
	if (!PS || !World || !NameText)
	{
		return;
	}
	const TArray<FPTStartTile>& List = Tiles();
	NameText->SetText(FText::AsCultureInvariant(PS->GetPlayerName().ToUpper()));
	LevelText->SetText(FText::Format(Text(TEXT("Start.Level")), FText::AsNumber(PS->GetTrainerLevel())));
	const int32 Percent = XpPercent(PS->GetTrainerXp(), PS->GetXpToNextLevel());
	XpFill->SetWidthOverride(180.f * Percent / 100.f);
	XpText->SetText(PS->GetXpToNextLevel() > 0
		? FText::Format(Text(TEXT("Start.Xp")), FText::AsNumber(Percent), FText::AsNumber(PS->GetTrainerLevel() + 1)) : FText::GetEmpty());
	MoneyText->SetText(FText::AsNumber(PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0));
	const FText Place = Body ? UPTHudFrameWidget::ZoneName(*World, Body->GetActorLocation()) : FText::GetEmpty();
	const FDateTime Now = FDateTime::Now();
	PlaceText->SetText(FText::Format(Text(TEXT("Start.Place")), Place, FText::AsCultureInvariant(FString::Printf(TEXT("%02d:%02d"), Now.GetHour(), Now.GetMinute()))));

	// What each tile says under its name: what the game knows today, or that its screen is still to come.
	const UPTCreatureTeamComponent* Team = PS->GetCreatureTeam();
	const UPTDexComponent* Dex = PS->GetDex();
	const UPTQuestComponent* Quests = PS->GetQuests();
	for (int32 Index = 0; Index < List.Num() && Index < SubTexts.Num(); ++Index)
	{
		const FName Id = List[Index].Id;
		FText Sub = Text(Id == TEXT("Pass") ? TEXT("Pass.Free") : TEXT("Start.Sub.Soon"));
		if (Id == TEXT("Social"))
		{
			const APTPlayerController* Player = Cast<APTPlayerController>(GetOwningPlayer());
			const int32 Members = Player ? Player->GetPartyNames().Num() : 0;
			Sub = Members > 0 ? FText::Format(Text(TEXT("Start.Sub.Social")), FText::AsNumber(Members)) : Text(TEXT("Start.Sub.SocialNone"));
		}
		else if (Id == TEXT("Settings"))
		{
			Sub = Text(TEXT("Start.Sub.Settings"));
		}
		else if (Id == TEXT("Team"))
		{
			Sub = FText::Format(Text(TEXT("Start.Sub.Team")), FText::AsNumber(Team ? Team->Num() : 0), FText::AsNumber(GetDefault<UPTCreatureSettings>()->MaxTeamSize));
		}
		else if (Id == TEXT("Bag"))
		{
			Sub = FText::Format(Text(TEXT("Start.Sub.Bag")), FText::AsNumber(PS->GetInventory() ? PS->GetInventory()->GetItems().Num() : 0));
		}
		else if (Id == TEXT("Dex"))
		{
			Sub = FText::Format(Text(TEXT("Start.Sub.Dex")), FText::AsNumber(Dex ? Dex->NumSeen() : 0), FText::AsNumber(Dex ? Dex->NumCaught() : 0));
		}
		else if (Id == TEXT("Quests") && Quests)
		{
			const int32 Open = Quests->GetOpen(EPTQuestKind::Main).Num() + Quests->GetOpen(EPTQuestKind::Side).Num();
			Sub = FText::Format(Text(TEXT("Start.Sub.Quests")), FText::AsNumber(Open), FText::AsNumber(Quests->NumDone(EPTQuestKind::Main) + Quests->NumDone(EPTQuestKind::Side)));
		}
		else if (Id == TEXT("Achievements") && Quests)
		{
			const int32 All = GetDefault<UPTQuestSettings>()->Quests.FilterByPredicate([](const FPTQuestDef& Quest) { return Quest.Kind == EPTQuestKind::Achievement; }).Num();
			Sub = FText::Format(Text(TEXT("Start.Sub.Achievements")), FText::AsNumber(Quests->NumDone(EPTQuestKind::Achievement)), FText::AsNumber(All));
		}
		SubTexts[Index]->SetText(Sub);
	}
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	for (int32 SlotNumber = 1; SlotNumber <= PTQuickItems::NumSlots && List.Num() + SlotNumber - 1 < SubTexts.Num(); ++SlotNumber)
	{
		const FPTItemDefinition* Item = Items ? Items->FindItem(Owner->GetQuickItemId(SlotNumber)) : nullptr;
		SubTexts[List.Num() + SlotNumber - 1]->SetText(FText::Format(Text(TEXT("Start.Quick.Slot")), FText::AsNumber(SlotNumber),
			Item ? Item->GetDisplayName() : Text(TEXT("Start.Quick.None"))));
	}

	Highlight = FMath::Clamp(Highlight, 0, FMath::Max(Frames.Num() - 1, 0));
	for (int32 Index = 0; Index < Frames.Num(); ++Index)
	{
		Frames[Index]->SetBrush(Index < List.Num() ? TileBrush(Index == Highlight) : QuickBrush(Index == Highlight));
	}
	HintText->SetText(Highlight < List.Num()
		? Text(FString::Printf(TEXT("Start.Hint.%s"), *List[Highlight].Id.ToString())) : Text(TEXT("Start.Hint.Quick")));
}
