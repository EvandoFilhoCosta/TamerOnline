// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Economy/PTMarket.h"
#include "PTMarketWidget.generated.h"

class UBorder;
class UTextBlock;
class UWrapBox;
class UHorizontalBox;

/**
 * The Market's screen (week list item 6; the look of canvas 8.5 PlayerShop, PROVISIONAL: the Market has no canvas of
 * its own yet). Three tabs: Buy (the open lines, the cheapest first), Sell (what this character may list: count, price,
 * the fee and what comes back) and My lines (take one back). It only shows: every request is Net.Action.Market* and
 * every answer comes through APTPlayerController::OnMarket. Gamepad: up / down / left / right pick a cell, LB / RB the
 * tab, A the main button; on Sell left / right change the count and the stick's page the price.
 */
UCLASS()
class PTUI_API UPTMarketWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	enum class ETab : uint8 { Buy, Sell, Mine };

	static constexpr int32 TabIndex = 100;
	static constexpr int32 PrimaryIndex = 1000;
	static constexpr int32 CountLess = 1001;
	static constexpr int32 CountMore = 1002;
	static constexpr int32 PriceLess = 1003;
	static constexpr int32 PriceMore = 1004;
	static constexpr int32 PriceLessBig = 1005;
	static constexpr int32 PriceMoreBig = 1006;
	static constexpr int32 CloseIndex = 1100;
	static constexpr int64 PriceStep = 100;
	static constexpr int64 PriceStepBig = 1000;

	/** A price changed by Delta, kept inside 1..MaxPrice (pure; PT.UI.Market). */
	static int64 StepPrice(int64 Price, int64 Delta, int64 MaxPrice);
	/** What the seller keeps of Price after the fee (pure, the server's own rule). */
	static int64 SellerGets(int64 Price, int32 FeePercent);

	/** Local, for a test or the battery: the open tab, and a tab shown as its button would. */
	ETab GetTab() const { return Tab; }
	void DebugShowTab(ETab NewTab) { HandleClicked(TabIndex + static_cast<int32>(NewTab)); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	/** One item this character may sell: its id and how many free units it carries. */
	struct FSellable
	{
		int32 ItemId = 0;
		int32 Have = 0;
	};

	void BuildLayout();
	void HandleScreen(bool bShow);
	void HandleMarket(EPTMarketNotice Notice, const TArray<FPTMarketLine>& Lines);
	void HandlePanelShouldClose(const UObject* Panel);
	void HandleClicked(int32 Index);
	void Open(bool bShow);
	void ShowTab(ETab NewTab);
	void Ask();
	void Refresh();
	void Primary();
	void Move(int32 Delta);
	void StepCount(int32 Delta);
	void ChangePrice(int64 Delta);
	void GatherSellables();
	void AddItemPicture(UHorizontalBox* Row, int32 ItemId, float Pixels);
	int32 NumCells() const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WalletText;
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> Tabs;
	UPROPERTY(Transient)
	TObjectPtr<UWrapBox> Grid;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailName;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailSub;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailNumbers;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> SellControls;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PriceText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PrimaryLabel;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> PrimaryFrame;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EmptyText;

	ETab Tab = ETab::Buy;
	TArray<FPTMarketLine> Lines;
	TArray<FSellable> Sellables;
	int32 Selected = 0;
	int32 SellCount = 1;
	int64 SellPrice = 0;
	bool bOpen = false;
	bool bPictureMissing = false;
	int32 PictureRetries = 0;
	FDelegateHandle ScreenHandle;
	FDelegateHandle MarketHandle;
	FDelegateHandle CloseHandle;
};
