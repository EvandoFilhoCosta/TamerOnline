// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Creatures/PTCreatureInstance.h"

class UAbilitySystemComponent;

/** How applying a status ended. */
enum class EPTStatusResult : uint8
{
	Applied,
	/** Not one of the statuses the game has an effect for. */
	UnknownStatus,
	/** The body has a type that never gets this status (UPTCombatSettings::*ImmuneTypes). */
	Immune,
	/** Fainted, or the effect could not be made or applied (the hostility rule refused it). */
	NotApplied,
};

/** Why a creature's move did not happen (PTStatus::MoveBlock). */
enum class EPTMoveBlock : uint8
{
	None,
	Sleep,
	Freeze,
	/** It hurt itself instead. */
	Confusion,
	Paralysis,
};

/**
 * Status effects (M4, combate.md §12): Burn, Poison, Paralysis, Sleep, Freeze and Confusion as project GameplayEffects, applied only through
 * here. Numbers and type immunities live in UPTCombatSettings.
 */
namespace PTStatus
{
	/** The statuses with an effect today. */
	PTGAMEPLAY_API const FGameplayTagContainer& GetAll();

	/** Does a body with these tags (its Type.* tags) never get Status (pure, from the settings)? */
	PTGAMEPLAY_API bool IsImmune(const FGameplayTag& Status, const FGameplayTagContainer& BodyTags);

	/**
	 * Server: puts Status on Victim. Source is the ability system of who caused it (a creature's move: its ticks then
	 * count as that side's damage for kill credit); null = the world (a trap, a staff command). One of each status per
	 * body; applying it again restarts its time.
	 */
	PTGAMEPLAY_API EPTStatusResult Apply(UAbilitySystemComponent* Source, AActor* SourceBody, UAbilitySystemComponent& Victim, const FGameplayTag& Status, float Seconds = 0.f);

	/**
	 * Server: the statuses a body has now, with the seconds each has left (a recall writes them in the record; the
	 * owner, 18/10). A dead body carries none.
	 */
	PTGAMEPLAY_API TArray<FPTStoredStatus> CaptureStored(const UAbilitySystemComponent& Body);
	/** Server: puts back what a record carried in the ball, each for the seconds it had left (world-caused). */
	PTGAMEPLAY_API void RestoreStored(UAbilitySystemComponent& Body, const TArray<FPTStoredStatus>& Statuses);
	/** The seconds a status gets (pure): Seconds when given (a stored status), else the settings' own duration. */
	PTGAMEPLAY_API float DurationOf(const FGameplayTag& Status, float Seconds);

	/** Server: removes every status (a heal, going home, a respawn). */
	PTGAMEPLAY_API void Clear(UAbilitySystemComponent& Body);

	/**
	 * Does a status stop the move of a creature with these tags (pure)? Asleep or frozen: always. Confused: when
	 * ConfusionDraw is under ConfusionChance (and it hurts itself). Paralyzed: when ParalysisDraw is under ParalysisChance.
	 * The draws are in [0, 1).
	 */
	PTGAMEPLAY_API EPTMoveBlock MoveBlock(const FGameplayTagContainer& BodyTags, float ParalysisChance, float ParalysisDraw, float ConfusionChance, float ConfusionDraw);

	/** Does this hit end Status early (pure)? Any damage wakes a sleeper; only Fire damage thaws. */
	PTGAMEPLAY_API bool EndsOnHit(const FGameplayTag& Status, float Damage, const FGameplayTag& DamageType);

	/**
	 * Server, as a move is about to land: true when a status stops it (the rolls are combat rolls, like accuracy). A
	 * confused creature whose move turns on itself takes world damage of UPTCombatSettings::ConfusionSelfPower.
	 */
	PTGAMEPLAY_API bool CheckMove(UAbilitySystemComponent& Attacker, const AActor* Body);

	/** Server: a body was hit: Sleep and Freeze end when the hit is one that ends them (PTCombat::ResolveAttack's event). */
	PTGAMEPLAY_API void HandleHit(UAbilitySystemComponent& Victim, float Damage, const FGameplayTag& DamageType);

	/** Does paralysis make this move fail (pure)? Value is a draw in [0, 1). */
	PTGAMEPLAY_API bool ParalysisBlocks(float FailChance, float Value);
}
