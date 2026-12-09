// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/PTItemTypes.h"

/** What the container rules need to know (pure: the tests pass their own). */
struct FPTInventoryRules
{
	int32 BagSlots = 0;
	int32 DepotSlots = 0;
	/** The definition of an item id, or null. */
	TFunction<const FPTItemDefinition*(int32)> FindItem;
};

/**
 * The container rules (F3, Vol. 3 ch. 7; ADR-021), pure functions over a character's items: every item has one
 * location, so nothing here can duplicate one; an operation either happens whole or returns why not and changes
 * nothing. Server only in game (UPTInventoryComponent); PT.Gameplay.Items.* test them without a world.
 */
namespace PTInventory
{
	/** Slots of a container: the bag, the depot, a backpack lying in the bag (its definition), a mail (no limit). 0 = no such container. */
	PTGAMEPLAY_API int32 GetCapacity(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Container, const FPTInventoryRules& Rules);

	PTGAMEPLAY_API const FPTItemInstance* Find(const TArray<FPTItemInstance>& Items, const FGuid& InstanceId);
	PTGAMEPLAY_API const FPTItemInstance* FindAt(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Location);
	PTGAMEPLAY_API int32 CountOf(const TArray<FPTItemInstance>& Items, int32 ItemId);
	PTGAMEPLAY_API int32 CountIn(const TArray<FPTItemInstance>& Items, const FPTItemLocation& Container);

	/** How many units of ItemId (with Binding) still fit in Container: room in its stacks plus its free slots. */
	PTGAMEPLAY_API int32 RoomFor(const TArray<FPTItemInstance>& Items, int32 ItemId, EPTBinding Binding, const FPTItemLocation& Container, const FPTInventoryRules& Rules);

	/**
	 * Puts up to Count new units of ItemId into Container: existing stacks first, then free slots (a non-stackable
	 * item: one new instance, with its own id, per unit). Returns how many were placed (0..Count).
	 */
	PTGAMEPLAY_API int32 AddToContainer(TArray<FPTItemInstance>& Items, int32 ItemId, int32 Count, EPTBinding Binding, const FPTItemLocation& Container, const FPTInventoryRules& Rules);

	/** New items for the character: the bag first, then the backpacks in it (in slot order). Returns how many were placed. */
	PTGAMEPLAY_API int32 AddToBag(TArray<FPTItemInstance>& Items, int32 ItemId, int32 Count, EPTBinding Binding, const FPTInventoryRules& Rules);

	/**
	 * Moves Count units of an instance (0 = all) to Destination. Slot INDEX_NONE = the first place that fits (a stack of
	 * the same item, else a free slot). Onto a stack of the same item and binding: merges what fits, the rest stays.
	 * Part of a stack onto a free slot: splits (the new stack gets a new id). All or nothing otherwise.
	 */
	PTGAMEPLAY_API EPTItemResult Move(TArray<FPTItemInstance>& Items, const FGuid& InstanceId, const FPTItemLocation& Destination, int32 Count, const FPTInventoryRules& Rules);

	/**
	 * Takes an instance out of a mail (or anywhere) into the bag, then the backpacks in it: as many units as fit; the
	 * rest stays where it was. Returns how many units moved.
	 */
	PTGAMEPLAY_API int32 MoveToBag(TArray<FPTItemInstance>& Items, const FGuid& InstanceId, const FPTInventoryRules& Rules);

	/**
	 * Binds an instance (a reward bound on pickup, an item bound when equipped...): the whole stack, and only to a
	 * stricter binding (PTItems::CanRebind). A bound stack no longer merges with stacks of another binding.
	 */
	PTGAMEPLAY_API EPTItemResult Bind(TArray<FPTItemInstance>& Items, const FGuid& InstanceId, EPTBinding NewBinding);

	/** Removes Count units of an instance (0 = all): used, sold, destroyed. A backpack must be empty. */
	PTGAMEPLAY_API EPTItemResult Remove(TArray<FPTItemInstance>& Items, const FGuid& InstanceId, int32 Count, const FPTInventoryRules& Rules);

	/**
	 * The invariants (the tests run it after every operation): unique instance ids, valid counts within MaxStack, one
	 * item per slot, slots inside the container, every container exists, backpacks one level only, a filled backpack in
	 * the bag. False fills OutWhy.
	 */
	PTGAMEPLAY_API bool CheckInvariants(const TArray<FPTItemInstance>& Items, const FPTInventoryRules& Rules, FString* OutWhy = nullptr);
}
