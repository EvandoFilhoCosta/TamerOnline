// Copyright TamerOnline. All Rights Reserved.

#include "PTServerBackendSubsystem.h"
#include "PTOnline.h"
#include "PTOnlineSubsystem.h"
#include "PTOnlineTypes.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Framework/PTPlayerState.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "TimerManager.h"

bool PTServerBackend::ShouldRun(bool bConfigured, bool bEnabled, bool bUnattended, bool bForcedOn, bool bForcedOff)
{
	return bConfigured && !bForcedOff && (bForcedOn || (bEnabled && !bUnattended));
}

FString PTServerBackend::CheckAdmission(bool bRunning, bool bRegistered, bool bHasTicket, bool bRequireTicket)
{
	if (!bRunning)
	{
		return FString(); // no backend: as before M5 (a ticket, if any, is ignored)
	}
	if (!bHasTicket)
	{
		return bRequireTicket ? TEXT("ticket_required") : FString();
	}
	return bRegistered ? FString() : TEXT("server_not_ready");
}

bool PTServerBackend::ParseUuid(const FString& Answer, FString& OutUuid)
{
	FString Text = Answer.TrimStartAndEnd().TrimQuotes();
	FGuid Parsed;
	if (!FGuid::Parse(Text, Parsed) || !Parsed.IsValid())
	{
		return false;
	}
	OutUuid = Parsed.ToString(EGuidFormats::DigitsWithHyphensLower);
	return true;
}

bool PTServerBackend::ParseUuidList(const FString& Answer, TArray<FString>& OutUuids)
{
	TArray<TSharedPtr<FJsonValue>> Values;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Answer);
	if (!FJsonSerializer::Deserialize(Reader, Values))
	{
		return false;
	}
	for (const TSharedPtr<FJsonValue>& Value : Values)
	{
		FString Uuid;
		if (Value.IsValid() && ParseUuid(Value->AsString(), Uuid))
		{
			OutUuids.Add(Uuid);
		}
	}
	return true;
}

FString PTServerBackend::MakeSaveBody(const FString& ServerId, const FString& Secret, const FString& CharacterId, int32 Version, const FString& DataJson)
{
	return FString::Printf(TEXT("{\"p_server\":\"%s\",\"p_secret\":\"%s\",\"p_character\":\"%s\",\"p_version\":%d,\"p_data\":%s}"),
		*ServerId, *Secret, *CharacterId, Version, DataJson.IsEmpty() ? TEXT("{}") : *DataJson);
}

void UPTServerBackendSubsystem::Deinitialize()
{
	if (const UGameInstance* Instance = GetGameInstance())
	{
		Instance->GetTimerManager().ClearTimer(HeartbeatTimer);
		Instance->GetTimerManager().ClearTimer(AutosaveTimer);
		Instance->GetTimerManager().ClearTimer(SoonTimer);
	}
	Super::Deinitialize();
}

void UPTServerBackendSubsystem::Post(const FString& Function, const FString& Body, TFunction<void(int32, const FString&)> OnAnswer)
{
	const UPTOnlineSettings* Settings = GetDefault<UPTOnlineSettings>();
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetVerb(TEXT("POST"));
	Request->SetURL(PTOnline::MakeUrl(Settings->ProjectUrl, TEXT("rest/v1/rpc/") + Function));
	Request->SetHeader(TEXT("apikey"), Settings->PublishableKey);
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetContentAsString(Body);
	Request->SetTimeout(15.f);
	Request->OnProcessRequestComplete().BindWeakLambda(this, [OnAnswer = MoveTemp(OnAnswer)](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
	{
		OnAnswer(bConnected && Response.IsValid() ? Response->GetResponseCode() : 0, Response.IsValid() ? Response->GetContentAsString() : FString());
	});
	Request->ProcessRequest();
}

FString UPTServerBackendSubsystem::ProofFields() const
{
	return FString::Printf(TEXT("\"p_server\":\"%s\",\"p_secret\":\"%s\""), *ServerId, *Secret);
}

void UPTServerBackendSubsystem::ServerStarted(UWorld& World)
{
	const UPTOnlineSettings* Settings = GetDefault<UPTOnlineSettings>();
	bRunning = PTServerBackend::ShouldRun(Settings->IsConfigured(), Settings->bServerBackend, FApp::IsUnattended(),
		FParse::Param(FCommandLine::Get(), TEXT("PTBackend")), FParse::Param(FCommandLine::Get(), TEXT("PTNoBackend")));
	if (!bRunning)
	{
		return;
	}
	// Development: the server's secret is made once and kept in Saved/ (git-ignored). A real server gets its id and
	// secret from its machine's environment (M10); this door is closed on a world with real players.
	const FString SecretFile = FPaths::ProjectSavedDir() / TEXT("PTOnline") / TEXT("DevServerSecret.txt");
	if (!FFileHelper::LoadFileToString(Secret, *SecretFile) || Secret.Len() < 24)
	{
		Secret = FGuid::NewGuid().ToString(EGuidFormats::Digits) + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		FFileHelper::SaveStringToFile(Secret, *SecretFile);
	}
	Secret.TrimStartAndEndInline();
	const FString Address = FString::Printf(TEXT("%s:%d"), *Settings->DevServerHost, World.URL.Port);
	const FString Body = FString::Printf(TEXT("{\"p_world\":%d,\"p_address\":\"%s\",\"p_secret\":\"%s\"}"), Settings->DefaultWorldId, *Address, *Secret);
	Post(TEXT("server_register_dev"), Body, [this, Address](int32 Status, const FString& Answer)
	{
		if (Status < 200 || Status >= 300 || !PTServerBackend::ParseUuid(Answer, ServerId))
		{
			UE_LOG(LogPTOnline, Warning, TEXT("This server could not register in the backend (status %d: %s). Players with a ticket are refused; the others play unsaved."),
				Status, *Answer.Left(200));
			return;
		}
		UE_LOG(LogPTOnline, Log, TEXT("Server registered in the backend as %s at %s"), *ServerId, *Address);
		const UPTOnlineSettings* Config = GetDefault<UPTOnlineSettings>();
		FTimerManager& Timers = GetGameInstance()->GetTimerManager();
		Timers.SetTimer(HeartbeatTimer, FTimerDelegate::CreateUObject(this, &ThisClass::Heartbeat), FMath::Max(Config->HeartbeatSeconds, 5.f), true);
		Timers.SetTimer(AutosaveTimer, FTimerDelegate::CreateUObject(this, &ThisClass::Autosave), FMath::Max(Config->AutosaveSeconds, 5.f), true);
	});
}

void UPTServerBackendSubsystem::AdmitPlayer(const FString& Options, TFunction<void(const FString&)> Done)
{
	const FString Ticket = UGameplayStatics::ParseOption(Options, TEXT("ticket"));
	const FString Refusal = PTServerBackend::CheckAdmission(bRunning, IsRegistered(), !Ticket.IsEmpty(), GetDefault<UPTOnlineSettings>()->bRequireTicket);
	if (!Refusal.IsEmpty() || !bRunning || Ticket.IsEmpty())
	{
		Done(Refusal);
		return;
	}
	FString TicketId;
	if (!PTServerBackend::ParseUuid(Ticket, TicketId))
	{
		Done(TEXT("ticket_invalid"));
		return;
	}
	const FString Body = FString::Printf(TEXT("{\"p_ticket\":\"%s\",%s}"), *TicketId, *ProofFields());
	Post(TEXT("ticket_redeem"), Body, [this, TicketId, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		FString CharacterId;
		if (Status < 200 || Status >= 300 || !PTServerBackend::ParseUuid(Answer, CharacterId))
		{
			Done(TEXT("ticket_invalid")); // unknown, used, expired or for another server: one answer for all
			return;
		}
		// One session per account, on the same server too: the copy that is here is told, saved, and only then is the
		// character loaded for the new one (so nothing is duplicated and nothing of the last minute is lost).
		if (FLiveCharacter* Old = FindLive(CharacterId))
		{
			UE_LOG(LogPTOnline, Log, TEXT("Character %s came in again: the earlier session is saved and ended first"), *Old->Name);
			Old->bReplaced = true;
			Old->AfterGone = [this, TicketId, CharacterId, Done]() { LoadAdmitted(TicketId, CharacterId, Done); };
			APTPlayerState* State = Old->Player.Get();
			APlayerController* Controller = State ? State->GetPlayerController() : nullptr;
			if (Controller)
			{
				PTPartner::Recall(*State);
				PlayerLeaving(*Controller); // the last state goes to the store (or waits for the save in flight)
				const UWorld* World = Controller->GetWorld();
				AGameModeBase* Mode = World ? World->GetAuthGameMode() : nullptr;
				if (Mode && Mode->GameSession)
				{
					Mode->GameSession->KickPlayer(Controller, FText::FromStringTable(FName(TEXT("PTUI")), TEXT("Online.Kick.Elsewhere")));
				}
			}
			return;
		}
		LoadAdmitted(TicketId, CharacterId, Done);
	});
}

void UPTServerBackendSubsystem::LoadAdmitted(const FString& TicketId, const FString& CharacterId, TFunction<void(const FString&)> Done)
{
	const FString LoadBody = FString::Printf(TEXT("{\"p_character\":\"%s\",%s}"), *CharacterId, *ProofFields());
	Post(TEXT("character_load"), LoadBody, [this, TicketId, Done = MoveTemp(Done)](int32 LoadStatus, const FString& LoadAnswer)
	{
		FPTCharacterSnapshot Snapshot;
		if (LoadStatus < 200 || LoadStatus >= 300 || !PTCharacterSnapshot::FromLoadJson(LoadAnswer, Snapshot))
		{
			UE_LOG(LogPTOnline, Warning, TEXT("A redeemed ticket's character could not be loaded (status %d)"), LoadStatus);
			Done(TEXT("character_unavailable"));
			return;
		}
		Admitted.Add(TicketId, MoveTemp(Snapshot));
		Done(FString());
	});
}

bool PTServerBackend::ParseGuildMember(const FString& Answer, FString& OutGuildId, FString& OutTag, int32& OutRank)
{
	// guild_members_for_server answers [{character_id, guild_id, guild_tag, rank}]; a character in no guild is absent.
	TArray<TSharedPtr<FJsonValue>> Rows;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Answer);
	if (!FJsonSerializer::Deserialize(Reader, Rows) || Rows.IsEmpty() || !Rows[0].IsValid() || !Rows[0]->AsObject().IsValid())
	{
		return false;
	}
	const TSharedPtr<FJsonObject> Row = Rows[0]->AsObject();
	double Rank = 0.0;
	if (!Row->TryGetStringField(TEXT("guild_id"), OutGuildId) || OutGuildId.IsEmpty())
	{
		return false;
	}
	Row->TryGetStringField(TEXT("guild_tag"), OutTag);
	Row->TryGetNumberField(TEXT("rank"), Rank);
	OutRank = static_cast<int32>(Rank);
	return true;
}

bool UPTServerBackendSubsystem::PlayerJoined(APlayerController& Player, const FString& Options)
{
	FString TicketId;
	FPTCharacterSnapshot Snapshot;
	APTPlayerState* State = Player.GetPlayerState<APTPlayerState>();
	if (!bRunning || !State || !PTServerBackend::ParseUuid(UGameplayStatics::ParseOption(Options, TEXT("ticket")), TicketId)
		|| !Admitted.RemoveAndCopyValue(TicketId, Snapshot))
	{
		return false;
	}
	State->SetPlayerName(Snapshot.Name);
	PTCharacterSnapshot::Apply(*State, Snapshot);
	// Its guild (night item 14): the backend's record, asked through the server door; guild chat reads it.
	{
		const FString Id = PTCharacterSnapshot::GuidToText(Snapshot.CharacterId);
		const TWeakObjectPtr<APTPlayerState> WeakGuildState(State);
		Post(TEXT("guild_members_for_server"), FString::Printf(TEXT("{\"p_characters\":[\"%s\"],%s}"), *Id, *ProofFields()),
			[WeakGuildState](int32 Code, const FString& Answer)
		{
			FString GuildId;
			FString Tag;
			int32 Rank = 0;
			if (APTPlayerState* Joined = WeakGuildState.Get(); Joined && Code == 200 && PTServerBackend::ParseGuildMember(Answer, GuildId, Tag, Rank))
			{
				Joined->SetGuild(GuildId, Tag, Rank);
				UE_LOG(LogPTOnline, Log, TEXT("%s is in guild [%s]"), *Joined->GetPlayerName(), *Tag);
			}
		});
	}

	FLiveCharacter& Entry = Live.AddDefaulted_GetRef();
	Entry.Player = State;
	Entry.CharacterId = PTCharacterSnapshot::GuidToText(Snapshot.CharacterId);
	Entry.Name = Snapshot.Name;
	Entry.Version = Snapshot.Version;
	Entry.JoinedAt = FPlatformTime::Seconds();
	// What must never be lost is a creature: any change of the team or of the depot (a capture, an evolution, the first
	// creature, a trade) is saved right away. The rest goes with the autosave.
	const TWeakObjectPtr<APTPlayerState> WeakState(State);
	const auto SaveOnChange = [this, WeakState]()
	{
		if (APTPlayerState* Changed = WeakState.Get())
		{
			SaveSoon(*Changed);
		}
	};
	if (UPTCreatureTeamComponent* Team = State->GetCreatureTeam())
	{
		Team->OnTeamChanged.AddWeakLambda(this, SaveOnChange);
	}
	if (UPTCreatureTeamComponent* Depot = State->GetCreatureDepot())
	{
		Depot->OnTeamChanged.AddWeakLambda(this, SaveOnChange);
	}
	return true;
}

UPTServerBackendSubsystem::FLiveCharacter* UPTServerBackendSubsystem::FindLive(const FString& CharacterId)
{
	return Live.FindByPredicate([&CharacterId](const FLiveCharacter& Entry) { return Entry.CharacterId == CharacterId; });
}

UPTServerBackendSubsystem::FLiveCharacter* UPTServerBackendSubsystem::FindLive(const APTPlayerState* Player)
{
	return Player ? Live.FindByPredicate([Player](const FLiveCharacter& Entry) { return Entry.Player.Get() == Player; }) : nullptr;
}

void UPTServerBackendSubsystem::SaveSoon(APTPlayerState& Player)
{
	const FLiveCharacter* Entry = FindLive(&Player);
	if (!Entry || Entry->FinalData.IsSet())
	{
		return;
	}
	SaveSoonIds.Add(Entry->CharacterId);
	FTimerManager& Timers = GetGameInstance()->GetTimerManager();
	if (!Timers.IsTimerActive(SoonTimer))
	{
		// One request for a burst of changes (a capture touches the team and the index in the same moment).
		Timers.SetTimer(SoonTimer, FTimerDelegate::CreateUObject(this, &ThisClass::FlushSoon), FMath::Max(GetDefault<UPTOnlineSettings>()->SaveSoonDelay, 0.05f), false);
	}
}

void UPTServerBackendSubsystem::FlushSoon()
{
	const TSet<FString> Ids = MoveTemp(SaveSoonIds);
	SaveSoonIds.Reset();
	for (const FString& Id : Ids)
	{
		Save(Id);
	}
}

void UPTServerBackendSubsystem::Autosave()
{
	TArray<FString> Ids;
	for (const FLiveCharacter& Entry : Live)
	{
		Ids.Add(Entry.CharacterId);
	}
	for (const FString& Id : Ids)
	{
		Save(Id);
	}
}

void UPTServerBackendSubsystem::Save(const FString& CharacterId, bool bEvenIfSame)
{
	FLiveCharacter* Entry = FindLive(CharacterId);
	const APTPlayerState* State = Entry ? Entry->Player.Get() : nullptr;
	if (!State || Entry->FinalData.IsSet())
	{
		return;
	}
	if (Entry->bSaving)
	{
		Entry->bSaveAgain = true; // one save at a time per character: the version of the next one is this one's answer
		return;
	}
	const FString Data = PTCharacterSnapshot::ToSaveJson(PTCharacterSnapshot::Capture(*State));
	if (Data != Entry->LastSaved || bEvenIfSame)
	{
		SendSave(CharacterId, Data);
	}
}

void UPTServerBackendSubsystem::SendSave(const FString& CharacterId, const FString& Data)
{
	FLiveCharacter* Entry = FindLive(CharacterId);
	if (!Entry)
	{
		return;
	}
	Entry->bSaving = true;
	Entry->bSaveAgain = false;
	Post(TEXT("character_save"), PTServerBackend::MakeSaveBody(ServerId, Secret, CharacterId, Entry->Version, Data), [this, CharacterId, Data](int32 Status, const FString& Answer)
	{
		FLiveCharacter* Saved = FindLive(CharacterId);
		if (!Saved)
		{
			return;
		}
		Saved->bSaving = false;
		const bool bOk = Status >= 200 && Status < 300 && Answer.TrimStartAndEnd().IsNumeric();
		if (bOk)
		{
			Saved->Version = FCString::Atoi(*Answer.TrimStartAndEnd());
			Saved->LastSaved = Data;
			if (APTPlayerState* State = Saved->Player.Get())
			{
				State->SetSaveVersion(Saved->Version);
			}
			UE_LOG(LogPTOnline, Log, TEXT("Character %s saved (version %d, %d bytes)"), *Saved->Name, Saved->Version, Data.Len());
		}
		else if (Answer.Contains(TEXT("version_conflict")) || Answer.Contains(TEXT("no_session")))
		{
			// The account plays somewhere else now, or something else wrote this character: this copy must stop.
			UE_LOG(LogPTOnline, Error, TEXT("Character %s could not be saved (%s): this session is over"), *Saved->Name, *Answer.Left(120));
			Kick(*Saved, TEXT("Online.Kick.InUse"));
			Live.RemoveAll([&CharacterId](const FLiveCharacter& Entry) { return Entry.CharacterId == CharacterId; });
			return;
		}
		else
		{
			UE_LOG(LogPTOnline, Warning, TEXT("Character %s: the save did not land (status %d: %s); the next autosave tries again"), *Saved->Name, Status, *Answer.Left(120));
		}
		if (Saved->FinalData.IsSet())
		{
			// The player left while this save was in flight: its last state goes now, then the session ends.
			const FString Final = Saved->FinalData.GetValue();
			Saved->FinalData.Reset();
			if (Final != Saved->LastSaved)
			{
				Saved->FinalData = Final; // kept until this one lands...
				Saved->LastSaved = Final; // ...and never sent twice
				SendSave(CharacterId, Final);
				return;
			}
			EndSession(CharacterId);
		}
		else if (Saved->bSaveAgain)
		{
			Save(CharacterId);
		}
	});
}

void UPTServerBackendSubsystem::PlayerLeaving(AController& Player)
{
	const APTPlayerState* State = Player.GetPlayerState<APTPlayerState>();
	FLiveCharacter* Entry = FindLive(State);
	if (!Entry)
	{
		return;
	}
	const FString CharacterId = Entry->CharacterId;
	const FString Final = PTCharacterSnapshot::ToSaveJson(PTCharacterSnapshot::Capture(*State));
	Entry->Player.Reset();
	if (Entry->bSaving)
	{
		Entry->FinalData = Final;
		return;
	}
	if (Final == Entry->LastSaved)
	{
		EndSession(CharacterId);
		return;
	}
	Entry->FinalData = Final;
	Entry->LastSaved = Final;
	SendSave(CharacterId, Final);
}

void UPTServerBackendSubsystem::EndSession(const FString& CharacterId)
{
	bool bReplaced = false;
	TFunction<void()> AfterGone;
	if (FLiveCharacter* Entry = FindLive(CharacterId))
	{
		UE_LOG(LogPTOnline, Log, TEXT("Character %s left (version %d)%s"), *Entry->Name, Entry->Version, Entry->bReplaced ? TEXT(": replaced by its new session") : TEXT(""));
		bReplaced = Entry->bReplaced;
		AfterGone = MoveTemp(Entry->AfterGone);
	}
	Live.RemoveAll([&CharacterId](const FLiveCharacter& Entry) { return Entry.CharacterId == CharacterId; });
	if (bReplaced)
	{
		// The session row is the new one's now: it is not ended. The new player's load starts here.
		if (AfterGone)
		{
			AfterGone();
		}
		return;
	}
	Post(TEXT("session_end"), FString::Printf(TEXT("{\"p_character\":\"%s\",%s}"), *CharacterId, *ProofFields()), [](int32, const FString&) {});
}

void UPTServerBackendSubsystem::Kick(FLiveCharacter& Entry, const TCHAR* Why)
{
	const APTPlayerState* State = Entry.Player.Get();
	APlayerController* Controller = State ? State->GetPlayerController() : nullptr;
	const UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	AGameModeBase* Mode = World ? World->GetAuthGameMode() : nullptr;
	Entry.Player.Reset(); // Logout that follows finds no live character: nothing is saved over the newer session
	if (Mode && Mode->GameSession)
	{
		Mode->GameSession->KickPlayer(Controller, FText::FromStringTable(FName(TEXT("PTUI")), Why)); // the UI table (PTUI registers it)
	}
}

void UPTServerBackendSubsystem::Heartbeat()
{
	const FString Body = FString::Printf(TEXT("{\"p_players\":%d,%s}"), Live.Num(), *ProofFields());
	Post(TEXT("server_heartbeat"), Body, [this](int32 Status, const FString& Answer)
	{
		TArray<FString> Sessions;
		if (Status < 200 || Status >= 300 || !PTServerBackend::ParseUuidList(Answer, Sessions))
		{
			UE_LOG(LogPTOnline, Warning, TEXT("Heartbeat failed (status %d)"), Status);
			return;
		}
		// One session per account: a character whose session moved to another server (the account logged in again) goes.
		const double Now = FPlatformTime::Seconds();
		for (int32 Index = Live.Num() - 1; Index >= 0; --Index)
		{
			FLiveCharacter& Entry = Live[Index];
			if (Entry.Player.IsValid() && !Entry.bSaving && Now - Entry.JoinedAt > 10.0 && !Sessions.Contains(Entry.CharacterId))
			{
				UE_LOG(LogPTOnline, Log, TEXT("Character %s: its session is no longer on this server"), *Entry.Name);
				Kick(Entry, TEXT("Online.Kick.Elsewhere"));
				Live.RemoveAt(Index);
			}
		}
	});
}

// ---------------------------------------------------------------------------------------------------------------
// The Market's doors (week list item 6, migration 20261021001800_market_requests.sql)

namespace
{
	FString MarketGuid(const FGuid& Id)
	{
		return Id.ToString(EGuidFormats::DigitsWithHyphensLower);
	}

	FGuid ParseMarketGuid(const FString& Text)
	{
		FGuid Id;
		FGuid::Parse(Text, Id);
		return Id;
	}

	TArray<TSharedPtr<FJsonValue>> MarketRows(const FString& Answer)
	{
		TArray<TSharedPtr<FJsonValue>> Rows;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Answer);
		FJsonSerializer::Deserialize(Reader, Rows);
		return Rows;
	}

	int64 NumberField(const TSharedPtr<FJsonObject>& Row, const TCHAR* Name)
	{
		// bigint columns may come as numbers or as text.
		double Number = 0.0;
		if (Row->TryGetNumberField(Name, Number))
		{
			return static_cast<int64>(Number);
		}
		FString Text;
		return Row->TryGetStringField(Name, Text) ? FCString::Atoi64(*Text) : 0;
	}
}

TArray<FPTMarketLine> PTServerBackend::ParseMarketLines(const FString& Answer)
{
	TArray<FPTMarketLine> Lines;
	for (const TSharedPtr<FJsonValue>& Value : MarketRows(Answer))
	{
		const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
		FString Id;
		if (!Row.IsValid() || !Row->TryGetStringField(TEXT("id"), Id))
		{
			continue;
		}
		FPTMarketLine& Line = Lines.AddDefaulted_GetRef();
		Line.Id = ParseMarketGuid(Id);
		Line.ItemId = static_cast<int32>(NumberField(Row, TEXT("item_id")));
		Line.Count = static_cast<int32>(NumberField(Row, TEXT("count")));
		Line.Price = NumberField(Row, TEXT("price"));
		Row->TryGetStringField(TEXT("seller_name"), Line.SellerName);
	}
	return Lines;
}

TArray<FPTMarketReturnRow> PTServerBackend::ParseMarketReturns(const FString& Answer)
{
	TArray<FPTMarketReturnRow> Returns;
	for (const TSharedPtr<FJsonValue>& Value : MarketRows(Answer))
	{
		const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
		FString Id;
		if (!Row.IsValid() || !Row->TryGetStringField(TEXT("id"), Id))
		{
			continue;
		}
		FPTMarketReturnRow& Return = Returns.AddDefaulted_GetRef();
		Return.Id = ParseMarketGuid(Id);
		Return.ItemId = static_cast<int32>(NumberField(Row, TEXT("item_id")));
		Return.Count = static_cast<int32>(NumberField(Row, TEXT("count")));
		Return.Money = NumberField(Row, TEXT("money"));
	}
	return Returns;
}

FPTMarketAnswer PTServerBackend::ReadMarketAnswer(int32 Status, const FString& Answer)
{
	FPTMarketAnswer Out;
	if (Status >= 200 && Status < 300)
	{
		Out.bReached = true;
		// A door that does not accept this server's proof answers null: refused, never a sale.
		if (Answer.TrimStartAndEnd() == TEXT("null"))
		{
			Out.Refusal = EPTMarketNotice::NotFound;
		}
		return Out;
	}
	if (Status >= 400 && Status < 500)
	{
		Out.bReached = true;
		FString Message = Answer;
		TSharedPtr<FJsonObject> Error;
		if (const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Answer); FJsonSerializer::Deserialize(Reader, Error) && Error.IsValid())
		{
			Error->TryGetStringField(TEXT("message"), Message);
		}
		Out.Refusal = PTMarketNotes::RefusalOf(Message);
	}
	return Out;
}

void UPTServerBackendSubsystem::PostMarket(const FString& Function, const FString& Fields, TFunction<void(FPTMarketAnswer&, const FString&)> Fill, FPTMarketDone Done)
{
	const FString Body = FString::Printf(TEXT("{%s%s%s}"), *Fields, Fields.IsEmpty() ? TEXT("") : TEXT(","), *ProofFields());
	Post(Function, Body, [Function, Fill = MoveTemp(Fill), Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		FPTMarketAnswer Read = PTServerBackend::ReadMarketAnswer(Status, Answer);
		if (Read.bReached && Read.Refusal == EPTMarketNotice::None && Fill)
		{
			Fill(Read, Answer);
		}
		if (!Read.bReached)
		{
			UE_LOG(LogPTOnline, Warning, TEXT("Market: %s got no answer (status %d); asked again later"), *Function, Status);
		}
		else if (Read.Refusal != EPTMarketNotice::None)
		{
			UE_LOG(LogPTOnline, Log, TEXT("Market: %s refused (%s)"), *Function, *Answer.Left(120));
		}
		Done(Read);
	});
}

void UPTServerBackendSubsystem::MarketList(const FGuid& Request, const FString& CharacterId, int32 ItemId, int32 Count, int64 Price, FPTMarketDone Done)
{
	PostMarket(TEXT("market_list_once"), FString::Printf(TEXT("\"p_request\":\"%s\",\"p_character\":\"%s\",\"p_item_id\":%d,\"p_count\":%d,\"p_price\":%lld"),
		*MarketGuid(Request), *CharacterId, ItemId, Count, Price),
		[](FPTMarketAnswer& Out, const FString& Answer)
	{
		FString Id;
		if (PTServerBackend::ParseUuid(Answer, Id))
		{
			Out.ListingId = ParseMarketGuid(Id);
		}
	}, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MarketBuy(const FGuid& Request, const FString& BuyerId, const FGuid& Listing, int64 ExpectedPrice, FPTMarketDone Done)
{
	PostMarket(TEXT("market_buy_once"), FString::Printf(TEXT("\"p_request\":\"%s\",\"p_buyer\":\"%s\",\"p_listing\":\"%s\",\"p_expected_price\":%lld"),
		*MarketGuid(Request), *BuyerId, *MarketGuid(Listing), ExpectedPrice),
		[](FPTMarketAnswer& Out, const FString& Answer) { Out.Price = FCString::Atoi64(*Answer.TrimStartAndEnd()); }, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MarketCancel(const FGuid& Request, const FString& CharacterId, const FGuid& Listing, FPTMarketDone Done)
{
	PostMarket(TEXT("market_cancel_once"), FString::Printf(TEXT("\"p_request\":\"%s\",\"p_character\":\"%s\",\"p_listing\":\"%s\""),
		*MarketGuid(Request), *CharacterId, *MarketGuid(Listing)),
		[](FPTMarketAnswer& Out, const FString& Answer)
	{
		if (Answer.TrimStartAndEnd() != TEXT("true"))
		{
			Out.Refusal = EPTMarketNotice::NotFound;
		}
	}, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MarketRequestDone(const FGuid& Request, FPTMarketDone Done)
{
	PostMarket(TEXT("market_request_done"), FString::Printf(TEXT("\"p_request\":\"%s\""), *MarketGuid(Request)),
		[](FPTMarketAnswer& Out, const FString& Answer) { Out.bDone = Answer.TrimStartAndEnd() == TEXT("true"); },
		[Done = MoveTemp(Done)](const FPTMarketAnswer& Read)
	{
		// A refused question (null: the proof was not accepted) is no answer here: an escrow is never refunded on it.
		FPTMarketAnswer Out = Read;
		if (Out.Refusal != EPTMarketNotice::None)
		{
			Out.bReached = false;
		}
		Done(Out);
	});
}

void UPTServerBackendSubsystem::MarketBrowse(int32 ItemId, int32 Limit, FPTMarketDone Done)
{
	const FString Item = ItemId > 0 ? FString::FromInt(ItemId) : TEXT("null");
	PostMarket(TEXT("market_browse"), FString::Printf(TEXT("\"p_item_id\":%s,\"p_limit\":%d"), *Item, Limit),
		[](FPTMarketAnswer& Out, const FString& Answer) { Out.Lines = PTServerBackend::ParseMarketLines(Answer); }, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MarketMine(const FString& CharacterId, FPTMarketDone Done)
{
	PostMarket(TEXT("market_mine"), FString::Printf(TEXT("\"p_character\":\"%s\""), *CharacterId),
		[](FPTMarketAnswer& Out, const FString& Answer) { Out.Lines = PTServerBackend::ParseMarketLines(Answer); }, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MarketPending(const FString& CharacterId, FPTMarketDone Done)
{
	PostMarket(TEXT("market_pending"), FString::Printf(TEXT("\"p_character\":\"%s\""), *CharacterId),
		[](FPTMarketAnswer& Out, const FString& Answer) { Out.Returns = PTServerBackend::ParseMarketReturns(Answer); }, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MarketAck(const FString& CharacterId, const TArray<FGuid>& Returns, FPTMarketDone Done)
{
	TArray<FString> Ids;
	for (const FGuid& Id : Returns)
	{
		Ids.Add(FString::Printf(TEXT("\"%s\""), *MarketGuid(Id)));
	}
	PostMarket(TEXT("market_ack"), FString::Printf(TEXT("\"p_character\":\"%s\",\"p_returns\":[%s]"), *CharacterId, *FString::Join(Ids, TEXT(","))),
		nullptr, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MarketExpire(FPTMarketDone Done)
{
	PostMarket(TEXT("market_expire"), FString(), nullptr, MoveTemp(Done));
}

// ---------------------------------------------------------------------------------------------------------------
// Mail and guild doors (week list item 7, migration 20261021001900_mail_guild_once.sql)

FPTExchangeAnswer PTServerBackend::ReadExchangeAnswer(int32 Status, const FString& Answer)
{
	FPTExchangeAnswer Out;
	if (Status >= 200 && Status < 300)
	{
		Out.bReached = true;
		return Out;
	}
	if (Status >= 400 && Status < 500)
	{
		Out.bReached = true;
		Out.Refusal = Answer;
		TSharedPtr<FJsonObject> Error;
		if (const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Answer); FJsonSerializer::Deserialize(Reader, Error) && Error.IsValid())
		{
			Error->TryGetStringField(TEXT("message"), Out.Refusal);
		}
		if (Out.Refusal.IsEmpty())
		{
			Out.Refusal = TEXT("refused");
		}
	}
	return Out;
}

bool PTServerBackend::ParseMailGift(const FString& Answer, int64& OutMoney, TArray<TPair<int32, int32>>& OutItems)
{
	// mail_take_once / server_request_result: {"money": n, "items": [{"item_id": i, "count": c}]}
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Answer);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}
	double Money = 0.0;
	Root->TryGetNumberField(TEXT("money"), Money);
	OutMoney = static_cast<int64>(Money);
	OutItems.Reset();
	const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
	if (Root->TryGetArrayField(TEXT("items"), Items))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Items)
		{
			const TSharedPtr<FJsonObject> Item = Value.IsValid() ? Value->AsObject() : nullptr;
			double Id = 0.0;
			double Count = 0.0;
			if (Item.IsValid() && Item->TryGetNumberField(TEXT("item_id"), Id) && Item->TryGetNumberField(TEXT("count"), Count) && Id > 0 && Count > 0)
			{
				OutItems.Emplace(static_cast<int32>(Id), static_cast<int32>(Count));
			}
		}
	}
	return true;
}

namespace
{
	FString ExchangeGuid(const FGuid& Id)
	{
		return Id.ToString(EGuidFormats::DigitsWithHyphensLower);
	}

	/** A text as a JSON string (quotes, backslashes, controls). */
	FString JsonText(const FString& Text)
	{
		FString Out;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
		Writer->WriteValue(Text);
		Writer->Close();
		return Out;
	}
}

void UPTServerBackendSubsystem::PostExchange(const FString& Function, const FString& Fields, TFunction<void(FPTExchangeAnswer&, const FString&)> Fill, FPTExchangeDone Done)
{
	const FString Body = FString::Printf(TEXT("{%s,%s}"), *Fields, *ProofFields());
	Post(Function, Body, [Function, Fill = MoveTemp(Fill), Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		FPTExchangeAnswer Read = PTServerBackend::ReadExchangeAnswer(Status, Answer);
		if (Read.bReached && Read.Refusal.IsEmpty() && Fill)
		{
			Fill(Read, Answer);
		}
		if (!Read.bReached)
		{
			UE_LOG(LogPTOnline, Warning, TEXT("Exchange: %s got no answer (status %d); asked again later"), *Function, Status);
		}
		else if (!Read.Refusal.IsEmpty())
		{
			UE_LOG(LogPTOnline, Log, TEXT("Exchange: %s refused (%s)"), *Function, *Read.Refusal.Left(120));
		}
		Done(Read);
	});
}

void UPTServerBackendSubsystem::MailSend(const FGuid& Request, const FString& From, const FString& ToName, const FString& Subject, const FString& Body,
	int64 Money, const TArray<TPair<int32, int32>>& Items, FPTExchangeDone Done)
{
	TArray<FString> Lines;
	for (const TPair<int32, int32>& Item : Items)
	{
		Lines.Add(FString::Printf(TEXT("{\"item_id\":%d,\"count\":%d}"), Item.Key, Item.Value));
	}
	PostExchange(TEXT("mail_send_once"), FString::Printf(TEXT("\"p_request\":\"%s\",\"p_from\":\"%s\",\"p_to_name\":%s,\"p_subject\":%s,\"p_body\":%s,\"p_money\":%lld,\"p_items\":[%s]"),
		*ExchangeGuid(Request), *From, *JsonText(ToName), *JsonText(Subject), *JsonText(Body), Money, *FString::Join(Lines, TEXT(","))),
		[](FPTExchangeAnswer& Out, const FString& Answer)
	{
		if (Answer.TrimStartAndEnd() == TEXT("null"))
		{
			Out.Refusal = TEXT("refused");
		}
	}, MoveTemp(Done));
}

void UPTServerBackendSubsystem::MailTake(const FGuid& Request, const FString& CharacterId, const FGuid& Mail, FPTExchangeDone Done)
{
	PostExchange(TEXT("mail_take_once"), FString::Printf(TEXT("\"p_request\":\"%s\",\"p_character\":\"%s\",\"p_mail\":\"%s\""),
		*ExchangeGuid(Request), *CharacterId, *ExchangeGuid(Mail)),
		[](FPTExchangeAnswer& Out, const FString& Answer)
	{
		if (!PTServerBackend::ParseMailGift(Answer, Out.Money, Out.Items))
		{
			Out.Refusal = TEXT("mail_not_found");
		}
	}, MoveTemp(Done));
}

void UPTServerBackendSubsystem::GuildDonate(const FGuid& Request, const FString& CharacterId, int32 Tier, const FPTGuildDonationTier& Gift, FPTExchangeDone Done)
{
	PostExchange(TEXT("guild_donate_once"), FString::Printf(TEXT("\"p_request\":\"%s\",\"p_character\":\"%s\",\"p_tier\":%d,\"p_money\":%lld,\"p_guild_xp\":%lld,\"p_points\":%lld,\"p_per_day\":%d"),
		*ExchangeGuid(Request), *CharacterId, Tier, Gift.Money, Gift.GuildXp, Gift.Points, Gift.PerDay),
		[](FPTExchangeAnswer& Out, const FString& Answer)
	{
		const FString Text = Answer.TrimStartAndEnd();
		if (Text == TEXT("null"))
		{
			Out.Refusal = TEXT("refused");
			return;
		}
		Out.GuildXp = FCString::Atoi64(*Text);
	}, MoveTemp(Done));
}

void UPTServerBackendSubsystem::RequestResult(const FGuid& Request, FPTExchangeDone Done)
{
	PostExchange(TEXT("server_request_result"), FString::Printf(TEXT("\"p_request\":\"%s\""), *ExchangeGuid(Request)),
		[](FPTExchangeAnswer& Out, const FString& Answer)
	{
		// null: never reached the record (or this server's proof was refused: then no answer at all).
		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Answer);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		{
			Out.bDone = false;
			return;
		}
		Out.bDone = true;
		Root->TryGetStringField(TEXT("kind"), Out.Kind);
		PTServerBackend::ParseMailGift(Answer, Out.Money, Out.Items);
	}, MoveTemp(Done));
}
