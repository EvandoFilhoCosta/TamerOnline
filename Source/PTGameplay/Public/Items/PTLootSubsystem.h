// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/PTItemTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTLootSubsystem.generated.h"

class APlayerState;
struct FPTDefeatedEvent;
class APTCreatureCharacter;
class APTPlayerState;

/** What one defeat gave its owner. */
struct FPTLootResult
{
	TArray<FPTItemGrant> Items;
	int64 Money = 0;
	/** Units that went to the system mail because the bag was full (filled when the loot is granted). */
	int32 MailedUnits = 0;
	int32 SpeciesId = 0;
};

namespace PTLoot
{
	/**
	 * Rolls a species' drop entries in sheet order (pure: the rolls are passed in). An entry that needs a Leader is
	 * skipped, without a roll, for a normal creature. Each entry: one chance roll, then, if it happened, one count
	 * roll in Min..Max. Money entries add up; item entries of the same item add up.
	 */
	PTGAMEPLAY_API FPTLootResult Roll(TConstArrayView<FPTDropEntry> Entries, bool bLeader,
		TFunctionRef<bool(const FPTDropEntry&)> RollChance, TFunctionRef<int32(const FPTDropEntry&)> RollCount, bool bMiniBoss = false);

	/** A take request names at most this many items (more than any drop sheet gives). */
	inline constexpr int32 MaxTakeItems = 32;

	/**
	 * What a take request gets out of what waits on a body (pure): every item whose id was asked for and still waits
	 * (an id that is gone is skipped: someone else took it meanwhile), and the money if asked. bAll takes everything.
	 * Whole lines only: a line is taken or left.
	 */
	PTGAMEPLAY_API void Split(const FPTLootResult& Waiting, TConstArrayView<int32> ItemIds, bool bMoney, bool bAll, FPTLootResult& OutTaken, FPTLootResult& OutLeft);

	inline bool IsEmpty(const FPTLootResult& Loot) { return Loot.Items.IsEmpty() && Loot.Money <= 0; }
}

/**
 * Loot (M4, Vol. 2 ch. 10; server only): when a wild creature is defeated, its drops are rolled on the server
 * (UPTRandomSubsystem: logged, F15) and given to **the player who owns the defeat** (UPTKillCreditSubsystem, F10):
 * items through UPTInventoryComponent::GrantItem (the bag, or the mail if it doesn't fit), money to the wallet. Only
 * the looter is told (a client RPC to that player); nobody else sees the contents. A defeat nobody owns (world damage
 * only) gives nothing. It reacts to the Defeated event; nothing calls it.
 *
 * The fainted body (2026-10-06): the drops are rolled at the faint and wait **on the body** for its Loot interaction
 * (APTCreatureCharacter). The owner of the defeat has the body to itself for UPTCreatureSettings::BodyOwnerSeconds (loot
 * and capture); after that anyone may take what is left. What nobody takes goes with the body. The fallback
 * (UPTItemSettings::bLootOnBody = false) gives everything straight to the owner, as before.
 *
 * The loot window (ui.md 2.5, UPTItemSettings::bLootWindow): the Loot interaction only **shows** the list, to that
 * player alone (OfferLoot); the player then takes all of it or the lines it marked (Net.Action.TakeLoot). What is
 * left keeps waiting on the body. With the window off the interaction takes everything at once, as before.
 */
UCLASS()
class PTGAMEPLAY_API UPTLootSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTLootSubsystem* Get(const UObject* WorldContext);

	/** The last loot a player received (the acceptance battery and staff tools read it), or null. */
	const FPTLootResult* GetLastLoot(const APlayerState* Owner) const;

	/** Server: what still waits on Body (the acceptance battery and staff tools read it), or null. */
	const FPTLootResult* GetWaitingLoot(const AActor* Body) const { return Body ? BodyLoot.Find(Body) : nullptr; }

	/** Server: gives Looter everything that waits on Body (its Loot interaction). False if nothing waits there. */
	bool TakeLoot(APTCreatureCharacter& Body, APTPlayerState& Looter);

	/** Server: tells Looter, and only it, what waits on Body (the loot window opens). False if nothing waits there. */
	bool OfferLoot(APTCreatureCharacter& Body, APTPlayerState& Looter);
	/** Server: what waits on Body is given up (a ball was thrown at it: loot or capture, never both). True if there was some. */
	bool DropLoot(const AActor& Body);

	/**
	 * Server: gives Looter the lines it asked for (PTLoot::Split) and tells it what is left on Body: an empty list
	 * closes its window. False if nothing waits there.
	 */
	bool TakeLoot(APTCreatureCharacter& Body, APTPlayerState& Looter, TConstArrayView<int32> ItemIds, bool bMoney, bool bAll);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void HandleDefeated(const FPTDefeatedEvent& Event);

	/** Items to the bag (or the mail), money to the wallet, the notice to that player and the Looted event. */
	void Grant(APTPlayerState& Looter, FPTLootResult Loot, AActor* Body);

	TMap<TWeakObjectPtr<const APlayerState>, FPTLootResult> LastLoot;
	/** What waits on each fainted body. Never replicated: only who takes it learns what it was. */
	TMap<TWeakObjectPtr<const AActor>, FPTLootResult> BodyLoot;
	FDelegateHandle DefeatedHandle;
};
