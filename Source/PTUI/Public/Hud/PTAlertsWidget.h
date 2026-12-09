// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Framework/PTPlayerController.h"
#include "PTAlertsWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;

/**
 * The notices of screen 2.7 of the canvas: the ribbon at the top (a message from the server, an event, maintenance or
 * the staff), the side notices that leave by themselves, and the name of a place when the trainer walks into it.
 * Purely a view of APTPlayerController::OnAnnouncement and OnToast; it has no input.
 */
UCLASS()
class PTUI_API UPTAlertsWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** The tutorial's key for a quest on a device (0 keyboard and mouse, 1 gamepad, 2 touch): "Quest.<Id>.Hint.<KBM|Pad|Touch>". */
	static FString HintKey(FName QuestId, int32 Device);
	/** Whether the tutorial still speaks at this trainer level (pure). */
	static bool ShowsTutorial(int32 TrainerLevel, int32 MaxLevel) { return MaxLevel > 0 && TrainerLevel <= MaxLevel; }

	/** The PTUI key of the ribbon's tag (pure). */
	static FString AnnounceTagKey(EPTAnnounceKind Kind);
	/** The colour of who speaks (pure): gold server, cyan event, red maintenance, purple staff. */
	static FLinearColor AnnounceColor(EPTAnnounceKind Kind);
	/** The colour of a side notice's mark (pure). */
	static FLinearColor ToastColor(EPTToastKind Kind);
	/** What a tracked quest's line reads (pure): its goal, with "· 3/5" when it asks for more than one. */
	static FText QuestLine(const FText& Goal, int32 Count, int32 Needed);
	/** What to tell the player about a quest that changed (pure): 0 nothing, 1 it moved, 2 it is done. */
	static int32 QuestNotice(int32 OldCount, bool bOldDone, int32 NewCount, bool bNewDone);
	/** Which notices stay (pure): not the ones whose time is over, and only the newest Max of the rest. */
	static TArray<int32> KeptToasts(const TArray<double>& Until, double Now, int32 Max);

	static constexpr int32 MaxToasts = 4;
	static constexpr double ToastSeconds = 6.0;
	static constexpr double RibbonSeconds = 10.0;
	static constexpr double ZoneSeconds = 3.5;
	/** The tracker shows the first open main quest and the first open side quest. */
	static constexpr int32 NumTracked = 2;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void Refresh();
	void HandleToast(const FPTToast& Toast);
	void HandleAnnouncement(EPTAnnounceKind Kind, const FText& Message);
	void HandleLoot(const TArray<FPTItemGrant>& Items, int64 Money, int32 MailedUnits);
	void RefreshQuests(double Now);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Ribbon;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> RibbonTag;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RibbonTagText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RibbonText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ZoneTitle;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Cards;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> CardMarks;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CardTitles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CardBodies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UProgressBar>> CardTimers;

	// The quest tracker (screen 7.2, provisional): a card for the main quest and one for a side quest.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> QuestCards;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> QuestTitles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> QuestGoals;

	/** The tutorial's line: how to do it, on the device in use (the first minutes only). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> QuestHints;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UProgressBar>> QuestBars;

	/** What was last seen of each quest (count, done), to tell the player what changed. */
	TMap<FName, TPair<int32, bool>> SeenQuests;
	double QuestNoticesFrom = 0.0;

	// The side notices on screen, oldest first; Until runs in step with it.
	TArray<FPTToast> Toasts;
	TArray<double> ToastUntil;
	double RibbonUntil = 0.0;
	double ZoneUntil = 0.0;
	FString LastZone;

	FTimerHandle Timer;
	FDelegateHandle ToastHandle;
	FDelegateHandle AnnounceHandle;
	FDelegateHandle LootHandle;
};
