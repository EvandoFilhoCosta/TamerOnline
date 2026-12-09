// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Items/PTItemTypes.h"
#include "PTBagWidget.generated.h"

class UPTIndexedButton;
class UPTInventoryComponent;
class UBorder;
class UImage;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;
class USizeBox;
class UScrollBox;
class UOverlay;

enum class EPTBagPane : uint8
{
	Bag,
	Depot,
	Other,
};

/** One line of the bag panel: what it shows and what a click on it asks for. */
struct FPTBagRow
{
	FText Label;
	/** The item of the row (invalid: a header line, not clickable). */
	FGuid InstanceId;
	/** Where a click sends the item (bValid false: nothing to do). */
	FPTItemLocation ClickDestination;
	bool bClickable = false;
	bool bIndented = false;
	/** A mail line: a click claims this mail (APTPlayerController::RequestClaimMail). */
	FGuid MailId;
	/** A "use on your creature" line under a usable item: a click asks to use InstanceId. */
	bool bUse = false;
	/** A creature line at a depot point: a click stores it in the creature depot (bStoreCreature) or withdraws it. */
	FGuid CreatureId;
	bool bStoreCreature = false;
	/** An "evolve your creature" line under an evolution stone: a click asks to evolve with InstanceId. */
	bool bEvolve = false;
	/** An "announce" line under a megaphone (ui.md 2.8): a click opens the announcement box for this item id. */
	int32 AnnounceItemId = 0;
	/** A section title (the depot, the mail): not clickable, drawn brighter. */
	bool bHeader = false;
	/** Visual pane only; the request still comes exclusively from ClickDestination. */
	EPTBagPane Pane = EPTBagPane::Bag;
};

/** An action offered by an item cell. It only describes an existing player request; it never decides a rule. */
enum class EPTBagCellAction : uint8
{
	Move,
	Use,
	Evolve,
	Quick1,
	Quick2,
	Quick3,
	/** Part of the stack into a new one (a choice: one, or half). */
	Split,
	/** Throw it away (a choice, then Net.Action.DiscardItem). */
	Discard,
	/** A ball: the bag closes and the ball's aim starts with this kind (F07, F29 of 18/10). */
	Throw,
	/** A ball: the ball key (Q) throws this kind from now on. */
	SelectBall,
	/** Onto another stack of the same item in the same container (Net.Action.MoveItem merges; F28 of 18/10). */
	Merge,
	/** A megaphone: the announcement box (ui.md 2.8). */
	Announce,
};

/** What a cell of the bag's grid shows (the owner, 18/10: the capacity is visible). */
enum class EPTBagCellState : uint8
{
	Item,
	/** A free place of the bag. */
	Empty,
	/** A place the bag can still be grown to (an expansion item). */
	Locked,
	Hidden,
};

/**
 * The bag panel (M3, docs/gdd/itens.md §9): a minimal, functional list built in code, opened and closed by IA_Bag
 * (B, the gamepad Menu button, the touch "Bag" button). It shows the wallet, the bag's items and each backpack's
 * contents. A click or tap on an item asks the server to move it (APTPlayerController::RequestMoveItem): from the bag
 * into the first backpack with room, from a backpack back to the bag. The server decides; a refusal shows a short
 * text. Reads the owner's replicated items; refreshes when they change. Gamepad: it opens and reads; moving items with
 * a gamepad (2026-10-07): the panel takes the pad while open (APTPlayerController::PushUiList): the right stick up /
 * down picks a line and Interact uses it, so items, mails and the creature depot work without a pointer. The final
 * look comes with the UI chapter.
 */
UCLASS()
class PTUI_API UPTBagWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** The rows for a set of items (pure, for the test): bag items in slot order, a backpack followed by its contents. */
	static TArray<FPTBagRow> BuildRows(const TArray<FPTItemInstance>& Items, const struct FPTInventoryRules& Rules);

	/**
	 * The whole panel: the bag rows, then (with the depot open) the depot's items, then the mails. With the depot open a
	 * click on a bag or backpack item sends it to the depot, and a click on a depot item brings it to the bag. A click
	 * on a mail claims it.
	 */
	static TArray<FPTBagRow> BuildAllRows(const TArray<FPTItemInstance>& Items, const TArray<FPTMailMessage>& Mails, bool bDepotOpen, const struct FPTInventoryRules& Rules);

	/**
	 * The creature depot's lines, shown at a depot point (M4; pure, for the test): a title with the count, one "store"
	 * line per creature of the team (none when the team has a single creature) and one "withdraw" line per stored one.
	 */
	static TArray<FPTBagRow> BuildCreatureRows(const TArray<struct FPTCreatureInstance>& Team, const TArray<struct FPTCreatureInstance>& Depot, int32 DepotCapacity,
		TFunctionRef<FText(int32)> NameOf);

	/** All is zero; the remaining indices follow the category tabs drawn by the bag. */
	static int32 CategoryTab(EPTItemCategory Category);
	/** Pure presentation helpers used by the two compact panes. */
	static EPTBagPane PaneForRow(const FPTBagRow& Row) { return Row.Pane; }
	/** Rows whose item is still physically in Pane; reusable cells never retain an item moved to the other pane. */
	static TArray<FPTBagRow> PickPaneRows(const TArray<FPTBagRow>& InRows, const TArray<FPTItemInstance>& Items, EPTBagPane Pane);
	static bool ShowsInSmallCategory(EPTBagPane Pane, EPTItemCategory Category, int32 CategoryIndex);
	/** Pure description of the existing requests that a selected cell can offer. */
	static TArray<EPTBagCellAction> BuildCellActions(bool bCanMove, bool bCanUse, bool bCanEvolve, bool bCanSplit = false, bool bCanDiscard = false, bool bIsBall = false, bool bIsMegaphone = false);
	/** The first empty slot of the container Of is in (its kind and parent), or INDEX_NONE. */
	static int32 FirstFreeSlot(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Of, const struct FPTInventoryRules& Rules);
	/** Another stack Item can join (pure): same item and binding, same container, room left; null without one. */
	static const FPTItemInstance* FindMergeTarget(const TArray<FPTItemInstance>& Items, const FPTItemInstance& Item, int32 MaxStack);
	/** Pure ten-column navigation used by the full-screen bag. */
	static int32 MoveFullSelection(int32 Index, int32 DeltaRow, int32 DeltaColumn, int32 Count, int32 Columns = 10);
	/** The side bag's columns after its grip was dragged Pixels to the left (pure; negative = to the right), 4 to 8. */
	static int32 SideColumnsAfterDrag(int32 StartColumns, float Pixels, float CellPitch);
	/**
	 * The cell at Index (pure): the items first; on the "all" page then the free places up to Capacity and the locked
	 * ones up to MaxSlots; a category page shows only its items.
	 */
	static EPTBagCellState CellState(int32 Index, int32 NumItems, int32 Capacity, int32 MaxSlots, bool bAllPage);

	/** What the panel shows now and the gamepad's line (the acceptance battery walks the list like a player would). */
	bool IsOpen() const { return bOpen; }
	const TArray<FPTBagRow>& GetRows() const { return Rows; }
	int32 GetHighlight() const { return Highlight; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	// Dragging with the mouse (itens.md §9): from a cell of the bag or the item depot, dropped on the other pane, on
	// another stack, or on a quick slot of the move bar (UPTMoveBarWidget). A click without a drag stays a click.
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	FMargin ScreenPadding = FMargin(0.f, 0.f, 24.f, 0.f);

	/** The side bag's width in columns (the owner, 18/10: its edge is dragged on PC); kept in GameUserSettings. */
	int32 SideColumns = 5;
	bool bResizing = false;
	float ResizeStartX = 0.f;
	int32 ResizeStartColumns = 5;
	UPROPERTY(Transient)
	TObjectPtr<class UWidget> ResizeGrip;

	/** While open, the panel also refreshes on this timer (the PlayerState and its items may arrive late). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0.1"))
	float RefreshInterval = 0.5f;

	/** How long a refusal text stays (s). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0"))
	float MessageSeconds = 3.f;

	/** Compatibility/debug view: draw all legacy rows as well as the grid. The row model and gamepad path always remain active. */
	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	bool bShowLegacyRows = false;

private:
	static constexpr int32 MaxRows = 48;
	/** The gamepad's line. */
	int32 Highlight = 0;

	void BuildLayout();
	void Toggle();
	void ToggleFull();
	void SetOpen(bool bInOpen, bool bInFullScreen);
	void Refresh();
	void HandleRowClicked(int32 Index);
	void HandleCellClicked(int32 Index);
	void HandleTabClicked(int32 Index);
	void HandleCardAction(int32 Index);
	void RefreshGrid(const TArray<FPTItemInstance>& Items, const struct FPTInventoryRules& Rules);
	void RefreshCard(const TArray<FPTItemInstance>& Items, const struct FPTInventoryRules& Rules);
	void RefreshFullDetail(const TArray<FPTItemInstance>& Items, const struct FPTInventoryRules& Rules);
	void MoveFullHighlight(int32 DeltaRow, int32 DeltaColumn);
	int32 FindPrimaryRow(const FGuid& InstanceId) const;
	/** Gamepad: the next clickable line up (-1) or down (+1), wrapping. */
	void MoveHighlight(int32 Delta);
	void HandleItemResult(EPTItemResult Result);
	void HandleDepotChanged();
	void ClearMessage();
	void ApplyPresentation(bool bDepotOpen);
	UPTInventoryComponent* GetInventory() const;
	void FillGrid(const TArray<FPTItemInstance>& Items, const struct FPTInventoryRules& Rules, EPTBagPane Pane,
		TArray<TObjectPtr<UPTIndexedButton>>& Buttons, TArray<TObjectPtr<UBorder>>& Frames, TArray<TObjectPtr<UImage>>& Icons,
		TArray<TObjectPtr<UTextBlock>>& Initials, TArray<TObjectPtr<UTextBlock>>& Counts, TArray<TObjectPtr<UTextBlock>>& Names,
		TArray<FGuid>& Instances);
	void HandleDepotCellClicked(int32 Index);
	void HandleCloseClicked(int32 Index);
	void HandlePanelShouldClose(const UObject* Panel);
	/** The visible cell of Buttons under a screen position, or INDEX_NONE. */
	static int32 CellAt(const TArray<TObjectPtr<UPTIndexedButton>>& Buttons, const FVector2D& ScreenPosition);
	const TArray<FPTItemInstance>& GetShownItems() const;
	void AskSplit(const FPTItemInstance& Item, const struct FPTItemDefinition* Def);
	void AskDiscard(const FPTItemInstance& Item, const struct FPTItemDefinition* Def);
	void ShowMessage(const FText& Text);
	FGuid DragCandidate;
	bool bDragCandidateFromDepot = false;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Title;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Wallet;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Message;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> FullCanvas;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullCapacity;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullWallet;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> FullGridScroll;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> FullTabButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> FullTabFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> FullTabLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> FullCellButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> FullCellFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> FullCellIcons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> FullCellInitials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> FullCellCounts;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> FullDetailPanel;

	UPROPERTY(Transient)
	TObjectPtr<UImage> FullDetailIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailInitial;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailName;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailMeta;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailDescription;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailCount;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailBinding;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailValue;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FullDetailWhere;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> FullActionButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> FullActionLabels;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Veil;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> PanelSize;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> DepotPane;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DepotTitle;

	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> Grid;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Card;

	UPROPERTY(Transient)
	TObjectPtr<UImage> CardIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CardInitial;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CardName;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> TabButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> TabFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> CellButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> CellFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> CellIcons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CellInitials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CellCounts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CellNames;

	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> DepotGrid;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> DepotCellButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> DepotCellFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> DepotCellIcons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> DepotCellInitials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> DepotCellCounts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> DepotCellNames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> CardButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CardLabels;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> RowButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> RowLabels;

	TArray<FPTBagRow> Rows;
	TArray<FGuid> GridInstances;
	TArray<FGuid> DepotGridInstances;
	TArray<EPTBagCellAction> CardActions;
	TArray<FPTItemInstance> PreviewItems;
	FGuid SelectedInstance;
	int32 SelectedTab = 0;
	bool bOpen = false;
	bool bFullScreen = false;
	bool bPreview = false;
	bool bDepotPreview = false;
	FTimerHandle RefreshTimer;
	FTimerHandle MessageTimer;
	FDelegateHandle ToggleHandle;
	FDelegateHandle FullToggleHandle;
	FDelegateHandle ResultHandle;
	FDelegateHandle DepotHandle;
	FDelegateHandle PanelCloseHandle;
};
