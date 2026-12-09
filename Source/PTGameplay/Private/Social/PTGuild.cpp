// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTGuild.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/PTPersistence.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTWalletComponent.h"
#include "PTGameplay.h"
#include "Social/PTTrade.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TimerManager.h"

// ---------------------------------------------------------------------------------------------------------------
// Pure rules

int32 PTGuild::LevelOf(int64 Xp, const TArray<int64>& LevelXp)
{
	int32 Level = 1;
	for (const int64 Needed : LevelXp)
	{
		if (Xp < Needed)
		{
			break;
		}
		++Level;
	}
	return Level;
}

int64 PTGuild::NextLevelXp(int64 Xp, const TArray<int64>& LevelXp)
{
	for (const int64 Needed : LevelXp)
	{
		if (Xp < Needed)
		{
			return Needed;
		}
	}
	return 0;
}

bool PTGuild::IsLetterValid(const FString& Subject, const FString& Body)
{
	const int32 SubjectLength = Subject.TrimStartAndEnd().Len();
	return SubjectLength >= 1 && SubjectLength <= 40 && Body.Len() <= 500;
}

EPTExchangeNotice PTGuild::RefusalOf(const FString& Error)
{
	if (Error.Contains(TEXT("player_not_found")))
	{
		return EPTExchangeNotice::PlayerNotFound;
	}
	if (Error.Contains(TEXT("inbox_full")))
	{
		return EPTExchangeNotice::InboxFull;
	}
	if (Error.Contains(TEXT("not_in_guild")))
	{
		return EPTExchangeNotice::NotInGuild;
	}
	if (Error.Contains(TEXT("donation_limit")))
	{
		return EPTExchangeNotice::DonationLimit;
	}
	if (Error.Contains(TEXT("check constraint")) || Error.Contains(TEXT("mail_refused")))
	{
		return EPTExchangeNotice::BadLetter;
	}
	return EPTExchangeNotice::MailNotFound;
}

IPTExchangeService* IPTExchangeService::Find(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	if (!Instance)
	{
		return nullptr;
	}
	for (UGameInstanceSubsystem* Subsystem : Instance->GetSubsystemArrayCopy<UGameInstanceSubsystem>())
	{
		if (IPTExchangeService* Service = Cast<IPTExchangeService>(Subsystem); Service && Service->IsExchangeOnline())
		{
			return Service;
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------------------------------------------
// Notes

namespace
{
	FString Digits(const FGuid& Id)
	{
		return Id.ToString(EGuidFormats::Digits);
	}

	FName SendName(const FGuid& Request, const FString& Field)
	{
		return FName(FString(TEXT("Mail.Send.")) + Digits(Request) + TEXT(".") + Field);
	}
}

bool PTExchangeNotes::IsExchangeNote(const FName& Name)
{
	const FString Text = Name.ToString();
	return Text.StartsWith(TEXT("Mail.Send.")) || Text.StartsWith(TEXT("Mail.Take.")) || Text.StartsWith(TEXT("Guild.Give."));
}

void PTExchangeNotes::NoteSend(TMap<FName, int32>& Notes, const FGuid& Request, int64 Money, const TArray<TPair<int32, int32>>& Items)
{
	Notes.Add(SendName(Request, TEXT("Money")), static_cast<int32>(FMath::Clamp<int64>(Money, 0, MAX_int32)));
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		Notes.Add(SendName(Request, FString::Printf(TEXT("I%d"), Index)), Items[Index].Key);
		Notes.Add(SendName(Request, FString::Printf(TEXT("C%d"), Index)), Items[Index].Value);
	}
}

void PTExchangeNotes::NoteTake(TMap<FName, int32>& Notes, const FGuid& Request)
{
	Notes.Add(FName(FString(TEXT("Mail.Take.")) + Digits(Request)), 1);
}

void PTExchangeNotes::NoteGive(TMap<FName, int32>& Notes, const FGuid& Request, int64 Money)
{
	Notes.Add(FName(FString(TEXT("Guild.Give.")) + Digits(Request)), static_cast<int32>(FMath::Clamp<int64>(Money, 0, MAX_int32)));
}

TArray<PTExchangeNotes::FPending> PTExchangeNotes::Pending(const TMap<FName, int32>& Notes)
{
	TMap<FGuid, FPending> ByRequest;
	for (const TPair<FName, int32>& Note : Notes)
	{
		const FString Text = Note.Key.ToString();
		FString Tail;
		FPending::EKind Kind;
		if (Text.StartsWith(TEXT("Mail.Send.")))
		{
			Tail = Text.RightChop(10);
			Kind = FPending::EKind::Send;
		}
		else if (Text.StartsWith(TEXT("Mail.Take.")))
		{
			Tail = Text.RightChop(10);
			Kind = FPending::EKind::Take;
		}
		else if (Text.StartsWith(TEXT("Guild.Give.")))
		{
			Tail = Text.RightChop(11);
			Kind = FPending::EKind::Give;
		}
		else
		{
			continue;
		}
		FString Id = Tail;
		FString Field;
		if (int32 Dot = INDEX_NONE; Tail.FindChar(TEXT('.'), Dot))
		{
			Id = Tail.Left(Dot);
			Field = Tail.Mid(Dot + 1);
		}
		FGuid Request;
		if (!FGuid::ParseExact(Id, EGuidFormats::Digits, Request))
		{
			continue;
		}
		FPending& Entry = ByRequest.FindOrAdd(Request);
		Entry.Request = Request;
		Entry.Kind = Kind;
		if (Kind == FPending::EKind::Give || Field == TEXT("Money"))
		{
			Entry.Money = Note.Value;
		}
		else if (Field.StartsWith(TEXT("I")) || Field.StartsWith(TEXT("C")))
		{
			const int32 Line = FCString::Atoi(*Field.RightChop(1));
			if (Line >= 0 && Line < 64)
			{
				if (Entry.Items.Num() <= Line)
				{
					Entry.Items.SetNum(Line + 1);
				}
				(Field[0] == TEXT('I') ? Entry.Items[Line].Key : Entry.Items[Line].Value) = Note.Value;
			}
		}
	}
	TArray<FPending> Out;
	ByRequest.GenerateValueArray(Out);
	Out.Sort([](const FPending& A, const FPending& B) { return A.Request < B.Request; });
	return Out;
}

void PTExchangeNotes::Forget(TMap<FName, int32>& Notes, const FGuid& Request)
{
	const FString Id = Digits(Request);
	TArray<FName> Gone;
	for (const TPair<FName, int32>& Note : Notes)
	{
		if (IsExchangeNote(Note.Key) && Note.Key.ToString().Contains(Id))
		{
			Gone.Add(Note.Key);
		}
	}
	for (const FName& Name : Gone)
	{
		Notes.Remove(Name);
	}
}

// ---------------------------------------------------------------------------------------------------------------
// The server's subsystem

namespace
{
	void SaveSoon(const UObject* WorldContext, APTPlayerState& PS)
	{
		if (IPTPersistence* Store = IPTPersistence::Find(WorldContext))
		{
			Store->SaveSoon(PS);
		}
	}

	FString CharacterKey(const APTPlayerState& PS)
	{
		return PS.GetCharacterId().IsValid() ? PS.GetCharacterId().ToString(EGuidFormats::DigitsWithHyphensLower) : FString();
	}
}

UPTExchangeSubsystem* UPTExchangeSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UPTExchangeSubsystem>() : nullptr;
}

bool UPTExchangeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTExchangeSubsystem::Grant(APTPlayerState& PS, int64 Money, const TArray<TPair<int32, int32>>& Items)
{
	if (Money > 0 && PS.GetWallet())
	{
		PS.GetWallet()->Add(Money, TEXT("mail"));
	}
	for (const TPair<int32, int32>& Item : Items)
	{
		if (Item.Key > 0 && Item.Value > 0 && PS.GetInventory())
		{
			PS.GetInventory()->GrantItem(Item.Key, Item.Value, TEXT("mail")); // a full bag sends the rest by system mail
		}
	}
}

void UPTExchangeSubsystem::Refund(APTPlayerState& PS, const PTExchangeNotes::FPending& Pending)
{
	if (Pending.Kind != PTExchangeNotes::FPending::EKind::Take)
	{
		Grant(PS, Pending.Money, Pending.Items);
	}
}

void UPTExchangeSubsystem::Settle(APTPlayerState& PS, const PTExchangeNotes::FPending& Pending, const FPTExchangeAnswer& Answer)
{
	if (Pending.Kind == PTExchangeNotes::FPending::EKind::Take)
	{
		Grant(PS, Answer.Money, Answer.Items);
	}
	PTExchangeNotes::Forget(PS.GetMarketNotes(), Pending.Request);
	SaveSoon(this, PS);
}

void UPTExchangeSubsystem::Call(TWeakObjectPtr<APTPlayerController> Player, PTExchangeNotes::FPending Pending,
	TFunction<void(IPTExchangeService&, FPTExchangeDone)> Door, int32 Tries, FNoticeDone Done)
{
	IPTExchangeService* Service = IPTExchangeService::Find(this);
	if (!Service || !Player.IsValid())
	{
		return; // the notes stay: the next join asks the record
	}
	const TWeakObjectPtr<UPTExchangeSubsystem> Self(this);
	Door(*Service, [Self, Player, Pending, Door, Tries, Done](const FPTExchangeAnswer& Answer)
	{
		UPTExchangeSubsystem* This = Self.Get();
		if (!This)
		{
			return;
		}
		if (!Answer.bReached)
		{
			if (Tries < GetDefault<UPTGuildSettings>()->MaxTries && This->GetWorld())
			{
				FTimerHandle Again;
				This->GetWorld()->GetTimerManager().SetTimer(Again, FTimerDelegate::CreateWeakLambda(This, [This, Player, Pending, Door, Tries, Done]()
				{
					This->Call(Player, Pending, Door, Tries + 1, Done);
				}), GetDefault<UPTGuildSettings>()->RetrySeconds, false);
			}
			return;
		}
		APTPlayerState* PS = Player.IsValid() ? Player->GetPlayerState<APTPlayerState>() : nullptr;
		if (!PS)
		{
			return;
		}
		if (!Answer.Refusal.IsEmpty())
		{
			This->Refund(*PS, Pending);
			PTExchangeNotes::Forget(PS->GetMarketNotes(), Pending.Request);
			SaveSoon(This, *PS);
			Done(PTGuild::RefusalOf(Answer.Refusal));
			return;
		}
		This->Settle(*PS, Pending, Answer);
		using EKind = PTExchangeNotes::FPending::EKind;
		Done(Pending.Kind == EKind::Send ? EPTExchangeNotice::MailSent : Pending.Kind == EKind::Take ? EPTExchangeNotice::MailTaken : EPTExchangeNotice::Donated);
	});
}

void UPTExchangeSubsystem::SendMail(APTPlayerController& Player, const FString& ToName, const FString& Subject, const FString& Body, int64 Money,
	const TArray<FPTMailLine>& Lines, FNoticeDone Done)
{
	const UPTGuildSettings* Settings = GetDefault<UPTGuildSettings>();
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	if (!IPTExchangeService::Find(this) || !PS || CharacterKey(*PS).IsEmpty())
	{
		Done(EPTExchangeNotice::Offline);
		return;
	}
	if (!PTGuild::IsLetterValid(Subject, Body) || ToName.TrimStartAndEnd().IsEmpty() || Money < 0 || Money > Settings->MaxMailMoney
		|| Lines.Num() > Settings->MaxMailItems)
	{
		Done(EPTExchangeNotice::BadLetter);
		return;
	}
	UPTInventoryComponent* Inventory = PS->GetInventory();
	UPTWalletComponent* Wallet = PS->GetWallet();
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	if (!Inventory || !Wallet || Wallet->GetBalance() < Money)
	{
		Done(EPTExchangeNotice::NotEnoughMoney);
		return;
	}
	// Check every line first (all or nothing): a free, tradable stack of the bag with that many.
	TArray<TPair<int32, int32>> Items;
	for (const FPTMailLine& Line : Lines)
	{
		const FPTItemInstance* Stack = Inventory->FindItem(Line.InstanceId);
		if (!Stack || Line.Count <= 0 || Line.Count > Stack->Count || !PTTrade::IsTradable(*Stack, Catalog ? Catalog->FindItem(Stack->ItemId) : nullptr)
			|| Lines.FilterByPredicate([&Line](const FPTMailLine& Other) { return Other.InstanceId == Line.InstanceId; }).Num() > 1)
		{
			Done(EPTExchangeNotice::NotEnoughItems);
			return;
		}
		Items.Emplace(Stack->ItemId, Line.Count);
	}
	// Taken and written down before the call.
	for (const FPTMailLine& Line : Lines)
	{
		Inventory->RemoveItem(Line.InstanceId, Line.Count);
	}
	if (Money > 0)
	{
		Wallet->Spend(Money, TEXT("mail"));
	}
	PTExchangeNotes::FPending Pending;
	Pending.Request = FGuid::NewGuid();
	Pending.Kind = PTExchangeNotes::FPending::EKind::Send;
	Pending.Money = Money;
	Pending.Items = Items;
	PTExchangeNotes::NoteSend(PS->GetMarketNotes(), Pending.Request, Money, Items);
	SaveSoon(this, *PS);
	const FString From = CharacterKey(*PS);
	Call(&Player, Pending, [Pending, From, ToName, Subject, Body](IPTExchangeService& Service, FPTExchangeDone Answer)
	{
		Service.MailSend(Pending.Request, From, ToName.TrimStartAndEnd(), Subject.TrimStartAndEnd(), Body, Pending.Money, Pending.Items, MoveTemp(Answer));
	}, 1, MoveTemp(Done));
}

void UPTExchangeSubsystem::TakeMail(APTPlayerController& Player, const FGuid& Mail, FNoticeDone Done)
{
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	if (!IPTExchangeService::Find(this) || !PS || CharacterKey(*PS).IsEmpty())
	{
		Done(EPTExchangeNotice::Offline);
		return;
	}
	PTExchangeNotes::FPending Pending;
	Pending.Request = FGuid::NewGuid();
	Pending.Kind = PTExchangeNotes::FPending::EKind::Take;
	PTExchangeNotes::NoteTake(PS->GetMarketNotes(), Pending.Request);
	SaveSoon(this, *PS);
	const FString Character = CharacterKey(*PS);
	Call(&Player, Pending, [Pending, Character, Mail](IPTExchangeService& Service, FPTExchangeDone Answer)
	{
		Service.MailTake(Pending.Request, Character, Mail, MoveTemp(Answer));
	}, 1, MoveTemp(Done));
}

void UPTExchangeSubsystem::Donate(APTPlayerController& Player, int32 Tier, FNoticeDone Done)
{
	const UPTGuildSettings* Settings = GetDefault<UPTGuildSettings>();
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	if (!IPTExchangeService::Find(this) || !PS || CharacterKey(*PS).IsEmpty())
	{
		Done(EPTExchangeNotice::Offline);
		return;
	}
	if (!Settings->Donations.IsValidIndex(Tier) || PS->GetGuildTag().IsEmpty())
	{
		Done(EPTExchangeNotice::NotInGuild);
		return;
	}
	const FPTGuildDonationTier Gift = Settings->Donations[Tier];
	UPTWalletComponent* Wallet = PS->GetWallet();
	if (!Wallet || !Wallet->Spend(Gift.Money, TEXT("guild gift")))
	{
		Done(EPTExchangeNotice::NotEnoughMoney);
		return;
	}
	PTExchangeNotes::FPending Pending;
	Pending.Request = FGuid::NewGuid();
	Pending.Kind = PTExchangeNotes::FPending::EKind::Give;
	Pending.Money = Gift.Money;
	PTExchangeNotes::NoteGive(PS->GetMarketNotes(), Pending.Request, Gift.Money);
	SaveSoon(this, *PS);
	const FString Character = CharacterKey(*PS);
	Call(&Player, Pending, [Pending, Character, Tier, Gift](IPTExchangeService& Service, FPTExchangeDone Answer)
	{
		Service.GuildDonate(Pending.Request, Character, Tier, Gift, MoveTemp(Answer));
	}, 1, MoveTemp(Done));
}

void UPTExchangeSubsystem::PlayerJoined(APTPlayerController& Player)
{
	IPTExchangeService* Service = IPTExchangeService::Find(this);
	const APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	if (!Service || !PS)
	{
		return;
	}
	const TWeakObjectPtr<UPTExchangeSubsystem> Self(this);
	const TWeakObjectPtr<APTPlayerController> WeakPlayer(&Player);
	for (const PTExchangeNotes::FPending& Pending : PTExchangeNotes::Pending(PS->GetMarketNotes()))
	{
		Service->RequestResult(Pending.Request, [Self, WeakPlayer, Pending](const FPTExchangeAnswer& Answer)
		{
			UPTExchangeSubsystem* This = Self.Get();
			APTPlayerState* State = WeakPlayer.IsValid() ? WeakPlayer->GetPlayerState<APTPlayerState>() : nullptr;
			if (!This || !State || !Answer.bReached)
			{
				return; // asked again at the next join
			}
			if (Answer.bDone)
			{
				This->Settle(*State, Pending, Answer);
			}
			else
			{
				This->Refund(*State, Pending);
				PTExchangeNotes::Forget(State->GetMarketNotes(), Pending.Request);
				SaveSoon(This, *State);
			}
			UE_LOG(LogPTGameplay, Log, TEXT("Exchange: %s's unconfirmed request %s %s"), *State->GetPlayerName(), *Pending.Request.ToString(),
				Answer.bDone ? TEXT("had reached the record") : TEXT("is refunded"));
		});
	}
}
