// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureDepotWidget.h"
#include "Items/PTInventoryComponent.h"
#include "Combat/PTCombatSettings.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureDepot.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace PTCreatureDepotPrivate
{
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);

	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FButtonStyle ClearButton()
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(None).SetHovered(None).SetPressed(None).SetDisabled(None);
		Style.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
		return Style;
	}
}

FText UPTCreatureDepotWidget::CountLine(int32 Count, int32 Capacity)
{
	return FText::Format(PTCreatureDepotPrivate::Text(TEXT("CreatureDepot.Count")), FText::AsNumber(Count), FText::AsNumber(Capacity));
}

FText UPTCreatureDepotWidget::CardMetaLine(const FText& Species, int32 GrowthStep, bool bShiny)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Species"), Species);
	Args.Add(TEXT("Growth"), FText::AsNumber(GrowthStep));
	Args.Add(TEXT("Shiny"), bShiny ? PTCreatureDepotPrivate::Text(TEXT("CreatureDepot.Shiny")) : FText::GetEmpty());
	return FText::Format(PTCreatureDepotPrivate::Text(TEXT("CreatureDepot.CardMeta")), Args);
}

void UPTCreatureDepotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTCreatureDepotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToggleHandle = Owner->OnCreatureDepotToggle.AddUObject(this, &ThisClass::HandleDepotToggle);
		Owner->OnCreatureDepotOpen.AddWeakLambda(this, [this]() { SetOpen(true); });
		ResultHandle = Owner->OnCreatureMoveResult.AddUObject(this, &ThisClass::HandleMoveResult);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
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
	bPreview = FParse::Param(FCommandLine::Get(), TEXT("PTCreatureDepotPreview"));
	if (bPreview && GetWorld())
	{
		SetOpen(true);
		FTimerHandle ShotTimer;
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/CreatureDepot/0.png"), true, false);
		}), 6.f, false);
		FTimerHandle ExitTimer;
		GetWorld()->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), 9.f, false);
	}
}

void UPTCreatureDepotWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnCreatureDepotToggle.Remove(ToggleHandle);
		Owner->OnCreatureMoveResult.Remove(ResultHandle);
		Owner->OnPanelShouldClose.Remove(PanelCloseHandle);
		Owner->PopUiList(this);
		Owner->SetFullScreenUi(this, false);
		Owner->NotifyPanelClosed(this);
	}
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(RefreshTimer);
	Super::NativeDestruct();
}

void UPTCreatureDepotWidget::BuildLayout()
{
	using namespace PTCreatureDepotPrivate;
	if (!WidgetTree || WidgetTree->RootWidget) return;
	const auto MakeText = [this](const FText& Content, EPTFont Face, int32 Size, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Result = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Result->SetText(Content);
		Result->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Result, Face, Size, Weight);
		return Result;
	};
	const auto MakeBox = [this](float Width, float Height, UWidget* Content)
	{
		USizeBox* Result = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f) Result->SetWidthOverride(Width);
		if (Height > 0.f) Result->SetHeightOverride(Height);
		if (Content) Result->AddChild(Content);
		return Result;
	};
	const auto ConfigureCard = [this, &MakeText, &MakeBox](UPTIndexedButton* Button, UBorder*& OutFrame, UImage*& OutPicture, UTextBlock*& OutName, float Width, float Height)
	{
		Button->SetStyle(PTCreatureDepotPrivate::ClearButton());
		OutFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		OutFrame->SetPadding(FMargin(8.f));
		Button->SetContent(MakeBox(Width, Height, OutFrame));
		UVerticalBox* Inside = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		OutFrame->SetContent(Inside);
		OutPicture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		OutPicture->SetDesiredSizeOverride(FVector2D(48.f, 48.f));
		if (UVerticalBoxSlot* PicturePlacement = Inside->AddChildToVerticalBox(OutPicture)) PicturePlacement->SetHorizontalAlignment(HAlign_Center);
		OutName = MakeText(FText::GetEmpty(), EPTFont::Text, 9, PTCreatureDepotPrivate::White, TEXT("Bold"));
		OutName->SetJustification(ETextJustify::Center);
		if (UVerticalBoxSlot* NamePlacement = Inside->AddChildToVerticalBox(OutName)) NamePlacement->SetHorizontalAlignment(HAlign_Center);
	};

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Back->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.98f));
	if (UOverlaySlot* BackPlacement = Root->AddChildToOverlay(Back))
	{
		BackPlacement->SetHorizontalAlignment(HAlign_Fill);
		BackPlacement->SetVerticalAlignment(VAlign_Fill);
	}
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UOverlaySlot* PagePlacement = Root->AddChildToOverlay(Page))
	{
		PagePlacement->SetHorizontalAlignment(HAlign_Fill);
		PagePlacement->SetVerticalAlignment(VAlign_Fill);
		PagePlacement->SetPadding(FMargin(60.f, 44.f));
	}
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Page->AddChildToVerticalBox(Header);
	if (UHorizontalBoxSlot* TitlePlacement = Header->AddChildToHorizontalBox(MakeText(Text(TEXT("CreatureDepot.Title")).ToUpper(), EPTFont::Display, 40, White, TEXT("Bold"))))
	{
		TitlePlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	const auto AddHeaderButton = [this, Header, &MakeText](int32 Index, const TCHAR* Key)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(PTCreatureDepotPrivate::ClearButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 12.f, PTUIStyle::Cyan(0.35f), 1.f));
		Frame->SetPadding(FMargin(16.f, 9.f));
		Frame->SetContent(MakeText(PTCreatureDepotPrivate::Text(Key), EPTFont::Text, 11, PTCreatureDepotPrivate::Soft));
		Button->SetContent(Frame);
		if (UHorizontalBoxSlot* ButtonPlacement = Header->AddChildToHorizontalBox(Button)) ButtonPlacement->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	};
	AddHeaderButton(ItemsButtonIndex, TEXT("CreatureDepot.Items"));
	if (UHorizontalBoxSlot* ClosePlacement = Header->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, CloseButtonIndex,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked))))
	{
		ClosePlacement->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
		ClosePlacement->SetVerticalAlignment(VAlign_Center);
	}

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* BodyPlacement = Page->AddChildToVerticalBox(Body))
	{
		BodyPlacement->SetPadding(FMargin(0.f, 26.f, 0.f, 0.f));
		BodyPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	UVerticalBox* TeamColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* TeamPlacement = Body->AddChildToHorizontalBox(MakeBox(300.f, 0.f, TeamColumn))) TeamPlacement->SetPadding(FMargin(0.f, 0.f, 28.f, 0.f));
	TeamCountText = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, Soft, TEXT("Bold"));
	if (UVerticalBoxSlot* TeamCountPlacement = TeamColumn->AddChildToVerticalBox(TeamCountText)) TeamCountPlacement->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	for (int32 Index = 0; Index < GetDefault<UPTCreatureSettings>()->MaxTeamSize; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(TeamButtonBase + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		UBorder* Frame = nullptr;
		UImage* Picture = nullptr;
		UTextBlock* Name = nullptr;
		ConfigureCard(Button, Frame, Picture, Name, 290.f, 88.f);
		if (UVerticalBoxSlot* CardPlacement = TeamColumn->AddChildToVerticalBox(Button)) CardPlacement->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		TeamButtons.Add(Button);
		TeamFrames.Add(Frame);
		TeamPictures.Add(Picture);
		TeamNames.Add(Name);
	}

	UVerticalBox* DepotColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* DepotPlacement = Body->AddChildToHorizontalBox(DepotColumn))
	{
		DepotPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		DepotPlacement->SetPadding(FMargin(0.f, 0.f, 28.f, 0.f));
	}
	DepotCountText = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, Soft, TEXT("Bold"));
	if (UVerticalBoxSlot* DepotCountPlacement = DepotColumn->AddChildToVerticalBox(DepotCountText)) DepotCountPlacement->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	UScrollBox* DepotScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	if (UVerticalBoxSlot* ScrollPlacement = DepotColumn->AddChildToVerticalBox(DepotScroll)) ScrollPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
	Grid->SetSlotPadding(FMargin(5.f));
	DepotScroll->AddChild(Grid);
	for (int32 Index = 0; Index < GetDefault<UPTCreatureSettings>()->CreatureDepotSize; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(DepotButtonBase + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		UBorder* Frame = nullptr;
		UImage* Picture = nullptr;
		UTextBlock* Name = nullptr;
		ConfigureCard(Button, Frame, Picture, Name, 100.f, 104.f);
		if (UUniformGridSlot* CellPlacement = Grid->AddChildToUniformGrid(Button, Index / 6, Index % 6))
		{
			CellPlacement->SetHorizontalAlignment(HAlign_Fill);
			CellPlacement->SetVerticalAlignment(VAlign_Fill);
		}
		DepotButtons.Add(Button);
		DepotFrames.Add(Frame);
		DepotPictures.Add(Picture);
		DepotNames.Add(Name);
	}

	UBorder* CardPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	CardPanel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.92f), 22.f, PTUIStyle::Cyan(0.3f), 1.f));
	CardPanel->SetPadding(FMargin(22.f));
	if (UHorizontalBoxSlot* CardPlacement = Body->AddChildToHorizontalBox(MakeBox(340.f, 0.f, CardPanel))) CardPlacement->SetVerticalAlignment(VAlign_Fill);
	UVerticalBox* Card = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	CardPanel->SetContent(Card);
	CardDisc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	CardDisc->SetHorizontalAlignment(HAlign_Center);
	CardDisc->SetVerticalAlignment(VAlign_Center);
	CardPicture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	CardPicture->SetDesiredSizeOverride(FVector2D(120.f, 120.f));
	CardDisc->SetContent(CardPicture);
	if (UVerticalBoxSlot* DiscPlacement = Card->AddChildToVerticalBox(MakeBox(150.f, 150.f, CardDisc))) DiscPlacement->SetHorizontalAlignment(HAlign_Center);
	CardName = MakeText(FText::GetEmpty(), EPTFont::Display, 28, White, TEXT("Bold"));
	CardName->SetJustification(ETextJustify::Center);
	Card->AddChildToVerticalBox(CardName);
	CardMeta = MakeText(FText::GetEmpty(), EPTFont::Text, 10, Soft);
	CardMeta->SetJustification(ETextJustify::Center);
	CardMeta->SetAutoWrapText(true);
	Card->AddChildToVerticalBox(CardMeta);
	NoticeText = MakeText(FText::GetEmpty(), EPTFont::Text, 10, PTUIStyle::Danger());
	NoticeText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* NoticePlacement = Card->AddChildToVerticalBox(NoticeText)) NoticePlacement->SetPadding(FMargin(0.f, 14.f, 0.f, 0.f));
	MoveButton = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
	MoveButton->Setup(MoveButtonIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
	MoveButton->SetStyle(ClearButton());
	UBorder* MoveFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	MoveFrame->SetBrush(PTUIStyle::Round(PTUIStyle::Gold(), 12.f));
	MoveFrame->SetPadding(FMargin(16.f, 12.f));
	MoveButtonText = MakeText(FText::GetEmpty(), EPTFont::Text, 11, PTUIStyle::Hex(0x1d, 0x15, 0x00), TEXT("Bold"));
	MoveFrame->SetContent(MoveButtonText);
	MoveButton->SetContent(MoveFrame);
	if (UVerticalBoxSlot* MovePlacement = Card->AddChildToVerticalBox(MoveButton))
	{
		MovePlacement->SetVerticalAlignment(VAlign_Bottom);
		MovePlacement->SetPadding(FMargin(0.f, 24.f, 0.f, 0.f));
	}
	EvolveButton = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
	EvolveButton->Setup(EvolveButtonIndex, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
	EvolveButton->SetStyle(ClearButton());
	UBorder* EvolveFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	EvolveFrame->SetBrush(PTUIStyle::Round(PTUIStyle::Cyan(0.85f), 12.f));
	EvolveFrame->SetPadding(FMargin(16.f, 12.f));
	EvolveFrame->SetContent(MakeText(Text(TEXT("Creature.Evolve")), EPTFont::Text, 11, PTUIStyle::Hex(0x02, 0x1a, 0x22), TEXT("Bold")));
	EvolveButton->SetContent(EvolveFrame);
	if (UVerticalBoxSlot* EvolvePlacement = Card->AddChildToVerticalBox(EvolveButton))
	{
		EvolvePlacement->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	}
}

void UPTCreatureDepotWidget::HandleDepotToggle()
{
	// The depot point's access changed: walking away closes this screen. A creature computer opens it by itself; the
	// item depot's guard opens the bag instead (the owner, 18/10).
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (bPreview || !Owner || !Owner->IsDepotOpen())
	{
		SetOpen(bPreview);
	}
	else if (Owner->IsCreatureDepot())
	{
		SetOpen(true);
	}
}

void UPTCreatureDepotWidget::SetOpen(bool bInOpen)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!Owner || !World || bOpen == bInOpen || (bInOpen && !bPreview && !Owner->IsDepotOpen())) return;
	bOpen = bInOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Owner->SetFullScreenUi(this, bOpen);
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Full"));
		Highlight = 0;
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { MoveHighlight(Delta); };
		Handler.Side = [this](int32 Delta) { MoveHighlight(Delta); };
		Handler.Activate = [this]() { HandleClicked(Highlight); };
		Owner->PushUiList(this, MoveTemp(Handler));
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, 0.3f, true, 0.f);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTCreatureDepotWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		SetOpen(false);
	}
}

bool UPTCreatureDepotWidget::FindSelected(FPTCreatureInstance& OutRecord, bool& bOutFromTeam) const
{
	const APTPlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<APTPlayerState>() : nullptr;
	const TArray<FPTCreatureInstance> Team = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>();
	const TArray<FPTCreatureInstance> Depot = PS && PS->GetCreatureDepot() ? PS->GetCreatureDepot()->GetRecords() : TArray<FPTCreatureInstance>();
	const FPTCreatureInstance* Found = SelectedId.IsValid() ? Team.FindByPredicate([this](const FPTCreatureInstance& Record) { return Record.InstanceId == SelectedId; }) : nullptr;
	bOutFromTeam = Found != nullptr;
	if (!Found)
	{
		Found = SelectedId.IsValid() ? Depot.FindByPredicate([this](const FPTCreatureInstance& Record) { return Record.InstanceId == SelectedId; }) : nullptr;
		bOutFromTeam = false;
	}
	if (!Found && Team.Num() > 0)
	{
		Found = &Team[0];
		bOutFromTeam = true;
	}
	if (!Found && Depot.Num() > 0) Found = &Depot[0];
	if (Found) OutRecord = *Found;
	return Found != nullptr;
}

void UPTCreatureDepotWidget::Refresh()
{
	using namespace PTCreatureDepotPrivate;
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTCreatureTeamComponent* TeamComponent = PS ? PS->GetCreatureTeam() : nullptr;
	const UPTCreatureTeamComponent* DepotComponent = PS ? PS->GetCreatureDepot() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!Owner || !PS || !TeamComponent || !DepotComponent || !Catalog) return;
	if (!bPreview && !Owner->IsDepotOpen())
	{
		SetOpen(false);
		return;
	}
	const TArray<FPTCreatureInstance> Team = TeamComponent->GetRecords();
	const TArray<FPTCreatureInstance> Depot = DepotComponent->GetRecords();
	TeamCountText->SetText(CountLine(Team.Num(), TeamComponent->GetCapacity()));
	DepotCountText->SetText(CountLine(Depot.Num(), DepotComponent->GetCapacity()));
	TArray<int32> Missing;
	for (const FPTCreatureInstance& Record : Team) if (!Catalog->FindLoadedSpecies(Record.SpeciesId)) Missing.AddUnique(Record.SpeciesId);
	for (const FPTCreatureInstance& Record : Depot) if (!Catalog->FindLoadedSpecies(Record.SpeciesId)) Missing.AddUnique(Record.SpeciesId);
	if (Missing.Num() > 0)
	{
		SpeciesHandle = Catalog->RequestSpecies(Missing, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
		{
			if (ThisClass* Self = WeakThis.Get(); Self && Self->bOpen) Self->Refresh();
		});
	}
	const auto PaintCard = [Catalog, this](const FPTCreatureInstance& Record, UBorder* Frame, UImage* Picture, UTextBlock* Name, bool bSelected)
	{
		const UPTSpeciesData* Species = Catalog->FindLoadedSpecies(Record.SpeciesId);
		const FGameplayTag FirstType = Species && !Species->Types.IsEmpty() ? Species->Types.First() : FGameplayTag();
		const FColor* TypeColor = GetDefault<UPTCombatSettings>()->TypeColors.Find(FirstType);
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 16.f, bSelected ? PTUIStyle::Gold() : PTUIStyle::Cyan(0.16f), bSelected ? 2.f : 1.f));
		Name->SetText(!Record.Nickname.IsEmpty() ? FText::FromString(Record.Nickname) : Species ? Species->GetDisplayName() : PTCreatureDepotPrivate::Text(TEXT("Capture.Creature")));
		UTexture2D* Icon = PTCreatureArt::Get(Record.SpeciesId, Species, EPTCreatureArt::Icon);
		if (Icon) Picture->SetBrushFromTexture(Icon, false);
		Picture->SetColorAndOpacity(TypeColor ? FLinearColor::White : PTUIStyle::Label());
		Picture->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	};
	for (int32 Index = 0; Index < TeamButtons.Num(); ++Index)
	{
		const bool bShown = Team.IsValidIndex(Index);
		TeamButtons[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShown) PaintCard(Team[Index], TeamFrames[Index], TeamPictures[Index], TeamNames[Index], Team[Index].InstanceId == SelectedId);
	}
	for (int32 Index = 0; Index < DepotButtons.Num(); ++Index)
	{
		const bool bFilled = Depot.IsValidIndex(Index);
		DepotPictures[Index]->SetVisibility(ESlateVisibility::Collapsed);
		DepotNames[Index]->SetText(FText::GetEmpty());
		DepotFrames[Index]->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.025f), 16.f, FLinearColor(1.f, 1.f, 1.f, 0.08f), 1.f));
		DepotButtons[Index]->SetIsEnabled(bFilled);
		if (bFilled) PaintCard(Depot[Index], DepotFrames[Index], DepotPictures[Index], DepotNames[Index], Depot[Index].InstanceId == SelectedId);
	}
	FPTCreatureInstance Selected;
	if (!FindSelected(Selected, bSelectedFromTeam))
	{
		CardName->SetText(Text(TEXT("CreatureDepot.Empty")));
		CardMeta->SetText(FText::GetEmpty());
		MoveButton->SetIsEnabled(false);
		return;
	}
	SelectedId = Selected.InstanceId;
	const UPTSpeciesData* Species = Catalog->FindLoadedSpecies(Selected.SpeciesId);
	CardName->SetText(!Selected.Nickname.IsEmpty() ? FText::FromString(Selected.Nickname).ToUpper() : Species ? Species->GetDisplayName().ToUpper() : Text(TEXT("Capture.Creature")));
	CardMeta->SetText(CardMetaLine(Species ? Species->GetDisplayName() : Text(TEXT("Capture.Creature")), Selected.GrowthStep, Selected.bShiny));
	const FGameplayTag FirstType = Species && !Species->Types.IsEmpty() ? Species->Types.First() : FGameplayTag();
	const FColor* TypeColor = GetDefault<UPTCombatSettings>()->TypeColors.Find(FirstType);
	CardDisc->SetBrush(PTUIStyle::Round(TypeColor ? FLinearColor::FromSRGBColor(*TypeColor) : PTUIStyle::Label(), 75.f));
	UTexture2D* Portrait = PTCreatureArt::Get(Selected.SpeciesId, Species, EPTCreatureArt::Portrait);
	if (Portrait) CardPicture->SetBrushFromTexture(Portrait, false);
	CardPicture->SetVisibility(Portrait ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	MoveButtonText->SetText(Text(bSelectedFromTeam ? TEXT("CreatureDepot.Store") : TEXT("CreatureDepot.Withdraw")));
	MoveButton->SetIsEnabled(true);
	// Evolve: shown when the species has an evolution; the stone it needs is looked for in the bag (the server checks
	// level, growth and the item, and answers with a notice).
	EvolveItemId.Invalidate();
	const FPTEvolution* Evolution = Species && Species->Evolutions.Num() > 0 ? &Species->Evolutions[0] : nullptr;
	if (Evolution && Evolution->RequiredItemId > 0)
	{
		const APTPlayerState* Holder = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<APTPlayerState>() : nullptr;
		const UPTInventoryComponent* Bag = Holder ? Holder->GetInventory() : nullptr;
		for (const FPTItemInstance& Item : Bag ? Bag->GetItems() : TArray<FPTItemInstance>())
		{
			if (Item.ItemId == Evolution->RequiredItemId && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
			{
				EvolveItemId = Item.InstanceId;
				break;
			}
		}
	}
	EvolveButton->SetVisibility(Evolution ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	EvolveButton->SetIsEnabled(Evolution && (Evolution->RequiredItemId == 0 || EvolveItemId.IsValid()));
	PaintHighlight();
}

void UPTCreatureDepotWidget::HandleClicked(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const TArray<FPTCreatureInstance> Team = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>();
	const TArray<FPTCreatureInstance> Depot = PS && PS->GetCreatureDepot() ? PS->GetCreatureDepot()->GetRecords() : TArray<FPTCreatureInstance>();
	if (!Owner || !bOpen) return;
	if (Index >= TeamButtonBase && Index < TeamButtonBase + TeamButtons.Num())
	{
		const int32 RecordIndex = Index - TeamButtonBase;
		if (Team.IsValidIndex(RecordIndex))
		{
			SelectedId = Team[RecordIndex].InstanceId;
			bSelectedFromTeam = true;
			Highlight = Index;
		}
	}
	else if (Index >= DepotButtonBase && Index < DepotButtonBase + DepotButtons.Num())
	{
		const int32 RecordIndex = Index - DepotButtonBase;
		if (Depot.IsValidIndex(RecordIndex))
		{
			SelectedId = Depot[RecordIndex].InstanceId;
			bSelectedFromTeam = false;
			Highlight = Index;
		}
	}
	else if (Index == MoveButtonIndex && SelectedId.IsValid()) Owner->RequestMoveCreature(SelectedId, bSelectedFromTeam);
	else if (Index == EvolveButtonIndex && SelectedId.IsValid() && EvolveButton->GetIsEnabled()) Owner->RequestEvolve(EvolveItemId, SelectedId);
	else if (Index == ItemsButtonIndex)
	{
		SetOpen(false);
		Owner->OnBagToggle.Broadcast();
		return;
	}
	else if (Index == CloseButtonIndex)
	{
		SetOpen(false);
		return;
	}
	Refresh();
}

void UPTCreatureDepotWidget::MoveHighlight(int32 Delta)
{
	const APTPlayerState* PS = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<APTPlayerState>() : nullptr;
	const int32 TeamCount = PS && PS->GetCreatureTeam() ? PS->GetCreatureTeam()->Num() : 0;
	const int32 DepotCount = PS && PS->GetCreatureDepot() ? PS->GetCreatureDepot()->Num() : 0;
	TArray<int32> Targets;
	for (int32 Index = 0; Index < TeamCount; ++Index) Targets.Add(TeamButtonBase + Index);
	for (int32 Index = 0; Index < DepotCount; ++Index) Targets.Add(DepotButtonBase + Index);
	Targets.Add(MoveButtonIndex);
	if (EvolveButton && EvolveButton->IsVisible()) Targets.Add(EvolveButtonIndex);
	Targets.Add(ItemsButtonIndex);
	Targets.Add(CloseButtonIndex);
	const int32 Current = FMath::Max(Targets.IndexOfByKey(Highlight), 0);
	if (Targets.Num() > 0) Highlight = Targets[((Current + Delta) % Targets.Num() + Targets.Num()) % Targets.Num()];
	PaintHighlight();
}

void UPTCreatureDepotWidget::HandleMoveResult(EPTCreatureMoveResult Result, int32 /*SpeciesId*/)
{
	if (NoticeText)
	{
		const FString Key = FString::Printf(TEXT("CreatureMove.%s"), *StaticEnum<EPTCreatureMoveResult>()->GetNameStringByValue(static_cast<int64>(Result)));
		NoticeText->SetText(Result == EPTCreatureMoveResult::Ok ? FText::GetEmpty() : FText::FromStringTable(PTUIStringTables::UI, Key));
	}
	if (bOpen) Refresh();
}

void UPTCreatureDepotWidget::PaintHighlight()
{
	for (int32 Index = 0; Index < TeamFrames.Num(); ++Index) TeamFrames[Index]->SetRenderOpacity(Highlight == TeamButtonBase + Index ? 1.f : 0.86f);
	for (int32 Index = 0; Index < DepotFrames.Num(); ++Index) DepotFrames[Index]->SetRenderOpacity(Highlight == DepotButtonBase + Index ? 1.f : 0.86f);
}
