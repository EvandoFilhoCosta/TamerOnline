// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** A world of the backend (public.worlds, ADR-026). */
struct FPTOnlineWorld
{
	int32 Id = 0;
	FString Name;
	/** 0 open, 1 full, 2 maintenance. */
	int32 State = 0;
	int32 MaxCharacters = 0;
};

/** A character as the character list shows it (the door characters_list). */
struct FPTOnlineCharacter
{
	FString Id;
	FString Name;
	int32 Body = 0;
	int32 TrainerLevel = 1;
};

/** What a successful login gives (Supabase Auth). */
struct FPTOnlineSession
{
	FString AccessToken;
	FString RefreshToken;
	FString UserId;
	FString Email;
	/** Seconds the access token lasts from the moment it was given. */
	int32 ExpiresIn = 0;

	bool IsValid() const { return !AccessToken.IsEmpty() && !UserId.IsEmpty(); }
};

/** Why a character name can't be used (the same rule as the database's pt_create_character). */
enum class EPTNameCheck : uint8
{
	Ok,
	TooShort,
	TooLong,
	/** A digit, a sign, or anything that is not a letter or a single space. */
	BadCharacter,
};

/** The pure pieces of the backend client (PT.Online.*): no network, no state. */
/** A friend of this account, as the backend lists it (docs/gdd/social.md): the account and its characters of the world. */
struct FPTOnlineFriend
{
	FString AccountId;
	/** Its living characters in the world, by name; the first is shown. */
	TArray<FString> Names;
	bool bOnline = false;
};

/** A friend request that waits: one this account received (bIncoming) or one it sent. */
struct FPTOnlineFriendRequest
{
	FString RequestId;
	TArray<FString> Names;
	bool bIncoming = false;
};

/** A member of a guild as guild_mine lists it (docs/gdd/guildas.md). Rank: 0 member, 1 officer, 2 leader. */
struct FPTOnlineGuildMember
{
	FString CharacterId;
	FString Name;
	int32 Rank = 0;
	int64 Points = 0;
	int64 Week = 0;
	int32 Level = 1;
	bool bOnline = false;
};

/** An invitation a character without a guild received. */
struct FPTOnlineGuildInvite
{
	FString InviteId;
	FString GuildName;
	FString Tag;
};

/** The answer of guild_mine: the character's guild (Id empty: none) or the invitations that wait. */
struct FPTOnlineGuild
{
	FString Id;
	FString Name;
	FString Tag;
	int64 Xp = 0;
	TMap<int32, int32> Today;
	TArray<FPTOnlineGuildMember> Members;
	TArray<FPTOnlineGuildInvite> Invites;
	bool IsMember() const { return !Id.IsEmpty(); }
};

/** One line of the level ranking (ranking_levels). GuildTag is empty for a character with no guild. */
struct FPTOnlineRankLine
{
	int32 Place = 0;
	FString Name;
	int32 Level = 1;
	int64 Xp = 0;
	FString GuildTag;
};

/** A mail of the character's inbox (mail_inbox). What it carries is taken only through the game server. */
struct FPTOnlineMail
{
	FString MailId;
	FString FromName;
	FString Subject;
	FString Body;
	int64 Money = 0;
	/** The item lines it carries (item id, count). */
	TArray<TPair<int32, int32>> Items;
	bool bRead = false;
	bool bTaken = false;
};

namespace PTOnline
{
	inline constexpr int32 MinNameLength = 3;
	inline constexpr int32 MaxNameLength = 16;

	/** Trims and collapses runs of spaces into one, as the server does before it checks. */
	PTONLINE_API FString NormalizeName(const FString& Name);

	/** 3 to 16 letters and single spaces, no digits (ADR-025 section 15). Checked on the normalized name. */
	PTONLINE_API EPTNameCheck CheckCharacterName(const FString& Name);

	/** The least a password must be (checked before the account is asked for): 8 characters with a letter and a digit. */
	PTONLINE_API bool IsPasswordAcceptable(const FString& Password);
	/** How long sign-in waits after this many wrong passwords in a row (s): nothing for the first four, then longer. */
	PTONLINE_API int32 LoginLockSeconds(int32 FailedAttempts);

	/**
	 * The String Table key (PTUI, "Login.Error.<...>") for what the backend answered: its own error names
	 * (name_taken, no_slot...), Auth's (invalid_credentials, email_not_confirmed...) or "Unknown".
	 */
	PTONLINE_API FString ErrorKey(const FString& ResponseBody, int32 HttpStatus);

	/** The session in an Auth answer (token or sign-up with a session); invalid when it has none. */
	PTONLINE_API FPTOnlineSession ParseSession(const FString& Json);

	PTONLINE_API TArray<FPTOnlineWorld> ParseWorlds(const FString& Json);
	PTONLINE_API TArray<FPTOnlineCharacter> ParseCharacters(const FString& Json);
	/** The answer of friends_list: [{account_id, names: [..], online}]. A friend with no character in the world is left out by the door. */
	PTONLINE_API TArray<FPTOnlineFriend> ParseFriends(const FString& Json);
	/** The answer of friend_requests_list: [{request_id, account_id, names: [..], incoming, created_at}]. */
	PTONLINE_API TArray<FPTOnlineFriendRequest> ParseFriendRequests(const FString& Json);

	/** The answer of guild_mine: {guild, name, tag, members: [...]} or {invites: [...]}; nothing for anything else. */
	PTONLINE_API FPTOnlineGuild ParseGuild(const FString& Json);
	/** The answer of ranking_levels: [{place, name, trainer_level, trainer_xp, guild_tag}], in its order. */
	PTONLINE_API TArray<FPTOnlineRankLine> ParseRanking(const FString& Json);
	/** The answer of mail_inbox: [{mail_id, from_name, subject, body, money, items, read_at, taken_at}]. */
	PTONLINE_API TArray<FPTOnlineMail> ParseMail(const FString& Json);
	/** The ticket of a play_request answer ([{ticket, address, server_id}]); false when there is none. */
	PTONLINE_API bool ParsePlayTicket(const FString& Json, FString& OutTicket, FString& OutAddress);

	/** "<project url>/<path>", with exactly one slash between them. */
	PTONLINE_API FString MakeUrl(const FString& ProjectUrl, const FString& Path);
}
