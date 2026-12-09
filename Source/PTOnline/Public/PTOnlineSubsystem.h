// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PTOnlineTypes.h"
#include "PTOnlineSubsystem.generated.h"

/**
 * Where the backend is (M5, docs/gdd/contas.md). Only what a client may hold: the project's address and its
 * publishable key (public by design). The service-role key never enters the repository or the game.
 * With an empty address the game runs as before, in memory: the editor and the acceptance battery need no backend.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Online"))
class PTONLINE_API UPTOnlineSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Backend")
	FString ProjectUrl;

	UPROPERTY(config, EditAnywhere, Category = "Backend")
	FString PublishableKey;

	/** The world the character screens use until the world list has more than one (ADR-025 section 15). */
	UPROPERTY(config, EditAnywhere, Category = "Backend", meta = (ClampMin = "1"))
	int32 DefaultWorldId = 1;

	/**
	 * The game opens on the login screen: a standalone game or a packaged one, before it is in any server. Never in the
	 * editor's PIE and never in an unattended run (the battery), where the command PTLogin opens it. The user's switch.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Backend")
	bool bStartAtLogin = true;

	/** The session survives closing the game: the refresh token is kept in Saved/, encrypted for this Windows user. */
	UPROPERTY(config, EditAnywhere, Category = "Backend")
	bool bRememberSession = true;

	// --- The game server's side (UPTServerBackendSubsystem) ---
	/** A server of this project uses the backend (registers, redeems tickets, loads and saves). Never in an unattended run. */
	UPROPERTY(config, EditAnywhere, Category = "Server")
	bool bServerBackend = true;

	/** Off (development): a player with no ticket still plays, unsaved, as before M5. On: no ticket, no entry. */
	UPROPERTY(config, EditAnywhere, Category = "Server")
	bool bRequireTicket = false;

	/** The address a development server registers under (players are sent to it), without the port. */
	UPROPERTY(config, EditAnywhere, Category = "Server")
	FString DevServerHost = TEXT("127.0.0.1");

	UPROPERTY(config, EditAnywhere, Category = "Server", meta = (ClampMin = "5"))
	float HeartbeatSeconds = 30.f;

	/** Every this many seconds a character that changed is saved (creatures are saved at once: SaveSoonDelay). */
	UPROPERTY(config, EditAnywhere, Category = "Server", meta = (ClampMin = "5"))
	float AutosaveSeconds = 60.f;

	UPROPERTY(config, EditAnywhere, Category = "Server", meta = (ClampMin = "0.05"))
	float SaveSoonDelay = 0.5f;

	bool IsConfigured() const { return !ProjectUrl.IsEmpty() && !PublishableKey.IsEmpty(); }
};

/** The answer of one request: bOk, or the String Table key of what went wrong (PTOnline::ErrorKey). */
using FPTOnlineDone = TFunction<void(bool /*bOk*/, const FString& /*ErrorKey*/)>;

/**
 * The client's side of the backend (M5): Supabase Auth with e-mail and password, and the four doors of the database
 * (characters_list, characters_create, characters_delete, play_request). One per game instance. The session's refresh
 * token is kept between runs (bRememberSession), encrypted for the Windows user. Every call is asynchronous; the answer
 * comes on the game thread. Never used by a dedicated server: the server has its own secret and its own doors.
 */
UCLASS()
class PTONLINE_API UPTOnlineSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UPTOnlineSubsystem* Get(const UObject* WorldContext);

	bool IsConfigured() const;
	bool IsLoggedIn() const { return Session.IsValid(); }
	const FPTOnlineSession& GetSession() const { return Session; }
	const TArray<FPTOnlineWorld>& GetWorlds() const { return Worlds; }
	const TArray<FPTOnlineCharacter>& GetCharacters() const { return Characters; }

	/** Creates the account. With e-mail confirmation on (the project's default) there is no session yet: bOk and not logged in. */
	void SignUp(const FString& Email, const FString& Password, FPTOnlineDone Done);
	void SignIn(const FString& Email, const FString& Password, FPTOnlineDone Done);
	/** A new access token from the refresh token (also done by itself before the token expires). */
	void RefreshSession(FPTOnlineDone Done);
	void SignOut();
	/** "Forgot my password": the backend sends the e-mail with the link (it answers Ok for an unknown address too). */
	void ResetPassword(const FString& Email, FPTOnlineDone Done);
	/** Sends the confirmation e-mail of a new account again. */
	void ResendConfirmation(const FString& Email, FPTOnlineDone Done);
	/** Seconds until sign-in is taken again after too many wrong passwords (0 = now). */
	int32 GetSignInWaitSeconds() const;

	void FetchWorlds(FPTOnlineDone Done);
	void FetchCharacters(int32 WorldId, FPTOnlineDone Done);
	/** The name is checked here first (PTOnline::CheckCharacterName), then by the server, which has the last word. */
	void CreateCharacter(int32 WorldId, const FString& Name, int32 Body, FPTOnlineDone Done);
	/** The same, with the look chosen on the creation screen (checked against the catalogs here, then by the server). */
	void CreateCharacterWithAppearance(int32 WorldId, const FString& Name, const struct FPTAppearance& Look, FPTOnlineDone Done);
	void DeleteCharacter(const FString& CharacterId, FPTOnlineDone Done);
	/** "Play": the single-use ticket and the server's address, kept in GetLastTicket / GetLastAddress. */
	void RequestPlay(const FString& CharacterId, FPTOnlineDone Done);

	// --- Friends (docs/gdd/social.md): the account's, by the doors of the backend. Nothing here without a login. ---
	const TArray<FPTOnlineFriend>& GetFriends() const { return Friends; }
	const TArray<FPTOnlineFriendRequest>& GetFriendRequests() const { return FriendRequests; }
	/** Asks for both lists (friends, then the requests that wait). */
	void FetchFriends(FPTOnlineDone Done);
	/** A request to the account of the character called Name, in the default world. */
	void RequestFriend(const FString& Name, FPTOnlineDone Done);
	void AnswerFriend(const FString& RequestId, bool bAccept, FPTOnlineDone Done);
	void RemoveFriend(const FString& AccountId, FPTOnlineDone Done);
	// --- Guilds, mail between players and the level ranking (docs/gdd/guildas.md): the doors of the backend, for the
	// character that went to play (RequestPlay). Nothing here without a login. Sending and taking mail is the game
	// server's (mail_send_for_server, mail_take_for_server), never this client's. ---
	const FString& GetPlayingCharacterId() const { return PlayingCharacterId; }
	const FPTOnlineGuild& GetGuild() const { return Guild; }
	const TArray<FPTOnlineRankLine>& GetRanking() const { return Ranking; }
	const TArray<FPTOnlineMail>& GetMail() const { return Mail; }
	/** guild_mine: the guild and its members, or the invitations that wait. */
	void FetchGuild(FPTOnlineDone Done);
	void CreateGuild(const FString& Name, const FString& Tag, FPTOnlineDone Done);
	void InviteToGuild(const FString& CharacterName, FPTOnlineDone Done);
	void AnswerGuild(const FString& InviteId, bool bAccept, FPTOnlineDone Done);
	void LeaveGuild(FPTOnlineDone Done);
	void KickFromGuild(const FString& CharacterId, FPTOnlineDone Done);
	/** Only the leader: 0 member, 1 officer, 2 hands the lead (the leader becomes an officer). */
	void SetGuildRank(const FString& CharacterId, int32 Rank, FPTOnlineDone Done);
	/** ranking_levels of the default world, the first Limit lines (at most 100). */
	void FetchRanking(int32 Limit, FPTOnlineDone Done);
	/** mail_inbox: the newest 100. */
	void FetchMail(FPTOnlineDone Done);
	void MarkMailRead(const FString& MailId, FPTOnlineDone Done);
	const FString& GetLastTicket() const { return LastTicket; }
	const FString& GetLastAddress() const { return LastAddress; }
	/** After RequestPlay: this player goes to the server with its ticket. False when there is nothing to go to. */
	bool TravelToServer(class APlayerController* Player);
	/** The address a client travels to (pure; PT.Online.Client). Empty when the ticket or the address is not usable. */
	static FString MakeTravelUrl(const FString& Address, const FString& Ticket);

	/** A session kept from the last run is being renewed: Then runs when that ends (at once when there is none). */
	void WhenSessionRestored(TFunction<void()> Then);

	/** The world of the character that went to play (the login screen says it), so "change character" comes back to it. */
	void SetPlayedWorld(int32 WorldId) { PlayedWorldId = WorldId; }
	/**
	 * Local (the Start menu's "change character", F25 of 18/10): the next login screen opens on the characters of the
	 * world just played, not on the worlds. TakeReturnWorld gives that world once (0 when nobody asked).
	 */
	void AskReturnToCharacters() { bReturnToCharacters = PlayedWorldId > 0; }
	int32 TakeReturnWorld()
	{
		const int32 World = bReturnToCharacters ? PlayedWorldId : 0;
		bReturnToCharacters = false;
		return World;
	}

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	/** POST (or GET with an empty body) to the project; bUser adds the user's token. Calls back with status and body. */
	void Send(const FString& Verb, const FString& Path, const FString& Body, bool bUser, TFunction<void(int32, const FString&)> OnAnswer);
	void TakeSession(const FPTOnlineSession& NewSession);

	FPTOnlineSession Session;
	TArray<FPTOnlineWorld> Worlds;
	TArray<FPTOnlineCharacter> Characters;
	TArray<FPTOnlineFriend> Friends;
	TArray<FPTOnlineFriendRequest> FriendRequests;
	/** A guild, mail or ranking door: Path with Body, the answer kept by Keep (on success), then Done. */
	void CallCharacterDoor(const FString& Path, const TSharedRef<FJsonObject>& Body, TFunction<void(const FString&)> Keep, FPTOnlineDone Done);
	FString PlayingCharacterId;
	FPTOnlineGuild Guild;
	TArray<FPTOnlineRankLine> Ranking;
	TArray<FPTOnlineMail> Mail;
	void RestoreSession();
	void StoreSession() const;
	/** Outside Shipping, -PTAutoLogin: signs in with PT_LOGIN_EMAIL / PT_LOGIN_PASSWORD, picks (or makes) the character
	 *  PT_LOGIN_CHARACTER and plays; -PTJoinCmds="a,b" then runs those console commands in the world (the save test). */
	void StepAutoLogin();
	void RunJoinCommands();

	FString LastTicket;
	FString LastAddress;
	int32 PlayedWorldId = 0;
	bool bReturnToCharacters = false;
	FTimerHandle RefreshTimer;
	FTimerHandle AutoLoginTimer;
	bool bRestoring = false;
	int32 FailedSignIns = 0;
	double SignInLockedUntil = 0.0;
	bool bAutoLoginBusy = false;
	bool bAutoLoginDone = false;
	int32 JoinCommandIndex = 0;
	int32 SecondsInWorld = 0;
	TArray<FString> JoinCommands;
	TArray<TFunction<void()>> AfterRestore;
};
