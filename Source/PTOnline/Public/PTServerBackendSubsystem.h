// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Economy/PTMarketService.h"
#include "Social/PTGuild.h"
#include "Framework/PTPersistence.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PTServerBackendSubsystem.generated.h"

class APTPlayerState;

namespace PTServerBackend
{
	/** The service runs on a server whose project has a backend; never in an unattended run unless it asks (-PTBackend). */
	PTONLINE_API bool ShouldRun(bool bConfigured, bool bEnabled, bool bUnattended, bool bForcedOn, bool bForcedOff);
	/** A player with no ticket: let in as before M5 unless tickets are required. A ticket needs a registered server. */
	PTONLINE_API FString CheckAdmission(bool bRunning, bool bRegistered, bool bHasTicket, bool bRequireTicket);
	/** The answer of an rpc that returns one uuid ("\"...\"" or "null"). */
	PTONLINE_API bool ParseUuid(const FString& Answer, FString& OutUuid);
	/** The answer of server_heartbeat: the characters whose session is still on this server. False for null. */
	PTONLINE_API bool ParseUuidList(const FString& Answer, TArray<FString>& OutUuids);
	/** The first row of guild_members_for_server (night item 14); false when the character is in no guild. */
	PTONLINE_API bool ParseGuildMember(const FString& Answer, FString& OutGuildId, FString& OutTag, int32& OutRank);
	/** A market door's rows (market_browse / market_mine): the lines a player sees. */
	PTONLINE_API TArray<FPTMarketLine> ParseMarketLines(const FString& Answer);
	/** market_pending's rows: what is owed. */
	PTONLINE_API TArray<FPTMarketReturnRow> ParseMarketReturns(const FString& Answer);
	/**
	 * How a market door answered: Status 200 is the record's answer; a 4xx with a message is a refusal (the raised error,
	 * e.g. "listing_not_open"), the record's answer too; no status or a 5xx is no answer (ask again with the same id).
	 */
	PTONLINE_API FPTMarketAnswer ReadMarketAnswer(int32 Status, const FString& Answer);
	/** The same for the mail and guild doors (the refusal keeps the raised error's text). */
	PTONLINE_API FPTExchangeAnswer ReadExchangeAnswer(int32 Status, const FString& Answer);
	/** What a taken letter gave: {"money", "items": [{"item_id", "count"}]}. */
	PTONLINE_API bool ParseMailGift(const FString& Answer, int64& OutMoney, TArray<TPair<int32, int32>>& OutItems);
	/** The body of character_save: the server's proof, the version, and the character's data as it is. */
	PTONLINE_API FString MakeSaveBody(const FString& ServerId, const FString& Secret, const FString& CharacterId, int32 Version, const FString& DataJson);
}

/**
 * The game server's side of the backend (M5, ADR-026): it registers this server (development: by itself), redeems a
 * player's ticket before letting it in, loads the character, and saves it (when the team changes, every
 * AutosaveSeconds when something else changed, and when the player leaves) with the optimistic version. It proves itself
 * with the server's own secret, kept in Saved/ (never in the repository). Without a configured backend, in an
 * unattended run or in a standalone game it does nothing: the game is as before M5.
 */
UCLASS()
class PTONLINE_API UPTServerBackendSubsystem : public UGameInstanceSubsystem, public IPTPersistence, public IPTMarketService, public IPTExchangeService
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	// IPTPersistence
	virtual void ServerStarted(UWorld& World) override;
	virtual void AdmitPlayer(const FString& Options, TFunction<void(const FString&)> Done) override;
	virtual bool PlayerJoined(APlayerController& Player, const FString& Options) override;
	virtual void PlayerLeaving(AController& Player) override;
	virtual void SaveSoon(APTPlayerState& Player) override;

	bool IsRegistered() const { return !ServerId.IsEmpty(); }

	// IPTMarketService (week list item 6): the market_*_once doors with this server's proof.
	virtual bool IsMarketOnline() const override { return bRunning && IsRegistered(); }
	virtual void MarketList(const FGuid& Request, const FString& CharacterId, int32 ItemId, int32 Count, int64 Price, FPTMarketDone Done) override;
	virtual void MarketBuy(const FGuid& Request, const FString& BuyerId, const FGuid& Listing, int64 ExpectedPrice, FPTMarketDone Done) override;
	virtual void MarketCancel(const FGuid& Request, const FString& CharacterId, const FGuid& Listing, FPTMarketDone Done) override;
	virtual void MarketRequestDone(const FGuid& Request, FPTMarketDone Done) override;
	virtual void MarketBrowse(int32 ItemId, int32 Limit, FPTMarketDone Done) override;
	virtual void MarketMine(const FString& CharacterId, FPTMarketDone Done) override;
	virtual void MarketPending(const FString& CharacterId, FPTMarketDone Done) override;
	virtual void MarketAck(const FString& CharacterId, const TArray<FGuid>& Returns, FPTMarketDone Done) override;
	virtual void MarketExpire(FPTMarketDone Done) override;

	// IPTExchangeService (week list item 7): mail and guild gifts, once per request.
	virtual bool IsExchangeOnline() const override { return bRunning && IsRegistered(); }
	virtual void MailSend(const FGuid& Request, const FString& From, const FString& ToName, const FString& Subject, const FString& Body,
		int64 Money, const TArray<TPair<int32, int32>>& Items, FPTExchangeDone Done) override;
	virtual void MailTake(const FGuid& Request, const FString& CharacterId, const FGuid& Mail, FPTExchangeDone Done) override;
	virtual void GuildDonate(const FGuid& Request, const FString& CharacterId, int32 Tier, const FPTGuildDonationTier& Gift, FPTExchangeDone Done) override;
	virtual void RequestResult(const FGuid& Request, FPTExchangeDone Done) override;

private:
	struct FLiveCharacter
	{
		TWeakObjectPtr<APTPlayerState> Player;
		FString CharacterId;
		FString Name;
		int32 Version = 0;
		/** The data of the last save that landed: an equal one is not sent again. */
		FString LastSaved;
		bool bSaving = false;
		bool bSaveAgain = false;
		/** The player left: this is its last state, sent after the save in flight (if any), then the session ends. */
		TOptional<FString> FinalData;
		double JoinedAt = 0.0;
		/** The same character came in again (the account logged in a second time): this copy is saved, then the new one
		 *  loads (AfterGone). Its session row now belongs to the new one, so it is not ended. */
		bool bReplaced = false;
		TFunction<void()> AfterGone;
	};

	void Post(const FString& Function, const FString& Body, TFunction<void(int32, const FString&)> OnAnswer);
	/** A market door: the body's own fields plus the proof; the answer read by ReadMarketAnswer, Fill adds the rows. */
	void PostExchange(const FString& Function, const FString& Fields, TFunction<void(FPTExchangeAnswer&, const FString&)> Fill, FPTExchangeDone Done);
	void PostMarket(const FString& Function, const FString& Fields, TFunction<void(FPTMarketAnswer&, const FString&)> Fill, FPTMarketDone Done);
	FString ProofFields() const;
	void Heartbeat();
	void Autosave();
	void FlushSoon();
	/** Saves that character now; bEvenIfSame sends it although nothing changed. */
	void Save(const FString& CharacterId, bool bEvenIfSame = false);
	void SendSave(const FString& CharacterId, const FString& Data);
	void EndSession(const FString& CharacterId);
	/** Loads the character of a redeemed ticket and lets the player in (the tail of AdmitPlayer). */
	void LoadAdmitted(const FString& TicketId, const FString& CharacterId, TFunction<void(const FString&)> Done);
	/** Why is a key of the UI String Table. */
	void Kick(FLiveCharacter& Entry, const TCHAR* Why);
	FLiveCharacter* FindLive(const FString& CharacterId);
	FLiveCharacter* FindLive(const APTPlayerState* Player);

	bool bRunning = false;
	FString ServerId;
	FString Secret;
	/** Redeemed and loaded in PreLogin, waiting for the player's controller (keyed by the ticket). */
	TMap<FString, FPTCharacterSnapshot> Admitted;
	TArray<FLiveCharacter> Live;
	TSet<FString> SaveSoonIds;
	FTimerHandle HeartbeatTimer;
	FTimerHandle AutosaveTimer;
	FTimerHandle SoonTimer;
};
