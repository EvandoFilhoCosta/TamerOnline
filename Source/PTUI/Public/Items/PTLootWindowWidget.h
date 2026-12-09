// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTLootWindowWidget.generated.h"

class UPTIndexedButton;
class UTextBlock;
struct FPTItemGrant;
struct FPTLootOffer;

/** One line of the loot window (ui.md 2.5). */
struct FPTLootRow
{
	FText Name;
	/** What it is, under the name (the money says where it goes). */
	FText Sub;
	/** "x2" for an item; empty for the money. */
	FText Count;
	bool bMoney = false;
	/** The item of the line (0 for the money): its picture, where this machine has one (PTCreatureArt::GetItemIcon). */
	int32 ItemId = 0;
};

/**
 * The loot window of a fainted body (ui.md 2.5): the lines that wait there (items, then the money), each with a mark,
 * and "Take all" / "Take the marked ones" / "Close". Purely a view of APTPlayerController's loot offer: the controller
 * holds the list and the marks, and the server decides what is given (Net.Action.TakeLoot).
 *
 * Input on the three devices, with no input action of its own (controles.md):
 * - mouse and touch: click or tap a line to mark it, and the buttons;
 * - every device: IA_Interact (E, D-pad down, the on-screen prompt) takes the marked lines, or everything when none
 *   is marked;
 * - gamepad: the right stick (IA_SwitchTarget) up / down picks the line, left / right marks it.
 * It closes by itself when the body is gone, emptied or out of reach. The look is the canvas's (Loot.dc.html), built
 * in code; what it still lacks is listed in ui.md section 8.
 */
UCLASS()
class PTUI_API UPTLootWindowWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** One text per line of an offer (pure, for the test): "Flame Scale x2", ..., then "+9 money". */
	static TArray<FText> BuildLines(const TArray<FPTItemGrant>& Items, int64 Money, TFunctionRef<FText(int32)> NameOf);

	/** What each line of the window shows (pure, for the test): the items in order, then the money as the last line. */
	static TArray<FPTLootRow> BuildRows(const TArray<FPTItemGrant>& Items, int64 Money, TFunctionRef<FText(int32)> NameOf);
	/** A line with its mark in front: "[x] Flame Scale x2" / "[ ] Flame Scale x2" (pure, for the test). */
	static FText FormatLine(const FText& Line, bool bMarked);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "Layout")
	FMargin ScreenPadding = FMargin(440.f, 0.f, 0.f, 150.f);

	/** While open, the window asks the controller on this timer whether its body is still there and in reach. */
	UPROPERTY(EditDefaultsOnly, Category = "Layout", meta = (ClampMin = "0.1"))
	float ValidateInterval = 0.25f;

private:
	static constexpr int32 MaxLines = 12;
	/** Button codes after the line indices. */
	static constexpr int32 TakeAllCode = 100;
	static constexpr int32 TakeMarkedCode = 101;
	static constexpr int32 CloseCode = 102;

	void BuildLayout();
	void Refresh();
	void ShowRows(const TArray<FPTLootRow>& Rows, const TArray<bool>& Marked, int32 Highlight);
	void Validate();
	void HandleClicked(int32 Code);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> LineButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> LineLabels;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UBorder>> LineMarks;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UBorder>> LineIconFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UImage>> LineIcons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> LineInitials;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> LineSubs;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> LineCounts;

	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> TakeMarkedButton;

	FTimerHandle ValidateTimer;
	/** A picture is asked for the first time it is wanted and arrives a moment later: the lines are shown again then. */
	FTimerHandle PictureTimer;
	TArray<FPTLootRow> ShownRows;
	TArray<bool> ShownMarked;
	int32 ShownHighlight = 0;
	int32 PictureTries = 0;
	FDelegateHandle OfferHandle;
};
