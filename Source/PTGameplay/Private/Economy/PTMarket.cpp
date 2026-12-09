// Copyright TamerOnline. All Rights Reserved.

#include "Economy/PTMarket.h"
#include "Economy/PTMarketService.h"
#include "Framework/PTPersistence.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemTypes.h"
#include "Items/PTWalletComponent.h"
#include "PTGameplay.h"
#include "TimerManager.h"

// ---------------------------------------------------------------------------------------------------------------
// The book (pure)

int64 FPTMarketBook::Fee(int64 Price, int32 FeePercent)
{
	// Rounded down, as the backend's market_buy (floor(price * fee_percent / 100)); 128-bit safe through double.
	return static_cast<int64>(FMath::FloorToDouble(static_cast<double>(Price) * FMath::Clamp(FeePercent, 0, 100) / 100.0));
}

bool FPTMarketBook::IsTradeable(const FPTItemDefinition& Item)
{
	// What may go to another account (a trade, the Market): free items, never a backpack (it holds other items).
	return PTItems::CanTransfer(Item.Binding, EPTItemRecipient::OtherAccount) && Item.Category != EPTItemCategory::Backpack;
}

EPTMarketNotice FPTMarketBook::List(const FString& SellerKey, const FString& SellerName, int32 ItemId, int32 Count, int64 Price,
	double Now, const UPTMarketSettings& Settings, FGuid& OutId)
{
	if (SellerKey.IsEmpty() || ItemId <= 0 || Count <= 0)
	{
		return EPTMarketNotice::NotEnoughItems;
	}
	if (Price <= 0 || Price > Settings.MaxPrice)
	{
		return EPTMarketNotice::BadPrice;
	}
	if (LinesOf(SellerKey).Num() >= Settings.MaxListingsPerCharacter)
	{
		return EPTMarketNotice::TooManyLines;
	}
	FPTMarketListing& Line = Listings.AddDefaulted_GetRef();
	Line.Id = FGuid::NewGuid();
	Line.SellerKey = SellerKey;
	Line.SellerName = SellerName;
	Line.ItemId = ItemId;
	Line.Count = Count;
	Line.Price = Price;
	Line.ExpiresAt = Now + Settings.ListingHours * 3600.0;
	OutId = Line.Id;
	return EPTMarketNotice::Listed;
}

const FPTMarketListing* FPTMarketBook::Peek(const FGuid& Id, double Now) const
{
	const FPTMarketListing* Line = Listings.FindByPredicate([&Id](const FPTMarketListing& Each) { return Each.Id == Id; });
	return Line && Line->ExpiresAt > Now ? Line : nullptr;
}

EPTMarketNotice FPTMarketBook::Buy(const FString& BuyerKey, const FGuid& Id, double Now, const UPTMarketSettings& Settings, int64& OutPrice)
{
	const int32 Index = Listings.IndexOfByPredicate([&Id](const FPTMarketListing& Each) { return Each.Id == Id; });
	if (Index == INDEX_NONE || Listings[Index].ExpiresAt <= Now)
	{
		return EPTMarketNotice::NotFound;
	}
	const FPTMarketListing Line = Listings[Index];
	if (Line.SellerKey == BuyerKey)
	{
		return EPTMarketNotice::OwnLine;
	}
	Listings.RemoveAt(Index); // settles once
	FPTMarketReturn& ToSeller = Returns.AddDefaulted_GetRef();
	ToSeller.CharacterKey = Line.SellerKey;
	ToSeller.Money = Line.Price - Fee(Line.Price, Settings.FeePercent);
	FPTMarketReturn& ToBuyer = Returns.AddDefaulted_GetRef();
	ToBuyer.CharacterKey = BuyerKey;
	ToBuyer.ItemId = Line.ItemId;
	ToBuyer.Count = Line.Count;
	OutPrice = Line.Price;
	return EPTMarketNotice::Bought;
}

EPTMarketNotice FPTMarketBook::Cancel(const FString& SellerKey, const FGuid& Id)
{
	const int32 Index = Listings.IndexOfByPredicate([&Id](const FPTMarketListing& Each) { return Each.Id == Id; });
	if (Index == INDEX_NONE)
	{
		return EPTMarketNotice::NotFound;
	}
	if (Listings[Index].SellerKey != SellerKey)
	{
		return EPTMarketNotice::NotSeller;
	}
	FPTMarketReturn& Back = Returns.AddDefaulted_GetRef();
	Back.CharacterKey = SellerKey;
	Back.ItemId = Listings[Index].ItemId;
	Back.Count = Listings[Index].Count;
	Listings.RemoveAt(Index);
	return EPTMarketNotice::Cancelled;
}

int32 FPTMarketBook::Expire(double Now)
{
	int32 Ended = 0;
	for (int32 Index = Listings.Num() - 1; Index >= 0; --Index)
	{
		if (Listings[Index].ExpiresAt <= Now)
		{
			FPTMarketReturn& Back = Returns.AddDefaulted_GetRef();
			Back.CharacterKey = Listings[Index].SellerKey;
			Back.ItemId = Listings[Index].ItemId;
			Back.Count = Listings[Index].Count;
			Listings.RemoveAt(Index);
			++Ended;
		}
	}
	return Ended;
}

TArray<FPTMarketReturn> FPTMarketBook::Collect(const FString& CharacterKey)
{
	TArray<FPTMarketReturn> Mine;
	for (int32 Index = Returns.Num() - 1; Index >= 0; --Index)
	{
		if (Returns[Index].CharacterKey == CharacterKey)
		{
			Mine.Insert(Returns[Index], 0);
			Returns.RemoveAt(Index); // collected once
		}
	}
	return Mine;
}

TArray<FPTMarketLine> FPTMarketBook::Search(int32 ItemId, int32 Limit, double Now) const
{
	TArray<const FPTMarketListing*> Found;
	for (const FPTMarketListing& Line : Listings)
	{
		if (Line.ExpiresAt > Now && (ItemId <= 0 || Line.ItemId == ItemId))
		{
			Found.Add(&Line);
		}
	}
	Found.Sort([](const FPTMarketListing& A, const FPTMarketListing& B) { return A.Price != B.Price ? A.Price < B.Price : A.Id < B.Id; });
	TArray<FPTMarketLine> Result;
	for (int32 Index = 0; Index < Found.Num() && Index < FMath::Max(Limit, 1); ++Index)
	{
		FPTMarketLine& Out = Result.AddDefaulted_GetRef();
		Out.Id = Found[Index]->Id;
		Out.ItemId = Found[Index]->ItemId;
		Out.Count = Found[Index]->Count;
		Out.Price = Found[Index]->Price;
		Out.SellerName = Found[Index]->SellerName;
	}
	return Result;
}

TArray<FPTMarketLine> FPTMarketBook::LinesOf(const FString& SellerKey) const
{
	TArray<FPTMarketLine> Result;
	for (const FPTMarketListing& Line : Listings)
	{
		if (Line.SellerKey == SellerKey)
		{
			FPTMarketLine& Out = Result.AddDefaulted_GetRef();
			Out.Id = Line.Id;
			Out.ItemId = Line.ItemId;
			Out.Count = Line.Count;
			Out.Price = Line.Price;
			Out.SellerName = Line.SellerName;
		}
	}
	return Result;
}

// ---------------------------------------------------------------------------------------------------------------
// The server's subsystem

UPTMarketSubsystem* UPTMarketSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UPTMarketSubsystem>() : nullptr;
}

bool UPTMarketSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTMarketSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() != NM_Client)
	{
		InWorld.GetTimerManager().SetTimer(ExpireTimer, this, &ThisClass::ExpireNow, GetDefault<UPTMarketSettings>()->ExpireCheckSeconds, /*bLoop*/ true);
	}
}

void UPTMarketSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ExpireTimer);
	}
	Super::Deinitialize();
}

double UPTMarketSubsystem::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

FString UPTMarketSubsystem::KeyOf(const APTPlayerController& Player)
{
	const APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	if (!PS)
	{
		return FString();
	}
	return PS->GetCharacterId().IsValid() ? PS->GetCharacterId().ToString(EGuidFormats::DigitsWithHyphensLower) : TEXT("name:") + PS->GetPlayerName();
}

bool UPTMarketSubsystem::IsOnline() const
{
	return IPTMarketService::Find(this) != nullptr;
}

bool UPTMarketSubsystem::TakeItems(APTPlayerState& PS, int32 ItemId, int32 Count)
{
	UPTInventoryComponent* Inventory = PS.GetInventory();
	if (!Inventory || Count <= 0)
	{
		return false;
	}
	// The goods into escrow (free stacks of the bag and backpacks), all or nothing.
	TArray<TPair<FGuid, int32>> Stacks;
	int32 Carried = 0;
	for (const FPTItemInstance& Stack : Inventory->GetItems())
	{
		if (Stack.ItemId == ItemId && Stack.Binding == EPTBinding::Free
			&& (Stack.Location.Kind == EPTContainerKind::Bag || Stack.Location.Kind == EPTContainerKind::Backpack))
		{
			Stacks.Emplace(Stack.InstanceId, Stack.Count);
			Carried += Stack.Count;
		}
	}
	if (Carried < Count)
	{
		return false;
	}
	int32 Left = Count;
	for (const TPair<FGuid, int32>& Stack : Stacks)
	{
		const int32 Take = FMath::Min(Left, Stack.Value);
		if (Take > 0 && Inventory->RemoveItem(Stack.Key, Take) == EPTItemResult::Ok)
		{
			Left -= Take;
		}
	}
	if (Left > 0)
	{
		Inventory->GrantItem(ItemId, Count - Left, TEXT("market refund")); // what left the bag comes back
		return false;
	}
	return true;
}

namespace
{
	void SaveSoon(const UObject* WorldContext, APTPlayerState& PS)
	{
		if (IPTPersistence* Store = IPTPersistence::Find(WorldContext))
		{
			Store->SaveSoon(PS);
		}
	}
}

void UPTMarketSubsystem::Later(TFunction<void()> Again)
{
	if (UWorld* World = GetWorld())
	{
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, MoveTemp(Again)), GetDefault<UPTMarketSettings>()->RetrySeconds, false);
	}
}

void UPTMarketSubsystem::Sell(APTPlayerController& Player, int32 ItemId, int32 Count, int64 Price, FPTMarketNoticeDone Done)
{
	const UPTMarketSettings* Settings = GetDefault<UPTMarketSettings>();
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	const FPTItemDefinition* Item = Items ? Items->FindItem(ItemId) : nullptr;
	const FString Key = KeyOf(Player);
	if (!PS || !PS->GetInventory() || !Item || Key.IsEmpty() || !FPTMarketBook::IsTradeable(*Item))
	{
		Done(EPTMarketNotice::NotTradeable);
		return;
	}
	if (Price <= 0 || Price > Settings->MaxPrice)
	{
		Done(EPTMarketNotice::BadPrice);
		return;
	}
	const bool bOnline = IsOnline();
	if (!bOnline && Book.LinesOf(Key).Num() >= Settings->MaxListingsPerCharacter)
	{
		Done(EPTMarketNotice::TooManyLines);
		return;
	}
	if (!TakeItems(*PS, ItemId, Count))
	{
		Done(EPTMarketNotice::NotEnoughItems);
		return;
	}
	if (!bOnline)
	{
		FGuid Id;
		const EPTMarketNotice Answer = Book.List(Key, PS->GetPlayerName(), ItemId, Count, Price, Now(), *Settings, Id);
		if (Answer != EPTMarketNotice::Listed)
		{
			PS->GetInventory()->GrantItem(ItemId, Count, TEXT("market refund"));
		}
		else
		{
			UE_LOG(LogPTGameplay, Log, TEXT("Market: %s lists %d of item %d for %lld (%s)"), *PS->GetPlayerName(), Count, ItemId, Price, *Id.ToString());
		}
		Done(Answer);
		return;
	}
	// Written down before the call: a crash before the answer is recovered at the next join (RecoverOnline).
	const FGuid Request = FGuid::NewGuid();
	PS->GetMarketNotes().Add(PTMarketNotes::SellItem(Request), ItemId);
	PS->GetMarketNotes().Add(PTMarketNotes::SellCount(Request), Count);
	SaveSoon(this, *PS);
	SellOnline(&Player, Request, ItemId, Count, Price, 1, MoveTemp(Done));
}

void UPTMarketSubsystem::SellOnline(TWeakObjectPtr<APTPlayerController> Player, const FGuid& Request, int32 ItemId, int32 Count, int64 Price,
	int32 Tries, FPTMarketNoticeDone Done)
{
	IPTMarketService* Service = IPTMarketService::Find(this);
	if (!Service || !Player.IsValid())
	{
		return; // the notes stay: the next join asks the record
	}
	const FString Key = KeyOf(*Player);
	Service->MarketList(Request, Key, ItemId, Count, Price, [this, Self = TWeakObjectPtr<UPTMarketSubsystem>(this), Player, Request, ItemId, Count, Price, Tries, Done](const FPTMarketAnswer& Answer)
	{
		if (!Self.IsValid())
		{
			return;
		}
		if (!Answer.bReached)
		{
			if (Tries < GetDefault<UPTMarketSettings>()->MaxTries)
			{
				Later([this, Player, Request, ItemId, Count, Price, Tries, Done]() { SellOnline(Player, Request, ItemId, Count, Price, Tries + 1, Done); });
			}
			return; // still unanswered: the notes stay for the next join
		}
		APTPlayerState* PS = Player.IsValid() ? Player->GetPlayerState<APTPlayerState>() : nullptr;
		if (!PS)
		{
			return;
		}
		PTMarketNotes::FEscrow Escrow;
		Escrow.Request = Request;
		PTMarketNotes::Forget(PS->GetMarketNotes(), Escrow);
		if (Answer.Refusal != EPTMarketNotice::None)
		{
			PS->GetInventory()->GrantItem(ItemId, Count, TEXT("market refund"));
		}
		else
		{
			UE_LOG(LogPTGameplay, Log, TEXT("Market: %s lists %d of item %d for %lld (%s, online)"), *PS->GetPlayerName(), Count, ItemId, Price, *Answer.ListingId.ToString());
		}
		SaveSoon(this, *PS);
		Done(Answer.Refusal != EPTMarketNotice::None ? Answer.Refusal : EPTMarketNotice::Listed);
	});
}

void UPTMarketSubsystem::Buy(APTPlayerController& Player, const FPTMarketLine& Line, FPTMarketNoticeDone Done)
{
	const UPTMarketSettings* Settings = GetDefault<UPTMarketSettings>();
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
	const FString Key = KeyOf(Player);
	if (!Wallet || Key.IsEmpty())
	{
		Done(EPTMarketNotice::NotFound);
		return;
	}
	if (!IsOnline())
	{
		const FPTMarketListing* Listed = Book.Peek(Line.Id, Now());
		if (!Listed)
		{
			Done(EPTMarketNotice::NotFound);
			return;
		}
		if (Listed->SellerKey == Key)
		{
			Done(EPTMarketNotice::OwnLine);
			return;
		}
		const FString SellerKey = Listed->SellerKey;
		const int64 Asked = Listed->Price;
		// The money first (escrow), then the line settles.
		if (!Wallet->Spend(Asked, TEXT("market buy")))
		{
			Done(EPTMarketNotice::NotEnoughMoney);
			return;
		}
		int64 Price = 0;
		const EPTMarketNotice Answer = Book.Buy(Key, Line.Id, Now(), *Settings, Price);
		if (Answer != EPTMarketNotice::Bought)
		{
			Wallet->Add(Price > 0 ? Price : Asked, TEXT("market refund"));
			Done(Answer);
			return;
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Market: %s buys %s for %lld"), *PS->GetPlayerName(), *Line.Id.ToString(), Price);
		Done(Answer);
		DeliverTo(Player);
		DeliverToOnline(SellerKey);
		return;
	}
	// The price the player saw is what is taken; the record refuses a line whose price is not that one.
	if (Line.Price <= 0 || Line.Price > FMath::Min<int64>(Settings->MaxPrice, MAX_int32))
	{
		Done(EPTMarketNotice::NotFound);
		return;
	}
	if (!Wallet->Spend(Line.Price, TEXT("market buy")))
	{
		Done(EPTMarketNotice::NotEnoughMoney);
		return;
	}
	const FGuid Request = FGuid::NewGuid();
	PS->GetMarketNotes().Add(PTMarketNotes::Buy(Request), static_cast<int32>(Line.Price));
	SaveSoon(this, *PS);
	BuyOnline(&Player, Request, Line, 1, MoveTemp(Done));
}

void UPTMarketSubsystem::BuyOnline(TWeakObjectPtr<APTPlayerController> Player, const FGuid& Request, const FPTMarketLine& Line, int32 Tries, FPTMarketNoticeDone Done)
{
	IPTMarketService* Service = IPTMarketService::Find(this);
	if (!Service || !Player.IsValid())
	{
		return;
	}
	Service->MarketBuy(Request, KeyOf(*Player), Line.Id, Line.Price, [this, Self = TWeakObjectPtr<UPTMarketSubsystem>(this), Player, Request, Line, Tries, Done](const FPTMarketAnswer& Answer)
	{
		if (!Self.IsValid())
		{
			return;
		}
		if (!Answer.bReached)
		{
			if (Tries < GetDefault<UPTMarketSettings>()->MaxTries)
			{
				Later([this, Player, Request, Line, Tries, Done]() { BuyOnline(Player, Request, Line, Tries + 1, Done); });
			}
			return;
		}
		APTPlayerState* PS = Player.IsValid() ? Player->GetPlayerState<APTPlayerState>() : nullptr;
		if (!PS || !PS->GetWallet())
		{
			return;
		}
		PTMarketNotes::FEscrow Escrow;
		Escrow.Request = Request;
		Escrow.bBuy = true;
		PTMarketNotes::Forget(PS->GetMarketNotes(), Escrow);
		if (Answer.Refusal != EPTMarketNotice::None)
		{
			PS->GetWallet()->Add(Line.Price, TEXT("market refund"));
			SaveSoon(this, *PS);
			Done(Answer.Refusal);
			return;
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Market: %s buys %s for %lld (online)"), *PS->GetPlayerName(), *Line.Id.ToString(), Line.Price);
		SaveSoon(this, *PS);
		Done(EPTMarketNotice::Bought);
		DeliverOnline(Player);
	});
}

void UPTMarketSubsystem::Cancel(APTPlayerController& Player, const FGuid& Id, FPTMarketNoticeDone Done)
{
	if (!IsOnline())
	{
		const EPTMarketNotice Answer = Book.Cancel(KeyOf(Player), Id);
		Done(Answer);
		if (Answer == EPTMarketNotice::Cancelled)
		{
			DeliverTo(Player);
		}
		return;
	}
	CancelOnline(&Player, FGuid::NewGuid(), Id, 1, MoveTemp(Done));
}

void UPTMarketSubsystem::CancelOnline(TWeakObjectPtr<APTPlayerController> Player, const FGuid& Request, const FGuid& Listing, int32 Tries, FPTMarketNoticeDone Done)
{
	IPTMarketService* Service = IPTMarketService::Find(this);
	if (!Service || !Player.IsValid())
	{
		return;
	}
	// Nothing is escrowed for a cancel: the items come back as a return, delivered like the others.
	Service->MarketCancel(Request, KeyOf(*Player), Listing, [this, Self = TWeakObjectPtr<UPTMarketSubsystem>(this), Player, Request, Listing, Tries, Done](const FPTMarketAnswer& Answer)
	{
		if (!Self.IsValid())
		{
			return;
		}
		if (!Answer.bReached)
		{
			if (Tries < GetDefault<UPTMarketSettings>()->MaxTries)
			{
				Later([this, Player, Request, Listing, Tries, Done]() { CancelOnline(Player, Request, Listing, Tries + 1, Done); });
			}
			return;
		}
		Done(Answer.Refusal != EPTMarketNotice::None ? Answer.Refusal : EPTMarketNotice::Cancelled);
		if (Answer.Refusal == EPTMarketNotice::None)
		{
			DeliverOnline(Player);
		}
	});
}

void UPTMarketSubsystem::Search(int32 ItemId, FPTMarketLinesDone Done)
{
	const int32 Limit = GetDefault<UPTMarketSettings>()->SearchLimit;
	if (IPTMarketService* Service = IPTMarketService::Find(this))
	{
		Service->MarketBrowse(ItemId, Limit, [Done](const FPTMarketAnswer& Answer) { Done(Answer.Lines); });
		return;
	}
	Done(Book.Search(ItemId, Limit, Now()));
}

void UPTMarketSubsystem::LinesOf(const APTPlayerController& Player, FPTMarketLinesDone Done)
{
	if (IPTMarketService* Service = IPTMarketService::Find(this))
	{
		Service->MarketMine(KeyOf(Player), [Done](const FPTMarketAnswer& Answer) { Done(Answer.Lines); });
		return;
	}
	Done(Book.LinesOf(KeyOf(Player)));
}

void UPTMarketSubsystem::PlayerJoined(APTPlayerController& Player)
{
	if (IsOnline())
	{
		RecoverOnline(&Player);
		DeliverOnline(&Player);
		return;
	}
	DeliverTo(Player);
}

void UPTMarketSubsystem::RecoverOnline(TWeakObjectPtr<APTPlayerController> Player)
{
	IPTMarketService* Service = IPTMarketService::Find(this);
	const APTPlayerState* PS = Player.IsValid() ? Player->GetPlayerState<APTPlayerState>() : nullptr;
	if (!Service || !PS)
	{
		return;
	}
	for (const PTMarketNotes::FEscrow& Escrow : PTMarketNotes::Escrows(PS->GetMarketNotes()))
	{
		Service->MarketRequestDone(Escrow.Request, [this, Self = TWeakObjectPtr<UPTMarketSubsystem>(this), Player, Escrow](const FPTMarketAnswer& Answer)
		{
			if (!Self.IsValid())
			{
				return;
			}
			APTPlayerState* State = Player.IsValid() ? Player->GetPlayerState<APTPlayerState>() : nullptr;
			if (!Answer.bReached || !State || !State->GetInventory() || !State->GetWallet())
			{
				return; // asked again at the next join
			}
			if (!Answer.bDone)
			{
				// The call never reached the record: what was taken comes back.
				if (Escrow.bBuy)
				{
					State->GetWallet()->Add(Escrow.Money, TEXT("market recovery"));
				}
				else if (Escrow.ItemId > 0 && Escrow.Count > 0)
				{
					State->GetInventory()->GrantItem(Escrow.ItemId, Escrow.Count, TEXT("market recovery"));
				}
			}
			UE_LOG(LogPTGameplay, Log, TEXT("Market: %s's unconfirmed %s %s (%s)"), *State->GetPlayerName(), Escrow.bBuy ? TEXT("purchase") : TEXT("listing"),
				Answer.bDone ? TEXT("had reached the record") : TEXT("is refunded"), *Escrow.Request.ToString());
			PTMarketNotes::Forget(State->GetMarketNotes(), Escrow);
			SaveSoon(this, *State);
		});
	}
}

void UPTMarketSubsystem::DeliverOnline(TWeakObjectPtr<APTPlayerController> Player)
{
	IPTMarketService* Service = IPTMarketService::Find(this);
	if (!Service || !Player.IsValid())
	{
		return;
	}
	const FString Key = KeyOf(*Player);
	if (Key.IsEmpty() || Delivering.Contains(Key))
	{
		return;
	}
	Delivering.Add(Key);
	Service->MarketPending(Key, [this, Self = TWeakObjectPtr<UPTMarketSubsystem>(this), Player, Key](const FPTMarketAnswer& Answer)
	{
		if (!Self.IsValid())
		{
			return;
		}
		APTPlayerState* PS = Player.IsValid() ? Player->GetPlayerState<APTPlayerState>() : nullptr;
		IPTMarketService* Again = IPTMarketService::Find(this);
		if (!Answer.bReached || !PS || !PS->GetWallet() || !PS->GetInventory() || !Again)
		{
			Delivering.Remove(Key);
			return;
		}
		TMap<FName, int32>& Notes = PS->GetMarketNotes();
		// Granted rows no longer pending were acknowledged before (a save after that landed): forget their notes.
		PTMarketNotes::ForgetDelivered(Notes, TArray<FGuid>(), Answer.Returns);
		const PTMarketNotes::FDeliveryPlan Plan = PTMarketNotes::PlanDelivery(Answer.Returns, Notes, PS->GetSaveVersion());
		for (const FPTMarketReturnRow& Row : Plan.Grant)
		{
			if (Row.Money > 0)
			{
				PS->GetWallet()->Add(Row.Money, TEXT("market"));
			}
			if (Row.ItemId > 0 && Row.Count > 0)
			{
				PS->GetInventory()->GrantItem(Row.ItemId, Row.Count, TEXT("market")); // a full bag sends the rest by mail
			}
			// Granted while the last landed save is this version: acknowledged only once a later one lands.
			Notes.Add(PTMarketNotes::Got(Row.Id), PS->GetSaveVersion());
		}
		if (!Plan.Grant.IsEmpty())
		{
			SaveSoon(this, *PS);
			Player->ClientMarket(static_cast<uint8>(EPTMarketNotice::Delivered), TArray<FPTMarketLine>());
		}
		if (Plan.Ack.IsEmpty())
		{
			Delivering.Remove(Key);
			return;
		}
		Again->MarketAck(Key, Plan.Ack, [this, Self = TWeakObjectPtr<UPTMarketSubsystem>(this), Player, Key, Plan, Pending = Answer.Returns](const FPTMarketAnswer& Acked)
		{
			if (!Self.IsValid())
			{
				return;
			}
			Delivering.Remove(Key);
			if (APTPlayerState* State = Player.IsValid() ? Player->GetPlayerState<APTPlayerState>() : nullptr; State && Acked.bReached)
			{
				PTMarketNotes::ForgetDelivered(State->GetMarketNotes(), Plan.Ack, Pending);
			}
		});
	});
}

bool UPTMarketSubsystem::DeliverTo(APTPlayerController& Player)
{
	if (IsOnline())
	{
		DeliverOnline(&Player);
		return false;
	}
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	UPTWalletComponent* Wallet = PS ? PS->GetWallet() : nullptr;
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	if (!Wallet || !Inventory)
	{
		return false;
	}
	const TArray<FPTMarketReturn> Owed = Book.Collect(KeyOf(Player));
	for (const FPTMarketReturn& Return : Owed)
	{
		if (Return.Money > 0)
		{
			Wallet->Add(Return.Money, TEXT("market"));
		}
		if (Return.ItemId > 0 && Return.Count > 0)
		{
			Inventory->GrantItem(Return.ItemId, Return.Count, TEXT("market")); // a full bag sends the rest by mail
		}
	}
	if (!Owed.IsEmpty())
	{
		Player.ClientMarket(static_cast<uint8>(EPTMarketNotice::Delivered), TArray<FPTMarketLine>());
	}
	return !Owed.IsEmpty();
}

void UPTMarketSubsystem::DeliverToOnline(const FString& CharacterKey)
{
	for (TActorIterator<APTPlayerController> It(GetWorld()); It; ++It)
	{
		if (KeyOf(**It) == CharacterKey)
		{
			DeliverTo(**It);
			return;
		}
	}
}

void UPTMarketSubsystem::ExpireNow()
{
	const auto DeliverAll = [this]()
	{
		// What is owed reaches whoever is online now (a seller who came back, a line that ended, a sale elsewhere).
		for (TActorIterator<APTPlayerController> It(GetWorld()); It; ++It)
		{
			DeliverTo(**It);
		}
	};
	if (IPTMarketService* Service = IPTMarketService::Find(this))
	{
		Service->MarketExpire([Self = TWeakObjectPtr<UPTMarketSubsystem>(this), DeliverAll](const FPTMarketAnswer&) { if (Self.IsValid()) { DeliverAll(); } });
		return;
	}
	if (const int32 Ended = Book.Expire(Now()); Ended > 0)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("Market: %d lines ended"), Ended);
	}
	DeliverAll();
}
