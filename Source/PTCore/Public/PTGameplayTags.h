// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "NativeGameplayTags.h"

/**
 * Native gameplay tags shared by every module (Vol. 1 ch. 11). Data (species, moves, items) refers to them by name;
 * code refers to them through these symbols, never through string literals.
 */
namespace PTTags
{
	// --- States (who can do what right now) ---
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Fainted);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_InCombat);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Mounted);

	// --- Elemental types (all 18; the type chart and the same-type bonus use them) ---
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Normal);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Fire);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Water);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Grass);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Electric);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Ice);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Fighting);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Poison);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Ground);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Flying);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Psychic);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Bug);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Rock);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Ghost);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Dragon);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Dark);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Steel);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Type_Fairy);

	// --- Variants (the variant attribute layer, ADR-005) ---
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Variant_Shiny);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Variant_Leader);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Variant_Shadow);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Variant_Ancient);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Variant_MiniBoss);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Variant_Giant);

	// --- Status conditions ---
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Burn);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Poison);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Paralysis);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Sleep);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Confusion);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Freeze);
	/** Granted by a move's buff (UPTGE_MoveBuff) while it lasts, for its look: a raise, a defense raise, an enemy's lowering. */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Buff);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Shield);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Debuff);

	// --- Moves (M2 S6, ADR-016) ---
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Move);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Global);
	// A move's cooldown is per equipped slot (1-6): one move per slot, and no tag per move id to register.
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot1);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot2);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot3);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot4);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot5);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot6);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot7);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Move_Slot8);
	/** Cooldown.Move.Slot<N> for slot 0-5, or an empty tag. */
	PTCORE_API FGameplayTag GetMoveSlotCooldownTag(int32 SlotIndex);
	/** On a move's Mana cost spec: how much Mana it takes. */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Move_ManaCost);

	// --- Combat data carried on effect specs ---
	/** Move power of a damage effect. */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Damage_Power);
	/** Duration of a HasDuration effect whose length is chosen by the caller (InCombat, debug buffs). */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Duration);
	/** An item's restore effect (UPTGE_ItemRestore): Health and Mana given back. */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Item_Health);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Item_Mana);
	/** A status effect's MoveSpeed multiplier (UPTGE_Status_Paralysis). */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Status_SpeedMultiplier);
	/** On a damage spec: the move uses SpAttack / SpDefense instead of Attack / Defense. */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Special);
	/**
	 * On a damage spec: a creature's attack. Only attacks roll accuracy vs evasion and use the attacker's stats.
	 * Damage without it is environmental (traps, status ticks, lava, debug): it always hits (ADR-006).
	 */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Attack);

	// --- Gameplay cues handled by the characters (IGameplayCueInterface, no cue assets) ---
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Combat_Hit);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Combat_Miss);
	/** On the creature using a move: play its clip (RawMagnitude = EPTCreatureAnimSlot). */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Move_Use);
	/** On the creature firing a projectile move: a local cosmetic ball to Location over RawMagnitude seconds. */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Move_Projectile);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Move_Telegraph);
	/** On a creature holding a move to charge it: light gathers (RawMagnitude = the full charge's seconds). */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Move_Charge);
	/** On the trainer releasing a partner: the ball flies to Location (the creature's center; RawMagnitude = its half height). */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Partner_Release);
	/** On the trainer recalling a partner: a beam from Location (the creature's center; RawMagnitude = its half height). */
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Partner_Recall);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Capture_Throw);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Creature_Evolve);

	// --- Interaction types (UPTInteractableComponent::InteractionType; Loot and Capture come with Vol. 2) ---
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction_Read);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction_Open);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction_Talk);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction_Loot);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction_Look);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction_Fish);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction_Shake);

	// Foundation F12: what a species can do in the field, and what a zone allows (PTCapabilities, docs/gdd/capacidades.md).
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Ride);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Surf);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Fly);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Cut);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_RockSmash);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Headbutt);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Dig);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Teleport);
	PTCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Capability_Dive);

	/** The 18 elemental types, in the order above. */
	PTCORE_API const TArray<FGameplayTag>& GetAllTypeTags();
}
