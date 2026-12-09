// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "PTCombatSettings.generated.h"

class UDataTable;
struct FPTDamageTuning;

/** A reference fight for the balance test (combate.md §10): its design target, checked from the data. */
USTRUCT()
struct FPTFightTimeReference
{
	GENERATED_BODY()

	/** Shown in the test's table. */
	UPROPERTY(config, EditAnywhere, Category = "Fight time")
	FString Label;

	/** The attacking creature's species (UPTSpeciesData::SpeciesId), with its starting moves in slot order. */
	UPROPERTY(config, EditAnywhere, Category = "Fight time", meta = (ClampMin = "1"))
	int32 AttackerSpeciesId = 0;

	/** The defending creature's species; 0 = a trainer at TrainerLevel (base data x the level curve). */
	UPROPERTY(config, EditAnywhere, Category = "Fight time", meta = (ClampMin = "0"))
	int32 DefenderSpeciesId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Fight time", meta = (ClampMin = "1"))
	int32 TrainerLevel = 1;

	/** The design target (s). */
	UPROPERTY(config, EditAnywhere, Category = "Fight time", meta = (ClampMin = "0.1"))
	float TargetSeconds = 10.f;

	/** False = reported only (a known gap the test shows but doesn't fail on). */
	UPROPERTY(config, EditAnywhere, Category = "Fight time")
	bool bGate = true;
};

/**
 * Every combat design number (ADR-006, docs/gdd/combate.md). Values live in DefaultGame.ini
 * [/Script/PTGameplay.PTCombatSettings].
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Combat"))
class PTGAMEPLAY_API UPTCombatSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/**
	 * A trainer whose connection ends in combat stays in the world this long (s) before its body goes: pulling the cable
	 * is no way out of a fight (contas.md section 13). 0 = it leaves at once.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Logout", meta = (ClampMin = "0"))
	float CombatLogoutLingerSeconds = 10.f;

	/** Type effectiveness: one FPTTypeMatchupRow per non-neutral attacker/defender pair (missing pair = x1). */
	UPROPERTY(config, EditAnywhere, Category = "Types", meta = (RequiredAssetDataTags = "RowStructure=/Script/PTGameplay.PTTypeMatchupRow"))
	TSoftObjectPtr<UDataTable> TypeChart;

	/** The colour of each type, for the HUD (the stripe of a move's slot, the face of a creature): the canvas's palette. */
	UPROPERTY(config, EditAnywhere, Category = "Types", meta = (Categories = "Type"))
	TMap<FGameplayTag, FColor> TypeColors;

	/** The icon of each type, for the HUD (the move bar, the moves panel): soft, loaded on demand (rule 6). */
	UPROPERTY(config, EditAnywhere, Category = "Types", meta = (Categories = "Type"))
	TMap<FGameplayTag, TSoftObjectPtr<class UTexture2D>> TypeIcons;

	/** The focus ring of the UI pack: under the creature a command would pick (gamepad and touch). Local, soft, loaded
	 *  on demand. The player's own creature has no ring (the user's answer of 2026-10-12). */
	UPROPERTY(config, EditAnywhere, Category = "Targeting")
	TSoftObjectPtr<class UMaterialInterface> FocusRingMaterial;

	// --- Hit roll: chance = clamp(BaseHitChance x Accuracy / Evasion, MinHitChance, MaxHitChance) ---
	UPROPERTY(config, EditAnywhere, Category = "Hit", meta = (ClampMin = "0"))
	float BaseHitChance = 1.f;

	UPROPERTY(config, EditAnywhere, Category = "Hit", meta = (ClampMin = "0", ClampMax = "1"))
	float MinHitChance = 0.05f;

	UPROPERTY(config, EditAnywhere, Category = "Hit", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxHitChance = 1.f;

	// --- Damage = max(MinDamage, Power x Atk / Def x DamageScale x Effectiveness x SameType x Crit x Variance) ---
	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float DamageScale = 0.5f;

	/**
	 * Environmental damage = Power x WorldDamageScale x Effectiveness x Variance (traps, status ticks, staff damage).
	 * It keeps world damage on the same scale of numbers as creature attacks when health pools are scaled (ADR-025 §11).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float WorldDamageScale = 1.f;

	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0", ClampMax = "1"))
	float CritChance = 0.0625f;

	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "1"))
	float CritMultiplier = 1.5f;

	/** Multiplier when the attacker has the move's type. */
	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "1"))
	float SameTypeBonus = 1.5f;

	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float VarianceMin = 0.85f;

	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float VarianceMax = 1.f;

	/** Smallest damage of a hit that isn't immune. */
	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float MinDamage = 1.f;

	// --- States ---
	/** F8: how long State.InCombat lasts after the last attack dealt or taken (s). */
	UPROPERTY(config, EditAnywhere, Category = "States", meta = (ClampMin = "0.1"))
	float InCombatDuration = 10.f;

	/** A dead trainer respawns after this long (s). */
	UPROPERTY(config, EditAnywhere, Category = "States", meta = (ClampMin = "0"))
	float RespawnDelay = 3.f;

	/** F7: mana regen tick (s). Read when the regen effect class is built, so it needs a restart. */
	UPROPERTY(config, EditAnywhere, Category = "States", meta = (ClampMin = "0.1", ConfigRestartRequired = true))
	float RegenTickPeriod = 1.f;

	/** Out of combat, the share of MaxHealth that comes back each regen tick (0 = none). PROVISIONAL: 1 % a second. */
	UPROPERTY(config, EditAnywhere, Category = "Regen", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthRegenPerTick = 0.01f;

	// --- Status effects (M4, combate.md §12). PROVISIONAL numbers ---
	/** Seconds between two ticks of Burn and Poison. Read when the effect classes are built, so it needs a restart. */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0.1", ConfigRestartRequired = true))
	float StatusTickPeriod = 1.f;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float BurnSeconds = 6.f;

	/** Damage of one Burn tick (world-style: the power itself, times the type chart and the variance). */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float BurnTickPower = 4.f;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float PoisonSeconds = 8.f;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float PoisonTickPower = 3.f;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float ParalysisSeconds = 5.f;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0.05", ClampMax = "1"))
	float ParalysisSpeedMultiplier = 0.5f;

	/** A paralyzed creature's move fails with this chance. */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0", ClampMax = "1"))
	float ParalysisFailChance = 0.25f;

	/** A fainted trainer comes back this far in front of who last healed its team (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Death", meta = (ClampMin = "0"))
	float RespawnCenterDistance = 180.f;

	/** A move of at most this power only leaves an effect (a status move, Growl): the AI does not repeat it on a target that already has it. */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float EffectOnlyMovePower = 1.f;

	/** Sleep (2026-10-12): the creature barely moves and no move starts; any damage wakes it. */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float SleepSeconds = 6.f;

	/** Freeze: like Sleep, but only Fire damage ends it early. */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float FreezeSeconds = 4.f;

	/** MoveSpeed of a sleeping or frozen creature (a multiplier; the attribute never reaches 0). */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0.01", ClampMax = "1"))
	float HoldSpeedMultiplier = 0.05f;

	/** Confusion: each move fails with this chance and then hurts the creature itself (world damage of ConfusionSelfPower). */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float ConfusionSeconds = 6.f;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0", ClampMax = "1"))
	float ConfusionSelfHitChance = 0.33f;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (ClampMin = "0"))
	float ConfusionSelfPower = 20.f;

	/** A creature stands still this long when it uses a move (its clip plays in place; F11 of 18/10). 0 = never. */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MoveCastHoldSeconds = 0.f;

	/** How long a move marked cast_standing (UPTMoveData::bCastStanding) holds its creature still (s). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float StandingCastHoldSeconds = 0.8f;

	/** Bodies with one of these types never get the status. */
	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (Categories = "Type"))
	FGameplayTagContainer BurnImmuneTypes;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (Categories = "Type"))
	FGameplayTagContainer PoisonImmuneTypes;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (Categories = "Type"))
	FGameplayTagContainer ParalysisImmuneTypes;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (Categories = "Type"))
	FGameplayTagContainer SleepImmuneTypes;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (Categories = "Type"))
	FGameplayTagContainer FreezeImmuneTypes;

	UPROPERTY(config, EditAnywhere, Category = "Status", meta = (Categories = "Type"))
	FGameplayTagContainer ConfusionImmuneTypes;

	// --- Moves (M2 S6, ADR-016). PROVISIONAL numbers; each move's cost, cooldown and range are in moves.csv ---
	/** Moves with Range up to this are melee (UPTGA_MoveMelee) unless their data names a template; longer ones fly. */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MeleeRangeMax = 300.f;

	/** A melee hit lands this long into the clip (s). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MeleeImpactDelay = 0.35f;

	/** A projectile flies at this speed (cm/s): the hit lands after distance / speed. */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "1"))
	float ProjectileSpeed = 1500.f;

	/** Range slack: a creature uses a move when the target is within Range plus this (cm, body to body). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MoveRangeTolerance = 60.f;

	/** After any move, none of the creature's moves may start for this long (s): one move at a time, for the wild
	 *  brain and the player alike (combate.md §9). PROVISIONAL, calibrated with the fight time targets (§10). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MoveGlobalCooldown = 0.75f;

	/** A commanded partner gives up walking to its target after this long (s). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MoveApproachTimeout = 6.f;

	/**
	 * The automatic Attack (ADR-025 §2, Vol. 2 ch. 6): once the player commanded a move at a target, the partner keeps
	 * using its Attack (slot 1) on it by itself, for as long as that target is the player's selected one and alive.
	 * The acceptance battery turns it off in its own process (its steps count every move).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Moves")
	bool bAutoBasicAttack = true;

	/** How often the partner checks whether its Attack is ready (s). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0.05"))
	float AutoAttackInterval = 0.25f;

	// --- The mark on the ground of a shaped move (APTTelegraphFx; engine shapes until the VFX library) ---
	UPROPERTY(config, EditAnywhere, Category = "Moves|Telegraph", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	FSoftObjectPath TelegraphMaterial = FSoftObjectPath(TEXT("/Game/TamerOnline/Materials/Combat/M_PT_Telegraph.M_PT_Telegraph"));

	UPROPERTY(config, EditAnywhere, Category = "Moves|Telegraph", meta = (AllowedClasses = "/Script/Engine.StaticMesh"))
	FSoftObjectPath TelegraphCircleMesh = FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	UPROPERTY(config, EditAnywhere, Category = "Moves|Telegraph", meta = (AllowedClasses = "/Script/Engine.StaticMesh"))
	FSoftObjectPath TelegraphLineMesh = FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube"));

	UPROPERTY(config, EditAnywhere, Category = "Moves|Telegraph", meta = (AllowedClasses = "/Script/Engine.StaticMesh"))
	FSoftObjectPath TelegraphConeMesh = FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone"));

	/** How thick the flat mark is, and how far above the ground it floats (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Moves|Telegraph", meta = (ClampMin = "0.1"))
	float TelegraphThickness = 2.f;

	/** A wild creature only uses a Self move (a heal) below this fraction of its Health. */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0", ClampMax = "1"))
	float WildSelfMoveHealthFraction = 0.5f;

	/** The local cosmetic ball of projectile moves (a Blueprint shell of APTMoveProjectileFx). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (MetaClass = "/Script/PTGameplay.PTMoveProjectileFx"))
	FSoftClassPath MoveProjectileClass;

	// --- Staff debug command limits (the server rejects anything outside them) ---
	UPROPERTY(config, EditAnywhere, Category = "Debug", meta = (ClampMin = "1"))
	float DebugMaxPower = 500.f;

	UPROPERTY(config, EditAnywhere, Category = "Debug", meta = (ClampMin = "1"))
	float DebugMaxBuffMultiplier = 20.f;

	UPROPERTY(config, EditAnywhere, Category = "Debug", meta = (ClampMin = "1"))
	float DebugMaxBuffSeconds = 120.f;

	// --- Fight time targets (combate.md §10; provisional, the user tunes them after playing) ---
	/** The reference fights PT.Gameplay.Combat.FightTime.References estimates from the data. */
	UPROPERTY(config, EditAnywhere, Category = "Fight time")
	TArray<FPTFightTimeReference> FightTimeReferences;

	/** A gated reference fails when its estimate is off its target by more than this fraction (0.2 = +-20 %). */
	UPROPERTY(config, EditAnywhere, Category = "Fight time", meta = (ClampMin = "0", ClampMax = "1"))
	float FightTimeTolerance = 0.2f;

	// --- Hit feedback (Vol. 2 ch. 7.3; cosmetic, local) ---
	/** The camera shakes a little when the player's partner or selected target is hit (PTHitShake). */
	UPROPERTY(config, EditAnywhere, Category = "Hit feedback")
	bool bHitShake = true;

	/** How far the camera moves at the start of the shake (cm, on the screen plane). */
	UPROPERTY(config, EditAnywhere, Category = "Hit feedback", meta = (ClampMin = "0"))
	float HitShakeAmplitude = 5.f;

	/** How long the shake takes to die out (s). */
	UPROPERTY(config, EditAnywhere, Category = "Hit feedback", meta = (ClampMin = "0"))
	float HitShakeSeconds = 0.18f;

	/** Waves per second. */
	UPROPERTY(config, EditAnywhere, Category = "Hit feedback", meta = (ClampMin = "0"))
	float HitShakeFrequency = 22.f;

	/** The damage formula's numbers, as one value for PTDamageMath. */
	FPTDamageTuning MakeTuning() const;
};
