// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTTrade.h"
#include "Combat/PTCombatLibrary.h"
#include "Framework/PTPersistence.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTInventoryLogic.h"
#include "Items/PTWalletComponent.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTCreatureSettings.h"
#include "PTGameplay.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "TimerManager.h"

bool PTTrade::IsTradable(const FPTItemInstance& Item, const FPTItemDefinition* Definition)
{
	const bool bCarried = Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack;
	return Definition && bCarried && Item.Binding == EPTBinding::Free && PTItems::CanDiscard(*Definition) && !Definition->IsBackpack();
}

EPTTradeCheck PTTrade::Execute(TArray<FPTItemInstance>& ItemsA, int64& MoneyA, const TArray<FPTTradeLine>& OfferA, int64 GiveA,
	const FPTInventoryRules& RulesA, TArray<FPTItemInstance>& ItemsB, int64& MoneyB, const TArray<FPTTradeLine>& OfferB, int64 GiveB,
	const FPTInventoryRules& RulesB)
{
	if (GiveA < 0 || GiveB < 0 || GiveA > MoneyA || GiveB > MoneyB)
	{
		return EPTTradeCheck::NotEnoughMoney;
	}
	TArray<FPTItemInstance> NewA = ItemsA;
	TArray<FPTItemInstance> NewB = ItemsB;
	// Out of each side first (what leaves makes room for what comes).
	const auto TakeOut = [](TArray<FPTItemInstance>& Items, const TArray<FPTTradeLine>& Offer, const FPTInventoryRules& Rules, TArray<FPTItemGrant>& OutGone)
	{
		for (const FPTTradeLine& Line : Offer)
		{
			const FPTItemInstance* Item = PTInventory::Find(Items, Line.InstanceId);
			const FPTItemDefinition* Definition = Item && Rules.FindItem ? Rules.FindItem(Item->ItemId) : nullptr;
			if (!Item || Line.Count <= 0 || Line.Count > Item->Count || Item->ItemId != Line.ItemId || !IsTradable(*Item, Definition))
			{
				return false;
			}
			FPTItemGrant Grant;
			Grant.ItemId = Item->ItemId;
			Grant.Count = Line.Count;
			if (PTInventory::Remove(Items, Line.InstanceId, Line.Count, Rules) != EPTItemResult::Ok)
			{
				return false;
			}
			OutGone.Add(Grant);
		}
		return true;
	};
	TArray<FPTItemGrant> FromA;
	TArray<FPTItemGrant> FromB;
	if (!TakeOut(NewA, OfferA, RulesA, FromA) || !TakeOut(NewB, OfferB, RulesB, FromB))
	{
		return EPTTradeCheck::BadLine;
	}
	// Then into the other side's bag, whole or not at all.
	const auto PutIn = [](TArray<FPTItemInstance>& Items, const TArray<FPTItemGrant>& Incoming, const FPTInventoryRules& Rules)
	{
		for (const FPTItemGrant& Grant : Incoming)
		{
			if (PTInventory::AddToBag(Items, Grant.ItemId, Grant.Count, EPTBinding::Free, Rules) != Grant.Count)
			{
				return false;
			}
		}
		return true;
	};
	if (!PutIn(NewA, FromB, RulesA))
	{
		return EPTTradeCheck::NoRoomA;
	}
	if (!PutIn(NewB, FromA, RulesB))
	{
		return EPTTradeCheck::NoRoomB;
	}
	ItemsA = MoveTemp(NewA);
	ItemsB = MoveTemp(NewB);
	MoneyA = MoneyA - GiveA + GiveB;
	MoneyB = MoneyB - GiveB + GiveA;
	return EPTTradeCheck::Ok;
}

// --- The subsystem ---

namespace PTTradePrivate
{
	FString NameOf(const APTPlayerController* Player)
	{
		const APlayerState* PS = Player ? Player->PlayerState : nullptr;
		return PS ? PS->GetPlayerName() : FString();
	}
}

UPTTradeSubsystem* UPTTradeSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UPTTradeSubsystem>() : nullptr;
}

void UPTTradeSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WatchTimer);
	}
	Super::Deinitialize();
}

bool UPTTradeSubsystem::AreNear(const APTPlayerController& A, const APTPlayerController& B)
{
	const APawn* PawnA = A.GetPawn();
	const APawn* PawnB = B.GetPawn();
	return PawnA && PawnB && !UPTCombatLibrary::IsDead(PawnA) && !UPTCombatLibrary::IsDead(PawnB)
		&& FVector::Dist2D(PawnA->GetActorLocation(), PawnB->GetActorLocation()) <= GetDefault<UPTTradeSettings>()->Range;
}

TArray<APTPlayerController*> UPTTradeSubsystem::GetTradePair(const APTPlayerController& Player)
{
	int32 Side = 0;
	const FSession* Session = FindSession(Player, Side);
	APTPlayerController* Mine = Session ? Session->Side[Side].Get() : nullptr;
	APTPlayerController* Theirs = Session ? Session->Side[1 - Side].Get() : nullptr;
	return Mine && Theirs ? TArray<APTPlayerController*>{ Mine, Theirs } : TArray<APTPlayerController*>();
}

UPTTradeSubsystem::FSession* UPTTradeSubsystem::FindSession(const APTPlayerController& Player, int32& OutSide)
{
	for (FSession& Session : Sessions)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (Session.Side[Side].Get() == &Player)
			{
				OutSide = Side;
				return &Session;
			}
		}
	}
	return nullptr;
}

void UPTTradeSubsystem::Invite(APTPlayerController& From, const FString& ToName)
{
	int32 Unused = 0;
	APTPlayerController* To = nullptr;
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (const APlayerState* Other : GameState->PlayerArray)
		{
			if (Other && Other->GetPlayerName().Equals(ToName, ESearchCase::IgnoreCase))
			{
				To = Cast<APTPlayerController>(Other->GetOwningController());
			}
		}
	}
	if (!To || To == &From || FindSession(*To, Unused) || FindSession(From, Unused))
	{
		From.ClientTradeNotice(static_cast<uint8>(EPTTradeNotice::Busy), ToName);
		return;
	}
	if (!AreNear(From, *To))
	{
		From.ClientTradeNotice(static_cast<uint8>(EPTTradeNotice::TooFar), ToName);
		return;
	}
	Invites.Add(To, TPair<TWeakObjectPtr<APTPlayerController>, double>(&From, GetWorld()->GetTimeSeconds()));
	To->ClientTradeInvite(PTTradePrivate::NameOf(&From));
	From.ClientTradeNotice(static_cast<uint8>(EPTTradeNotice::Invited), ToName);
	Watch();
}

void UPTTradeSubsystem::Answer(APTPlayerController& Invitee, bool bAccept)
{
	TPair<TWeakObjectPtr<APTPlayerController>, double> Invite;
	if (!Invites.RemoveAndCopyValue(&Invitee, Invite) || !Invite.Key.IsValid())
	{
		return; // too late (it was forgotten), or the other one left
	}
	APTPlayerController* From = Invite.Key.Get();
	int32 Unused = 0;
	if (!bAccept)
	{
		From->ClientTradeNotice(static_cast<uint8>(EPTTradeNotice::Declined), PTTradePrivate::NameOf(&Invitee));
		return;
	}
	if (FindSession(*From, Unused) || FindSession(Invitee, Unused) || !AreNear(*From, Invitee))
	{
		Invitee.ClientTradeNotice(static_cast<uint8>(EPTTradeNotice::Busy), PTTradePrivate::NameOf(From));
		return;
	}
	FSession& Session = Sessions.AddDefaulted_GetRef();
	Session.Side[0] = From;
	Session.Side[1] = &Invitee;
	UE_LOG(LogPTGameplay, Log, TEXT("Trade: %s and %s start"), *PTTradePrivate::NameOf(From), *PTTradePrivate::NameOf(&Invitee));
	SendViews(Session);
	Watch();
}

bool UPTTradeSubsystem::SetOffer(APTPlayerController& Player, const TArray<FPTTradeLine>& Lines, int64 Money)
{
	if (Lines.Num() > GetDefault<UPTTradeSettings>()->MaxLines || Money < 0
		|| Lines.ContainsByPredicate([](const FPTTradeLine& Line) { return Line.Count <= 0 || !Line.InstanceId.IsValid(); }))
	{
		return false;
	}
	int32 Side = 0;
	FSession* Session = FindSession(Player, Side);
	if (!Session || Session->bReady[Side])
	{
		return true; // no trade, or this side is ready (its window lagged): ignored
	}
	Session->Offer[Side] = Lines;
	Session->Money[Side] = Money;
	// A changed offer is a new deal: both look again.
	Session->bReady[0] = Session->bReady[1] = false;
	Session->bConfirmed[0] = Session->bConfirmed[1] = false;
	SendViews(*Session);
	return true;
}

bool UPTTradeSubsystem::SetCreatureOffer(APTPlayerController& Player, const TArray<FGuid>& Creatures)
{
	if (Creatures.Num() > GetDefault<UPTTradeSettings>()->MaxCreatures || Creatures.ContainsByPredicate([](const FGuid& Id) { return !Id.IsValid(); }))
	{
		return false;
	}
	int32 Side = 0;
	FSession* Session = FindSession(Player, Side);
	if (!Session || Session->bReady[Side])
	{
		return true; // no trade, or this side is ready: ignored
	}
	Session->Creatures[Side] = Creatures;
	Session->bReady[0] = Session->bReady[1] = false;
	Session->bConfirmed[0] = Session->bConfirmed[1] = false;
	SendViews(*Session);
	return true;
}

EPTTradeCheck PTTrade::ExecuteCreatures(TArray<FPTCreatureInstance>& TeamA, TArray<FPTCreatureInstance>& DepotA, const TArray<FGuid>& GiveA,
	const FGuid& ActiveA, TArray<FPTCreatureInstance>& TeamB, TArray<FPTCreatureInstance>& DepotB, const TArray<FGuid>& GiveB, const FGuid& ActiveB,
	int32 TeamMax, int32 DepotMax)
{
	TArray<FPTCreatureInstance> NewTeam[2] = { TeamA, TeamB };
	TArray<FPTCreatureInstance> NewDepot[2] = { DepotA, DepotB };
	const TArray<FGuid>* Give[2] = { &GiveA, &GiveB };
	const FGuid Active[2] = { ActiveA, ActiveB };
	TArray<FPTCreatureInstance> Moving[2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		TSet<FGuid> Seen;
		for (const FGuid& Id : *Give[Side])
		{
			bool bAlready = false;
			Seen.Add(Id, &bAlready);
			const int32 InTeam = NewTeam[Side].IndexOfByPredicate([&Id](const FPTCreatureInstance& Record) { return Record.InstanceId == Id; });
			const int32 InDepot = NewDepot[Side].IndexOfByPredicate([&Id](const FPTCreatureInstance& Record) { return Record.InstanceId == Id; });
			if (bAlready || Id == Active[Side] || (InTeam == INDEX_NONE && InDepot == INDEX_NONE))
			{
				return EPTTradeCheck::BadCreature;
			}
			if (InTeam != INDEX_NONE)
			{
				Moving[Side].Add(NewTeam[Side][InTeam]);
				NewTeam[Side].RemoveAt(InTeam);
			}
			else
			{
				Moving[Side].Add(NewDepot[Side][InDepot]);
				NewDepot[Side].RemoveAt(InDepot);
			}
		}
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// What arrives fills the team first, then the depot.
		for (const FPTCreatureInstance& Record : Moving[1 - Side])
		{
			if (NewTeam[Side].Num() < TeamMax)
			{
				NewTeam[Side].Add(Record);
			}
			else if (NewDepot[Side].Num() < DepotMax)
			{
				NewDepot[Side].Add(Record);
			}
			else
			{
				return Side == 0 ? EPTTradeCheck::NoRoomA : EPTTradeCheck::NoRoomB;
			}
		}
		if (NewTeam[Side].IsEmpty())
		{
			return EPTTradeCheck::LastCreature;
		}
	}
	TeamA = NewTeam[0];
	DepotA = NewDepot[0];
	TeamB = NewTeam[1];
	DepotB = NewDepot[1];
	return EPTTradeCheck::Ok;
}

void UPTTradeSubsystem::SetReady(APTPlayerController& Player, bool bReady)
{
	int32 Side = 0;
	if (FSession* Session = FindSession(Player, Side))
	{
		Session->bReady[Side] = bReady;
		Session->bConfirmed[0] = Session->bConfirmed[1] = false;
		SendViews(*Session);
	}
}

void UPTTradeSubsystem::Confirm(APTPlayerController& Player)
{
	int32 Side = 0;
	FSession* Session = FindSession(Player, Side);
	if (!Session || !Session->bReady[0] || !Session->bReady[1])
	{
		return;
	}
	Session->bConfirmed[Side] = true;
	if (Session->bConfirmed[0] && Session->bConfirmed[1])
	{
		Execute(static_cast<int32>(Session - Sessions.GetData()));
		return;
	}
	SendViews(*Session);
}

void UPTTradeSubsystem::Cancel(APTPlayerController& Player)
{
	int32 Side = 0;
	if (FSession* Session = FindSession(Player, Side))
	{
		End(static_cast<int32>(Session - Sessions.GetData()), EPTTradeNotice::Cancelled, PTTradePrivate::NameOf(&Player));
	}
	Invites.Remove(&Player);
}

void UPTTradeSubsystem::SendViews(const FSession& Session) const
{
	for (int32 Side = 0; Side < 2; ++Side)
	{
		APTPlayerController* Player = Session.Side[Side].Get();
		const int32 Other = 1 - Side;
		if (!Player)
		{
			continue;
		}
		FPTTradeView View;
		View.bOpen = true;
		View.Partner = PTTradePrivate::NameOf(Session.Side[Other].Get());
		View.Mine = Session.Offer[Side];
		View.MyMoney = Session.Money[Side];
		for (FPTTradeLine Line : Session.Offer[Other])
		{
			Line.InstanceId.Invalidate(); // the other side's stacks are none of this player's business
			View.Theirs.Add(Line);
		}
		View.TheirMoney = Session.Money[Other];
		// The creatures as each side's records say (the other side's ids stay hidden).
		for (int32 Giver = 0; Giver < 2; ++Giver)
		{
			const APTPlayerState* Owner = Session.Side[Giver].IsValid() ? Session.Side[Giver]->GetPlayerState<APTPlayerState>() : nullptr;
			for (const FGuid& Id : Session.Creatures[Giver])
			{
				const FPTCreatureInstance* Record = nullptr;
				for (const UPTCreatureTeamComponent* List : { Owner ? Owner->GetCreatureTeam() : nullptr, Owner ? Owner->GetCreatureDepot() : nullptr })
				{
					Record = Record ? Record : List ? List->FindRecord(Id) : nullptr;
				}
				if (!Record)
				{
					continue;
				}
				FPTTradeCreature Shown;
				Shown.InstanceId = Giver == Side ? Id : FGuid();
				Shown.SpeciesId = Record->SpeciesId;
				Shown.Nickname = Record->Nickname;
				Shown.bShiny = Record->bShiny;
				(Giver == Side ? View.MyCreatures : View.TheirCreatures).Add(Shown);
			}
		}
		View.bMineReady = Session.bReady[Side];
		View.bTheirsReady = Session.bReady[Other];
		View.bMineConfirmed = Session.bConfirmed[Side];
		View.bTheirsConfirmed = Session.bConfirmed[Other];
		Player->ClientTradeView(View);
	}
}

void UPTTradeSubsystem::End(int32 SessionIndex, EPTTradeNotice Notice, const FString& ByName)
{
	if (!Sessions.IsValidIndex(SessionIndex))
	{
		return;
	}
	const FSession Session = Sessions[SessionIndex];
	Sessions.RemoveAt(SessionIndex);
	for (const TWeakObjectPtr<APTPlayerController>& Side : Session.Side)
	{
		if (APTPlayerController* Player = Side.Get())
		{
			Player->ClientTradeView(FPTTradeView());
			Player->ClientTradeNotice(static_cast<uint8>(Notice), ByName);
		}
	}
}

void UPTTradeSubsystem::Execute(int32 SessionIndex)
{
	FSession& Session = Sessions[SessionIndex];
	APTPlayerController* A = Session.Side[0].Get();
	APTPlayerController* B = Session.Side[1].Get();
	APTPlayerState* StateA = A ? A->GetPlayerState<APTPlayerState>() : nullptr;
	APTPlayerState* StateB = B ? B->GetPlayerState<APTPlayerState>() : nullptr;
	UPTInventoryComponent* BagA = StateA ? StateA->GetInventory() : nullptr;
	UPTInventoryComponent* BagB = StateB ? StateB->GetInventory() : nullptr;
	UPTWalletComponent* WalletA = StateA ? StateA->GetWallet() : nullptr;
	UPTWalletComponent* WalletB = StateB ? StateB->GetWallet() : nullptr;
	if (!BagA || !BagB || !WalletA || !WalletB || !AreNear(*A, *B))
	{
		End(SessionIndex, EPTTradeNotice::Failed, FString());
		return;
	}
	TArray<FPTItemInstance> ItemsA = BagA->GetItems();
	TArray<FPTItemInstance> ItemsB = BagB->GetItems();
	int64 MoneyA = WalletA->GetBalance();
	int64 MoneyB = WalletB->GetBalance();
	const EPTTradeCheck Check = PTTrade::Execute(ItemsA, MoneyA, Session.Offer[0], Session.Money[0], BagA->MakeRules(),
		ItemsB, MoneyB, Session.Offer[1], Session.Money[1], BagB->MakeRules());
	// The creatures on copies too: nothing changes unless both the items and the creatures can move.
	UPTCreatureTeamComponent* Lists[2][2] = { { StateA->GetCreatureTeam(), StateA->GetCreatureDepot() }, { StateB->GetCreatureTeam(), StateB->GetCreatureDepot() } };
	TArray<FPTCreatureInstance> Records[2][2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		for (int32 List = 0; List < 2; ++List)
		{
			Records[Side][List] = Lists[Side][List] ? Lists[Side][List]->GetRecords() : TArray<FPTCreatureInstance>();
		}
	}
	const bool bCreatures = !Session.Creatures[0].IsEmpty() || !Session.Creatures[1].IsEmpty();
	const EPTTradeCheck CreatureCheck = !bCreatures ? EPTTradeCheck::Ok : (!Lists[0][0] || !Lists[0][1] || !Lists[1][0] || !Lists[1][1]) ? EPTTradeCheck::BadCreature
		: PTTrade::ExecuteCreatures(Records[0][0], Records[0][1], Session.Creatures[0], StateA->GetActiveInstanceId(),
			Records[1][0], Records[1][1], Session.Creatures[1], StateB->GetActiveInstanceId(), Lists[0][0]->GetCapacity(), Lists[0][1]->GetCapacity());
	if (Check != EPTTradeCheck::Ok || CreatureCheck != EPTTradeCheck::Ok)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("Trade: %s and %s did not happen (items %d, creatures %d)"), *PTTradePrivate::NameOf(A), *PTTradePrivate::NameOf(B),
			static_cast<int32>(Check), static_cast<int32>(CreatureCheck));
		End(SessionIndex, EPTTradeNotice::Failed, FString());
		return;
	}
	// Both sides at once (one server frame): the items as computed, then the money moved by its difference.
	BagA->ReplaceItems(ItemsA);
	BagB->ReplaceItems(ItemsB);
	if (bCreatures)
	{
		// Every record leaves first, then arrives where the rule put it: a record is never in two lists at once.
		for (int32 Side = 0; Side < 2; ++Side)
		{
			for (int32 List = 0; List < 2; ++List)
			{
				for (const FPTCreatureInstance& Old : Lists[Side][List]->GetRecords())
				{
					if (!Records[Side][List].ContainsByPredicate([&Old](const FPTCreatureInstance& Kept) { return Kept.InstanceId == Old.InstanceId; }))
					{
						Lists[Side][List]->RemoveCreature(Old.InstanceId);
					}
				}
			}
		}
		for (int32 Side = 0; Side < 2; ++Side)
		{
			for (int32 List = 0; List < 2; ++List)
			{
				for (const FPTCreatureInstance& New : Records[Side][List])
				{
					if (!Lists[Side][List]->FindRecord(New.InstanceId))
					{
						Lists[Side][List]->AddCreature(New);
					}
				}
			}
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Trade: %s gave %d creatures, %s gave %d creatures"), *PTTradePrivate::NameOf(A), Session.Creatures[0].Num(),
			*PTTradePrivate::NameOf(B), Session.Creatures[1].Num());
	}
	const int64 NetA = MoneyA - WalletA->GetBalance();
	const int64 NetB = MoneyB - WalletB->GetBalance();
	for (const TPair<UPTWalletComponent*, int64>& Move : { TPair<UPTWalletComponent*, int64>(WalletA, NetA), TPair<UPTWalletComponent*, int64>(WalletB, NetB) })
	{
		if (Move.Value > 0)
		{
			Move.Key->Add(Move.Value, TEXT("trade"));
		}
		else if (Move.Value < 0)
		{
			Move.Key->Spend(-Move.Value, TEXT("trade"));
		}
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Trade: %s gave %d stacks and %lld money, %s gave %d stacks and %lld money"), *PTTradePrivate::NameOf(A),
		Session.Offer[0].Num(), Session.Money[0], *PTTradePrivate::NameOf(B), Session.Offer[1].Num(), Session.Money[1]);
	if (IPTPersistence* Store = IPTPersistence::Find(this))
	{
		Store->SaveSoon(*StateA);
		Store->SaveSoon(*StateB);
	}
	End(SessionIndex, EPTTradeNotice::Done, FString());
}

void UPTTradeSubsystem::Watch()
{
	UWorld* World = GetWorld();
	if (!World || World->GetTimerManager().IsTimerActive(WatchTimer))
	{
		return;
	}
	World->GetTimerManager().SetTimer(WatchTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		// Walking apart or leaving ends a trade; an unanswered invitation is forgotten.
		for (int32 Index = Sessions.Num() - 1; Index >= 0; --Index)
		{
			const APTPlayerController* A = Sessions[Index].Side[0].Get();
			const APTPlayerController* B = Sessions[Index].Side[1].Get();
			if (!A || !B || !AreNear(*A, *B))
			{
				End(Index, EPTTradeNotice::Cancelled, FString());
			}
		}
		const double Now = GetWorld()->GetTimeSeconds();
		for (auto It = Invites.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || !It.Value().Key.IsValid() || Now - It.Value().Value > GetDefault<UPTTradeSettings>()->InviteSeconds)
			{
				It.RemoveCurrent();
			}
		}
		if (Sessions.IsEmpty() && Invites.IsEmpty())
		{
			GetWorld()->GetTimerManager().ClearTimer(WatchTimer);
		}
	}), 0.5f, true);
}
