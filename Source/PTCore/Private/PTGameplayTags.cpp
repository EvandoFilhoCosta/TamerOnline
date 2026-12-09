// Copyright TamerOnline. All Rights Reserved.

#include "PTGameplayTags.h"

namespace PTTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Fainted, "State.Fainted", "A creature at 0 HP; it can be revived.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "A trainer at 0 HP, waiting to respawn.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_InCombat, "State.InCombat", "Dealt or took damage recently (F8). Blocks logout, teleport, shop and mount.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Mounted, "State.Mounted", "Riding a mount.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Type, "Type", "Root of the elemental types.");
	UE_DEFINE_GAMEPLAY_TAG(Type_Normal, "Type.Normal");
	UE_DEFINE_GAMEPLAY_TAG(Type_Fire, "Type.Fire");
	UE_DEFINE_GAMEPLAY_TAG(Type_Water, "Type.Water");
	UE_DEFINE_GAMEPLAY_TAG(Type_Grass, "Type.Grass");
	UE_DEFINE_GAMEPLAY_TAG(Type_Electric, "Type.Electric");
	UE_DEFINE_GAMEPLAY_TAG(Type_Ice, "Type.Ice");
	UE_DEFINE_GAMEPLAY_TAG(Type_Fighting, "Type.Fighting");
	UE_DEFINE_GAMEPLAY_TAG(Type_Poison, "Type.Poison");
	UE_DEFINE_GAMEPLAY_TAG(Type_Ground, "Type.Ground");
	UE_DEFINE_GAMEPLAY_TAG(Type_Flying, "Type.Flying");
	UE_DEFINE_GAMEPLAY_TAG(Type_Psychic, "Type.Psychic");
	UE_DEFINE_GAMEPLAY_TAG(Type_Bug, "Type.Bug");
	UE_DEFINE_GAMEPLAY_TAG(Type_Rock, "Type.Rock");
	UE_DEFINE_GAMEPLAY_TAG(Type_Ghost, "Type.Ghost");
	UE_DEFINE_GAMEPLAY_TAG(Type_Dragon, "Type.Dragon");
	UE_DEFINE_GAMEPLAY_TAG(Type_Dark, "Type.Dark");
	UE_DEFINE_GAMEPLAY_TAG(Type_Steel, "Type.Steel");
	UE_DEFINE_GAMEPLAY_TAG(Type_Fairy, "Type.Fairy");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Variant_Shiny, "Variant.Shiny", "Rare color variant; stronger (values in data).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Variant_Leader, "Variant.Leader", "Leader of a group; stronger (values in data).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Variant_Shadow, "Variant.Shadow", "Shadow captain: a mini-boss that can't be captured.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Variant_Ancient, "Variant.Ancient", "An Ancient boss: born once, fought by many players, opens an island.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Variant_MiniBoss, "Variant.MiniBoss", "Mini-boss of a species, born from a kill count; can't be captured.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Variant_Giant, "Variant.Giant", "Giant form.");

	UE_DEFINE_GAMEPLAY_TAG(Status_Burn, "Status.Burn");
	UE_DEFINE_GAMEPLAY_TAG(Status_Poison, "Status.Poison");
	UE_DEFINE_GAMEPLAY_TAG(Status_Paralysis, "Status.Paralysis");
	UE_DEFINE_GAMEPLAY_TAG(Status_Sleep, "Status.Sleep");
	UE_DEFINE_GAMEPLAY_TAG(Status_Confusion, "Status.Confusion");
	UE_DEFINE_GAMEPLAY_TAG(Status_Freeze, "Status.Freeze");
	UE_DEFINE_GAMEPLAY_TAG(Effect_Buff, "Effect.Buff");
	UE_DEFINE_GAMEPLAY_TAG(Effect_Shield, "Effect.Shield");
	UE_DEFINE_GAMEPLAY_TAG(Effect_Debuff, "Effect.Debuff");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Move, "Ability.Move", "Root of the move abilities; each move adds its own child in data.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move, "Cooldown.Move", "Root of the move cooldowns (per equipped slot, ADR-016).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Global, "Cooldown.Move.Global", "The creature just used a move: none of its moves may start yet (MoveGlobalCooldown, combate.md 9).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot1, "Cooldown.Move.Slot1", "The move in slot 1 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot2, "Cooldown.Move.Slot2", "The move in slot 2 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot3, "Cooldown.Move.Slot3", "The move in slot 3 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot4, "Cooldown.Move.Slot4", "The move in slot 4 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot5, "Cooldown.Move.Slot5", "The move in slot 5 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot6, "Cooldown.Move.Slot6", "The move in slot 6 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot7, "Cooldown.Move.Slot7", "The move in slot 7 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Move_Slot8, "Cooldown.Move.Slot8", "The move in slot 8 is cooling down.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Move_ManaCost, "SetByCaller.Move.ManaCost", "The Mana a move costs (its cost effect).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage_Power, "SetByCaller.Damage.Power", "Move power of a damage effect.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Duration, "SetByCaller.Duration", "Duration chosen by the caller (s).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Item_Health, "SetByCaller.Item.Health", "Health an item gives back.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Item_Mana, "SetByCaller.Item.Mana", "Mana an item gives back.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Status_SpeedMultiplier, "SetByCaller.Status.SpeedMultiplier", "MoveSpeed multiplier of a status effect.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Special, "Damage.Special", "The move uses SpAttack/SpDefense instead of Attack/Defense.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Attack, "Damage.Attack", "A creature's attack: rolls accuracy vs evasion. Without it, damage is environmental and always hits.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Combat_Hit, "GameplayCue.Combat.Hit", "A hit landed; RawMagnitude is the damage.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Combat_Miss, "GameplayCue.Combat.Miss", "An attack missed.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Move_Use, "GameplayCue.Move.Use", "A creature uses a move: play its clip.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Move_Projectile, "GameplayCue.Move.Projectile", "A projectile move: a local cosmetic ball.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Move_Telegraph, "GameplayCue.Move.Telegraph", "A shaped move is about to land: its area is marked on the ground.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Move_Charge, "GameplayCue.Move.Charge", "A held move is charging on the creature.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Partner_Release, "GameplayCue.Partner.Release", "A trainer releases a partner: the ball is thrown and opens.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Partner_Recall, "GameplayCue.Partner.Recall", "A trainer recalls a partner: a beam back to the ball.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Creature_Evolve, "GameplayCue.Creature.Evolve", "A trainer's creature evolves: a flash where it is.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Capture_Throw, "GameplayCue.Capture.Throw", "A trainer throws a ball at a fainted body: it flies, absorbs, shakes, then closes or breaks.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction, "Interaction", "Root of the interaction types.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction_Read, "Interaction.Read", "Read a sign, a book, a notice.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction_Open, "Interaction.Open", "Open a chest, a door, a container.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction_Fish, "Interaction.Fish", "Cast a line at a fishing spot, or reel it in.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction_Shake, "Interaction.Shake", "Have a creature headbutt a tree.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction_Look, "Interaction.Look", "Look into a mirror: change clothes, hair and colours.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction_Talk, "Interaction.Talk", "Talk to an NPC.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction_Loot, "Interaction.Loot", "Take what a fainted creature's body dropped.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Ride, "Capability.Ride", "The species can be ridden.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Surf, "Capability.Surf", "The species carries its trainer over water.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Fly, "Capability.Fly", "The species flies its trainer (fast travel).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Cut, "Capability.Cut", "The species cuts a small tree on the path.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_RockSmash, "Capability.RockSmash", "The species breaks a cracked rock.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Headbutt, "Capability.Headbutt", "The species shakes a tree.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Dig, "Capability.Dig", "The species digs (a way out of a cave, buried things).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Teleport, "Capability.Teleport", "The species takes its trainer back to the last town.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Capability_Dive, "Capability.Dive", "The species dives.");

	const TArray<FGameplayTag>& GetAllTypeTags()
	{
		static const TArray<FGameplayTag> Types = {
			Type_Normal, Type_Fire, Type_Water, Type_Grass, Type_Electric, Type_Ice,
			Type_Fighting, Type_Poison, Type_Ground, Type_Flying, Type_Psychic, Type_Bug,
			Type_Rock, Type_Ghost, Type_Dragon, Type_Dark, Type_Steel, Type_Fairy };
		return Types;
	}
}

FGameplayTag PTTags::GetMoveSlotCooldownTag(int32 SlotIndex)
{
	static const FGameplayTag Tags[] = { Cooldown_Move_Slot1, Cooldown_Move_Slot2, Cooldown_Move_Slot3, Cooldown_Move_Slot4, Cooldown_Move_Slot5, Cooldown_Move_Slot6, Cooldown_Move_Slot7, Cooldown_Move_Slot8 };
	return SlotIndex >= 0 && SlotIndex < UE_ARRAY_COUNT(Tags) ? Tags[SlotIndex] : FGameplayTag();
}
