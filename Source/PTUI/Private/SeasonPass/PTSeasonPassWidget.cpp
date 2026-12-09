// Copyright TamerOnline. All Rights Reserved.

#include "SeasonPass/PTSeasonPassWidget.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTItemCatalog.h"
#include "Creatures/PTCreatureArt.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace PTPassUI
{
	constexpr int32 PageSize = 8;

	FText Ui(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}
}

UTextBlock* UPTSeasonPassWidget::Text(const FText& Value, int32 Size)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
	Label->SetText(Value);
	Label->SetColorAndOpacity(PTUIStyle::Label());
	Label->SetAutoWrapText(true);
	PTUIStyle::SetFont(Label, EPTFont::Text, Size);
	return Label;
}

UPTIndexedButton* UPTSeasonPassWidget::Button(const FText& Value, int32 Index)
{
	UPTIndexedButton* Result = WidgetTree->ConstructWidget<UPTIndexedButton>();
	Result->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::Click));
	FButtonStyle Style;
	Style.SetNormal(PTUIStyle::Round(PTUIStyle::Hex(20, 28, 54), 10.f));
	Style.SetHovered(PTUIStyle::Round(PTUIStyle::Gold(0.22f), 10.f, PTUIStyle::Gold(), 1.f));
	Style.SetPressed(PTUIStyle::Round(PTUIStyle::Gold(0.3f), 10.f));
	Style.SetDisabled(PTUIStyle::Round(PTUIStyle::Hex(20, 28, 54, 0.5f), 10.f));
	Style.SetNormalPadding(FMargin(12.f, 8.f));
	Style.SetPressedPadding(FMargin(12.f, 9.f, 12.f, 7.f));
	Result->SetStyle(Style);
	UTextBlock* Label = Text(Value, 12);
	Label->SetColorAndOpacity(PTUIStyle::Gold());
	Result->SetContent(Label);
	return Result;
}

void UPTSeasonPassWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	using namespace PTPassUI;
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Root;
	UBorder* Back = WidgetTree->ConstructWidget<UBorder>();
	Back->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(9, 14, 30, 0.99f), 0.f));
	Back->SetPadding(FMargin(38.f, 24.f));
	UOverlaySlot* Placement = Root->AddChildToOverlay(Back);
	Placement->SetHorizontalAlignment(HAlign_Fill);
	Placement->SetVerticalAlignment(VAlign_Fill);
	UVerticalBox* Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Back->SetContent(Body);
	Body->AddChildToVerticalBox(Button(Ui(TEXT("Pass.Close")), 100));
	Heading = Text(Ui(TEXT("Pass.Title")), 30);
	PTUIStyle::SetFont(Heading, EPTFont::Display, 36, TEXT("Bold"));
	Heading->SetColorAndOpacity(PTUIStyle::Gold());
	Body->AddChildToVerticalBox(Heading);
	Body->AddChildToVerticalBox(Text(Ui(TEXT("Pass.Description")), 13));
	Status = Text(FText::GetEmpty(), 14);
	Body->AddChildToVerticalBox(Status)->SetPadding(FMargin(0.f, 20.f));
	Progress = WidgetTree->ConstructWidget<UProgressBar>();
	Progress->SetFillColorAndOpacity(PTUIStyle::Gold());
	FProgressBarStyle BarStyle = Progress->GetWidgetStyle();
	BarStyle.BackgroundImage = PTUIStyle::Round(PTUIStyle::Cyan(0.12f), 4.f);
	BarStyle.FillImage = PTUIStyle::Round(FLinearColor::White, 4.f);
	Progress->SetWidgetStyle(BarStyle);
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>();
	BarSize->SetHeightOverride(10.f);
	BarSize->SetContent(Progress);
	Body->AddChildToVerticalBox(BarSize)->SetPadding(FMargin(0.f, 0.f, 0.f, 22.f));
	Body->AddChildToVerticalBox(Text(Ui(TEXT("Pass.Free")), 18));
	UHorizontalBox* Free = WidgetTree->ConstructWidget<UHorizontalBox>();
	Body->AddChildToVerticalBox(Free);
	for (int32 I = 0; I < PageSize; ++I)
	{
		UPTIndexedButton* Select = Button(FText::GetEmpty(), I);
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
		Card->SetPadding(FMargin(10.f, 18.f));
		Cards.Add(Card);
		UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
		Icon->SetDesiredSizeOverride(FVector2D(40.f, 40.f));
		Lines->AddChildToVerticalBox(Icon)->SetHorizontalAlignment(HAlign_Center);
		Icons.Add(Icon);
		UTextBlock* Reward = Text(FText::GetEmpty(), 12);
		UTextBlock* State = Text(FText::GetEmpty(), 10);
		Rewards.Add(Reward);
		States.Add(State);
		Lines->AddChildToVerticalBox(Reward);
		Lines->AddChildToVerticalBox(State)->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
		Card->SetContent(Lines);
		Select->SetContent(Card);
		UHorizontalBoxSlot* CellPlacement = Free->AddChildToHorizontalBox(Select);
		CellPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CellPlacement->SetPadding(FMargin(3.f));
	}
	Body->AddChildToVerticalBox(Text(Ui(TEXT("Pass.Premium")), 18))->SetPadding(FMargin(0.f, 22.f, 0.f, 8.f));
	UHorizontalBox* Premium = WidgetTree->ConstructWidget<UHorizontalBox>();
	Body->AddChildToVerticalBox(Premium);
	for (int32 I = 0; I < PageSize; ++I)
	{
		UBorder* Locked = WidgetTree->ConstructWidget<UBorder>();
		Locked->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(0.08f), 12.f, PTUIStyle::Gold(0.3f), 1.f));
		Locked->SetPadding(FMargin(10.f, 28.f));
		Locked->SetContent(Text(Ui(TEXT("Pass.Locked")), 12));
		UHorizontalBoxSlot* CellPlacement = Premium->AddChildToHorizontalBox(Locked);
		CellPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CellPlacement->SetPadding(FMargin(3.f));
	}
	Body->AddChildToVerticalBox(Text(Ui(TEXT("Pass.Standby")), 13))->SetPadding(FMargin(0.f, 12.f));
	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>();
	Body->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0.f, 16.f));
	Actions->AddChildToHorizontalBox(Button(Ui(TEXT("Pass.Previous")), 101));
	Actions->AddChildToHorizontalBox(Button(Ui(TEXT("Pass.Next")), 102));
	ClaimButton = Button(Ui(TEXT("Pass.Claim")), 103);
	Actions->AddChildToHorizontalBox(ClaimButton)->SetPadding(FMargin(18.f, 0.f));
	Body->AddChildToVerticalBox(Text(Ui(TEXT("Pass.Controls")), 11));
}

void UPTSeasonPassWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		OpenHandle = Owner->OnSeasonPass.AddUObject(this, &ThisClass::Toggle);
		CloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::ClosePanel);
	}
	if (!bLayered)
	{
		bLayered = true;
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			RemoveFromParent();
			AddToViewport(25);
		}));
	}
}

void UPTSeasonPassWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnSeasonPass.Remove(OpenHandle);
		Owner->OnPanelShouldClose.Remove(CloseHandle);
		Owner->PopUiList(this);
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
	}
	GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
	bOpen = false;
	Super::NativeDestruct();
}

void UPTSeasonPassWidget::Toggle()
{
	SetOpen(!bOpen);
}

void UPTSeasonPassWidget::ClosePanel(const UObject* Panel)
{
	if (Panel == this)
	{
		SetOpen(false);
	}
}

void UPTSeasonPassWidget::SetOpen(bool bValue)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || bOpen == bValue)
	{
		return;
	}
	bOpen = bValue;
	Owner->SetFullScreenUi(this, bOpen);
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { Click(FMath::Clamp(Selected + Delta, 0, 7)); };
		Handler.Side = Handler.Move;
		Handler.Page = [this](int32 Delta) { Click(Delta < 0 ? 101 : 102); };
		Handler.Activate = [this]() { ClaimSelected(); };
		Owner->PushUiList(this, MoveTemp(Handler));
		Refresh();
		GetWorld()->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, 0.5f, true);
	}
	else
	{
		Owner->PopUiList(this);
		Owner->NotifyPanelClosed(this);
		GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTSeasonPassWidget::Click(int32 Index)
{
	if (Index == 100)
	{
		SetOpen(false);
		return;
	}
	if (Index == 103)
	{
		ClaimSelected();
		return;
	}
	const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Find(SeasonId);
	if (Index == 101 || Index == 102)
	{
		const int32 Last = Season ? (Season->LevelXpThresholds.Num() - 1) / PTPassUI::PageSize : 0;
		Page = FMath::Clamp(Page + (Index == 101 ? -1 : 1), 0, FMath::Max(Last, 0));
		Selected = 0;
	}
	else
	{
		Selected = FMath::Clamp(Index, 0, PTPassUI::PageSize - 1);
	}
	Refresh();
}

void UPTSeasonPassWidget::ClaimSelected()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->ServerPassClaim(SeasonId, Page * PTPassUI::PageSize + Selected + 1);
	}
}

void UPTSeasonPassWidget::Refresh()
{
	using namespace PTPassUI;
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTSeasonPassComponent* Pass = PS ? PS->GetSeasonPass() : nullptr;
	const FDateTime Now = Pass ? Pass->NowUtc() : FDateTime::MinValue();
	const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Active(Now);
	const FName ActiveId = Season ? Season->SeasonId : NAME_None;
	if (SeasonId != ActiveId)
	{
		Page = 0;
		Selected = 0;
	}
	SeasonId = ActiveId;
	Heading->SetText(Season ? FText::FromStringTable(PTUIStringTables::UI, Season->NameKey) : Ui(TEXT("Pass.Title")));
	if (!Season || !Pass)
	{
		Status->SetText(Ui(TEXT("Pass.Inactive")));
		ClaimButton->SetIsEnabled(false);
		Progress->SetPercent(0.f);
		for (int32 I = 0; I < PageSize; ++I)
		{
			Rewards[I]->SetText(FText::GetEmpty());
			States[I]->SetText(Ui(TEXT("Pass.Locked")));
			Icons[I]->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}
	const int32 Xp = Pass->Xp(SeasonId);
	const int32 Level = PTSeasonPass::Level(*Season, Xp);
	const int32 Floor = Level > 0 ? Season->LevelXpThresholds[Level - 1] : 0;
	const int32 Next = Season->LevelXpThresholds.IsValidIndex(Level) ? Season->LevelXpThresholds[Level] : Floor;
	Progress->SetPercent(Next > Floor ? static_cast<float>(Xp - Floor) / (Next - Floor) : 1.f);
	Status->SetText(FText::Format(Ui(TEXT("Pass.Status")), FText::AsNumber(Level), FText::AsNumber(Xp),
		FText::AsNumber(Next), FText::AsNumber(FMath::Max(0, FMath::CeilToInt((Season->EndsAtUtc - Now).GetTotalHours())))));
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	for (int32 I = 0; I < PageSize; ++I)
	{
		const int32 N = Page * PageSize + I + 1;
		const FPTPassReward* Reward = Season->Rewards.FindByPredicate(
			[N](const FPTPassReward& R) { return R.Level == N; });
		const FPTItemDefinition* Item = Reward && Items ? Items->FindItem(Reward->ItemId) : nullptr;
		UTexture2D* Icon = Reward ? PTCreatureArt::GetItemIcon(Reward->ItemId) : nullptr;
		Icons[I]->SetBrushFromTexture(Icon);
		Icons[I]->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		Rewards[I]->SetText(FText::Format(Ui(TEXT("Pass.Reward")), FText::AsNumber(N),
			Item ? Item->GetDisplayName() : Ui(TEXT("Pass.Locked")), FText::AsNumber(Reward ? Reward->Count : 0)));
		const bool Ready = PTSeasonPass::CanClaim(*Season, Xp, N, Pass->Claimed(SeasonId, N), Now);
		States[I]->SetText(Ui(Pass->Claimed(SeasonId, N) ? TEXT("Pass.Claimed")
			: Ready ? TEXT("Pass.Ready") : TEXT("Pass.Locked")));
		Cards[I]->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(Ready ? 0.18f : 0.04f), 12.f,
			I == Selected ? PTUIStyle::Gold() : PTUIStyle::Cyan(0.2f), I == Selected ? 2.f : 1.f));
	}
	ClaimButton->SetIsEnabled(PTSeasonPass::CanClaim(*Season, Xp, Page * PageSize + Selected + 1,
		Pass->Claimed(SeasonId, Page * PageSize + Selected + 1), Now));
}
