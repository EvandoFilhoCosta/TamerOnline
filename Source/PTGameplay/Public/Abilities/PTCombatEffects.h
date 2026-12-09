// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/PTGameplayEffect.h"
#include "PTCombatEffects.generated.h"

// Native gameplay effects of the combat foundations (ADR-006). Native, not assets: they hold no design numbers
// (those come from UPTCombatSettings or SetByCaller) and need no content reference.

/**
 * F8: State.InCombat for SetByCaller.Duration seconds. One stack per body; every new application restarts the timer,
 * so the state ends InCombatDuration after the last attack dealt or taken.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_InCombat : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_InCombat();
};

/**
 * F7: restores Mana by the target's current ManaRegen every UPTCombatSettings::RegenTickPeriod seconds, forever.
 * A periodic effect changes the base value, which the vital set clamps to MaxMana.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_ManaRegen : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_ManaRegen();
};

/**
 * Night item 42: out of combat (no State.InCombat, not fainted), Health comes back by
 * UPTCombatSettings::HealthRegenPerTick of MaxHealth every RegenTickPeriod seconds, forever; it waits while fighting.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_HealthRegen : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_HealthRegen();
};

/**
 * One attack: UPTDamageExecution resolves it. Inputs on the spec: SetByCaller.Damage.Power, the move's Type.* tag and
 * optionally Damage.Special as dynamic asset tags. The effect context's causer is the attacker (none = the world).
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_Damage : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Damage();
};

/**
 * Staff debug buff: multiplies Evasion and/or MoveSpeed for SetByCaller.Duration seconds (Temporary layer).
 * Magnitudes are SetByCaller by attribute name; the caller sets 1 for an attribute it doesn't change.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_Debug_Buff : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Debug_Buff();

	/** The attributes this buff can change. */
	static const TArray<FGameplayAttribute>& GetBuffableAttributes();
};

/**
 * What a Self move gives its user for a while (2026-10-12; combate.md §13): one of the attributes below times a
 * multiplier for SetByCaller.Duration (Temporary layer). A creature has one at a time: a new one replaces it.
 * Magnitudes are SetByCaller by attribute name, 1 for what does not change (as UPTGE_Debug_Buff).
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_MoveBuff : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_MoveBuff();

	/** Attack, SpAttack, Defense, SpDefense, Evasion, MoveSpeed. */
	static const TArray<FGameplayAttribute>& GetBuffableAttributes();
	/** The attribute of that name ("Defense"), or an invalid one. */
	static FGameplayAttribute FindAttribute(FName Name);
	/**
	 * Server: Body gets Attribute x Multiplier for Seconds, in place of the effect of EffectClass it had (its own buff,
	 * or with UPTGE_MoveDebuff what an enemy's move did to it: one of each at a time). False when it can't be.
	 */
	static bool Apply(UAbilitySystemComponent& Body, const FGameplayAttribute& Attribute, float Multiplier, float Seconds, TSubclassOf<UPTGE_MoveBuff> EffectClass = nullptr);
	/** The look tag the effect grants while it lasts: Effect.Debuff (an enemy's, or below 1), Effect.Shield (a defense raise), else Effect.Buff. */
	static FGameplayTag GetLookTag(bool bFromEnemy, const FGameplayAttribute& Attribute, float Multiplier);
};

/** What a move does to its target for a while (Growl, Leer): the same effect with a multiplier below 1, kept apart from the target's own buff. */
UCLASS()
class PTGAMEPLAY_API UPTGE_MoveDebuff : public UPTGE_MoveBuff
{
	GENERATED_BODY()
};

/**
 * An item's restore (M4): instant, Health plus SetByCaller.Item.Health and Mana plus SetByCaller.Item.Mana (the caller
 * sets both, 0 for the one it doesn't restore). The vital and mana sets clamp to their maximums.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_ItemRestore : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_ItemRestore();
};

/**
 * A damage-over-time status (M4, combate.md §12): a UPTGE_Damage that lasts SetByCaller.Duration and runs the same
 * damage execution every UPTCombatSettings::StatusTickPeriod, so hostility, the type chart, the floating numbers, kill
 * credit and defeat all work as for any damage (ADR-006). It grants its Status.* tag; one per body, refreshed when
 * applied again. PTStatus::Apply builds the spec (power, duration, type).
 */
UCLASS(Abstract)
class PTGAMEPLAY_API UPTGE_StatusDamage : public UPTGE_Damage
{
	GENERATED_BODY()

public:
	UPTGE_StatusDamage();

protected:
	/** Called by the subclass constructor: the Status.* tag the effect grants. */
	void GrantStatus(const FGameplayTag& Status);
};

UCLASS()
class PTGAMEPLAY_API UPTGE_Status_Burn : public UPTGE_StatusDamage
{
	GENERATED_BODY()

public:
	UPTGE_Status_Burn();
};

UCLASS()
class PTGAMEPLAY_API UPTGE_Status_Poison : public UPTGE_StatusDamage
{
	GENERATED_BODY()

public:
	UPTGE_Status_Poison();
};

/**
 * Paralysis (M4): for SetByCaller.Duration, MoveSpeed times SetByCaller.Status.SpeedMultiplier (Temporary layer) and
 * the Status.Paralysis tag (a paralyzed creature's move may fail: UPTGA_Move asks PTStatus).
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_Status_Paralysis : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Status_Paralysis();
};

/**
 * A status that holds a creature for SetByCaller.Duration (2026-10-12): MoveSpeed times SetByCaller.Status.SpeedMultiplier
 * (Temporary layer) and the status' tag, which UPTGA_Move asks PTStatus about. One class per status (the tag is the class's).
 */
UCLASS(Abstract)
class PTGAMEPLAY_API UPTGE_StatusHold : public UPTGameplayEffect
{
	GENERATED_BODY()

protected:
	/** Call in the subclass constructor. */
	void InitHold(const FGameplayTag& Status);
};

UCLASS()
class PTGAMEPLAY_API UPTGE_Status_Sleep : public UPTGE_StatusHold
{
	GENERATED_BODY()

public:
	UPTGE_Status_Sleep();
};

UCLASS()
class PTGAMEPLAY_API UPTGE_Status_Freeze : public UPTGE_StatusHold
{
	GENERATED_BODY()

public:
	UPTGE_Status_Freeze();
};

/** Confusion: the tag only (the speed multiplier it is given is 1); its moves may turn on itself (PTStatus::CheckMove). */
UCLASS()
class PTGAMEPLAY_API UPTGE_Status_Confusion : public UPTGE_StatusHold
{
	GENERATED_BODY()

public:
	UPTGE_Status_Confusion();
};

/** A move's Mana cost (M2 S6, ADR-016): instant, Mana minus SetByCaller.Move.ManaCost. */
UCLASS()
class PTGAMEPLAY_API UPTGE_MoveCost : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_MoveCost();
};

/**
 * A move's cooldown (M2 S6, ADR-016): lasts SetByCaller.Duration and grants the slot's Cooldown.Move.Slot<N>, added as a
 * dynamic granted tag by the move ability (one effect class for the 6 slots). The owner sees it through Mixed replication.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_MoveCooldown : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_MoveCooldown();
};
