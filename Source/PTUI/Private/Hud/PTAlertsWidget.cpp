// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTAlertsWidget.h"
#include "Framework/PTPlayerController.h"
#include "Input/PTInputConfig.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Interaction/PTInteractionWidget.h"
#include "Hud/PTHudFrameWidget.h"
#include "Framework/PTPlayerState.h"
#include "Interaction/PTDialogueData.h"
#include "Quests/PTQuests.h"
#include "Framework/PTHudSettings.h"
#include "CommonInputSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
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
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

FString UPTAlertsWidget::AnnounceTagKey(EPTAnnounceKind Kind)
{
	switch (Kind)
	{
	case EPTAnnounceKind::Event: return TEXT("Alert.Tag.Event");
	case EPTAnnounceKind::Maintenance: return TEXT("Alert.Tag.Maintenance");
	case EPTAnnounceKind::Staff: return TEXT("Alert.Tag.Staff");
	case EPTAnnounceKind::Player: return TEXT("Alert.Tag.Player");
	case EPTAnnounceKind::PlayerGold: return TEXT("Alert.Tag.PlayerGold");
	default: return TEXT("Alert.Tag.Server");
	}
}

FLinearColor UPTAlertsWidget::AnnounceColor(EPTAnnounceKind Kind)
{
	switch (Kind)
	{
	case EPTAnnounceKind::Event: return PTUIStyle::Cyan();
	case EPTAnnounceKind::Maintenance: return PTUIStyle::Hex(0xff, 0x8f, 0x8f);
	case EPTAnnounceKind::Staff: return PTUIStyle::Hex(0xb5, 0x8c, 0xff);
	case EPTAnnounceKind::Player: return PTUIStyle::Hex(0x4e, 0xe3, 0xff);
	case EPTAnnounceKind::PlayerGold: return PTUIStyle::Hex(0xff, 0xcf, 0x4a);
	default: return PTUIStyle::Gold();
	}
}

FLinearColor UPTAlertsWidget::ToastColor(EPTToastKind Kind)
{
	switch (Kind)
	{
	case EPTToastKind::Mail: return PTUIStyle::Hex(0x4e, 0x8d, 0xff);
	case EPTToastKind::Quest: return PTUIStyle::Hex(0xd7, 0xa2, 0x1a);
	case EPTToastKind::Dex: return PTUIStyle::Hex(0xe0, 0x4c, 0x5c);
	case EPTToastKind::Achievement: return PTUIStyle::Hex(0xb5, 0x8c, 0xff);
	default: return PTUIStyle::Hex(0x2f, 0xb3, 0x6b);
	}
}

FText UPTAlertsWidget::QuestLine(const FText& Goal, int32 Count, int32 Needed)
{
	if (Needed <= 1)
	{
		return Goal;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Goal"), Goal);
	Args.Add(TEXT("Count"), FMath::Clamp(Count, 0, Needed));
	Args.Add(TEXT("Needed"), Needed);
	return FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Quest.Progress")), Args);
}

FString UPTAlertsWidget::HintKey(FName QuestId, int32 Device)
{
	return FString::Printf(TEXT("Quest.%s.Hint.%s"), *QuestId.ToString(), Device == 1 ? TEXT("Pad") : Device == 2 ? TEXT("Touch") : TEXT("KBM"));
}

int32 UPTAlertsWidget::QuestNotice(int32 OldCount, bool bOldDone, int32 NewCount, bool bNewDone)
{
	return bNewDone && !bOldDone ? 2 : !bNewDone && NewCount > OldCount ? 1 : 0;
}

TArray<int32> UPTAlertsWidget::KeptToasts(const TArray<double>& Until, double Now, int32 Max)
{
	TArray<int32> Kept;
	for (int32 Index = 0; Index < Until.Num(); ++Index)
	{
		if (Until[Index] > Now)
		{
			Kept.Add(Index);
		}
	}
	while (Kept.Num() > FMath::Max(Max, 0))
	{
		Kept.RemoveAt(0);
	}
	return Kept;
}

void UPTAlertsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTAlertsWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = Root;

	// The ribbon: the tag in the speaker's colour, then the message.
	USizeBox* RibbonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RibbonSize->SetWidthOverride(760.f);
	RibbonSize->SetMinDesiredHeight(38.f);
	Ribbon = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Ribbon->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBox* RibbonRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Ribbon->SetContent(RibbonRow);
	RibbonTag = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	RibbonTag->SetPadding(FMargin(14.f, 0.f));
	RibbonTag->SetVerticalAlignment(VAlign_Center);
	RibbonTagText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	RibbonTagText->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x08, 0x10, 0x1f)));
	PTUIStyle::SetFont(RibbonTagText, EPTFont::Mono, 10, TEXT("Bold"));
	RibbonTag->SetContent(RibbonTagText);
	if (UHorizontalBoxSlot* TagSlot = RibbonRow->AddChildToHorizontalBox(RibbonTag))
	{
		TagSlot->SetVerticalAlignment(VAlign_Fill);
	}
	RibbonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	RibbonText->SetAutoWrapText(true);
	PTUIStyle::SetFont(RibbonText, EPTFont::Text, 14, TEXT("Bold"));
	if (UHorizontalBoxSlot* TextSlot = RibbonRow->AddChildToHorizontalBox(RibbonText))
	{
		TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TextSlot->SetVerticalAlignment(VAlign_Center);
		TextSlot->SetPadding(FMargin(14.f, 8.f));
	}
	RibbonSize->SetContent(Ribbon);
	if (UOverlaySlot* RibbonSlot = Root->AddChildToOverlay(RibbonSize))
	{
		RibbonSlot->SetHorizontalAlignment(HAlign_Center);
		RibbonSlot->SetVerticalAlignment(VAlign_Top);
		RibbonSlot->SetPadding(FMargin(0.f, 56.f, 0.f, 0.f));
	}

	// The place's name, large, when the trainer walks into it.
	ZoneTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ZoneTitle->SetVisibility(ESlateVisibility::Collapsed);
	ZoneTitle->SetJustification(ETextJustify::Center);
	ZoneTitle->SetShadowOffset(FVector2D(0.0, 3.0));
	ZoneTitle->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.45f));
	PTUIStyle::SetFont(ZoneTitle, EPTFont::Display, 46, TEXT("Bold"));
	if (UOverlaySlot* ZoneSlot = Root->AddChildToOverlay(ZoneTitle))
	{
		ZoneSlot->SetHorizontalAlignment(HAlign_Center);
		ZoneSlot->SetVerticalAlignment(VAlign_Top);
		ZoneSlot->SetPadding(FMargin(0.f, 210.f, 0.f, 0.f));
	}

	// The side column, under the minimap: the quest tracker first, then the notices.
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	for (int32 Index = 0; Index < NumTracked; ++Index)
	{
		const FLinearColor Color = Index == 0 ? PTUIStyle::Gold() : PTUIStyle::ManaBlue();
		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardSize->SetWidthOverride(280.f);
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Card->SetBrush(PTUIStyle::GlassPanel(12.f, Color.CopyWithNewOpacity(0.45f)));
		Card->SetPadding(FMargin(12.f, 8.f, 12.f, 9.f));
		Card->SetVisibility(ESlateVisibility::Collapsed);
		UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(Lines);
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(FText::FromStringTable(PTUIStringTables::UI, Index == 0 ? TEXT("Quest.Label.Main") : TEXT("Quest.Label.Side")));
		Label->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Label, EPTFont::Mono, 8, TEXT("Bold"));
		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		PTUIStyle::SetFont(Title, EPTFont::Text, 12, TEXT("Bold"));
		UTextBlock* Goal = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Goal->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
		Goal->SetAutoWrapText(true);
		PTUIStyle::SetFont(Goal, EPTFont::Text, 10, TEXT("Medium"));
		USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		BarSize->SetHeightOverride(3.f);
		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		FProgressBarStyle BarStyle;
		BarStyle.SetBackgroundImage(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.12f), 2.f));
		BarStyle.SetFillImage(PTUIStyle::Round(FLinearColor::White, 2.f));
		Bar->SetWidgetStyle(BarStyle);
		Bar->SetFillColorAndOpacity(Color);
		BarSize->SetContent(Bar);
		UTextBlock* Hint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Hint->SetColorAndOpacity(FSlateColor(PTUIStyle::Cyan()));
		Hint->SetAutoWrapText(true);
		Hint->SetVisibility(ESlateVisibility::Collapsed);
		PTUIStyle::SetFont(Hint, EPTFont::Text, 10, TEXT("SemiBold"));
		Lines->AddChildToVerticalBox(Label);
		Lines->AddChildToVerticalBox(Title);
		Lines->AddChildToVerticalBox(Goal);
		if (UVerticalBoxSlot* HintSlot = Lines->AddChildToVerticalBox(Hint))
		{
			HintSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}
		QuestHints.Add(Hint);
		if (UVerticalBoxSlot* BarSlot = Lines->AddChildToVerticalBox(BarSize))
		{
			BarSlot->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));
		}
		CardSize->SetContent(Card);
		if (UVerticalBoxSlot* CardSlot = Column->AddChildToVerticalBox(CardSize))
		{
			CardSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		}
		QuestCards.Add(Card);
		QuestTitles.Add(Title);
		QuestGoals.Add(Goal);
		QuestBars.Add(Bar);
	}
	for (int32 Index = 0; Index < MaxToasts; ++Index)
	{
		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardSize->SetWidthOverride(280.f);
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Card->SetBrush(PTUIStyle::GlassPanel(12.f, FLinearColor(1.f, 1.f, 1.f, 0.12f)));
		Card->SetVisibility(ESlateVisibility::Collapsed);
		UVerticalBox* CardColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card->SetContent(CardColumn);
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* MarkSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		MarkSize->SetWidthOverride(28.f);
		MarkSize->SetHeightOverride(28.f);
		UBorder* Mark = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		MarkSize->SetContent(Mark);
		if (UHorizontalBoxSlot* MarkSlot = Row->AddChildToHorizontalBox(MarkSize))
		{
			MarkSlot->SetVerticalAlignment(VAlign_Top);
		}
		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		PTUIStyle::SetFont(Title, EPTFont::Text, PTUIStyle::Body, TEXT("Bold"));
		UTextBlock* Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Body->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
		Body->SetAutoWrapText(true);
		PTUIStyle::SetFont(Body, EPTFont::Text, 10, TEXT("Medium"));
		Texts->AddChildToVerticalBox(Title);
		Texts->AddChildToVerticalBox(Body);
		if (UHorizontalBoxSlot* TextsSlot = Row->AddChildToHorizontalBox(Texts))
		{
			TextsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TextsSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
		}
		if (UVerticalBoxSlot* RowSlot = CardColumn->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(12.f, 10.f, 12.f, 9.f));
		}
		// The 3 px line at the foot that runs out with the notice's time.
		USizeBox* TimerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		TimerSize->SetHeightOverride(3.f);
		UProgressBar* TimerBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		FProgressBarStyle TimerStyle;
		TimerStyle.SetBackgroundImage(PTUIStyle::Round(FLinearColor::Transparent, 0.f));
		TimerStyle.SetFillImage(PTUIStyle::Round(FLinearColor::White, 0.f));
		TimerBar->SetWidgetStyle(TimerStyle);
		TimerSize->SetContent(TimerBar);
		CardColumn->AddChildToVerticalBox(TimerSize);
		CardSize->SetContent(Card);
		if (UVerticalBoxSlot* CardSlot = Column->AddChildToVerticalBox(CardSize))
		{
			CardSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		}
		Cards.Add(Card);
		CardMarks.Add(Mark);
		CardTitles.Add(Title);
		CardBodies.Add(Body);
		CardTimers.Add(TimerBar);
	}
	if (UOverlaySlot* ColumnSlot = Root->AddChildToOverlay(Column))
	{
		ColumnSlot->SetHorizontalAlignment(HAlign_Right);
		ColumnSlot->SetVerticalAlignment(VAlign_Top);
		ColumnSlot->SetPadding(FMargin(0.f, 236.f, 24.f, 0.f)); // under the 168 px minimap and the place's name
	}
}

void UPTAlertsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToastHandle = Owner->OnToast.AddUObject(this, &ThisClass::HandleToast);
		AnnounceHandle = Owner->OnAnnouncement.AddUObject(this, &ThisClass::HandleAnnouncement);
		LootHandle = Owner->OnLootReceived.AddUObject(this, &ThisClass::HandleLoot);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, 0.1f, true, 0.f);
	}
}

void UPTAlertsWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnToast.Remove(ToastHandle);
		Owner->OnAnnouncement.Remove(AnnounceHandle);
		Owner->OnLootReceived.Remove(LootHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTAlertsWidget::HandleToast(const FPTToast& Toast)
{
	Toasts.Add(Toast);
	ToastUntil.Add(FPlatformTime::Seconds() + ToastSeconds);
	Refresh();
}

void UPTAlertsWidget::HandleAnnouncement(EPTAnnounceKind Kind, const FText& Message)
{
	const FLinearColor Color = AnnounceColor(Kind);
	Ribbon->SetBrush(PTUIStyle::GlassPanel(12.f, Color));
	RibbonTag->SetBrush(PTUIStyle::Round(Color, 10.f));
	RibbonTagText->SetText(FText::FromStringTable(PTUIStringTables::UI, AnnounceTagKey(Kind)));
	RibbonText->SetText(Message);
	RibbonUntil = FPlatformTime::Seconds() + RibbonSeconds;
	Refresh();
}

void UPTAlertsWidget::HandleLoot(const TArray<FPTItemGrant>& Items, int64 Money, int32 MailedUnits)
{
	if (MailedUnits > 0)
	{
		FPTToast Toast;
		Toast.Kind = EPTToastKind::Mail;
		Toast.Title = FText::FromStringTable(PTUIStringTables::UI, TEXT("Toast.Mail.Title"));
		FFormatNamedArguments Args;
		Args.Add(TEXT("Count"), MailedUnits);
		Toast.Body = FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Toast.Mail.Body")), Args);
		HandleToast(Toast);
	}
}

void UPTAlertsWidget::RefreshQuests(double Now)
{
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTQuestComponent* Quests = PS && Owner->GetPawn() ? PS->GetQuests() : nullptr;
	if (!Quests)
	{
		for (UBorder* Card : QuestCards)
		{
			Card->SetVisibility(ESlateVisibility::Collapsed);
		}
		QuestNoticesFrom = 0.0;
		return;
	}
	if (QuestNoticesFrom <= 0.0)
	{
		// What a character already had when it came in arrives over the first moments: that is not news.
		QuestNoticesFrom = Now + 3.0;
	}
	const auto Text = [](const FString& Key) { return FText::FromStringTable(PTDialogue::TableId, Key); };
	const FStringTableConstPtr Dialogue = FStringTableRegistry::Get().FindStringTable(PTDialogue::TableId);
	const ULocalPlayer* Local = Owner->GetLocalPlayer();
	const UCommonInputSubsystem* Input = Local ? UCommonInputSubsystem::Get(Local) : nullptr;
	const ECommonInputType InputType = Input ? Input->GetCurrentInputType() : ECommonInputType::MouseAndKeyboard;
	const int32 Device = InputType == ECommonInputType::Gamepad ? 1 : InputType == ECommonInputType::Touch ? 2 : 0;

	FFormatNamedArguments KeyHints;
	if (const APTPlayerController* Controller = Cast<APTPlayerController>(Owner); Controller && Device == 0)
	{
		const UPTInputConfig* Config = Controller->GetInputConfig();
		const UInputMappingContext* Context = Controller->GetKeyboardContext();
		TArray<FText> MovementKeys;
		if (Config && Context)
		{
			for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
			{
				const FString ActionName = Mapping.Action->GetName().RightChop(3);
				if (!KeyHints.Contains(ActionName))
				{
					KeyHints.Add(ActionName, UPTInteractionWidget::GetKeyLabel(Mapping.Key));
				}
				if (Mapping.Action == Config->Move)
				{
					MovementKeys.Add(UPTInteractionWidget::GetKeyLabel(Mapping.Key));
				}
			}
		}
		KeyHints.Add(TEXT("MoveKeys"), FText::Join(FText::FromStringTable(PTUIStringTables::UI, TEXT("Options.KeySeparator")), MovementKeys));
	}

	// The tracker: the first open main quest, the first open side quest.
	const EPTQuestKind Kinds[NumTracked] = { EPTQuestKind::Main, EPTQuestKind::Side };
	for (int32 Index = 0; Index < NumTracked; ++Index)
	{
		const TArray<const FPTQuestDef*> Open = Quests->GetOpen(Kinds[Index]);
		QuestCards[Index]->SetVisibility(Open.Num() > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (Open.Num() > 0)
		{
			const FPTQuestDef& Quest = *Open[0];
			const int32 Count = Quests->GetCount(Quest.Id);
			QuestTitles[Index]->SetText(Text(Quest.TitleKey()));
			QuestGoals[Index]->SetText(QuestLine(Text(Quest.GoalKey()), Count, Quest.Count));
			QuestBars[Index]->SetPercent(static_cast<float>(Count) / static_cast<float>(FMath::Max(Quest.Count, 1)));
			// The tutorial (the first minutes): how to do it, on the device in use; a quest with no tip says nothing.
			FString HintSource;
			const FString Key = HintKey(Quest.Id, Device);
			const bool bHint = ShowsTutorial(PS->GetTrainerLevel(), GetDefault<UPTHudSettings>()->TutorialMaxLevel)
				&& Dialogue.IsValid() && Dialogue->GetSourceString(Key, HintSource);
			QuestHints[Index]->SetVisibility(bHint ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			if (bHint)
			{
				QuestHints[Index]->SetText(Device == 0 ? FText::Format(Text(Key), KeyHints) : Text(Key));
			}
		}
	}

	// What changed since the last look.
	for (const FPTQuestDef& Quest : GetDefault<UPTQuestSettings>()->Quests)
	{
		const int32 Count = Quests->GetCount(Quest.Id);
		const bool bDone = Quests->IsDone(Quest.Id);
		const TPair<int32, bool> Old = SeenQuests.FindRef(Quest.Id);
		const int32 Notice = QuestNotice(Old.Key, Old.Value, Count, bDone);
		SeenQuests.Add(Quest.Id, TPair<int32, bool>(Count, bDone));
		if (Notice == 0 || Now < QuestNoticesFrom)
		{
			continue;
		}
		const bool bAchievement = Quest.Kind == EPTQuestKind::Achievement;
		FPTToast Toast;
		Toast.Kind = bAchievement ? EPTToastKind::Achievement : EPTToastKind::Quest;
		if (Notice == 2)
		{
			Toast.Title = FText::FromStringTable(PTUIStringTables::UI, bAchievement ? TEXT("Toast.Achievement") : TEXT("Toast.Quest.Done"));
			Toast.Body = Text(Quest.TitleKey());
		}
		else if (!bAchievement)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Title"), Text(Quest.TitleKey()));
			Args.Add(TEXT("Count"), Count);
			Args.Add(TEXT("Needed"), Quest.Count);
			Toast.Title = FText::FromStringTable(PTUIStringTables::UI, TEXT("Toast.Quest.Updated"));
			Toast.Body = FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Toast.Quest.Line")), Args);
		}
		else
		{
			continue; // an achievement only speaks when it is done
		}
		Toasts.Add(Toast);
		ToastUntil.Add(Now + ToastSeconds);
	}
}

void UPTAlertsWidget::Refresh()
{
	// Hidden behind a full screen (the controller collapses it): nothing to draw until the screen closes.
	if (const APTPlayerController* Hider = Cast<APTPlayerController>(GetOwningPlayer()); Hider && Hider->IsFullPanelOpen())
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	const APlayerController* Owner = GetOwningPlayer();
	const APawn* Pawn = Owner ? Owner->GetPawn() : nullptr;

	// The place: its name shows large whenever it changes (the first place too: that is entering the world).
	if (const UWorld* World = Pawn ? GetWorld() : nullptr)
	{
		FString Key;
		const FText Name = UPTHudFrameWidget::ZoneName(*World, Pawn->GetActorLocation(), &Key);
		if (Key != LastZone)
		{
			LastZone = Key;
			ZoneTitle->SetText(Name.ToUpper());
			ZoneUntil = Now + ZoneSeconds;
		}
	}
	ZoneTitle->SetVisibility(Pawn && Now < ZoneUntil ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	Ribbon->SetVisibility(Now < RibbonUntil ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	RefreshQuests(Now);

	const TArray<int32> Kept = KeptToasts(ToastUntil, Now, MaxToasts);
	if (Kept.Num() != Toasts.Num())
	{
		TArray<FPTToast> NewToasts;
		TArray<double> NewUntil;
		for (const int32 Index : Kept)
		{
			NewToasts.Add(Toasts[Index]);
			NewUntil.Add(ToastUntil[Index]);
		}
		Toasts = MoveTemp(NewToasts);
		ToastUntil = MoveTemp(NewUntil);
	}
	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		const bool bShown = Toasts.IsValidIndex(Index);
		Cards[Index]->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShown)
		{
			const FLinearColor Color = ToastColor(Toasts[Index].Kind);
			CardMarks[Index]->SetBrush(PTUIStyle::Round(Color, 8.f));
			CardTitles[Index]->SetText(Toasts[Index].Title);
			CardBodies[Index]->SetText(Toasts[Index].Body);
			CardBodies[Index]->SetVisibility(Toasts[Index].Body.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
			CardTimers[Index]->SetFillColorAndOpacity(Color);
			CardTimers[Index]->SetPercent(static_cast<float>(FMath::Clamp((ToastUntil[Index] - Now) / ToastSeconds, 0.0, 1.0)));
		}
	}
}
