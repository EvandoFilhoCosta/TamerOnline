// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTDexScanWidget.generated.h"

class UBorder;
class UImage;
class UPTIndexedButton;
class USizeBox;
class UTextBlock;
class UVerticalBox;
class UPTSpeciesData;

/**
 * The index's quick window (ui.md 5.2, docs/UI/telas/BestiaryWindow.dc.html): the IA_Dex tap with a creature selected
 * or in focus opens it at the right side, without pausing the game. Three tabs (what it is and where it lives; how it
 * fights; capturing it and your records); a click on another creature scans that one; its button (or the Interact
 * input) opens the full index. Reads only what this machine knows (species data, the type chart, the owner's index).
 */
UCLASS()
class PTUI_API UPTDexScanWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 NumTabs = 3;
	static constexpr int32 CloseButtonIndex = 100;
	static constexpr int32 FullButtonIndex = 101;

	/** A base stat as a bar's fill (0..1) against the strongest value shown (pure). */
	static float StatFill(float Value, float Strongest);
	/** How rare a species reads (pure; night item 35, PROVISIONAL bands of its catch rate): "DexScan.Rarity.<...>". */
	static FString RarityKey(float CatchRate);
	/** A chance (0..1) as the canvas's whole percent text (pure). */
	static FText PercentText(float Chance);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void SetOpen(bool bInOpen);
	void Refresh();
	void HandleClicked(int32 Index);
	void HandleScan();
	void HandlePanelShouldClose(const UObject* Panel);
	void ShowTab(const UPTSpeciesData& Species, int32 SpeciesId);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Number;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> PortraitDisc;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Portrait;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Name;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Types;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> TabButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> TabFrames;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Content;

	bool bOpen = false;
	int32 Tab = 0;
	int32 ShownSpeciesId = 0;
	int32 ShownTab = INDEX_NONE;
	FTimerHandle RefreshTimer;
	FDelegateHandle ScanHandle;
	FDelegateHandle CloseHandle;
};
