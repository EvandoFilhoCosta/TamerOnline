// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTDialogueWidget.generated.h"

class UEditableTextBox;
class UImage;
class UPTOnScreenKeyboard;
class UPTIndexedButton;
class UTextBlock;

/**
 * The choice box (the dialogue of ui.md; a placeholder layout built in code until the canvas screen is imported): who
 * speaks, what is said, and one button per answer. Purely a view of the dialogue of APTPlayerController (OpenDialogue /
 * PickDialogueOption); it decides nothing.
 *
 * Input on the three devices, with no input action of its own (controles.md): mouse and touch click or tap an answer;
 * on the gamepad the open box takes the pad as a list panel (right stick picks, Interact answers).
 */
UCLASS()
class PTUI_API UPTDialogueWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxOptions = 6;

	/** The next answer to highlight from Current by Delta, wrapping (pure; PT.UI.Dialogue.Highlight). */
	static int32 NextHighlight(int32 Current, int32 Delta, int32 NumOptions);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void Refresh();
	void HandleClicked(int32 Index);

	UFUNCTION()
	void HandleTextChanged(const FText& Text);

	/** Shown when the dialogue asks for a short text (a nickname). The keyboard types; a gamepad can't yet. */
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> TextBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Speaker;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Body;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> Buttons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> Labels;

	/** The keyboard on the screen while the box asks for a text and the player uses a gamepad. */
	UPROPERTY(Transient)
	TObjectPtr<UPTOnScreenKeyboard> Keyboard;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> OptionIcons;

	int32 Highlight = 0;
	bool bHasPad = false;
	/** The gamepad is on the keyboard (else on the answers). */
	bool bInKeys = false;
	void TypeKey(TCHAR Char);

public:
	/** How far from the foot of the screen the box sits: above the move bar's block and its quick items. */
	static constexpr float BottomPadding = 296.f;

private:
	/** Which answers wear the gold look now (a style is only set when that changes). */
	TArray<bool> LitButtons;
	FDelegateHandle ChangedHandle;
};
