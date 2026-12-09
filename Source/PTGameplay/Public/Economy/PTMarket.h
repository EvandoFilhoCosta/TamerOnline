// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTMarket.generated.h"

class APTPlayerController;
class APTPlayerState;
struct FPTItemDefinition;

/**
 * The Market between players (night item 7, docs/gdd/mercado.md). [/Script/PTGameplay.PTMarketSettings]: the game
 * server's own book while no backend is set (the editor, the battery). With the backend the same numbers are its
 * market_settings row. PROVISIONAL.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Market"))
class PTGAMEPLAY_API UPTMarketSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "0", ClampMax = "100"))
	int32 FeePercent = 5;

	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "1"))
	int32 MaxListingsPerCharacter = 10;

	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "1"))
	int32 ListingHours = 168;

	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "1"))
	int64 MaxPrice = 999999999;

	/** The most lines a search answers (the cheapest first). */
	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "1"))
	int32 SearchLimit = 10;

	/** How often the server ends lines past their time (s). */
	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "1"))
	float ExpireCheckSeconds = 60.f;

	/** With the backend: a call that got no answer is asked again (same request id) after this long, this many times. */
	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "0.1"))
	float RetrySeconds = 5.f;

	UPROPERTY(config, EditAnywhere, Category = "Market", meta = (ClampMin = "1"))
	int32 MaxTries = 6;
};

/** What a market request gets (told to the player, never a Reject: honest requests). */
UENUM()
enum class EPTMarketNotice : uint8
{
	None,
	Listed,
	Bought,
	Cancelled,
	/** Money or items came back (a sale, a cancel, an expiry). */
	Delivered,
	Results,
	Mine,
	NotTradeable,
	NotEnoughItems,
	BadPrice,
	TooManyLines,
	NotFound,
	OwnLine,
	NotEnoughMoney,
	NotSeller,
	Count UMETA(Hidden),
};

/** One line as a player sees it (a search's answer or the player's own lines). */
USTRUCT()
struct FPTMarketLine
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid Id;

	UPROPERTY()
	int32 ItemId = 0;

	UPROPERTY()
	int32 Count = 0;

	/** The whole line's price. */
	UPROPERTY()
	int64 Price = 0;

	UPROPERTY()
	FString SellerName;
};

/** A line in the book. */
struct FPTMarketListing
{
	FGuid Id;
	FString SellerKey;
	FString SellerName;
	int32 ItemId = 0;
	int32 Count = 0;
	int64 Price = 0;
	double ExpiresAt = 0.0;
};

/** Something owed to a character: money (a sale) or items (a purchase, a cancel, an expiry). */
struct FPTMarketReturn
{
	FString CharacterKey;
	int32 ItemId = 0;
	int32 Count = 0;
	int64 Money = 0;
};

/**
 * The book, pure (PT.Gameplay.Economy.Market): the same rules as the backend's server doors (market_list / buy /
 * cancel / expire / collect / search). The caller has already taken the seller's items and the buyer's money; a line
 * settles once; what is owed waits as returns, collected once.
 */
class PTGAMEPLAY_API FPTMarketBook
{
public:
	EPTMarketNotice List(const FString& SellerKey, const FString& SellerName, int32 ItemId, int32 Count, int64 Price, double Now,
		const UPTMarketSettings& Settings, FGuid& OutId);
	/** On success OutPrice is what the buyer pays (already taken by the caller before the line settles: see Peek). */
	EPTMarketNotice Buy(const FString& BuyerKey, const FGuid& Id, double Now, const UPTMarketSettings& Settings, int64& OutPrice);
	/** The line a buy would take, to check and take the money first. */
	const FPTMarketListing* Peek(const FGuid& Id, double Now) const;
	EPTMarketNotice Cancel(const FString& SellerKey, const FGuid& Id);
	/** Ends lines past their time; their items go back as returns. How many. */
	int32 Expire(double Now);
	TArray<FPTMarketReturn> Collect(const FString& CharacterKey);
	/** Open lines (of ItemId, or all with 0), cheapest first, at most Limit. */
	TArray<FPTMarketLine> Search(int32 ItemId, int32 Limit, double Now) const;
	TArray<FPTMarketLine> LinesOf(const FString& SellerKey) const;

	static int64 Fee(int64 Price, int32 FeePercent);
	static bool IsTradeable(const FPTItemDefinition& Item);

	int32 NumOpen() const { return Listings.Num(); }

private:
	TArray<FPTMarketListing> Listings;
	TArray<FPTMarketReturn> Returns;
};

using FPTMarketNoticeDone = TFunction<void(EPTMarketNotice)>;
using FPTMarketLinesDone = TFunction<void(const TArray<FPTMarketLine>&)>;

/**
 * Server: the Market for this game server. With the backend's market service (IPTMarketService, a registered server)
 * the record is the database's: every escrow carries a request id and is written in the character's notes
 * (PTMarketNotes) before the call, so a lost answer is asked again and a crash is recovered at the next join; what is
 * owed is granted, then acknowledged once a save holding it has landed. Without it (the editor, the battery) the book
 * lives here, in memory. Answers come through the callbacks (at once in memory). Timers, no tick.
 */
UCLASS()
class PTGAMEPLAY_API UPTMarketSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTMarketSubsystem* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** The key a character is known by in the book: its stored id, or its name when it has none (the editor). */
	static FString KeyOf(const APTPlayerController& Player);

	void Sell(APTPlayerController& Player, int32 ItemId, int32 Count, int64 Price, FPTMarketNoticeDone Done);
	/** Line is the line as the player last saw it (its price is what is taken from the wallet). */
	void Buy(APTPlayerController& Player, const FPTMarketLine& Line, FPTMarketNoticeDone Done);
	void Cancel(APTPlayerController& Player, const FGuid& Id, FPTMarketNoticeDone Done);
	void Search(int32 ItemId, FPTMarketLinesDone Done);
	void LinesOf(const APTPlayerController& Player, FPTMarketLinesDone Done);
	/** Server, a player came in: recovers its unconfirmed escrows (online), then hands what is owed. */
	void PlayerJoined(APTPlayerController& Player);
	/** Hands what is owed to Player (wallet and GrantItem). True if anything came at once (memory). */
	bool DeliverTo(APTPlayerController& Player);

	FPTMarketBook& GetBook() { return Book; }
	/** True when the database's record is used (a registered server with the market service). */
	bool IsOnline() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void ExpireNow();
	double Now() const;
	void DeliverToOnline(const FString& CharacterKey);
	/** Takes Count free items of ItemId from the bag and backpacks, all or nothing. */
	static bool TakeItems(APTPlayerState& PS, int32 ItemId, int32 Count);
	void SellOnline(TWeakObjectPtr<APTPlayerController> Player, const FGuid& Request, int32 ItemId, int32 Count, int64 Price, int32 Tries, FPTMarketNoticeDone Done);
	void BuyOnline(TWeakObjectPtr<APTPlayerController> Player, const FGuid& Request, const FPTMarketLine& Line, int32 Tries, FPTMarketNoticeDone Done);
	void CancelOnline(TWeakObjectPtr<APTPlayerController> Player, const FGuid& Request, const FGuid& Listing, int32 Tries, FPTMarketNoticeDone Done);
	void DeliverOnline(TWeakObjectPtr<APTPlayerController> Player);
	void RecoverOnline(TWeakObjectPtr<APTPlayerController> Player);
	/** A lost answer is asked again with the same request id after RetrySeconds, at most MaxTries times. */
	void Later(TFunction<void()> Again);

	FPTMarketBook Book;
	FTimerHandle ExpireTimer;
	/** Characters whose delivery pass is in flight (online): one at a time each. */
	TSet<FString> Delivering;
};
