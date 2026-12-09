// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTLoadingWidget.generated.h"

class UProgressBar;
class UTextBlock;

/**
 * Full-screen hand-off between maps and the online character screen. It begins before travel, survives through a
 * process-local flag, and leaves only after the local pawn and its asynchronously loaded appearance are ready.
 */
UCLASS()
class PTUI_API UPTLoadingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Marks the next map as loading and immediately shows any instance in WorldContext's world. */
	static void BeginTravel(UObject* WorldContext);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildLayout();
	void ShowLoading();
	void HandlePreLoadMap(const FString& MapName);
	bool IsPlayerReady() const;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Progress;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ProgressText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TipText;

	FDelegateHandle PreLoadHandle;
	float Elapsed = 0.f;
	float ShownPercent = 0.f;
	float Fade = 1.f;
	float PreviewSeconds = 0.f;
	bool bVisibleLoading = false;
	bool bFading = false;
};
