// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/PTInventoryLogic.h"
#include "Items/PTItemTypes.h"
#include "PTInventoryComponent.generated.h"

class UPTInventoryComponent;

/** A character's items (CLAUDE.md: replicated arrays are FFastArraySerializer). */
USTRUCT()
struct FPTItemArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FPTItemInstance> Items;

	/** Not replicated: the component that owns the array (client change notifications). */
	UPROPERTY(NotReplicated)
	TObjectPtr<UPTInventoryComponent> Owner;

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FPTItemInstance, FPTItemArray>(Items, DeltaParams, *this);
	}
};

template<>
struct TStructOpsTypeTraits<FPTItemArray> : public TStructOpsTypeTraitsBase2<FPTItemArray>
{
	enum { WithNetDeltaSerializer = true };
};

/** A character's system mails. */
USTRUCT()
struct FPTMailArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FPTMailMessage> Items;

	UPROPERTY(NotReplicated)
	TObjectPtr<UPTInventoryComponent> Owner;

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FPTMailMessage, FPTMailArray>(Items, DeltaParams, *this);
	}
};

template<>
struct TStructOpsTypeTraits<FPTMailArray> : public TStructOpsTypeTraitsBase2<FPTMailArray>
{
	enum { WithNetDeltaSerializer = true };
};

class UPTWalletComponent;

/**
 * Everything a character owns as items (F3, Vol. 3 ch. 7, ADR-021), on the PlayerState, replicated to the owner only.
 * One array for all containers: an item's Location says where it is (the bag, a backpack in the bag, the depot, a
 * mail), so an item is in exactly one place and moving it is one validated operation. The server is the only writer;
 * the rules are PTInventory's pure functions. Kept in memory for the session: persistence is M5 (the ids are ready).
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTInventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: new units of an item into the bag (then its backpacks), with the definition's binding. Returns how many fit. */
	int32 AddToBag(int32 ItemId, int32 Count);

	/** Server: PTInventory::Move with this character's rules. */
	EPTItemResult MoveItem(const FGuid& InstanceId, const FPTItemLocation& Destination, int32 Count = 0);

	/** Server: PTInventory::Remove (used, sold, destroyed). */
	EPTItemResult RemoveItem(const FGuid& InstanceId, int32 Count = 0);
	/** Server: removes Count units from the bag and its backpacks, across stacks, all or nothing. */
	EPTItemResult RemoveCarried(int32 ItemId, int32 Count);

	// --- Rewards and system mail (F4) ---
	/**
	 * Server: the one way a reward reaches a character. The bag first (then its backpacks); **what doesn't fit goes to a
	 * system mail**, never lost. Returns how many units went into the bag; OutMailed how many went to the mail.
	 */
	int32 GrantItem(int32 ItemId, int32 Count, FName Reason, int32* OutMailed = nullptr);

	/**
	 * Server: the same, with a binding stricter than the definition's (a quest reward bound to the character, F3).
	 * A looser binding than the definition's is refused: nothing is granted.
	 */
	int32 GrantItemBound(int32 ItemId, int32 Count, EPTBinding Binding, FName Reason, int32* OutMailed = nullptr);

	/**
	 * Server, a trade only (PTTrade::Execute computed both sides, all or nothing): the character's items become NewItems.
	 */
	void ReplaceItems(const TArray<FPTItemInstance>& NewItems);

	/** Server: PTInventory::Bind (the binding only gets stricter). */
	EPTItemResult BindItem(const FGuid& InstanceId, EPTBinding NewBinding);

	/** Server: a system mail with these items and this money. Invalid id if nothing valid was in it. */
	FGuid SendSystemMail(FName Subject, const TArray<FPTItemGrant>& Grants, int64 Money, TOptional<EPTBinding> Binding = TOptional<EPTBinding>());

	/**
	 * Server: takes a mail's contents: its money to Wallet, its items to the bag (then backpacks) as far as they fit.
	 * Ok = everything taken and the mail is gone; ContainerFull = something stayed in the mail (nothing is lost);
	 * NoSuchContainer = no such mail.
	 */
	EPTItemResult ClaimMail(const FGuid& MailId, UPTWalletComponent* Wallet);

	/** Server, staff tools only: removes every item and every mail (a clean bag for a test). */
	void ClearAll();

	/** Server, at join only: the stored items of the character become the bag (what was there is replaced). */
	void RestoreItems(const TArray<FPTItemInstance>& Stored);
	/** Server, at join only: the stored system mails (their items come with RestoreItems). */
	void RestoreMails(const TArray<FPTMailMessage>& Stored);

	const TArray<FPTMailMessage>& GetMails() const { return Mails.Items; }
	const FPTMailMessage* FindMail(const FGuid& MailId) const;

	/** Owner and server. */
	const TArray<FPTItemInstance>& GetItems() const { return Inventory.Items; }
	const FPTItemInstance* FindItem(const FGuid& InstanceId) const { return PTInventory::Find(Inventory.Items, InstanceId); }
	int32 CountOf(int32 ItemId) const { return PTInventory::CountOf(Inventory.Items, ItemId); }
	/** Units in the bag and its backpacks (not the depot or mail). */
	int32 CountCarried(int32 ItemId) const;
	int32 GetBagSlots() const;

	/** The rules of this character's containers: the settings, its expansions, the item catalog. */
	FPTInventoryRules MakeRules() const;

	/** Tests only: rules without the catalog subsystem (a bare test world has no game instance). */
	void SetRulesOverride(const FPTInventoryRules& Rules) { RulesOverride = Rules; }

	/** Owner and server: something changed. */
	FSimpleMulticastDelegate OnInventoryChanged;
	void NotifyInventoryChanged() { OnInventoryChanged.Broadcast(); }

protected:
	/** Server: runs an operation on the items, then marks what changed for replication and notifies. */
	template <typename TOperation>
	auto Apply(TOperation&& Operation)
	{
		const TArray<FPTItemInstance> Before = Inventory.Items;
		auto Result = Operation(Inventory.Items);
		MarkChanges(Before);
		return Result;
	}

	bool IsServer() const;

private:
	void MarkChanges(const TArray<FPTItemInstance>& Before);

	UPROPERTY(Replicated)
	FPTItemArray Inventory;

	UPROPERTY(Replicated)
	FPTMailArray Mails;

	/** Bag expansions (an expansion item raises it; the item's use comes with the item-use system). */
	UPROPERTY(Replicated)
	int32 BagExtraSlots = 0;

	TOptional<FPTInventoryRules> RulesOverride;
};
