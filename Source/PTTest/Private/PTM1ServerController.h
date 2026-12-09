// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "GameplayTagContainer.h"
#include "GauntletTestController.h"
#include "Net/PTRateLimiter.h"
#include "PTTestCorrectionCounter.h"
#include "PTTestStepRunner.h"
#include "PTTestTypes.h"
#include "PTM1ServerController.generated.h"

class APTPlayerController;
class UPTTestBotLink;

/** Perf steps: one bot's connection totals at the start and end of the capture window, and its busiest second. */
struct FPTPerfNetSample
{
	double StartTime = -1.0;
	double EndTime = -1.0;
	int64 OutStart = 0;
	int64 OutEnd = 0;
	int64 InStart = 0;
	int64 InEnd = 0;
	int32 OutMaxPerSecond = 0;
};

/**
 * The server side of the M1 acceptance scenario (-gauntlet=PTM1ServerController on the dedicated server), dev/test
 * only. It links the 3 bots, names them PTBot1..3, walks the steps of PTM1::EStep, checks authority-side facts
 * (RpcGuard counters, records, respawn timing, corrections) and collects every bot's report into one result file.
 * Test fixtures it sets on the server: bot 3's body cull distance (relevance step) and bot 3's staff role (staff gate).
 * See docs/pipeline/acceptance-battery.md.
 */
UCLASS()
class UPTM1ServerController : public UGauntletTestController
{
	GENERATED_BODY()

public:
	virtual void OnInit() override;
	virtual void BeginDestroy() override;

private:
	bool TickFrame(float DeltaTime);
	void LinkControllers(UWorld& World);
	bool TryStartScenario();
	void StartStep(int32 Step);
	void FinishStep();
	void BuildStep(PTM1::EStep Step);
	void OnStepExit(PTM1::EStep Step);
	void EndRun();

	APTPlayerController* GetBot(int32 Bot) const;
	/** 4.14 Obstacles: the two the server placed beside bot 1 (removed at the step's end). */
	TArray<TWeakObjectPtr<class APTFieldObstacle>> Obstacles;
	UPTTestBotLink* GetLink(int32 Bot) const;
	FPTRpcActionStats Delta(int32 Bot, const FGameplayTag& Action) const;
	int32 CorrectionsSinceStart(int32 Bot) const;
	/** Logs, per bot pair, the view point, the body it measures from and whether the net driver finds it relevant. */
	void LogRelevancy() const;
	/** Perf steps: samples each bot's connection over the capture window, then writes the B/s to server.json. */
	void SamplePerfNetwork();
	void AddPerfNetworkResults(PTM1::EStep Step);

	/** "RateLimited delta in [Min, Max] and Invalid delta == 0" for one bot's action, as final checks. */
	void AddCounterChecks(int32 Bot, const FGameplayTag& Action, int32 MinRateLimited, int32 MaxRateLimited, int32 ExpectedInvalid);

	FTSTicker::FDelegateHandle TickHandle;
	FPTTestStepRunner Runner;
	TArray<TWeakObjectPtr<UPTTestBotLink>> Links;
	TArray<FPTTestCheckResult> AllResults;
	TUniquePtr<FPTTestCorrectionCounter> Corrections;

	double StartTime = 0.0;
	bool bScenarioStarted = false;
	int32 CurrentStep = 0;
	double StepStart = 0.0;
	double StepTimeout = 0.0;
	double SettledAt = 0.0;
	double ExitAt = 0.0;
	bool bEnded = false;
	bool bAnnouncedReady = false;
	/** Server frames in the current step and the longest one (s); per-step summaries for server.json. */
	int32 StepFrames = 0;
	float StepWorstFrame = 0.f;
	TMap<FString, FString> StepTicks;

	FPTPerfNetSample PerfNet[PTM1::NumBots + 1];

	// --- Per-step snapshots ---
	TMap<FGameplayTag, FPTRpcActionStats> Baseline[PTM1::NumBots + 1];
	int32 CorrectionBaseline[PTM1::NumBots + 1] = {};
	FString BodyNameAtStart[PTM1::NumBots + 1];
	/** Death step: when bot 1 was first seen dead, the dead body, the highest health while dead, when it respawned. */
	double DeathTime = -1.0;
	double RespawnTime = -1.0;
	float MaxHealthWhileDead = 0.f;
	/** Death step: bot 1's save text before it died (experience zeroed) and its experience then. */
	FString SaveBeforeDeath;
	int64 XpBeforeDeath = 0;
	TWeakObjectPtr<AActor> DeadBody;
	/** DebugRateLimit: the settled rate-limited count after each bot's mash. */
	int32 MashLimited[PTM1::NumBots + 1] = {};
	/** 2.4 Partner: the server-wide rescue teleport count when the step started. */
	int32 TeleportsAtStart = 0;
	/** 4.1 and 4.12: a seed with which the step's item drops (the rolls stay the server's own). */
	void SeedLootFixture();
	/** 4.12 Contested: the two bodies with loot seen in the step, what waited on each, and the wallets before. */
	TWeakObjectPtr<class APTCreatureCharacter> ContestBodies[2];
	TArray<TPair<int32, int32>> ContestItems[2];
	int64 ContestMoney[2] = { 0, 0 };
	int32 ContestRecorded = 0;
	TArray<TWeakObjectPtr<AActor>> ContestIgnored;
	int64 ContestWalletBefore[PTM1::NumBots + 1] = {};
	float ContestOwnerSecondsBefore = 0.f;
	/** 4.5 Shapes: the wander radius the step turns off. */
	float ShapesWanderRadiusBefore = 0.f;
	/** 2.6 Wild: the Aggressive creature that went for bot 1's partner. */
	TWeakObjectPtr<class APTCreatureCharacter> WildCreature;
};
