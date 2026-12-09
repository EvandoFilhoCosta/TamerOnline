// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTMovesWidget.h"
#include "Common/PTIndexedButton.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTCreatureTypes.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Combat/PTCombatSettings.h"
#include "Creatures/PTEvolution.h"
#include "Creatures/PTSpeciesData.h"
#include "Engine/AssetManager.h"
#include "Engine/Texture2D.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/StreamableManager.h"
#include "TimerManager.h"

namespace PTMovesPrivate
{
	FText Text(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FPTMovesRow ActionRow(const TCHAR* Key, EPTMovesRowAction Action, int32 MoveId, int32 Slot = INDEX_NONE)
	{
		FPTMovesRow Row;
		Row.Label = Text(Key);
		Row.Action = Action;
		Row.MoveId = MoveId;
		Row.Slot = Slot;
		Row.bSelected = true;
		return Row;
	}
}

TArray<FPTMovesRow> UPTMovesWidget::BuildRows(const FPTCreatureInstance& Record, TConstArrayView<FPTSpeciesMove> KnownMoves, int32 TrainerLevel, int32 SelectedMoveId,
	bool bSeveralCreatures, const UPTMoveUpgradeSettings& Settings, TFunctionRef<FText(int32)> MoveName)
{
	using namespace PTMovesPrivate;
	TArray<FPTMovesRow> Rows;
	const int32 BasicMove = Settings.bFirstSlotFixed ? Record.EquippedMoves[0] : 0;
	for (const FPTSpeciesMove& Known : KnownMoves)
	{
		const int32 MoveId = Known.MoveId;
		const int32 Level = PTMoveUpgrades::GetLevel(Record, MoveId);
		int32 InSlot = INDEX_NONE;
		for (int32 Slot = 0; Slot < UPTMoveUpgradeSettings::NumEquippedSlots(); ++Slot)
		{
			InSlot = Record.EquippedMoves[Slot] == MoveId ? Slot : InSlot;
		}
		FPTMovesRow& Row = Rows.AddDefaulted_GetRef();
		Row.Action = EPTMovesRowAction::SelectMove;
		Row.MoveId = MoveId;
		Row.Slot = InSlot;
		Row.bSelected = MoveId == SelectedMoveId;
		Row.bLocked = TrainerLevel < Known.MinTrainerLevel;

		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), MoveName(MoveId));
		Args.Add(TEXT("Slot"), FText::AsNumber(InSlot + 1));
		Args.Add(TEXT("Upgrades"), FText::AsNumber(Level));
		Args.Add(TEXT("Level"), FText::AsNumber(Known.MinTrainerLevel));
		const TCHAR* Key = Row.bLocked && InSlot == INDEX_NONE ? TEXT("Moves.Locked") : InSlot != INDEX_NONE ? TEXT("Moves.Equipped") : TEXT("Moves.Known");
		FText Label = FText::Format(Text(Key), Args);
		if (Level > 0)
		{
			FFormatNamedArguments UpgradeArgs;
			UpgradeArgs.Add(TEXT("Line"), Label);
			UpgradeArgs.Add(TEXT("Upgrades"), FText::AsNumber(Level));
			Label = FText::Format(Text(TEXT("Moves.Upgraded")), UpgradeArgs);
		}
		Row.Label = Label;
		if (!Row.bSelected)
		{
			continue;
		}

		// The selected move's own lines.
		if (Level < Settings.MaxLevel)
		{
			if (PTMoveUpgrades::HasChoice(Level + 1, Settings))
			{
				Rows.Add(ActionRow(TEXT("Moves.UpgradeA"), EPTMovesRowAction::UpgradeA, MoveId));
				Rows.Add(ActionRow(TEXT("Moves.UpgradeB"), EPTMovesRowAction::UpgradeB, MoveId));
			}
			else
			{
				Rows.Add(ActionRow(TEXT("Moves.Upgrade"), EPTMovesRowAction::Upgrade, MoveId));
			}
		}
		if (Level > 0)
		{
			FPTMovesRow Refund = ActionRow(TEXT("Moves.Refund"), EPTMovesRowAction::Refund, MoveId);
			FFormatNamedArguments RefundArgs;
			RefundArgs.Add(TEXT("Cost"), FText::AsNumber(Settings.RefundCostPerLevel * Level));
			Refund.Label = FText::Format(Refund.Label, RefundArgs);
			Rows.Add(Refund);
		}
		// The bar: slot 1 is the basic attack and stays; its move doesn't go anywhere else.
		const bool bIsBasic = BasicMove != 0 && MoveId == BasicMove;
		const int32 FirstFreeSlot = Settings.bFirstSlotFixed && Record.EquippedMoves[0] != 0 ? 1 : 0;
		for (int32 Slot = FirstFreeSlot; !bIsBasic && !Row.bLocked && Slot < UPTMoveUpgradeSettings::NumEquippedSlots(); ++Slot)
		{
			if (Slot == InSlot)
			{
				continue;
			}
			FPTMovesRow Equip = ActionRow(TEXT("Moves.Equip"), EPTMovesRowAction::Equip, MoveId, Slot);
			FFormatNamedArguments EquipArgs;
			EquipArgs.Add(TEXT("Slot"), FText::AsNumber(Slot + 1));
			Equip.Label = FText::Format(Equip.Label, EquipArgs);
			Rows.Add(Equip);
		}
		if (!bIsBasic && InSlot != INDEX_NONE)
		{
			Rows.Add(ActionRow(TEXT("Moves.Unequip"), EPTMovesRowAction::Unequip, MoveId, InSlot));
		}
	}
	if (bSeveralCreatures)
	{
		FPTMovesRow Previous = ActionRow(TEXT("Moves.PreviousCreature"), EPTMovesRowAction::PreviousCreature, 0);
		FPTMovesRow Next = ActionRow(TEXT("Moves.NextCreature"), EPTMovesRowAction::NextCreature, 0);
		Previous.bSelected = Next.bSelected = false;
		Rows.Add(Previous);
		Rows.Add(Next);
	}
	return Rows;
}

FPTMovesRow UPTMovesWidget::MakeEvolveRow(int32 MinTrainerLevel, int32 TrainerLevel)
{
	const bool bLocked = TrainerLevel < MinTrainerLevel;
	FPTMovesRow Row = PTMovesPrivate::ActionRow(bLocked ? TEXT("Moves.EvolveLocked") : TEXT("Moves.Evolve"), bLocked ? EPTMovesRowAction::None : EPTMovesRowAction::Evolve, 0);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Level"), FText::AsNumber(MinTrainerLevel));
	Row.Label = FText::Format(Row.Label, Args);
	Row.bLocked = bLocked;
	Row.bSelected = false;
	return Row;
}

FPTMovesRow UPTMovesWidget::MakeGrowthRow(int32 Step, int32 MaxSteps, int32 Cost, int32 Have, const FText& CubeName)
{
	const bool bComplete = Step >= MaxSteps;
	FPTMovesRow Row = PTMovesPrivate::ActionRow(bComplete ? TEXT("Moves.GrowthComplete") : TEXT("Moves.Growth"),
		bComplete ? EPTMovesRowAction::None : EPTMovesRowAction::Grow, 0);
	FFormatNamedArguments Args;
	Args.Add(TEXT("Step"), FText::AsNumber(Step));
	Args.Add(TEXT("Max"), FText::AsNumber(MaxSteps));
	Args.Add(TEXT("Cost"), FText::AsNumber(Cost));
	Args.Add(TEXT("CubeName"), CubeName);
	Args.Add(TEXT("Have"), FText::AsNumber(Have));
	Row.Label = FText::Format(Row.Label, Args);
	Row.bSelected = false;
	return Row;
}

void UPTMovesWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTMovesWidget::BuildLayout()
{
	// A native widget gets an empty tree in Initialize(); fill it before it is first built into Slate.
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	Panel->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.85f));
	Panel->SetPadding(FMargin(12.f));
	if (UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Left);
		PanelSlot->SetVerticalAlignment(VAlign_Center);
		PanelSlot->SetPadding(ScreenPadding);
	}
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Panel->SetContent(Column);

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	FSlateFontInfo TitleFont = Title->GetFont();
	TitleFont.Size = 14;
	Title->SetFont(TitleFont);
	if (UHorizontalBoxSlot* TitlePlacement = Header->AddChildToHorizontalBox(Title))
	{
		TitlePlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TitlePlacement->SetVerticalAlignment(VAlign_Center);
	}
	Header->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, 0, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleCloseClicked)));
	Column->AddChildToVerticalBox(Header);

	for (int32 Index = 0; Index < MaxRows; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleRowClicked));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		FSlateFontInfo Font = Label->GetFont();
		Font.Size = 11;
		Label->SetFont(Font);
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Icon->SetDesiredSizeOverride(FVector2D(16.f, 16.f));
		Icon->SetVisibility(ESlateVisibility::Collapsed);
		if (UHorizontalBoxSlot* IconSlot = Line->AddChildToHorizontalBox(Icon))
		{
			IconSlot->SetPadding(FMargin(0.f, 0.f, 5.f, 0.f));
			IconSlot->SetVerticalAlignment(VAlign_Center);
		}
		Line->AddChildToHorizontalBox(Label);
		Button->SetContent(Line);
		RowIcons.Add(Icon);
		if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Button))
		{
			RowSlot->SetPadding(FMargin(0.f, 1.f));
		}
		RowButtons.Add(Button);
		RowLabels.Add(Label);
	}
}

void UPTMovesWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToggleHandle = Owner->OnMovesToggle.AddUObject(this, &ThisClass::Toggle);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
}

void UPTMovesWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnMovesToggle.Remove(ToggleHandle);
		Owner->OnPanelShouldClose.Remove(PanelCloseHandle);
		Owner->PopUiList(this);
		Owner->NotifyPanelClosed(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::NativeDestruct();
}

void UPTMovesWidget::Toggle()
{
	bOpen = !bOpen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	UWorld* World = GetWorld();
	if (!World || !Owner)
	{
		return;
	}
	if (bOpen)
	{
		Owner->NotifyPanelOpened(this, TEXT("Side"));
		// Each opening starts on the creature asked for (the creature screen's choice, even in its ball), else the
		// creature that is out, or the first.
		CreatureId = Owner->TakeMovesCreatureWanted();
		SelectedMoveId = 0;
		Highlight = 0;
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta) { MoveHighlight(Delta); };
		Handler.Side = [this](int32 Delta) { ChangeCreature(Delta); };
		Handler.Activate = [this]() { HandleRowClicked(Highlight); };
		Owner->PushUiList(this, MoveTemp(Handler));
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, RefreshInterval, true, 0.f);
	}
	else
	{
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTMovesWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		Toggle();
	}
}

void UPTMovesWidget::HandleCloseClicked(int32 Index)
{
	if (bOpen)
	{
		Toggle();
	}
}

bool UPTMovesWidget::FindCreature(FPTCreatureInstance& OutRecord, int32& OutCount) const
{
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	OutCount = Records.Num();
	const auto Has = [&Records, &OutRecord](const FGuid& Id)
	{
		const FPTCreatureInstance* Found = Id.IsValid() ? Records.FindByPredicate([&Id](const FPTCreatureInstance& Record) { return Record.InstanceId == Id; }) : nullptr;
		if (Found)
		{
			OutRecord = *Found;
		}
		return Found != nullptr;
	};
	if (Has(CreatureId) || Has(PS ? PS->GetActiveInstanceId() : FGuid()))
	{
		return true;
	}
	if (Records.Num() > 0)
	{
		OutRecord = Records[0];
		return true;
	}
	return false;
}

void UPTMovesWidget::Refresh()
{
	using namespace PTMovesPrivate;
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	Rows.Reset();
	FPTCreatureInstance Record;
	int32 Count = 0;
	if (!PS || !Catalog || !Title || !FindCreature(Record, Count))
	{
		if (Title)
		{
			Title->SetText(Text(TEXT("Moves.NoCreature")));
		}
	}
	else
	{
		CreatureId = Record.InstanceId;
		const UPTSpeciesData* Species = Catalog->FindLoadedSpecies(Record.SpeciesId);
		if (!Species)
		{
			// Names and the move list come with the species: ask once, and draw when it arrives.
			SpeciesHandle = Catalog->RequestSpecies({ static_cast<int32>(Record.SpeciesId) }, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
			{
				if (ThisClass* Self = WeakThis.Get(); Self && Self->bOpen)
				{
					Self->Refresh();
				}
			});
		}
		// What it knows: its species' list, then the moves it was taught (no lock on those).
		TArray<FPTSpeciesMove> Known = Species ? Species->Moves : TArray<FPTSpeciesMove>();
		for (const uint16 Taught : Record.TaughtMoves)
		{
			if (!Known.ContainsByPredicate([Taught](const FPTSpeciesMove& Move) { return Move.MoveId == Taught; }))
			{
				Known.AddDefaulted_GetRef().MoveId = Taught;
			}
		}
		TArray<int32> Missing;
		for (const FPTSpeciesMove& Move : Known)
		{
			if (!Catalog->FindLoadedMove(Move.MoveId))
			{
				Missing.Add(Move.MoveId);
			}
		}
		if (Missing.Num() > 0)
		{
			MovesHandle = Catalog->RequestMoves(Missing, [WeakThis = TWeakObjectPtr<ThisClass>(this)]()
			{
				if (ThisClass* Self = WeakThis.Get(); Self && Self->bOpen)
				{
					Self->Refresh();
				}
			});
		}
		const UPTMoveUpgradeSettings* Settings = GetDefault<UPTMoveUpgradeSettings>();
		Rows = BuildRows(Record, Known, PS->GetTrainerLevel(), SelectedMoveId, Count > 1, *Settings, [Catalog](int32 MoveId)
		{
			const UPTMoveData* Move = Catalog->FindLoadedMove(MoveId);
			return Move ? Move->GetDisplayName() : FText::AsNumber(MoveId);
		});
		if (Species)
		{
			const UPTGrowthSettings* Growth = GetDefault<UPTGrowthSettings>();
			const int32 Element = PTGrowth::ElementIndex(Species->Types, Growth->ElementOrder);
			const int32 Cost = PTGrowth::CostOfNextStep(Record.GrowthStep, *Growth);
			const int32 Tier = PTGrowth::BandOf(static_cast<int32>(Record.GrowthStep) + 1, Growth->StepsPerBand);
			const int32 CubeId = Element != INDEX_NONE ? PTGrowth::CubeItemId(Element, Tier, Growth->FirstCubeItemId) : 0;
			const UPTInventoryComponent* Inventory = PS->GetInventory();
			const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
			const FPTItemDefinition* Cube = Items ? Items->FindItem(CubeId) : nullptr;
			Rows.Insert(MakeGrowthRow(Record.GrowthStep, Growth->MaxSteps, Cost, Inventory ? Inventory->CountCarried(CubeId) : 0,
				Cube ? Cube->GetDisplayName() : FText::AsNumber(CubeId)), 0);
		}
		// An evolution by trainer level alone has no item to use from the bag: its line is here, before the creature lines.
		if (const FPTEvolution* ByLevel = Species ? PTEvolution::FindEvolution(*Species, 0) : nullptr)
		{
			Rows.Insert(MakeEvolveRow(ByLevel->MinTrainerLevel, PS->GetTrainerLevel()), Rows.Num() - (Count > 1 ? 2 : 0));
		}
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), !Record.Nickname.IsEmpty() ? FText::FromString(Record.Nickname) : Species ? Species->GetDisplayName() : Text(TEXT("Capture.Creature")));
		Args.Add(TEXT("Points"), FText::AsNumber(PTMoveUpgrades::AvailablePoints(Record, PS->GetTrainerLevel(), *Settings)));
		Title->SetText(FText::Format(Text(TEXT("Moves.Title")), Args));
	}

	Highlight = Rows.Num() > 0 ? FMath::Clamp(Highlight, 0, FMath::Min(Rows.Num(), RowButtons.Num()) - 1) : 0;
	for (int32 Index = 0; Index < RowButtons.Num(); ++Index)
	{
		const bool bShown = Rows.IsValidIndex(Index);
		RowButtons[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bShown)
		{
			continue;
		}
		const FPTMovesRow& Row = Rows[Index];
		RowLabels[Index]->SetText(Row.Label);
		// The type's icon on the line of a move (not on the move's own lines: upgrade, put in slot...).
		UPTCreatureDataSubsystem* MoveCatalog = UPTCreatureDataSubsystem::Get(this);
		const UPTMoveData* RowMove = Row.Action == EPTMovesRowAction::SelectMove && MoveCatalog ? MoveCatalog->FindLoadedMove(Row.MoveId) : nullptr;
		const TSoftObjectPtr<UTexture2D>* IconPath = RowMove ? GetDefault<UPTCombatSettings>()->TypeIcons.Find(RowMove->Type) : nullptr;
		UTexture2D* IconTexture = IconPath ? IconPath->Get() : nullptr;
		if (IconPath && !IconTexture && !IconsHandle.IsValid())
		{
			TArray<FSoftObjectPath> Icons;
			for (const TPair<FGameplayTag, TSoftObjectPtr<UTexture2D>>& Pair : GetDefault<UPTCombatSettings>()->TypeIcons)
			{
				Icons.Add(Pair.Value.ToSoftObjectPath());
			}
			IconsHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Icons); // shown on the next refresh
		}
		if (IconTexture && RowIcons[Index]->GetBrush().GetResourceObject() != IconTexture)
		{
			RowIcons[Index]->SetBrushFromTexture(IconTexture, /*bMatchSize*/ false);
		}
		RowIcons[Index]->SetVisibility(IconTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		RowLabels[Index]->SetColorAndOpacity(FSlateColor(Row.bLocked ? FLinearColor(0.5f, 0.5f, 0.5f) : Row.bSelected ? FLinearColor(1.f, 0.85f, 0.4f) : FLinearColor::White));
		// The gamepad's line is drawn brighter.
		RowButtons[Index]->SetBackgroundColor(Index == Highlight ? FLinearColor(0.3f, 0.3f, 0.1f, 0.95f) : FLinearColor(0.08f, 0.08f, 0.08f, 0.9f));
	}
}

void UPTMovesWidget::MoveHighlight(int32 Delta)
{
	const int32 Shown = FMath::Min(Rows.Num(), RowButtons.Num());
	if (Shown > 0)
	{
		Highlight = ((Highlight + Delta) % Shown + Shown) % Shown;
		Refresh();
	}
}

void UPTMovesWidget::ChangeCreature(int32 Delta)
{
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	const TArray<FPTCreatureInstance> Records = Team ? Team->GetRecords() : TArray<FPTCreatureInstance>();
	if (Records.Num() < 2)
	{
		return;
	}
	const int32 Current = Records.IndexOfByPredicate([this](const FPTCreatureInstance& Record) { return Record.InstanceId == CreatureId; });
	const int32 Next = ((FMath::Max(Current, 0) + Delta) % Records.Num() + Records.Num()) % Records.Num();
	CreatureId = Records[Next].InstanceId;
	SelectedMoveId = 0;
	Highlight = 0;
	Refresh();
}

void UPTMovesWidget::HandleRowClicked(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || !Rows.IsValidIndex(Index))
	{
		return;
	}
	const FPTMovesRow Row = Rows[Index];
	Highlight = Index;
	switch (Row.Action)
	{
	case EPTMovesRowAction::SelectMove:
		SelectedMoveId = SelectedMoveId == Row.MoveId ? 0 : Row.MoveId;
		break;
	case EPTMovesRowAction::Upgrade:
		Owner->RequestUpgradeMove(CreatureId, Row.MoveId);
		break;
	case EPTMovesRowAction::UpgradeA:
		Owner->RequestUpgradeMove(CreatureId, Row.MoveId, EPTMovePath::A);
		break;
	case EPTMovesRowAction::UpgradeB:
		Owner->RequestUpgradeMove(CreatureId, Row.MoveId, EPTMovePath::B);
		break;
	case EPTMovesRowAction::Refund:
		Owner->RequestRefundMove(CreatureId, Row.MoveId);
		break;
	case EPTMovesRowAction::Equip:
		Owner->RequestEquipMove(CreatureId, Row.Slot, Row.MoveId);
		break;
	case EPTMovesRowAction::Unequip:
		Owner->RequestEquipMove(CreatureId, Row.Slot, 0);
		break;
	case EPTMovesRowAction::Evolve:
		Owner->RequestEvolve(FGuid(), CreatureId);
		break;
	case EPTMovesRowAction::Grow:
		Owner->RequestGrowCreature(CreatureId);
		break;
	case EPTMovesRowAction::PreviousCreature:
		ChangeCreature(-1);
		return;
	case EPTMovesRowAction::NextCreature:
		ChangeCreature(1);
		return;
	default:
		break;
	}
	Refresh();
}
