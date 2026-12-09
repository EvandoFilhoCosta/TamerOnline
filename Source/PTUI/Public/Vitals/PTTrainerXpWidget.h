// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTTrainerXpWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;
class AActor;

/**
 * The trainer's level and experience, as screen 2.1 of the canvas draws them: the thin bar along the foot of the screen
 * and, at its left end, the pill with the level in a gold disc and "Trainer · 6,240 / 10,000 XP · 62%". Purely a view
 * of APTPlayerState (TrainerLevel, TrainerXp, GetXpToNextLevel); it has no input.
 */
UCLASS()
class PTUI_API UPTTrainerXpWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** The pill's text (pure): experience, what the level asks for and the whole percent; "last level" when Need is 0. */
	static FText FormatXp(int64 Xp, int64 Need);
	/** The whole percent shown, never 100 while the level is not complete (pure). */
	static int32 Percent(int64 Xp, int64 Need);
	/** The experience gained between two looks at the same level (pure): 0 when it did not grow or the level changed. */
	static int64 GainShown(int32 OldLevel, int64 OldXp, int32 NewLevel, int64 NewXp);
	/** How long the level-up card and the gain stay (s). */
	static constexpr double CardSeconds = 6.0;
	static constexpr double GainSeconds = 2.5;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void Refresh();

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Bar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LevelText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> XpText;

	// Screen 2.6: the small card over the pill when the level goes up, and the "+380 XP" by the bar for a gain.
	UPROPERTY(Transient)
	TObjectPtr<UBorder> LevelCard;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CardLevel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GainText;

	int32 LastLevel = 0;
	int64 LastXp = 0;
	int64 LastNeed = 0;
	TWeakObjectPtr<AActor> RecentTarget;
	double CardUntil = 0.0;
	double GainUntil = 0.0;

	FTimerHandle Timer;
};
