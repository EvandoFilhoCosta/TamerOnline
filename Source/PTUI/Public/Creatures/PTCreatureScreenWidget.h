// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTCreatureScreenWidget.generated.h"

class UBorder;
class UImage;
class UPTIndexedButton;
class UTextBlock;
struct FPTCreatureInstance;
struct FStreamableHandle;

/**
 * The team and creature screen (ui.md 5.4). It reads the replicated team and data catalog; its buttons only send the
 * existing grow, evolve and moves-panel requests. Nicknames are read only because there is no rename player action.
 */
UCLASS()
class PTUI_API UPTCreatureScreenWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Numeric UI lines are pure so locale and wording cannot drift away from their tests. */
	static FText TeamCountLine(int32 Count, int32 Capacity);
	static FText HealthLine(float Current, float Maximum);
	static FText StatLine(const FText& Label, float Value);
	static FText GrowthLine(int32 Step, int32 Maximum, int32 Cost, int32 Held, const FText& CubeName);
	static FText MoveLine(const FText& Name, int32 UpgradeLevel, int32 EquippedPosition, int32 TrainerLevel, int32 GrowthStep, bool bTaught);
	static FText EvolutionLine(int32 RequiredLevel, int32 CurrentLevel, const FText& ItemName, bool bHasItem, int32 RequiredGrowth, int32 CurrentGrowth);

	bool IsOpen() const { return bOpen; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	static constexpr int32 GrowButtonIndex = 100;
	static constexpr int32 EvolveButtonIndex = 101;
	static constexpr int32 MovesButtonIndex = 102;
	/** At a depot point: opens the creature depot's own screen. */
	static constexpr int32 DepotButtonIndex = 103;
	static constexpr int32 CloseButtonIndex = 104;
	static constexpr int32 RenameButtonIndex = 105;
	static constexpr int32 ScreenZOrder = 25;

	void BuildLayout();
	void Toggle();
	void SetOpen(bool bInOpen);
	void HandlePanelShouldClose(const UObject* Panel);
	void Refresh();
	void HandleClicked(int32 Index);
	void MoveHighlight(int32 Delta);
	void PaintHighlight();
	bool GetSelected(FPTCreatureInstance& OutRecord, int32& OutCount) const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> TeamButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> TeamFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> TeamPictures;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> TeamNames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> TeamHealthTexts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class USizeBox>> TeamHealthFills;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Portrait;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> PortraitDisc;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NicknameText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TypesText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HealthText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AttackText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DefenseText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PotentialText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GrowthText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GrowthReasonText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MovesText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EvolutionText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EvolutionReasonText;
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> GrowButton;
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> EvolveButton;
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> MovesButton;
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> DepotButton;
	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> RenameButton;
	/** The nickname box (an on-screen choice with a text; the keys on the screen on a gamepad). */
	void AskNickname();

	FGuid SelectedId;
	FGuid EvolutionItemId;
	int32 Highlight = 0;
	bool bOpen = false;
	bool bLayered = false;
	FTimerHandle RefreshTimer;
	FDelegateHandle ToggleHandle;
	FDelegateHandle PanelCloseHandle;
	TSharedPtr<FStreamableHandle> SpeciesHandle;
	TSharedPtr<FStreamableHandle> MovesHandle;
};
