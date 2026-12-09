// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTBagWidget.h"
#include "Social/PTSocial.h"
#include "Items/PTItemDragOperation.h"
#include "Blueprint/DragDropOperation.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTInventoryLogic.h"
#include "Items/PTItemCatalog.h"
#include "Misc/ConfigCacheIni.h"
#include "Items/PTWalletComponent.h"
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
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace PTBagPrivate
{
	constexpr int32 GridColumns = 10;
	constexpr int32 MaxGridCells = 48;
	constexpr int32 MaxFullGridCells = 120;
	constexpr int32 MaxDepotCells = 100;

	/** A place with nothing in it: not clickable; a locked one (still to be bought) wears an X. */
	void PaintPlace(UPTIndexedButton* Button, UBorder* Frame, UImage* Icon, UTextBlock* Initial, UTextBlock* Count, EPTBagCellState State, float Radius)
	{
		Button->SetVisibility(ESlateVisibility::HitTestInvisible);
		const bool bLocked = State == EPTBagCellState::Locked;
		Frame->SetBrush(PTUIStyle::Round(bLocked ? FLinearColor(0.f, 0.f, 0.f, 0.25f) : FLinearColor(1.f, 1.f, 1.f, 0.02f), Radius,
			bLocked ? FLinearColor(1.f, 1.f, 1.f, 0.06f) : FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
		Icon->SetVisibility(ESlateVisibility::Collapsed);
		Initial->SetText(bLocked ? FText::AsCultureInvariant(TEXT("X")) : FText::GetEmpty());
		Initial->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, bLocked ? 0.18f : 1.f)));
		Count->SetText(FText::GetEmpty());
	}
	constexpr int32 NumTabs = 11;
	constexpr int32 NumCardActions = 10;
	/** One more column of the side bag is this much wider (a 60 px cell and its gap). */
	constexpr float SideCellPitch = 66.f;
	const TCHAR* const TabKeys[NumTabs] = {
		TEXT("Bag.Tab.All"), TEXT("Bag.Tab.Consumables"), TEXT("Bag.Tab.Balls"), TEXT("Bag.Tab.Stones"), TEXT("Bag.Tab.TMs"),
		TEXT("Bag.Tab.Equipment"), TEXT("Bag.Tab.Materials"), TEXT("Bag.Tab.Furniture"), TEXT("Bag.Tab.Outfits"), TEXT("Bag.Tab.KeyItems"), TEXT("Bag.Tab.Backpacks")
	};

	FText UI(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	FText ItemLabel(const FPTItemInstance& Item, const FPTItemDefinition* Def)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), Def ? Def->GetDisplayName() : FText::AsNumber(Item.ItemId));
		Args.Add(TEXT("Count"), FText::AsNumber(Item.Count));
		const FText Label = FText::Format(UI(Def && !Def->IsStackable() ? TEXT("Bag.ItemSingle") : TEXT("Bag.Item")), Args);
		if (Item.Binding == EPTBinding::Free)
		{
			return Label;
		}
		// A bound item says so (F3): it can't be traded later.
		return FText::Format(UI(Item.Binding == EPTBinding::Character ? TEXT("Bag.BoundCharacter") : TEXT("Bag.BoundAccount")), Label);
	}

	FButtonStyle FlatButton()
	{
		FSlateBrush Empty;
		Empty.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(Empty);
		Style.SetHovered(Empty);
		Style.SetPressed(Empty);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	FLinearColor RarityColor(EPTItemRarity Rarity)
	{
		switch (Rarity)
		{
		case EPTItemRarity::Uncommon: return PTUIStyle::HealthGreen();
		case EPTItemRarity::Rare: return PTUIStyle::ManaBlue();
		case EPTItemRarity::Epic: return PTUIStyle::Hex(0xb5, 0x8c, 0xff);
		case EPTItemRarity::Legendary: return PTUIStyle::Hex(0xff, 0xb5, 0x47);
		default: return PTUIStyle::Hex(0xc9, 0xd1, 0xe0);
		}
	}

	void SetItemPicture(UImage* Image, UTexture2D* Texture, float Size)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Texture);
		Brush.ImageSize = FVector2D(Size, Size);
		Image->SetBrush(Brush);
		Image->SetDesiredSizeOverride(FVector2D(Size, Size));
	}

	const TCHAR* CategoryKey(EPTItemCategory Category)
	{
		return TabKeys[UPTBagWidget::CategoryTab(Category)];
	}

	const TCHAR* RarityKey(EPTItemRarity Rarity)
	{
		switch (Rarity)
		{
		case EPTItemRarity::Uncommon: return TEXT("Bag.Rarity.Uncommon");
		case EPTItemRarity::Rare: return TEXT("Bag.Rarity.Rare");
		case EPTItemRarity::Epic: return TEXT("Bag.Rarity.Epic");
		case EPTItemRarity::Legendary: return TEXT("Bag.Rarity.Legendary");
		default: return TEXT("Bag.Rarity.Common");
		}
	}
}

int32 UPTBagWidget::CategoryTab(EPTItemCategory Category)
{
	switch (Category)
	{
	case EPTItemCategory::Consumable: return 1;
	case EPTItemCategory::Ball: return 2;
	case EPTItemCategory::EvolutionStone: return 3;
	case EPTItemCategory::TM: return 4;
	case EPTItemCategory::Equipment: return 5;
	case EPTItemCategory::Material: return 6;
	case EPTItemCategory::Furniture: return 7;
	case EPTItemCategory::OutfitToken: return 8;
	case EPTItemCategory::KeyItem: return 9;
	case EPTItemCategory::Backpack: return 10;
	default: return 0;
	}
}

bool UPTBagWidget::ShowsInSmallCategory(EPTBagPane Pane, EPTItemCategory Category, int32 CategoryIndex)
{
	if (Pane == EPTBagPane::Depot)
	{
		return true;
	}
	return CategoryIndex == 0 || CategoryTab(Category) == CategoryIndex;
}

TArray<FPTBagRow> UPTBagWidget::PickPaneRows(const TArray<FPTBagRow>& InRows, const TArray<FPTItemInstance>& Items, EPTBagPane Pane)
{
	TArray<FPTBagRow> Picked;
	for (const FPTBagRow& Row : InRows)
	{
		const FPTItemInstance* Item = Row.InstanceId.IsValid() ? PTInventory::Find(Items, Row.InstanceId) : nullptr;
		const bool bCarried = Item && (Item->Location.Kind == EPTContainerKind::Bag || Item->Location.Kind == EPTContainerKind::Backpack);
		const bool bInPane = Pane == EPTBagPane::Bag ? bCarried : Pane == EPTBagPane::Depot && Item && Item->Location.Kind == EPTContainerKind::Depot;
		if (bInPane)
		{
			Picked.Add(Row);
		}
	}
	return Picked;
}

TArray<EPTBagCellAction> UPTBagWidget::BuildCellActions(bool bCanMove, bool bCanUse, bool bCanEvolve, bool bCanSplit, bool bCanDiscard, bool bIsBall, bool bIsMegaphone)
{
	TArray<EPTBagCellAction> Actions;
	if (bIsMegaphone)
	{
		Actions.Add(EPTBagCellAction::Announce);
	}
	if (bIsBall)
	{
		Actions.Add(EPTBagCellAction::Throw);
		Actions.Add(EPTBagCellAction::SelectBall);
	}
	if (bCanUse)
	{
		Actions.Add(EPTBagCellAction::Use);
		Actions.Add(EPTBagCellAction::Quick1);
		Actions.Add(EPTBagCellAction::Quick2);
		Actions.Add(EPTBagCellAction::Quick3);
	}
	if (bCanEvolve)
	{
		Actions.Add(EPTBagCellAction::Evolve);
	}
	if (bCanMove)
	{
		Actions.Add(EPTBagCellAction::Move);
	}
	if (bCanSplit)
	{
		Actions.Add(EPTBagCellAction::Split);
	}
	if (bCanDiscard)
	{
		Actions.Add(EPTBagCellAction::Discard);
	}
	return Actions;
}

EPTBagCellState UPTBagWidget::CellState(int32 Index, int32 NumItems, int32 Capacity, int32 MaxSlots, bool bAllPage)
{
	if (Index < NumItems)
	{
		return EPTBagCellState::Item;
	}
	if (!bAllPage)
	{
		return EPTBagCellState::Hidden;
	}
	if (Index < Capacity)
	{
		return EPTBagCellState::Empty;
	}
	return Index < FMath::Max(MaxSlots, Capacity) ? EPTBagCellState::Locked : EPTBagCellState::Hidden;
}

const FPTItemInstance* UPTBagWidget::FindMergeTarget(const TArray<FPTItemInstance>& Items, const FPTItemInstance& Item, int32 MaxStack)
{
	if (MaxStack <= 1)
	{
		return nullptr;
	}
	return Items.FindByPredicate([&Item, MaxStack](const FPTItemInstance& Other)
	{
		return Other.InstanceId != Item.InstanceId && Other.ItemId == Item.ItemId && Other.Binding == Item.Binding
			&& Other.Location.SameContainer(Item.Location) && Other.Count < MaxStack;
	});
}

int32 UPTBagWidget::FirstFreeSlot(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Of, const FPTInventoryRules& Rules)
{
	const int32 Capacity = PTInventory::GetCapacity(Items, Of, Rules);
	for (int32 Slot = 0; Slot < Capacity; ++Slot)
	{
		if (!PTInventory::FindAt(Items, FPTItemLocation(Of.Kind, Slot, Of.ParentId)))
		{
			return Slot;
		}
	}
	return INDEX_NONE;
}

int32 UPTBagWidget::CellAt(const TArray<TObjectPtr<UPTIndexedButton>>& Buttons, const FVector2D& ScreenPosition)
{
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		if (Buttons[Index] && Buttons[Index]->IsVisible() && Buttons[Index]->GetCachedGeometry().IsUnderLocation(ScreenPosition))
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

const TArray<FPTItemInstance>& UPTBagWidget::GetShownItems() const
{
	const UPTInventoryComponent* Inventory = GetInventory();
	return bPreview || !Inventory ? PreviewItems : Inventory->GetItems();
}

void UPTBagWidget::ShowMessage(const FText& Text)
{
	if (Message)
	{
		Message->SetText(Text);
		Message->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(MessageTimer, this, &ThisClass::ClearMessage, FMath::Max(MessageSeconds, 0.1f), false);
	}
}

int32 UPTBagWidget::SideColumnsAfterDrag(int32 StartColumns, float Pixels, float CellPitch)
{
	return FMath::Clamp(StartColumns + FMath::RoundToInt(Pixels / FMath::Max(CellPitch, 1.f)), 4, 8);
}

FReply UPTBagWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bResizing)
	{
		// The bag sits on the right: dragging the grip to the left widens it.
		const int32 Columns = SideColumnsAfterDrag(ResizeStartColumns, ResizeStartX - InMouseEvent.GetScreenSpacePosition().X, PTBagPrivate::SideCellPitch);
		if (Columns != SideColumns)
		{
			SideColumns = Columns;
			const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
			ApplyPresentation(Owner && Owner->IsItemDepotOpen());
			Refresh();
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UPTBagWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bResizing)
	{
		bResizing = false;
		GConfig->SetInt(TEXT("PTUI.Bag"), TEXT("SideColumns"), SideColumns, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UPTBagWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	DragCandidate.Invalidate();
	if (bOpen && !bFullScreen && ResizeGrip && ResizeGrip->IsVisible() && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton
		&& ResizeGrip->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
	{
		bResizing = true;
		ResizeStartX = InMouseEvent.GetScreenSpacePosition().X;
		ResizeStartColumns = SideColumns;
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	if (bOpen && !bPreview && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && !InMouseEvent.IsTouchEvent())
	{
		const FVector2D Where = InMouseEvent.GetScreenSpacePosition();
		const int32 BagCell = CellAt(bFullScreen ? FullCellButtons : CellButtons, Where);
		const int32 DepotCell = CellAt(DepotCellButtons, Where);
		if (GridInstances.IsValidIndex(BagCell))
		{
			DragCandidate = GridInstances[BagCell];
			bDragCandidateFromDepot = false;
		}
		else if (DepotGridInstances.IsValidIndex(DepotCell))
		{
			DragCandidate = DepotGridInstances[DepotCell];
			bDragCandidateFromDepot = true;
		}
		if (DragCandidate.IsValid())
		{
			// Unhandled: the cell's button still gets its click; only a real drag starts a drag.
			return FReply::Unhandled().DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
		}
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UPTBagWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	const FPTItemInstance* Item = PTInventory::Find(GetShownItems(), DragCandidate);
	if (!Item || bPreview)
	{
		return;
	}
	UPTItemDragOperation* Drag = NewObject<UPTItemDragOperation>(this);
	Drag->InstanceId = Item->InstanceId;
	Drag->ItemId = Item->ItemId;
	Drag->Count = Item->Count;
	Drag->bFromDepot = bDragCandidateFromDepot;
	UImage* Visual = NewObject<UImage>(this);
	if (UTexture2D* Picture = PTCreatureArt::GetItemIcon(Item->ItemId))
	{
		PTBagPrivate::SetItemPicture(Visual, Picture, 56.f);
	}
	else
	{
		Visual->SetColorAndOpacity(PTUIStyle::Cyan(0.6f));
		Visual->SetDesiredSizeOverride(FVector2D(40.f));
	}
	Drag->DefaultDragVisual = Visual;
	Drag->Pivot = EDragPivot::CenterCenter;
	OutOperation = Drag;
}

bool UPTBagWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UPTItemDragOperation* Drag = Cast<UPTItemDragOperation>(InOperation);
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Drag || !Owner || bPreview)
	{
		return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	}
	const FVector2D Where = InDragDropEvent.GetScreenSpacePosition();
	const bool bOverDepot = DepotPane && DepotPane->IsVisible() && DepotPane->GetCachedGeometry().IsUnderLocation(Where);
	const int32 BagCell = CellAt(bFullScreen ? FullCellButtons : CellButtons, Where);
	const int32 DepotCell = CellAt(DepotCellButtons, Where);
	const FGuid Onto = GridInstances.IsValidIndex(BagCell) ? GridInstances[BagCell] : DepotGridInstances.IsValidIndex(DepotCell) ? DepotGridInstances[DepotCell] : FGuid();
	const FPTItemInstance* Target = Onto.IsValid() && Onto != Drag->InstanceId ? PTInventory::Find(GetShownItems(), Onto) : nullptr;
	if (Target)
	{
		Owner->RequestMoveItem(Drag->InstanceId, Target->Location, 0); // onto another stack: a merge (the server says when it can't)
	}
	else if (bOverDepot && !Drag->bFromDepot)
	{
		Owner->RequestMoveItem(Drag->InstanceId, FPTItemLocation(EPTContainerKind::Depot), 0);
	}
	else if (!bOverDepot && Drag->bFromDepot)
	{
		Owner->RequestMoveItem(Drag->InstanceId, FPTItemLocation(EPTContainerKind::Bag), 0);
	}
	return true;
}

void UPTBagWidget::AskSplit(const FPTItemInstance& Item, const FPTItemDefinition* Def)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || Item.Count < 2)
	{
		return;
	}
	const FText Name = Def ? Def->GetDisplayName() : FText::AsNumber(Item.ItemId);
	const int32 Half = Item.Count / 2;
	FPTDialogue Choice;
	Choice.Speaker = Name;
	Choice.Body = FText::Format(PTBagPrivate::UI(TEXT("Bag.Split.Body")), Name, FText::AsNumber(Item.Count));
	Choice.Options = { PTBagPrivate::UI(TEXT("Bag.Split.One")), FText::Format(PTBagPrivate::UI(TEXT("Bag.Split.Half")), FText::AsNumber(Half)),
		PTBagPrivate::UI(TEXT("Bag.Choice.Cancel")) };
	const FGuid InstanceId = Item.InstanceId;
	Owner->OpenDialogue(Choice, [WeakThis = TWeakObjectPtr<UPTBagWidget>(this), InstanceId, Half](int32 Pick)
	{
		UPTBagWidget* Bag = WeakThis.Get();
		APTPlayerController* PickOwner = Bag ? Cast<APTPlayerController>(Bag->GetOwningPlayer()) : nullptr;
		const UPTInventoryComponent* Inventory = Bag ? Bag->GetInventory() : nullptr;
		const FPTItemInstance* Now = Bag ? PTInventory::Find(Bag->GetShownItems(), InstanceId) : nullptr;
		if (!PickOwner || !Inventory || !Now || Pick > 1)
		{
			return;
		}
		// Into the first empty slot of the same container; none = nothing to ask.
		const int32 Free = FirstFreeSlot(Bag->GetShownItems(), Now->Location, Inventory->MakeRules());
		if (Free == INDEX_NONE)
		{
			Bag->ShowMessage(PTBagPrivate::UI(TEXT("Bag.Split.NoRoom")));
			return;
		}
		PickOwner->RequestMoveItem(InstanceId, FPTItemLocation(Now->Location.Kind, Free, Now->Location.ParentId), Pick == 0 ? 1 : FMath::Max(Half, 1));
	});
}

void UPTBagWidget::AskDiscard(const FPTItemInstance& Item, const FPTItemDefinition* Def)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner)
	{
		return;
	}
	const FText Name = Def ? Def->GetDisplayName() : FText::AsNumber(Item.ItemId);
	FPTDialogue Choice;
	Choice.Speaker = Name;
	Choice.Body = FText::Format(PTBagPrivate::UI(TEXT("Bag.Discard.Body")), Name);
	const int32 Count = Item.Count;
	if (Count > 1)
	{
		Choice.Options = { PTBagPrivate::UI(TEXT("Bag.Discard.One")), FText::Format(PTBagPrivate::UI(TEXT("Bag.Discard.All")), FText::AsNumber(Count)),
			PTBagPrivate::UI(TEXT("Bag.Choice.Cancel")) };
	}
	else
	{
		Choice.Options = { PTBagPrivate::UI(TEXT("Bag.Discard.It")), PTBagPrivate::UI(TEXT("Bag.Choice.Cancel")) };
	}
	const FGuid InstanceId = Item.InstanceId;
	Owner->OpenDialogue(Choice, [WeakOwner = TWeakObjectPtr<APTPlayerController>(Owner), InstanceId, Count](int32 Pick)
	{
		APTPlayerController* PickOwner = WeakOwner.Get();
		if (!PickOwner || Pick > (Count > 1 ? 1 : 0))
		{
			return;
		}
		PickOwner->RequestDiscardItem(InstanceId, Count > 1 && Pick == 1 ? Count : 1);
	});
}

int32 UPTBagWidget::MoveFullSelection(int32 Index, int32 DeltaRow, int32 DeltaColumn, int32 Count, int32 Columns)
{
	if (Count <= 0 || Columns <= 0)
	{
		return INDEX_NONE;
	}
	Index = FMath::Clamp(Index, 0, Count - 1);
	if (DeltaColumn != 0)
	{
		const int32 Next = Index + FMath::Sign(DeltaColumn);
		return Next >= 0 && Next < Count && Next / Columns == Index / Columns ? Next : Index;
	}
	const int32 Next = Index + FMath::Sign(DeltaRow) * Columns;
	return Next >= 0 && Next < Count ? Next : Index;
}

TArray<FPTBagRow> UPTBagWidget::BuildRows(const TArray<FPTItemInstance>& Items, const FPTInventoryRules& Rules)
{
	TArray<const FPTItemInstance*> InBag;
	for (const FPTItemInstance& Item : Items)
	{
		if (Item.Location.Kind == EPTContainerKind::Bag)
		{
			InBag.Add(&Item);
		}
	}
	InBag.Sort([](const FPTItemInstance& A, const FPTItemInstance& B) { return A.Location.Slot < B.Location.Slot; });

	// A click on a bag item sends it to the first backpack (in slot order) that has room for the whole stack.
	const auto FirstBackpackFor = [&](const FPTItemInstance& Item) -> FGuid
	{
		for (const FPTItemInstance* Candidate : InBag)
		{
			const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Candidate->ItemId) : nullptr;
			const FPTItemLocation Inside(EPTContainerKind::Backpack, INDEX_NONE, Candidate->InstanceId);
			if (Def && Def->IsBackpack() && PTInventory::RoomFor(Items, Item.ItemId, Item.Binding, Inside, Rules) >= Item.Count)
			{
				return Candidate->InstanceId;
			}
		}
		return FGuid();
	};

	TArray<FPTBagRow> Rows;
	for (const FPTItemInstance* Item : InBag)
	{
		const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
		FPTBagRow& Row = Rows.AddDefaulted_GetRef();
		Row.InstanceId = Item->InstanceId;
		if (!Def || !Def->IsBackpack())
		{
			Row.Label = PTBagPrivate::ItemLabel(*Item, Def);
			const FGuid Backpack = FirstBackpackFor(*Item);
			Row.bClickable = Backpack.IsValid();
			Row.ClickDestination = FPTItemLocation(EPTContainerKind::Backpack, INDEX_NONE, Backpack);
			continue;
		}
		// A backpack: its name and how full it is, then its contents; a click on a content sends it back to the bag.
		const FPTItemLocation Inside(EPTContainerKind::Backpack, INDEX_NONE, Item->InstanceId);
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), Def->GetDisplayName());
		Args.Add(TEXT("Used"), FText::AsNumber(PTInventory::CountIn(Items, Inside)));
		Args.Add(TEXT("Slots"), FText::AsNumber(Def->BackpackSlots));
		Row.Label = FText::Format(PTBagPrivate::UI(TEXT("Bag.Backpack")), Args);
		TArray<const FPTItemInstance*> Contents;
		for (const FPTItemInstance& Other : Items)
		{
			if (Other.Location.SameContainer(Inside))
			{
				Contents.Add(&Other);
			}
		}
		Contents.Sort([](const FPTItemInstance& A, const FPTItemInstance& B) { return A.Location.Slot < B.Location.Slot; });
		for (const FPTItemInstance* Content : Contents)
		{
			FPTBagRow& ContentRow = Rows.AddDefaulted_GetRef();
			ContentRow.InstanceId = Content->InstanceId;
			ContentRow.Label = PTBagPrivate::ItemLabel(*Content, Rules.FindItem ? Rules.FindItem(Content->ItemId) : nullptr);
			ContentRow.bIndented = true;
			ContentRow.bClickable = true;
			ContentRow.ClickDestination = FPTItemLocation(EPTContainerKind::Bag);
		}
	}
	return Rows;
}

TArray<FPTBagRow> UPTBagWidget::BuildAllRows(const TArray<FPTItemInstance>& Items, const TArray<FPTMailMessage>& Mails, bool bDepotOpen, const FPTInventoryRules& Rules)
{
	TArray<FPTBagRow> Rows = BuildRows(Items, Rules);
	const auto Definition = [&Rules](int32 ItemId) { return Rules.FindItem ? Rules.FindItem(ItemId) : nullptr; };
	// A usable item (a potion) gets a line of its own to use it on the active creature (M4).
	for (int32 Index = Rows.Num() - 1; Index >= 0; --Index)
	{
		const FPTItemInstance* Item = PTInventory::Find(Items, Rows[Index].InstanceId);
		const FPTItemDefinition* Def = Item ? Definition(Item->ItemId) : nullptr;
		if (Def && Def->IsUsable())
		{
			FPTBagRow Use;
			Use.InstanceId = Item->InstanceId;
			Use.bUse = true;
			Use.bClickable = true;
			Use.bIndented = true;
			Use.Label = PTBagPrivate::UI(TEXT("Bag.Use"));
			Rows.Insert(Use, Index + 1);
		}
		else if (Def && Item->Location.Kind != EPTContainerKind::Depot && GetDefault<UPTMegaphoneSettings>()->FindTier(Def->ItemId))
		{
			// A megaphone gets a line that opens the announcement box (ui.md 2.8).
			FPTBagRow Announce;
			Announce.InstanceId = Item->InstanceId;
			Announce.AnnounceItemId = Def->ItemId;
			Announce.bClickable = true;
			Announce.bIndented = true;
			Announce.Label = PTBagPrivate::UI(TEXT("Bag.Announce"));
			Rows.Insert(Announce, Index + 1);
		}
		else if (Def && Def->Category == EPTItemCategory::EvolutionStone)
		{
			// An evolution stone gets a line to evolve a creature of the team with it (M4).
			FPTBagRow Evolve;
			Evolve.InstanceId = Item->InstanceId;
			Evolve.bEvolve = true;
			Evolve.bClickable = true;
			Evolve.bIndented = true;
			Evolve.Label = PTBagPrivate::UI(TEXT("Bag.Evolve"));
			Rows.Insert(Evolve, Index + 1);
		}
	}
	if (bDepotOpen)
	{
		// At a depot point a click stores: bag and backpack items go to the depot (a backpack with items in it can't).
		const FPTItemLocation Depot(EPTContainerKind::Depot);
		for (FPTBagRow& Row : Rows)
		{
			if (Row.bUse || Row.bEvolve)
			{
				continue; // a "use" line stays a "use" line at the depot
			}
			const FPTItemInstance* Item = PTInventory::Find(Items, Row.InstanceId);
			const FPTItemDefinition* Def = Item ? Definition(Item->ItemId) : nullptr;
			const bool bFilledBackpack = Def && Def->IsBackpack() && PTInventory::CountIn(Items, FPTItemLocation(EPTContainerKind::Backpack, INDEX_NONE, Item->InstanceId)) > 0;
			Row.bClickable = Item && !bFilledBackpack;
			Row.ClickDestination = Depot;
		}
		FPTBagRow& Header = Rows.AddDefaulted_GetRef();
		Header.bHeader = true;
		Header.Pane = EPTBagPane::Depot;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Used"), FText::AsNumber(PTInventory::CountIn(Items, Depot)));
		Args.Add(TEXT("Slots"), FText::AsNumber(Rules.DepotSlots));
		Header.Label = FText::Format(PTBagPrivate::UI(TEXT("Bag.Depot")), Args);
		TArray<const FPTItemInstance*> InDepot;
		for (const FPTItemInstance& Item : Items)
		{
			if (Item.Location.Kind == EPTContainerKind::Depot)
			{
				InDepot.Add(&Item);
			}
		}
		InDepot.Sort([](const FPTItemInstance& A, const FPTItemInstance& B) { return A.Location.Slot < B.Location.Slot; });
		for (const FPTItemInstance* Item : InDepot)
		{
			FPTBagRow& Row = Rows.AddDefaulted_GetRef();
			Row.Pane = EPTBagPane::Depot;
			Row.InstanceId = Item->InstanceId;
			Row.Label = PTBagPrivate::ItemLabel(*Item, Definition(Item->ItemId));
			Row.bIndented = true;
			Row.bClickable = true;
			Row.ClickDestination = FPTItemLocation(EPTContainerKind::Bag);
		}
	}
	// The system mails: what each holds; a click takes it.
	for (const FPTMailMessage& Mail : Mails)
	{
		FPTBagRow& Row = Rows.AddDefaulted_GetRef();
		Row.Pane = EPTBagPane::Other;
		Row.MailId = Mail.MailId;
		Row.bClickable = true;
		int32 Units = 0;
		for (const FPTItemInstance& Item : Items)
		{
			Units += Item.Location.Kind == EPTContainerKind::Mail && Item.Location.ParentId == Mail.MailId ? Item.Count : 0;
		}
		FFormatNamedArguments Args;
		Args.Add(TEXT("Subject"), FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Mail.%s"), *Mail.Subject.ToString())));
		Args.Add(TEXT("Units"), FText::AsNumber(Units));
		Args.Add(TEXT("Money"), FText::AsNumber(Mail.Money));
		Row.Label = FText::Format(PTBagPrivate::UI(TEXT("Bag.Mail")), Args);
	}
	return Rows;
}

TArray<FPTBagRow> UPTBagWidget::BuildCreatureRows(const TArray<FPTCreatureInstance>& Team, const TArray<FPTCreatureInstance>& Depot, int32 DepotCapacity,
	TFunctionRef<FText(int32)> NameOf)
{
	TArray<FPTBagRow> Rows;
	FPTBagRow& Header = Rows.AddDefaulted_GetRef();
	Header.bHeader = true;
	FFormatNamedArguments HeaderArgs;
	HeaderArgs.Add(TEXT("Count"), FText::AsNumber(Depot.Num()));
	HeaderArgs.Add(TEXT("Capacity"), FText::AsNumber(DepotCapacity));
	Header.Label = FText::Format(PTBagPrivate::UI(TEXT("Bag.CreatureDepot")), HeaderArgs);
	const auto AddLine = [&Rows, &NameOf](const FPTCreatureInstance& Record, bool bStore)
	{
		FPTBagRow& Row = Rows.AddDefaulted_GetRef();
		Row.CreatureId = Record.InstanceId;
		Row.bStoreCreature = bStore;
		Row.bClickable = true;
		Row.bIndented = true;
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), NameOf(Record.SpeciesId));
		Row.Label = FText::Format(PTBagPrivate::UI(bStore ? TEXT("Bag.StoreCreature") : TEXT("Bag.WithdrawCreature")), Args);
	};
	// A trainer always carries at least one creature: the last one has no "store" line.
	for (const FPTCreatureInstance& Record : Team.Num() > 1 ? Team : TArray<FPTCreatureInstance>())
	{
		AddLine(Record, /*bStore*/ true);
	}
	for (const FPTCreatureInstance& Record : Depot)
	{
		AddLine(Record, /*bStore*/ false);
	}
	return Rows;
}

void UPTBagWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	int32 SavedColumns = SideColumns;
	if (GConfig && GConfig->GetInt(TEXT("PTUI.Bag"), TEXT("SideColumns"), SavedColumns, GGameUserSettingsIni))
	{
		SideColumns = FMath::Clamp(SavedColumns, 4, 8);
	}
	BuildLayout();
}

void UPTBagWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	const auto MakeText = [this](const FText& Content, EPTFont Family, int32 Points, const FLinearColor& Color, FName Weight)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(Content);
		Text->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Text, Family, Points, Weight);
		return Text;
	};
	const FLinearColor White = PTUIStyle::Hex(0xf1, 0xf3, 0xf8);
	const FLinearColor Soft = PTUIStyle::Hex(0xc7, 0xd2, 0xec);

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	Veil = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Veil"));
	Veil->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a));
	Veil->SetVisibility(ESlateVisibility::Collapsed);
	// The veil covers the whole screen (an overlay child is as small as its content unless it is told to fill).
	if (UOverlaySlot* VeilPlacement = Root->AddChildToOverlay(Veil))
	{
		VeilPlacement->SetHorizontalAlignment(HAlign_Fill);
		VeilPlacement->SetVerticalAlignment(VAlign_Fill);
	}

	PanelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	PanelSize->SetWidthOverride(1480.f);
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	Panel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.94f), 22.f, PTUIStyle::Cyan(0.35f), 1.f));
	Panel->SetPadding(FMargin(24.f));
	PanelSize->AddChild(Panel);
	if (UOverlaySlot* PanelContainerSlot = Root->AddChildToOverlay(PanelSize))
	{
		PanelContainerSlot->SetHorizontalAlignment(HAlign_Center);
		PanelContainerSlot->SetVerticalAlignment(VAlign_Center);
		PanelContainerSlot->SetPadding(ScreenPadding);
	}
	UVerticalBox* MainColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Panel->SetContent(MainColumn);
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	// The side bag's grip: drag it left or right to change how many columns the bag has (PC, the owner's 18/10).
	UTextBlock* Grip = MakeText(FText::AsCultureInvariant(TEXT("<>")), EPTFont::Display, 16, PTUIStyle::Label(), TEXT("Bold"));
	Grip->SetToolTipText(PTBagPrivate::UI(TEXT("Bag.Resize")));
	if (UHorizontalBoxSlot* GripSlot = Header->AddChildToHorizontalBox(Grip))
	{
		GripSlot->SetVerticalAlignment(VAlign_Center);
		GripSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	}
	ResizeGrip = Grip;
	Title = MakeText(FText::GetEmpty(), EPTFont::Display, 31, White, TEXT("Bold"));
	if (UHorizontalBoxSlot* TitleContainerSlot = Header->AddChildToHorizontalBox(Title))
	{
		TitleContainerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	Wallet = MakeText(FText::GetEmpty(), EPTFont::Display, 20, PTUIStyle::Gold(), TEXT("SemiBold"));
	Header->AddChildToHorizontalBox(Wallet);
	Header->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, 0, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleCloseClicked)));
	MainColumn->AddChildToVerticalBox(Header);
	Message = MakeText(FText::GetEmpty(), EPTFont::Text, 10, PTUIStyle::Danger(), TEXT("SemiBold"));
	MainColumn->AddChildToVerticalBox(Message);

	UWrapBox* Tabs = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
	Tabs->SetInnerSlotPadding(FVector2D(6.f, 6.f));
	for (int32 Index = 0; Index < PTBagPrivate::NumTabs; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleTabClicked));
		Button->SetStyle(PTBagPrivate::FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(12.f, 7.f));
		Frame->SetContent(MakeText(PTBagPrivate::UI(PTBagPrivate::TabKeys[Index]), EPTFont::Text, 9, White, TEXT("SemiBold")));
		Button->SetContent(Frame);
		Tabs->AddChildToWrapBox(Button);
		TabButtons.Add(Button);
		TabFrames.Add(Frame);
	}
	if (UVerticalBoxSlot* TabsContainerSlot = MainColumn->AddChildToVerticalBox(Tabs))
	{
		TabsContainerSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 12.f));
	}

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	MainColumn->AddChildToVerticalBox(Body);
	DepotPane = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DepotPane"));
	DepotPane->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.96f), 16.f, PTUIStyle::Cyan(0.35f), 1.f));
	DepotPane->SetPadding(FMargin(12.f));
	UVerticalBox* DepotColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	DepotPane->SetContent(DepotColumn);
	DepotTitle = MakeText(FText::GetEmpty(), EPTFont::Display, 20, White, TEXT("SemiBold"));
	DepotColumn->AddChildToVerticalBox(DepotTitle);
	DepotGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("DepotGrid"));
	DepotGrid->SetSlotPadding(FMargin(3.f));
	// The depot shows all its places, open and locked (the owner, 19/10: 35 + 35), so it scrolls after five rows.
	USizeBox* DepotHeight = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DepotHeight->SetMaxDesiredHeight(5.f * 66.f);
	UScrollBox* DepotScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	DepotScroll->AddChild(DepotGrid);
	DepotHeight->AddChild(DepotScroll);
	DepotColumn->AddChildToVerticalBox(DepotHeight);
	if (UHorizontalBoxSlot* DepotContainerSlot = Body->AddChildToHorizontalBox(DepotPane))
	{
		DepotContainerSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
	}
	const int32 DepotCells = FMath::Clamp(FMath::Max(GetDefault<UPTItemSettings>()->DepotMaxSlots, GetDefault<UPTItemSettings>()->DepotSlots), 1, PTBagPrivate::MaxDepotCells);
	for (int32 Index = 0; Index < DepotCells; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleDepotCellClicked));
		Button->SetStyle(PTBagPrivate::FlatButton());
		USizeBox* CellSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CellSize->SetWidthOverride(60.f);
		CellSize->SetHeightOverride(60.f);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(4.f));
		CellSize->AddChild(Frame);
		UOverlay* Cell = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Frame->SetContent(Cell);
		UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Icon->SetDesiredSizeOverride(FVector2D(38.f, 38.f));
		Cell->AddChildToOverlay(Icon);
		UTextBlock* Initial = MakeText(FText::GetEmpty(), EPTFont::Display, 20, White, TEXT("Bold"));
		if (UOverlaySlot* InitialContainerSlot = Cell->AddChildToOverlay(Initial))
		{
			InitialContainerSlot->SetHorizontalAlignment(HAlign_Center);
			InitialContainerSlot->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* Count = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, White, TEXT("Bold"));
		if (UOverlaySlot* CountContainerSlot = Cell->AddChildToOverlay(Count))
		{
			CountContainerSlot->SetHorizontalAlignment(HAlign_Right);
			CountContainerSlot->SetVerticalAlignment(VAlign_Bottom);
		}
		UTextBlock* Name = MakeText(FText::GetEmpty(), EPTFont::Text, 7, PTUIStyle::Gold(), TEXT("Bold"));
		Name->SetAutoWrapText(true);
		Name->SetJustification(ETextJustify::Center);
		Cell->AddChildToOverlay(Name);
		Button->SetContent(CellSize);
		DepotGrid->AddChildToUniformGrid(Button, Index / 5, Index % 5);
		DepotCellButtons.Add(Button);
		DepotCellFrames.Add(Frame);
		DepotCellIcons.Add(Icon);
		DepotCellInitials.Add(Initial);
		DepotCellCounts.Add(Count);
		DepotCellNames.Add(Name);
	}
	DepotPane->SetVisibility(ESlateVisibility::Collapsed);
	UVerticalBox* LeftColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* LeftContainerSlot = Body->AddChildToHorizontalBox(LeftColumn))
	{
		LeftContainerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LeftContainerSlot->SetPadding(FMargin(0.f, 0.f, 18.f, 0.f));
	}
	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("ItemGrid"));
	Grid->SetSlotPadding(FMargin(5.f));
	LeftColumn->AddChildToVerticalBox(Grid);
	for (int32 Index = 0; Index < PTBagPrivate::MaxGridCells; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleCellClicked));
		Button->SetStyle(PTBagPrivate::FlatButton());
		USizeBox* CellSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CellSize->SetWidthOverride(88.f);
		CellSize->SetHeightOverride(88.f);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(5.f));
		CellSize->AddChild(Frame);
		UOverlay* Cell = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Frame->SetContent(Cell);
		UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Icon->SetDesiredSizeOverride(FVector2D(48.f, 48.f));
		if (UOverlaySlot* IconContainerSlot = Cell->AddChildToOverlay(Icon))
		{
			IconContainerSlot->SetHorizontalAlignment(HAlign_Center);
			IconContainerSlot->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* Initial = MakeText(FText::GetEmpty(), EPTFont::Display, 26, White, TEXT("Bold"));
		if (UOverlaySlot* InitialContainerSlot = Cell->AddChildToOverlay(Initial))
		{
			InitialContainerSlot->SetHorizontalAlignment(HAlign_Center);
			InitialContainerSlot->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* Count = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, White, TEXT("Bold"));
		if (UOverlaySlot* CountContainerSlot = Cell->AddChildToOverlay(Count))
		{
			CountContainerSlot->SetHorizontalAlignment(HAlign_Right);
			CountContainerSlot->SetVerticalAlignment(VAlign_Bottom);
		}
		UTextBlock* Name = MakeText(FText::GetEmpty(), EPTFont::Text, 8, PTUIStyle::Gold(), TEXT("Bold"));
		Name->SetAutoWrapText(true);
		Name->SetJustification(ETextJustify::Center);
		if (UOverlaySlot* NameContainerSlot = Cell->AddChildToOverlay(Name))
		{
			NameContainerSlot->SetHorizontalAlignment(HAlign_Fill);
			NameContainerSlot->SetVerticalAlignment(VAlign_Bottom);
			NameContainerSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 13.f));
		}
		Button->SetContent(CellSize);
		Grid->AddChildToUniformGrid(Button, Index / PTBagPrivate::GridColumns, Index % PTBagPrivate::GridColumns);
		CellButtons.Add(Button);
		CellFrames.Add(Frame);
		CellIcons.Add(Icon);
		CellInitials.Add(Initial);
		CellCounts.Add(Count);
		CellNames.Add(Name);
	}

	for (int32 Index = 0; Index < MaxRows; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleRowClicked));
		Button->SetBackgroundColor(FLinearColor(0.08f, 0.08f, 0.08f, 0.9f));
		UTextBlock* Label = MakeText(FText::GetEmpty(), EPTFont::Text, 9, Soft, TEXT("SemiBold"));
		Button->SetContent(Label);
		if (UVerticalBoxSlot* RowContainerSlot = LeftColumn->AddChildToVerticalBox(Button))
		{
			RowContainerSlot->SetPadding(FMargin(0.f, 1.f));
		}
		RowButtons.Add(Button);
		RowLabels.Add(Label);
	}

	USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	CardSize->SetWidthOverride(310.f);
	Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ActionCard"));
	Card->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.96f), 18.f, PTUIStyle::Cyan(0.35f), 1.f));
	Card->SetPadding(FMargin(16.f));
	CardSize->AddChild(Card);
	Body->AddChildToHorizontalBox(CardSize);
	UVerticalBox* CardColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(CardColumn);
	UOverlay* CardPicture = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	CardIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	CardIcon->SetDesiredSizeOverride(FVector2D(84.f, 84.f));
	CardPicture->AddChildToOverlay(CardIcon);
	CardInitial = MakeText(FText::GetEmpty(), EPTFont::Display, 40, White, TEXT("Bold"));
	if (UOverlaySlot* CardInitialContainerSlot = CardPicture->AddChildToOverlay(CardInitial))
	{
		CardInitialContainerSlot->SetHorizontalAlignment(HAlign_Center);
		CardInitialContainerSlot->SetVerticalAlignment(VAlign_Center);
	}
	CardColumn->AddChildToVerticalBox(CardPicture);
	CardName = MakeText(FText::GetEmpty(), EPTFont::Display, 22, White, TEXT("SemiBold"));
	CardName->SetAutoWrapText(true);
	CardColumn->AddChildToVerticalBox(CardName);
	for (int32 Index = 0; Index < PTBagPrivate::NumCardActions; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleCardAction));
		Button->SetStyle(PTBagPrivate::FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 10.f, FLinearColor(1.f, 1.f, 1.f, 0.16f), 1.f));
		Frame->SetPadding(FMargin(12.f, 9.f));
		UTextBlock* Label = MakeText(FText::GetEmpty(), EPTFont::Text, 10, White, TEXT("SemiBold"));
		Frame->SetContent(Label);
		Button->SetContent(Frame);
		if (UVerticalBoxSlot* ActionContainerSlot = CardColumn->AddChildToVerticalBox(Button))
		{
			ActionContainerSlot->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));
		}
		CardButtons.Add(Button);
		CardLabels.Add(Label);
	}
	Card->SetVisibility(ESlateVisibility::Collapsed);

	// The menu bag is a separate 1600 x 900 canvas composition. It fills the viewport like the index screen;
	// the compact panel above remains untouched for the quick bag and depot.
	FullCanvas = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("FullCanvas"));
	FullCanvas->SetVisibility(ESlateVisibility::Collapsed);
	if (UOverlaySlot* FullCanvasPlacement = Root->AddChildToOverlay(FullCanvas))
	{
		FullCanvasPlacement->SetHorizontalAlignment(HAlign_Fill);
		FullCanvasPlacement->SetVerticalAlignment(VAlign_Fill);
	}
	UBorder* FullBack = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FullBack"));
	FullBack->SetBrushColor(PTUIStyle::Hex(0x0b, 0x0f, 0x1a, 0.98f));
	if (UOverlaySlot* FullBackPlacement = FullCanvas->AddChildToOverlay(FullBack))
	{
		FullBackPlacement->SetHorizontalAlignment(HAlign_Fill);
		FullBackPlacement->SetVerticalAlignment(VAlign_Fill);
	}
	UVerticalBox* FullPage = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("FullPage"));
	if (UOverlaySlot* FullPagePlacement = FullCanvas->AddChildToOverlay(FullPage))
	{
		FullPagePlacement->SetHorizontalAlignment(HAlign_Fill);
		FullPagePlacement->SetVerticalAlignment(VAlign_Fill);
		FullPagePlacement->SetPadding(FMargin(60.f, 38.f, 60.f, 40.f));
	}

	UHorizontalBox* FullHeader = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	FullPage->AddChildToVerticalBox(FullHeader);
	if (UHorizontalBoxSlot* FullTitlePlacement = FullHeader->AddChildToHorizontalBox(
		MakeText(PTBagPrivate::UI(TEXT("Bag.Full.Title")).ToUpper(), EPTFont::Display, 40, White, TEXT("Bold"))))
	{
		FullTitlePlacement->SetVerticalAlignment(VAlign_Bottom);
	}
	FullCapacity = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold"));
	if (UHorizontalBoxSlot* CapacityPlacement = FullHeader->AddChildToHorizontalBox(FullCapacity))
	{
		CapacityPlacement->SetVerticalAlignment(VAlign_Bottom);
		CapacityPlacement->SetPadding(FMargin(18.f, 0.f, 0.f, 10.f));
		CapacityPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	FullWallet = MakeText(FText::GetEmpty(), EPTFont::Display, 21, PTUIStyle::Gold(), TEXT("SemiBold"));
	if (UHorizontalBoxSlot* WalletPlacement = FullHeader->AddChildToHorizontalBox(FullWallet))
	{
		WalletPlacement->SetVerticalAlignment(VAlign_Center);
		WalletPlacement->SetPadding(FMargin(0.f, 0.f, 20.f, 0.f));
	}
	FullHeader->AddChildToHorizontalBox(PTUIStyle::MakeCloseButton(WidgetTree, 0,
		FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleCloseClicked)));

	UHorizontalBox* FullTabs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* TabsPlacement = FullPage->AddChildToVerticalBox(FullTabs))
	{
		TabsPlacement->SetPadding(FMargin(0.f, 12.f, 0.f, 18.f));
	}
	for (int32 Index = 0; Index < PTBagPrivate::NumTabs; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleTabClicked));
		Button->SetStyle(PTBagPrivate::FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(10.f, 7.f));
		UTextBlock* Label = MakeText(PTBagPrivate::UI(PTBagPrivate::TabKeys[Index]), EPTFont::Text, 9, Soft, TEXT("SemiBold"));
		Frame->SetContent(Label);
		Button->SetContent(Frame);
		if (UHorizontalBoxSlot* TabPlacement = FullTabs->AddChildToHorizontalBox(Button))
		{
			TabPlacement->SetPadding(FMargin(0.f, 0.f, 7.f, 0.f));
		}
		FullTabButtons.Add(Button);
		FullTabFrames.Add(Frame);
		FullTabLabels.Add(Label);
	}

	UHorizontalBox* FullBody = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* BodyPlacement = FullPage->AddChildToVerticalBox(FullBody))
	{
		BodyPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	FullGridScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("FullItemScroll"));
	FullGridScroll->SetScrollBarVisibility(ESlateVisibility::Visible);
	USizeBox* FullGridSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	FullGridSize->SetWidthOverride(970.f);
	FullGridSize->AddChild(FullGridScroll);
	if (UHorizontalBoxSlot* GridPlacement = FullBody->AddChildToHorizontalBox(FullGridSize))
	{
		GridPlacement->SetPadding(FMargin(0.f, 0.f, 40.f, 0.f));
	}
	UUniformGridPanel* FullGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("FullItemGrid"));
	FullGrid->SetSlotPadding(FMargin(5.f));
	FullGridScroll->AddChild(FullGrid);
	for (int32 Index = 0; Index < PTBagPrivate::MaxFullGridCells; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleCellClicked));
		Button->SetStyle(PTBagPrivate::FlatButton());
		USizeBox* CellSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CellSize->SetWidthOverride(88.f);
		CellSize->SetHeightOverride(88.f);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(5.f));
		CellSize->AddChild(Frame);
		UOverlay* Cell = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Frame->SetContent(Cell);
		UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Icon->SetDesiredSizeOverride(FVector2D(56.f, 56.f));
		if (UOverlaySlot* IconPlacement = Cell->AddChildToOverlay(Icon))
		{
			IconPlacement->SetHorizontalAlignment(HAlign_Center);
			IconPlacement->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* Initial = MakeText(FText::GetEmpty(), EPTFont::Display, 26, White, TEXT("Bold"));
		if (UOverlaySlot* InitialPlacement = Cell->AddChildToOverlay(Initial))
		{
			InitialPlacement->SetHorizontalAlignment(HAlign_Center);
			InitialPlacement->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* Count = MakeText(FText::GetEmpty(), EPTFont::Mono, 9, White, TEXT("Bold"));
		if (UOverlaySlot* CountPlacement = Cell->AddChildToOverlay(Count))
		{
			CountPlacement->SetHorizontalAlignment(HAlign_Right);
			CountPlacement->SetVerticalAlignment(VAlign_Bottom);
		}
		Button->SetContent(CellSize);
		FullGrid->AddChildToUniformGrid(Button, Index / PTBagPrivate::GridColumns, Index % PTBagPrivate::GridColumns);
		FullCellButtons.Add(Button);
		FullCellFrames.Add(Frame);
		FullCellIcons.Add(Icon);
		FullCellInitials.Add(Initial);
		FullCellCounts.Add(Count);
	}

	USizeBox* DetailSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DetailSize->SetWidthOverride(470.f);
	FullDetailPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FullDetail"));
	FullDetailPanel->SetPadding(FMargin(24.f));
	DetailSize->AddChild(FullDetailPanel);
	if (UHorizontalBoxSlot* DetailPlacement = FullBody->AddChildToHorizontalBox(DetailSize))
	{
		DetailPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	UVerticalBox* Detail = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	FullDetailPanel->SetContent(Detail);
	UHorizontalBox* DetailHead = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Detail->AddChildToVerticalBox(DetailHead);
	USizeBox* PictureSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	PictureSize->SetWidthOverride(96.f);
	PictureSize->SetHeightOverride(96.f);
	UBorder* PictureDisc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	PictureDisc->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 24.f));
	PictureDisc->SetHorizontalAlignment(HAlign_Center);
	PictureDisc->SetVerticalAlignment(VAlign_Center);
	PictureSize->AddChild(PictureDisc);
	UOverlay* PictureLayers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	PictureDisc->SetContent(PictureLayers);
	FullDetailIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	FullDetailIcon->SetDesiredSizeOverride(FVector2D(72.f, 72.f));
	if (UOverlaySlot* DetailIconPlacement = PictureLayers->AddChildToOverlay(FullDetailIcon))
	{
		DetailIconPlacement->SetHorizontalAlignment(HAlign_Center);
		DetailIconPlacement->SetVerticalAlignment(VAlign_Center);
	}
	FullDetailInitial = MakeText(FText::GetEmpty(), EPTFont::Display, 40, White, TEXT("Bold"));
	if (UOverlaySlot* DetailInitialPlacement = PictureLayers->AddChildToOverlay(FullDetailInitial))
	{
		DetailInitialPlacement->SetHorizontalAlignment(HAlign_Center);
		DetailInitialPlacement->SetVerticalAlignment(VAlign_Center);
	}
	DetailHead->AddChildToHorizontalBox(PictureSize);
	UVerticalBox* DetailTitles = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* DetailTitlesPlacement = DetailHead->AddChildToHorizontalBox(DetailTitles))
	{
		DetailTitlesPlacement->SetPadding(FMargin(16.f, 0.f, 0.f, 0.f));
		DetailTitlesPlacement->SetVerticalAlignment(VAlign_Center);
		DetailTitlesPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	FullDetailName = MakeText(FText::GetEmpty(), EPTFont::Display, 25, White, TEXT("SemiBold"));
	FullDetailName->SetAutoWrapText(true);
	DetailTitles->AddChildToVerticalBox(FullDetailName);
	FullDetailMeta = MakeText(FText::GetEmpty(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold"));
	DetailTitles->AddChildToVerticalBox(FullDetailMeta);
	FullDetailDescription = MakeText(FText::GetEmpty(), EPTFont::Text, 11, Soft, TEXT("Regular"));
	FullDetailDescription->SetAutoWrapText(true);
	if (UVerticalBoxSlot* DescriptionPlacement = Detail->AddChildToVerticalBox(FullDetailDescription))
	{
		DescriptionPlacement->SetPadding(FMargin(0.f, 16.f, 0.f, 10.f));
	}
	const auto AddDetailRow = [this, Detail, &MakeText, White](const TCHAR* Key, TObjectPtr<UTextBlock>& OutValue)
	{
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* LinePlacement = Detail->AddChildToVerticalBox(Line))
		{
			LinePlacement->SetPadding(FMargin(0.f, 7.f));
		}
		if (UHorizontalBoxSlot* LabelPlacement = Line->AddChildToHorizontalBox(MakeText(PTBagPrivate::UI(Key), EPTFont::Text, 10, PTUIStyle::Label(), TEXT("SemiBold"))))
		{
			LabelPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		OutValue = MakeText(FText::GetEmpty(), EPTFont::Text, 10, White, TEXT("SemiBold"));
		Line->AddChildToHorizontalBox(OutValue);
	};
	AddDetailRow(TEXT("Bag.Full.Quantity"), FullDetailCount);
	AddDetailRow(TEXT("Bag.Full.Binding"), FullDetailBinding);
	AddDetailRow(TEXT("Bag.Full.Value"), FullDetailValue);
	AddDetailRow(TEXT("Bag.Full.Where"), FullDetailWhere);
	if (UVerticalBoxSlot* DetailGapPlacement = Detail->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass())))
	{
		DetailGapPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	for (int32 Index = 0; Index < PTBagPrivate::NumCardActions; ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleCardAction));
		Button->SetStyle(PTBagPrivate::FlatButton());
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Frame->SetPadding(FMargin(14.f, 10.f));
		Frame->SetBrush(PTUIStyle::Round(Index == 0 ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.05f), 12.f,
			Index == 0 ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
		UTextBlock* Label = MakeText(FText::GetEmpty(), EPTFont::Text, 10, Index == 0 ? PTUIStyle::Hex(0x1d, 0x15, 0x00) : White, TEXT("SemiBold"));
		Frame->SetContent(Label);
		Frame->SetHorizontalAlignment(HAlign_Center);
		Button->SetContent(Frame);
		// Each action is a bar as wide as the pane, as the canvas draws it.
		if (UButtonSlot* ButtonContent = Cast<UButtonSlot>(Button->GetContentSlot()))
		{
			ButtonContent->SetHorizontalAlignment(HAlign_Fill);
			ButtonContent->SetPadding(FMargin(0.f));
		}
		if (UVerticalBoxSlot* ActionPlacement = Detail->AddChildToVerticalBox(Button))
		{
			ActionPlacement->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));
		}
		FullActionButtons.Add(Button);
		FullActionLabels.Add(Label);
	}
	UHorizontalBox* FullFooter = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* FooterPlacement = FullPage->AddChildToVerticalBox(FullFooter))
	{
		FooterPlacement->SetPadding(FMargin(0.f, 14.f, 0.f, 0.f));
	}
	UTextBlock* KeyboardHint = MakeText(PTBagPrivate::UI(TEXT("Bag.Full.Hint.Keyboard")), EPTFont::Text, 10, PTUIStyle::Label(), TEXT("Regular"));
	if (UHorizontalBoxSlot* KeyboardPlacement = FullFooter->AddChildToHorizontalBox(KeyboardHint))
	{
		KeyboardPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	FullFooter->AddChildToHorizontalBox(MakeText(PTBagPrivate::UI(TEXT("Bag.Full.Hint.Gamepad")), EPTFont::Text, 10, Soft, TEXT("SemiBold")));
}

void UPTBagWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		ToggleHandle = Owner->OnBagToggle.AddUObject(this, &ThisClass::Toggle);
		FullToggleHandle = Owner->OnBagFullToggle.AddUObject(this, &ThisClass::ToggleFull);
		ResultHandle = Owner->OnItemResult.AddUObject(this, &ThisClass::HandleItemResult);
		DepotHandle = Owner->OnDepotOpenChanged.AddUObject(this, &ThisClass::HandleDepotChanged);
		PanelCloseHandle = Owner->OnPanelShouldClose.AddUObject(this, &ThisClass::HandlePanelShouldClose);
	}
	// Preview switches draw local sample rows; they never grant or change the character's inventory.
	const bool bSmallPreview = FParse::Param(FCommandLine::Get(), TEXT("PTBagPreview"));
	const bool bFullPreview = FParse::Param(FCommandLine::Get(), TEXT("PTBagFullPreview"));
	bDepotPreview = FParse::Param(FCommandLine::Get(), TEXT("PTBagDepotPreview"));
	if (bSmallPreview || bFullPreview || bDepotPreview)
	{
		bPreview = true;
		bOpen = true;
		bFullScreen = bFullPreview;
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		// The preview goes through the panel registry too, so its picture shows what a player sees (the HUD hidden
		// behind the full-screen bag). A moment later: the HUD's other widgets are still being added at this point.
		if (UWorld* PreviewWorld = GetWorld())
		{
			FTimerHandle RegisterTimer;
			PreviewWorld->GetTimerManager().SetTimer(RegisterTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (APTPlayerController* PreviewOwner = Cast<APTPlayerController>(GetOwningPlayer()))
				{
					PreviewOwner->NotifyPanelOpened(this, bFullScreen ? FName(TEXT("Full")) : FName(TEXT("Side")));
				}
			}), 2.f, false);
		}
		ApplyPresentation(bDepotPreview);
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, RefreshInterval, true, 0.f);
			FTimerHandle ShotTimer;
			const FString Folder = bFullPreview ? TEXT("BagFull") : bDepotPreview ? TEXT("BagDepot") : TEXT("Bag");
			// -PTPreviewSeconds=<s>: a later picture (6 s by default), e.g. after -PTWorldExec gave items.
			float ShotSeconds = 6.f;
			FParse::Value(FCommandLine::Get(), TEXT("PTPreviewSeconds="), ShotSeconds);
			World->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, [Folder]()
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local") / Folder / TEXT("0.png"), true, false);
			}), ShotSeconds, false);
			FTimerHandle ExitTimer;
			World->GetTimerManager().SetTimer(ExitTimer, FTimerDelegate::CreateWeakLambda(this, []() { FPlatformMisc::RequestExit(false); }), ShotSeconds + 3.f, false);
		}
	}
}

void UPTBagWidget::HandleDepotChanged()
{
	// Opening the depot at a depot point shows the panel; closing it (walking away) just drops the depot section.
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (Owner && Owner->IsItemDepotOpen() && !bOpen)
	{
		SetOpen(true, false);
	}
	else if (bOpen)
	{
		Refresh();
	}
}

void UPTBagWidget::NativeDestruct()
{
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->OnBagToggle.Remove(ToggleHandle);
		Owner->OnBagFullToggle.Remove(FullToggleHandle);
		Owner->OnItemResult.Remove(ResultHandle);
		Owner->OnDepotOpenChanged.Remove(DepotHandle);
		Owner->OnPanelShouldClose.Remove(PanelCloseHandle);
		Owner->NotifyPanelClosed(this);
		Owner->PopUiList(this);
		if (bFullScreen)
		{
			Owner->SetFullScreenUi(this, false);
		}
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
		World->GetTimerManager().ClearTimer(MessageTimer);
	}
	Super::NativeDestruct();
}

UPTInventoryComponent* UPTBagWidget::GetInventory() const
{
	const APlayerController* Owner = GetOwningPlayer();
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	return PS ? PS->GetInventory() : nullptr;
}

void UPTBagWidget::Toggle()
{
	SetOpen(!bOpen, false);
}

void UPTBagWidget::ToggleFull()
{
	SetOpen(!(bOpen && bFullScreen), true);
}

void UPTBagWidget::SetOpen(bool bInOpen, bool bInFullScreen)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (Owner && bOpen && bFullScreen)
	{
		Owner->SetFullScreenUi(this, false);
	}
	if (bOpen)
	{
		if (Owner)
		{
			Owner->PopUiList(this);
		}
	}
	bOpen = bInOpen;
	bFullScreen = bInOpen && bInFullScreen;
	SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (Owner)
	{
		if (bOpen)
		{
			Owner->NotifyPanelOpened(this, bFullScreen ? FName(TEXT("Full")) : FName(TEXT("Side")));
		}
		else
		{
			Owner->NotifyPanelClosed(this);
		}
	}
	ApplyPresentation(Owner && Owner->IsItemDepotOpen());
	if (bOpen)
	{
		SetKeyboardFocus();
		if (Owner)
		{
			FPTUiListHandler Handler;
			Handler.Move = [this](int32 Delta) { bFullScreen ? MoveFullHighlight(Delta, 0) : MoveHighlight(Delta); };
			Handler.Side = [this](int32 Delta) { bFullScreen ? MoveFullHighlight(0, Delta) : MoveHighlight(Delta); };
			// LB / RB: the previous / next category tab of the full-screen bag.
			Handler.Page = [this](int32 Delta)
			{
				if (bFullScreen)
				{
					HandleTabClicked((SelectedTab + Delta + PTBagPrivate::NumTabs) % PTBagPrivate::NumTabs);
				}
			};
			Handler.Activate = [this]()
			{
				if (bFullScreen && CardActions.Num() > 0)
				{
					HandleCardAction(0);
				}
				else
				{
					HandleRowClicked(Highlight);
				}
			};
			Owner->PushUiList(this, MoveTemp(Handler));
			if (bFullScreen)
			{
				Owner->SetFullScreenUi(this, true);
			}
		}
		World->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::Refresh, RefreshInterval, true, 0.f);
	}
	else
	{
		if (Owner)
		{
			Owner->PopUiList(this);
		}
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTBagWidget::MoveHighlight(int32 Delta)
{
	const int32 Shown = FMath::Min(Rows.Num(), RowButtons.Num());
	for (int32 Step = 1; Step <= Shown; ++Step)
	{
		const int32 Index = ((Highlight + Delta * Step) % Shown + Shown) % Shown;
		if (Rows[Index].bClickable)
		{
			Highlight = Index;
			Refresh();
			return;
		}
	}
}

void UPTBagWidget::MoveFullHighlight(int32 DeltaRow, int32 DeltaColumn)
{
	const int32 Current = FMath::Max(GridInstances.IndexOfByKey(SelectedInstance), 0);
	const int32 Next = MoveFullSelection(Current, DeltaRow, DeltaColumn, GridInstances.Num(), PTBagPrivate::GridColumns);
	if (GridInstances.IsValidIndex(Next))
	{
		SelectedInstance = GridInstances[Next];
		const int32 PrimaryRow = FindPrimaryRow(SelectedInstance);
		if (Rows.IsValidIndex(PrimaryRow))
		{
			Highlight = PrimaryRow;
		}
		if (FullGridScroll && FullCellButtons.IsValidIndex(Next))
		{
			FullGridScroll->ScrollWidgetIntoView(FullCellButtons[Next], true, EDescendantScrollDestination::IntoView);
		}
		Refresh();
	}
}

void UPTBagWidget::HandleCloseClicked(int32 Index)
{
	SetOpen(false, false);
}

void UPTBagWidget::HandlePanelShouldClose(const UObject* Panel)
{
	if (Panel == this && bOpen)
	{
		SetOpen(false, false);
	}
}

void UPTBagWidget::ApplyPresentation(bool bDepotOpen)
{
	const bool bCompact = !bFullScreen;
	Veil->SetVisibility(ESlateVisibility::Collapsed);
	PanelSize->SetVisibility(bFullScreen ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	FullCanvas->SetVisibility(bFullScreen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	const float ExtraWidth = (SideColumns - 5) * PTBagPrivate::SideCellPitch;
	PanelSize->SetWidthOverride(bFullScreen ? 1480.f : (bDepotOpen || bDepotPreview ? 820.f : 372.f) + ExtraWidth);
	if (ResizeGrip)
	{
		ResizeGrip->SetVisibility(bCompact && !(bDepotOpen || bDepotPreview) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (UOverlaySlot* PanelContainerSlot = Cast<UOverlaySlot>(PanelSize->Slot))
	{
		PanelContainerSlot->SetHorizontalAlignment(bFullScreen ? HAlign_Center : HAlign_Right);
		// The side bag sits low on the right, above the corner buttons, so the quest card above it stays readable.
		const bool bWideDepot = bDepotOpen || bDepotPreview;
		PanelContainerSlot->SetVerticalAlignment(bFullScreen || bWideDepot ? VAlign_Center : VAlign_Bottom);
		PanelContainerSlot->SetPadding(bFullScreen ? FMargin(60.f, 48.f) : FMargin(0.f, 0.f, 22.f, bWideDepot ? 0.f : 104.f));
	}
	DepotPane->SetVisibility(bCompact && (bDepotOpen || bDepotPreview) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	// The small window is narrow: its title and the money are smaller so they sit side by side.
	PTUIStyle::SetFont(Title, EPTFont::Display, bCompact ? 16 : 31, TEXT("Bold"));
	PTUIStyle::SetFont(Wallet, EPTFont::Display, bCompact ? 12 : 20, TEXT("SemiBold"));
	Card->SetRenderScale(FVector2D(0.75f));
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		TabButtons[Index]->SetVisibility(!bCompact || Index == 0 || Index == 10 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	for (int32 Index = 0; Index < CellButtons.Num(); ++Index)
	{
		if (UUniformGridSlot* CellPlacement = Cast<UUniformGridSlot>(CellButtons[Index]->Slot))
		{
			const int32 Columns = bCompact ? SideColumns : PTBagPrivate::GridColumns;
			CellPlacement->SetRow(Index / Columns);
			CellPlacement->SetColumn(Index % Columns);
		}
		if (USizeBox* CellSize = Cast<USizeBox>(CellButtons[Index]->GetContent()))
		{
			CellSize->SetWidthOverride(bCompact ? 60.f : 88.f);
			CellSize->SetHeightOverride(bCompact ? 60.f : 88.f);
		}
	}
}

void UPTBagWidget::HandleCellClicked(int32 Index)
{
	if (GridInstances.IsValidIndex(Index))
	{
		SelectedInstance = GridInstances[Index];
		const int32 PrimaryRow = FindPrimaryRow(SelectedInstance);
		if (Rows.IsValidIndex(PrimaryRow))
		{
			Highlight = PrimaryRow;
		}
		const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
		if (!bFullScreen && (bDepotPreview || Owner && Owner->IsItemDepotOpen()) && !bPreview)
		{
			HandleRowClicked(FindPrimaryRow(SelectedInstance));
		}
		Refresh();
	}
}

void UPTBagWidget::HandleDepotCellClicked(int32 Index)
{
	if (!DepotGridInstances.IsValidIndex(Index))
	{
		return;
	}
	SelectedInstance = DepotGridInstances[Index];
	if (!bPreview)
	{
		HandleRowClicked(FindPrimaryRow(SelectedInstance));
	}
	Refresh();
}

void UPTBagWidget::HandleTabClicked(int32 Index)
{
	if (Index >= 0 && Index < PTBagPrivate::NumTabs)
	{
		SelectedTab = Index;
		SelectedInstance.Invalidate();
		Refresh();
	}
}

int32 UPTBagWidget::FindPrimaryRow(const FGuid& InstanceId) const
{
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FPTBagRow& Row = Rows[Index];
		if (Row.InstanceId == InstanceId && !Row.bUse && !Row.bEvolve)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void UPTBagWidget::HandleCardAction(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const UPTInventoryComponent* Inventory = GetInventory();
	const TArray<FPTItemInstance>& Items = bPreview ? PreviewItems : Inventory ? Inventory->GetItems() : PreviewItems;
	const FPTItemInstance* Item = PTInventory::Find(Items, SelectedInstance);
	if (!Owner || !Item || !CardActions.IsValidIndex(Index) || bPreview)
	{
		return;
	}
	switch (CardActions[Index])
	{
	case EPTBagCellAction::Move:
		HandleRowClicked(FindPrimaryRow(SelectedInstance));
		break;
	case EPTBagCellAction::Split:
		AskSplit(*Item, UPTItemSubsystem::Get(this) ? UPTItemSubsystem::Get(this)->FindItem(Item->ItemId) : nullptr);
		break;
	case EPTBagCellAction::Merge:
	{
		// Onto the other stack's own place: the server's move merges what fits (the rest stays where it is).
		const FPTItemDefinition* MergeDef = UPTItemSubsystem::Get(this) ? UPTItemSubsystem::Get(this)->FindItem(Item->ItemId) : nullptr;
		if (const FPTItemInstance* Other = MergeDef ? FindMergeTarget(Items, *Item, MergeDef->MaxStack) : nullptr)
		{
			Owner->RequestMoveItem(Item->InstanceId, Other->Location);
		}
		break;
	}
	case EPTBagCellAction::Discard:
		AskDiscard(*Item, UPTItemSubsystem::Get(this) ? UPTItemSubsystem::Get(this)->FindItem(Item->ItemId) : nullptr);
		break;
	case EPTBagCellAction::Throw:
		// The ball's own aim with this kind (the same as the ball key); the full-screen bag leaves the world free.
		if (bFullScreen)
		{
			SetOpen(false, false);
		}
		Owner->ThrowBallKind(Item->ItemId);
		break;
	case EPTBagCellAction::SelectBall:
		Owner->SelectBallKind(Item->ItemId);
		break;
	case EPTBagCellAction::Announce:
		Owner->OpenMegaphoneCompose(Item->ItemId);
		break;
	case EPTBagCellAction::Use:
		// It goes on the active creature at once: the only creature an item can be used on (F29 of 18/10: the aim step
		// after the click was not understood). The server answers "no creature out" honestly.
		for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
		{
			if (Rows[RowIndex].InstanceId == SelectedInstance && Rows[RowIndex].bUse)
			{
				HandleRowClicked(RowIndex);
				break;
			}
		}
		break;
	case EPTBagCellAction::Evolve:
		for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
		{
			if (Rows[RowIndex].InstanceId == SelectedInstance && Rows[RowIndex].bEvolve)
			{
				HandleRowClicked(RowIndex);
				break;
			}
		}
		break;
	case EPTBagCellAction::Quick1:
	case EPTBagCellAction::Quick2:
	case EPTBagCellAction::Quick3:
		Owner->RequestSetQuickItem(static_cast<int32>(CardActions[Index]) - static_cast<int32>(EPTBagCellAction::Quick1) + 1, Item->ItemId);
		break;
	}
}

void UPTBagWidget::Refresh()
{
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	if (bPreview && PreviewItems.IsEmpty() && Catalog && Catalog->GetCatalog())
	{
		int32 BagSlot = 0;
		// -PTPreviewItems=2000,2011: these items instead of the catalog's first fourteen.
		FString Wanted;
		TArray<FString> WantedIds;
		if (FParse::Value(FCommandLine::Get(), TEXT("PTPreviewItems="), Wanted, /*bShouldStopOnSeparator*/ false))
		{
			Wanted.ParseIntoArray(WantedIds, TEXT(","));
		}
		for (const FPTItemDefinition& Def : Catalog->GetCatalog()->Items)
		{
			if (!WantedIds.IsEmpty() && !WantedIds.Contains(FString::FromInt(Def.ItemId)))
			{
				continue;
			}
			FPTItemInstance Item;
			Item.InstanceId = FGuid::NewGuid();
			Item.ItemId = Def.ItemId;
			Item.Count = Def.IsStackable() ? (BagSlot % 4) + 2 : 1;
			Item.Binding = Def.Binding;
			Item.Location = FPTItemLocation(EPTContainerKind::Bag, BagSlot++);
			PreviewItems.Add(Item);
			if (PreviewItems.Num() == 14)
			{
				break;
			}
		}
		if (bDepotPreview)
		{
			const int32 Samples = FMath::Min(6, PreviewItems.Num());
			for (int32 Index = 0; Index < Samples; ++Index)
			{
				FPTItemInstance DepotItem = PreviewItems[Index];
				DepotItem.InstanceId = FGuid::NewGuid();
				DepotItem.Location = FPTItemLocation(EPTContainerKind::Depot, Index);
				PreviewItems.Add(DepotItem);
			}
		}
	}
	if (!bPreview && !Inventory)
	{
		return;
	}
	FPTInventoryRules Rules = Inventory ? Inventory->MakeRules() : FPTInventoryRules();
	if (bPreview)
	{
		Rules.BagSlots = 20;
		Rules.DepotSlots = GetDefault<UPTItemSettings>()->DepotSlots;
		Rules.FindItem = [Catalog](int32 ItemId) { return Catalog ? Catalog->FindItem(ItemId) : nullptr; };
	}
	const TArray<FPTItemInstance>& Items = bPreview ? PreviewItems : Inventory->GetItems();
	// The depot belongs only to the compact presentation. The full bag always models carried items alone.
	const bool bDepotOpen = !bFullScreen && (bDepotPreview || (!bPreview && Owner && Owner->IsItemDepotOpen()));
	Rows = BuildAllRows(Items, bPreview || bFullScreen ? TArray<FPTMailMessage>() : Inventory->GetMails(), bDepotOpen, Rules);
	// The item depot holds items only (the owner, 2026-10-13): creatures are stored at their own machine, on their own
	// screen (ui.md 5.6, not built yet). BuildCreatureRows stays for that screen.

	FFormatNamedArguments TitleArgs;
	TitleArgs.Add(TEXT("Used"), FText::AsNumber(PTInventory::CountIn(Items, FPTItemLocation(EPTContainerKind::Bag))));
	TitleArgs.Add(TEXT("Slots"), FText::AsNumber(Rules.BagSlots));
	Title->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Title")), TitleArgs));
	FFormatNamedArguments WalletArgs;
	WalletArgs.Add(TEXT("Amount"), FText::AsNumber(bPreview ? 12480 : PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0));
	Wallet->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Wallet")), WalletArgs));
	FullWallet->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Wallet")), WalletArgs));
	int32 CarriedUsed = 0;
	int32 CarriedCapacity = Rules.BagSlots;
	for (const FPTItemInstance& Item : Items)
	{
		if (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack)
		{
			++CarriedUsed;
		}
		const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item.ItemId) : nullptr;
		if (Item.Location.Kind == EPTContainerKind::Bag && Def && Def->IsBackpack())
		{
			CarriedCapacity += Def->BackpackSlots;
		}
	}
	FFormatNamedArguments CapacityArgs;
	CapacityArgs.Add(TEXT("Used"), FText::AsNumber(CarriedUsed));
	CapacityArgs.Add(TEXT("Slots"), FText::AsNumber(CarriedCapacity));
	FullCapacity->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Full.Capacity")), CapacityArgs).ToUpper());
	FFormatNamedArguments DepotArgs;
	DepotArgs.Add(TEXT("Used"), FText::AsNumber(PTInventory::CountIn(Items, FPTItemLocation(EPTContainerKind::Depot))));
	DepotArgs.Add(TEXT("Slots"), FText::AsNumber(Rules.DepotSlots));
	DepotTitle->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Depot.Title")), DepotArgs));
	ApplyPresentation(bDepotOpen);
	RefreshGrid(Items, Rules);
	if (!bFullScreen)
	{
		FillGrid(Items, Rules, EPTBagPane::Depot, DepotCellButtons, DepotCellFrames, DepotCellIcons, DepotCellInitials, DepotCellCounts, DepotCellNames, DepotGridInstances);
	}
	RefreshCard(Items, Rules);
	RefreshFullDetail(Items, Rules);

	for (int32 Index = 0; Index < RowButtons.Num(); ++Index)
	{
		UPTIndexedButton* Button = RowButtons[Index];
		if (!Rows.IsValidIndex(Index))
		{
			Button->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const FPTBagRow& Row = Rows[Index];
		const FPTItemInstance* Item = PTInventory::Find(Items, Row.InstanceId);
		// With the depot's own pane on screen its lines are not listed a second time under the bag; the mail's stay.
		const bool bDepotPaneShown = DepotPane && DepotPane->GetVisibility() != ESlateVisibility::Collapsed;
		const bool bDepotLine = Row.bHeader || (Item && Item->Location.Kind == EPTContainerKind::Depot);
		const bool bLegacyVisible = bShowLegacyRows || Row.MailId.IsValid() || (bDepotLine && !bDepotPaneShown);
		if (!bLegacyVisible)
		{
			Button->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		RowLabels[Index]->SetText(Row.bIndented ? FText::Format(PTBagPrivate::UI(TEXT("Bag.Indent")), Row.Label) : Row.Label);
		Button->SetIsEnabled(Row.bClickable);
		// On the gamepad the line it is on is drawn brighter.
		const bool bHighlighted = Index == Highlight && Row.bClickable && Owner && Owner->IsUsingGamepad();
		Button->SetBackgroundColor(bHighlighted ? FLinearColor(0.3f, 0.3f, 0.1f, 0.95f) : Row.bHeader ? FLinearColor(0.1f, 0.2f, 0.35f, 0.9f)
			: Row.MailId.IsValid() ? FLinearColor(0.3f, 0.22f, 0.05f, 0.9f) : FLinearColor(0.08f, 0.08f, 0.08f, 0.9f));
		Button->SetVisibility(ESlateVisibility::Visible);
	}
}

void UPTBagWidget::RefreshGrid(const TArray<FPTItemInstance>& Items, const FPTInventoryRules& Rules)
{
	int32 CategoryCounts[PTBagPrivate::NumTabs] = {};
	for (const FPTItemInstance& Item : Items)
	{
		if (Item.Location.Kind != EPTContainerKind::Bag && Item.Location.Kind != EPTContainerKind::Backpack)
		{
			continue;
		}
		++CategoryCounts[0];
		if (const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item.ItemId) : nullptr)
		{
			++CategoryCounts[CategoryTab(Def->Category)];
		}
	}
	GridInstances.Reset();
	for (const FPTBagRow& Row : PickPaneRows(Rows, Items, EPTBagPane::Bag))
	{
		if (Row.Pane != EPTBagPane::Bag || Row.bUse || Row.bEvolve || !Row.InstanceId.IsValid() || GridInstances.Contains(Row.InstanceId))
		{
			continue;
		}
		const FPTItemInstance* Item = PTInventory::Find(Items, Row.InstanceId);
		if (!Item)
		{
			continue;
		}
		const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
		if (!Def || !ShowsInSmallCategory(EPTBagPane::Bag, Def->Category, SelectedTab))
		{
			continue;
		}
		GridInstances.Add(Item->InstanceId);
		if (GridInstances.Num() == (bFullScreen ? FullCellButtons.Num() : CellButtons.Num()))
		{
			break;
		}
	}
	if (bFullScreen && !GridInstances.Contains(SelectedInstance))
	{
		SelectedInstance = GridInstances.Num() > 0 ? GridInstances[0] : FGuid();
		const int32 PrimaryRow = FindPrimaryRow(SelectedInstance);
		if (Rows.IsValidIndex(PrimaryRow))
		{
			Highlight = PrimaryRow;
		}
	}
	const FGuid HighlightedInstance = Rows.IsValidIndex(Highlight) ? Rows[Highlight].InstanceId : FGuid();
	// The capacity, on the "all" page (the owner, 18/10): the free places of the bag, then the ones still to be bought.
	const int32 BagCapacity = PTInventory::GetCapacity(Items, FPTItemLocation(EPTContainerKind::Bag), Rules);
	const int32 BagMax = GetDefault<UPTItemSettings>()->BagMaxSlots;
	const bool bAllPage = SelectedTab == 0;
	using PTBagPrivate::PaintPlace;
	for (int32 Index = 0; Index < CellButtons.Num(); ++Index)
	{
		const FPTItemInstance* Item = GridInstances.IsValidIndex(Index) ? PTInventory::Find(Items, GridInstances[Index]) : nullptr;
		// The side bag stays short: its free places and one row of the locked ones (the rest is on the full page).
		const EPTBagCellState State = bFullScreen ? EPTBagCellState::Hidden : Item ? EPTBagCellState::Item
			: CellState(Index, GridInstances.Num(), BagCapacity, FMath::Min(BagMax, FMath::DivideAndRoundUp(BagCapacity, SideColumns) * SideColumns + SideColumns), bAllPage);
		CellButtons[Index]->SetVisibility(State == EPTBagCellState::Item ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (State == EPTBagCellState::Empty || State == EPTBagCellState::Locked)
		{
			PaintPlace(CellButtons[Index], CellFrames[Index], CellIcons[Index], CellInitials[Index], CellCounts[Index], State, 12.f);
			CellNames[Index]->SetText(FText::GetEmpty());
			continue;
		}
		if (!Item || State != EPTBagCellState::Item)
		{
			continue;
		}
		CellInitials[Index]->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
		const FText Name = Def ? Def->GetDisplayName() : FText::AsNumber(Item->ItemId);
		// One item is chosen (gold); the list's highlight, when it is elsewhere, is only a thin white line (F26 of 18/10).
		const bool bSelected = SelectedInstance.IsValid() ? Item->InstanceId == SelectedInstance : Item->InstanceId == HighlightedInstance;
		const bool bHighlighted = !bSelected && Item->InstanceId == HighlightedInstance;
		const FLinearColor Outline = bSelected ? PTUIStyle::Gold() : bHighlighted ? FLinearColor(1.f, 1.f, 1.f, 0.7f) : Def ? PTBagPrivate::RarityColor(Def->Rarity) : FLinearColor(1.f, 1.f, 1.f, 0.2f);
		CellFrames[Index]->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 12.f, Outline, bSelected ? 2.f : 1.f));
		if (UTexture2D* Picture = PTCreatureArt::GetItemIcon(Item->ItemId))
		{
			PTBagPrivate::SetItemPicture(CellIcons[Index], Picture, 36.f);
			CellIcons[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
			CellInitials[Index]->SetText(FText::GetEmpty());
		}
		else
		{
			CellIcons[Index]->SetVisibility(ESlateVisibility::Collapsed);
			CellInitials[Index]->SetText(FText::FromString(Name.ToString().Left(1)));
		}
		CellCounts[Index]->SetText(Item->Count > 1 ? FText::AsNumber(Item->Count) : FText::GetEmpty());
		CellNames[Index]->SetText(bSelected ? Name : FText::GetEmpty());
	}
	for (int32 Index = 0; Index < FullCellButtons.Num(); ++Index)
	{
		const FPTItemInstance* Item = bFullScreen && GridInstances.IsValidIndex(Index) ? PTInventory::Find(Items, GridInstances[Index]) : nullptr;
		const EPTBagCellState State = !bFullScreen ? EPTBagCellState::Hidden : Item ? EPTBagCellState::Item : CellState(Index, GridInstances.Num(), BagCapacity, BagMax, bAllPage);
		// The first row keeps its ten places even when empty, so a few items do not spread across the grid.
		FullCellButtons[Index]->SetVisibility(State == EPTBagCellState::Item ? ESlateVisibility::Visible : Index < PTBagPrivate::GridColumns ? ESlateVisibility::Hidden : ESlateVisibility::Collapsed);
		if (State == EPTBagCellState::Empty || State == EPTBagCellState::Locked)
		{
			PaintPlace(FullCellButtons[Index], FullCellFrames[Index], FullCellIcons[Index], FullCellInitials[Index], FullCellCounts[Index], State, 16.f);
			continue;
		}
		if (!Item)
		{
			continue;
		}
		FullCellInitials[Index]->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
		const FText Name = Def ? Def->GetDisplayName() : FText::AsNumber(Item->ItemId);
		// One item is chosen (gold); the list's highlight, when it is elsewhere, is only a thin white line (F26 of 18/10).
		const bool bSelected = SelectedInstance.IsValid() ? Item->InstanceId == SelectedInstance : Item->InstanceId == HighlightedInstance;
		const bool bHighlighted = !bSelected && Item->InstanceId == HighlightedInstance;
		const FLinearColor Outline = bSelected ? PTUIStyle::Gold() : bHighlighted ? FLinearColor(1.f, 1.f, 1.f, 0.7f) : Def ? PTBagPrivate::RarityColor(Def->Rarity) : FLinearColor(1.f, 1.f, 1.f, 0.2f);
		FullCellFrames[Index]->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 16.f, Outline, bSelected ? 2.f : 1.f));
		if (UTexture2D* Picture = PTCreatureArt::GetItemIcon(Item->ItemId))
		{
			PTBagPrivate::SetItemPicture(FullCellIcons[Index], Picture, 56.f);
			FullCellIcons[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
			FullCellInitials[Index]->SetText(FText::GetEmpty());
		}
		else
		{
			FullCellIcons[Index]->SetVisibility(ESlateVisibility::Collapsed);
			FullCellInitials[Index]->SetText(FText::FromString(Name.ToString().Left(1)));
		}
		FullCellCounts[Index]->SetText(Item->Count > 1 ? FText::AsNumber(Item->Count) : FText::GetEmpty());
	}
	for (int32 Index = 0; Index < TabFrames.Num(); ++Index)
	{
		TabFrames[Index]->SetBrush(PTUIStyle::Round(Index == SelectedTab ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.05f), 14.f,
			Index == SelectedTab ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
	}
	for (int32 Index = 0; Index < FullTabFrames.Num(); ++Index)
	{
		FullTabFrames[Index]->SetBrush(PTUIStyle::Round(Index == SelectedTab ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.04f), 16.f,
			Index == SelectedTab ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
		if (FullTabLabels.IsValidIndex(Index))
		{
			FullTabLabels[Index]->SetColorAndOpacity(FSlateColor(Index == SelectedTab ? PTUIStyle::Hex(0x1d, 0x15, 0x00) : PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
			FullTabLabels[Index]->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Full.TabCount")),
				PTBagPrivate::UI(PTBagPrivate::TabKeys[Index]), FText::AsNumber(CategoryCounts[Index])));
		}
	}
}

void UPTBagWidget::FillGrid(const TArray<FPTItemInstance>& Items, const FPTInventoryRules& Rules, EPTBagPane Pane,
	TArray<TObjectPtr<UPTIndexedButton>>& Buttons, TArray<TObjectPtr<UBorder>>& Frames, TArray<TObjectPtr<UImage>>& Icons,
	TArray<TObjectPtr<UTextBlock>>& Initials, TArray<TObjectPtr<UTextBlock>>& Counts, TArray<TObjectPtr<UTextBlock>>& Names,
	TArray<FGuid>& Instances)
{
	Instances.Reset();
	for (const FPTBagRow& Row : PickPaneRows(Rows, Items, Pane))
	{
		if (PaneForRow(Row) != Pane || Row.bUse || Row.bEvolve || !Row.InstanceId.IsValid() || Instances.Contains(Row.InstanceId))
		{
			continue;
		}
		const FPTItemInstance* Item = PTInventory::Find(Items, Row.InstanceId);
		if (!Item)
		{
			continue;
		}
		const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
		if (!Def || !ShowsInSmallCategory(Pane, Def->Category, SelectedTab))
		{
			continue;
		}
		Instances.Add(Item->InstanceId);
		if (Instances.Num() == Buttons.Num())
		{
			break;
		}
	}
	const FGuid HighlightedInstance = Rows.IsValidIndex(Highlight) ? Rows[Highlight].InstanceId : FGuid();
	// The depot's capacity, on the "all" page (the owner, 19/10): its free places, then the ones still to be bought.
	const int32 Capacity = PTInventory::GetCapacity(Items, FPTItemLocation(EPTContainerKind::Depot), Rules);
	const int32 MaxSlots = FMath::Max(GetDefault<UPTItemSettings>()->DepotMaxSlots, Capacity);
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		const FPTItemInstance* Item = Instances.IsValidIndex(Index) ? PTInventory::Find(Items, Instances[Index]) : nullptr;
		const EPTBagCellState State = Item ? EPTBagCellState::Item : CellState(Index, Instances.Num(), Capacity, MaxSlots, SelectedTab == 0);
		Buttons[Index]->SetVisibility(State == EPTBagCellState::Item ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (State == EPTBagCellState::Empty || State == EPTBagCellState::Locked)
		{
			PTBagPrivate::PaintPlace(Buttons[Index], Frames[Index], Icons[Index], Initials[Index], Counts[Index], State, 12.f);
			Names[Index]->SetText(FText::GetEmpty());
			continue;
		}
		if (!Item)
		{
			continue;
		}
		Initials[Index]->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
		const FText Name = Def ? Def->GetDisplayName() : FText::AsNumber(Item->ItemId);
		// One item is chosen (gold); the list's highlight, when it is elsewhere, is only a thin white line (F26 of 18/10).
		const bool bSelected = SelectedInstance.IsValid() ? Item->InstanceId == SelectedInstance : Item->InstanceId == HighlightedInstance;
		const bool bHighlighted = !bSelected && Item->InstanceId == HighlightedInstance;
		const FLinearColor Outline = bSelected ? PTUIStyle::Gold() : bHighlighted ? FLinearColor(1.f, 1.f, 1.f, 0.7f) : Def ? PTBagPrivate::RarityColor(Def->Rarity) : FLinearColor(1.f, 1.f, 1.f, 0.2f);
		Frames[Index]->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 12.f, Outline, bSelected ? 2.f : 1.f));
		if (UTexture2D* Picture = PTCreatureArt::GetItemIcon(Item->ItemId))
		{
			PTBagPrivate::SetItemPicture(Icons[Index], Picture, 36.f);
			Icons[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
			Initials[Index]->SetText(FText::GetEmpty());
		}
		else
		{
			Icons[Index]->SetVisibility(ESlateVisibility::Collapsed);
			Initials[Index]->SetText(FText::FromString(Name.ToString().Left(1)));
		}
		Counts[Index]->SetText(Item->Count > 1 ? FText::AsNumber(Item->Count) : FText::GetEmpty());
		Names[Index]->SetText(bSelected ? Name : FText::GetEmpty());
	}
}

void UPTBagWidget::RefreshCard(const TArray<FPTItemInstance>& Items, const FPTInventoryRules& Rules)
{
	const FPTItemInstance* Item = PTInventory::Find(Items, SelectedInstance);
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const bool bDepotAvailable = bDepotPreview || Owner && Owner->IsItemDepotOpen();
	if (Item && Item->Location.Kind == EPTContainerKind::Depot && !bDepotAvailable)
	{
		Item = nullptr;
	}
	const FPTItemDefinition* Def = Item && Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
	if (!Item)
	{
		Card->SetVisibility(ESlateVisibility::Collapsed);
		CardActions.Reset();
		for (UPTIndexedButton* Button : FullActionButtons)
		{
			Button->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}
	Card->SetVisibility(bFullScreen ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	const FText Name = Def ? Def->GetDisplayName() : FText::AsNumber(Item->ItemId);
	CardName->SetText(Name);
	if (UTexture2D* Picture = PTCreatureArt::GetItemIcon(Item->ItemId))
	{
		PTBagPrivate::SetItemPicture(CardIcon, Picture, 48.f);
		CardIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		CardInitial->SetText(FText::GetEmpty());
	}
	else
	{
		CardIcon->SetVisibility(ESlateVisibility::Collapsed);
		CardInitial->SetText(FText::FromString(Name.ToString().Left(1)));
	}
	const int32 PrimaryRow = FindPrimaryRow(Item->InstanceId);
	const bool bOwnContainer = Item->Location.Kind == EPTContainerKind::Bag || Item->Location.Kind == EPTContainerKind::Backpack || Item->Location.Kind == EPTContainerKind::Depot;
	CardActions = BuildCellActions(Rows.IsValidIndex(PrimaryRow) && Rows[PrimaryRow].bClickable, Def && Def->IsUsable(), Def && Def->Category == EPTItemCategory::EvolutionStone,
		bOwnContainer && Def && Def->MaxStack > 1 && Item->Count > 1, bOwnContainer && Def && PTItems::CanDiscard(*Def),
		Def && Def->IsBall() && Item->Location.Kind != EPTContainerKind::Depot,
		Def && Item->Location.Kind != EPTContainerKind::Depot && GetDefault<UPTMegaphoneSettings>()->FindTier(Def->ItemId) != nullptr);
	// A second stack of the same item with room: join them (F28 of 18/10), offered just before splitting.
	if (bOwnContainer && Def && FindMergeTarget(Items, *Item, Def->MaxStack))
	{
		const int32 SplitAt = CardActions.IndexOfByKey(EPTBagCellAction::Split);
		CardActions.Insert(EPTBagCellAction::Merge, SplitAt == INDEX_NONE ? CardActions.Num() : SplitAt);
	}
	for (int32 Index = 0; Index < CardButtons.Num(); ++Index)
	{
		CardButtons[Index]->SetVisibility(CardActions.IsValidIndex(Index) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (FullActionButtons.IsValidIndex(Index))
		{
			FullActionButtons[Index]->SetVisibility(bFullScreen && CardActions.IsValidIndex(Index) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
		if (!CardActions.IsValidIndex(Index))
		{
			continue;
		}
		const TCHAR* Key = TEXT("Bag.Action.MoveBag");
		switch (CardActions[Index])
		{
		case EPTBagCellAction::Use: Key = TEXT("Bag.Action.Use"); break;
		case EPTBagCellAction::Announce: Key = TEXT("Bag.Action.Announce"); break;
		case EPTBagCellAction::Evolve: Key = TEXT("Bag.Action.Evolve"); break;
		case EPTBagCellAction::Quick1: Key = TEXT("Bag.Action.Quick1"); break;
		case EPTBagCellAction::Quick2: Key = TEXT("Bag.Action.Quick2"); break;
		case EPTBagCellAction::Quick3: Key = TEXT("Bag.Action.Quick3"); break;
		case EPTBagCellAction::Split: Key = TEXT("Bag.Action.Split"); break;
		case EPTBagCellAction::Merge: Key = TEXT("Bag.Action.Merge"); break;
		case EPTBagCellAction::Discard: Key = TEXT("Bag.Action.Discard"); break;
		case EPTBagCellAction::Throw: Key = TEXT("Bag.Action.Throw"); break;
		case EPTBagCellAction::SelectBall: Key = TEXT("Bag.Action.SelectBall"); break;
		case EPTBagCellAction::Move:
			if (Rows.IsValidIndex(PrimaryRow))
			{
				Key = Rows[PrimaryRow].ClickDestination.Kind == EPTContainerKind::Depot ? TEXT("Bag.Action.MoveDepot")
					: Rows[PrimaryRow].ClickDestination.Kind == EPTContainerKind::Backpack ? TEXT("Bag.Action.MoveBackpack") : TEXT("Bag.Action.MoveBag");
			}
			break;
		}
		CardLabels[Index]->SetText(PTBagPrivate::UI(Key));
		if (FullActionLabels.IsValidIndex(Index))
		{
			FullActionLabels[Index]->SetText(PTBagPrivate::UI(Key));
		}
	}
}

void UPTBagWidget::RefreshFullDetail(const TArray<FPTItemInstance>& Items, const FPTInventoryRules& Rules)
{
	if (!bFullScreen || !FullDetailPanel)
	{
		return;
	}
	const FPTItemInstance* Item = PTInventory::Find(Items, SelectedInstance);
	const FPTItemDefinition* Def = Item && Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
	const bool bHasItem = Item != nullptr;
	FullDetailPanel->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.85f), 22.f,
		Def ? FLinearColor(PTBagPrivate::RarityColor(Def->Rarity).R, PTBagPrivate::RarityColor(Def->Rarity).G,
			PTBagPrivate::RarityColor(Def->Rarity).B, 0.53f) : PTUIStyle::Cyan(0.3f), 1.f));
	if (!bHasItem)
	{
		FullDetailName->SetText(PTBagPrivate::UI(TEXT("Bag.Full.Empty")));
		FullDetailMeta->SetText(FText::GetEmpty());
		FullDetailDescription->SetText(FText::GetEmpty());
		FullDetailCount->SetText(FText::GetEmpty());
		FullDetailBinding->SetText(FText::GetEmpty());
		FullDetailValue->SetText(FText::GetEmpty());
		FullDetailWhere->SetText(FText::GetEmpty());
		FullDetailIcon->SetVisibility(ESlateVisibility::Collapsed);
		FullDetailInitial->SetText(FText::GetEmpty());
		return;
	}
	const FText Name = Def ? Def->GetDisplayName() : FText::AsNumber(Item->ItemId);
	FullDetailName->SetText(Name.ToUpper());
	if (Def)
	{
		FullDetailMeta->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Full.Meta")), PTBagPrivate::UI(PTBagPrivate::RarityKey(Def->Rarity)),
			PTBagPrivate::UI(PTBagPrivate::CategoryKey(Def->Category))).ToUpper());
		const TCHAR* DescriptionKey = Def->IsUsable() ? TEXT("Bag.Full.Description.Usable")
			: Def->IsBall() ? TEXT("Bag.Full.Description.Ball")
			: Def->Category == EPTItemCategory::EvolutionStone ? TEXT("Bag.Full.Description.Stone")
			: Def->IsBackpack() ? TEXT("Bag.Full.Description.Backpack") : TEXT("Bag.Full.Description.Generic");
		FFormatNamedArguments DescriptionArgs;
		DescriptionArgs.Add(TEXT("Amount"), FText::AsNumber(Def->UseAmount));
		DescriptionArgs.Add(TEXT("Multiplier"), FText::AsNumber(Def->BallMultiplier));
		DescriptionArgs.Add(TEXT("Slots"), FText::AsNumber(Def->BackpackSlots));
		DescriptionArgs.Add(TEXT("MaxStack"), FText::AsNumber(Def->MaxStack));
		// What the item is (its written description, when it has one), then what it does in numbers.
		const FText Numbers = FText::Format(PTBagPrivate::UI(DescriptionKey), DescriptionArgs);
		const FText Written = Def->GetDescription();
		FullDetailDescription->SetText(Written.IsEmpty() ? Numbers : FText::Format(FText::FromString(TEXT("{0}\n\n{1}")), Written, Numbers));
	}
	else
	{
		FullDetailMeta->SetText(FText::GetEmpty());
		FullDetailDescription->SetText(PTBagPrivate::UI(TEXT("Bag.Full.Description.Unknown")));
	}
	if (UTexture2D* Picture = PTCreatureArt::GetItemIcon(Item->ItemId))
	{
		PTBagPrivate::SetItemPicture(FullDetailIcon, Picture, 72.f);
		FullDetailIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		FullDetailInitial->SetText(FText::GetEmpty());
	}
	else
	{
		FullDetailIcon->SetVisibility(ESlateVisibility::Collapsed);
		FullDetailInitial->SetText(FText::FromString(Name.ToString().Left(1)));
	}
	FullDetailCount->SetText(FText::AsNumber(Item->Count));
	FullDetailBinding->SetText(PTBagPrivate::UI(Item->Binding == EPTBinding::Character ? TEXT("Bag.Full.Binding.Character")
		: Item->Binding == EPTBinding::Account ? TEXT("Bag.Full.Binding.Account") : TEXT("Bag.Full.Binding.Free")));
	FullDetailValue->SetText(Def && Def->Value > 0 ? FText::Format(PTBagPrivate::UI(TEXT("Bag.Full.Value.Coins")), FText::AsNumber(Def->Value))
		: PTBagPrivate::UI(TEXT("Bag.Full.Value.None")));
	FText Place = PTBagPrivate::UI(TEXT("Bag.Full.Where.Bag"));
	if (Item->Location.Kind == EPTContainerKind::Backpack)
	{
		const FPTItemInstance* Parent = PTInventory::Find(Items, Item->Location.ParentId);
		const FPTItemDefinition* ParentDef = Parent && Rules.FindItem ? Rules.FindItem(Parent->ItemId) : nullptr;
		Place = FText::Format(PTBagPrivate::UI(TEXT("Bag.Full.Where.Backpack")), ParentDef ? ParentDef->GetDisplayName() : PTBagPrivate::UI(TEXT("Bag.Tab.Backpacks")));
	}
	FullDetailWhere->SetText(FText::Format(PTBagPrivate::UI(TEXT("Bag.Full.Where.Slot")), Place, FText::AsNumber(Item->Location.Slot + 1)));
}

void UPTBagWidget::HandleRowClicked(int32 Index)
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || !Rows.IsValidIndex(Index) || !Rows[Index].bClickable)
	{
		return;
	}
	if (Rows[Index].CreatureId.IsValid())
	{
		Owner->RequestMoveCreature(Rows[Index].CreatureId, Rows[Index].bStoreCreature);
	}
	else if (Rows[Index].MailId.IsValid())
	{
		Owner->RequestClaimMail(Rows[Index].MailId);
	}
	else if (Rows[Index].AnnounceItemId > 0)
	{
		Owner->OpenMegaphoneCompose(Rows[Index].AnnounceItemId);
	}
	else if (Rows[Index].bUse)
	{
		Owner->RequestUseItem(Rows[Index].InstanceId);
	}
	else if (Rows[Index].bEvolve)
	{
		Owner->RequestEvolve(Rows[Index].InstanceId);
	}
	else
	{
		Owner->RequestMoveItem(Rows[Index].InstanceId, Rows[Index].ClickDestination);
	}
}

void UPTBagWidget::HandleItemResult(EPTItemResult Result)
{
	if (Result == EPTItemResult::Ok)
	{
		ClearMessage();
		Refresh();
		return;
	}
	const FString Key = FString::Printf(TEXT("ItemResult.%s"), *StaticEnum<EPTItemResult>()->GetNameStringByValue(static_cast<int64>(Result)));
	Message->SetText(FText::FromStringTable(PTUIStringTables::UI, Key));
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(MessageTimer, this, &ThisClass::ClearMessage, MessageSeconds, false);
	}
}

void UPTBagWidget::ClearMessage()
{
	Message->SetText(FText::GetEmpty());
}
