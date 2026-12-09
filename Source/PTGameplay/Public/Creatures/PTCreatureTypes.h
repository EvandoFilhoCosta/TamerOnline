// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PTCreatureTypes.generated.h"

namespace PTCreature
{
	/** Skills 1-6 command the active creature's six equipped moves (combate.md §7). Structural, tied to the input actions. */
	constexpr int32 NumMoveSlots = 8;
}

/** Quality rolled per stat when a creature is captured (Vol. 2 ch. 4.3); scales the Potential layer (F6). */
UENUM(BlueprintType)
enum class EPTPotentialTier : uint8
{
	Regular,
	Good,
	Great,
	Perfect,

	Count UMETA(Hidden)
};

/** The stats potential applies to, in record order (FPTCreatureInstance::Potential). */
UENUM(BlueprintType)
enum class EPTPotentialStat : uint8
{
	Health,
	Attack,
	Defense,
	SpAttack,
	SpDefense,
	Speed,

	Count UMETA(Hidden)
};

/** The stats enhancement upgrades, in record order (FPTCreatureInstance::Enhancement; Vol. 2 ch. 15.3). */
UENUM(BlueprintType)
enum class EPTEnhancementStat : uint8
{
	Health,
	Attack,
	Defense,
	Evasion,
	Accuracy,

	Count UMETA(Hidden)
};

/** How a creature entered the game (F5): support, anti-duplication and history. */
UENUM(BlueprintType)
enum class EPTCreatureOrigin : uint8
{
	Capture,
	Egg,
	Gift,
	Event,
	Starter,
	/** Created by a staff command (PTGiveCreature). */
	Debug,
};

/** Who may own it (F3/F5): tradable, bound to the character, or bound to the account. */
UENUM(BlueprintType)
enum class EPTBinding : uint8
{
	Free,
	Character,
	Account,
};

/**
 * How a wild creature reacts to players (Vol. 2 ch. 8.2). Since 2026-10-02 it comes from the variant, not the species:
 * a normal wild creature is Passive, a Leader is Aggressive (ADR-019).
 */
UENUM(BlueprintType)
enum class EPTTemperament : uint8
{
	/** Reacts only when attacked. */
	Passive,
	/** Attacks whoever comes within its aggro radius. */
	Aggressive,
};

/** A creature's gender (F5, reserved 2026-10-02: the field only; no system reads it yet). */
UENUM(BlueprintType)
enum class EPTCreatureGender : uint8
{
	Genderless,
	Male,
	Female,
};

/**
 * A wild creature's variant (Vol. 2 ch. 9; the Variant attribute layer of ADR-005). Replicated, so clients show it
 * (the name, the size). Shiny, Shadow and Giant join in M4/M9.
 */
UENUM(BlueprintType)
enum class EPTCreatureVariant : uint8
{
	Normal,
	/** Aggressive, a little stronger and bigger, "(Leader)" after its name; the chance is in the spawn table. */
	Leader,
	/**
	 * Born when enough creatures **of its species** were defeated in its zone (Vol. 2 ch. 9): bigger, much more health,
	 * aggressive, never capturable. One per zone.
	 */
	MiniBoss,
	/**
	 * The Shadow captain: born when enough creatures **of any species** were defeated in its zone. Corrupted: far
	 * stronger, very aggressive, never capturable. One per zone. Its dark look waits for the art.
	 */
	CaptainShadow,
	/**
	 * A creature of an NPC trainer's team (treinadores.md): fights one character's side only, as strong as the trainer's
	 * level makes it, leaves no loot and no experience of its own, is never caught and leaves soon after it faints.
	 */
	TrainerTeam,
	/**
	 * An Ancient boss (docs/gdd/ilha-ancestrais.md): one of twelve, born once, made for many players together; never
	 * caught. Its death opens a new island for everyone (UPTAncientSubsystem).
	 */
	Ancient,
};

UENUM(BlueprintType)
enum class EPTMoveCategory : uint8
{
	/** Attack vs Defense. */
	Physical,
	/** SpAttack vs SpDefense (Damage.Special). */
	Special,
	/** No damage: buffs, debuffs, status. */
	Status,
};

/** The area a move covers; picks the ability template family (Vol. 2 ch. 7.1). */
UENUM(BlueprintType)
enum class EPTMoveShape : uint8
{
	Single,
	Cone,
	Line,
	Area,
	Self,
};

/**
 * The animation slots every creature body (archetype) fills (Vol. 2 ch. 1.2). Clips play in place: the
 * CharacterMovementComponent moves the body, never root motion. Idle variations ("idle break") are a list of their own
 * on the archetype (UPTCreatureArchetype::IdleBreaks).
 */
UENUM(BlueprintType)
enum class EPTCreatureAnimSlot : uint8
{
	Idle,
	BattleIdle,
	Walk,
	Run,
	PhysicalMove,
	SpecialMove,
	Hit,
	Faint,
	FaintLoop,
	Happy,
};
