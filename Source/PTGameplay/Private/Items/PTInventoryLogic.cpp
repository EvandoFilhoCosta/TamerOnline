// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTInventoryLogic.h"

#define LOCTEXT_NAMESPACE "PTItems"

const TCHAR* PTItems::LexToString(EPTItemResult Result)
{
	switch (Result)
	{
	case EPTItemResult::Ok: return TEXT("ok");
	case EPTItemResult::UnknownItem: return TEXT("unknown item");
	case EPTItemResult::NoSuchInstance: return TEXT("no such item instance");
	case EPTItemResult::InvalidCount: return TEXT("invalid count");
	case EPTItemResult::NoSuchContainer: return TEXT("no such container");
	case EPTItemResult::ContainerFull: return TEXT("the container is full");
	case EPTItemResult::SlotOutOfRange: return TEXT("slot out of range");
	case EPTItemResult::SlotOccupied: return TEXT("the slot is occupied");
	case EPTItemResult::NestingNotAllowed: return TEXT("a backpack can't go into a backpack");
	case EPTItemResult::BackpackNotEmpty: return TEXT("the backpack is not empty");
	case EPTItemResult::NotAccessible: return TEXT("the container is not accessible");
	case EPTItemResult::NothingToDo: return TEXT("nothing to do");
	case EPTItemResult::SentToMail: return TEXT("sent to the mail");
	case EPTItemResult::BindingForbids: return TEXT("the item's binding forbids it");
	case EPTItemResult::NotUsable: return TEXT("the item has no use");
	case EPTItemResult::NoTarget: return TEXT("no conscious creature out");
	case EPTItemResult::NoEffect: return TEXT("it would have no effect");
	case EPTItemResult::OnCooldown: return TEXT("item use on cooldown");
	}
	return TEXT("?");
}

namespace PTItemsPrivate
{
	/** How strict a binding is: Free 0, Account 1, Character 2. */
	int32 Strictness(EPTBinding Binding)
	{
		return Binding == EPTBinding::Free ? 0 : Binding == EPTBinding::Account ? 1 : 2;
	}
}

bool PTItems::CanTransfer(EPTBinding Binding, EPTItemRecipient Recipient)
{
	switch (Recipient)
	{
	case EPTItemRecipient::SameCharacter: return true;
	case EPTItemRecipient::SameAccount: return Binding != EPTBinding::Character;
	case EPTItemRecipient::OtherAccount: return Binding == EPTBinding::Free;
	}
	return false;
}

bool PTItems::CanDiscard(const FPTItemDefinition& Definition)
{
	return Definition.Category != EPTItemCategory::KeyItem;
}

bool PTItems::CanRebind(EPTBinding From, EPTBinding To)
{
	return PTItemsPrivate::Strictness(To) >= PTItemsPrivate::Strictness(From);
}

FString FPTItemInstance::Describe() const
{
	return FString::Printf(TEXT("item %d x%d [%s] in %s%s slot %d"), ItemId, Count, *InstanceId.ToString(EGuidFormats::Short),
		*StaticEnum<EPTContainerKind>()->GetNameStringByValue(static_cast<int64>(Location.Kind)),
		Location.ParentId.IsValid() ? *FString::Printf(TEXT(" %s"), *Location.ParentId.ToString(EGuidFormats::Short)) : TEXT(""), Location.Slot);
}

namespace PTInventoryPrivate
{
	const FPTItemDefinition* Definition(const FPTInventoryRules& Rules, int32 ItemId)
	{
		return Rules.FindItem ? Rules.FindItem(ItemId) : nullptr;
	}

	bool HasSlots(EPTContainerKind Kind)
	{
		return Kind != EPTContainerKind::Mail;
	}

	/** The first free slot of a container, or INDEX_NONE. */
	int32 FirstFreeSlot(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Container, int32 Capacity)
	{
		TBitArray<> Used(false, Capacity);
		for (const FPTItemInstance& Item : Items)
		{
			if (Item.Location.SameContainer(Container) && Item.Location.Slot >= 0 && Item.Location.Slot < Capacity)
			{
				Used[Item.Location.Slot] = true;
			}
		}
		const int32 Free = Used.Find(false);
		return Free;
	}

	FPTItemInstance* FindMutable(TArray<FPTItemInstance>& Items, const FGuid& InstanceId)
	{
		return Items.FindByPredicate([&InstanceId](const FPTItemInstance& Item) { return Item.InstanceId == InstanceId; });
	}

	FPTItemInstance* FindAtMutable(TArray<FPTItemInstance>& Items, const FPTItemLocation& Location)
	{
		return Items.FindByPredicate([&Location](const FPTItemInstance& Item) { return Item.Location.SameContainer(Location) && Item.Location.Slot == Location.Slot; });
	}

	/** May an item of this definition be put into Container at all (the nesting rule)? */
	EPTItemResult CheckContainerFor(const TArray<FPTItemInstance>& Items, const FPTItemDefinition& Def, const FPTItemLocation& Container, const FPTInventoryRules& Rules)
	{
		if (PTInventory::GetCapacity(Items, Container, Rules) <= 0)
		{
			return EPTItemResult::NoSuchContainer;
		}
		// One level only: a backpack never goes into a backpack, so there can be no cycle either.
		return Container.Kind == EPTContainerKind::Backpack && Def.Category == EPTItemCategory::Backpack ? EPTItemResult::NestingNotAllowed : EPTItemResult::Ok;
	}
}

int32 PTInventory::GetCapacity(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Container, const FPTInventoryRules& Rules)
{
	switch (Container.Kind)
	{
	case EPTContainerKind::Bag: return Rules.BagSlots;
	case EPTContainerKind::Depot: return Rules.DepotSlots;
	case EPTContainerKind::Mail: return Container.ParentId.IsValid() ? MAX_int32 : 0;
	case EPTContainerKind::Backpack:
	{
		// A backpack holds items only while it lies in the bag.
		const FPTItemInstance* Backpack = Find(Items, Container.ParentId);
		const FPTItemDefinition* Def = Backpack && Backpack->Location.Kind == EPTContainerKind::Bag ? PTInventoryPrivate::Definition(Rules, Backpack->ItemId) : nullptr;
		return Def && Def->IsBackpack() ? Def->BackpackSlots : 0;
	}
	}
	return 0;
}

const FPTItemInstance* PTInventory::Find(const TArray<FPTItemInstance>& Items, const FGuid& InstanceId)
{
	return InstanceId.IsValid() ? Items.FindByPredicate([&InstanceId](const FPTItemInstance& Item) { return Item.InstanceId == InstanceId; }) : nullptr;
}

const FPTItemInstance* PTInventory::FindAt(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Location)
{
	return Items.FindByPredicate([&Location](const FPTItemInstance& Item) { return Item.Location.SameContainer(Location) && Item.Location.Slot == Location.Slot; });
}

int32 PTInventory::CountOf(const TArray<FPTItemInstance>& Items, int32 ItemId)
{
	int32 Total = 0;
	for (const FPTItemInstance& Item : Items)
	{
		Total += Item.ItemId == ItemId ? Item.Count : 0;
	}
	return Total;
}

int32 PTInventory::CountIn(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Container)
{
	int32 Total = 0;
	for (const FPTItemInstance& Item : Items)
	{
		Total += Item.Location.SameContainer(Container) ? 1 : 0;
	}
	return Total;
}

int32 PTInventory::RoomFor(const TArray<FPTItemInstance>& Items, int32 ItemId, EPTBinding Binding, const FPTItemLocation& Container, const FPTInventoryRules& Rules)
{
	const FPTItemDefinition* Def = PTInventoryPrivate::Definition(Rules, ItemId);
	if (!Def || PTInventoryPrivate::CheckContainerFor(Items, *Def, Container, Rules) != EPTItemResult::Ok)
	{
		return 0;
	}
	const int32 Capacity = GetCapacity(Items, Container, Rules);
	if (!PTInventoryPrivate::HasSlots(Container.Kind))
	{
		return MAX_int32;
	}
	int64 Room = 0;
	int32 Used = 0;
	for (const FPTItemInstance& Item : Items)
	{
		if (!Item.Location.SameContainer(Container))
		{
			continue;
		}
		++Used;
		if (Item.ItemId == ItemId && Item.Binding == Binding)
		{
			Room += FMath::Max(Def->MaxStack - Item.Count, 0);
		}
	}
	Room += static_cast<int64>(FMath::Max(Capacity - Used, 0)) * Def->MaxStack;
	return static_cast<int32>(FMath::Min<int64>(Room, MAX_int32));
}

int32 PTInventory::AddToContainer(TArray<FPTItemInstance>& Items, int32 ItemId, int32 Count, EPTBinding Binding, const FPTItemLocation& Container, const FPTInventoryRules& Rules)
{
	const FPTItemDefinition* Def = PTInventoryPrivate::Definition(Rules, ItemId);
	if (!Def || Count <= 0 || PTInventoryPrivate::CheckContainerFor(Items, *Def, Container, Rules) != EPTItemResult::Ok)
	{
		return 0;
	}
	const int32 Capacity = GetCapacity(Items, Container, Rules);
	int32 Left = Count;
	// Stacks of the same item and binding first.
	if (Def->IsStackable())
	{
		for (FPTItemInstance& Item : Items)
		{
			if (Left > 0 && Item.Location.SameContainer(Container) && Item.ItemId == ItemId && Item.Binding == Binding && Item.Count < Def->MaxStack)
			{
				const int32 Put = FMath::Min(Left, Def->MaxStack - Item.Count);
				Item.Count += Put;
				Left -= Put;
			}
		}
	}
	// Then new instances: in free slots, or (a mail) just appended.
	while (Left > 0)
	{
		int32 Slot = INDEX_NONE;
		if (PTInventoryPrivate::HasSlots(Container.Kind))
		{
			Slot = PTInventoryPrivate::FirstFreeSlot(Items, Container, Capacity);
			if (Slot == INDEX_NONE)
			{
				break;
			}
		}
		FPTItemInstance& New = Items.AddDefaulted_GetRef();
		New.InstanceId = FGuid::NewGuid();
		New.ItemId = ItemId;
		New.Count = FMath::Min(Left, Def->MaxStack);
		New.Binding = Binding;
		New.Location = Container;
		New.Location.Slot = Slot;
		Left -= New.Count;
	}
	return Count - Left;
}

int32 PTInventory::AddToBag(TArray<FPTItemInstance>& Items, int32 ItemId, int32 Count, EPTBinding Binding, const FPTInventoryRules& Rules)
{
	int32 Placed = AddToContainer(Items, ItemId, Count, Binding, FPTItemLocation(EPTContainerKind::Bag), Rules);
	if (Placed >= Count)
	{
		return Placed;
	}
	// The backpacks lying in the bag, in slot order (a copy of their ids: adding grows the array).
	TArray<TPair<int32, FGuid>> Backpacks;
	for (const FPTItemInstance& Item : Items)
	{
		const FPTItemDefinition* Def = Item.Location.Kind == EPTContainerKind::Bag ? PTInventoryPrivate::Definition(Rules, Item.ItemId) : nullptr;
		if (Def && Def->IsBackpack())
		{
			Backpacks.Emplace(Item.Location.Slot, Item.InstanceId);
		}
	}
	Backpacks.Sort([](const TPair<int32, FGuid>& A, const TPair<int32, FGuid>& B) { return A.Key < B.Key; });
	for (const TPair<int32, FGuid>& Backpack : Backpacks)
	{
		if (Placed >= Count)
		{
			break;
		}
		Placed += AddToContainer(Items, ItemId, Count - Placed, Binding, FPTItemLocation(EPTContainerKind::Backpack, INDEX_NONE, Backpack.Value), Rules);
	}
	return Placed;
}

EPTItemResult PTInventory::Move(TArray<FPTItemInstance>& Items, const FGuid& InInstanceId, const FPTItemLocation& Destination, int32 Count, const FPTInventoryRules& Rules)
{
	const FGuid InstanceId = InInstanceId; // a copy: the caller may pass a reference into Items, which changes below
	const FPTItemInstance* Source = Find(Items, InstanceId);
	if (!Source)
	{
		return EPTItemResult::NoSuchInstance;
	}
	const FPTItemDefinition* Def = PTInventoryPrivate::Definition(Rules, Source->ItemId);
	if (!Def)
	{
		return EPTItemResult::UnknownItem;
	}
	const int32 Moving = Count == 0 ? Source->Count : Count;
	if (Moving < 0 || Moving > Source->Count)
	{
		return EPTItemResult::InvalidCount;
	}
	if (const EPTItemResult Allowed = PTInventoryPrivate::CheckContainerFor(Items, *Def, Destination, Rules); Allowed != EPTItemResult::Ok)
	{
		return Allowed;
	}
	const int32 Capacity = GetCapacity(Items, Destination, Rules);
	const bool bSlots = PTInventoryPrivate::HasSlots(Destination.Kind);
	if (bSlots && Destination.Slot != INDEX_NONE && (Destination.Slot < 0 || Destination.Slot >= Capacity))
	{
		return EPTItemResult::SlotOutOfRange;
	}
	// A backpack with items in it stays in the bag (its contents are located by its id; they would be out of reach).
	const bool bLeavesContainer = !Source->Location.SameContainer(Destination);
	if (Def->IsBackpack() && bLeavesContainer && CountIn(Items, FPTItemLocation(EPTContainerKind::Backpack, INDEX_NONE, Source->InstanceId)) > 0)
	{
		return EPTItemResult::BackpackNotEmpty;
	}

	// Where exactly: the asked slot, or the first stack of the same item with room, else the first free slot.
	FPTItemLocation Target = Destination;
	if (bSlots && Target.Slot == INDEX_NONE)
	{
		if (Def->IsStackable())
		{
			for (const FPTItemInstance& Item : Items)
			{
				if (Item.InstanceId != InstanceId && Item.Location.SameContainer(Destination) && Item.ItemId == Source->ItemId
					&& Item.Binding == Source->Binding && Item.Count < Def->MaxStack)
				{
					Target.Slot = Item.Location.Slot;
					break;
				}
			}
		}
		if (Target.Slot == INDEX_NONE)
		{
			Target.Slot = PTInventoryPrivate::FirstFreeSlot(Items, Destination, Capacity);
		}
		if (Target.Slot == INDEX_NONE)
		{
			return EPTItemResult::ContainerFull;
		}
	}
	if (bSlots && Source->Location.SameContainer(Target) && Source->Location.Slot == Target.Slot)
	{
		return EPTItemResult::NothingToDo;
	}

	FPTItemInstance* Mutable = PTInventoryPrivate::FindMutable(Items, InstanceId);
	FPTItemInstance* Occupant = bSlots ? PTInventoryPrivate::FindAtMutable(Items, Target) : nullptr;
	if (Occupant)
	{
		// Onto a stack of the same item and binding: merge what fits; the rest stays where it was.
		if (!Def->IsStackable() || Occupant->ItemId != Mutable->ItemId || Occupant->Binding != Mutable->Binding)
		{
			return EPTItemResult::SlotOccupied;
		}
		const int32 Put = FMath::Min(Moving, Def->MaxStack - Occupant->Count);
		if (Put <= 0)
		{
			return EPTItemResult::SlotOccupied;
		}
		Occupant->Count += Put;
		Mutable->Count -= Put;
		if (Mutable->Count <= 0)
		{
			Items.RemoveAll([&InstanceId](const FPTItemInstance& Item) { return Item.InstanceId == InstanceId; });
		}
		return EPTItemResult::Ok;
	}
	if (Moving == Mutable->Count)
	{
		Mutable->Location = Target; // the whole instance: the same id, a new place
		return EPTItemResult::Ok;
	}
	// Part of a stack to a free place: a new stack with its own id.
	Mutable->Count -= Moving;
	const int32 ItemId = Mutable->ItemId;
	const EPTBinding Binding = Mutable->Binding;
	FPTItemInstance& Split = Items.AddDefaulted_GetRef(); // Mutable may dangle from here on
	Split.InstanceId = FGuid::NewGuid();
	Split.ItemId = ItemId;
	Split.Count = Moving;
	Split.Binding = Binding;
	Split.Location = Target;
	return EPTItemResult::Ok;
}

int32 PTInventory::MoveToBag(TArray<FPTItemInstance>& Items, const FGuid& InInstanceId, const FPTInventoryRules& Rules)
{
	const FGuid InstanceId = InInstanceId;
	const FPTItemInstance* Source = Find(Items, InstanceId);
	if (!Source)
	{
		return 0;
	}
	const int32 Before = Source->Count;
	// The bag, then each backpack lying in it, in slot order.
	TArray<FPTItemLocation> Containers = { FPTItemLocation(EPTContainerKind::Bag) };
	TArray<TPair<int32, FGuid>> Backpacks;
	for (const FPTItemInstance& Item : Items)
	{
		const FPTItemDefinition* Def = Item.Location.Kind == EPTContainerKind::Bag ? PTInventoryPrivate::Definition(Rules, Item.ItemId) : nullptr;
		if (Def && Def->IsBackpack())
		{
			Backpacks.Emplace(Item.Location.Slot, Item.InstanceId);
		}
	}
	Backpacks.Sort([](const TPair<int32, FGuid>& A, const TPair<int32, FGuid>& B) { return A.Key < B.Key; });
	for (const TPair<int32, FGuid>& Backpack : Backpacks)
	{
		Containers.Emplace(EPTContainerKind::Backpack, INDEX_NONE, Backpack.Value);
	}
	for (const FPTItemLocation& Container : Containers)
	{
		// A move onto a stack merges what fits and leaves the rest: repeat while it makes progress.
		for (int32 Guard = 0; Guard < 1024; ++Guard)
		{
			const FPTItemInstance* Left = Find(Items, InstanceId);
			if (!Left || Left->Location.SameContainer(Container))
			{
				break;
			}
			const int32 CountBefore = Left->Count;
			if (Move(Items, InstanceId, Container, 0, Rules) != EPTItemResult::Ok)
			{
				break;
			}
			const FPTItemInstance* After = Find(Items, InstanceId);
			if (After && After->Count == CountBefore)
			{
				break; // the whole instance moved (same id, new place)
			}
		}
	}
	const FPTItemInstance* After = Find(Items, InstanceId);
	const bool bStillOutside = After && After->Location.Kind != EPTContainerKind::Bag && After->Location.Kind != EPTContainerKind::Backpack;
	return bStillOutside ? Before - After->Count : Before;
}

EPTItemResult PTInventory::Bind(TArray<FPTItemInstance>& Items, const FGuid& InstanceId, EPTBinding NewBinding)
{
	FPTItemInstance* Item = PTInventoryPrivate::FindMutable(Items, InstanceId);
	if (!Item)
	{
		return EPTItemResult::NoSuchInstance;
	}
	if (!PTItems::CanRebind(Item->Binding, NewBinding))
	{
		return EPTItemResult::BindingForbids;
	}
	if (Item->Binding == NewBinding)
	{
		return EPTItemResult::NothingToDo;
	}
	Item->Binding = NewBinding;
	return EPTItemResult::Ok;
}

EPTItemResult PTInventory::Remove(TArray<FPTItemInstance>& Items, const FGuid& InInstanceId, int32 Count, const FPTInventoryRules& Rules)
{
	const FGuid InstanceId = InInstanceId; // a copy: the caller may pass a reference into Items
	FPTItemInstance* Item = PTInventoryPrivate::FindMutable(Items, InstanceId);
	if (!Item)
	{
		return EPTItemResult::NoSuchInstance;
	}
	const int32 Removing = Count == 0 ? Item->Count : Count;
	if (Removing < 0 || Removing > Item->Count)
	{
		return EPTItemResult::InvalidCount;
	}
	if (Removing == Item->Count)
	{
		if (CountIn(Items, FPTItemLocation(EPTContainerKind::Backpack, INDEX_NONE, InstanceId)) > 0)
		{
			return EPTItemResult::BackpackNotEmpty;
		}
		Items.RemoveAll([&InstanceId](const FPTItemInstance& Other) { return Other.InstanceId == InstanceId; });
		return EPTItemResult::Ok;
	}
	Item->Count -= Removing;
	return EPTItemResult::Ok;
}

bool PTInventory::CheckInvariants(const TArray<FPTItemInstance>& Items, const FPTInventoryRules& Rules, FString* OutWhy)
{
	const auto Fail = [OutWhy](const FString& Why)
	{
		if (OutWhy)
		{
			*OutWhy = Why;
		}
		return false;
	};
	TSet<FGuid> Ids;
	TSet<FString> Places;
	for (const FPTItemInstance& Item : Items)
	{
		const FPTItemDefinition* Def = PTInventoryPrivate::Definition(Rules, Item.ItemId);
		if (!Item.IsValid() || !Def)
		{
			return Fail(FString::Printf(TEXT("invalid or unknown: %s"), *Item.Describe()));
		}
		if (Item.Count > Def->MaxStack)
		{
			return Fail(FString::Printf(TEXT("over MaxStack %d: %s"), Def->MaxStack, *Item.Describe()));
		}
		bool bAlready = false;
		Ids.Add(Item.InstanceId, &bAlready);
		if (bAlready)
		{
			return Fail(FString::Printf(TEXT("duplicate instance id: %s"), *Item.Describe()));
		}
		if (Item.Location.Kind == EPTContainerKind::Backpack)
		{
			// The container is a backpack item lying in the bag, and what is inside is not a backpack.
			const FPTItemInstance* Backpack = Find(Items, Item.Location.ParentId);
			const FPTItemDefinition* BackpackDef = Backpack ? PTInventoryPrivate::Definition(Rules, Backpack->ItemId) : nullptr;
			if (!BackpackDef || !BackpackDef->IsBackpack() || Backpack->Location.Kind != EPTContainerKind::Bag)
			{
				return Fail(FString::Printf(TEXT("its backpack is missing or not in the bag: %s"), *Item.Describe()));
			}
			if (Def->Category == EPTItemCategory::Backpack)
			{
				return Fail(FString::Printf(TEXT("a backpack inside a backpack: %s"), *Item.Describe()));
			}
		}
		if (Item.Location.Kind == EPTContainerKind::Mail)
		{
			if (!Item.Location.ParentId.IsValid())
			{
				return Fail(FString::Printf(TEXT("in no mail: %s"), *Item.Describe()));
			}
			continue; // a mail has no slots
		}
		const int32 Capacity = GetCapacity(Items, Item.Location, Rules);
		if (Item.Location.Slot < 0 || Item.Location.Slot >= Capacity)
		{
			return Fail(FString::Printf(TEXT("slot outside the container (%d slots): %s"), Capacity, *Item.Describe()));
		}
		Places.Add(FString::Printf(TEXT("%d/%s/%d"), static_cast<int32>(Item.Location.Kind), *Item.Location.ParentId.ToString(), Item.Location.Slot), &bAlready);
		if (bAlready)
		{
			return Fail(FString::Printf(TEXT("two items in one slot: %s"), *Item.Describe()));
		}
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
