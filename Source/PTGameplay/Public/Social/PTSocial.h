// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTSocial.generated.h"

class AController;
class AGameModeBase;
class APTPlayerController;
class APTPlayerState;

/** Where a chat line goes (docs/gdd/social.md §4). Say is the people nearby; the others are by name or by group. */
UENUM()
enum class EPTChatChannel : uint8
{
	Say,
	World,
	Party,
	Whisper,
	/** Channels a player adds and removes (the owner, 18/10): selling, and asking for help. Lines from joining on. */
	Trade,
	Help,
	/** The two players of a trade talk while it is open (the owner, 18/10): a tab of its own, closed and wiped by hand. */
	Deal,
	/** A megaphone's line (ui.md 2.8, night item 39): sent only by the server, shown in every tab, highlighted. */
	Announce,
	/** The guild's members on this game server (night item 14): the guild is the backend's (or a staff command's). */
	Guild,
	Count UMETA(Hidden)
};

/** What the server tells a player about a social request an honest player can make (never a Reject). */
UENUM()
enum class EPTSocialNotice : uint8
{
	None,
	PlayerNotFound,
	Self,
	NotInParty,
	NotLeader,
	PartyFull,
	TargetInParty,
	TargetBusy,
	InviteSent,
	InviteGone,
	InviteDeclined,
	Joined,
	Left,
	Kicked,
	Promoted,
	/** A line for a trade's talk when no trade is open any more. */
	NoTrade,
	/** The leader changed what the party shares (Name is the leader). */
	OptionsChanged,
	/** Megaphones (ui.md 2.8): none of that kind carried; an empty line; too many letters; a link, a phone or a word the
	 * filter keeps out; one announcement every UPTMegaphoneSettings::CooldownSeconds; in the queue (Name: the seconds). */
	MegaphoneNone,
	MegaphoneEmpty,
	MegaphoneTooLong,
	MegaphoneBlocked,
	MegaphoneTooSoon,
	MegaphoneQueued,
	/** A guild line from a character in no guild. */
	NotInGuild,
	Count UMETA(Hidden)
};

DECLARE_MULTICAST_DELEGATE_FourParams(FPTOnChat, EPTChatChannel, const FString& /*From*/, const FString& /*Target*/, const FString& /*Text*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnPartyInvite, const FString& /*From*/, float /*Seconds*/);
DECLARE_MULTICAST_DELEGATE(FPTOnPartyChanged);
DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnSocialNotice, EPTSocialNotice, const FString& /*Name*/);

/** The numbers of chat and parties (docs/gdd/social.md). */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Social"))
class PTGAMEPLAY_API UPTSocialSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The longest chat line, in characters, after trimming. */
	UPROPERTY(config, EditAnywhere, Category = "Chat", meta = (ClampMin = "1"))
	int32 MaxChatLength = 200;

	/** How far a line of the Say channel is heard, in centimetres. */
	UPROPERTY(config, EditAnywhere, Category = "Chat", meta = (ClampMin = "0"))
	float SayRadius = 2500.f;

	/** The most members a party has. */
	UPROPERTY(config, EditAnywhere, Category = "Party", meta = (ClampMin = "2"))
	int32 MaxPartySize = 4;

	/**
	 * The most friends an account has, and the most requests it may have sent and still waiting; 0 = no limit (the
	 * owner, 19/10: requests are never limited, a full list only can't accept one).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Friends", meta = (ClampMin = "1"))
	int32 MaxFriends = 50;
	UPROPERTY(config, EditAnywhere, Category = "Friends", meta = (ClampMin = "0"))
	int32 MaxPendingRequests = 0;
	/** How often the client asks the backend for new friend requests while playing (seconds). */
	UPROPERTY(config, EditAnywhere, Category = "Friends", meta = (ClampMin = "10"))
	float FriendRequestsCheckSeconds = 60.f;
	/** With the friends tab open, who is online is asked again this often (seconds). */
	UPROPERTY(config, EditAnywhere, Category = "Friends", meta = (ClampMin = "5"))
	float FriendsOpenRefreshSeconds = 15.f;

	/** How long a party invite waits for its answer, in seconds. */
	UPROPERTY(config, EditAnywhere, Category = "Party", meta = (ClampMin = "1"))
	float InviteSeconds = 30.f;

	/**
	 * A party member this near a body (centimetres) may loot it, when the party shares loot. Experience is shared by
	 * region instead (PTSocial::RegionKey).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Party", meta = (ClampMin = "0"))
	float ShareRadius = 4000.f;

	/**
	 * What a new party shares (bits of PTPartyOption: 1 experience, 2 loot, 4 capture); the leader changes it
	 * (Net.Action.PartyOptions). PROVISIONAL: experience only (the owner, 18/10, gave no default).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Party", meta = (ClampMin = "0", ClampMax = "7"))
	int32 DefaultPartyOptions = 1;

	/** Playing together pays a little more: this much more experience in total for each member beyond the first who shares it. */
	UPROPERTY(config, EditAnywhere, Category = "Party", meta = (ClampMin = "0"))
	float ShareBonusPerMember = 0.05f;
};

/** One kind of megaphone (ui.md 2.8): its item, how many letters it carries, and its ribbon (0: a chat line). */
USTRUCT()
struct PTGAMEPLAY_API FPTMegaphoneTier
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Megaphone")
	int32 ItemId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Megaphone", meta = (ClampMin = "1"))
	int32 MaxLetters = 60;

	/** 0: a highlighted line of the world chat; else a ribbon on top for the sender's region, this many seconds, queued. */
	UPROPERTY(config, EditAnywhere, Category = "Megaphone", meta = (ClampMin = "0"))
	float RibbonSeconds = 0.f;

	/** A ribbon for the whole game server, not only the sender's region (the gold megaphone, owner's answer of 20/10). */
	UPROPERTY(config, EditAnywhere, Category = "Megaphone")
	bool bServerWide = false;
};

/** Players' announcements (ui.md 2.8, night item 39). [/Script/PTGameplay.PTMegaphoneSettings]. PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Megaphones"))
class PTGAMEPLAY_API UPTMegaphoneSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The kinds (the owner, 20/10: three): the simple one (chat), the region's (ribbon) and the gold one (the whole server). */
	UPROPERTY(config, EditAnywhere, Category = "Megaphone")
	TArray<FPTMegaphoneTier> Tiers;

	/** One announcement per player this often (s). */
	UPROPERTY(config, EditAnywhere, Category = "Megaphone", meta = (ClampMin = "0"))
	float CooldownSeconds = 120.f;

	/** Words the filter keeps out (any case, whole words). Links and phone numbers are always kept out. */
	UPROPERTY(config, EditAnywhere, Category = "Megaphone")
	TArray<FString> BlockedWords;

	const FPTMegaphoneTier* FindTier(int32 ItemId) const { return Tiers.FindByPredicate([ItemId](const FPTMegaphoneTier& Tier) { return Tier.ItemId == ItemId; }); }
};

/**
 * The parties of one game server and the invites that wait, by player id (pure: no world, no actors). The first
 * member of a party leads it; a party never has fewer than two members.
 */
/** What a party shares, as bits (each one on or off by itself; the owner, 18/10). */
namespace PTPartyOption
{
	constexpr uint8 Xp = 1;
	constexpr uint8 Loot = 2;
	constexpr uint8 Capture = 4;
	constexpr uint8 All = Xp | Loot | Capture;
}

struct PTGAMEPLAY_API FPTPartyBook
{
	struct FInvite
	{
		int32 From = 0;
		double Expires = 0.0;
	};

	TArray<TArray<int32>> Parties;
	/** What each party shares (PTPartyOption bits), by the same index as Parties; a missing entry shares experience. */
	TArray<uint8> Options;
	/** By the invited player: one invite at a time. */
	TMap<int32, FInvite> Invites;

	/** The members of Player's party, the leader first; empty with no party. */
	TArray<int32> MembersOf(int32 Player) const;
	bool Leads(int32 Player) const;

	/** From asks Target (0 = nobody by that name) to join. InviteSent, or why not. */
	EPTSocialNotice Invite(int32 From, int32 Target, double Now, int32 MaxSize, float Seconds);
	/** Target answers its invite. Joined, InviteDeclined, or why it is gone. OutFrom is who had asked. */
	EPTSocialNotice Answer(int32 Target, bool bAccept, double Now, int32 MaxSize, int32& OutFrom, uint8 NewPartyOptions = PTPartyOption::Xp);
	/** What Player's party shares (0 with no party). */
	uint8 OptionsOf(int32 Player) const;
	/** The leader sets what the party shares: Promoted is not used; OptionsChanged, NotInParty or NotLeader. */
	EPTSocialNotice SetOptions(int32 Leader, uint8 Bits, TArray<int32>& OutTouched);
	/**
	 * Player leaves (or left the game). OutTouched are the players whose party changed, Player included. When the
	 * leader leaves, the member at NextLeader (an index among those who stay, clamped) leads: 0 is the next in line;
	 * a leader who drops off gets a random one (the owner, 19/10).
	 */
	EPTSocialNotice Leave(int32 Player, TArray<int32>& OutTouched, int32 NextLeader = 0);
	/** The leader hands the lead to Target, a member (0 = nobody by that name): Promoted, or why not. */
	EPTSocialNotice Promote(int32 Leader, int32 Target, TArray<int32>& OutTouched);
	/** The leader removes Target (0 = nobody by that name). */
	EPTSocialNotice Kick(int32 Leader, int32 Target, TArray<int32>& OutTouched);

private:
	int32 FindParty(int32 Player) const;
};

namespace PTMegaphone
{
	/** A link (http, www., a .com / .br / .net address) or a phone (eight digits or more, spaces and dashes between). */
	PTGAMEPLAY_API bool HasLinkOrPhone(const FString& Text);
	/** One of Words as a whole word, in any case. */
	PTGAMEPLAY_API bool HasBlockedWord(const FString& Text, const TArray<FString>& Words);
	/** May this line go (pure; PT.Gameplay.Social.Megaphone)? A notice when it may not (MegaphoneEmpty...), else Count. */
	PTGAMEPLAY_API EPTSocialNotice Check(const FString& Text, int32 MaxLetters, double SecondsSinceLast, float Cooldown, const TArray<FString>& BlockedWords);
	/** When a ribbon asked for at Now starts, with the region's ribbon free again at FreeAt (pure). */
	PTGAMEPLAY_API double QueueStart(double Now, double FreeAt);
}

namespace PTSocial
{
	/** What the server makes of a chat line (pure): one line, trimmed; empty when nothing is left or it is too long. */
	PTGAMEPLAY_API FString CleanMessage(const FString& Text, int32 MaxLength);
	/** "/p Name the text": the private line the chat box accepts. False when Line is not one. */
	PTGAMEPLAY_API bool ParseWhisper(const FString& Line, FString& OutName, FString& OutText);
	/** The bit of a channel a player adds and removes (Trade, Help), else 0 (pure; saved as the counter "ChatChannels"). */
	PTGAMEPLAY_API uint8 OptionalChannelBit(EPTChatChannel Channel);
	/**
	 * What each of Sharers players takes of Xp: the total grows by BonusPerMember for each sharer beyond the first, then
	 * equal parts, rounded down, never less than 1 when there is any.
	 */
	PTGAMEPLAY_API int64 ShareXp(int64 Xp, int32 Sharers, float BonusPerMember = 0.f);

	/** A body's loot is available to its owner, a nearby party member, or everybody after the priority time (pure). */
	PTGAMEPLAY_API bool CanLootBody(bool bIsOwner, bool bSameParty, bool bNear, bool bOpenToAll);
	/**
	 * The region a place belongs to, for sharing experience: the zone's Region when it has one, else the map and
	 * whether the place is a town ("<Map>" or "<Map>.Town"). Height never matters.
	 */
	PTGAMEPLAY_API FString RegionKey(const FString& MapName, FName ZoneRegion, bool bSanctuary);
}

/**
 * Chat and parties of this game server (docs/gdd/social.md). Everything here runs on the server, called by the
 * player actions of APTPlayerController; clients only hear the answers. Friends and stored history are the backend's.
 */
UCLASS()
class PTGAMEPLAY_API UPTSocialSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/**
	 * Server, Net.Action.Announce (after the controller checked the item and the rules): a chat line for everyone, or a
	 * ribbon for the sender's region after the region's queue. Returns the seconds it waits (0: at once).
	 */
	float Announce(APTPlayerController& From, const FPTMegaphoneTier& Tier, const FString& Text);
	/** Delivers a cleaned line. A whisper to nobody or a party line with no party is told to the sender. */
	void Chat(APTPlayerController& From, EPTChatChannel Channel, const FString& TargetName, const FString& Text);
	void Invite(APTPlayerController& From, const FString& TargetName);
	void Answer(APTPlayerController& Target, bool bAccept);
	void Leave(APTPlayerController& Player);
	void Kick(APTPlayerController& Leader, const FString& TargetName);
	void Promote(APTPlayerController& Leader, const FString& TargetName);

	/** The controllers of Player's party, the leader first; empty with no party. */
	TArray<APTPlayerController*> GetPartyOf(const APTPlayerController& Player) const;
	/** Whether two players are in the same party (the local client's last server-sent party state is used there). */
	bool ArePartyMembers(const APTPlayerState& First, const APTPlayerState& Second) const;
	/** Server: the two are in one party and it shares this (a PTPartyOption bit). */
	bool SharesWith(const APTPlayerState& First, const APTPlayerState& Second, uint8 Option) const;
	/** Server: what Player's party shares (0 with no party). */
	uint8 GetPartyOptions(const APTPlayerController& Player) const;
	/** Server, Net.Action.PartyOptions: the leader sets what the party shares; every member hears the new state. */
	void SetPartyOptions(APTPlayerController& Leader, uint8 Bits);
	/** The region key at a place of this world (PTSocial::RegionKey). */
	FString RegionAt(const FVector& Where) const;
	APTPlayerController* FindPlayer(const FString& Name) const;
	/**
	 * Who takes a part of the experience of a defeat at Where that Winner owns: Winner, and the members of its party
	 * within UPTSocialSettings::ShareRadius. Whoever is far takes nothing.
	 */
	TArray<APTPlayerState*> GetXpSharers(APTPlayerState& Winner, const FVector& Where) const;

private:
	void HandleLogout(AGameModeBase* GameMode, AController* Exiting);
	APTPlayerController* FindPlayerById(int32 PlayerId) const;
	void SendState(const TArray<int32>& Players) const;

	FPTPartyBook Book;
	FDelegateHandle LogoutHandle;
	/** When each region's ribbon is free again (server time). */
	TMap<FString, double> RibbonFreeAt;
};
