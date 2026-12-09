// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTOnScreenKeyboard.generated.h"

class UPTIndexedButton;
class UTextBlock;
class UUniformGridPanel;

/**
 * A keyboard drawn on the screen, for typing a name with the gamepad (ui.md: names on the controller): letters, a
 * space, the case switch and erase. The host widget moves it with its list handler (Move / Side / Press) and gets
 * every key through OnKey; mouse and touch may click the keys too. Built in code; tick off.
 */
UCLASS()
class PTUI_API UPTOnScreenKeyboard : public UUserWidget
{
	GENERATED_BODY()

public:
	/** A key was pressed: a character to add, or 0 for erase. */
	TFunction<void(TCHAR)> OnKey;

	/** Moves the lit key a row up or down; false when that leaves the keyboard (the host moves on). */
	bool Move(int32 DeltaRow);
	/** Moves the lit key along its row, wrapping. */
	void Side(int32 DeltaColumn);
	/** Presses the lit key. */
	void Press();
	/** Whether a key is lit (the gamepad is on the keyboard). */
	void SetLit(bool bInLit);
	/** Starts on the first row (true) or the last (false). */
	void Enter(bool bFromTop);

	/** The keys' layout (pure, for tests): row by row; "\b" erases, "^" switches case, " " is the space. */
	static const TArray<TArray<FString>>& Layout();
	/** The character a letter key types in the case in use. */
	static TCHAR KeyChar(const FString& Key, bool bUpper);

protected:
	virtual void NativeOnInitialized() override;

private:
	void BuildLayout();
	void HandleClicked(int32 Index);
	void Paint();

	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> Grid;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> Keys;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> Labels;

	int32 Row = 0;
	int32 Column = 0;
	bool bUpper = true;
	bool bLit = false;
};
