// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Economy/PTMarket.h"
#include "UObject/Interface.h"
#include "PTMarketService.generated.h"

/** Something the record owes a character (a market_returns row): money or items. */
struct FPTMarketReturnRow
{
	FGuid Id;
	int32 ItemId = 0;
	int32 Count = 0;
	int64 Money = 0;
};

/** What a market door answered. bReached false: no answer came (the network, a timeout): ask again with the same id. */
struct FPTMarketAnswer
{
	bool bReached = false;
	/** The record refused (an error the honest player is told about), mapped to a notice. None when it agreed. */
	EPTMarketNotice Refusal = EPTMarketNotice::None;
	FGuid ListingId;
	int64 Price = 0;
	/** market_request_done: the escrow reached the record. */
	bool bDone = false;
	TArray<FPTMarketLine> Lines;
	TArray<FPTMarketReturnRow> Returns;
};

using FPTMarketDone = TFunction<void(const FPTMarketAnswer&)>;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTMarketService : public UInterface
{
	GENERATED_BODY()
};

/**
 * The Market's record outside the game server (week list item 6, docs/gdd/mercado.md): implemented by PTOnline's server
 * service over the market_*_once doors. Every escrow call carries a request id made before it; the same id asked again
 * answers the same. Without one (the editor, the battery) UPTMarketSubsystem keeps its own book in memory.
 */
class PTGAMEPLAY_API IPTMarketService
{
	GENERATED_BODY()

public:
	/** The game instance's service when it can be used now (a registered server), or null. */
	static IPTMarketService* Find(const UObject* WorldContext);

	virtual bool IsMarketOnline() const = 0;
	virtual void MarketList(const FGuid& Request, const FString& CharacterId, int32 ItemId, int32 Count, int64 Price, FPTMarketDone Done) = 0;
	virtual void MarketBuy(const FGuid& Request, const FString& BuyerId, const FGuid& Listing, int64 ExpectedPrice, FPTMarketDone Done) = 0;
	virtual void MarketCancel(const FGuid& Request, const FString& CharacterId, const FGuid& Listing, FPTMarketDone Done) = 0;
	/** After a crash: did this escrow reach the record (bDone)? */
	virtual void MarketRequestDone(const FGuid& Request, FPTMarketDone Done) = 0;
	virtual void MarketBrowse(int32 ItemId, int32 Limit, FPTMarketDone Done) = 0;
	virtual void MarketMine(const FString& CharacterId, FPTMarketDone Done) = 0;
	/** What is owed, without marking it (Returns). */
	virtual void MarketPending(const FString& CharacterId, FPTMarketDone Done) = 0;
	/** Marks those rows collected, after a save holding what they gave has landed. */
	virtual void MarketAck(const FString& CharacterId, const TArray<FGuid>& Returns, FPTMarketDone Done) = 0;
	virtual void MarketExpire(FPTMarketDone Done) = 0;
};

/**
 * The notes a character keeps about the Market in its save (counters "Market.*"), so nothing is lost or given twice when
 * the game server stops between two steps (pure; PT.Gameplay.Economy.MarketRecovery):
 * - Market.Sell.<request>.Item / .Count: items taken from the bag for a listing not yet confirmed;
 * - Market.Buy.<request>: money taken for a purchase not yet confirmed (the price; at most MaxPrice, fits an int32);
 * - Market.Got.<return>: a return granted while the save version was this number; acknowledged once a later save landed.
 */
namespace PTMarketNotes
{
	PTGAMEPLAY_API FName SellItem(const FGuid& Request);
	PTGAMEPLAY_API FName SellCount(const FGuid& Request);
	PTGAMEPLAY_API FName Buy(const FGuid& Request);
	PTGAMEPLAY_API FName Got(const FGuid& Return);
	PTGAMEPLAY_API bool IsMarketNote(const FName& Name);

	/** An escrow the notes still hold: a listing's items or a purchase's money. */
	struct FEscrow
	{
		FGuid Request;
		bool bBuy = false;
		int32 ItemId = 0;
		int32 Count = 0;
		int64 Money = 0;
	};
	PTGAMEPLAY_API TArray<FEscrow> Escrows(const TMap<FName, int32>& Notes);
	/** Forgets an escrow's notes (it was confirmed, or refunded). */
	PTGAMEPLAY_API void Forget(TMap<FName, int32>& Notes, const FEscrow& Escrow);

	/** What one delivery pass does with the pending rows. */
	struct FDeliveryPlan
	{
		/** Rows never granted: grant now and note them with the current save version. */
		TArray<FPTMarketReturnRow> Grant;
		/** Rows granted before a save that has landed since: acknowledge. */
		TArray<FGuid> Ack;
	};
	/** SaveVersion is the version of the character's last landed save. */
	PTGAMEPLAY_API FDeliveryPlan PlanDelivery(const TArray<FPTMarketReturnRow>& Pending, const TMap<FName, int32>& Notes, int32 SaveVersion);
	/** After an acknowledgement: drop the Got notes of those rows, and of rows no longer pending (acknowledged before a crash). */
	PTGAMEPLAY_API void ForgetDelivered(TMap<FName, int32>& Notes, const TArray<FGuid>& Acked, const TArray<FPTMarketReturnRow>& StillPending);
	/** A door's error text (market_*: 'listing_not_open', 'price_changed'...) as the player's notice. */
	PTGAMEPLAY_API EPTMarketNotice RefusalOf(const FString& Error);
}
