// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/PTItemTypes.h"
#include "Creatures/PTCapture.h"
#include "Creatures/PTEvolution.h"
#include "Creatures/PTCreatureDepot.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTCreatureInstance.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Async/Future.h"
#include "Containers/Ticker.h"
#include "GauntletTestController.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTTestCorrectionCounter.h"
#include "PTTestStepRunner.h"
#include "PTTestTypes.h"
#include "PTM1ClientController.generated.h"

class APTPlayerController;
class APTTrainerCharacter;
class UInputAction;
class UPTInteractableComponent;
class UPTTestBotLink;

/**
 * One bot of the M1 acceptance scenario (-gauntlet=PTM1ClientController -PTBot=<1..3>), dev/test only.
 * It plays its part of each step through the real paths: Enhanced Input injection (the touch controls' mechanism),
 * Exec console commands (the staff commands) and the pick screen's RequestSelectBody. It asserts what it sees of the
 * OTHER bots from replicated state only (appearance ids, emote state, State.Dead, attributes): clients run -nullrhi.
 * See docs/pipeline/acceptance-battery.md.
 */
UCLASS()
class UPTM1ClientController : public UGauntletTestController
{
	GENERATED_BODY()

public:
	virtual void OnInit() override;
	virtual void BeginDestroy() override;

private:
	bool TickFrame(float DeltaTime);
	void StartStep(int32 Step);
	void FinishStep();
	void BuildStep(PTM1::EStep Step);
	void BuildShotsStep();
	void BuildFieldStep(PTM1::EStep Step);
	void EndRun();

	// --- World ---
	APTPlayerController* GetController() const;
	APTTrainerCharacter* GetOwnBody() const;
	TArray<int32> OtherBots() const;
	void InjectAction(const UInputAction* Action, const FVector& Value) const;
	void InjectMoveToward(const FVector& WorldDirection) const;
	void OnInteractionAnswer(UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome, const FText& Message);
	int32 CountAnswers(const UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome) const;
	/** A point from which both interactables are in range and in front (sign + chest), on the bot's side. */
	FVector PointNear(const UPTInteractableComponent* A, const UPTInteractableComponent* B, float Extra = 0.f) const;
	/** Walks beside the pair A, B (facing it) and waits until both are focus candidates by distance. */
	void AddApproachPair(TFunction<UPTInteractableComponent*()> A, TFunction<UPTInteractableComponent*()> B);
	/** Real corrections (error above 0) of this bot's body, so far, and their errors (cm). */
	int32 GetOwnCorrections() const;
	TArray<float> GetOwnCorrectionErrors() const;
	/** Final check: real corrections since the step started <= MaxCount, each <= MaxError (cm; 0 = any size). */
	void AddCorrectionCheck(const FString& Name, int32 MaxCount, float MaxError);
	/** The nearest living wild creature of SpeciesId within Radius (cm) of this bot's body, or null. */
	class APTCreatureCharacter* FindNearestWild(int32 SpeciesId, float Radius) const;
	/** Selects the creature and hits it with staff world damage until it faints (cleanup; world damage never provokes). */
	void AddFinishOffTasks(TFunction<class APTCreatureCharacter*()> GetCreature);
	/** This bot's partner body, if one is out (seen on this client). */
	class APTCreatureCharacter* FindOwnPartner() const;
	/** Recalls the partner only if one is out, then waits until none is. */
	void AddRecallIfOutTasks();
	/** No emulated loss (bClean) or the run's loss; the lag is never changed. */
	void SetPacketLoss(bool bClean);
	/** The performance capture (bot 1): a CSV into <PTTestOut>/perf/<FileName>, its end, and whether it is on disk. */
	void BeginPerfCapture(const FString& FileName);
	void EndPerfCapture();
	bool IsPerfCaptureWritten() const;

	// --- Tasks (FPTTestStepRunner::FTask factories) ---
	FPTTestStepRunner::FTask TaskWait(float Seconds) const;
	FPTTestStepRunner::FTask TaskDo(TFunction<void()> Action) const;
	FPTTestStepRunner::FTask TaskExec(const FString& Command) const;
	/** One press: injected for one frame, then one frame released. Count > 1 mashes. */
	FPTTestStepRunner::FTask TaskPress(TFunction<const UInputAction*()> GetAction, int32 Count = 1) const;
	FPTTestStepRunner::FTask TaskWalkTo(TFunction<FVector()> GetTarget) const;
	/** Walks around the square of WalkSquareSize at Home for Seconds. */
	FPTTestStepRunner::FTask TaskWalkSquare(float Seconds) const;
	/** Pushes move input in a fixed direction for Seconds (ignored by a dead body). */
	FPTTestStepRunner::FTask TaskPushMove(const FVector& Direction, float Seconds) const;
	FPTTestStepRunner::FTask TaskWaitUntil(TFunction<bool()> Condition, float Timeout) const;
	/** Presses SwitchTarget until the Interact focus is Target (at most a few presses). */
	FPTTestStepRunner::FTask TaskFocus(TFunction<UPTInteractableComponent*()> GetTarget) const;

	int32 BotIndex = 0;
	/** -PTServer=<address>: reconnect target while the bot sits on a standalone map. */
	FString ServerAddress;
	double NextConnectAt = 0.0;
	FPTTestStepRunner Runner;
	FTSTicker::FDelegateHandle TickHandle;
	TWeakObjectPtr<UPTTestBotLink> Link;
	bool bHelloSent = false;
	int32 CurrentStep = 0;
	bool bStepOpen = false;
	double StepDeadline = 0.0;
	double ExitAt = 0.0;
	TUniquePtr<FPTTestCorrectionCounter> Corrections;
	TArray<FPTTestCheckResult> AllResults;
	/** Checks made before the first step (e.g. no hardware gamepad); sent with the first report. */
	TArray<FPTTestCheckResult> SetupResults;

	/** Where this bot spawned (walks return here). */
	FVector Home = FVector::ZeroVector;

	struct FAnswer
	{
		TWeakObjectPtr<UPTInteractableComponent> Target;
		EPTInteractionOutcome Outcome = EPTInteractionOutcome::Done;
	};
	TArray<FAnswer> Answers;
	TWeakObjectPtr<APTPlayerController> AnswerSource;

	// --- Per-step snapshots (taken in BuildStep) ---
	int32 CorrectionsAtStart = 0;
	/** The run's emulated loss (%), read once from the net driver. */
	bool bRunLossKnown = false;
	int32 RunPktLoss = 0;
	int32 RunPktIncomingLoss = 0;
	/** The CSV file being written after EndCapture (its future resolves to the file name). */
	TOptional<TSharedFuture<FString>> PendingCsv;

	uint8 EmoteSequenceAtStart[PTM1::NumBots + 1] = {};
	FPTAppearance AppearanceAtStart[PTM1::NumBots + 1];
	int32 AnswersAtStart = 0;
	int32 GestureDexRequests = 0;
	int32 GestureMapRequests = 0;
	/** The bot watched while dead (Death step). */
	TWeakObjectPtr<AActor> DeadBody;

	/** 2.3 Target: the wild creature bot 1 spawned, selected and knocked out. */
	TWeakObjectPtr<class APTCreatureCharacter> TargetCreature;
	int32 TargetHitsSent = 0;
	float LastFootOffset = TNumericLimits<float>::Max();
	/** 2.4 Partner: the partner's distance to bot 1 after the walk (-1 = no partner). */
	float PartnerDistance = -1.f;
	/** 2.5 Moves: the wild target, its HP before, the partner's MP around Skill 2. */
	TWeakObjectPtr<class APTCreatureCharacter> MovesTarget;
	/** 2.5: the second calm creature, for Skill 2 (the first is cleaned up once it fights back). */
	TWeakObjectPtr<class APTCreatureCharacter> MovesSecondTarget;
	float MovesTargetHealth = 0.f;
	float MovesManaBefore = -1.f;
	float MovesManaAfter = -1.f;
	/** 2.6 Wild: the partner's and the trainer's HP before the wild creature comes. */
	float WildPartnerHealth = 0.f;
	float WildTrainerHealth = 0.f;
	TWeakObjectPtr<class APTCreatureCharacter> WildCreature;
	FVector WildFoundAt = FVector::ZeroVector;
	FVector DeadLocation = FVector::ZeroVector;
	float MaxDeadDrift = 0.f;
	bool bEmotedWhileDead = false;
	bool bSawDeath = false;
	FVector PositionAtStart[PTM1::NumBots + 1];
	/** Facts a step's tasks record for its checks (e.g. "the focus moved to the chest"). */
	bool StepFlags[6] = {};
	/** 3.1 Items: honest refusals the server sent back (ClientItemResult). */
	int32 ItemRefusals = 0;
	int64 ItemsMoneyBefore = 0;
	FDelegateHandle ItemResultHandle;
	/** Hotfix checks (2026-10-05): the angle between an attacker's front and its target right after a hit (degrees;
	 *  -1 = never measured): [0] the partner (2.5), [1] the wild creature (2.6). */
	float FacingAngles[2] = { -1.f, -1.f };
	/** 2.4: the trainer was hurt, then healed by the heal service; 2.6: the selection was dropped by the leash. */
	bool bTrainerHurt = false;
	bool bTrainerHealed = false;
	bool bSelectionDropped = false;
	/** Degrees between From's front and the direction to To (2D), or -1. */
	static float FacingAngle(const AActor* From, const AActor* To);
	/** 3.2 ItemsFlow: one bit per stage reached; "the bag is full" answers; items in the mail after the reward. */
	int32 FlowFlags = 0;
	int32 FlowFullAnswers = 0;
	int32 FlowMailedAtStart = 0;
	FDelegateHandle FlowResultHandle;
	/** 4.1 Loot. */
	TWeakObjectPtr<APTCreatureCharacter> LootTarget;
	int32 LootNotices = 0;
	int64 LootNoticeMoney = 0;
	int64 LootMoneyBefore = 0;
	TArray<FPTItemGrant> LootNoticeItems;
	FDelegateHandle LootHandle;
	/** Step 4.1: the loot window listed the body's drops before anything was given. */
	bool LootWindowSeen = false;
	bool LootBeforeInteract = false;
	/** 4.4 Capture. */
	TWeakObjectPtr<APTCreatureCharacter> CaptureTarget;
	int32 CaptureFlags = 0;
	int32 CaptureCreaturesBefore = 0;
	FVector ShapeSpawnSpot = FVector::ZeroVector;
	bool CaptureAimed = false;
	/** 4.5 Shapes. */
	TWeakObjectPtr<APTCreatureCharacter> ShapeTargets[2];
	float ShapeHealthBefore[2] = { 0.f, 0.f };
	float ShapeTrainerHealthBefore = 0.f;
	float ShapePartnerHealthBefore = 0.f;
	int32 ShapeFlags = 0;
	/** 9.0 Shots (opt-in). */
	TWeakObjectPtr<APTCreatureCharacter> ShotTargets[2];
	TWeakObjectPtr<APTCreatureCharacter> ShotShiny;
	/** Step 9.0: the marks this client had spawned for the partner before the cast that is photographed. */
	int32 ShotMarksBefore = 0;

	// Quests: what bot 1 had before each happening.
	int32 QuestBallsBefore = 0;
	int32 QuestPotionsBefore = 0;
	int64 QuestMoneyBefore = 0;
	int32 QuestDefeatsBefore = 0;

	// StaffGate: what OnAnnouncement delivered to this bot.
	int32 AnnouncementsSeen = 0;
	FString LastAnnouncement;
	TArray<FString> ShotFiles;
	/** 4.9 CreatureDepot. */
	int32 DepotFlags = 0;
	int32 DepotTeamBefore = 0;
	int32 DepotCountBefore = 0;
	FGuid DepotLeadBefore;
	FPTCreatureInstance DepotMoved;
	TArray<EPTCreatureMoveResult> DepotMoveAnswers;
	FDelegateHandle DepotMoveHandle;
	/** 4.11 PartnerOrders: notices heard, the spot the partner stayed at, distances and the target's health over time. */
	TArray<uint8> OrderNotices;
	FDelegateHandle OrderNoticeHandle;
	FVector OrderStaySpot = FVector::ZeroVector;
	float OrderDrift = -1.f;
	float OrderAway = -1.f;
	float OrderBack = -1.f;
	TWeakObjectPtr<APTCreatureCharacter> OrderTarget;
	float OrderHealth[5] = { -1.f, -1.f, -1.f, -1.f, -1.f };
	int32 OrderCommands = 0;
	/** 1 = the HUD state Stay was seen, 2 = Attack, 4 = the target's ring beating. */
	int32 OrderSeen = 0;
	float OrderCalledBack = -1.f;
	/** 4.12 Contested: the body both bots want, the second one left to expire, the shared clock and what each saw. */
	TWeakObjectPtr<APTCreatureCharacter> ContestBody;
	TWeakObjectPtr<APTCreatureCharacter> ContestSecond;
	double ContestT0 = 0.0;
	int32 ContestFlags = 0;
	int32 ContestOfferLines = 0;
	int32 ContestBallOutcome = 0;
	int32 ContestNotices = 0;
	/** 6.1 Party: 1 = a party of two seen, 2 = the leader's options (experience and loot) seen, 4 = still those after
	 *  the member asked to change them, 8 = no party after the leader left, 16 = in the party's dungeon run, 32 = out of it. */
	int32 PartyFlags = 0;
	/** 6.2 TradeCreatures: creatures (team + depot) before, the record bot 1 gives, and what was seen. */
	int32 TradeCreaturesBefore = -1;
	/** 4.2 UseItem, the revive: conscious team records before the faint. */
	int32 UseConsciousBefore = -1;
	/** 4.13 QuickItems: what passed (bits) and the answers heard. */
	int32 QuickFlags = 0;
	float QuickHealthBefore = -1.f;
	int32 QuickBallFirst = -1;
	int32 QuickBallSecond = -1;
	/** 4.14 Obstacles: what was seen (bits). */
	int32 ObstacleFlags = 0;
	/** 6.3 Megaphone: what was heard (bits), and the delegate handles. */
	int32 MegaphoneFlags = 0;
	/** 4.15 to 4.17: what was seen (bits) and the notices heard. */
	int32 FieldFlags = 0;
	int32 SurfNotices = 0;
	FDelegateHandle SurfNoticeHandle;
	int32 MirrorDyeBefore = -1;
	TArray<uint8> MountNotices; // EPTPartnerNotice values
	float MountGroundZ = 0.f;
	float MountHeight = 0.f;
	int32 MountShakes = 0;
	int32 MarketLinesSeen = -1;
	int64 MarketBalance = 0;
	FDelegateHandle MarketHandle;
	FDelegateHandle GoldRibbonHandle;
	FDelegateHandle AncientToastHandle;
	bool PartyPanelOk = false;
	int32 PartyPanelLines = -1;
	FDelegateHandle MegaphoneChatHandle;
	FDelegateHandle MegaphoneNoticeHandle;
	FGuid TradeGiven;
	int32 TradeFlags = 0;
	FDelegateHandle PartyInviteHandle;
	/** 4.10 Panels. */
	int32 PanelFlags = 0;
	FGuid PanelCreature;
	int32 PanelLevelBefore = 1;
	int32 PanelUpgradesBefore = 0;
	int32 PanelSlot = INDEX_NONE;
	/** 4.8 Dex. */
	TWeakObjectPtr<APTCreatureCharacter> DexTarget;
	int32 DexFlags = 0;
	int32 DexToggles = 0;
	FDelegateHandle DexToggleHandle;
	/** 4.7 MoveUpgrade. */
	FGuid UpgradeCreature;
	int32 UpgradeFlags = 0;
	int32 UpgradeLevelBefore = 1;
	int64 UpgradeMoneyBefore = 0;
	int32 UpgradeSpentBefore = 0;
	TArray<EPTMoveChangeResult> UpgradeAnswers;
	FDelegateHandle UpgradeHandle;
	/** Step 4.7: how many times the moves panel was toggled by its input action. */
	int32 MovesToggles = 0;
	FDelegateHandle MovesToggleHandle;
	/** 4.6 Evolve. */
	FPTCreatureInstance EvolveBefore;
	int32 EvolveFlags = 0;
	int32 EvolveLevelBefore = 1;
	TArray<EPTEvolveResult> EvolveAnswers;
	FDelegateHandle EvolveHandle;
	TArray<EPTCaptureResult> CaptureAnswers;
	FDelegateHandle CaptureHandle;
	/** 4.2 UseItem. */
	int32 UseFlags = 0;
	float UseHealthBefore = 0.f;
	TArray<EPTItemResult> UseAnswers;
	FDelegateHandle UseResultHandle;
	/** 4.3 Status. */
	TWeakObjectPtr<APTCreatureCharacter> StatusTarget;
	int32 StatusFlags = 0;
	float StatusHealthBefore = 0.f;
	float StatusSpeedBefore = 0.f;
};
