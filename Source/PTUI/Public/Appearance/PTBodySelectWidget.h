// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTBodySelectWidget.generated.h"

class UButton;
class UPanelWidget;
class UTextBlock;

/**
 * The simple M/F pick screen (Vol. 1 ch. 12; the real login screen comes in Vol. 4). One button per body in the
 * appearance catalog; a click asks the server through APTPlayerController::RequestSelectBody. The controller removes
 * the screen once the choice replicates.
 * Layout: a WBP child can provide ButtonBox (and Title). Without one (the class used directly, as now), a placeholder
 * layout is built in code. No tick.
 */
UCLASS()
class PTUI_API UPTBodySelectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Asks the server for this body and disables the buttons until it answers. */
	void SelectBody(uint8 BodyId);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Receives one button per body. */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Body Select")
	TObjectPtr<UPanelWidget> ButtonBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Body Select")
	TObjectPtr<UTextBlock> Title;

	/** Buttons stay disabled this long after a click, then come back if the screen is still open (a refused pick). */
	UPROPERTY(EditDefaultsOnly, Category = "Body Select", meta = (ClampMin = "0.1"))
	float RetryDelay = 2.f;

private:
	void BuildPlaceholderLayout();
	void AddBodyButtons();
	void SetButtonsEnabled(bool bEnabled);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> Buttons;

	/** One click handler per button (UButton::OnClicked has no parameters, so each handler knows its body). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> ClickHandlers;

	FTimerHandle RetryTimer;
};
