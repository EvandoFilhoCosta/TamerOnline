// Copyright TamerOnline. All Rights Reserved.

#include "Quests/PTQuestJournalWidget.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Interaction/PTDialogueData.h"
#include "Items/PTItemCatalog.h"
#include "Quests/PTQuests.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace PTQuestJournalPrivate
{
	// The colours of Quests.dc.html: main gold, side blue, achievements lilac; done green.
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);
	const FLinearColor Lilac = PTUIStyle::Hex(0xc8, 0xa8, 0xff);

	FLinearColor KindColor(int32 Kind)
	{
		return Kind == static_cast<int32>(EPTQuestKind::Main) ? PTUIStyle::Gold()
			: Kind == static_cast<int32>(EPTQuestKind::Side) ? PTUIStyle::ManaBlue() : Lilac;
	}

	FText UiText(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FText QuestText(const FString& Key)
	{
		return FText::FromStringTable(PTDialogue::TableId, Key);
	}

	FText KindText(int32 Kind)
	{
		return UiText(Kind == static_cast<int32>(EPTQuestKind::Main) ? TEXT("Journal.Kind.Main")
			: Kind == static_cast<int32>(EPTQuestKind::Side) ? TEXT("Journal.Kind.Side") : TEXT("Journal.Kind.Achievement"));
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

TArray<FPTJournalLine> UPTQuestJournalWidget::BuildLines(const TArray<FPTQuestDef>& Quests, TFunctionRef<bool(FName)> IsDone,
	TFunctionRef<int32(FName)> CountOf, int32 InFilter)
{
	TArray<FPTJournalLine> Open;
	TArray<FPTJournalLine> Done;
	for (const FPTQuestDef& Quest : Quests)
	{
		const int32 Kind = static_cast<int32>(Quest.Kind);
		if (InFilter > 0 && Kind != InFilter - 1)
		{
			continue;
		}
		const bool bDone = IsDone(Quest.Id);
		if (!bDone && !PTQuests::IsOpen(Quest, bDone, Quest.Requires.IsNone() || IsDone(Quest.Requires)))
		{
			continue; // not reached yet: the journal never spoils what comes next
		}
		FPTJournalLine Line;
		Line.Id = Quest.Id;
		Line.Kind = Kind;
		Line.Needed = FMath::Max(Quest.Count, 1);
		Line.bDone = bDone;
		Line.Count = bDone ? Line.Needed : FMath::Clamp(CountOf(Quest.Id), 0, Line.Needed);
		(bDone ? Done : Open).Add(Line);
	}
	Open.Append(Done);
	return Open;
}

void UPTQuestJournalWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTQuestJournalWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		OpenHandle = Owner->OnQuestJournal.AddWeakLambda(this, [this](int32 InFilter)
		{
			SetOpen(!(bOpen && InFilter == Filter), InFilter);
		});
		CloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// A whole screen: over the rest of the HUD (put back once, a moment later, as the index does).
	if (!bLayered && GetWorld())
	{
		bLayered = true;
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (IsInViewport())
			{
				RemoveFromParent();
				AddToViewport(ScreenZOrder);
			}
		}));
		return;
	}
	// -PTQuestJournalPreview=<seconds>: the journal opens by itself then (with -PTWorldShot, for a picture).
	float PreviewSeconds = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("PTQuestJournalPreview="), PreviewSeconds) && PreviewSeconds > 0.f)
	{
		FTimerHandle PreviewTimer;
		GetWorld()->GetTimerManager().SetTimer(PreviewTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!bOpen)
			{
				SetOpen(true, 0);
			}
		}), PreviewSeconds, false);
	}
}

void UPTQuestJournalWidget::NativeDestruct()
{
	Watch(false);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnQuestJournal.Remove(OpenHandle);
		Owner->OnPanelShouldClose.Remove(CloseHandle);
		Owner->PopUiList(this);
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
	}
	bOpen = false;
	Super::NativeDestruct();
}

void UPTQuestJournalWidget::BuildLayout()
{
	using namespace PTQuestJournalPrivate;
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

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Back"));
	Back->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.97f));
	if (UOverlaySlot* BackSlot = Root->AddChildToOverlay(Back))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UOverlaySlot* PageSlot = Root->AddChildToOverlay(Page))
	{
		PageSlot->SetHorizontalAlignment(HAlign_Fill);
		PageSlot->SetVerticalAlignment(VAlign_Fill);
		PageSlot->SetPadding(FMargin(60.f, 38.f, 60.f, 40.f));
	}

	// --- The title line ---
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Page->AddChildToVerticalBox(TitleRow);
	if (UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(MakeText(UiText(TEXT("Journal.Title")).ToUpper(), EPTFont::Display, 40, White, TEXT("Bold"))))
	{
		TitleSlot->SetVerticalAlignment(VAlign_Bottom);
	}
	Summary = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold"));
	if (UHorizontalBoxSlot* SummarySlot = TitleRow->AddChildToHorizontalBox(Summary))
	{
		SummarySlot->SetVerticalAlignment(VAlign_Bottom);
		SummarySlot->SetPadding(FMargin(18.f, 0.f, 0.f, 12.f));
		SummarySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* ClosePlacement = TitleRow->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButtonIndex,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked))))
	{
		ClosePlacement->SetVerticalAlignment(VAlign_Center);
	}

	// --- The filters: a colour chip each (LB / RB on the pad) ---
	UHorizontalBox* FilterRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* FilterSlot = Page->AddChildToVerticalBox(FilterRow))
	{
		FilterSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 18.f));
	}
	const TCHAR* FilterKeys[NumFilters] = { TEXT("Journal.Filter.All"), TEXT("Journal.Kind.Main"), TEXT("Journal.Kind.Side"), TEXT("Journal.Kind.Achievement") };
	for (int32 Index = 0; Index < NumFilters; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(FilterButtonBase + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(12.f, 7.f, 14.f, 7.f));
		UHorizontalBox* Inside = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (Index > 0)
		{
			UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Dot->SetBrush(PTUIStyle::Round(KindColor(Index - 1), 3.f));
			USizeBox* DotBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			DotBox->SetWidthOverride(9.f);
			DotBox->SetHeightOverride(9.f);
			DotBox->AddChild(Dot);
			if (UHorizontalBoxSlot* DotSlot = Inside->AddChildToHorizontalBox(DotBox))
			{
				DotSlot->SetVerticalAlignment(VAlign_Center);
				DotSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			}
		}
		UTextBlock* Label = MakeText(UiText(FilterKeys[Index]), EPTFont::Text, 11, Soft);
		Inside->AddChildToHorizontalBox(Label);
		Frame->SetContent(Inside);
		Button->SetContent(Frame);
		if (UHorizontalBoxSlot* ChipSlot = FilterRow->AddChildToHorizontalBox(Button))
		{
			ChipSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			ChipSlot->SetVerticalAlignment(VAlign_Center);
		}
		FilterButtons.Add(Button);
		FilterFrames.Add(Frame);
		FilterLabels.Add(Label);
	}

	// --- The list at the left, the chosen one at the right ---
	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* BodySlot = Page->AddChildToVerticalBox(Body))
	{
		BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UScrollBoxSlot* ListPlacement = Cast<UScrollBoxSlot>(Scroll->AddChild(List)))
	{
		ListPlacement->SetHorizontalAlignment(HAlign_Fill);
	}
	USizeBox* ListBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ListBox->SetWidthOverride(460.f);
	ListBox->AddChild(Scroll);
	if (UHorizontalBoxSlot* ListSlot = Body->AddChildToHorizontalBox(ListBox))
	{
		ListSlot->SetPadding(FMargin(0.f, 0.f, 28.f, 0.f));
	}

	UBorder* DetailPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	DetailPanel->SetBrush(PTUIStyle::GlassPanel(18.f));
	DetailPanel->SetPadding(FMargin(28.f, 24.f));
	if (UHorizontalBoxSlot* DetailSlot = Body->AddChildToHorizontalBox(DetailPanel))
	{
		DetailSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		DetailSlot->SetVerticalAlignment(VAlign_Top);
	}
	UVerticalBox* Detail = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	DetailPanel->SetContent(Detail);
	DetailMeta = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold"));
	Detail->AddChildToVerticalBox(DetailMeta);
	DetailTitle = MakeText(FText::GetEmpty(), EPTFont::Display, 30, White, TEXT("Bold"));
	DetailTitle->SetAutoWrapText(true);
	if (UVerticalBoxSlot* TitleSlot = Detail->AddChildToVerticalBox(DetailTitle))
	{
		TitleSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 14.f));
	}
	Detail->AddChildToVerticalBox(MakeText(UiText(TEXT("Journal.Goal")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold")));
	DetailGoal = MakeText(FText::GetEmpty(), EPTFont::Text, 13, White, TEXT("Medium"));
	DetailGoal->SetAutoWrapText(true);
	if (UVerticalBoxSlot* GoalSlot = Detail->AddChildToVerticalBox(DetailGoal))
	{
		GoalSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 4.f));
	}
	DetailProgress = MakeText(FText::GetEmpty(), EPTFont::Mono, 10, Soft, TEXT("Bold"));
	if (UVerticalBoxSlot* ProgressSlot = Detail->AddChildToVerticalBox(DetailProgress))
	{
		ProgressSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
	}
	Detail->AddChildToVerticalBox(MakeText(UiText(TEXT("Journal.Rewards")).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold")));
	UBorder* RewardBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	RewardBox->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 12.f));
	RewardBox->SetPadding(FMargin(14.f, 10.f));
	DetailRewards = MakeText(FText::GetEmpty(), EPTFont::Text, 11, White);
	RewardBox->SetContent(DetailRewards);
	if (UVerticalBoxSlot* RewardSlot = Detail->AddChildToVerticalBox(RewardBox))
	{
		RewardSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
		RewardSlot->SetHorizontalAlignment(HAlign_Left);
	}
}

void UPTQuestJournalWidget::SetOpen(bool bInOpen, int32 InFilter)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	Filter = FMath::Clamp(InFilter, 0, NumFilters - 1);
	if (bInOpen == bOpen)
	{
		Selected = 0;
		Refresh();
		return;
	}
	bOpen = bInOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Owner->SetFullScreenUi(this, bOpen);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		Selected = 0;
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { Selected = Lines.Num() > 0 ? FMath::Clamp(Selected + Delta, 0, Lines.Num() - 1) : 0; Refresh(); };
		Handler.Side = [this](int32 Delta) { Filter = (Filter + Delta + NumFilters) % NumFilters; Selected = 0; Refresh(); };
		Handler.Page = Handler.Side;
		Handler.Activate = [this]() { Filter = (Filter + 1) % NumFilters; Selected = 0; Refresh(); };
		Owner->PushUiList(this, MoveTemp(Handler));
		Watch(true);
		Refresh();
	}
	else
	{
		Watch(false);
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
	}
}

void UPTQuestJournalWidget::Watch(bool bOn)
{
	if (UPTQuestComponent* Old = WatchedQuests.Get())
	{
		Old->OnQuestsChanged.Remove(QuestsHandle);
	}
	WatchedQuests.Reset();
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = bOn && Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	if (UPTQuestComponent* Quests = PS ? PS->GetQuests() : nullptr)
	{
		// A count moving while the journal is open shows at once (no timer).
		QuestsHandle = Quests->OnQuestsChanged.AddUObject(this, &ThisClass::Refresh);
		WatchedQuests = Quests;
	}
}

void UPTQuestJournalWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		SetOpen(false, Filter);
	}
}

void UPTQuestJournalWidget::HandleClicked(int32 Index)
{
	if (Index == CloseButtonIndex)
	{
		SetOpen(false, Filter);
		return;
	}
	if (Index >= FilterButtonBase)
	{
		Filter = FMath::Clamp(Index - FilterButtonBase, 0, NumFilters - 1);
		Selected = 0;
	}
	else
	{
		Selected = Lines.IsValidIndex(Index) ? Index : Selected;
	}
	// The lines are made again: not inside the click of one of them.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() { Refresh(); }));
	}
}

void UPTQuestJournalWidget::Refresh()
{
	using namespace PTQuestJournalPrivate;
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTQuestComponent* Quests = PS ? PS->GetQuests() : nullptr;
	if (!bOpen || !Quests || !List)
	{
		return;
	}
	const TArray<FPTQuestDef>& All = GetDefault<UPTQuestSettings>()->Quests;
	Lines = BuildLines(All, [Quests](FName Id) { return Quests->IsDone(Id); }, [Quests](FName Id) { return Quests->GetCount(Id); }, Filter);
	Selected = Lines.Num() > 0 ? FMath::Clamp(Selected, 0, Lines.Num() - 1) : 0;

	const int32 OpenCount = Lines.FilterByPredicate([](const FPTJournalLine& Line) { return !Line.bDone; }).Num();
	Summary->SetText(FText::Format(UiText(TEXT("Journal.Summary")), FText::AsNumber(OpenCount), FText::AsNumber(Lines.Num() - OpenCount)).ToUpper());
	for (int32 Index = 0; Index < FilterFrames.Num(); ++Index)
	{
		const bool bOn = Index == Filter;
		const FLinearColor Edge = Index == 0 ? PTUIStyle::Cyan() : KindColor(Index - 1);
		FilterFrames[Index]->SetBrush(PTUIStyle::Round(bOn ? FLinearColor(Edge.R, Edge.G, Edge.B, 0.16f) : FLinearColor(1.f, 1.f, 1.f, 0.03f), 18.f,
			bOn ? Edge : FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
		FilterLabels[Index]->SetColorAndOpacity(FSlateColor(bOn ? FLinearColor::White : Soft));
	}

	// The lines: a stripe of the kind's colour, the kind, the title and the progress (rebuilt only on a change).
	List->ClearChildren();
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FPTJournalLine& Line = Lines[Index];
		const FPTQuestDef* Quest = GetDefault<UPTQuestSettings>()->Find(Line.Id);
		const FLinearColor Color = KindColor(Line.Kind);
		const bool bChosen = Index == Selected;
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(ClearButton());
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Card->SetBrush(PTUIStyle::Round(bChosen ? FLinearColor(Color.R, Color.G, Color.B, 0.14f) : FLinearColor(1.f, 1.f, 1.f, 0.03f), 14.f,
			bChosen ? Color : FLinearColor(1.f, 1.f, 1.f, 0.07f), 1.f));
		Card->SetPadding(FMargin(0.f));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UBorder* Stripe = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Stripe->SetBrush(PTUIStyle::Round(Line.bDone ? PTUIStyle::HealthGreen() : Color, 3.f));
		USizeBox* StripeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		StripeBox->SetWidthOverride(6.f);
		StripeBox->AddChild(Stripe);
		if (UHorizontalBoxSlot* StripeSlot = Row->AddChildToHorizontalBox(StripeBox))
		{
			StripeSlot->SetVerticalAlignment(VAlign_Fill);
		}
		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		if (UHorizontalBoxSlot* TextsSlot = Row->AddChildToHorizontalBox(Texts))
		{
			TextsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TextsSlot->SetPadding(FMargin(14.f, 10.f, 14.f, 10.f));
		}
		UTextBlock* Kind = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Kind->SetText((Line.bDone ? FText::Format(UiText(TEXT("Journal.KindDone")), KindText(Line.Kind)) : KindText(Line.Kind)).ToUpper());
		Kind->SetColorAndOpacity(FSlateColor(Line.bDone ? PTUIStyle::HealthGreen() : Color));
		PTUIStyle::SetFont(Kind, EPTFont::Mono, 7, TEXT("Bold"));
		Texts->AddChildToVerticalBox(Kind);
		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Title->SetText(Quest ? QuestText(Quest->TitleKey()) : FText::FromName(Line.Id));
		Title->SetColorAndOpacity(FSlateColor(Line.bDone ? Soft : White));
		PTUIStyle::SetFont(Title, EPTFont::Text, 12, TEXT("SemiBold"));
		Texts->AddChildToVerticalBox(Title);
		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		Bar->SetPercent(static_cast<float>(Line.Count) / static_cast<float>(Line.Needed));
		Bar->SetFillColorAndOpacity(Line.bDone ? PTUIStyle::HealthGreen() : Color);
		FProgressBarStyle BarStyle = Bar->GetWidgetStyle();
		BarStyle.BackgroundImage = PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.12f), 3.f);
		BarStyle.FillImage = PTUIStyle::Round(FLinearColor::White, 3.f);
		Bar->SetWidgetStyle(BarStyle);
		USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		BarBox->SetHeightOverride(6.f);
		BarBox->AddChild(Bar);
		if (UVerticalBoxSlot* BarSlot = Texts->AddChildToVerticalBox(BarBox))
		{
			BarSlot->SetPadding(FMargin(0.f, 7.f, 0.f, 0.f));
		}
		Card->SetContent(Row);
		if (UButtonSlot* CardPlacement = Cast<UButtonSlot>(Button->SetContent(Card)))
		{
			CardPlacement->SetHorizontalAlignment(HAlign_Fill);
			CardPlacement->SetPadding(FMargin(0.f));
		}
		if (UVerticalBoxSlot* CardSlot = List->AddChildToVerticalBox(Button))
		{
			CardSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
			CardSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}
	if (Lines.IsEmpty())
	{
		UTextBlock* None = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		None->SetText(UiText(TEXT("Journal.Empty")));
		None->SetColorAndOpacity(FSlateColor(PTUIStyle::Label()));
		PTUIStyle::SetFont(None, EPTFont::Text, 11);
		List->AddChildToVerticalBox(None);
	}
	ShowDetail(Lines.IsValidIndex(Selected) ? &Lines[Selected] : nullptr);
}

void UPTQuestJournalWidget::ShowDetail(const FPTJournalLine* Line)
{
	using namespace PTQuestJournalPrivate;
	const FPTQuestDef* Quest = Line ? GetDefault<UPTQuestSettings>()->Find(Line->Id) : nullptr;
	if (!Quest)
	{
		DetailMeta->SetText(FText::GetEmpty());
		DetailTitle->SetText(FText::GetEmpty());
		DetailGoal->SetText(FText::GetEmpty());
		DetailProgress->SetText(FText::GetEmpty());
		DetailRewards->SetText(UiText(TEXT("Journal.NoReward")));
		return;
	}
	DetailMeta->SetText(FText::Format(UiText(TEXT("Journal.Meta")), KindText(Line->Kind),
		UiText(Line->bDone ? TEXT("Journal.State.Done") : TEXT("Journal.State.Open"))).ToUpper());
	DetailMeta->SetColorAndOpacity(FSlateColor(Line->bDone ? PTUIStyle::HealthGreen() : KindColor(Line->Kind)));
	DetailTitle->SetText(QuestText(Quest->TitleKey()));
	DetailGoal->SetText(QuestText(Quest->GoalKey()));
	DetailProgress->SetText(FText::Format(UiText(TEXT("Journal.Progress")), FText::AsNumber(Line->Count), FText::AsNumber(Line->Needed)));

	TArray<FText> Rewards;
	if (Quest->RewardXp > 0)
	{
		Rewards.Add(FText::Format(UiText(TEXT("Journal.Reward.Xp")), FText::AsNumber(Quest->RewardXp)));
	}
	if (Quest->RewardMoney > 0)
	{
		Rewards.Add(FText::Format(UiText(TEXT("Journal.Reward.Money")), FText::AsNumber(Quest->RewardMoney)));
	}
	const UPTItemSubsystem* Items = Quest->RewardItemId > 0 && Quest->RewardItemCount > 0 ? UPTItemSubsystem::Get(this) : nullptr;
	if (const FPTItemDefinition* Item = Items ? Items->FindItem(Quest->RewardItemId) : nullptr)
	{
		Rewards.Add(FText::Format(UiText(TEXT("Journal.Reward.Item")), FText::AsNumber(Quest->RewardItemCount), Item->GetDisplayName()));
	}
	DetailRewards->SetText(Rewards.IsEmpty() ? UiText(TEXT("Journal.NoReward")) : FText::Join(FText::FromString(TEXT("\n")), Rewards));
}
