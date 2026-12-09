// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTOptionsSubsystem.h"
#include "PTOptionsWidget.generated.h"

class UBorder;
class UVerticalBox;
class UScrollBox;
class IInputProcessor;
class USlider;
class UTextBlock;

/** The code-built options panel opened by the Start menu. */
UCLASS()
class PTUI_API UPTOptionsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowControls(bool bOpen = true);
	bool HandleControlKey(FKey Key);
	bool IsWaitingForKey() const { return WaitingRow != INDEX_NONE; }
	static constexpr int32 NumRows = 7;
	static int32 MoveRow(int32 Row, int32 Delta);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void BuildControls();
	void PaintControls();
	void PickControl(int32 Row, bool bKeyboardOnly = false);
	void SelectPage(bool bControls);
	void Toggle();
	void SetOpen(bool bOpen);
	void HandlePanelShouldClose(const UObject* Panel);
	void ChangeRow(int32 Row, int32 Direction);
	void HandleClicked(int32 Index);
	void ApplyOptions();
	void Paint();

	UFUNCTION()
	void HandleMasterChanged(float Value);
	UFUNCTION()
	void HandleMusicChanged(float Value);
	UFUNCTION()
	void HandleEffectsChanged(float Value);
	UFUNCTION()
	void HandleUiScaleChanged(float Value);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> RowFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ValueTexts;
	UPROPERTY(Transient)
	TObjectPtr<USlider> MasterSlider;
	UPROPERTY(Transient)
	TObjectPtr<USlider> MusicSlider;
	UPROPERTY(Transient)
	TObjectPtr<USlider> EffectsSlider;
	UPROPERTY(Transient)
	TObjectPtr<USlider> UiScaleSlider;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> SettingsPage;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ControlsPage;
	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> ControlsScroll;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ControlsHint;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ControlKeys;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> ControlFrames;
	TSharedPtr<IInputProcessor> InputCapture;
	bool bControlsPage = false;
	bool bKeyboardOnlyWaiting = false;
	int32 ControlHighlight = 0;
	int32 WaitingRow = INDEX_NONE;
	FPTOptions Draft;
	FDelegateHandle ToggleHandle;
	FDelegateHandle PanelCloseHandle;
	int32 Highlight = 0;
	bool bPainting = false;
};
