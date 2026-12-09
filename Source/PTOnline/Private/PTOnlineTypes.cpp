// Copyright TamerOnline. All Rights Reserved.

#include "PTOnlineTypes.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace PTOnlinePrivate
{
	TSharedPtr<FJsonObject> ReadObject(const FString& Json)
	{
		TSharedPtr<FJsonObject> Object;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
		return FJsonSerializer::Deserialize(Reader, Object) ? Object : nullptr;
	}

	TArray<TSharedPtr<FJsonValue>> ReadArray(const FString& Json)
	{
		TArray<TSharedPtr<FJsonValue>> Values;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
		FJsonSerializer::Deserialize(Reader, Values);
		return Values;
	}
}

FString PTOnline::NormalizeName(const FString& Name)
{
	FString Result;
	bool bLastWasSpace = true; // leading spaces are dropped
	for (const TCHAR Char : Name)
	{
		const bool bSpace = FChar::IsWhitespace(Char);
		if (bSpace && bLastWasSpace)
		{
			continue;
		}
		Result.AppendChar(bSpace ? TEXT(' ') : Char);
		bLastWasSpace = bSpace;
	}
	Result.TrimEndInline();
	return Result;
}

EPTNameCheck PTOnline::CheckCharacterName(const FString& Name)
{
	const FString Clean = NormalizeName(Name);
	for (const TCHAR Char : Clean)
	{
		if (Char != TEXT(' ') && !FChar::IsAlpha(Char))
		{
			return EPTNameCheck::BadCharacter;
		}
	}
	if (Clean.Len() < MinNameLength)
	{
		return EPTNameCheck::TooShort;
	}
	return Clean.Len() > MaxNameLength ? EPTNameCheck::TooLong : EPTNameCheck::Ok;
}

FString PTOnline::ErrorKey(const FString& ResponseBody, int32 HttpStatus)
{
	if (HttpStatus == 0)
	{
		return TEXT("Login.Error.NoConnection");
	}
	// The database's own names (raise exception '<name>') and Auth's error codes, wherever they sit in the answer.
	static const TPair<const TCHAR*, const TCHAR*> Known[] = {
		{ TEXT("name_taken"), TEXT("Login.Error.NameTaken") },
		{ TEXT("name_invalid"), TEXT("Login.Error.NameInvalid") },
		{ TEXT("no_slot"), TEXT("Login.Error.NoSlot") },
		{ TEXT("world_closed"), TEXT("Login.Error.WorldClosed") },
		{ TEXT("no_server"), TEXT("Login.Error.NoServer") },
		{ TEXT("character_missing"), TEXT("Login.Error.CharacterMissing") },
		{ TEXT("not_logged_in"), TEXT("Login.Error.NotLoggedIn") },
		{ TEXT("invalid_credentials"), TEXT("Login.Error.BadCredentials") },
		{ TEXT("Invalid login credentials"), TEXT("Login.Error.BadCredentials") },
		{ TEXT("email_not_confirmed"), TEXT("Login.Error.EmailNotConfirmed") },
		{ TEXT("Email not confirmed"), TEXT("Login.Error.EmailNotConfirmed") },
		{ TEXT("user_already_exists"), TEXT("Login.Error.EmailInUse") },
		{ TEXT("User already registered"), TEXT("Login.Error.EmailInUse") },
		{ TEXT("weak_password"), TEXT("Login.Error.WeakPassword") },
		{ TEXT("email_address_invalid"), TEXT("Login.Error.BadEmail") },
		{ TEXT("validation_failed"), TEXT("Login.Error.BadEmail") },
		{ TEXT("over_email_send_rate_limit"), TEXT("Login.Error.TooManyEmails") },
		{ TEXT("over_request_rate_limit"), TEXT("Login.Error.TooManyRequests") },
		{ TEXT("email rate limit"), TEXT("Login.Error.TooManyEmails") },
	};
	for (const TPair<const TCHAR*, const TCHAR*>& Pair : Known)
	{
		if (ResponseBody.Contains(Pair.Key))
		{
			return Pair.Value;
		}
	}
	return HttpStatus == 401 || HttpStatus == 403 ? TEXT("Login.Error.NotLoggedIn") : TEXT("Login.Error.Unknown");
}

FPTOnlineSession PTOnline::ParseSession(const FString& Json)
{
	FPTOnlineSession Session;
	const TSharedPtr<FJsonObject> Object = PTOnlinePrivate::ReadObject(Json);
	if (!Object)
	{
		return Session;
	}
	Object->TryGetStringField(TEXT("access_token"), Session.AccessToken);
	Object->TryGetStringField(TEXT("refresh_token"), Session.RefreshToken);
	Object->TryGetNumberField(TEXT("expires_in"), Session.ExpiresIn);
	const TSharedPtr<FJsonObject>* User = nullptr;
	if (Object->TryGetObjectField(TEXT("user"), User) && User)
	{
		(*User)->TryGetStringField(TEXT("id"), Session.UserId);
		(*User)->TryGetStringField(TEXT("email"), Session.Email);
	}
	return Session;
}

TArray<FPTOnlineWorld> PTOnline::ParseWorlds(const FString& Json)
{
	TArray<FPTOnlineWorld> Worlds;
	for (const TSharedPtr<FJsonValue>& Value : PTOnlinePrivate::ReadArray(Json))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Object) && Object)
		{
			FPTOnlineWorld& World = Worlds.AddDefaulted_GetRef();
			(*Object)->TryGetNumberField(TEXT("id"), World.Id);
			(*Object)->TryGetStringField(TEXT("name"), World.Name);
			(*Object)->TryGetNumberField(TEXT("state"), World.State);
			(*Object)->TryGetNumberField(TEXT("max_characters"), World.MaxCharacters);
		}
	}
	return Worlds;
}

TArray<FPTOnlineCharacter> PTOnline::ParseCharacters(const FString& Json)
{
	TArray<FPTOnlineCharacter> Characters;
	for (const TSharedPtr<FJsonValue>& Value : PTOnlinePrivate::ReadArray(Json))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Object) && Object)
		{
			FPTOnlineCharacter& Character = Characters.AddDefaulted_GetRef();
			(*Object)->TryGetStringField(TEXT("id"), Character.Id);
			(*Object)->TryGetStringField(TEXT("name"), Character.Name);
			(*Object)->TryGetNumberField(TEXT("body"), Character.Body);
			(*Object)->TryGetNumberField(TEXT("trainer_level"), Character.TrainerLevel);
		}
	}
	return Characters;
}

namespace PTOnlinePrivate
{
	TArray<FString> ReadNames(const FJsonObject& Object)
	{
		TArray<FString> Names;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Object.TryGetArrayField(TEXT("names"), Values) && Values)
		{
			for (const TSharedPtr<FJsonValue>& Each : *Values)
			{
				FString Name;
				if (Each.IsValid() && Each->TryGetString(Name) && !Name.IsEmpty())
				{
					Names.Add(Name);
				}
			}
		}
		return Names;
	}
}

FPTOnlineGuild PTOnline::ParseGuild(const FString& Json)
{
	FPTOnlineGuild Guild;
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return Guild;
	}
	const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
	if (Root->TryGetStringField(TEXT("guild"), Guild.Id))
	{
		Root->TryGetStringField(TEXT("name"), Guild.Name);
		Root->TryGetStringField(TEXT("tag"), Guild.Tag);
		Root->TryGetNumberField(TEXT("xp"), Guild.Xp);
		const TSharedPtr<FJsonObject>* Today = nullptr;
		if (Root->TryGetObjectField(TEXT("today"), Today) && Today && Today->IsValid())
		{
			for (const auto& Entry : (*Today)->Values)
			{
				int32 Tier = 0;
				int32 Count = 0;
				if (LexTryParseString(Tier, *Entry.Key) && Tier >= 0 && Entry.Value.IsValid()
					&& Entry.Value->TryGetNumber(Count) && Count >= 0)
				{
					Guild.Today.Add(Tier, Count);
				}
			}
		}
		if (Root->TryGetArrayField(TEXT("members"), Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject>* Object = nullptr;
				FPTOnlineGuildMember Member;
				if (Value.IsValid() && Value->TryGetObject(Object) && Object && (*Object)->TryGetStringField(TEXT("character"), Member.CharacterId))
				{
					(*Object)->TryGetStringField(TEXT("name"), Member.Name);
					(*Object)->TryGetNumberField(TEXT("rank"), Member.Rank);
					(*Object)->TryGetNumberField(TEXT("points"), Member.Points);
					(*Object)->TryGetNumberField(TEXT("week"), Member.Week);
					(*Object)->TryGetNumberField(TEXT("level"), Member.Level);
					(*Object)->TryGetBoolField(TEXT("online"), Member.bOnline);
					Guild.Members.Add(MoveTemp(Member));
				}
			}
		}
		return Guild;
	}
	if (Root->TryGetArrayField(TEXT("invites"), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			FPTOnlineGuildInvite Invite;
			if (Value.IsValid() && Value->TryGetObject(Object) && Object && (*Object)->TryGetStringField(TEXT("invite"), Invite.InviteId))
			{
				(*Object)->TryGetStringField(TEXT("guild"), Invite.GuildName);
				(*Object)->TryGetStringField(TEXT("tag"), Invite.Tag);
				Guild.Invites.Add(MoveTemp(Invite));
			}
		}
	}
	return Guild;
}

TArray<FPTOnlineRankLine> PTOnline::ParseRanking(const FString& Json)
{
	TArray<FPTOnlineRankLine> Lines;
	for (const TSharedPtr<FJsonValue>& Value : PTOnlinePrivate::ReadArray(Json))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		FPTOnlineRankLine Line;
		if (Value.IsValid() && Value->TryGetObject(Object) && Object && (*Object)->TryGetStringField(TEXT("name"), Line.Name))
		{
			(*Object)->TryGetNumberField(TEXT("place"), Line.Place);
			(*Object)->TryGetNumberField(TEXT("trainer_level"), Line.Level);
			(*Object)->TryGetNumberField(TEXT("trainer_xp"), Line.Xp);
			(*Object)->TryGetStringField(TEXT("guild_tag"), Line.GuildTag); // null for no guild: stays empty
			Lines.Add(MoveTemp(Line));
		}
	}
	return Lines;
}

TArray<FPTOnlineMail> PTOnline::ParseMail(const FString& Json)
{
	TArray<FPTOnlineMail> Inbox;
	for (const TSharedPtr<FJsonValue>& Value : PTOnlinePrivate::ReadArray(Json))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		FPTOnlineMail Mail;
		if (!Value.IsValid() || !Value->TryGetObject(Object) || !Object || !(*Object)->TryGetStringField(TEXT("mail_id"), Mail.MailId))
		{
			continue;
		}
		(*Object)->TryGetStringField(TEXT("from_name"), Mail.FromName);
		(*Object)->TryGetStringField(TEXT("subject"), Mail.Subject);
		(*Object)->TryGetStringField(TEXT("body"), Mail.Body);
		(*Object)->TryGetNumberField(TEXT("money"), Mail.Money);
		FString Stamp;
		Mail.bRead = (*Object)->TryGetStringField(TEXT("read_at"), Stamp) && !Stamp.IsEmpty();
		Mail.bTaken = (*Object)->TryGetStringField(TEXT("taken_at"), Stamp) && !Stamp.IsEmpty();
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if ((*Object)->TryGetArrayField(TEXT("items"), Items))
		{
			for (const TSharedPtr<FJsonValue>& ItemValue : *Items)
			{
				const TSharedPtr<FJsonObject>* Item = nullptr;
				int32 ItemId = 0;
				int32 Count = 0;
				if (ItemValue.IsValid() && ItemValue->TryGetObject(Item) && Item && (*Item)->TryGetNumberField(TEXT("item_id"), ItemId)
					&& (*Item)->TryGetNumberField(TEXT("count"), Count) && ItemId > 0 && Count > 0)
				{
					Mail.Items.Emplace(ItemId, Count);
				}
			}
		}
		Inbox.Add(MoveTemp(Mail));
	}
	return Inbox;
}

TArray<FPTOnlineFriend> PTOnline::ParseFriends(const FString& Json)
{
	TArray<FPTOnlineFriend> Friends;
	for (const TSharedPtr<FJsonValue>& Value : PTOnlinePrivate::ReadArray(Json))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Object) && Object)
		{
			FPTOnlineFriend Friend;
			(*Object)->TryGetStringField(TEXT("account_id"), Friend.AccountId);
			(*Object)->TryGetBoolField(TEXT("online"), Friend.bOnline);
			Friend.Names = PTOnlinePrivate::ReadNames(**Object);
			if (!Friend.AccountId.IsEmpty() && Friend.Names.Num() > 0)
			{
				Friends.Add(MoveTemp(Friend));
			}
		}
	}
	return Friends;
}

TArray<FPTOnlineFriendRequest> PTOnline::ParseFriendRequests(const FString& Json)
{
	TArray<FPTOnlineFriendRequest> Requests;
	for (const TSharedPtr<FJsonValue>& Value : PTOnlinePrivate::ReadArray(Json))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Object) && Object)
		{
			FPTOnlineFriendRequest Request;
			(*Object)->TryGetStringField(TEXT("request_id"), Request.RequestId);
			(*Object)->TryGetBoolField(TEXT("incoming"), Request.bIncoming);
			Request.Names = PTOnlinePrivate::ReadNames(**Object);
			if (!Request.RequestId.IsEmpty())
			{
				Requests.Add(MoveTemp(Request));
			}
		}
	}
	return Requests;
}

bool PTOnline::ParsePlayTicket(const FString& Json, FString& OutTicket, FString& OutAddress)
{
	for (const TSharedPtr<FJsonValue>& Value : PTOnlinePrivate::ReadArray(Json))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Object) && Object && (*Object)->TryGetStringField(TEXT("ticket"), OutTicket))
		{
			(*Object)->TryGetStringField(TEXT("address"), OutAddress);
			return !OutTicket.IsEmpty();
		}
	}
	return false;
}

FString PTOnline::MakeUrl(const FString& ProjectUrl, const FString& Path)
{
	FString Base = ProjectUrl;
	while (Base.EndsWith(TEXT("/")))
	{
		Base.LeftChopInline(1);
	}
	return Base + TEXT("/") + (Path.StartsWith(TEXT("/")) ? Path.RightChop(1) : Path);
}

bool PTOnline::IsPasswordAcceptable(const FString& Password)
{
	bool bLetter = false;
	bool bDigit = false;
	for (const TCHAR Char : Password)
	{
		bLetter |= FChar::IsAlpha(Char);
		bDigit |= FChar::IsDigit(Char);
	}
	return Password.Len() >= 8 && bLetter && bDigit;
}

int32 PTOnline::LoginLockSeconds(int32 FailedAttempts)
{
	return FailedAttempts < 5 ? 0 : FMath::Min(30 * (FailedAttempts - 4), 300);
}
