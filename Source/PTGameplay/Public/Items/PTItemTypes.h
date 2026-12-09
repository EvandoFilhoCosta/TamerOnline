// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureTypes.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "PTItemTypes.generated.h"

/** What an item is for (Vol. 3 ch. 7). The systems behind most categories come later; the model is one for all. */
UENUM(BlueprintType)
enum class EPTItemCategory : uint8
{
	Consumable,
	Ball,
	EvolutionStone,
	TM,
	Equipment,
	Material,
	Furniture,
	OutfitToken,
	KeyItem,
	/** A container item: it holds BackpackSlots items while it lies in the bag (one level only). */
	Backpack,
};

/** Vol. 3 ch. 7.1: the color of the icon's outline, the ground glow and the loot filter. */
UENUM(BlueprintType)
enum class EPTItemRarity : uint8
{
	Common,
	Uncommon,
	Rare,
	Epic,
	Legendary,
};

/** What using an item on the active creature does (M4). Evolution stones and TMs get their own kinds with their systems. */
UENUM(BlueprintType)
enum class EPTItemUse : uint8
{
	None,
	/** Gives back UseAmount Health. */
	RestoreHealth,
	/** Gives back UseAmount Mana. */
	RestoreMana,
	/**
	 * Brings back the team's first fainted creature that is not out, with UseAmount percent of its health (night item
	 * 31; a Center brings back the whole team). Used from the bag like a potion.
	 */
	Revive,
};

/**
 * One item definition (the book's UPTItemData), a row of UPTItemCatalog generated from Tools/unreal/data/items.csv
 * (edit the CSV, never the asset). ItemId is stable forever. The name is the PTItems String Table entry "Item.<Key>".
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTItemDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 ItemId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EPTItemCategory Category = EPTItemCategory::Material;

	/** 1 = not stackable: every unit is its own instance with its own id (a T5, a rare piece of furniture). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 1;

	/** Base value in money (shop prices derive from it, Vol. 3 ch. 8.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int64 Value = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EPTItemRarity Rarity = EPTItemRarity::Common;

	/** The binding a new instance gets (F3): tradable, bound to the character, or to the account. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EPTBinding Binding = EPTBinding::Free;

	/** Category Backpack only: how many items it holds (7 or 20, Vol. 3 ch. 7). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 BackpackSlots = 0;

	/** What it does when used on the active creature, and how much. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EPTItemUse Use = EPTItemUse::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	float UseAmount = 0.f;

	/** Category Ball only: the capture chance factor (Vol. 2 ch. 11.2: 1, 1.5, 2...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	float BallMultiplier = 0.f;

	bool IsUsable() const { return Use != EPTItemUse::None && UseAmount > 0.f; }
	bool IsBall() const { return Category == EPTItemCategory::Ball && BallMultiplier > 0.f; }
	bool IsStackable() const { return MaxStack > 1; }
	bool IsBackpack() const { return Category == EPTItemCategory::Backpack && BackpackSlots > 0; }

	FText GetDisplayName() const;
	/** What the item is, in a sentence or two (PTItems "Item.<Key>.Desc"; a growth cube shares "Item.Cube.Desc"). Empty when none was written. */
	FText GetDescription() const;
};

/** The kinds of container a character's items can be in (F3). More come with their systems (stall, guild, house, trade). */
UENUM(BlueprintType)
enum class EPTContainerKind : uint8
{
	/** The main bag: UPTItemSettings::BagBaseSlots plus expansions. */
	Bag,
	/** A backpack item lying in the bag; ParentId = that item's InstanceId. */
	Backpack,
	/** The item depot (the Tibia locker), reachable only at a depot point. */
	Depot,
	/** A system mail; ParentId = the mail's id. No slots: a mail holds what was sent. */
	Mail,
};

/** Where an item is. Every item has exactly one location, so it can never be in two places (F3). */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTItemLocation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EPTContainerKind Kind = EPTContainerKind::Bag;

	/** Backpack: the backpack item's InstanceId. Mail: the mail's id. Bag and Depot: unused (invalid). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FGuid ParentId;

	/** The slot in the container; INDEX_NONE in a request = the first place that fits. Mail has no slots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 Slot = INDEX_NONE;

	FPTItemLocation() = default;
	FPTItemLocation(EPTContainerKind InKind, int32 InSlot = INDEX_NONE, const FGuid& InParentId = FGuid())
		: Kind(InKind), ParentId(InParentId), Slot(InSlot) {}

	bool SameContainer(const FPTItemLocation& Other) const { return Kind == Other.Kind && ParentId == Other.ParentId; }
};

/**
 * One item a character has: a stack (Count of ItemId) or a single unit. InstanceId is unique and stable (persistence in
 * M5 keys on it); a unit of a non-stackable item keeps it for life.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTItemInstance : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	FGuid InstanceId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	int32 ItemId = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	int32 Count = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	EPTBinding Binding = EPTBinding::Free;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	FPTItemLocation Location;

	bool IsValid() const { return InstanceId.IsValid() && ItemId > 0 && Count > 0; }
	FString Describe() const;
};

/** How a container operation ended (server). Everything but Ok leaves the items untouched. */
UENUM()
enum class EPTItemResult : uint8
{
	Ok,
	UnknownItem,
	NoSuchInstance,
	InvalidCount,
	NoSuchContainer,
	ContainerFull,
	SlotOutOfRange,
	SlotOccupied,
	/** A backpack never goes into a backpack (one level only: no nesting, no cycles). */
	NestingNotAllowed,
	/** A backpack with items in it stays in the bag: empty it first. */
	BackpackNotEmpty,
	/** The depot is only reachable at a depot point; mail only receives from the system. */
	NotAccessible,
	/** Source and destination are the same place. */
	NothingToDo,
	/** Not a refusal: what didn't fit in the bag was sent to the player's mail (F4). */
	SentToMail,
	/** The item's binding doesn't allow it (a looser binding, or a transfer its binding forbids). */
	BindingForbids,
	/** Item use: the item has no use (an honest client never asks). */
	NotUsable,
	/** Item use: no creature out, or it has fainted (a potion doesn't revive). */
	NoTarget,
	/** Item use: it would change nothing (the bar is already full); the item is kept. */
	NoEffect,
	/** Item use: too soon after the last one. */
	OnCooldown,
};

/** Some units of an item, for a grant or a mail. */
USTRUCT()
struct PTGAMEPLAY_API FPTItemGrant
{
	GENERATED_BODY()

	UPROPERTY()
	int32 ItemId = 0;

	UPROPERTY()
	int32 Count = 0;

	FPTItemGrant() = default;
	FPTItemGrant(int32 InItemId, int32 InCount) : ItemId(InItemId), Count(InCount) {}
};

/**
 * One line of the drop sheet (Vol. 2 ch. 10.3): what a defeated creature of a species may give, a row of
 * UPTDropCatalog generated from Tools/unreal/data/drops.csv. ItemId 0 = money (Min..Max is the amount, straight to the
 * owner's wallet: no coin item).
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTDropEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "1"))
	int32 SpeciesId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0"))
	int32 ItemId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "0", ClampMax = "1"))
	float Chance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "1"))
	int32 Min = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop", meta = (ClampMin = "1"))
	int32 Max = 1;

	/** The condition column: only a Leader of the species drops it (its own table, on top of the common one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop")
	bool bLeaderOnly = false;

	/** The condition column: only a mini-boss or a Shadow captain drops it (its own table, on top of the other two). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drop")
	bool bMiniBossOnly = false;

	bool IsMoney() const { return ItemId == 0; }
};

/**
 * A system mail (F4, Vol. 3 ch. 7 and 15.1): what a reward could not put in the bag, or a reward sent on purpose. Its
 * items are item instances located in it (Kind Mail, ParentId = MailId); its money waits here until claimed. Only the
 * system sends; mail between players is a later milestone.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTMailMessage : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	FGuid MailId;

	/** Why it was sent; the text is the PTUI String Table entry "Mail.<Subject>". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	FName Subject;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	int64 Money = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	FDateTime SentAt;
};

/** Who an item would go to, for the binding rule (F3). Trade, player mail, the stall and account storage ask it. */
enum class EPTItemRecipient : uint8
{
	/** The same character (its own containers). */
	SameCharacter,
	/** Another character of the same account (shared account storage, M5). */
	SameAccount,
	/** A character of another account (trade, player mail, the stall, the guild chest). */
	OtherAccount,
};

namespace PTItems
{
	PTGAMEPLAY_API const TCHAR* LexToString(EPTItemResult Result);

	/**
	 * The binding rule (F3, Vol. 3 ch. 7; pure): a Free item goes to anyone; an Account-bound one only stays inside
	 * the account; a Character-bound one never leaves its character.
	 */
	PTGAMEPLAY_API bool CanTransfer(EPTBinding Binding, EPTItemRecipient Recipient);

	/** A binding only ever gets stricter: Free -> Account -> Character (pure). The same binding is allowed (no change). */
	PTGAMEPLAY_API bool CanRebind(EPTBinding From, EPTBinding To);
	/** Whether an item may be thrown away at all (Net.Action.DiscardItem): everything but key items. */
	PTGAMEPLAY_API bool CanDiscard(const FPTItemDefinition& Definition);
}
