// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "Items/PTItemTypes.h"
#include "Creatures/PTCreatureInstance.h"
#include "PTTrade.generated.h"

class APTPlayerController;
struct FPTInventoryRules;

/** One line of an offer: units of one stack the character carries. */
USTRUCT()
struct PTGAMEPLAY_API FPTTradeLine
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid InstanceId;

	UPROPERTY()
	int32 ItemId = 0;

	UPROPERTY()
	int32 Count = 0;
};

/** A creature one side offers, as the other side sees it (the id only for the side's own creatures). */
USTRUCT()
struct PTGAMEPLAY_API FPTTradeCreature
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid InstanceId;

	UPROPERTY()
	int32 SpeciesId = 0;

	UPROPERTY()
	FString Nickname;

	UPROPERTY()
	bool bShiny = false;
};

/** What one side of a trade sees (sent to each player by the server; the partner's lines carry no instance ids). */
USTRUCT()
struct PTGAMEPLAY_API FPTTradeView
{
	GENERATED_BODY()

	UPROPERTY()
	bool bOpen = false;

	UPROPERTY()
	FString Partner;

	UPROPERTY()
	TArray<FPTTradeLine> Mine;

	UPROPERTY()
	int64 MyMoney = 0;

	UPROPERTY()
	TArray<FPTTradeLine> Theirs;

	UPROPERTY()
	int64 TheirMoney = 0;

	/** The creatures each side gives (the owner, 18/10: creatures are traded too). */
	UPROPERTY()
	TArray<FPTTradeCreature> MyCreatures;

	UPROPERTY()
	TArray<FPTTradeCreature> TheirCreatures;

	UPROPERTY()
	bool bMineReady = false;

	UPROPERTY()
	bool bTheirsReady = false;

	UPROPERTY()
	bool bMineConfirmed = false;

	UPROPERTY()
	bool bTheirsConfirmed = false;
};

/** What the server tells a player about a trade (an honest answer, never a Reject). */
UENUM()
enum class EPTTradeNotice : uint8
{
	/** Name asked to trade with you (the answer is Net.Action.TradeAnswer). */
	Invited,
	/** Name said no. */
	Declined,
	/** Name is already trading, or not online. */
	Busy,
	/** Name is too far away. */
	TooFar,
	/** The trade was called off (by Name, or because someone walked away). */
	Cancelled,
	/** The trade happened. */
	Done,
	/** It did not happen: something on one side is no longer there or no longer fits. */
	Failed,
};

/** The trade between two players. [/Script/PTGameplay.PTTradeSettings] of DefaultGame.ini. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Trade"))
class PTGAMEPLAY_API UPTTradeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The two must stand this close to start and to stay in a trade (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Trade", meta = (ClampMin = "100"))
	float Range = 600.f;

	/** Stacks one side may offer. */
	UPROPERTY(config, EditAnywhere, Category = "Trade", meta = (ClampMin = "1"))
	int32 MaxLines = 8;

	/** Creatures one side may offer. */
	UPROPERTY(config, EditAnywhere, Category = "Trade", meta = (ClampMin = "0"))
	int32 MaxCreatures = 6;

	/** An invitation is forgotten after this long (s). */
	UPROPERTY(config, EditAnywhere, Category = "Trade", meta = (ClampMin = "1"))
	float InviteSeconds = 30.f;
};

enum class EPTTradeCheck : uint8
{
	Ok,
	/** A line is not an item the side carries, can trade, or has that many of. */
	BadLine,
	NotEnoughMoney,
	/** Side A's bag has no room for what B gives. */
	NoRoomA,
	NoRoomB,
	/** A creature is not one of the side's (team or depot), is out of its ball, or is offered twice. */
	BadCreature,
	/** The side would have no creature left in its team. */
	LastCreature,
};

/** The pure rules of a trade (the subsystem and the tests share them). */
namespace PTTrade
{
	/** Free, not a key item, not a backpack, and carried (in the bag or a backpack). */
	PTGAMEPLAY_API bool IsTradable(const FPTItemInstance& Item, const FPTItemDefinition* Definition);
	/**
	 * The whole exchange on both sides' items and money, all or nothing: every line taken out of its side first, then
	 * every unit put in the other side's bag (as new stacks there), then the money. On anything but Ok nothing changes.
	 * Nothing can be duplicated: what one side receives is exactly what was removed from the other.
	 */
	PTGAMEPLAY_API EPTTradeCheck Execute(TArray<FPTItemInstance>& ItemsA, int64& MoneyA, const TArray<FPTTradeLine>& OfferA, int64 GiveA,
		const FPTInventoryRules& RulesA, TArray<FPTItemInstance>& ItemsB, int64& MoneyB, const TArray<FPTTradeLine>& OfferB, int64 GiveB,
		const FPTInventoryRules& RulesB);

	/**
	 * The creatures of a trade, all or nothing, on copies of both sides' team and depot: each given record leaves its
	 * side (never the creature out of its ball, never the last one of the team), then goes whole to the other side, to
	 * the team while it has room, else to the depot. The same record is never on both sides.
	 */
	PTGAMEPLAY_API EPTTradeCheck ExecuteCreatures(TArray<FPTCreatureInstance>& TeamA, TArray<FPTCreatureInstance>& DepotA, const TArray<FGuid>& GiveA,
		const FGuid& ActiveA, TArray<FPTCreatureInstance>& TeamB, TArray<FPTCreatureInstance>& DepotB, const TArray<FGuid>& GiveB, const FGuid& ActiveB,
		int32 TeamMax, int32 DepotMax);
}

/**
 * The trades in progress on the server (social.md, provisional): who invited whom, and each pair's offers. A change
 * of an offer takes back both "ready"s; when both are ready and both confirm, PTTrade::Execute runs on both
 * characters at once. Walking apart, leaving or cancelling ends it. Timers only while a trade or an invitation exists.
 */
UCLASS()
class PTGAMEPLAY_API UPTTradeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTTradeSubsystem* Get(const UObject* WorldContext);

	void Invite(APTPlayerController& From, const FString& ToName);
	void Answer(APTPlayerController& Invitee, bool bAccept);
	/** False: the offer is malformed (a Reject); an honest player whose window lags is only ignored (true). */
	bool SetOffer(APTPlayerController& Player, const TArray<FPTTradeLine>& Lines, int64 Money);
	/** The creatures Player offers (record ids of its team or depot); false when malformed. */
	bool SetCreatureOffer(APTPlayerController& Player, const TArray<FGuid>& Creatures);
	void SetReady(APTPlayerController& Player, bool bReady);
	void Confirm(APTPlayerController& Player);
	void Cancel(APTPlayerController& Player);
	/** The two players of Player's open trade (Player first), or none: who hears the trade's talk. */
	TArray<APTPlayerController*> GetTradePair(const APTPlayerController& Player);

	virtual void Deinitialize() override;

private:
	struct FSession
	{
		TWeakObjectPtr<APTPlayerController> Side[2];
		TArray<FPTTradeLine> Offer[2];
		TArray<FGuid> Creatures[2];
		int64 Money[2] = { 0, 0 };
		bool bReady[2] = { false, false };
		bool bConfirmed[2] = { false, false };
	};

	FSession* FindSession(const APTPlayerController& Player, int32& OutSide);
	void SendViews(const FSession& Session) const;
	void End(int32 SessionIndex, EPTTradeNotice Notice, const FString& ByName);
	void Execute(int32 SessionIndex);
	void Watch();
	static bool AreNear(const APTPlayerController& A, const APTPlayerController& B);

	TArray<FSession> Sessions;
	/** Invitee -> who invited, and when (world seconds). */
	TMap<TWeakObjectPtr<APTPlayerController>, TPair<TWeakObjectPtr<APTPlayerController>, double>> Invites;
	FTimerHandle WatchTimer;
};
