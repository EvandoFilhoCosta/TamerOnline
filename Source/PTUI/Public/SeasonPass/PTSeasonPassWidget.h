// Copyright TamerOnline. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTSeasonPassWidget.generated.h"

class UTextBlock;
class UProgressBar;
class UHorizontalBox;
class UPTIndexedButton;
class UBorder;
class UImage;

/** Pass.dc.html 12.2, provisional: free item rewards and a permanently locked premium row. */
UCLASS()
class PTUI_API UPTSeasonPassWidget : public UCommonUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void Toggle();
	void SetOpen(bool bValue);
	void ClosePanel(const UObject* Panel);
	void Click(int32 Index);
	void Refresh();
	void ClaimSelected();
	UTextBlock* Text(const FText& Value, int32 Size);
	UPTIndexedButton* Button(const FText& Value, int32 Index);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Heading;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Status;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Progress;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> Rewards;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> States;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Cards;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Icons;

	UPROPERTY(Transient)
	TObjectPtr<UPTIndexedButton> ClaimButton;

	bool bOpen = false;
	bool bLayered = false;
	int32 Page = 0;
	int32 Selected = 0;
	FName SeasonId;
	FDelegateHandle OpenHandle;
	FDelegateHandle CloseHandle;
	FTimerHandle RefreshTimer;
};
