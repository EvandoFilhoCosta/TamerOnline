// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/PTItemTypes.h"

class UAbilitySystemComponent;
struct FPTCreatureInstance;

/** What the server knows when a player asks to use an item on its active creature. */
struct FPTItemUseContext
{
	bool bHasTarget = false;
	bool bTargetDead = false;
	float Health = 0.f;
	float MaxHealth = 0.f;
	float Mana = 0.f;
	float MaxMana = 0.f;
	/** Seconds since this player's last item use, and the rule's cooldown. */
	double SecondsSinceLastUse = 0.0;
	float Cooldown = 0.f;
};

/**
 * Using an item on the active creature (M4, docs/gdd/itens.md §11): the rule is pure, the effect is a project
 * GameplayEffect (UPTGE_ItemRestore). The request is Net.Action.UseItem on APTPlayerController.
 */
namespace PTItemUse
{
	/**
	 * May the item be used now (pure; PT.Gameplay.Items.Use)? NotUsable (no use: an invalid request), NoTarget (no
	 * creature out, or fainted: a potion doesn't revive), OnCooldown, NoEffect (the bar it restores is full), else Ok.
	 */
	PTGAMEPLAY_API EPTItemResult Check(const FPTItemDefinition& Item, const FPTItemUseContext& Context);

	/** Server: applies the item's effect to Target (UPTGE_ItemRestore). False if the effect could not be applied. */
	PTGAMEPLAY_API bool Apply(UAbilitySystemComponent& Target, const FPTItemDefinition& Item);

	/** A revive's creature: the index of the team's first fainted record that is not ActiveId, or INDEX_NONE. */
	PTGAMEPLAY_API int32 PickRevive(TConstArrayView<FPTCreatureInstance> Records, const FGuid& ActiveId);

	/** The health a revive gives back: Percent (1-100) of MaxHealth, at least 1. */
	PTGAMEPLAY_API float ReviveHealth(float MaxHealth, float Percent);
}
