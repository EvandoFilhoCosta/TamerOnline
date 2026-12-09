// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "PTGuild.generated.h"

class APTPlayerController;
class APTPlayerState;
struct FPTItemInstance;

/** One kind of gift to the guild (canvas 10.2 "Nível e doação"): what it costs, what it gives, how often a day. */
USTRUCT()
struct PTGAMEPLAY_API FPTGuildDonationTier
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Guild")
	int64 Money = 0;

	UPROPERTY(config, EditAnywhere, Category = "Guild")
	int64 GuildXp = 0;

	/** The giver's guild points (for the guild shop, later). */
	UPROPERTY(config, EditAnywhere, Category = "Guild")
	int64 Points = 0;

	UPROPERTY(config, EditAnywhere, Category = "Guild", meta = (ClampMin = "1"))
	int32 PerDay = 1;
};

/**
 * Guilds and mail between players (week list item 7, docs/gdd/guildas.md). [/Script/PTGameplay.PTGuildSettings].
 * PROVISIONAL numbers (balance waits for the owner). The gift paid with diamonds is standby with the rest of the economy.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Guild"))
class PTGAMEPLAY_API UPTGuildSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The gifts, by tier (the tier is the index: stable, the record counts a day's gifts by it). */
	UPROPERTY(config, EditAnywhere, Category = "Guild")
	TArray<FPTGuildDonationTier> Donations;

	/** The guild experience to reach level 2, 3, 4... (growing). Level 1 is 0. */
	UPROPERTY(config, EditAnywhere, Category = "Guild")
	TArray<int64> LevelXp;

	/** A letter carries at most this many item lines and this much money. */
	UPROPERTY(config, EditAnywhere, Category = "Mail", meta = (ClampMin = "0"))
	int32 MaxMailItems = 6;

	UPROPERTY(config, EditAnywhere, Category = "Mail", meta = (ClampMin = "0", ClampMax = "2000000000"))
	int64 MaxMailMoney = 999999999;

	/** With the backend: a call that got no answer is asked again (same request id) after this long, this many times. */
	UPROPERTY(config, EditAnywhere, Category = "Mail", meta = (ClampMin = "0.1"))
	float RetrySeconds = 5.f;

	UPROPERTY(config, EditAnywhere, Category = "Mail", meta = (ClampMin = "1"))
	int32 MaxTries = 6;
};

/** What a mail or guild request got (told to the player with ClientExchange, never a Reject: honest requests). */
UENUM()
enum class EPTExchangeNotice : uint8
{
	None,
	/** No backend here (the editor, the battery): mail and guilds live in the database. */
	Offline,
	MailSent,
	MailTaken,
	Donated,
	NotEnoughMoney,
	NotEnoughItems,
	BadLetter,
	PlayerNotFound,
	InboxFull,
	MailNotFound,
	NotInGuild,
	DonationLimit,
	Count UMETA(Hidden),
};

/** The pure rules (PT.Gameplay.Social.Guild). */
namespace PTGuild
{
	/** The level of a guild with Xp (1 + the thresholds reached). */
	PTGAMEPLAY_API int32 LevelOf(int64 Xp, const TArray<int64>& LevelXp);
	/** The experience of the next level (0 at the top level). */
	PTGAMEPLAY_API int64 NextLevelXp(int64 Xp, const TArray<int64>& LevelXp);
	/** A letter's subject and body as the record takes them (subject 1 to 40, body up to 500). */
	PTGAMEPLAY_API bool IsLetterValid(const FString& Subject, const FString& Body);
	/** A door's error text as the player's notice. */
	PTGAMEPLAY_API EPTExchangeNotice RefusalOf(const FString& Error);
}

/** One item line of a letter: the stack it comes from and how many. */
USTRUCT()
struct PTGAMEPLAY_API FPTMailLine
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid InstanceId;

	UPROPERTY()
	int32 Count = 0;
};

/** What a mail or guild door answered (bReached false: no answer, ask again with the same id). */
struct FPTExchangeAnswer
{
	bool bReached = false;
	/** The record refused: its error text ("player_not_found"...). Empty when it agreed. */
	FString Refusal;
	/** server_request_result: the request reached the record (Kind "mail_send", "mail_take", "guild_donate"). */
	bool bDone = false;
	FString Kind;
	/** A taken letter: what it gave. A donation: the money it cost. */
	int64 Money = 0;
	TArray<TPair<int32, int32>> Items;
	int64 GuildXp = 0;
};

using FPTExchangeDone = TFunction<void(const FPTExchangeAnswer&)>;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTExchangeService : public UInterface
{
	GENERATED_BODY()
};

/** The backend's mail and guild doors for the game server (PTOnline; migration 20261021001900_mail_guild_once.sql). */
class PTGAMEPLAY_API IPTExchangeService
{
	GENERATED_BODY()

public:
	/** The game instance's service when it can be used now (a registered server), or null. */
	static IPTExchangeService* Find(const UObject* WorldContext);

	virtual bool IsExchangeOnline() const = 0;
	virtual void MailSend(const FGuid& Request, const FString& From, const FString& ToName, const FString& Subject, const FString& Body,
		int64 Money, const TArray<TPair<int32, int32>>& Items, FPTExchangeDone Done) = 0;
	virtual void MailTake(const FGuid& Request, const FString& CharacterId, const FGuid& Mail, FPTExchangeDone Done) = 0;
	virtual void GuildDonate(const FGuid& Request, const FString& CharacterId, int32 Tier, const FPTGuildDonationTier& Gift, FPTExchangeDone Done) = 0;
	virtual void RequestResult(const FGuid& Request, FPTExchangeDone Done) = 0;
};

/**
 * The notes a character keeps in its save for a mail or a gift not yet confirmed (counters "Mail.*", "Guild.*", like the
 * Market's): Mail.Send.<request>.Money / .I<n> / .C<n> (what left the bag), Mail.Take.<request> (a letter being taken),
 * Guild.Give.<request> (the money of a gift). Pure; PT.Gameplay.Social.Guild.
 */
namespace PTExchangeNotes
{
	struct FPending
	{
		FGuid Request;
		enum class EKind : uint8 { Send, Take, Give } Kind = EKind::Send;
		int64 Money = 0;
		TArray<TPair<int32, int32>> Items;
	};
	PTGAMEPLAY_API void NoteSend(TMap<FName, int32>& Notes, const FGuid& Request, int64 Money, const TArray<TPair<int32, int32>>& Items);
	PTGAMEPLAY_API void NoteTake(TMap<FName, int32>& Notes, const FGuid& Request);
	PTGAMEPLAY_API void NoteGive(TMap<FName, int32>& Notes, const FGuid& Request, int64 Money);
	PTGAMEPLAY_API TArray<FPending> Pending(const TMap<FName, int32>& Notes);
	PTGAMEPLAY_API void Forget(TMap<FName, int32>& Notes, const FGuid& Request);
	PTGAMEPLAY_API bool IsExchangeNote(const FName& Name);
}

/**
 * Server: mail between players and gifts to the guild through the backend (Net.Action.MailSend / MailTake /
 * GuildDonate). What leaves a character is taken and written in its notes before the call; an answer clears them (a
 * refusal gives them back); a crash is settled at the next join with server_request_result. Without a backend it
 * answers Offline. Timers, no tick.
 */
UCLASS()
class PTGAMEPLAY_API UPTExchangeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTExchangeSubsystem* Get(const UObject* WorldContext);

	using FNoticeDone = TFunction<void(EPTExchangeNotice)>;
	void SendMail(APTPlayerController& Player, const FString& ToName, const FString& Subject, const FString& Body, int64 Money,
		const TArray<FPTMailLine>& Lines, FNoticeDone Done);
	void TakeMail(APTPlayerController& Player, const FGuid& Mail, FNoticeDone Done);
	void Donate(APTPlayerController& Player, int32 Tier, FNoticeDone Done);
	/** Server, a player came in: its unconfirmed mail and gifts are settled with the record. */
	void PlayerJoined(APTPlayerController& Player);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Call(TWeakObjectPtr<APTPlayerController> Player, PTExchangeNotes::FPending Pending, TFunction<void(IPTExchangeService&, FPTExchangeDone)> Door,
		int32 Tries, FNoticeDone Done);
	void Settle(APTPlayerState& PS, const PTExchangeNotes::FPending& Pending, const FPTExchangeAnswer& Answer);
	void Refund(APTPlayerState& PS, const PTExchangeNotes::FPending& Pending);
	void Grant(APTPlayerState& PS, int64 Money, const TArray<TPair<int32, int32>>& Items);
};
