// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTFaintWidget.generated.h"

class UTextBlock;

/**
 * The trainer fainted (ui.md 5.8, docs/UI/telas/Faint.dc.html): a card over the game while the server counts down to
 * the respawn. It only shows what the server said (APTPlayerController::OnTrainerFainted): where the trainer comes
 * back, the experience lost, that no item is lost, and the seconds left. No input: there is nothing to choose.
 */
UCLASS()
class PTUI_API UPTFaintWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** The String Table key and the number of the experience line: "Faint.Xp" with the amount, or "Faint.XpNone". */
	static FString XpLineKey(int64 XpLost);
	/** The seconds shown while Remaining is left: the next whole second, never below 1 while the card is up. */
	static int32 SecondsShown(float Remaining);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void HandleFainted(int64 XpLost, float RespawnSeconds);
	void Refresh();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlaceText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> XpText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountNumber;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;

	FDelegateHandle FaintedHandle;
	FTimerHandle Timer;
	double EndTime = 0.0;
};
