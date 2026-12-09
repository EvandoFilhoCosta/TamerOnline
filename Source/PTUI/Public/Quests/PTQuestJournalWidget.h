// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTQuestJournalWidget.generated.h"

class UBorder;
class UPTIndexedButton;
class UScrollBox;
class UTextBlock;
class UVerticalBox;
struct FPTQuestDef;

/** One line of the journal (pure; the tests build them too). */
struct FPTJournalLine
{
	FName Id;
	int32 Kind = 0;
	int32 Count = 0;
	int32 Needed = 1;
	bool bDone = false;
};

/**
 * The quest journal (ui.md 7.2, docs/UI/telas/Quests.dc.html; "a rever": PROVISIONAL): a full screen from the Start menu's
 * Quests (and Achievements) tile. Filters by kind with a colour each (LB / RB on the pad), the open quests first then
 * the done ones, and the chosen one's goal, progress and rewards. Reads the owner's replicated quest states and the
 * quest list of [/Script/PTGameplay.PTQuestSettings]; it changes nothing.
 */
UCLASS()
class PTUI_API UPTQuestJournalWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 NumFilters = 4; // all, main, side, achievements
	static constexpr int32 CloseButtonIndex = 1000;
	static constexpr int32 FilterButtonBase = 2000;
	static constexpr int32 ScreenZOrder = 25;

	/**
	 * The journal's lines for Filter (0 all, 1 main, 2 side, 3 achievements): the quests already open or done (a
	 * quest whose requirement is not done yet is not shown), open ones first, in the list's order (pure).
	 */
	static TArray<FPTJournalLine> BuildLines(const TArray<FPTQuestDef>& Quests, TFunctionRef<bool(FName)> IsDone,
		TFunctionRef<int32(FName)> CountOf, int32 Filter);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void SetOpen(bool bInOpen, int32 InFilter);
	void Refresh();
	void HandleClicked(int32 Index);
	void HandlePanelShouldClose(const UObject* Panel);
	void ShowDetail(const FPTJournalLine* Line);
	void Watch(bool bOn);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Summary;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> FilterButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> FilterFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> FilterLabels;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> List;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailMeta;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailGoal;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailProgress;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailRewards;

	bool bOpen = false;
	int32 Filter = 0;
	int32 Selected = 0;
	TArray<FPTJournalLine> Lines;
	FDelegateHandle OpenHandle;
	FDelegateHandle CloseHandle;
	FDelegateHandle QuestsHandle;
	TWeakObjectPtr<class UPTQuestComponent> WatchedQuests;
	bool bLayered = false;
};
