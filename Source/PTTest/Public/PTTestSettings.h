// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "PTTestSettings.generated.h"

/** A staff command the demoted bot sends, and the Net.Action.* tag the server must reject it under. */
USTRUCT()
struct FPTTestStaffCommand
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Staff")
	FString Command;

	UPROPERTY(config, EditAnywhere, Category = "Staff", meta = (Categories = "Net.Action"))
	FGameplayTag Action;
};

/**
 * Values for the acceptance battery (dev/test only, docs/pipeline/acceptance-battery.md). DefaultGame.ini
 * [/Script/PTTest.PTTestSettings]. Every timing tolerance, timeout and threshold lives here, so a flaky check is tuned
 * in data and the code holds no design numbers. Rate-limit expectations come from UPTNetSettings, not from here.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Acceptance Battery"))
class PTTEST_API UPTTestSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// --- Launch (read by Tools/test/Run-Acceptance.ps1, which starts the processes) ---
	/** The runner starts the server, waits until it listens, then one bot at a time, this far apart (s). */
	UPROPERTY(config, EditAnywhere, Category = "Launch", meta = (ClampMin = "0"))
	float LaunchStaggerSeconds = 5.f;

	/** A process that hasn't loaded the PTTest module after this long is hung: it is killed and started once more (s). */
	UPROPERTY(config, EditAnywhere, Category = "Launch", meta = (ClampMin = "10"))
	float StartupHangSeconds = 120.f;

	/** How long the server may take, once PTTest is loaded, to load the map and listen (s). */
	UPROPERTY(config, EditAnywhere, Category = "Launch", meta = (ClampMin = "10"))
	float ServerReadySeconds = 300.f;

	/** Below this much free RAM the runner warns before each scenario run: something else is using the memory (GB). */
	UPROPERTY(config, EditAnywhere, Category = "Launch", meta = (ClampMin = "0"))
	float MinFreeRamGB = 12.f;

	// --- Run ---
	/** How long the server waits for the 3 bots to connect and say hello (s). Covers a staggered start with one retry. */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "1"))
	float ConnectTimeout = 420.f;

	/** A bot that isn't connected yet (it started before the server listened) retries -PTServer this often (s). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "1"))
	float ConnectRetrySeconds = 10.f;

	/** A step's default time limit (s). The bots stop polling their checks this much earlier (ClientTimeoutMargin). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "1"))
	float StepTimeout = 30.f;

	/** Per-step limits that differ from StepTimeout, by step name (s). */
	UPROPERTY(config, EditAnywhere, Category = "Run")
	TMap<FName, float> StepTimeouts;

	/** The bots give up on a step's checks this long before the server does, so their report still arrives (s). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0"))
	float ClientTimeoutMargin = 5.f;

	/** Wait after a step's checks all passed before the next step starts (replication settles) (s). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0"))
	float StepSettleTime = 1.f;

	/** The server waits this long after "done" so the bots exit first (s). */
	UPROPERTY(config, EditAnywhere, Category = "Run", meta = (ClampMin = "0"))
	float ExitDelay = 8.f;

	// --- Bots ---
	/** Body id each bot picks (bot 1, 2, 3): M, F, M in the M1 catalog. */
	UPROPERTY(config, EditAnywhere, Category = "Bots")
	TArray<int32> BotBodies = { 1, 2, 1 };

	/** A walk target counts as reached inside this distance (cm, 2D). */
	UPROPERTY(config, EditAnywhere, Category = "Bots", meta = (ClampMin = "1"))
	float ArriveRadius = 60.f;

	/** A walk gives up after this long (s). */
	UPROPERTY(config, EditAnywhere, Category = "Bots", meta = (ClampMin = "1"))
	float WalkTimeout = 20.f;

	// --- 1.1 Relevance ---
	/** Bot 3's body cull distance during the relevance step only (cm). The 40 m map is smaller than the default. */
	UPROPERTY(config, EditAnywhere, Category = "Relevance", meta = (ClampMin = "100"))
	float RelevanceCullDistance = 1200.f;

	/** Where bot 3 walks to leave relevance (world, cm). */
	UPROPERTY(config, EditAnywhere, Category = "Relevance")
	FVector RelevanceFarPoint = FVector(1700.f, 1700.f, 0.f);

	/** How long bot 3 stays away; more than the engine's RelevantTimeout (5 s) so the channel closes (s). */
	UPROPERTY(config, EditAnywhere, Category = "Relevance", meta = (ClampMin = "0"))
	float RelevanceHoldSeconds = 9.f;

	// --- 1.2 Movement ---
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "1"))
	float WalkSeconds = 10.f;

	/** Side of the square each bot walks around its own start (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "50"))
	float WalkSquareSize = 400.f;

	// Corrections are counted on the owning bot and only when real (an error above 0); echoes for moves already in
	// flight don't count. The server's flagged-move count is written to server.json as a diagnostic only.

	/** WalkClean (the run's lag, no loss): real corrections allowed. 0 catches any client/server mismatch. */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	int32 MaxCleanWalkCorrections = 0;

	/** Walk (the run's lag and loss): real corrections allowed; a lost move at a turn costs one. */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	int32 MaxWalkCorrections = 5;

	/** Walk: the largest error any one of those corrections may have (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float MaxWalkCorrectionError = 10.f;

	/** The move speed buff (PTBuff MoveSpeed <Multiplier> <Seconds>), run without loss, and its allowed real
	 *  corrections: the client can't predict a server-side speed change, so a transition may cost one. */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float BuffMultiplier = 2.f;

	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float BuffSeconds = 5.f;

	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	int32 MaxBuffCorrections = 2;

	/** The emulated round trip must land inside this range (ms): proves the lag is applied. */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float PingMinMs = 110.f;

	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float PingMaxMs = 240.f;

	// --- 1.4 Emote ---
	/** Presses in the mash; the server's Emote burst says how many may play. */
	UPROPERTY(config, EditAnywhere, Category = "Emote", meta = (ClampMin = "1"))
	int32 EmoteMashPresses = 5;

	/** Wait for the emote bucket to refill one token before the cancel test (s). */
	UPROPERTY(config, EditAnywhere, Category = "Emote", meta = (ClampMin = "0"))
	float EmoteRefillWait = 3.f;

	/** The emote plays this long before the bot moves to cancel it (s); observers need to see it start first. */
	UPROPERTY(config, EditAnywhere, Category = "Emote", meta = (ClampMin = "0"))
	float EmoteHoldBeforeCancel = 0.7f;

	/** How far a rate-limit count may be from the exact expectation (packet loss can spread a mash). */
	UPROPERTY(config, EditAnywhere, Category = "Emote", meta = (ClampMin = "0"))
	int32 RateLimitTolerance = 1;

	// --- 1.5 Appearance ---
	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	FString DyeRegion = TEXT("Body");

	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	int32 DyeIndex = 40;

	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	int32 SkinIndex = 3;

	/** The Suit: an outfit over several slots. */
	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	int32 OutfitId = 4;

	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	int32 OutfitSlotCount = 3;

	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	int32 SecondBodyId = 2;

	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	FString LookLayer = TEXT("Transform");

	UPROPERTY(config, EditAnywhere, Category = "Appearance")
	int32 LookId = 1;

	// --- 1.6 Damage, death, respawn ---
	UPROPERTY(config, EditAnywhere, Category = "Damage")
	float DamagePower = 30.f;

	UPROPERTY(config, EditAnywhere, Category = "Damage")
	FString DamageType = TEXT("Fire");

	/** Must not exceed UPTCombatSettings::DebugMaxPower (the server would reject it as Invalid); checked at start. */
	UPROPERTY(config, EditAnywhere, Category = "Damage")
	float LethalDamagePower = 500.f;

	UPROPERTY(config, EditAnywhere, Category = "Damage")
	FString LethalDamageType = TEXT("Normal");

	/** Respawn must come within UPTCombatSettings::RespawnDelay plus this (s). */
	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float RespawnTolerance = 2.f;

	/** A dead body may drift this far while its player pushes move input (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float DeadMoveTolerance = 30.f;

	/** How long the dead bot pushes move input (s); shorter than the respawn delay. */
	UPROPERTY(config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float DeadMoveSeconds = 0.8f;

	// --- 1.7 Interaction ---
	UPROPERTY(config, EditAnywhere, Category = "Interaction")
	FString SignLabel = TEXT("Sign_Dev");

	UPROPERTY(config, EditAnywhere, Category = "Interaction")
	FString ChestLabel = TEXT("Chest_Dev");

	UPROPERTY(config, EditAnywhere, Category = "Interaction")
	FString FarChestLabel = TEXT("Chest_Far");

	/** The bots stop this far from an interaction point, on the side they come from (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "10"))
	float ApproachDistance = 120.f;

	/** How long an answer to an interaction may take (s). */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "0"))
	float InteractAnswerTimeout = 3.f;

	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "1"))
	int32 InteractMashPresses = 8;

	/** Wait for the Interact bucket to refill before PTTestInteractFarthest (s). */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "0"))
	float InteractRefillWait = 2.5f;

	// --- 1.8 Staff gate and rate limits ---
	/** Every debug command, sent once by the demoted bot; each must come back Invalid under its tag. */
	UPROPERTY(config, EditAnywhere, Category = "Staff")
	TArray<FPTTestStaffCommand> StaffGateCommands;

	/** Gap between the demoted bot's commands (s); keeps each under its own bucket. */
	UPROPERTY(config, EditAnywhere, Category = "Staff", meta = (ClampMin = "0"))
	float StaffCommandGap = 0.3f;

	/** The two mashed debug commands (one per bot) and their tags. */
	UPROPERTY(config, EditAnywhere, Category = "Staff")
	FPTTestStaffCommand HealMash;

	UPROPERTY(config, EditAnywhere, Category = "Staff")
	FPTTestStaffCommand DyeMash;

	UPROPERTY(config, EditAnywhere, Category = "Staff", meta = (ClampMin = "1"))
	int32 DebugMashCount = 6;

	// --- 2.1 Team (M2 S2): creature records, owner only ---
	/** The species bot 1 gives itself (PTGiveCreature), TeamGiveCount times. */
	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "1"))
	int32 TeamGiveSpecies = 4;

	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "1"))
	int32 TeamGiveCount = 2;

	/** A species id that doesn't exist: the server must refuse it as Invalid. */
	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "1"))
	int32 TeamUnknownSpecies = 999;

	/** Gap between bot 1's commands (s); keeps them under the GiveCreature bucket. */
	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "0"))
	float TeamCommandGap = 0.6f;

	/** How long the other bots wait before checking they received nothing (s). */
	UPROPERTY(config, EditAnywhere, Category = "Team", meta = (ClampMin = "0"))
	float TeamSettleWait = 4.f;

	/** Movement corrections logged while the bot ran below this frame rate are not counted (logged as "ignored for low
	 * fps"): a starved background bot is corrected for its own hitches, not for the network code (M2 S4). */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float CorrectionMinFps = 15.f;

	// --- 2.3 Target (M2 S4): wild creatures, target selection, faint, the dev spawn zone (ADR-013) ---
	/** The species bot 1 spawns in front of itself (PTSpawnCreature), selects and knocks out (PTDamageTarget). */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "1"))
	int32 TargetSpawnSpecies = 4;

	/** PTDamageTarget power: low enough that the species takes several hits (the step checks >= 2). */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "1"))
	float TargetDamagePower = 30.f;

	/** Bot 1 hits until the creature faints, at most this many times. */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "2"))
	int32 TargetDamageMaxHits = 8;

	/** Gap between bot 1's commands (s). */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "0"))
	float TargetCommandGap = 0.8f;

	/** How far from bot 1 its spawned creature is looked for (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "0"))
	float TargetSearchRadius = 900.f;

	/** After the faint: wait for the body to be removed (BatteryBodyLifetime plus a margin, s). */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "0"))
	float TargetDespawnWait = 22.f;

	/**
	 * The battery's server shortens UPTCreatureSettings::FaintDespawnDelay to this (s), so "the body is removed" can be
	 * checked without waiting a minute; long enough for the capture step's two throws.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "1"))
	float BatteryBodyLifetime = 20.f;

	// --- 4.5 Shapes (M4): an area move and a move on itself ---
	/** The Area move and the Self move the bot's partner gets (moves.csv), and the slots (1-6) they go in. */
	UPROPERTY(config, EditAnywhere, Category = "Shapes", meta = (ClampMin = "1"))
	int32 ShapeAreaMove = 7;

	UPROPERTY(config, EditAnywhere, Category = "Shapes", meta = (ClampMin = "1"))
	int32 ShapeSelfMove = 9;

	UPROPERTY(config, EditAnywhere, Category = "Shapes", meta = (ClampMin = "1", ClampMax = "6"))
	int32 ShapeAreaSlot = 3;

	UPROPERTY(config, EditAnywhere, Category = "Shapes", meta = (ClampMin = "1", ClampMax = "6"))
	int32 ShapeSelfSlot = 4;

	/** The Area move's radius (moves.csv shape_size): the trainer must stand this close to the target (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Shapes", meta = (ClampMin = "1"))
	float ShapeAreaRadius = 300.f;

	// --- 4.7 MoveUpgrade (M4): points, a path, the equipped moves, a refund ---
	/** The two moves of the bot's lead the step works with (moves.csv): the one it upgrades and the one it swaps with. */
	UPROPERTY(config, EditAnywhere, Category = "MoveUpgrade", meta = (ClampMin = "1"))
	int32 UpgradeMove = 1;

	UPROPERTY(config, EditAnywhere, Category = "MoveUpgrade", meta = (ClampMin = "1"))
	int32 UpgradeOtherMove = 2;

	/** The trainer level for the step: with the bonus point below it gives exactly three points. */
	UPROPERTY(config, EditAnywhere, Category = "MoveUpgrade", meta = (ClampMin = "1"))
	int32 UpgradeTrainerLevel = 4;

	/** Step 4.10 Panels: the move used through the moves panel (the lead knows it at PanelTrainerLevel, off slot 1). */
	UPROPERTY(config, EditAnywhere, Category = "Moves")
	int32 PanelMove = 7;

	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "1"))
	int32 PanelTrainerLevel = 12;

	/** Step 4.11 PartnerOrders: how far bot 1 walks from its staying partner (cm; beyond the follow's start distance). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float OrderWalkDistance = 800.f;

	/** Step 4.11: how far a staying partner may drift (cm), and how long the automatic Attack is watched (s). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float OrderStayDrift = 60.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float OrderAutoSeconds = 6.f;

	/** Step 4.12 Contested: the owner's time on a body in this step (s; the game's is longer than the battery's bodies last). */
	UPROPERTY(config, EditAnywhere, Category = "Loot", meta = (ClampMin = "1"))
	float ContestOwnerSeconds = 6.f;

	/** Money given for the refund. */
	UPROPERTY(config, EditAnywhere, Category = "MoveUpgrade", meta = (ClampMin = "0"))
	int32 UpgradeMoney = 1000;

	// --- 4.6 Evolve (M4): a stone on a creature of the team ---
	/** The species that evolves, the stone (items.csv), the species it becomes and the trainer level the data asks. */
	UPROPERTY(config, EditAnywhere, Category = "Evolve", meta = (ClampMin = "1"))
	int32 EvolveFromSpecies = 4;

	UPROPERTY(config, EditAnywhere, Category = "Evolve", meta = (ClampMin = "1"))
	int32 EvolveToSpecies = 5;

	UPROPERTY(config, EditAnywhere, Category = "Evolve", meta = (ClampMin = "1"))
	int32 EvolveStoneItem = 20;

	UPROPERTY(config, EditAnywhere, Category = "Evolve", meta = (ClampMin = "1"))
	int32 EvolveTrainerLevel = 20;

	// --- 4.4 Capture (M4): a ball at a fainted body ---
	/** The ball (items.csv). */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "1"))
	int32 CaptureBallItem = 10;

	/** How long a throw's answer may take (the sequence plus the network, s). */
	UPROPERTY(config, EditAnywhere, Category = "Capture", meta = (ClampMin = "1"))
	float CaptureAnswerTimeout = 8.f;

	/** A standing creature's lowest bone must be this close to its capsule's bottom (cm; the S4 floor bug). */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "0"))
	float TargetFootTolerance = 10.f;

	/** The dev spawn zone keeps this many creatures alive (DA_PT_Spawn_DevTestArea MaxAlive). */
	UPROPERTY(config, EditAnywhere, Category = "Target", meta = (ClampMin = "0"))
	int32 TargetZoneAlive = 5;

	// --- 2.4 Partner (M2 S5): release, follow, recall with write-back, faint, heal ---
	/** Bot 1 walks this far (cm) with its partner out, then waits PartnerSettleSeconds for it to catch up. */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerWalkDistance = 600.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerSettleSeconds = 3.f;

	/** After the walk the partner must be within FollowStartDistance plus this margin of bot 1 (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerFollowMargin = 60.f;

	/** PTDamagePartner power, sent until the partner faints (at most PartnerDamageMaxHits). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "1"))
	float PartnerDamagePower = 300.f;

	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "1"))
	int32 PartnerDamageMaxHits = 5;

	/** Gap between bot 1's commands and presses (s). */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "0"))
	float PartnerCommandGap = 1.2f;

	// --- 2.5 Moves (M2 S6): Skills on the selected target, MP cost, cooldown and no-target refusals ---
	/** Gap between bot 1's commands (s). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MovesCommandGap = 1.f;

	/** Skill 1 is pressed until the target is hurt (accuracy may miss), at most this many times, this far apart (s). */
	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "1"))
	int32 MovesMaxTries = 4;

	UPROPERTY(config, EditAnywhere, Category = "Moves", meta = (ClampMin = "0"))
	float MovesTryGap = 2.5f;

	// --- 2.6 Wild (M2 S7): an Aggressive creature fights the partner, never the covered trainer; the leash ---
	/** The species bot 1 spawns (Aggressive in the data). */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1"))
	int32 WildSpecies = 6;

	/** The partner must be hit within this long of the spawn (s). */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1"))
	float WildHitTimeout = 15.f;

	/** Bot 1 runs here (L_Dev): beyond the creature's LeashRadius and AggroRadius from bot 1's start, within the
	 *  TargetSelectRange, and away from the dev zone. */
	UPROPERTY(config, EditAnywhere, Category = "Wild")
	FVector WildEscapePoint = FVector(-1700.f, -1700.f, 0.f);

	/** Bots 2 and 3 wait here (L_Dev), beyond every AggroRadius, so the wild creature can only pick bot 1's side. */
	UPROPERTY(config, EditAnywhere, Category = "Wild")
	FVector WildBystanderPoint = FVector(1700.f, 1700.f, 0.f);

	/** One staff world-damage hit before the escape (never provokes), so the heal at home can be seen. */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1"))
	float WildHurtPower = 30.f;

	/** After the recall, bot 1 stays this long (s) so the creature picks it before it runs. */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "0"))
	float WildChaseSeconds = 3.f;

	/** "It chased": seen this far (cm) from where bot 1 found it. "It is back": within WildBackDistance (cm) again. */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "0"))
	float WildChaseDistance = 800.f;

	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "0"))
	float WildBackDistance = 450.f;

	/** After a hit, the attacker's front must point at its target within this angle (degrees; hotfix 2026-10-05). */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1", ClampMax = "180"))
	float FacingMaxAngle = 35.f;

	/** Bot 1 cleans the wild creature up from this far from where it found it (cm): inside TargetSelectRange. */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "0"))
	float WildFinishDistance = 1200.f;

	/** 2.4: the damage bot 1 does to itself before the heal (PTDamageSelf), to see the trainer healed too. */
	UPROPERTY(config, EditAnywhere, Category = "Partner", meta = (ClampMin = "1"))
	float PartnerSelfDamage = 20.f;

	// --- 3.1 Items (M3, ADR-021): items and money reach their owner only; moves are validated ---
	/** The stackable item bot 1 gives itself (items.csv) and how many. */
	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "1"))
	int32 ItemsStackItem = 1;

	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "1"))
	int32 ItemsStackCount = 15;

	/** A backpack item (items.csv). */
	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "1"))
	int32 ItemsBackpackItem = 30;

	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "1"))
	int64 ItemsMoney = 1500;

	// --- 3.2 ItemsFlow (M3): reward, full bag, overflow to the mail, the depot, the claim ---
	/** A non-stackable item (items.csv) and how many bot 1 is granted: more than its bag and backpack hold. */
	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "1"))
	int32 ItemsUniqueItem = 40;

	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "1"))
	int32 ItemsUniqueCount = 30;

	/** The test depot point's label in L_Dev (Tools/unreal/m3_test_healer.py). */
	UPROPERTY(config, EditAnywhere, Category = "Items")
	FString ItemsDepotLabel = TEXT("Npc_TestDepot");

	/** How many items bot 1 stores in the depot to make room. */
	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "1"))
	int32 ItemsStoreCount = 6;

	// --- 4.1 Loot (M4): the owner of a defeat gets the drops ---
	/** The item the step makes sure drops (drops.csv has it for TargetSpawnSpecies): the server picks a seed for it. */
	UPROPERTY(config, EditAnywhere, Category = "Loot", meta = (ClampMin = "1"))
	int32 LootItem = 50;

	/** Step 4.12 Contested: its bodies always carry LootItem and this second item, one of each (a fixture sheet: the step needs two lines whatever the game's drop numbers are). */
	UPROPERTY(config, EditAnywhere, Category = "Loot", meta = (ClampMin = "1"))
	int32 ContestSecondItem = 1;

	/** The wild creature is weakened with world damage (no kill credit) until its HP is below this fraction. */
	UPROPERTY(config, EditAnywhere, Category = "Loot", meta = (ClampMin = "0.05", ClampMax = "1"))
	float LootWeakenFraction = 0.3f;

	/** World damage per weakening hit (PTDamageTarget). */
	UPROPERTY(config, EditAnywhere, Category = "Loot", meta = (ClampMin = "1"))
	float LootWeakenPower = 12.f;

	// --- 4.2 UseItem (M4): a potion on the active creature ---
	/** A Health potion, a Mana potion and an item with no use (items.csv). */
	UPROPERTY(config, EditAnywhere, Category = "UseItem", meta = (ClampMin = "1"))
	int32 UseHealthItem = 1;

	UPROPERTY(config, EditAnywhere, Category = "UseItem", meta = (ClampMin = "1"))
	int32 UseManaItem = 3;

	UPROPERTY(config, EditAnywhere, Category = "UseItem", meta = (ClampMin = "1"))
	int32 UseUselessItem = 50;

	/** The damage bot 1 does to its partner first (PTDamagePartner). */
	UPROPERTY(config, EditAnywhere, Category = "UseItem", meta = (ClampMin = "1"))
	float UseHurtPower = 25.f;

	/** 4.15 Surf: the dev pool's middle (m10_dev_field_pieces.py), a species with Surf and the trainer level it needs. */
	UPROPERTY(config, EditAnywhere, Category = "Surf")
	FVector SurfPool = FVector(-1300.f, -900.f, 0.f);

	UPROPERTY(config, EditAnywhere, Category = "Surf", meta = (ClampMin = "1"))
	int32 SurfSpecies = 9;

	UPROPERTY(config, EditAnywhere, Category = "Surf", meta = (ClampMin = "1"))
	int32 SurfTrainerLevel = 50;

	/** 4.18 Mount: a species that carries and flies (species.csv capabilities Fly|Ride) and where the bot flies to. */
	UPROPERTY(config, EditAnywhere, Category = "Mount", meta = (ClampMin = "1"))
	int32 FlyerSpecies = 18;

	UPROPERTY(config, EditAnywhere, Category = "Mount")
	FVector FlyTo = FVector(600.f, -900.f, 0.f);

	/** 4.16 ChoiceChest and 4.17 Mirror: where a bot stands to use them (between the dev chests and the mirror, which block). */
	UPROPERTY(config, EditAnywhere, Category = "Field")
	FVector ChoiceChestStand = FVector(-420.f, -650.f, 0.f);

	UPROPERTY(config, EditAnywhere, Category = "Field")
	FName ChoiceGroup = TEXT("LakeVault");

	UPROPERTY(config, EditAnywhere, Category = "Field")
	FVector MirrorStand = FVector(-470.f, -650.f, 0.f);

	/** 6.3 Megaphone: the simple megaphone and the region's (items.csv; UPTMegaphoneSettings::Tiers). */
	UPROPERTY(config, EditAnywhere, Category = "Megaphone", meta = (ClampMin = "1"))
	int32 MegaphoneSimpleItem = 7;

	UPROPERTY(config, EditAnywhere, Category = "Megaphone", meta = (ClampMin = "1"))
	int32 MegaphoneRegionItem = 8;

	/** 6.6 AncientReward: each staff hit's power on the Ancient (the staff cap; two bots, one hit each every 0.6 s, at most 40). */
	UPROPERTY(config, EditAnywhere, Category = "Ancient", meta = (ClampMin = "1"))
	float AncientHitPower = 500.f;

	/** The battery server's Ancient pool (UPTCreatureSettings::AncientHealthMultiplier, this process only). */
	UPROPERTY(config, EditAnywhere, Category = "Ancient", meta = (ClampMin = "0.01"))
	float BatteryAncientHealthMultiplier = 20.f;

	/** 6.3: the gold megaphone (the whole server), used by bot 2. */
	UPROPERTY(config, EditAnywhere, Category = "Megaphone", meta = (ClampMin = "1"))
	int32 MegaphoneGoldItem = 9;

	/** 4.14 Obstacles: how far in front of bot 1 the server places them (cm), and a species with Cut (species.csv). */
	UPROPERTY(config, EditAnywhere, Category = "Obstacles", meta = (ClampMin = "50"))
	float ObstacleDistance = 150.f;

	UPROPERTY(config, EditAnywhere, Category = "Obstacles", meta = (ClampMin = "1"))
	int32 ObstacleCutSpecies = 4;

	/** 4.13 QuickItems: two kinds of ball (items.csv BALL) for IA_CycleBall. */
	UPROPERTY(config, EditAnywhere, Category = "QuickItems", meta = (ClampMin = "1"))
	int32 QuickBallA = 10;

	UPROPERTY(config, EditAnywhere, Category = "QuickItems", meta = (ClampMin = "1"))
	int32 QuickBallB = 11;

	/** Night item 31: a revive (items.csv REVIVE); the partner faints under the hits of 2.3 Partner. */
	UPROPERTY(config, EditAnywhere, Category = "UseItem", meta = (ClampMin = "1"))
	int32 UseReviveItem = 5;

	/** How long bots 2 and 3 wait before checking that nothing of bot 1's reached them (s). */
	UPROPERTY(config, EditAnywhere, Category = "Items", meta = (ClampMin = "0"))
	float ItemsBystanderSeconds = 8.f;

	/** Bot 1's evasion buff for the step (PTBuff Evasion): most attacks miss it while it runs out of the leash. */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1"))
	float WildEvasionMultiplier = 10.f;

	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1"))
	float WildEvasionSeconds = 60.f;

	/** Bot 1 waits this long (s) before releasing, for bots 2 and 3 to reach the bystander point. */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "0"))
	float WildClearSeconds = 6.f;

	/** The creature must be back home at full HP within this long of the escape (s). */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1"))
	float WildReturnTimeout = 25.f;

	/** Staff world damage per cleanup hit (<= PTCombatSettings DebugMaxPower). */
	UPROPERTY(config, EditAnywhere, Category = "Wild", meta = (ClampMin = "1"))
	float WildFinishPower = 500.f;

	/** Wait for a full bucket before the mash, and between the mash and the one late call (s). */
	UPROPERTY(config, EditAnywhere, Category = "Staff", meta = (ClampMin = "0"))
	float DebugRefillWait = 3.5f;

	UPROPERTY(config, EditAnywhere, Category = "Staff", meta = (ClampMin = "0"))
	float DebugLateCallWait = 1.2f;

	// --- 2.2 Performance capture (opt-in steps; checkpoint §2). Bot 1 is the measured, rendering client ---
	/** Length of each CSV capture, walking (s). */
	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "5"))
	float PerfSeconds = 60.f;

	/** Wait after the preset change before capturing: uncooked shaders and PSOs hitch right after it (s). */
	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	float PerfSettleSeconds = 5.f;

	/** Step PerfCombat: how long the measured fight lasts (s). */
	UPROPERTY(config, EditAnywhere, Category = "Performance", meta = (ClampMin = "5"))
	float PerfCombatSeconds = 70.f;

	/** The scalability levels measured as "Low" and "Epic" (console `scalability N`). */
	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0", ClampMax = "4"))
	int32 PerfLowLevel = 0;

	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0", ClampMax = "4"))
	int32 PerfEpicLevel = 3;

	/** Where bot 1 walks before measuring, so the dev spawn zone's creatures are on screen (M2 S4). */
	UPROPERTY(config, EditAnywhere, Category = "Perf")
	FVector PerfViewPoint = FVector(-200.f, -1500.f, 0.f);

	// The PC budgets the runner compares with (read by Tools/test/Run-Acceptance.ps1). Keep in sync with
	// docs/budgets.md §2 (frame) and §5 (network). Over budget is reported, never a failure: they are starting numbers.
	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	float BudgetFrameMs = 16.6f;

	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	float BudgetGameThreadMs = 5.f;

	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	float BudgetRenderThreadMs = 10.f;

	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	float BudgetGpuMs = 10.f;

	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	int32 BudgetDrawCalls = 1500;

	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	int32 BudgetTriangles = 2000000;

	/** Downstream per player (bytes/s). */
	UPROPERTY(config, EditAnywhere, Category = "Perf", meta = (ClampMin = "0"))
	int32 BudgetNetDownBytesPerSec = 10240;

	/** The step time limit for a step name. */
	float GetStepTimeout(FName Step) const
	{
		const float* Found = StepTimeouts.Find(Step);
		return Found ? *Found : StepTimeout;
	}
};
