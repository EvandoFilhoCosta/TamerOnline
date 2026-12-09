// Copyright TamerOnline. All Rights Reserved.

#include "Vitals/PTTrainerXpWidget.h"
#include "Characters/PTCharacterBase.h"
#include "Combat/PTCombatLibrary.h"
#include "Framework/PTPlayerState.h"
#include "Framework/PTPlayerController.h"
#include "Hud/PTNumberTexts.h"
#include "Progression/PTProgression.h"
#include "Progression/PTProgressionSettings.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

int32 UPTTrainerXpWidget::Percent(int64 Xp, int64 Need)
{
	return Need > 0 ? FMath::Clamp(static_cast<int32>(FMath::Max<int64>(Xp, 0) * 100 / Need), 0, 99) : 100;
}

int64 UPTTrainerXpWidget::GainShown(int32 OldLevel, int64 OldXp, int32 NewLevel, int64 NewXp)
{
	return OldLevel == NewLevel && NewXp > OldXp ? NewXp - OldXp : 0;
}

FText UPTTrainerXpWidget::FormatXp(int64 Xp, int64 Need)
{
	if (Need <= 0)
	{
		return FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.TrainerMax"));
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Xp"), FText::AsNumber(FMath::Max<int64>(Xp, 0)));
	Args.Add(TEXT("Next"), FText::AsNumber(Need));
	Args.Add(TEXT("Percent"), FText::AsNumber(Percent(Xp, Need)));
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.TrainerXp")), Args);
}

void UPTTrainerXpWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTTrainerXpWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = Root;

	// The 5 px bar along the foot of the screen.
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BarSize->SetHeightOverride(5.f);
	Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	FProgressBarStyle BarStyle;
	BarStyle.SetBackgroundImage(PTUIStyle::Round(PTUIStyle::Hex(0x06, 0x09, 0x12, 0.75f), 0.f));
	BarStyle.SetFillImage(PTUIStyle::Round(FLinearColor::White, 0.f));
	Bar->SetWidgetStyle(BarStyle);
	Bar->SetFillColorAndOpacity(PTUIStyle::Hex(0xa6, 0xd9, 0xa4)); // the canvas runs from cyan to gold: one tone between them
	BarSize->SetContent(Bar);
	if (UOverlaySlot* BarSlot = Root->AddChildToOverlay(BarSize))
	{
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
		BarSlot->SetVerticalAlignment(VAlign_Bottom);
	}

	// The pill: the level in a gold disc, then the numbers.
	UBorder* Pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Pill->SetBrush(PTUIStyle::Round(PTUIStyle::Glass(0.8f), 15.f, PTUIStyle::Gold(0.35f), 1.f));
	Pill->SetPadding(FMargin(3.f, 3.f, 10.f, 3.f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Pill->SetContent(Row);
	USizeBox* DiscSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DiscSize->SetMinDesiredWidth(24.f);
	DiscSize->SetHeightOverride(24.f);
	UBorder* Disc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Disc->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 12.f));
	Disc->SetHorizontalAlignment(HAlign_Center);
	Disc->SetVerticalAlignment(VAlign_Center);
	Disc->SetPadding(FMargin(5.f, 0.f));
	LevelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LevelText->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x1d, 0x15, 0x00)));
	PTUIStyle::SetFont(LevelText, EPTFont::Display, 13, TEXT("Bold"));
	Disc->SetContent(LevelText);
	DiscSize->SetContent(Disc);
	Row->AddChildToHorizontalBox(DiscSize);
	XpText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	XpText->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
	PTUIStyle::SetFont(XpText, EPTFont::Mono, PTUIStyle::Small, TEXT("Bold"));
	if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(XpText))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
		TextSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
	}
	// In the bottom left corner, over the experience bar, as screen 2.1 draws it (the user moved it beside the orb on
	// 2026-10-20 and back here on 2026-10-22).
	if (UOverlaySlot* PillSlot = Root->AddChildToOverlay(Pill))
	{
		PillSlot->SetHorizontalAlignment(HAlign_Left);
		PillSlot->SetVerticalAlignment(VAlign_Bottom);
		PillSlot->SetPadding(FMargin(22.f, 0.f, 0.f, 12.f));
	}

	// "+380 XP", to the right of the pill, for a moment after a gain.
	GainText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	GainText->SetColorAndOpacity(FSlateColor(PTUIStyle::Gold()));
	PTUIStyle::SetFont(GainText, EPTFont::Display, 15, TEXT("Bold"));
	GainText->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* GainSlot = Root->AddChildToOverlay(GainText))
	{
		GainSlot->SetHorizontalAlignment(HAlign_Left);
		GainSlot->SetVerticalAlignment(VAlign_Bottom);
		GainSlot->SetPadding(FMargin(330.f, 0.f, 0.f, 14.f));
	}

	// The level-up card: a gold square with the new level, the title and one line.
	USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	CardSize->SetWidthOverride(340.f);
	LevelCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	LevelCard->SetBrush(PTUIStyle::GlassPanel(16.f, PTUIStyle::Gold(0.5f)));
	LevelCard->SetPadding(FMargin(14.f, 12.f));
	UHorizontalBox* CardRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	LevelCard->SetContent(CardRow);
	USizeBox* SquareSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SquareSize->SetWidthOverride(56.f);
	SquareSize->SetHeightOverride(56.f);
	UBorder* Square = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Square->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 16.f));
	Square->SetHorizontalAlignment(HAlign_Center);
	Square->SetVerticalAlignment(VAlign_Center);
	UVerticalBox* SquareColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* SquareLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	SquareLabel->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.LevelUp.Label")));
	SquareLabel->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x1d, 0x15, 0x00)));
	SquareLabel->SetJustification(ETextJustify::Center);
	PTUIStyle::SetFont(SquareLabel, EPTFont::Mono, 7, TEXT("Bold"));
	CardLevel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	CardLevel->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x1d, 0x15, 0x00)));
	CardLevel->SetJustification(ETextJustify::Center);
	PTUIStyle::SetFont(CardLevel, EPTFont::Display, 24, TEXT("Bold"));
	SquareColumn->AddChildToVerticalBox(SquareLabel);
	SquareColumn->AddChildToVerticalBox(CardLevel);
	Square->SetContent(SquareColumn);
	SquareSize->SetContent(Square);
	CardRow->AddChildToHorizontalBox(SquareSize);
	UVerticalBox* CardColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* CardTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	CardTitle->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.LevelUp.Title")));
	CardTitle->SetColorAndOpacity(FSlateColor(PTUIStyle::Gold()));
	PTUIStyle::SetFont(CardTitle, EPTFont::Display, 17, TEXT("Bold"));
	UTextBlock* CardLine = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	CardLine->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.LevelUp.Line")));
	CardLine->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xdb, 0xe1, 0xee)));
	CardLine->SetAutoWrapText(true);
	PTUIStyle::SetFont(CardLine, EPTFont::Text, PTUIStyle::Body, TEXT("Medium"));
	CardColumn->AddChildToVerticalBox(CardTitle);
	CardColumn->AddChildToVerticalBox(CardLine);
	if (UHorizontalBoxSlot* ColumnSlot = CardRow->AddChildToHorizontalBox(CardColumn))
	{
		ColumnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ColumnSlot->SetVerticalAlignment(VAlign_Center);
		ColumnSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
	}
	CardSize->SetContent(LevelCard);
	CardSize->SetVisibility(ESlateVisibility::HitTestInvisible);
	LevelCard->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* CardSlot = Root->AddChildToOverlay(CardSize))
	{
		CardSlot->SetHorizontalAlignment(HAlign_Left);
		CardSlot->SetVerticalAlignment(VAlign_Bottom);
		CardSlot->SetPadding(FMargin(22.f, 0.f, 0.f, 54.f));
	}
}

void UPTTrainerXpWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (UWorld* World = GetWorld())
	{
		// The level and the experience arrive by replication at their own time: a slow timer is enough for a bar.
		World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, 0.5f, true, 0.f);
	}
}

void UPTTrainerXpWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTTrainerXpWidget::Refresh()
{
	// Hidden behind a full screen (the controller collapses it): nothing to draw until the screen closes.
	if (const APTPlayerController* Hider = Cast<APTPlayerController>(GetOwningPlayer()); Hider && Hider->IsFullPanelOpen())
	{
		return;
	}
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS || !Owner->GetPawn())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
	const int64 Need = PS->GetXpToNextLevel();
	LevelText->SetText(FText::AsNumber(PS->GetTrainerLevel()));
	XpText->SetText(FormatXp(PS->GetTrainerXp(), Need));
	Bar->SetPercent(PTProgression::Fraction(PS->GetTrainerXp(), Need));
	const APTPlayerController* PTController = Cast<APTPlayerController>(Owner);
	if (const UPTTargetSelectionComponent* Selection = PTController ? PTController->GetTargetSelection() : nullptr)
	{
		if (AActor* Selected = Selection->GetSelected())
		{
			RecentTarget = Selected;
		}
	}

	// What changed since the last look: a gain shows "+N XP", a new level shows the card (never at the first look).
	const double Now = FPlatformTime::Seconds();
	if (LastLevel > 0)
	{
		int64 Gain = GainShown(LastLevel, LastXp, PS->GetTrainerLevel(), PS->GetTrainerXp());
		if (Gain == 0 && PS->GetTrainerLevel() > LastLevel && LastNeed > 0)
		{
			const UPTProgressionSettings* Progression = GetDefault<UPTProgressionSettings>();
			Gain = LastNeed - LastXp + PS->GetTrainerXp();
			for (int32 Level = LastLevel + 1; Level < PS->GetTrainerLevel(); ++Level)
			{
				Gain += PTProgression::XpToNext(Progression->GetTrainerXpCurve(), Level, Progression->MaxTrainerLevel);
			}
			Gain = FMath::Max<int64>(Gain, 0);
		}
		if (Gain > 0)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Xp"), FText::AsNumber(Gain));
			GainText->SetText(FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Hud.XpGain")), Args));
			GainUntil = Now + GainSeconds;
			APTCharacterBase* SourceBody = Cast<APTCharacterBase>(RecentTarget.Get());
			if (!IsValid(SourceBody) || !UPTCombatLibrary::IsDead(SourceBody))
			{
				SourceBody = Cast<APTCharacterBase>(Owner->GetPawn());
			}
			if (SourceBody)
			{
				SourceBody->SpawnFloatingText(PTNumberTexts::Experience(Gain), PTCombat::EHitKind::Experience);
			}
			RecentTarget.Reset();
		}
		if (PS->GetTrainerLevel() > LastLevel)
		{
			CardLevel->SetText(FText::AsNumber(PS->GetTrainerLevel()));
			CardUntil = Now + CardSeconds;
		}
	}
	LastLevel = PS->GetTrainerLevel();
	LastXp = PS->GetTrainerXp();
	LastNeed = Need;
	GainText->SetVisibility(Now < GainUntil ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	LevelCard->SetVisibility(Now < CardUntil ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
