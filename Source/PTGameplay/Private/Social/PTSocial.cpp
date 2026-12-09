// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTSocial.h"
#include "Social/PTTrade.h"
#include "Systems/PTRandomSubsystem.h"
#include "World/PTCapabilities.h"
#include "Quests/PTQuests.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "PTGameplay.h"

namespace PTSocialPrivate
{
	int32 IdOf(const AController& Player)
	{
		const APlayerState* State = Player.GetPlayerState<APlayerState>();
		return State ? State->GetPlayerId() : 0;
	}

	FString NameOf(const AController& Player)
	{
		const APlayerState* State = Player.GetPlayerState<APlayerState>();
		return State ? State->GetPlayerName() : FString();
	}
}

int32 FPTPartyBook::FindParty(int32 Player) const
{
	return Parties.IndexOfByPredicate([Player](const TArray<int32>& Party) { return Party.Contains(Player); });
}

TArray<int32> FPTPartyBook::MembersOf(int32 Player) const
{
	const int32 Index = FindParty(Player);
	return Parties.IsValidIndex(Index) ? Parties[Index] : TArray<int32>();
}

bool FPTPartyBook::Leads(int32 Player) const
{
	const int32 Index = FindParty(Player);
	return Parties.IsValidIndex(Index) && Parties[Index][0] == Player;
}

EPTSocialNotice FPTPartyBook::Invite(int32 From, int32 Target, double Now, int32 MaxSize, float Seconds)
{
	if (Target == 0)
	{
		return EPTSocialNotice::PlayerNotFound;
	}
	if (Target == From)
	{
		return EPTSocialNotice::Self;
	}
	const int32 Party = FindParty(From);
	if (Parties.IsValidIndex(Party))
	{
		if (Parties[Party][0] != From)
		{
			return EPTSocialNotice::NotLeader;
		}
		if (Parties[Party].Num() >= MaxSize)
		{
			return EPTSocialNotice::PartyFull;
		}
	}
	if (FindParty(Target) != INDEX_NONE)
	{
		return EPTSocialNotice::TargetInParty;
	}
	if (const FInvite* Waiting = Invites.Find(Target); Waiting && Waiting->Expires > Now)
	{
		return EPTSocialNotice::TargetBusy;
	}
	FInvite& Asked = Invites.Add(Target);
	Asked.From = From;
	Asked.Expires = Now + Seconds;
	return EPTSocialNotice::InviteSent;
}

EPTSocialNotice FPTPartyBook::Answer(int32 Target, bool bAccept, double Now, int32 MaxSize, int32& OutFrom, uint8 NewPartyOptions)
{
	OutFrom = 0;
	FInvite Asked;
	if (!Invites.RemoveAndCopyValue(Target, Asked) || Asked.Expires <= Now)
	{
		return EPTSocialNotice::InviteGone;
	}
	OutFrom = Asked.From;
	if (!bAccept)
	{
		return EPTSocialNotice::InviteDeclined;
	}
	if (FindParty(Target) != INDEX_NONE)
	{
		return EPTSocialNotice::TargetInParty;
	}
	const int32 Party = FindParty(Asked.From);
	if (!Parties.IsValidIndex(Party))
	{
		// The first invite accepted makes the party: who asked leads.
		Options.SetNum(Parties.Num(), EAllowShrinking::No);
		Parties.Add({Asked.From, Target});
		Options.Add(NewPartyOptions & PTPartyOption::All);
		return EPTSocialNotice::Joined;
	}
	if (Parties[Party][0] != Asked.From)
	{
		return EPTSocialNotice::InviteGone;
	}
	if (Parties[Party].Num() >= MaxSize)
	{
		return EPTSocialNotice::PartyFull;
	}
	Parties[Party].Add(Target);
	return EPTSocialNotice::Joined;
}

EPTSocialNotice FPTPartyBook::Leave(int32 Player, TArray<int32>& OutTouched, int32 NextLeader)
{
	OutTouched.Reset();
	Invites.Remove(Player);
	const int32 Party = FindParty(Player);
	if (!Parties.IsValidIndex(Party))
	{
		return EPTSocialNotice::NotInParty;
	}
	OutTouched = Parties[Party];
	// The next in line leads (the members are kept in the order they joined), or the one picked for a dropped leader.
	const bool bLeader = Parties[Party][0] == Player;
	Parties[Party].Remove(Player);
	if (Parties[Party].Num() < 2)
	{
		Parties.RemoveAt(Party);
		if (Options.IsValidIndex(Party))
		{
			Options.RemoveAt(Party);
		}
	}
	else if (bLeader)
	{
		Parties[Party].Swap(0, FMath::Clamp(NextLeader, 0, Parties[Party].Num() - 1));
	}
	return EPTSocialNotice::Left;
}

uint8 FPTPartyBook::OptionsOf(int32 Player) const
{
	const int32 Party = FindParty(Player);
	return !Parties.IsValidIndex(Party) ? 0 : Options.IsValidIndex(Party) ? Options[Party] : PTPartyOption::Xp;
}

EPTSocialNotice FPTPartyBook::SetOptions(int32 Leader, uint8 Bits, TArray<int32>& OutTouched)
{
	OutTouched.Reset();
	const int32 Party = FindParty(Leader);
	if (!Parties.IsValidIndex(Party))
	{
		return EPTSocialNotice::NotInParty;
	}
	if (Parties[Party][0] != Leader)
	{
		return EPTSocialNotice::NotLeader;
	}
	if (!Options.IsValidIndex(Party))
	{
		Options.SetNumZeroed(Parties.Num());
	}
	Options[Party] = Bits & PTPartyOption::All;
	OutTouched = Parties[Party];
	return EPTSocialNotice::OptionsChanged;
}

EPTSocialNotice FPTPartyBook::Kick(int32 Leader, int32 Target, TArray<int32>& OutTouched)
{
	OutTouched.Reset();
	const int32 Party = FindParty(Leader);
	if (!Parties.IsValidIndex(Party))
	{
		return EPTSocialNotice::NotInParty;
	}
	if (Parties[Party][0] != Leader)
	{
		return EPTSocialNotice::NotLeader;
	}
	if (Target == Leader)
	{
		return EPTSocialNotice::Self;
	}
	if (Target == 0 || !Parties[Party].Contains(Target))
	{
		return EPTSocialNotice::PlayerNotFound;
	}
	Leave(Target, OutTouched);
	return EPTSocialNotice::Kicked;
}

EPTSocialNotice FPTPartyBook::Promote(int32 Leader, int32 Target, TArray<int32>& OutTouched)
{
	OutTouched.Reset();
	const int32 Party = FindParty(Leader);
	if (!Parties.IsValidIndex(Party))
	{
		return EPTSocialNotice::NotInParty;
	}
	if (Parties[Party][0] != Leader)
	{
		return EPTSocialNotice::NotLeader;
	}
	if (Target == Leader)
	{
		return EPTSocialNotice::Self;
	}
	if (Target == 0 || !Parties[Party].Contains(Target))
	{
		return EPTSocialNotice::PlayerNotFound;
	}
	// The first member leads: the new leader goes to the front, everyone else keeps the order.
	Parties[Party].Remove(Target);
	Parties[Party].Insert(Target, 0);
	OutTouched = Parties[Party];
	return EPTSocialNotice::Promoted;
}

FString PTSocial::CleanMessage(const FString& Text, int32 MaxLength)
{
	FString Clean = Text;
	for (TCHAR& Char : Clean)
	{
		if (Char == TEXT('\n') || Char == TEXT('\r') || Char == TEXT('\t'))
		{
			Char = TEXT(' ');
		}
	}
	Clean.TrimStartAndEndInline();
	return Clean.Len() <= MaxLength ? Clean : FString();
}

bool PTSocial::ParseWhisper(const FString& Line, FString& OutName, FString& OutText)
{
	FString Rest = Line.TrimStart();
	if (!Rest.StartsWith(TEXT("/p "), ESearchCase::IgnoreCase))
	{
		return false;
	}
	Rest = Rest.RightChop(3).TrimStart();
	if (!Rest.Split(TEXT(" "), &OutName, &OutText))
	{
		return false;
	}
	OutText.TrimStartAndEndInline();
	return !OutName.IsEmpty() && !OutText.IsEmpty();
}

int64 PTSocial::ShareXp(int64 Xp, int32 Sharers, float BonusPerMember)
{
	if (Xp <= 0)
	{
		return 0;
	}
	const int32 Count = FMath::Max(Sharers, 1);
	const double Total = static_cast<double>(Xp) * (1.0 + FMath::Max(BonusPerMember, 0.f) * (Count - 1));
	return FMath::Max<int64>(FMath::FloorToInt64(Total / Count), 1);
}

bool PTSocial::CanLootBody(bool bIsOwner, bool bSameParty, bool bNear, bool bOpenToAll)
{
	return bIsOwner || (bSameParty && bNear) || bOpenToAll;
}

FString PTSocial::RegionKey(const FString& MapName, FName ZoneRegion, bool bSanctuary)
{
	return !ZoneRegion.IsNone() ? MapName + TEXT(".") + ZoneRegion.ToString() : PTQuests::PlaceKey(MapName, bSanctuary);
}

FString UPTSocialSubsystem::RegionAt(const FVector& Where) const
{
	const UWorld* World = GetWorld();
	const UPTZoneSubsystem* Zones = World ? UPTZoneSubsystem::Get(World) : nullptr;
	const FPTZoneRules Rules = Zones ? Zones->GetRulesAt(Where) : FPTZoneRules();
	return PTSocial::RegionKey(World ? UWorld::RemovePIEPrefix(World->GetMapName()) : FString(), Rules.Region, Rules.bSanctuary);
}

bool UPTSocialSubsystem::SharesWith(const APTPlayerState& First, const APTPlayerState& Second, uint8 Option) const
{
	if (!ArePartyMembers(First, Second))
	{
		return false;
	}
	if (const UWorld* World = GetWorld(); World && World->GetNetMode() == NM_Client)
	{
		const APTPlayerController* LocalController = Cast<APTPlayerController>(First.GetOwningController());
		return LocalController && (LocalController->GetPartyOptions() & Option) != 0;
	}
	return (Book.OptionsOf(First.GetPlayerId()) & Option) != 0;
}

uint8 UPTSocialSubsystem::GetPartyOptions(const APTPlayerController& Player) const
{
	return Book.OptionsOf(PTSocialPrivate::IdOf(Player));
}

void UPTSocialSubsystem::SetPartyOptions(APTPlayerController& Leader, uint8 Bits)
{
	TArray<int32> Touched;
	const EPTSocialNotice Result = Book.SetOptions(PTSocialPrivate::IdOf(Leader), Bits, Touched);
	if (Result != EPTSocialNotice::OptionsChanged)
	{
		Leader.ClientSocialNotice(static_cast<uint8>(Result), FString());
		return;
	}
	const FString Name = PTSocialPrivate::NameOf(Leader);
	UE_LOG(LogPTGameplay, Log, TEXT("Party: %s set what the party shares to %d"), *Name, Bits & PTPartyOption::All);
	SendState(Touched);
	for (const int32 Id : Touched)
	{
		if (APTPlayerController* Member = FindPlayerById(Id))
		{
			Member->ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::OptionsChanged), Name);
		}
	}
}

TArray<APTPlayerState*> UPTSocialSubsystem::GetXpSharers(APTPlayerState& Winner, const FVector& Where) const
{
	TArray<APTPlayerState*> Sharers = {&Winner};
	const APTPlayerController* Owner = Cast<APTPlayerController>(Winner.GetOwner());
	if (!Owner)
	{
		return Sharers;
	}
	// The members in the same region as the defeat share it, at any distance and height, when the party shares
	// experience (the owner, 18/10: the region, not a radius).
	if ((GetPartyOptions(*Owner) & PTPartyOption::Xp) == 0)
	{
		return Sharers;
	}
	const FString Region = RegionAt(Where);
	for (const APTPlayerController* Member : GetPartyOf(*Owner))
	{
		APTPlayerState* State = Member->GetPlayerState<APTPlayerState>();
		const APawn* Body = Member->GetPawn();
		if (State && State != &Winner && Body && RegionAt(Body->GetActorLocation()) == Region)
		{
			Sharers.Add(State);
		}
	}
	return Sharers;
}

void UPTSocialSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() != NM_Client)
	{
		LogoutHandle = FGameModeEvents::GameModeLogoutEvent.AddUObject(this, &ThisClass::HandleLogout);
	}
}

void UPTSocialSubsystem::Deinitialize()
{
	FGameModeEvents::GameModeLogoutEvent.Remove(LogoutHandle);
	Super::Deinitialize();
}

void UPTSocialSubsystem::HandleLogout(AGameModeBase* GameMode, AController* Exiting)
{
	if (!Exiting || Exiting->GetWorld() != GetWorld())
	{
		return;
	}
	// Whoever drops off leaves the party and is invited again after coming back; a leader who drops off hands the
	// lead to a random member, and the party goes on (the owner, 19/10).
	TArray<int32> Touched;
	const int32 Id = PTSocialPrivate::IdOf(*Exiting);
	int32 NextLeader = 0;
	if (Book.Leads(Id))
	{
		const int32 Staying = Book.MembersOf(Id).Num() - 1;
		UPTRandomSubsystem* Random = GetWorld()->GetSubsystem<UPTRandomSubsystem>();
		NextLeader = Random && Staying > 1 ? Random->RollRange(TEXT("PartyLeader"), 0, Staying - 1, Exiting->GetName()) : 0;
	}
	if (Book.Leave(Id, Touched, NextLeader) == EPTSocialNotice::Left)
	{
		Touched.Remove(Id);
		SendState(Touched);
	}
}

APTPlayerController* UPTSocialSubsystem::FindPlayer(const FString& Name) const
{
	const FString Wanted = Name.TrimStartAndEnd();
	if (const UWorld* World = GetWorld(); World && !Wanted.IsEmpty())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APTPlayerController* Player = Cast<APTPlayerController>(It->Get());
			if (Player && PTSocialPrivate::NameOf(*Player).Equals(Wanted, ESearchCase::IgnoreCase))
			{
				return Player;
			}
		}
	}
	return nullptr;
}

APTPlayerController* UPTSocialSubsystem::FindPlayerById(int32 PlayerId) const
{
	if (const UWorld* World = GetWorld(); World && PlayerId != 0)
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APTPlayerController* Player = Cast<APTPlayerController>(It->Get());
			if (Player && PTSocialPrivate::IdOf(*Player) == PlayerId)
			{
				return Player;
			}
		}
	}
	return nullptr;
}

TArray<APTPlayerController*> UPTSocialSubsystem::GetPartyOf(const APTPlayerController& Player) const
{
	TArray<APTPlayerController*> Members;
	for (const int32 Id : Book.MembersOf(PTSocialPrivate::IdOf(Player)))
	{
		if (APTPlayerController* Member = FindPlayerById(Id))
		{
			Members.Add(Member);
		}
	}
	return Members;
}

bool UPTSocialSubsystem::ArePartyMembers(const APTPlayerState& First, const APTPlayerState& Second) const
{
	if (&First == &Second)
	{
		return false;
	}
	if (const UWorld* World = GetWorld(); World && World->GetNetMode() == NM_Client)
	{
		const APTPlayerController* LocalController = Cast<APTPlayerController>(First.GetOwningController());
		const FString SecondName = Second.GetPlayerName();
		return LocalController && !SecondName.IsEmpty() && LocalController->GetPartyNames().ContainsByPredicate(
			[&SecondName](const FString& Name) { return Name.Equals(SecondName, ESearchCase::IgnoreCase); });
	}
	const TArray<int32> Members = Book.MembersOf(First.GetPlayerId());
	return Members.Contains(Second.GetPlayerId());
}

void UPTSocialSubsystem::SendState(const TArray<int32>& Players) const
{
	for (const int32 Id : Players)
	{
		APTPlayerController* Player = FindPlayerById(Id);
		if (!Player)
		{
			continue;
		}
		TArray<FString> Names;
		for (const APTPlayerController* Member : GetPartyOf(*Player))
		{
			Names.Add(PTSocialPrivate::NameOf(*Member));
		}
		Player->ClientPartyState(Names, Book.OptionsOf(Id));
	}
}

uint8 PTSocial::OptionalChannelBit(EPTChatChannel Channel)
{
	return Channel == EPTChatChannel::Trade ? 1 : Channel == EPTChatChannel::Help ? 2 : 0;
}

bool PTMegaphone::HasLinkOrPhone(const FString& Text)
{
	const FString Lower = Text.ToLower();
	for (const TCHAR* Mark : { TEXT("http"), TEXT("www."), TEXT(".com"), TEXT(".br"), TEXT(".net"), TEXT(".gg") })
	{
		if (Lower.Contains(Mark))
		{
			return true;
		}
	}
	int32 Digits = 0;
	for (const TCHAR Char : Text)
	{
		if (FChar::IsDigit(Char))
		{
			if (++Digits >= 8)
			{
				return true;
			}
		}
		else if (Char != TEXT(' ') && Char != TEXT('-') && Char != TEXT('.') && Char != TEXT('(') && Char != TEXT(')'))
		{
			Digits = 0;
		}
	}
	return false;
}

bool PTMegaphone::HasBlockedWord(const FString& Text, const TArray<FString>& Words)
{
	FString Spaced = Text.ToLower();
	for (const TCHAR* Sign : { TEXT(","), TEXT("."), TEXT("!"), TEXT("?"), TEXT(";"), TEXT(":") })
	{
		Spaced.ReplaceInline(Sign, TEXT(" "));
	}
	TArray<FString> Parts;
	Spaced.ParseIntoArrayWS(Parts);
	for (const FString& Word : Words)
	{
		if (!Word.IsEmpty() && Parts.Contains(Word.ToLower()))
		{
			return true;
		}
	}
	return false;
}

EPTSocialNotice PTMegaphone::Check(const FString& Text, int32 MaxLetters, double SecondsSinceLast, float Cooldown, const TArray<FString>& BlockedWords)
{
	const FString Trimmed = Text.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return EPTSocialNotice::MegaphoneEmpty;
	}
	if (Trimmed.Len() > MaxLetters)
	{
		return EPTSocialNotice::MegaphoneTooLong;
	}
	if (HasLinkOrPhone(Trimmed) || HasBlockedWord(Trimmed, BlockedWords))
	{
		return EPTSocialNotice::MegaphoneBlocked;
	}
	if (SecondsSinceLast < Cooldown)
	{
		return EPTSocialNotice::MegaphoneTooSoon;
	}
	return EPTSocialNotice::Count;
}

double PTMegaphone::QueueStart(double Now, double FreeAt)
{
	return FMath::Max(Now, FreeAt);
}

float UPTSocialSubsystem::Announce(APTPlayerController& From, const FPTMegaphoneTier& Tier, const FString& Text)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0.f;
	}
	const FString Name = PTSocialPrivate::NameOf(From);
	if (Tier.RibbonSeconds <= 0.f)
	{
		// The simple megaphone: a highlighted line in every player's chat.
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (APTPlayerController* Other = Cast<APTPlayerController>(It->Get()))
			{
				Other->ClientChat(static_cast<uint8>(EPTChatChannel::Announce), Name, FString(), Text);
			}
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Megaphone (chat) %s: %s"), *Name, *Text);
		return 0.f;
	}
	// The region's megaphone: a ribbon on top for the players of the sender's region, one after another. The gold one
	// reaches the whole server (its own queue).
	const bool bServerWide = Tier.bServerWide;
	const FString Region = bServerWide ? FString(TEXT("*server*")) : From.GetPawn() ? RegionAt(From.GetPawn()->GetActorLocation()) : FString();
	const double Now = World->GetTimeSeconds();
	double& FreeAt = RibbonFreeAt.FindOrAdd(Region);
	const double Start = PTMegaphone::QueueStart(Now, FreeAt);
	FreeAt = Start + Tier.RibbonSeconds;
	const FString Ribbon = FString::Printf(TEXT("%s: %s"), *Name, *Text);
	auto Show = [WeakThis = TWeakObjectPtr<ThisClass>(this), Region, Ribbon, bServerWide]()
	{
		ThisClass* Self = WeakThis.Get();
		UWorld* Here = Self ? Self->GetWorld() : nullptr;
		if (!Here)
		{
			return;
		}
		for (FConstPlayerControllerIterator It = Here->GetPlayerControllerIterator(); It; ++It)
		{
			APTPlayerController* Other = Cast<APTPlayerController>(It->Get());
			if (Other && Other->GetPawn() && (bServerWide || Self->RegionAt(Other->GetPawn()->GetActorLocation()) == Region))
			{
				Other->ClientAnnounce(static_cast<uint8>(bServerWide ? EPTAnnounceKind::PlayerGold : EPTAnnounceKind::Player), Ribbon);
			}
		}
	};
	if (Start <= Now)
	{
		Show();
	}
	else
	{
		FTimerHandle Timer;
		World->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateLambda(Show), static_cast<float>(Start - Now), false);
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Megaphone (region %s, in %.1f s) %s: %s"), *Region, Start - Now, *Name, *Text);
	return static_cast<float>(Start - Now);
}

void UPTSocialSubsystem::Chat(APTPlayerController& From, EPTChatChannel Channel, const FString& TargetName, const FString& Text)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FString Name = PTSocialPrivate::NameOf(From);
	const uint8 Wire = static_cast<uint8>(Channel);
	TArray<APTPlayerController*> Hearers;
	FString Target;
	switch (Channel)
	{
	case EPTChatChannel::Say:
	case EPTChatChannel::World:
	{
		const APawn* Body = From.GetPawn();
		const float Radius = GetDefault<UPTSocialSettings>()->SayRadius;
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APTPlayerController* Other = Cast<APTPlayerController>(It->Get());
			if (!Other)
			{
				continue;
			}
			const APawn* OtherBody = Other->GetPawn();
			const bool bNear = Other == &From || (Body && OtherBody && FVector::DistSquared(Body->GetActorLocation(), OtherBody->GetActorLocation()) <= FMath::Square(Radius));
			if (Channel == EPTChatChannel::World || bNear)
			{
				Hearers.Add(Other);
			}
		}
		break;
	}
	case EPTChatChannel::Trade:
	case EPTChatChannel::Help:
	{
		// Everyone who added the channel (the sender too: ServerChat let only a member write).
		const uint8 Bit = PTSocial::OptionalChannelBit(Channel);
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APTPlayerController* Other = Cast<APTPlayerController>(It->Get());
			const APTPlayerState* OtherState = Other ? Other->GetPlayerState<APTPlayerState>() : nullptr;
			if (OtherState && (OtherState->GetChatChannels() & Bit) != 0)
			{
				Hearers.Add(Other);
			}
		}
		break;
	}
	case EPTChatChannel::Deal:
		// The trade's talk: only its two players, only while it is open.
		if (UPTTradeSubsystem* Trades = UPTTradeSubsystem::Get(&From))
		{
			Hearers = Trades->GetTradePair(From);
		}
		if (Hearers.IsEmpty())
		{
			From.ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::NoTrade), FString());
			return;
		}
		break;
	case EPTChatChannel::Guild:
	{
		// The guild's members on this server (the guild comes from the backend's server door when a character loads).
		const APTPlayerState* Writer = From.GetPlayerState<APTPlayerState>();
		const FString Guild = Writer ? Writer->GetGuildId() : FString();
		if (Guild.IsEmpty())
		{
			From.ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::NotInGuild), FString());
			return;
		}
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APTPlayerController* Other = Cast<APTPlayerController>(It->Get());
			const APTPlayerState* OtherState = Other ? Other->GetPlayerState<APTPlayerState>() : nullptr;
			if (OtherState && OtherState->GetGuildId() == Guild)
			{
				Hearers.Add(Other);
			}
		}
		break;
	}
	case EPTChatChannel::Party:
		Hearers = GetPartyOf(From);
		if (Hearers.IsEmpty())
		{
			From.ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::NotInParty), FString());
			return;
		}
		break;
	case EPTChatChannel::Whisper:
	{
		APTPlayerController* Other = FindPlayer(TargetName);
		if (!Other || Other == &From)
		{
			From.ClientSocialNotice(static_cast<uint8>(Other ? EPTSocialNotice::Self : EPTSocialNotice::PlayerNotFound), TargetName.TrimStartAndEnd());
			return;
		}
		Target = PTSocialPrivate::NameOf(*Other);
		Hearers = {&From, Other};
		break;
	}
	default:
		return;
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Chat [%s] %s%s%s: %s"), *UEnum::GetDisplayValueAsText(Channel).ToString(), *Name,
		Target.IsEmpty() ? TEXT("") : TEXT(" > "), *Target, *Text);
	for (APTPlayerController* Hearer : Hearers)
	{
		Hearer->ClientChat(Wire, Name, Target, Text);
	}
}

void UPTSocialSubsystem::Invite(APTPlayerController& From, const FString& TargetName)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const UPTSocialSettings* Settings = GetDefault<UPTSocialSettings>();
	APTPlayerController* Target = FindPlayer(TargetName);
	const EPTSocialNotice Result = Book.Invite(PTSocialPrivate::IdOf(From), Target ? PTSocialPrivate::IdOf(*Target) : 0,
		World->GetTimeSeconds(), Settings->MaxPartySize, Settings->InviteSeconds);
	From.ClientSocialNotice(static_cast<uint8>(Result), Target ? PTSocialPrivate::NameOf(*Target) : TargetName.TrimStartAndEnd());
	if (Result == EPTSocialNotice::InviteSent)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("Party: %s invited %s"), *PTSocialPrivate::NameOf(From), *PTSocialPrivate::NameOf(*Target));
		Target->ClientPartyInvite(PTSocialPrivate::NameOf(From), Settings->InviteSeconds);
	}
}

void UPTSocialSubsystem::Answer(APTPlayerController& Target, bool bAccept)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	int32 FromId = 0;
	const int32 TargetId = PTSocialPrivate::IdOf(Target);
	const EPTSocialNotice Result = Book.Answer(TargetId, bAccept, World->GetTimeSeconds(), GetDefault<UPTSocialSettings>()->MaxPartySize, FromId,
		static_cast<uint8>(GetDefault<UPTSocialSettings>()->DefaultPartyOptions));
	APTPlayerController* From = FindPlayerById(FromId);
	const FString TargetName = PTSocialPrivate::NameOf(Target);
	if (Result == EPTSocialNotice::Joined)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("Party: %s joined the party of %s"), *TargetName, From ? *PTSocialPrivate::NameOf(*From) : TEXT("?"));
		const TArray<int32> Members = Book.MembersOf(TargetId);
		SendState(Members);
		for (const int32 Id : Members)
		{
			if (APTPlayerController* Member = FindPlayerById(Id))
			{
				Member->ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::Joined), TargetName);
			}
		}
		return;
	}
	if (Result == EPTSocialNotice::InviteDeclined)
	{
		if (From)
		{
			From->ClientSocialNotice(static_cast<uint8>(Result), TargetName);
		}
		return;
	}
	Target.ClientSocialNotice(static_cast<uint8>(Result), From ? PTSocialPrivate::NameOf(*From) : FString());
}

void UPTSocialSubsystem::Leave(APTPlayerController& Player)
{
	TArray<int32> Touched;
	const EPTSocialNotice Result = Book.Leave(PTSocialPrivate::IdOf(Player), Touched);
	if (Result != EPTSocialNotice::Left)
	{
		Player.ClientSocialNotice(static_cast<uint8>(Result), FString());
		return;
	}
	const FString Name = PTSocialPrivate::NameOf(Player);
	UE_LOG(LogPTGameplay, Log, TEXT("Party: %s left its party"), *Name);
	SendState(Touched);
	for (const int32 Id : Touched)
	{
		if (APTPlayerController* Member = FindPlayerById(Id))
		{
			Member->ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::Left), Name);
		}
	}
}

void UPTSocialSubsystem::Kick(APTPlayerController& Leader, const FString& TargetName)
{
	TArray<int32> Touched;
	APTPlayerController* Target = FindPlayer(TargetName);
	const EPTSocialNotice Result = Book.Kick(PTSocialPrivate::IdOf(Leader), Target ? PTSocialPrivate::IdOf(*Target) : 0, Touched);
	if (Result != EPTSocialNotice::Kicked)
	{
		Leader.ClientSocialNotice(static_cast<uint8>(Result), TargetName.TrimStartAndEnd());
		return;
	}
	const FString Name = PTSocialPrivate::NameOf(*Target);
	UE_LOG(LogPTGameplay, Log, TEXT("Party: %s removed %s"), *PTSocialPrivate::NameOf(Leader), *Name);
	SendState(Touched);
	for (const int32 Id : Touched)
	{
		if (APTPlayerController* Member = FindPlayerById(Id))
		{
			Member->ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::Kicked), Name);
		}
	}
}

void UPTSocialSubsystem::Promote(APTPlayerController& Leader, const FString& TargetName)
{
	TArray<int32> Touched;
	APTPlayerController* Target = FindPlayer(TargetName);
	const EPTSocialNotice Result = Book.Promote(PTSocialPrivate::IdOf(Leader), Target ? PTSocialPrivate::IdOf(*Target) : 0, Touched);
	if (Result != EPTSocialNotice::Promoted)
	{
		Leader.ClientSocialNotice(static_cast<uint8>(Result), TargetName.TrimStartAndEnd());
		return;
	}
	const FString Name = PTSocialPrivate::NameOf(*Target);
	UE_LOG(LogPTGameplay, Log, TEXT("Party: %s gave the lead to %s"), *PTSocialPrivate::NameOf(Leader), *Name);
	SendState(Touched);
	for (const int32 Id : Touched)
	{
		if (APTPlayerController* Member = FindPlayerById(Id))
		{
			Member->ClientSocialNotice(static_cast<uint8>(EPTSocialNotice::Promoted), Name);
		}
	}
}
