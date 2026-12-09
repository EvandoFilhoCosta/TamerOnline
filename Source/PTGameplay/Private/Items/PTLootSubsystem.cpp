// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTLootSubsystem.h"
#include "Creatures/PTCreatureVariants.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTKillCredit.h"
#include "Creatures/PTCreatureSettings.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTWalletComponent.h"
#include "PTGameplay.h"
#include "Systems/PTRandomSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

FPTLootResult PTLoot::Roll(TConstArrayView<FPTDropEntry> Entries, bool bLeader,
	TFunctionRef<bool(const FPTDropEntry&)> RollChance, TFunctionRef<int32(const FPTDropEntry&)> RollCount, bool bMiniBoss)
{
	FPTLootResult Result;
	for (const FPTDropEntry& Entry : Entries)
	{
		if ((Entry.bLeaderOnly && !bLeader) || (Entry.bMiniBossOnly && !bMiniBoss) || !RollChance(Entry))
		{
			continue;
		}
		const int32 Count = FMath::Max(RollCount(Entry), 0);
		if (Count <= 0)
		{
			continue;
		}
		if (Entry.IsMoney())
		{
			Result.Money += Count;
			continue;
		}
		FPTItemGrant* Existing = Result.Items.FindByPredicate([&Entry](const FPTItemGrant& Grant) { return Grant.ItemId == Entry.ItemId; });
		if (Existing)
		{
			Existing->Count += Count;
		}
		else
		{
			Result.Items.Emplace(Entry.ItemId, Count);
		}
	}
	return Result;
}

UPTLootSubsystem* UPTLootSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTLootSubsystem>() : nullptr;
}

bool UPTLootSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTLootSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DefeatedHandle = Events->OnDefeated().AddUObject(this, &ThisClass::HandleDefeated);
	}
}

void UPTLootSubsystem::Deinitialize()
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDefeated().Remove(DefeatedHandle);
	}
	LastLoot.Reset();
	BodyLoot.Reset();
	Super::Deinitialize();
}

const FPTLootResult* UPTLootSubsystem::GetLastLoot(const APlayerState* Owner) const
{
	return Owner ? LastLoot.Find(Owner) : nullptr;
}

void UPTLootSubsystem::HandleDefeated(const FPTDefeatedEvent& Event)
{
	// A wild creature only: a partner's faint and a trainer's death drop nothing.
	APTCreatureCharacter* Victim = Cast<APTCreatureCharacter>(Event.Victim.Get());
	UPTKillCreditSubsystem* Credit = UPTKillCreditSubsystem::Get(this);
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	if (!Victim || Victim->IsPartner() || !Credit || !Random || !Catalog)
	{
		return;
	}
	if (PTCreatureVariants::IsTrainerTeam(Victim->GetVariant()))
	{
		Credit->Forget(Victim);
		Victim->SetBodyState(nullptr, static_cast<float>(GetWorld()->GetTimeSeconds()), false); // a trainer's creature: nothing on it
		return;
	}
	// The owner of the defeat (F10). No ledger = nobody's (world damage), or already looted (the ledger is dropped below).
	APTPlayerState* Owner = Cast<APTPlayerState>(Credit->GetOwner(Victim));
	Credit->Forget(Victim);
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	if (!Owner)
	{
		Victim->SetBodyState(nullptr, Now, false); // nobody's: no loot, and anyone may throw a ball at it
		return;
	}
	const float OpenTime = Now + GetDefault<UPTCreatureSettings>()->BodyOwnerSeconds;
	const TArray<FPTDropEntry> Entries = Catalog->FindDrops(Victim->GetSpeciesId());
	const FString Subject = FString::Printf(TEXT("%s, %s (species %d)"), *Owner->GetPlayerName(), *Victim->GetName(), Victim->GetSpeciesId());
	FPTLootResult Loot = PTLoot::Roll(Entries, PTCreatureVariants::HasBonusDrops(Victim->GetVariant()),
		[Random, &Subject](const FPTDropEntry& Entry)
		{
			return Random->RollChance(Entry.IsMoney() ? TEXT("Drop.Money") : TEXT("Drop.Item"), Entry.Chance, FString::Printf(TEXT("%s, item %d"), *Subject, Entry.ItemId));
		},
		[Random, &Subject](const FPTDropEntry& Entry)
		{
			return Random->RollRange(TEXT("Drop.Count"), Entry.Min, Entry.Max, FString::Printf(TEXT("%s, item %d"), *Subject, Entry.ItemId));
		},
		PTCreatureVariants::HasBossDrops(Victim->GetVariant()));
	Loot.SpeciesId = Victim->GetSpeciesId();

	if (!GetDefault<UPTItemSettings>()->bLootOnBody)
	{
		// The fallback: straight to the owner of the defeat.
		Victim->SetBodyState(Owner, OpenTime, false);
		Grant(*Owner, MoveTemp(Loot), Victim);
		return;
	}
	// The book: the drops wait on the body. Nobody is told what they are until somebody takes them.
	const bool bAnything = Loot.Items.Num() > 0 || Loot.Money > 0;
	UE_LOG(LogPTGameplay, Log, TEXT("Loot: %s owns the defeat of %s: %d item kinds and %lld money wait on the body"), *Owner->GetPlayerName(),
		*Victim->GetName(), Loot.Items.Num(), Loot.Money);
	for (auto It = BodyLoot.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent(); // a body that went away with its loot
		}
	}
	if (bAnything)
	{
		BodyLoot.Add(Victim, MoveTemp(Loot));
	}
	Victim->SetBodyState(Owner, OpenTime, bAnything);
}

bool UPTLootSubsystem::TakeLoot(APTCreatureCharacter& Body, APTPlayerState& Looter)
{
	FPTLootResult Loot;
	if (!BodyLoot.RemoveAndCopyValue(&Body, Loot))
	{
		return false;
	}
	Body.SetBodyLootTaken();
	Grant(Looter, MoveTemp(Loot), &Body);
	return true;
}

void PTLoot::Split(const FPTLootResult& Waiting, TConstArrayView<int32> ItemIds, bool bMoney, bool bAll, FPTLootResult& OutTaken, FPTLootResult& OutLeft)
{
	OutTaken = FPTLootResult();
	OutLeft = FPTLootResult();
	OutTaken.SpeciesId = OutLeft.SpeciesId = Waiting.SpeciesId;
	for (const FPTItemGrant& Line : Waiting.Items)
	{
		(bAll || ItemIds.Contains(Line.ItemId) ? OutTaken : OutLeft).Items.Add(Line);
	}
	(bAll || bMoney ? OutTaken : OutLeft).Money = Waiting.Money;
}

bool UPTLootSubsystem::DropLoot(const AActor& Body)
{
	const FPTLootResult* Waiting = BodyLoot.Find(&Body);
	if (!Waiting)
	{
		return false;
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Loot: what waited on %s was given up for a ball (%d item kinds, %lld money)"), *Body.GetName(), Waiting->Items.Num(), Waiting->Money);
	BodyLoot.Remove(&Body);
	return true;
}

bool UPTLootSubsystem::OfferLoot(APTCreatureCharacter& Body, APTPlayerState& Looter)
{
	const FPTLootResult* Waiting = BodyLoot.Find(&Body);
	APTPlayerController* Controller = Cast<APTPlayerController>(Looter.GetOwningController());
	if (!Waiting || !Controller)
	{
		return false;
	}
	Controller->ClientLootOffered(&Body, Waiting->Items, Waiting->Money);
	return true;
}

bool UPTLootSubsystem::TakeLoot(APTCreatureCharacter& Body, APTPlayerState& Looter, TConstArrayView<int32> ItemIds, bool bMoney, bool bAll)
{
	const FPTLootResult* Waiting = BodyLoot.Find(&Body);
	if (!Waiting)
	{
		return false;
	}
	FPTLootResult Taken;
	FPTLootResult Left;
	PTLoot::Split(*Waiting, ItemIds, bMoney, bAll, Taken, Left);
	if (PTLoot::IsEmpty(Left))
	{
		BodyLoot.Remove(&Body);
		Body.SetBodyLootTaken();
	}
	else
	{
		BodyLoot.Add(&Body, Left);
	}
	if (!PTLoot::IsEmpty(Taken))
	{
		Grant(Looter, MoveTemp(Taken), &Body);
	}
	// What is left, to the one who took: its window shows it, or closes on an empty list.
	if (APTPlayerController* Controller = Cast<APTPlayerController>(Looter.GetOwningController()))
	{
		Controller->ClientLootOffered(&Body, Left.Items, Left.Money);
	}
	return true;
}

void UPTLootSubsystem::Grant(APTPlayerState& Looter, FPTLootResult Loot, AActor* Body)
{
	APTPlayerState* Owner = &Looter;
	const AActor* Victim = Body;
	// Items: the bag, or the mail when it doesn't fit (F4). Money: straight to the wallet, no coin item.
	if (UPTInventoryComponent* Inventory = Owner->GetInventory())
	{
		for (const FPTItemGrant& Grant : Loot.Items)
		{
			int32 Mailed = 0;
			Inventory->GrantItem(Grant.ItemId, Grant.Count, TEXT("loot"), &Mailed);
			Loot.MailedUnits += Mailed;
		}
	}
	if (UPTWalletComponent* Wallet = Loot.Money > 0 ? Owner->GetWallet() : nullptr)
	{
		if (!Wallet->Add(Loot.Money, TEXT("loot")))
		{
			Loot.Money = 0; // a wallet at its cap: said as it is
		}
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Loot: %s took the loot of %s: %d item kinds, %lld money, %d units mailed"), *Owner->GetPlayerName(),
		*GetNameSafe(Victim), Loot.Items.Num(), Loot.Money, Loot.MailedUnits);
	LastLoot.Add(Owner, Loot);
	if (APTPlayerController* Controller = Cast<APTPlayerController>(Owner->GetOwningController()))
	{
		Controller->ClientLootReceived(Loot.Items, Loot.Money, Loot.MailedUnits);
	}
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		FPTLootedEvent Looted;
		Looted.Looter = Owner->GetPawn();
		Looted.Source = Body;
		Events->Publish(Looted);
	}
}
