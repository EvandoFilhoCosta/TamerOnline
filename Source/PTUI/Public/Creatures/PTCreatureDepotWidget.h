// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTCreatureDepotWidget.generated.h"

class UBorder;
class UImage;
class UPTIndexedButton;
class UTextBlock;
struct FPTCreatureInstance;
struct FStreamableHandle;
enum class EPTCreatureMoveResult : uint8;

/** The creature depot screen (ui.md 5.6): team and depot grids, available only while the depot point is in reach. */
UCLASS()
class PTUI_API UPTCreatureDepotWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static FText CountLine(int32 Count, int32 Capacity);
	static FText CardMetaLine(const FText& Species, int32 GrowthStep, bool bShiny);
	bool IsOpen() const { return bOpen; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	static constexpr int32 TeamButtonBase = 0;
	static constexpr int32 DepotButtonBase = 1000;
	static constexpr int32 MoveButtonIndex = 2000;
	static constexpr int32 EvolveButtonIndex = 2003;
	static constexpr int32 ItemsButtonIndex = 2001;
	static constexpr int32 CloseButtonIndex = 2002;
	static constexpr int32 ScreenZOrder = 26;

	void BuildLayout();
	void HandleDepotToggle();
	void SetOpen(bool bInOpen);
	void HandlePanelShouldClose(const UObject* Panel);
	void Refresh();
	void HandleClicked(int32 Index);
	void HandleMoveResult(EPTCreatureMoveResult Result, int32 SpeciesId);
	void MoveHighlight(int32 Delta);
	void PaintHighlight();
	bool FindSelected(FPTCreatureInstance& OutRecord, bool& bOutFromTeam) const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TeamCountText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DepotCountText;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> TeamButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> TeamFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> TeamPictures;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> TeamNames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> DepotButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> DepotFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> DepotPictures;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> DepotNames;
	UPROPERTY(Transient)
	TObjectPtr<UImage> CardPicture;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> CardDisc;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CardName;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CardMeta;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MoveButtonText;
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> MoveButton;
	/** Evolve the selected creature where it is (the depot too, 2026-10-14); the server answers. */
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> EvolveButton;
	/** The bag's item the selected creature's evolution needs, when it has one. */
	FGuid EvolveItemId;

	FGuid SelectedId;
	bool bSelectedFromTeam = true;
	bool bOpen = false;
	bool bPreview = false;
	bool bLayered = false;
	int32 Highlight = 0;
	FTimerHandle RefreshTimer;
	FDelegateHandle ToggleHandle;
	FDelegateHandle ResultHandle;
	FDelegateHandle PanelCloseHandle;
	TSharedPtr<FStreamableHandle> SpeciesHandle;
};
