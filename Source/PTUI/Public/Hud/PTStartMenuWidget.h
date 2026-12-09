// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTUI.h"
#include "PTStartMenuWidget.generated.h"

class UBorder;
class UImage;
class UPTIndexedButton;
class UTextBlock;

/** A tile of the Start menu. */
struct FPTStartTile
{
	/** Its texts are PTUI entries "Start.Tile.<Id>" and "Start.Hint.<Id>". */
	FName Id;
	EPTUIIcon Icon = EPTUIIcon::Menu;
	/** It opens something today; the others say "soon" and wait for their screen. */
	bool bWorks = false;
};

/**
 * The Start menu (ui.md 4.1, docs/UI/telas/Start.dc.html): the whole screen over the game, with who the trainer is at
 * the top, twelve tiles, and under them the quick items line (the user, 2026-10-12: where the gamepad changes what
 * the three quick slots use). Opened and closed by IA_Menu (APTPlayerController::OnMenuRequested). It only shows what
 * the game already knows and asks for what the keys ask: a tile fires the same delegate as its key.
 */
UCLASS()
class PTUI_API UPTStartMenuWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 Columns = 6;

	/** The twelve tiles, in the canvas's order (pure). */
	static const TArray<FPTStartTile>& Tiles();
	/**
	 * Where the highlight goes from Index (pure): the tiles are a grid of Columns, and one more row holds NumQuick
	 * quick slots (indices NumTiles and up). Left and right stay in the row; down from the last tile row goes to the
	 * quick slot under it (the nearest one); up from a quick slot goes back to the tile above.
	 */
	static int32 MoveIndex(int32 Index, int32 DeltaRow, int32 DeltaColumn, int32 NumTiles, int32 NumQuick);
	/** How far into the level, 0 to 100 (pure): 0 when the level needs nothing (the last one). */
	static int32 XpPercent(int64 Xp, int64 XpToNext);

	bool IsOpen() const { return bOpen; }
	int32 GetHighlight() const { return Highlight; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	static constexpr int32 CloseButtonIndex = 1000;
	static constexpr int32 ChangeCharacterIndex = 1001;
	static constexpr int32 QuitIndex = 1002;
	/** "Change character" (true) or "quit the game" (false), F25 of 18/10. */
	void LeaveGame(bool bToCharacters);
	void BuildLayout();
	void Toggle();
	void SetOpen(bool bInOpen);
	void HandlePanelShouldClose(const UObject* Panel);
	void Refresh();
	void HandleClicked(int32 Index);
	void Activate(int32 Index);
	void Paint();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LevelText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> XpText;
	UPROPERTY(Transient)
	TObjectPtr<class USizeBox> XpFill;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MoneyText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlaceText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;

	/** The tiles, then the quick slots: one index space, as MoveIndex walks it. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> Buttons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Frames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SubTexts;

	FDelegateHandle MenuHandle;
	FDelegateHandle PanelCloseHandle;
	FTimerHandle Timer;
	bool bOpen = false;
	int32 Highlight = 0;
};
