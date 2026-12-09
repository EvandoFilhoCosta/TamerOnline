// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"

class UAbilitySystemComponent;
struct FGameplayEffectSpec;

/** One resolved attack, as the damage pipeline reports it. */
struct FPTAttackOutcome
{
	UAbilitySystemComponent* Victim = nullptr;
	/** The attack's context: causer = attacking body, instigator ASC = attacker's ability system (none = the world). */
	FGameplayEffectContextHandle Context;
	FGameplayTag MoveType;
	float Damage = 0.f;
	/** The type chart's answer for this move against this victim (1 = neutral, 0 = immune); the clients show it. */
	float Effectiveness = 1.f;
	bool bMiss = false;
	/** The victim's health reached 0 with this attack. */
	bool bDefeated = false;
};

/**
 * What happens after an attack is resolved (ADR-006), in one place and one order. Server only. The damage execution
 * (miss, immune) and UPTVitalSet (hit, after Health is final) call it; neither knows about the steps:
 *  1. State.InCombat (F8) on the victim and on the attacker's ability system;
 *  2. the GameplayCue (floating number or "Miss" on every client that sees the victim);
 *  3. the Damaged event (F11), then Defeated at 0 health.
 */
namespace PTCombat
{
	PTGAMEPLAY_API void ResolveAttack(const FPTAttackOutcome& Outcome);

	/** The type chart's multiplier of MoveType against this victim's types (1 for typeless damage or no chart). */
	PTGAMEPLAY_API float GetTypeEffectiveness(const UAbilitySystemComponent& Victim, const FGameplayTag& MoveType);

	/** What a floating number says about a hit (ui.md 2.4): the cue's two magnitudes are the damage and the effectiveness. */
	enum class EHitKind : uint8 { Normal, Strong, Weak, Immune, Miss, Experience, Item };
	PTGAMEPLAY_API EHitKind GetHitKind(float Effectiveness, bool bMiss);

	/**
	 * Who attacks, by source (combate.md §8): the body behind the instigator, so a fire field a creature cast counts as
	 * that creature attacking. No instigator = a level hazard (lava, a campfire, PTDamageSelf): null, the world, even
	 * when a placed hazard actor is the causer.
	 */
	PTGAMEPLAY_API AActor* GetAttacker(const FGameplayEffectContextHandle& Context);

	/** The move's Type.* tag among the spec's asset tags (invalid if none). */
	PTGAMEPLAY_API FGameplayTag GetMoveType(const FGameplayEffectSpec& Spec);

	/** Server: fills Health, and Mana where the body has it (creatures), to their maximums, and ends every status
	 *  effect (respawn, the heal service, a wild creature back home). */
	PTGAMEPLAY_API void RestoreVitals(UAbilitySystemComponent& ASC);

	/** Server: starts (or restarts) State.InCombat for UPTCombatSettings::InCombatDuration. */
	PTGAMEPLAY_API void ApplyInCombat(UAbilitySystemComponent& ASC);

	/**
	 * Server: a damage spec from the world (no attacker: traps, lava, staff debug). It has no instigator and no
	 * causer, so the hostility rule allows it, and no Damage.Attack tag, so it always hits and deals its Power
	 * (x type, x variance). Apply it with Victim.ApplyGameplayEffectSpecToSelf. Invalid if the spec can't be made.
	 */
	PTGAMEPLAY_API FGameplayEffectSpecHandle MakeWorldDamageSpec(UAbilitySystemComponent& Victim, float Power, const FGameplayTag& Type, bool bSpecial);

	/**
	 * Server: a creature's attack (M2 S6, ADR-016): a UPTGE_Damage spec from the attacker's ability system, its body as
	 * the causer, tagged Damage.Attack (rolls accuracy vs evasion and uses the attacker's stats), the move's Type, and
	 * Damage.Special for a special move. Apply it with Attacker.ApplyGameplayEffectSpecToTarget(Spec, Victim).
	 * SourceMove (the move's data) rides the context to the hit cue, so the clients draw that move's impact.
	 */
	PTGAMEPLAY_API FGameplayEffectSpecHandle MakeAttackSpec(UAbilitySystemComponent& Attacker, AActor* AttackerBody, float Power, const FGameplayTag& Type, bool bSpecial, const UObject* SourceMove = nullptr);

	/** Server: the permanent effects a body gets once per ability system (mana regen, for bodies with a mana set). */
	PTGAMEPLAY_API void ApplyPassiveEffects(UAbilitySystemComponent& ASC);
}
