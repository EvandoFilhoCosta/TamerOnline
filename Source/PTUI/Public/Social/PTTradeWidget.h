// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Social/PTTrade.h"
#include "PTTradeWidget.generated.h"

class UBorder;
class UTextBlock;
class UVerticalBox;

/**
 * The trade window (canvas 9.4; existing trade controls retained): what this player gives (the tradable stacks it
 * carries, each with - and +, and money with - and +) beside what the other one gives, the two "ready" marks and the
 * buttons. It only shows the server's view (APTPlayerController::GetTradeView) and sends this side's whole offer on
 * each change (Net.Action.TradeOffer); the server decides everything. Gamepad: up / down the lines, left / right the
 * count, LB / RB the money, A ready, then confirm.
 */
UCLASS()
class PTUI_API UPTTradeWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 ReadyIndex = 1000;
	static constexpr int32 ConfirmIndex = 1001;
	static constexpr int32 CancelIndex = 1002;
	static constexpr int32 MoneyLess = 1003;
	static constexpr int32 MoneyMore = 1004;
	/** A creature line of this player: offer it or take it back (FirstCreature + the line). */
	static constexpr int32 FirstCreature = 2000;
	static constexpr int32 MaxRows = 12;

	/** The offer with stack Instance (of ItemId, Have units) changed by Delta, kept inside 0..Have and MaxLines (pure). */
	static TArray<FPTTradeLine> Change(const TArray<FPTTradeLine>& Offer, const FGuid& Instance, int32 ItemId, int32 Have, int32 Delta, int32 MaxLines);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void HandleView();
	void Refresh();
	void HandleClicked(int32 Index);
	void HandlePanelShouldClose(const UObject* Panel);
	void StepRow(int32 Row, int32 Delta);
	void StepMoney(int32 Delta);
	void Primary();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Title;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> MineList;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MoneyText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TheirsText;
	/** The other side's creature descriptions, below its item grid. */
	UPROPERTY(Transient)
	TObjectPtr<class UVerticalBox> TheirsList;
	void AddItemPicture(class UHorizontalBox* Row, int32 ItemId, float Pixels = 30.f);
	UPROPERTY(Transient)
	TObjectPtr<class UWrapBox> MineGrid;
	UPROPERTY(Transient)
	TObjectPtr<class UWrapBox> TheirsGrid;
	UPROPERTY(Transient)
	TObjectPtr<class UWrapBox> BagGrid;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> MineFrame;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> TheirsFrame;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> MineBadge;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> TheirsBadge;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MineState;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TheirsState;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TheirMoneyText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ConfirmLabel;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SelectedItemText;
	bool bPictureMissing = false;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ReadyLabel;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ConfirmFrame;

	/** The tradable stacks this character carries, as shown (refreshed with the view). */
	TArray<FPTItemInstance> Stacks;
	/** The creatures this player could give (team but the one out, and depot), as lines. */
	TArray<FPTCreatureInstance> Creatures;
	int32 Highlight = 0;
	bool bOpen = false;
	FDelegateHandle ViewHandle;
	FDelegateHandle CloseHandle;
};
