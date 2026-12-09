// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTWalletComponent.h"
#include "PTGameplay.h"
#include "Net/UnrealNetwork.h"

void FPTItemArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	if (Owner)
	{
		Owner->NotifyInventoryChanged();
	}
}

void FPTItemArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
	if (Owner)
	{
		Owner->NotifyInventoryChanged();
	}
}

void FPTItemArray::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
	if (Owner)
	{
		Owner->NotifyInventoryChanged();
	}
}

void FPTMailArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	if (Owner)
	{
		Owner->NotifyInventoryChanged();
	}
}

void FPTMailArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
	if (Owner)
	{
		Owner->NotifyInventoryChanged();
	}
}

void FPTMailArray::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
	if (Owner)
	{
		Owner->NotifyInventoryChanged();
	}
}

UPTInventoryComponent::UPTInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	Inventory.Owner = this;
	Mails.Owner = this;
}

void UPTInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Private data (CLAUDE.md): only the owning player receives its items.
	DOREPLIFETIME_CONDITION(UPTInventoryComponent, Inventory, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UPTInventoryComponent, BagExtraSlots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UPTInventoryComponent, Mails, COND_OwnerOnly);
}

bool UPTInventoryComponent::IsServer() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

int32 UPTInventoryComponent::GetBagSlots() const
{
	return GetDefault<UPTItemSettings>()->BagBaseSlots + BagExtraSlots;
}

FPTInventoryRules UPTInventoryComponent::MakeRules() const
{
	if (RulesOverride.IsSet())
	{
		return RulesOverride.GetValue();
	}
	FPTInventoryRules Rules;
	Rules.BagSlots = GetBagSlots();
	Rules.DepotSlots = GetDefault<UPTItemSettings>()->DepotSlots;
	Rules.FindItem = [WeakCatalog = TWeakObjectPtr<const UPTItemSubsystem>(UPTItemSubsystem::Get(this))](int32 ItemId)
	{
		const UPTItemSubsystem* Catalog = WeakCatalog.Get();
		return Catalog ? Catalog->FindItem(ItemId) : nullptr;
	};
	return Rules;
}

void UPTInventoryComponent::MarkChanges(const TArray<FPTItemInstance>& Before)
{
	// The operations are pure and may touch several items: compare with what was there and mark exactly what changed.
	bool bChanged = Before.Num() != Inventory.Items.Num();
	for (FPTItemInstance& Item : Inventory.Items)
	{
		const FPTItemInstance* Old = PTInventory::Find(Before, Item.InstanceId);
		if (!Old || Old->Count != Item.Count || !Old->Location.SameContainer(Item.Location) || Old->Location.Slot != Item.Location.Slot)
		{
			Inventory.MarkItemDirty(Item);
			bChanged = true;
		}
	}
	for (const FPTItemInstance& Old : Before)
	{
		if (!PTInventory::Find(Inventory.Items, Old.InstanceId))
		{
			Inventory.MarkArrayDirty();
			bChanged = true;
			break;
		}
	}
	if (bChanged)
	{
		OnInventoryChanged.Broadcast();
	}
}

int32 UPTInventoryComponent::AddToBag(int32 ItemId, int32 Count)
{
	if (!ensureMsgf(IsServer(), TEXT("AddToBag is server only")))
	{
		return 0;
	}
	const FPTInventoryRules Rules = MakeRules();
	const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(ItemId) : nullptr;
	if (!Def || Count <= 0)
	{
		return 0;
	}
	return Apply([&](TArray<FPTItemInstance>& Items) { return PTInventory::AddToBag(Items, ItemId, Count, Def->Binding, Rules); });
}

EPTItemResult UPTInventoryComponent::MoveItem(const FGuid& InstanceId, const FPTItemLocation& Destination, int32 Count)
{
	if (!ensureMsgf(IsServer(), TEXT("MoveItem is server only")))
	{
		return EPTItemResult::NotAccessible;
	}
	const FPTInventoryRules Rules = MakeRules();
	return Apply([&](TArray<FPTItemInstance>& Items) { return PTInventory::Move(Items, InstanceId, Destination, Count, Rules); });
}

EPTItemResult UPTInventoryComponent::RemoveItem(const FGuid& InstanceId, int32 Count)
{
	if (!ensureMsgf(IsServer(), TEXT("RemoveItem is server only")))
	{
		return EPTItemResult::NotAccessible;
	}
	const FPTInventoryRules Rules = MakeRules();
	return Apply([&](TArray<FPTItemInstance>& Items) { return PTInventory::Remove(Items, InstanceId, Count, Rules); });
}

int32 UPTInventoryComponent::CountCarried(int32 ItemId) const
{
	int32 Total = 0;
	for (const FPTItemInstance& Item : Inventory.Items)
	{
		if (Item.ItemId == ItemId && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
		{
			Total += Item.Count;
		}
	}
	return Total;
}

EPTItemResult UPTInventoryComponent::RemoveCarried(int32 ItemId, int32 Count)
{
	if (!ensureMsgf(IsServer(), TEXT("RemoveCarried is server only")))
	{
		return EPTItemResult::NotAccessible;
	}
	if (Count <= 0 || CountCarried(ItemId) < Count)
	{
		return EPTItemResult::InvalidCount;
	}
	const FPTInventoryRules Rules = MakeRules();
	return Apply([&](TArray<FPTItemInstance>& Items)
	{
		TArray<FPTItemInstance> Working = Items;
		int32 Left = Count;
		TArray<TPair<FGuid, int32>> Stacks;
		for (const FPTItemInstance& Item : Working)
		{
			if (Item.ItemId == ItemId && (Item.Location.Kind == EPTContainerKind::Bag || Item.Location.Kind == EPTContainerKind::Backpack))
			{
				Stacks.Emplace(Item.InstanceId, Item.Count);
			}
		}
		for (const TPair<FGuid, int32>& Stack : Stacks)
		{
			const int32 Take = FMath::Min(Left, Stack.Value);
			if (Take > 0 && PTInventory::Remove(Working, Stack.Key, Take, Rules) != EPTItemResult::Ok)
			{
				return EPTItemResult::InvalidCount;
			}
			Left -= Take;
			if (Left == 0)
			{
				Items = MoveTemp(Working);
				return EPTItemResult::Ok;
			}
		}
		return EPTItemResult::InvalidCount;
	});
}

const FPTMailMessage* UPTInventoryComponent::FindMail(const FGuid& MailId) const
{
	return MailId.IsValid() ? Mails.Items.FindByPredicate([&MailId](const FPTMailMessage& Mail) { return Mail.MailId == MailId; }) : nullptr;
}

int32 UPTInventoryComponent::GrantItem(int32 ItemId, int32 Count, FName Reason, int32* OutMailed)
{
	const FPTInventoryRules Rules = MakeRules();
	const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(ItemId) : nullptr;
	if (!Def)
	{
		if (OutMailed)
		{
			*OutMailed = 0;
		}
		return 0;
	}
	return GrantItemBound(ItemId, Count, Def->Binding, Reason, OutMailed);
}

EPTItemResult UPTInventoryComponent::BindItem(const FGuid& InstanceId, EPTBinding NewBinding)
{
	if (!ensureMsgf(IsServer(), TEXT("BindItem is server only")))
	{
		return EPTItemResult::NotAccessible;
	}
	const TArray<FPTItemInstance> Before = Inventory.Items;
	const EPTItemResult Result = PTInventory::Bind(Inventory.Items, InstanceId, NewBinding);
	if (Result == EPTItemResult::Ok)
	{
		// MarkChanges compares counts and places; a binding change is marked here.
		if (FPTItemInstance* Item = Inventory.Items.FindByPredicate([&InstanceId](const FPTItemInstance& Other) { return Other.InstanceId == InstanceId; }))
		{
			Inventory.MarkItemDirty(*Item);
		}
		OnInventoryChanged.Broadcast();
	}
	return Result;
}

int32 UPTInventoryComponent::GrantItemBound(int32 ItemId, int32 Count, EPTBinding Binding, FName Reason, int32* OutMailed)
{
	if (OutMailed)
	{
		*OutMailed = 0;
	}
	if (!ensureMsgf(IsServer(), TEXT("GrantItem is server only")))
	{
		return 0;
	}
	const FPTInventoryRules Rules = MakeRules();
	const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(ItemId) : nullptr;
	// A grant may bind tighter than the definition, never looser.
	if (Count <= 0 || !Def || !PTItems::CanRebind(Def->Binding, Binding))
	{
		return 0;
	}
	const int32 Placed = Apply([&](TArray<FPTItemInstance>& Items) { return PTInventory::AddToBag(Items, ItemId, Count, Binding, Rules); });
	if (Placed < Count)
	{
		// F4: the bag is full, so the rest waits in the mail, with the same binding. Nothing is dropped.
		const FGuid MailId = SendSystemMail(TEXT("Overflow"), { FPTItemGrant(ItemId, Count - Placed) }, 0, Binding);
		if (OutMailed && MailId.IsValid())
		{
			*OutMailed = Count - Placed;
		}
	}
	UE_LOG(LogPTGameplay, Log, TEXT("%s: granted item %d x%d (%s): %d in the bag, %d to the mail"), *GetNameSafe(GetOwner()), ItemId, Count,
		*Reason.ToString(), Placed, Count - Placed);
	return Placed;
}

FGuid UPTInventoryComponent::SendSystemMail(FName Subject, const TArray<FPTItemGrant>& Grants, int64 Money, TOptional<EPTBinding> Binding)
{
	if (!ensureMsgf(IsServer(), TEXT("SendSystemMail is server only")))
	{
		return FGuid();
	}
	const FPTInventoryRules Rules = MakeRules();
	const FGuid MailId = FGuid::NewGuid();
	const FPTItemLocation InMail(EPTContainerKind::Mail, INDEX_NONE, MailId);
	const int32 Units = Apply([&](TArray<FPTItemInstance>& Items)
	{
		int32 Total = 0;
		for (const FPTItemGrant& Grant : Grants)
		{
			const FPTItemDefinition* Def = Rules.FindItem ? Rules.FindItem(Grant.ItemId) : nullptr;
			// The definition's binding, or the stricter one asked for.
			const EPTBinding Use = Def && Binding.IsSet() && PTItems::CanRebind(Def->Binding, Binding.GetValue()) ? Binding.GetValue() : (Def ? Def->Binding : EPTBinding::Free);
			Total += Def ? PTInventory::AddToContainer(Items, Grant.ItemId, Grant.Count, Use, InMail, Rules) : 0;
		}
		return Total;
	});
	if (Units <= 0 && Money <= 0)
	{
		return FGuid(); // nothing valid to send
	}
	FPTMailMessage& Mail = Mails.Items.AddDefaulted_GetRef();
	Mail.MailId = MailId;
	Mail.Subject = Subject;
	Mail.Money = FMath::Max<int64>(Money, 0);
	Mail.SentAt = FDateTime::UtcNow();
	Mails.MarkItemDirty(Mail);
	UE_LOG(LogPTGameplay, Log, TEXT("%s: system mail %s (%s): %d item units, %lld money"), *GetNameSafe(GetOwner()),
		*MailId.ToString(EGuidFormats::Short), *Subject.ToString(), Units, Mail.Money);
	OnInventoryChanged.Broadcast();
	return MailId;
}

EPTItemResult UPTInventoryComponent::ClaimMail(const FGuid& MailId, UPTWalletComponent* Wallet)
{
	if (!ensureMsgf(IsServer(), TEXT("ClaimMail is server only")))
	{
		return EPTItemResult::NotAccessible;
	}
	const int32 MailIndex = Mails.Items.IndexOfByPredicate([&MailId](const FPTMailMessage& Mail) { return Mail.MailId == MailId; });
	if (!MailId.IsValid() || MailIndex == INDEX_NONE)
	{
		return EPTItemResult::NoSuchContainer;
	}
	// The money: all of it or none (a wallet at its cap leaves it in the mail).
	if (Mails.Items[MailIndex].Money > 0 && Wallet && Wallet->Add(Mails.Items[MailIndex].Money, TEXT("system mail")))
	{
		Mails.Items[MailIndex].Money = 0;
		Mails.MarkItemDirty(Mails.Items[MailIndex]);
	}
	// The items: as many as fit; the rest stays in the mail.
	const FPTInventoryRules Rules = MakeRules();
	const FPTItemLocation InMail(EPTContainerKind::Mail, INDEX_NONE, MailId);
	const int32 Left = Apply([&](TArray<FPTItemInstance>& Items)
	{
		TArray<FGuid> Ids;
		for (const FPTItemInstance& Item : Items)
		{
			if (Item.Location.SameContainer(InMail))
			{
				Ids.Add(Item.InstanceId);
			}
		}
		for (const FGuid& Id : Ids)
		{
			PTInventory::MoveToBag(Items, Id, Rules);
		}
		return PTInventory::CountIn(Items, InMail);
	});
	if (Left > 0 || Mails.Items[MailIndex].Money > 0)
	{
		OnInventoryChanged.Broadcast();
		return EPTItemResult::ContainerFull;
	}
	Mails.Items.RemoveAt(MailIndex);
	Mails.MarkArrayDirty();
	OnInventoryChanged.Broadcast();
	return EPTItemResult::Ok;
}

void UPTInventoryComponent::RestoreItems(const TArray<FPTItemInstance>& Stored)
{
	if (!ensureMsgf(IsServer(), TEXT("RestoreItems is server only")))
	{
		return;
	}
	Inventory.Items.Reset();
	for (const FPTItemInstance& Item : Stored)
	{
		if (Item.IsValid() && !PTInventory::Find(Inventory.Items, Item.InstanceId))
		{
			// A fresh entry: the replication ids of the stored copy mean nothing here.
			FPTItemInstance& Added = Inventory.Items.AddDefaulted_GetRef();
			Added.InstanceId = Item.InstanceId;
			Added.ItemId = Item.ItemId;
			Added.Count = Item.Count;
			Added.Binding = Item.Binding;
			Added.Location = Item.Location;
		}
	}
	Inventory.MarkArrayDirty();
	OnInventoryChanged.Broadcast();
}

void UPTInventoryComponent::RestoreMails(const TArray<FPTMailMessage>& Stored)
{
	if (!ensureMsgf(IsServer(), TEXT("RestoreMails is server only")))
	{
		return;
	}
	Mails.Items.Reset();
	for (const FPTMailMessage& Mail : Stored)
	{
		if (Mail.MailId.IsValid() && !FindMail(Mail.MailId))
		{
			FPTMailMessage& Added = Mails.Items.AddDefaulted_GetRef();
			Added.MailId = Mail.MailId;
			Added.Subject = Mail.Subject;
			Added.Money = Mail.Money;
			Added.SentAt = Mail.SentAt;
		}
	}
	Mails.MarkArrayDirty();
	OnInventoryChanged.Broadcast();
}

void UPTInventoryComponent::ClearAll()
{
	if (!ensureMsgf(IsServer(), TEXT("ClearAll is server only")))
	{
		return;
	}
	Inventory.Items.Reset();
	Inventory.MarkArrayDirty();
	Mails.Items.Reset();
	Mails.MarkArrayDirty();
	OnInventoryChanged.Broadcast();
}

void UPTInventoryComponent::ReplaceItems(const TArray<FPTItemInstance>& NewItems)
{
	Apply([&NewItems](TArray<FPTItemInstance>& Items)
	{
		Items = NewItems;
		return true;
	});
}
