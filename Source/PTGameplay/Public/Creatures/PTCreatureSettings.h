// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureTypes.h"
#include "Engine/DeveloperSettings.h"
#include "PTCreatureSettings.generated.h"

/**
 * Creature numbers (ADR-012, docs/gdd/criaturas.md). Values live in DefaultGame.ini
 * [/Script/PTGameplay.PTCreatureSettings]; the defaults below are placeholders until balancing.
 */
/** What a player that is not a stored character starts with (a stored character always starts with what is stored). */
UENUM()
enum class EPTStartingCreatureMode : uint8
{
	/** Nothing: the first creature is picked in the game. */
	None,
	/** DevStarterSpecies, on DevStarterMaps (the test map and the battery). Never in Shipping. */
	DevStarter,
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Creatures"))
class PTGAMEPLAY_API UPTCreatureSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPTCreatureSettings();

	/** Potential layer (F6): the multiplier per tier, in EPTPotentialTier order (Regular, Good, Great, Perfect). */
	/** An evolution on the screen: how long the old body glows before it changes into the new one (s). */
	UPROPERTY(config, EditAnywhere, Category = "Evolution", meta = (ClampMin = "0"))
	float EvolveRevealSeconds = 2.5f;

	UPROPERTY(config, EditAnywhere, Category = "Potential")
	TArray<float> PotentialMultipliers;

	/** Enhancement layer (F6): each level adds this fraction (0.02 = +2% per level). */
	UPROPERTY(config, EditAnywhere, Category = "Enhancement", meta = (ClampMin = "0"))
	float EnhancementBonusPerLevel = 0.02f;

	/** The cap per enhanced stat (Vol. 2 ch. 15.3: e.g. +10). */
	UPROPERTY(config, EditAnywhere, Category = "Enhancement", meta = (ClampMin = "0", ClampMax = "255"))
	int32 MaxEnhancementLevel = 10;

	/** Creatures a trainer carries (equipe.md). */
	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "1"))
	int32 MaxTeamSize = 6;

	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "1"))
	int32 MaxNicknameLength = 16;

	// --- Presentation (clients only; M2 S4) ---

	/** Cross-fade between two clips (s). */
	UPROPERTY(config, EditAnywhere, Category = "Animation", meta = (ClampMin = "0"))
	float AnimCrossfadeSeconds = 0.2f;

	/** Ground speed (cm/s) from which the Walk clip plays, and from which Run plays. */
	UPROPERTY(config, EditAnywhere, Category = "Animation", meta = (ClampMin = "0"))
	float WalkMinSpeed = 10.f;

	UPROPERTY(config, EditAnywhere, Category = "Animation", meta = (ClampMin = "0"))
	float RunMinSpeed = 350.f;

	/** An idle break plays after this many seconds of idle (random in the range, picked locally). */
	UPROPERTY(config, EditAnywhere, Category = "Animation", meta = (ClampMin = "0"))
	float IdleBreakMinSeconds = 8.f;

	UPROPERTY(config, EditAnywhere, Category = "Animation", meta = (ClampMin = "0"))
	float IdleBreakMaxSeconds = 16.f;

	/** Vitality (CPD) while fainted: a glow that follows HP almost goes out (Vol. 2 ch. 3.2). */
	UPROPERTY(config, EditAnywhere, Category = "Visual", meta = (ClampMin = "0", ClampMax = "1"))
	float FaintVitality = 0.05f;

	/** HitFlash (CPD) stays on this long when a creature takes damage (s; Vol. 2 ch. 2). */
	UPROPERTY(config, EditAnywhere, Category = "Visual", meta = (ClampMin = "0"))
	float HitFlashSeconds = 0.12f;

	/** A fainted body fades away (DitherFade) over its last seconds (s). */
	UPROPERTY(config, EditAnywhere, Category = "Visual", meta = (ClampMin = "0"))
	float BodyFadeSeconds = 1.5f;

	/** Space between the top of the body and its vitals bar (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Visual", meta = (ClampMin = "0"))
	float VitalBarMargin = 30.f;

	// --- Wild creatures, targeting, staff commands (server; M2 S4, ADR-013) ---

	/** A fainted wild creature's body stays this long (s) before it is removed (Vol. 2 ch. 10: 45 to 90 s). */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "0"))
	float FaintDespawnDelay = 60.f;

	/** For this long (s) only the owner of the defeat loots and captures the body; then anyone (Vol. 2 ch. 10: 20 to 30 s). */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "0"))
	float BodyOwnerSeconds = 25.f;

	/** A trainer can select a target this far away (cm, from the trainer's body). */
	UPROPERTY(config, EditAnywhere, Category = "Targeting", meta = (ClampMin = "0"))
	float TargetSelectRange = 1500.f;

	/** A selection is kept until the target is this many times TargetSelectRange away (hysteresis). */
	UPROPERTY(config, EditAnywhere, Category = "Targeting", meta = (ClampMin = "1"))
	float TargetKeepRangeFactor = 1.15f;

	/** How often the server rechecks each selection (s). */
	UPROPERTY(config, EditAnywhere, Category = "Targeting", meta = (ClampMin = "0.05"))
	float TargetCheckInterval = 0.5f;

	/** A selected wild creature turns toward its selector for this long (s). Cosmetic: it never provokes (ADR-013). */
	UPROPERTY(config, EditAnywhere, Category = "Targeting", meta = (ClampMin = "0"))
	float FaceSeconds = 3.f;

	/** Direct control (masmorras.md): a led creature is sent this far ahead (cm), again every LeadRefreshSeconds. */
	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "50"))
	float LeadStepDistance = 400.f;

	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "0.05"))
	float LeadRefreshSeconds = 0.15f;

	/** A led creature stops when its player's direction is this old (s): the client repeats it while the input lasts. */
	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "0.1"))
	float LeadInputTimeout = 0.6f;

	/** The client repeats its direction this often while it does not change (s), and at once when it turns by LeadTurnDegrees. */
	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "0.05"))
	float LeadRepeatSeconds = 0.2f;

	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "1", ClampMax = "90"))
	float LeadTurnDegrees = 8.f;

	/** The dodge of a steered creature (masmorras.md): a dash at this speed (cm/s) with this lift, once every DodgeCooldown (s). PROVISIONAL. */
	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "0"))
	float DodgeSpeed = 1500.f;

	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "0"))
	float DodgeLift = 120.f;

	UPROPERTY(config, EditAnywhere, Category = "Direct control", meta = (ClampMin = "0"))
	float DodgeCooldown = 2.5f;

	/** The body of a wild creature spawned without a zone (PTSpawnCreature): a creature Blueprint shell. */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (MetaClass = "/Script/PTGameplay.PTCreatureCharacter"))
	FSoftClassPath WildCreatureClass;

	/** PTSpawnCreature: the most creatures per command, and how far in front of the trainer they appear (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Debug", meta = (ClampMin = "1"))
	int32 DebugMaxSpawnCount = 5;

	UPROPERTY(config, EditAnywhere, Category = "Debug", meta = (ClampMin = "0"))
	float DebugSpawnDistance = 400.f;

	// --- The partner (server; M2 S5, Vol. 2 ch. 6). PROVISIONAL numbers until playtests ---

	/** The partner's brain (ST_PT_Partner, built by Tools/unreal/m2s5_partner_assets.py). Off or missing: plan B. */
	UPROPERTY(config, EditAnywhere, Category = "Partner")
	TSoftObjectPtr<class UStateTree> PartnerStateTree;

	UPROPERTY(config, EditAnywhere, Category = "Partner")
	bool bPartnerUsesStateTree = true;

	/** Follow (book 6.2): start walking at this distance from the trainer, stop at this one (hysteresis; cm). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowStartDistance = 350.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowStopDistance = 180.f;

	/** A new path only when the trainer moved this far since the last one (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowRepathDistance = 100.f;

	/** The rescue teleport beyond this distance (cm), or after walking this long without getting closer (s). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowTeleportDistance = 2500.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowStuckSeconds = 3.f;

	/** The plan-B component's update interval (s). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0.02"))
	float FollowInterval = 0.1f;

	/** A fainted partner goes back to its ball after this long (s; book 6.1: about a second). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerFaintRecallDelay = 1.f;

	/** A released partner appears this far beside its trainer (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerReleaseOffset = 150.f;

	// --- The ball of a release and a recall (cosmetic, clients only; the user's night block 7, PROVISIONAL) ---
	/** The local cosmetic ball, flash and beam (a Blueprint shell of APTBallFx). */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball", meta = (MetaClass = "/Script/PTGameplay.PTBallFx"))
	FSoftClassPath BallFxClass;

	/** The throw from the trainer's hand to the creature's spot (s). The partner's body shows when the ball lands. */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball", meta = (ClampMin = "0"))
	float BallThrowSeconds = 0.35f;

	/** How high above the straight line the throw peaks (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball", meta = (ClampMin = "0"))
	float BallArcHeight = 120.f;

	/** The ball opens on the ground: it swells and a flash grows and fades (s). */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball", meta = (ClampMin = "0"))
	float BallOpenSeconds = 0.35f;

	/** The recall beam from the creature back to the ball (s). */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball", meta = (ClampMin = "0"))
	float BallRecallSeconds = 0.45f;

	/** The flash at its largest, as a multiple of the creature's half height. */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball", meta = (ClampMin = "0"))
	float BallFlashScale = 1.2f;

	/** The recall beam at its thickest (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball", meta = (ClampMin = "0"))
	float BallBeamWidth = 12.f;

	/** The trainer's hand: this socket of the body mesh if it exists, else BallHandOffset from the body (local space, cm). */
	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball")
	FName BallHandSocket = TEXT("hand_r");

	UPROPERTY(config, EditAnywhere, Category = "Partner|Ball")
	FVector BallHandOffset = FVector(30.f, 25.f, 20.f);

	/** Night block 4 (PROVISIONAL): beyond FollowCatchUpDistance (cm) the partner walks at FollowCatchUpSpeedScale x to
	 *  come back; beyond FollowScreenDistance for FollowOffscreenSeconds it teleports (never off screen for long); with
	 *  its trainer's target selected it walks to PartnerEngageDistance from it instead of following. */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowCatchUpDistance = 700.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "1"))
	float FollowCatchUpSpeedScale = 1.6f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowScreenDistance = 1200.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float FollowOffscreenSeconds = 3.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerEngageDistance = 200.f;

	/** Stay (Vol. 2 ch. 6.3, PROVISIONAL): a partner told to stay is left where it is until its trainer is farther
	 *  than this (cm); then the order ends by itself and it comes back. */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerStayMaxDistance = 2500.f;

	/** The party bar (equipe.md §2): seconds between two swaps; none when the partner has fainted since. PROVISIONAL. */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerSwapCooldown = 5.f;

	/** Outside Shipping: a trainer with an empty team gets one record of this species at login (M2 decision 3). 0 = none. */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	int32 DevStarterSpecies = 4;

	UPROPERTY(config, EditAnywhere, Category = "Starter")
	EPTStartingCreatureMode StartingCreatureMode = EPTStartingCreatureMode::DevStarter;

	/** Short map names where DevStarter applies (L_Dev). Empty = every map. */
	UPROPERTY(config, EditAnywhere, Category = "Starter")
	TArray<FString> DevStarterMaps;

	/** The species a new character picks its first creature from, each beating the one before it (PTStarter::RivalPick). */
	UPROPERTY(config, EditAnywhere, Category = "Starter")
	TArray<int32> StarterSpecies;

	/** A first creature is only given up to this trainer level. */
	UPROPERTY(config, EditAnywhere, Category = "Starter", meta = (ClampMin = "1"))
	int32 StarterMaxTrainerLevel = 1;

	/** How far from the one who offers starters the choice is still accepted (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Starter", meta = (ClampMin = "100"))
	float StarterAccessDistance = 500.f;

	// --- The wild brain (server; M2 S7, Vol. 2 ch. 8). PROVISIONAL numbers until playtests ---

	/** The wild creatures' brain (ST_PT_Wild, built by Tools/unreal/m2s7_wild_assets.py). Off or missing: plan B. */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI")
	TSoftObjectPtr<class UStateTree> WildStateTree;

	UPROPERTY(config, EditAnywhere, Category = "Wild AI")
	bool bWildUsesStateTree = true;

	/** An Aggressive creature (a Leader, ADR-019) attacks whoever comes this close (cm). Normal wild ones are Passive. */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float AggroRadius = 1000.f;

	/**
	 * Spawn zones may make Leaders (their tables' LeaderChance). The acceptance battery turns this off in its own
	 * process: a zone's Leader that follows a bot home breaks scripted steps that have nothing to do with it. The roll
	 * still happens, so the zone's random sequence is the same either way.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI")
	bool bSpawnZoneLeaders = true;

	/** A target more than this above or below (cm, about one floor) doesn't exist for the creature (book 8.2). */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float MaxTargetHeightDelta = 250.f;

	/** Beyond this distance from home (cm), or this long without using a move (s), the creature gives up and returns. */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float LeashRadius = 1500.f;

	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float LeashSeconds = 12.f;

	/** How often a wild creature thinks (s): looks for targets, picks a move. */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0.05"))
	float WildThinkInterval = 0.25f;

	/** Idle wild creatures stroll (the user's night block 2): to a random reachable point this far from home (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float WanderRadius = 400.f;

	/** Between two strolls they pause this long (s, random in the range); idle actions play while they stand. */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float WanderPauseMin = 2.f;

	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float WanderPauseMax = 6.f;

	/** Strolling speed as a fraction of MoveSpeed (the walk clip, not the run). */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0.05", ClampMax = "1"))
	float WanderSpeedScale = 0.4f;

	/** Home is reached within this distance (cm); the creature then heals to full. */
	UPROPERTY(config, EditAnywhere, Category = "Wild AI", meta = (ClampMin = "0"))
	float HomeArriveDistance = 120.f;

	// --- Variants (Vol. 2 ch. 9, ADR-019). PROVISIONAL numbers until playtests ---

	/** A Leader's Variant layer (ADR-005): MaxHealth, and Attack and SpAttack, are multiplied by these. */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float LeaderHealthMultiplier = 1.5f;

	/** A mini-boss (Vol. 2 ch. 9: "x3 health, x1.5 damage, in data"). */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float MiniBossHealthMultiplier = 3.f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float MiniBossOffenseMultiplier = 1.5f;

	/**
	 * A wild shiny (balanceamento.md: "when one appears it has to be very hard to defeat"): MaxHealth, and Attack and
	 * SpAttack, are multiplied by these on top of its variant's. PROVISIONAL numbers.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float ShinyWildHealthMultiplier = 5.f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float ShinyWildOffenseMultiplier = 2.f;

	/** A caught shiny stays a little stronger than a common one of its species, never as strong as it was wild. */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float ShinyPartnerHealthMultiplier = 1.15f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float ShinyPartnerOffenseMultiplier = 1.1f;

	/** How many moves of its species' list, beyond the starting ones, a mini-boss and a Shadow captain use (PROVISIONAL). */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "0"))
	int32 BossExtraMoves = 1;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "0.1"))
	float MiniBossVisualScale = 1.35f;

	/** The Shadow captain: "corrupted: far bigger stats". */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float CaptainShadowHealthMultiplier = 4.f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float CaptainShadowOffenseMultiplier = 1.75f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "0.1"))
	float CaptainShadowVisualScale = 1.25f;

	/** An Ancient boss: made for many players of many guilds together (PROVISIONAL numbers). */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float AncientHealthMultiplier = 300.f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float AncientOffenseMultiplier = 3.f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "0.1"))
	float AncientVisualScale = 2.5f;

	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float LeaderOffenseMultiplier = 1.25f;

	/** A Leader's body is drawn this much bigger (from the feet; the capsule doesn't change). */
	UPROPERTY(config, EditAnywhere, Category = "Variants", meta = (ClampMin = "1"))
	float LeaderVisualScale = 1.2f;

	/**
	 * Every creature's body is drawn this much bigger than its species' model scale (the owner, 26/10: "they look small";
	 * from the feet, the capsule doesn't change). A look only: no hit, range or distance reads it.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Visuals", meta = (ClampMin = "0.5", ClampMax = "3"))
	float BodyVisualScale = 1.f;

	// --- Capture (M4, Vol. 2 ch. 11, docs/gdd/captura.md). PROVISIONAL numbers until playtests ---

	/** A ball reaches a fainted body this far from the trainer (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureRange = 1200.f;

	/** The body is on the trainer's level within this height (cm); beyond it the ball isn't thrown (the owner, 18/10). 0 = any. */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureMaxHeightDelta = 200.f;

	/** Where the clear-way test starts above the trainer's middle (cm); it ends half as high above the body. */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureSightHeight = 60.f;

	/**
	 * With the mouse, the ball key first turns the cursor into an aim and the click picks the fainted body (the user,
	 * 2026-10-18: an area move leaves several). Gamepad and touch throw at the focused body. The battery's bots turn it
	 * off: they press the key and expect the throw.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Capture")
	bool bBallAimWithMouse = true;

	/** Seconds between two throws of one player. */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureCooldown = 1.f;

	/** The chance is clamped to these (the book: 0.01 to 0.95). */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0", ClampMax = "1"))
	float CaptureMinChance = 0.01f;

	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0", ClampMax = "1"))
	float CaptureMaxChance = 0.95f;

	/** The trainer's bonus factor (events, VIP, later); 1 = none. */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureTrainerBonus = 1.f;

	/**
	 * A shiny is this much harder to catch. The book said about 0.2 to 0.3; the owner asked for about 8 % where a
	 * common catch rate of 0.6 gave 15 % (ADR-032): 0.13.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureShinyMultiplier = 0.13f;

	/** The chance factor at 0 Health (1 at full Health, linear in between). Neutral: a ball only reaches a fainted body. */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureLowHealthMultiplier = 1.f;

	/** The chance factor when the body fainted with a status effect on it. Neutral until decided. */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureStatusMultiplier = 1.f;

	/** How likely each potential tier is for each stat of a caught creature: Regular, Good, Great, Perfect. */
	UPROPERTY(config, EditAnywhere, Category = "Capture")
	TArray<float> CapturePotentialWeights = { 60.f, 28.f, 10.f, 2.f };

	/** A capture shakes this many times; a failure breaks before the last one. */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "1"))
	int32 CaptureMaxShakes = 3;

	/** After the flight (BallThrowSeconds): the body goes into the ball (s). */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureAbsorbSeconds = 0.4f;

	/** One shake of the ball (s). */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "0"))
	float CaptureShakeSeconds = 0.55f;

	/** Creatures the creature depot holds (the seventh caught goes there; the depot's own stage sets the real number). */
	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "1"))
	int32 CreatureDepotSize = 120;

	/** The Potential layer multiplier for a tier (1 if the table is short). */
	float GetPotentialMultiplier(EPTPotentialTier Tier) const;

	/** The Enhancement layer multiplier for a level (clamped to MaxEnhancementLevel). */
	float GetEnhancementMultiplier(int32 Level) const;
};
