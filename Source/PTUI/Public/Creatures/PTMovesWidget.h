// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTMovesWidget.generated.h"

class UPTIndexedButton;
class UPTMoveUpgradeSettings;
class UTextBlock;
struct FPTCreatureInstance;
struct FPTSpeciesMove;
struct FStreamableHandle;

/** What activating a line of the moves panel asks for. */
enum class EPTMovesRowAction : uint8
{
	None,
	/** Opens or closes the move's own lines (upgrade, undo, slots). */
	SelectMove,
	Upgrade,
	UpgradeA,
	UpgradeB,
	Refund,
	/** Puts the move in Slot (0-5). */
	Equip,
	/** Empties the slot the move is in. */
	Unequip,
	PreviousCreature,
	NextCreature,
	/** Asks for the evolution that needs no item, only the trainer's level (Net.Action.Evolve with no item). */
	Evolve,
	/** Spends elemental cubes on the creature's next growth step. */
	Grow,
};

/** One line of the moves panel. */
struct FPTMovesRow
{
	FText Label;
	EPTMovesRowAction Action = EPTMovesRowAction::None;
	int32 MoveId = 0;
	/** Equip: the slot asked for. A move line: the slot it is in, or INDEX_NONE. */
	int32 Slot = INDEX_NONE;
	/** A move line of the selected move, or one of its own lines. */
	bool bSelected = false;
	/** A move the trainer's level doesn't allow yet (the lock). */
	bool bLocked = false;
};

/**
 * The moves of one creature of the team (golpes.md; the minimal version of the creature screen, ui.md 5.4): what it
 * knows, what is on the bar, each move's upgrades, and the creature's upgrade points. Opened and closed by IA_Moves
 * (K, the left stick's click, the touch "Moves" button). Activating a move opens its own lines: upgrade (with the two
 * paths where the level has a choice), undo the upgrades, put it in slot 2 to 6, take it off the bar. Purely a view:
 * every line sends the request the console commands sent (Net.Action.UpgradeMove / RefundMove / EquipMove) and the
 * server answers on the HUD.
 *
 * Input on the three devices: click or tap a line; on the gamepad the panel takes the pad while open
 * (APTPlayerController::PushUiList): the right stick up / down picks the line, left / right changes the creature,
 * Interact activates. A placeholder list built in code; the final look comes with the UI stage.
 */
UCLASS()
class PTUI_API UPTMovesWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * The panel's lines for one creature (pure, for the test): one per move it knows (KnownMoves, in list order), the
	 * selected move followed by its own lines, then "previous / next creature" when the team has more than one.
	 */
	static TArray<FPTMovesRow> BuildRows(const FPTCreatureInstance& Record, TConstArrayView<FPTSpeciesMove> KnownMoves, int32 TrainerLevel, int32 SelectedMoveId,
		bool bSeveralCreatures, const UPTMoveUpgradeSettings& Settings, TFunctionRef<FText(int32)> MoveName);

	/**
	 * The line of an evolution that needs no item (pure): "Evolve" once the trainer's level allows it, else a locked
	 * line that says the level. The server checks again (PTEvolution::TryEvolve).
	 */
	static FPTMovesRow MakeEvolveRow(int32 MinTrainerLevel, int32 TrainerLevel);
	/** The growth line below the creature header (pure). */
	static FPTMovesRow MakeGrowthRow(int32 Step, int32 MaxSteps, int32 Cost, int32 Have, const FText& CubeName);

	bool IsOpen() const { return bOpen; }
	/** What the panel shows now and the gamepad's line (the acceptance battery walks the list like a player would). */
	const TArray<FPTMovesRow>& GetRows() const { return Rows; }
	int32 GetHighlight() const { return Highlight; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	FMargin ScreenPadding = FMargin(24.f, 0.f, 0.f, 0.f);

	/** While open, the panel also refreshes on this timer (the team and its records may arrive late). */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0.1"))
	float RefreshInterval = 0.5f;

private:
	static constexpr int32 MaxRows = 28;

	void BuildLayout();
	void Toggle();
	void HandlePanelShouldClose(const UObject* Panel);
	void Refresh();
	void HandleRowClicked(int32 Index);
	void HandleCloseClicked(int32 Index);
	void MoveHighlight(int32 Delta);
	void ChangeCreature(int32 Delta);
	/** The creature the panel shows (CreatureId, else the one that is out, else the first), or null. */
	bool FindCreature(FPTCreatureInstance& OutRecord, int32& OutCount) const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Title;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> RowButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> RowLabels;

	/** A move line shows the icon of the move's type before its text (UPTCombatSettings::TypeIcons). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UImage>> RowIcons;
	TSharedPtr<struct FStreamableHandle> IconsHandle;

	TArray<FPTMovesRow> Rows;
	FGuid CreatureId;
	int32 SelectedMoveId = 0;
	int32 Highlight = 0;
	bool bOpen = false;
	FTimerHandle RefreshTimer;
	FDelegateHandle ToggleHandle;
	FDelegateHandle PanelCloseHandle;
	TSharedPtr<FStreamableHandle> SpeciesHandle;
	TSharedPtr<FStreamableHandle> MovesHandle;
};
