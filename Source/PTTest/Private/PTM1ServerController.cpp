// Copyright TamerOnline. All Rights Reserved.

#include "PTM1ServerController.h"
#include "World/PTFieldObstacle.h"
#include "Quests/PTQuests.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Progression/PTProgressionSettings.h"
#include "Progression/PTProgression.h"
#include "Framework/PTPersistence.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTInventoryLogic.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTLootSubsystem.h"
#include "Systems/PTRandomSubsystem.h"
#include "Creatures/PTCapture.h"
#include "Items/PTWalletComponent.h"
#include "PTTest.h"
#include "PTTestBotLink.h"
#include "PTTestBots.h"
#include "PTTestResults.h"
#include "PTTestSettings.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Attributes/PTVitalSet.h"
#include "Characters/PTTrainerCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTCombatSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Engine/NetConnection.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTGrowth.h"
#include "Spawning/PTSpawnZone.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTPartnerAIController.h"
#include "Creatures/PTWildAIController.h"
#include "PTGameplayTags.h"
#include "Creatures/PTSpeciesData.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTPartnerFollow.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "GameFramework/GameModeBase.h"
#include "Net/PTNetRelevancy.h"
#include "Net/PTNetSettings.h"
#include "Net/PTNetTags.h"
#include "Staff/PTStaff.h"

namespace
{
	using PTM1::EStep;

	const UPTTestSettings& Settings() { return *GetDefault<UPTTestSettings>(); }

	double Now() { return FPlatformTime::Seconds(); }

	int32 GetBurst(const FGameplayTag& Action) { return GetDefault<UPTNetSettings>()->GetRule(Action).Burst; }

	/** Every player action the scenario counts. */
	TArray<FGameplayTag> CountedActions()
	{
		return {
			PTNetTags::Net_Action_Emote, PTNetTags::Net_Action_SelectBody, PTNetTags::Net_Action_Interact,
			PTNetTags::Net_Action_Debug_SetTrainerLevel, PTNetTags::Net_Action_Debug_Damage, PTNetTags::Net_Action_Debug_Heal,
			PTNetTags::Net_Action_Debug_Buff, PTNetTags::Net_Action_Debug_Dye, PTNetTags::Net_Action_Debug_Outfit,
			PTNetTags::Net_Action_Debug_Body, PTNetTags::Net_Action_Debug_Part, PTNetTags::Net_Action_Debug_Look, PTNetTags::Net_Action_Debug_GiveCreature,
			// M2: every counted action needs its baseline here, or a step counts the rejections of the steps before it.
			PTNetTags::Net_Action_SelectTarget, PTNetTags::Net_Action_Debug_SpawnCreature, PTNetTags::Net_Action_Debug_DamageTarget,
			PTNetTags::Net_Action_TogglePartner, PTNetTags::Net_Action_PartnerStay, PTNetTags::Net_Action_SwapPartner, PTNetTags::Net_Action_Debug_DamagePartner, PTNetTags::Net_Action_Debug_HealTeam,
			PTNetTags::Net_Action_UseMove,
			PTNetTags::Net_Action_MoveItem, PTNetTags::Net_Action_Debug_GiveItem, PTNetTags::Net_Action_Debug_GiveMoney,
			PTNetTags::Net_Action_ClaimMail, PTNetTags::Net_Action_Debug_SendMail, PTNetTags::Net_Action_Debug_ClearItems,
			PTNetTags::Net_Action_UseItem, PTNetTags::Net_Action_Debug_Status,
			PTNetTags::Net_Action_TakeLoot, PTNetTags::Net_Action_Capture, PTNetTags::Net_Action_Debug_ForceCapture, PTNetTags::Net_Action_Evolve,
			PTNetTags::Net_Action_UpgradeMove, PTNetTags::Net_Action_RefundMove, PTNetTags::Net_Action_EquipMove, PTNetTags::Net_Action_Debug_GiveMovePoints,
			PTNetTags::Net_Action_Debug_ForceShiny, PTNetTags::Net_Action_MoveCreature, PTNetTags::Net_Action_Debug_CheckCapability, PTNetTags::Net_Action_Debug_EquipMove,
		};
	}

	int32 RegionIndex(const FString& Region)
	{
		const int64 Value = StaticEnum<EPTAppearanceRegion>()->GetValueByNameString(Region);
		return (Value == INDEX_NONE || Value >= FPTAppearance::NumRegions) ? 0 : static_cast<int32>(Value);
	}
}

void UPTM1ServerController::OnInit()
{
	StartTime = Now();
	Corrections = MakeUnique<FPTTestCorrectionCounter>();
	Corrections->Start();
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ThisClass::TickFrame));

	// Settings sanity: a lethal value above the debug limit would be rejected as Invalid and the death step would lie.
	const float MaxPower = GetDefault<UPTCombatSettings>()->DebugMaxPower;
	if (Settings().LethalDamagePower > MaxPower)
	{
		FPTTestCheckResult& Bad = AllResults.AddDefaulted_GetRef();
		Bad.Step = TEXT("Setup");
		Bad.Check = TEXT("LethalDamagePower <= DebugMaxPower");
		Bad.Expected = FString::Printf(TEXT("<= %.0f"), MaxPower);
		Bad.Actual = FString::Printf(TEXT("%.0f"), Settings().LethalDamagePower);
		UE_LOG(LogPTTest, Error, TEXT("%s"), *Bad.ToLogLine());
	}
	// A fainted body lasts a minute in the game; the battery checks its removal on a shorter clock (this process only).
	GetMutableDefault<UPTCreatureSettings>()->FaintDespawnDelay = Settings().BatteryBodyLifetime;
	// No Leaders from the spawn zones (this process only): the dev zone's Leader followed bot 1 home and killed it in
	// steps that never go near it (2026-10-07). The Leader the scenario needs is spawned by its own staff command.
	GetMutableDefault<UPTCreatureSettings>()->bSpawnZoneLeaders = false;
	// No automatic Attack (this process only): the steps count every move the partner makes and every hit a wild
	// creature takes. Its rule is a unit test (PT.Gameplay.Partner.AutoAttack).
	GetMutableDefault<UPTCombatSettings>()->bAutoBasicAttack = false;
	// No experience from defeats (this process only): the steps set the trainer's level themselves and measure fights at
	// it. The rules of experience are unit tests (PT.Gameplay.Progression.Xp).
	GetMutableDefault<UPTProgressionSettings>()->bKillXp = false;
	// The scenario's existing evolution step predates growth and isolates the level and stone rules.
	GetMutableDefault<UPTGrowthSettings>()->bEvolutionNeedsGrowth = false;
	// An Ancient's pool is made for many players (300 x); 6.6 AncientReward needs two bots to bring one down with the
	// staff cap (this process only). Who gets what is the step's subject, not how long the fight lasts.
	GetMutableDefault<UPTCreatureSettings>()->AncientHealthMultiplier = Settings().BatteryAncientHealthMultiplier;
	// A shiny is as strong as a common creature here: the steps that force one count hits and seconds to the unit.
	// (What a shiny multiplies by is checked by PT.Gameplay.SpawnTable.LeaderRoll.)
	{
		UPTCreatureSettings* ShinySettings = GetMutableDefault<UPTCreatureSettings>();
		ShinySettings->ShinyWildHealthMultiplier = 1.f;
		ShinySettings->ShinyWildOffenseMultiplier = 1.f;
		ShinySettings->ShinyPartnerHealthMultiplier = 1.f;
		ShinySettings->ShinyPartnerOffenseMultiplier = 1.f;
	}
	// The same for quest rewards (an achievement pays balls at the first capture): on in the step Quests only.
	GetMutableDefault<UPTQuestSettings>()->bPayRewards = false;
	UE_LOG(LogPTTest, Display, TEXT("M1 scenario server started; waiting for %d bots"), PTM1::ActiveBots());
}

void UPTM1ServerController::BeginDestroy()
{
	if (TickHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickHandle);
		TickHandle.Reset();
	}
	if (Corrections)
	{
		Corrections->Stop();
	}
	Super::BeginDestroy();
}

// --- Frame loop ---

bool UPTM1ServerController::TickFrame(float DeltaTime)
{
	if (ExitAt > 0.0)
	{
		if (Now() >= ExitAt)
		{
			ExitAt = 0.0;
			EndTest(PTTestResults::CountFailures(AllResults) > 0 ? 1 : 0);
		}
		return true;
	}
	if (bEnded)
	{
		return true;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() != NM_DedicatedServer || !World->HasBegunPlay())
	{
		return true;
	}
	if (!bAnnouncedReady)
	{
		// The runner's direct launch waits for this line before it starts the bots.
		bAnnouncedReady = true;
		UE_LOG(LogPTTest, Display, TEXT("PTTEST SERVER READY on %s"), *World->GetMapName());
	}
	LinkControllers(*World);

	if (!bScenarioStarted)
	{
		if (TryStartScenario())
		{
			bScenarioStarted = true;
			StartStep(static_cast<int32>(PTM1::NextStep(EStep::None)));
		}
		else if (Now() - StartTime > Settings().ConnectTimeout)
		{
			FPTTestCheckResult& Missing = AllResults.AddDefaulted_GetRef();
			Missing.Step = TEXT("Connect");
			Missing.Check = TEXT("bots connected and linked");
			Missing.Expected = FString::Printf(TEXT("%d bots"), PTM1::ActiveBots());
			int32 Linked = 0;
			for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
			{
				Linked += GetLink(Bot) ? 1 : 0;
			}
			Missing.Actual = FString::Printf(TEXT("%d bots after %.0f s"), Linked, Settings().ConnectTimeout);
			EndRun();
		}
		return true;
	}

	// The server's real frame rate during the step (the dedicated server is capped at NetServerMaxTickRate).
	++StepFrames;
	StepWorstFrame = FMath::Max(StepWorstFrame, DeltaTime);
	SamplePerfNetwork();

	Runner.Tick();
	bool bAllReported = true;
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		const UPTTestBotLink* Link = GetLink(Bot);
		bAllReported &= Link && Link->FindReport(CurrentStep) != nullptr;
	}
	const double Time = Now();
	if (bAllReported && Runner.IsSettled())
	{
		if (SettledAt <= 0.0)
		{
			SettledAt = Time;
		}
		if (Time - SettledAt >= Settings().StepSettleTime)
		{
			FinishStep();
		}
	}
	else if (Time - StepStart >= StepTimeout)
	{
		FinishStep();
	}
	return true;
}

void UPTM1ServerController::LinkControllers(UWorld& World)
{
	for (TActorIterator<APTPlayerController> It(&World); It; ++It)
	{
		APTPlayerController* Controller = *It;
		if (Controller->FindComponentByClass<UPTTestBotLink>())
		{
			continue;
		}
		UPTTestBotLink* Link = NewObject<UPTTestBotLink>(Controller, TEXT("PTTestBotLink"));
		Link->RegisterComponent();
		Links.Add(Link);
		UE_LOG(LogPTTest, Display, TEXT("Linked %s"), *Controller->GetName());
	}
}

bool UPTM1ServerController::TryStartScenario()
{
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		const APTPlayerController* Controller = GetBot(Bot);
		if (!Controller || !Controller->GetPawn() || !Controller->PlayerState)
		{
			return false;
		}
	}
	// Everyone is in: name them so every machine can find a bot by its PlayerState.
	AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		if (GameMode)
		{
			GameMode->ChangeName(GetBot(Bot), PTTestBots::BotName(Bot), /*bNameChange*/ false);
		}
	}
	UE_LOG(LogPTTest, Display, TEXT("All %d bots linked after %.1f s; scenario starts"), PTM1::ActiveBots(), Now() - StartTime);
	return true;
}

void UPTM1ServerController::StartStep(int32 Step)
{
	const EStep StepId = static_cast<EStep>(Step);
	CurrentStep = Step;
	StepStart = Now();
	SettledAt = 0.0;
	StepFrames = 0;
	StepWorstFrame = 0.f;
	StepTimeout = Settings().GetStepTimeout(PTM1::StepKey(StepId));
	Runner.Reset();

	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		const APTPlayerController* Controller = GetBot(Bot);
		Baseline[Bot].Reset();
		for (const FGameplayTag& Action : CountedActions())
		{
			Baseline[Bot].Add(Action, PTTestBots::GetStats(Controller, Action));
		}
		BodyNameAtStart[Bot] = Controller && Controller->GetPawn() ? Controller->GetPawn()->GetName() : FString();
		CorrectionBaseline[Bot] = Corrections->GetLineCount(BodyNameAtStart[Bot]);
	}

	UE_LOG(LogPTTest, Display, TEXT("=== Step %s (limit %.0f s) ==="), PTM1::StepName(StepId), StepTimeout);
	LogRelevancy();
	MarkHeartbeatActive(PTM1::StepName(StepId));
	// Server-side fixtures go first, then the bots hear about the step.
	BuildStep(StepId);
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		if (UPTTestBotLink* Link = GetLink(Bot))
		{
			Link->ServerSetStep(Step);
		}
	}
}

void UPTM1ServerController::FinishStep()
{
	const EStep StepId = static_cast<EStep>(CurrentStep);
	const FString StepName = PTM1::StepName(StepId);
	TArray<FPTTestCheckResult> Results = Runner.Finish(StepName, 0);
	OnStepExit(StepId);

	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		const UPTTestBotLink* Link = GetLink(Bot);
		if (const TArray<FPTTestCheckResult>* Report = Link ? Link->FindReport(CurrentStep) : nullptr)
		{
			Results.Append(*Report);
		}
		else
		{
			FPTTestCheckResult& Missing = Results.AddDefaulted_GetRef();
			Missing.Step = StepName;
			Missing.Bot = Bot;
			Missing.Check = TEXT("bot reported the step");
			Missing.Expected = TEXT("report");
			Missing.Actual = Link ? FString::Printf(TEXT("no report within %.0f s"), StepTimeout) : FString(TEXT("bot disconnected"));
		}
	}
	PTTestResults::Log(Results);
	AllResults.Append(Results);
	const double StepSeconds = Now() - StepStart;
	const FString Tick = FString::Printf(TEXT("%.1f Hz average, worst frame %.0f ms, %d frames"),
		StepSeconds > 0.0 ? StepFrames / StepSeconds : 0.0, StepWorstFrame * 1000.f, StepFrames);
	StepTicks.Add(FString::Printf(TEXT("server_tick_%s"), *PTM1::StepKey(StepId).ToString()), Tick);
	if (StepId == EStep::PerfLow || StepId == EStep::PerfEpic || StepId == EStep::PerfCombat)
	{
		AddPerfNetworkResults(StepId);
	}
	if (StepId == EStep::WalkClean || StepId == EStep::Walk || StepId == EStep::Buff)
	{
		// Diagnostic only: every move the server flagged (one adjustment can follow several), not a correction count.
		for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
		{
			StepTicks.Add(FString::Printf(TEXT("server_flagged_moves_%s_bot%d"), *PTM1::StepKey(StepId).ToString(), Bot), FString::FromInt(CorrectionsSinceStart(Bot)));
		}
	}
	UE_LOG(LogPTTest, Display, TEXT("=== Step %s: %d checks, %d failed, %.1f s; server tick %s ==="), *StepName, Results.Num(), PTTestResults::CountFailures(Results), StepSeconds, *Tick);

	const EStep Next = PTM1::NextStep(StepId);
	if (Next == EStep::Done)
	{
		EndRun();
	}
	else
	{
		StartStep(static_cast<int32>(Next));
	}
}

void UPTM1ServerController::EndRun()
{
	bEnded = true;
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		if (UPTTestBotLink* Link = GetLink(Bot))
		{
			Link->ServerSetStep(static_cast<int32>(EStep::Done));
		}
	}
	TMap<FString, FString> Extra;
	Extra.Add(TEXT("scenario"), TEXT("M1"));
	Extra.Add(TEXT("duration_s"), FString::Printf(TEXT("%.1f"), Now() - StartTime));
	Extra.Add(TEXT("bots"), FString::FromInt(PTM1::ActiveBots()));
	Extra.Append(StepTicks);
	PTTestResults::Write(TEXT("server"), AllResults, Extra);
	const int32 Failures = PTTestResults::CountFailures(AllResults);
	UE_LOG(LogPTTest, Display, TEXT("M1 scenario %s: %d checks, %d failed"), Failures == 0 ? TEXT("PASSED") : TEXT("FAILED"), AllResults.Num(), Failures);
	ExitAt = Now() + Settings().ExitDelay;
}

// --- Helpers ---

APTPlayerController* UPTM1ServerController::GetBot(int32 Bot) const
{
	const UPTTestBotLink* Link = GetLink(Bot);
	return Link ? Cast<APTPlayerController>(Link->GetOwner()) : nullptr;
}

UPTTestBotLink* UPTM1ServerController::GetLink(int32 Bot) const
{
	for (const TWeakObjectPtr<UPTTestBotLink>& Weak : Links)
	{
		UPTTestBotLink* Link = Weak.Get();
		if (Link && Link->GetBotIndex() == Bot && IsValid(Link->GetOwner()))
		{
			return Link;
		}
	}
	return nullptr;
}

FPTRpcActionStats UPTM1ServerController::Delta(int32 Bot, const FGameplayTag& Action) const
{
	const FPTRpcActionStats Current = PTTestBots::GetStats(GetBot(Bot), Action);
	const FPTRpcActionStats* Start = Baseline[Bot].Find(Action);
	FPTRpcActionStats Result;
	Result.RateLimited = Current.RateLimited - (Start ? Start->RateLimited : 0);
	Result.Invalid = Current.Invalid - (Start ? Start->Invalid : 0);
	return Result;
}

void UPTM1ServerController::SamplePerfNetwork()
{
	const EStep Step = static_cast<EStep>(CurrentStep);
	if (Step != EStep::PerfLow && Step != EStep::PerfEpic && Step != EStep::PerfCombat)
	{
		return;
	}
	// The bots capture from PerfSettleSeconds into the step for PerfSeconds; the server measures the same window.
	const double Elapsed = Now() - StepStart;
	const double WindowStart = Settings().PerfSettleSeconds;
	const double WindowEnd = WindowStart + Settings().PerfSeconds;
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		const APTPlayerController* Controller = GetBot(Bot);
		const UNetConnection* Connection = Controller ? Controller->NetConnection.Get() : nullptr;
		if (!Connection)
		{
			continue;
		}
		FPTPerfNetSample& Sample = PerfNet[Bot];
		if (Elapsed >= WindowStart && Sample.StartTime < 0.0)
		{
			Sample.StartTime = Now();
			Sample.OutStart = Connection->OutTotalBytes;
			Sample.InStart = Connection->InTotalBytes;
		}
		if (Sample.StartTime >= 0.0 && Sample.EndTime < 0.0)
		{
			// Bytes per second over the connection's last stat period (1 s): the busiest second of the window.
			Sample.OutMaxPerSecond = FMath::Max(Sample.OutMaxPerSecond, Connection->OutBytesPerSecond);
			if (Elapsed >= WindowEnd)
			{
				Sample.EndTime = Now();
				Sample.OutEnd = Connection->OutTotalBytes;
				Sample.InEnd = Connection->InTotalBytes;
			}
		}
	}
}

void UPTM1ServerController::AddPerfNetworkResults(EStep Step)
{
	const FString Key = PTM1::StepKey(Step).ToString();
	for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
	{
		FPTPerfNetSample& Sample = PerfNet[Bot];
		const double Seconds = Sample.EndTime - Sample.StartTime;
		FPTTestCheckResult& Result = AllResults.AddDefaulted_GetRef();
		Result.Step = PTM1::StepName(Step);
		Result.Check = FString::Printf(TEXT("network measured for bot %d"), Bot);
		Result.Expected = FString::Printf(TEXT("%.0f s window"), Settings().PerfSeconds);
		Result.bPassed = Sample.StartTime >= 0.0 && Sample.EndTime > Sample.StartTime;
		if (Result.bPassed)
		{
			// Down = what the server sends this player; up = what it receives from it.
			const double DownAvg = (Sample.OutEnd - Sample.OutStart) / Seconds;
			const double UpAvg = (Sample.InEnd - Sample.InStart) / Seconds;
			StepTicks.Add(FString::Printf(TEXT("net_%s_bot%d_down_avg"), *Key, Bot), FString::Printf(TEXT("%.0f"), DownAvg));
			StepTicks.Add(FString::Printf(TEXT("net_%s_bot%d_down_max"), *Key, Bot), FString::FromInt(Sample.OutMaxPerSecond));
			StepTicks.Add(FString::Printf(TEXT("net_%s_bot%d_up_avg"), *Key, Bot), FString::Printf(TEXT("%.0f"), UpAvg));
			Result.Actual = FString::Printf(TEXT("%.1f s: down %.0f B/s avg, %d max; up %.0f B/s"), Seconds, DownAvg, Sample.OutMaxPerSecond, UpAvg);
		}
		else
		{
			Result.Actual = TEXT("no complete window (the step ended early?)");
		}
		UE_LOG(LogPTTest, Display, TEXT("%s"), *Result.ToLogLine());
		Sample = FPTPerfNetSample();
	}
}

void UPTM1ServerController::LogRelevancy() const
{
	// What the net driver will decide for each pair (ADR-010): the engine's view point, the body it is replaced with.
	for (int32 Viewer = 1; Viewer <= PTM1::ActiveBots(); ++Viewer)
	{
		APTPlayerController* Controller = GetBot(Viewer);
		if (!Controller)
		{
			continue;
		}
		FVector ViewPoint;
		FRotator ViewRotation;
		Controller->GetPlayerViewPoint(ViewPoint, ViewRotation);
		const AActor* ViewTarget = Controller->GetViewTarget();
		const FVector From = PTNetRelevancy::GetViewerLocation(Controller, ViewTarget, ViewPoint);
		for (int32 Seen = 1; Seen <= PTM1::ActiveBots(); ++Seen)
		{
			const APawn* SeenBody = GetBot(Seen) ? GetBot(Seen)->GetPawn() : nullptr;
			if (Seen == Viewer || !SeenBody)
			{
				continue;
			}
			UE_LOG(LogPTTest, Display, TEXT("Relevancy bot %d -> bot %d: view point %s, view target %s, from %s, seen at %s (%.0f cm, cull %.0f cm): %s"),
				Viewer, Seen, *ViewPoint.ToCompactString(), *GetNameSafe(ViewTarget), *From.ToCompactString(),
				*SeenBody->GetActorLocation().ToCompactString(), FVector::Dist(From, SeenBody->GetActorLocation()),
				FMath::Sqrt(SeenBody->GetNetCullDistanceSquared()),
				SeenBody->IsNetRelevantFor(Controller, ViewTarget, ViewPoint) ? TEXT("relevant") : TEXT("NOT relevant"));
		}
	}
}

int32 UPTM1ServerController::CorrectionsSinceStart(int32 Bot) const
{
	return Corrections->GetLineCount(BodyNameAtStart[Bot]) - CorrectionBaseline[Bot];
}

void UPTM1ServerController::AddCounterChecks(int32 Bot, const FGameplayTag& Action, int32 MinRateLimited, int32 MaxRateLimited, int32 ExpectedInvalid)
{
	const FString Tag = Action.ToString();
	Runner.AddFinalCheck(FString::Printf(TEXT("bot %d %s rate-limited"), Bot, *Tag),
		MinRateLimited == MaxRateLimited ? FString::FromInt(MinRateLimited) : FString::Printf(TEXT("%d..%d"), MinRateLimited, MaxRateLimited),
		[this, Bot, Action, MinRateLimited, MaxRateLimited](FString& Actual)
		{
			const int32 Count = Delta(Bot, Action).RateLimited;
			Actual = FString::FromInt(Count);
			return Count >= MinRateLimited && Count <= MaxRateLimited;
		});
	Runner.AddFinalCheck(FString::Printf(TEXT("bot %d %s invalid"), Bot, *Tag), FString::FromInt(ExpectedInvalid), [this, Bot, Action, ExpectedInvalid](FString& Actual)
	{
		const int32 Count = Delta(Bot, Action).Invalid;
		Actual = FString::FromInt(Count);
		return Count == ExpectedInvalid;
	});
}

// --- Steps ---

void UPTM1ServerController::BuildStep(EStep Step)
{
	const UPTTestSettings& S = Settings();
	auto State = [this](int32 Bot) { return GetBot(Bot) ? GetBot(Bot)->GetPlayerState<APTPlayerState>() : nullptr; };
	auto Body = [this](int32 Bot) { return GetBot(Bot) ? GetBot(Bot)->GetTrainerBody() : nullptr; };
	const int32 Region = RegionIndex(S.DyeRegion);

	switch (Step)
	{
	case EStep::PickBody:
		for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
		{
			const int32 Pick = S.BotBodies.IsValidIndex(Bot - 1) ? S.BotBodies[Bot - 1] : 1;
			Runner.AddCheck(FString::Printf(TEXT("server record: bot %d picked body %d"), Bot, Pick), FString::Printf(TEXT("chosen, BodyId=%d"), Pick), [State, Bot, Pick](FString& Actual)
			{
				const APTPlayerState* PS = State(Bot);
				Actual = PS ? FString::Printf(TEXT("chosen %s, %s"), PS->HasChosenBody() ? TEXT("yes") : TEXT("no"), *PTTestBots::Describe(PS->GetAppearance())) : FString(TEXT("no PlayerState"));
				return PS && PS->HasChosenBody() && PS->GetAppearance().BodyId == Pick;
			});
			AddCounterChecks(Bot, PTNetTags::Net_Action_SelectBody, 0, 0, 0);
		}
		break;

	case EStep::SecondPick:
		Runner.AddCheck(TEXT("second pick reaches the server"), TEXT("SelectBody invalid >= 1"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("invalid %d"), Delta(1, PTNetTags::Net_Action_SelectBody).Invalid);
			return Delta(1, PTNetTags::Net_Action_SelectBody).Invalid >= 1;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_SelectBody, 0, 0, 1);
		break;

	case EStep::Relevance:
		if (APTTrainerCharacter* Bot3 = Body(3))
		{
			Bot3->SetNetCullDistanceSquared(FMath::Square(S.RelevanceCullDistance));
		}
		break;

	case EStep::Buff:
		// Corrections are checked on the bots (real ones only); the server's flagged moves are a diagnostic (FinishStep).
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Buff, 0, 0, 0);
		break;

	case EStep::EmoteMash:
	{
		const int32 Expected = FMath::Max(0, S.EmoteMashPresses - GetBurst(PTNetTags::Net_Action_Emote));
		AddCounterChecks(2, PTNetTags::Net_Action_Emote, FMath::Max(0, Expected - S.RateLimitTolerance), Expected, 0);
		Runner.AddFinalCheck(TEXT("bot 2 is not kicked for mashing"), TEXT("connected"), [this](FString& Actual)
		{
			const APTPlayerController* Bot2 = GetBot(2);
			const bool bConnected = Bot2 && Bot2->GetNetConnection() && Bot2->GetNetConnection()->GetConnectionState() == USOCK_Open;
			Actual = bConnected ? TEXT("connected") : TEXT("disconnected");
			return bConnected;
		});
		break;
	}

	case EStep::EmoteCancel:
		AddCounterChecks(2, PTNetTags::Net_Action_Emote, 0, 0, 0);
		break;

	case EStep::BodyPartAdd:
	case EStep::BodyPartInvalid:
	case EStep::BodyPartRemove:
	{
		const bool bRemove = Step == EStep::BodyPartRemove;
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Part, 0, 0, Step == EStep::BodyPartInvalid ? 2 : 0);
		Runner.AddCheck(TEXT("server validated part/color/sliders"), bRemove ? TEXT("base restored") : TEXT("hair 1/color 1/height 200"), [State, bRemove](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			if (!PS) { Actual = TEXT("no PlayerState"); return false; }
			const FPTAppearance& A = PS->GetAppearance();
			Actual = A.ToString();
			return A.Parts[1] == (bRemove ? 0 : 1) && A.HairColor == (bRemove ? 0 : 1)
				&& A.Sliders[0] == (bRemove ? 128 : 200) && A.Sliders[1] == 128;
		});
		break;
	}
	case EStep::Dye:
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Dye, 0, 0, 0);
		Runner.AddCheck(TEXT("server record: dye and skin"), FString::Printf(TEXT("Dye[%s]=%d Skin=%d"), *S.DyeRegion, S.DyeIndex, S.SkinIndex), [State, Region, Dye = S.DyeIndex, Skin = S.SkinIndex](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			Actual = PS ? PTTestBots::Describe(PS->GetAppearance()) : FString(TEXT("no PlayerState"));
			return PS && PS->GetAppearance().Dye[Region] == Dye && PS->GetAppearance().SkinTone == Skin;
		});
		break;

	case EStep::Wear:
	case EStep::Unwear:
	{
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Outfit, 0, 0, 0);
		const bool bWear = Step == EStep::Wear;
		Runner.AddCheck(FString::Printf(TEXT("server record: outfit %d %s"), S.OutfitId, bWear ? TEXT("worn") : TEXT("off")), bWear ? TEXT("worn") : TEXT("not worn"), [State, bWear, Outfit = S.OutfitId](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			Actual = PS ? PTTestBots::Describe(PS->GetAppearance()) : FString(TEXT("no PlayerState"));
			return PS && PS->GetAppearance().IsWearing(static_cast<uint16>(Outfit)) == bWear;
		});
		break;
	}

	case EStep::SetBody:
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Body, 0, 0, 0);
		Runner.AddCheck(TEXT("server record: body changed, dye kept"), FString::Printf(TEXT("BodyId=%d Dye[%s]=%d"), S.SecondBodyId, *S.DyeRegion, S.DyeIndex), [State, Region, NewBody = S.SecondBodyId, Dye = S.DyeIndex](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			Actual = PS ? PTTestBots::Describe(PS->GetAppearance()) : FString(TEXT("no PlayerState"));
			return PS && PS->GetAppearance().BodyId == NewBody && PS->GetAppearance().Dye[Region] == Dye;
		});
		break;

	case EStep::Look:
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Look, 0, 0, 0);
		break;

	case EStep::Damage:
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Damage, 0, 0, 0);
		Runner.AddCheck(TEXT("server: bot 1 took world damage"), TEXT("Health < MaxHealth"), [State](FString& Actual)
		{
			const float Health = PTTestBots::GetAttribute(State(1), UPTVitalSet::GetHealthAttribute());
			const float MaxHealth = PTTestBots::GetAttribute(State(1), UPTVitalSet::GetMaxHealthAttribute());
			Actual = FString::Printf(TEXT("%.1f / %.1f"), Health, MaxHealth);
			return Health >= 0.f && Health < MaxHealth;
		});
		break;

	case EStep::Death:
	{
		DeathTime = -1.0;
		RespawnTime = -1.0;
		MaxHealthWhileDead = 0.f;
		DeadBody.Reset();
		// What the character is before it dies, with the experience aside (a faint may only cost experience).
		SaveBeforeDeath.Reset();
		if (const APTPlayerState* Bot1State = State(1))
		{
			FPTCharacterSnapshot Before = PTCharacterSnapshot::Capture(*Bot1State);
			XpBeforeDeath = Before.TrainerXp;
			Before.TrainerXp = 0;
			Before.Position = FVector::ZeroVector; // where the body stands: the respawn changes it on purpose
			SaveBeforeDeath = PTCharacterSnapshot::ToSaveJson(Before);
		}
		Runner.AddTask([this, State, Body]()
		{
			APTTrainerCharacter* Bot1 = Body(1);
			if (Bot1 && UPTCombatLibrary::IsDead(Bot1))
			{
				if (DeathTime < 0.0)
				{
					DeathTime = Now();
					DeadBody = Bot1;
				}
				MaxHealthWhileDead = FMath::Max(MaxHealthWhileDead, PTTestBots::GetAttribute(State(1), UPTVitalSet::GetHealthAttribute()));
			}
			if (DeathTime >= 0.0 && Bot1 && Bot1 != DeadBody.Get() && !UPTCombatLibrary::IsDead(Bot1))
			{
				RespawnTime = Now();
				return true;
			}
			return false;
		});
		const float MaxDelay = GetDefault<UPTCombatSettings>()->RespawnDelay + S.RespawnTolerance;
		Runner.AddCheck(TEXT("server: lethal world damage kills bot 1"), TEXT("dead"), [this](FString& Actual)
		{
			Actual = DeathTime >= 0.0 ? TEXT("dead") : TEXT("alive");
			return DeathTime >= 0.0;
		});
		Runner.AddCheck(TEXT("server: respawn delay"), FString::Printf(TEXT("<= %.1f s"), MaxDelay), [this, MaxDelay](FString& Actual)
		{
			if (RespawnTime < 0.0)
			{
				Actual = TEXT("not respawned");
				return false;
			}
			Actual = FString::Printf(TEXT("%.2f s"), RespawnTime - DeathTime);
			return RespawnTime - DeathTime <= MaxDelay;
		});
		Runner.AddFinalCheck(TEXT("server: health stays 0 while dead (PTHeal refused)"), TEXT("0"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("%.1f"), MaxHealthWhileDead);
			return MaxHealthWhileDead <= 0.f;
		});
		Runner.AddFinalCheck(TEXT("server: a faint loses or duplicates nothing (items, money, creatures, index, records)"), TEXT("the same save but the experience"), [this, State](FString& Actual)
		{
			const APTPlayerState* Bot1State = State(1);
			if (!Bot1State || SaveBeforeDeath.IsEmpty())
			{
				Actual = TEXT("no save to compare");
				return false;
			}
			FPTCharacterSnapshot After = PTCharacterSnapshot::Capture(*Bot1State);
			const int64 XpAfter = After.TrainerXp;
			After.TrainerXp = 0;
			After.Position = FVector::ZeroVector;
			const bool bSame = PTCharacterSnapshot::ToSaveJson(After) == SaveBeforeDeath;
			const int64 Expected = PTProgression::XpAfterFaint(XpBeforeDeath, GetDefault<UPTProgressionSettings>()->FaintXpLossFraction);
			Actual = FString::Printf(TEXT("%s, experience %lld -> %lld (expected %lld)"), bSame ? TEXT("the same save") : TEXT("the save changed"), XpBeforeDeath, XpAfter, Expected);
			return bSame && XpAfter == Expected;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Damage, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Heal, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Emote, 0, 0, 0);
		break;
	}

	case EStep::Sign:
	case EStep::ChestOnce:
	case EStep::ChestOther:
	case EStep::ChestFar:
		for (int32 Bot = 1; Bot <= PTM1::ActiveBots(); ++Bot)
		{
			AddCounterChecks(Bot, PTNetTags::Net_Action_Interact, 0, 0, 0);
		}
		break;

	case EStep::InteractMash:
	{
		const int32 Expected = FMath::Max(0, S.InteractMashPresses - GetBurst(PTNetTags::Net_Action_Interact));
		AddCounterChecks(1, PTNetTags::Net_Action_Interact, FMath::Max(1, Expected - S.RateLimitTolerance), Expected, 0);
		break;
	}

	case EStep::InteractFarthest:
		Runner.AddCheck(TEXT("PTTestInteractFarthest reaches the server"), TEXT("Interact invalid >= 1"), [this](FString& Actual)
		{
			Actual = FString::Printf(TEXT("invalid %d"), Delta(1, PTNetTags::Net_Action_Interact).Invalid);
			return Delta(1, PTNetTags::Net_Action_Interact).Invalid >= 1;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Interact, 0, 0, 1);
		break;

	case EStep::StaffGate:
	{
		if (APTPlayerState* PS = State(3))
		{
			PS->SetStaffRole(EPTStaffRole::None);
			UE_LOG(LogPTTest, Display, TEXT("Fixture: %s demoted to None"), *PS->GetPlayerName());
		}
		TMap<FGameplayTag, int32> ExpectedInvalid;
		for (const FPTTestStaffCommand& Command : S.StaffGateCommands)
		{
			++ExpectedInvalid.FindOrAdd(Command.Action);
		}
		for (const TPair<FGameplayTag, int32>& Pair : ExpectedInvalid)
		{
			AddCounterChecks(3, Pair.Key, 0, 0, Pair.Value);
		}
		break;
	}

	case EStep::DebugRateLimit:
	{
		const TPair<int32, FGameplayTag> Mashes[] = { { 1, S.HealMash.Action }, { 2, S.DyeMash.Action } };
		for (const TPair<int32, FGameplayTag>& Mash : Mashes)
		{
			const int32 Bot = Mash.Key;
			const FGameplayTag Action = Mash.Value;
			const int32 Expected = FMath::Max(0, S.DebugMashCount - GetBurst(Action));
			const int32 Min = FMath::Max(0, Expected - S.RateLimitTolerance);
			MashLimited[Bot] = -1;
			// Wait for the mash to settle (no change for half a second), remember the count, then the late call must
			// not add to it: "Burst back to back, then RefillPerSecond".
			double StableSince = -1.0;
			int32 LastSeen = -1;
			Runner.AddCheck(FString::Printf(TEXT("bot %d %s mash is limited"), Bot, *Action.ToString()), FString::Printf(TEXT("%d..%d rate-limited"), Min, Expected),
				[this, Bot, Action, Min, Expected, StableSince, LastSeen](FString& Actual) mutable
				{
					const int32 Count = Delta(Bot, Action).RateLimited;
					Actual = FString::Printf(TEXT("%d rate-limited"), Count);
					if (Count != LastSeen)
					{
						LastSeen = Count;
						StableSince = Now();
						return false;
					}
					if (Count >= Min && Count <= Expected && Now() - StableSince >= 0.5)
					{
						MashLimited[Bot] = Count;
						return true;
					}
					return false;
				});
			Runner.AddFinalCheck(FString::Printf(TEXT("bot %d %s late call accepted"), Bot, *Action.ToString()), TEXT("no new rate-limit after the refill"), [this, Bot, Action](FString& Actual)
			{
				const int32 Count = Delta(Bot, Action).RateLimited;
				Actual = FString::Printf(TEXT("%d rate-limited (after the mash: %d)"), Count, MashLimited[Bot]);
				return MashLimited[Bot] >= 0 && Count == MashLimited[Bot];
			});
			Runner.AddFinalCheck(FString::Printf(TEXT("bot %d %s invalid"), Bot, *Action.ToString()), TEXT("0"), [this, Bot, Action](FString& Actual)
			{
				Actual = FString::FromInt(Delta(Bot, Action).Invalid);
				return Delta(Bot, Action).Invalid == 0;
			});
		}
		break;
	}

	case EStep::Team:
	{
		// The server holds bot 1's new records; the unknown species is refused as Invalid, nothing else is.
		const int32 Expected = S.TeamGiveCount + (GetDefault<UPTCreatureSettings>()->DevStarterSpecies > 0 ? 1 : 0); // plus the dev starter (M2 S5)
		Runner.AddCheck(TEXT("the server holds bot 1's new records (and its dev starter)"), FString::Printf(TEXT("%d records"), Expected), [State, Count = Expected](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
			Actual = Team ? FString::Printf(TEXT("%d records"), Team->Num()) : TEXT("no team");
			return Team && Team->Num() == Count;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_GiveCreature, 0, 0, 1);
		break;
	}

	case EStep::Target:
	{
		// M2 S4 (ADR-013): the dev zone keeps its creatures; bot 1's commands pass; selecting the fainted body is Invalid.
		Runner.AddFinalCheck(TEXT("the dev spawn zone keeps its creatures alive"), FString::Printf(TEXT("%d alive"), S.TargetZoneAlive), [this, Expected = S.TargetZoneAlive](FString& Actual)
		{
			int32 Zones = 0;
			int32 AliveCount = 0;
			// The dev zone only (Tools/unreal/m2s4_creature_assets.py tags it): the biome zones (block 8) have their own tables.
			for (TActorIterator<APTSpawnZone> It(GetWorld()); It; ++It)
			{
				if (It->ActorHasTag(TEXT("PT_M2S4Generated")))
				{
					++Zones;
					AliveCount += It->GetAliveCount();
				}
			}
			Actual = FString::Printf(TEXT("%d alive in %d zone(s)"), AliveCount, Zones);
			return Zones == 1 && AliveCount == Expected;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_SpawnCreature, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_DamageTarget, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_SelectTarget, 0, 0, 1);
		break;
	}

	case EStep::Partner:
	{
		// M2 S5: the brain that runs (plan A unless configured off), the trainer covered, no rescue teleport, clean counters.
		TeleportsAtStart = PTPartnerFollow::GetTotalRescueTeleports();
		const bool bExpectStateTree = GetDefault<UPTCreatureSettings>()->bPartnerUsesStateTree;
		Runner.AddCheck(TEXT("bot 1's partner follows on the planned brain"), bExpectStateTree ? TEXT("StateTree (plan A)") : TEXT("follow component (plan B)"), [this, bExpectStateTree](FString& Actual)
		{
			const APTPlayerController* Bot1 = GetBot(1);
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Bot1 && It; ++It)
			{
				const APTPartnerAIController* Brain = It->GetOwner() == Bot1 ? Cast<APTPartnerAIController>(It->GetController()) : nullptr;
				if (Brain)
				{
					Actual = Brain->IsUsingStateTree() ? TEXT("StateTree (plan A)") : TEXT("follow component (plan B)");
					return Brain->IsUsingStateTree() == bExpectStateTree;
				}
			}
			Actual = TEXT("no partner yet");
			return false;
		});
		Runner.AddCheck(TEXT("bot 1 is covered while its partner is out (combate.md 8)"), TEXT("HasActiveCreature"), [State](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			Actual = PS && PS->HasActiveCreature() ? TEXT("HasActiveCreature") : TEXT("not covered");
			return PS && PS->HasActiveCreature();
		});
		Runner.AddFinalCheck(TEXT("no rescue teleport in a normal follow"), TEXT("0"), [this](FString& Actual)
		{
			const int32 Teleports = PTPartnerFollow::GetTotalRescueTeleports() - TeleportsAtStart;
			Actual = FString::FromInt(Teleports);
			return Teleports == 0;
		});
		Runner.AddFinalCheck(TEXT("bot 1 has no partner out at the end"), TEXT("none"), [State](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			Actual = PS && PS->GetActivePartner() ? TEXT("still out") : TEXT("none");
			return PS && !PS->GetActivePartner();
		});
		AddCounterChecks(1, PTNetTags::Net_Action_TogglePartner, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_DamagePartner, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_HealTeam, 0, 0, 0);
		break;
	}

	case EStep::Moves:
		// M2 S6: exactly two refusals, the second Skill 2 (cooldown) and Skill 1 with no target; the rest went through.
		// M2 S7: the calm creature the partner hit fights back, at the partner (only an attack provokes, ADR-013).
		Runner.AddCheck(TEXT("the hit calm creature fights back at bot 1's partner"), TEXT("targets a partner"), [this](FString& Actual)
		{
			Actual = TEXT("no wild creature targets a partner");
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
			{
				const APTWildAIController* Brain = Cast<APTWildAIController>(It->GetController());
				const APTCreatureCharacter* Target = Brain ? Cast<APTCreatureCharacter>(Brain->GetTarget()) : nullptr;
				if (Target && Target->IsPartner())
				{
					Actual = TEXT("targets a partner");
					return true;
				}
			}
			return false;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_UseMove, 0, 0, 2);
		AddCounterChecks(1, PTNetTags::Net_Action_TogglePartner, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_SelectTarget, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_DamageTarget, 0, 0, 0);
		break;

	case EStep::Wild:
	{
		// M2 S7 (ADR-017): the planned brain, the partner first, then out of the leash it goes home and heals.
		WildCreature.Reset();
		const bool bExpectStateTree = GetDefault<UPTCreatureSettings>()->bWildUsesStateTree;
		Runner.AddCheck(TEXT("an Aggressive creature goes for bot 1's partner first"), TEXT("targets a partner"), [this](FString& Actual)
		{
			Actual = TEXT("no wild creature targets a partner");
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
			{
				const APTWildAIController* Brain = Cast<APTWildAIController>(It->GetController());
				const APTCreatureCharacter* Target = Brain ? Cast<APTCreatureCharacter>(Brain->GetTarget()) : nullptr;
				if (Target && Target->IsPartner() && It->GetTemperament() == EPTTemperament::Aggressive)
				{
					WildCreature = *It;
					Actual = TEXT("targets a partner");
					return true;
				}
			}
			return false;
		});
		Runner.AddCheck(TEXT("it is a Leader with its Variant layer (ADR-019)"), TEXT("Variant.Leader, MaxHealth x LeaderHealthMultiplier"), [this](FString& Actual)
		{
			const UAbilitySystemComponent* ASC = WildCreature.IsValid() ? WildCreature->GetAbilitySystemComponent() : nullptr;
			UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
			const UPTSpeciesData* Species = Catalog && WildCreature.IsValid() ? Catalog->FindLoadedSpecies(WildCreature->GetSpeciesId()) : nullptr;
			if (!ASC || !Species)
			{
				Actual = TEXT("no creature or species");
				return false;
			}
			const float Expected = Species->BaseStats.MaxHealth * GetDefault<UPTCreatureSettings>()->LeaderHealthMultiplier;
			const float MaxHealth = ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
			const bool bTagged = ASC->HasMatchingGameplayTag(PTTags::Variant_Leader);
			Actual = FString::Printf(TEXT("%s, MaxHealth %.0f (expected %.0f)"), bTagged ? TEXT("Variant.Leader") : TEXT("no tag"), MaxHealth, Expected);
			return WildCreature->GetVariant() == EPTCreatureVariant::Leader && bTagged && FMath::IsNearlyEqual(MaxHealth, Expected, 0.5f);
		});
		Runner.AddCheck(TEXT("its brain is the planned one"), bExpectStateTree ? TEXT("StateTree (plan A)") : TEXT("timer (plan B)"), [this, bExpectStateTree](FString& Actual)
		{
			const APTWildAIController* Brain = WildCreature.IsValid() ? Cast<APTWildAIController>(WildCreature->GetController()) : nullptr;
			Actual = !Brain ? TEXT("no brain") : Brain->IsUsingStateTree() ? TEXT("StateTree (plan A)") : TEXT("timer (plan B)");
			return Brain && Brain->IsUsingStateTree() == bExpectStateTree;
		});
		Runner.AddCheck(TEXT("then it chases bot 1's uncovered trainer"), TEXT("targets bot 1's body"), [this](FString& Actual)
		{
			const APTWildAIController* Brain = WildCreature.IsValid() ? Cast<APTWildAIController>(WildCreature->GetController()) : nullptr;
			const APTPlayerController* Bot1 = GetBot(1);
			Actual = Brain ? FString::Printf(TEXT("targets %s"), *GetNameSafe(Brain->GetTarget())) : TEXT("gone");
			return Brain && Bot1 && Bot1->GetPawn() && Brain->GetTarget() == Bot1->GetPawn();
		});
		Runner.AddCheck(TEXT("out of the leash it goes home and heals"), TEXT("no target, home, full HP"), [this](FString& Actual)
		{
			const APTWildAIController* Brain = WildCreature.IsValid() ? Cast<APTWildAIController>(WildCreature->GetController()) : nullptr;
			const UAbilitySystemComponent* ASC = WildCreature.IsValid() ? WildCreature->GetAbilitySystemComponent() : nullptr;
			if (!Brain || !ASC)
			{
				Actual = TEXT("gone");
				return false;
			}
			const float FromHome = FVector::Dist2D(WildCreature->GetActorLocation(), Brain->GetHome());
			const float Health = ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
			const float MaxHealth = ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
			Actual = FString::Printf(TEXT("target %s, %.0f cm from home, HP %.0f/%.0f"), *GetNameSafe(Brain->GetTarget()), FromHome, Health, MaxHealth);
			return !Brain->GetTarget() && FromHome <= 2.f * GetDefault<UPTCreatureSettings>()->HomeArriveDistance && Health >= MaxHealth;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_SpawnCreature, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_TogglePartner, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_SelectTarget, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_DamageTarget, 0, 0, 0);
		break;
	}

	case EStep::Swap:
		// The ignored swap is a game rule, never a rejection: 0 invalid, 0 rate-limited.
		AddCounterChecks(1, PTNetTags::Net_Action_SwapPartner, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_TogglePartner, 0, 0, 0);
		break;

	case EStep::Items:
	{
		// M3 (ADR-021): the server's copy of bot 1's items obeys the invariants; an honest "no" is never a rejection.
		Runner.AddFinalCheck(TEXT("the server's copy of bot 1's items keeps the invariants"), TEXT("ok"), [State](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
			FString Why;
			const bool bOk = Inventory && PTInventory::CheckInvariants(Inventory->GetItems(), Inventory->MakeRules(), &Why);
			Actual = bOk ? TEXT("ok") : (Inventory ? Why : TEXT("no inventory"));
			return bOk;
		});
		Runner.AddFinalCheck(TEXT("bots 2 and 3 got nothing"), TEXT("0 items, 0 money"), [State](FString& Actual)
		{
			int32 Items = 0;
			int64 Money = 0;
			for (int32 Bot = 2; Bot <= 3; ++Bot)
			{
				const APTPlayerState* PS = State(Bot);
				Items += PS && PS->GetInventory() ? PS->GetInventory()->GetItems().Num() : 0;
				Money += PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0;
			}
			Actual = FString::Printf(TEXT("%d items, %lld money"), Items, Money);
			return Items == 0 && Money == 0;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_ClearItems, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_MoveItem, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_GiveItem, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_GiveMoney, 0, 0, 1); // the negative amount
		break;
	}

	case EStep::ItemsFlow:
	{
		// M3 end to end (F3, F4): the server's copy has every granted unit somewhere, the depot holds what was stored, the
		// mail is empty at the end, and the depot move from far away was refused.
		Runner.AddFinalCheck(TEXT("the server holds every granted unit, the stored ones in the depot, no mail left"),
			FString::Printf(TEXT("%d units, %d in the depot, 0 mails"), S.ItemsUniqueCount, S.ItemsStoreCount - 1), [State, &S](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
			if (!Inventory)
			{
				Actual = TEXT("no inventory");
				return false;
			}
			FString Why;
			const int32 Units = Inventory->CountOf(S.ItemsUniqueItem);
			const int32 InDepot = PTInventory::CountIn(Inventory->GetItems(), FPTItemLocation(EPTContainerKind::Depot));
			const bool bInvariants = PTInventory::CheckInvariants(Inventory->GetItems(), Inventory->MakeRules(), &Why);
			Actual = FString::Printf(TEXT("%d units, %d in the depot, %d mails%s"), Units, InDepot, Inventory->GetMails().Num(), bInvariants ? TEXT("") : *(TEXT(", ") + Why));
			// One stored item came back to the bag before the bot walked away (the valid depot -> bag move).
			return bInvariants && Units == S.ItemsUniqueCount && InDepot == S.ItemsStoreCount - 1 && Inventory->GetMails().Num() == 0;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_GiveItem, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_ClaimMail, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_MoveItem, 0, 0, 1); // the depot move from far away
		AddCounterChecks(1, PTNetTags::Net_Action_Interact, 0, 0, 0);
		break;
	}

	case EStep::Loot:
	{
		// M4 (F10, F15): fixture: a seed with which the step's item drops (the rolls are the server's own, in sheet order:
		// simulated here with the same arithmetic, so the check is deterministic without touching the odds).
		SeedLootFixture();
		Runner.AddFinalCheck(TEXT("the server's loot record: bot 1 owned the defeat and got the item, all of it in its containers (creatures drop no money: economia-proposta.md)"),
			TEXT("owner bot 1, item granted"), [this, State, &S](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			const UPTLootSubsystem* Loot = UPTLootSubsystem::Get(this);
			const FPTLootResult* Last = Loot && PS ? Loot->GetLastLoot(PS) : nullptr;
			const UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
			if (!Last || !Inventory)
			{
				Actual = TEXT("no loot recorded for bot 1");
				return false;
			}
			// Money is no longer a drop (2026-10-13); a sheet that still had some would have to be in the wallet.
			bool bAllThere = Last->Money <= 0 || (PS->GetWallet() && PS->GetWallet()->GetBalance() >= Last->Money);
			bool bItem = false;
			for (const FPTItemGrant& Grant : Last->Items)
			{
				bAllThere &= Inventory->CountOf(Grant.ItemId) >= Grant.Count;
				bItem |= Grant.ItemId == S.LootItem;
			}
			Actual = FString::Printf(TEXT("species %d, %d item kinds, %lld money, %d mailed, item %s, all there %s"), Last->SpeciesId, Last->Items.Num(), Last->Money,
				Last->MailedUnits, bItem ? TEXT("yes") : TEXT("no"), bAllThere ? TEXT("yes") : TEXT("no"));
			return bItem && bAllThere && Last->SpeciesId == S.TargetSpawnSpecies;
		});
		Runner.AddFinalCheck(TEXT("bots 2 and 3 got no loot"), TEXT("none"), [this, State](FString& Actual)
		{
			const UPTLootSubsystem* Loot = UPTLootSubsystem::Get(this);
			const bool bNone = Loot && !Loot->GetLastLoot(State(2)) && !Loot->GetLastLoot(State(3));
			Actual = bNone ? TEXT("none") : TEXT("someone else was given loot");
			return bNone;
		});
		Runner.AddFinalCheck(TEXT("the drop rolls are in the server's roll log (F15)"), TEXT(">= 2 Drop rolls"), [this](FString& Actual)
		{
			const UPTRandomSubsystem* Rolls = UPTRandomSubsystem::Get(this);
			int32 Drops = 0;
			for (const FPTRollRecord& Record : Rolls ? Rolls->GetRecentRolls() : TArray<FPTRollRecord>())
			{
				Drops += Record.Reason.ToString().StartsWith(TEXT("Drop.")) ? 1 : 0;
			}
			Actual = FString::Printf(TEXT("%d Drop rolls"), Drops);
			return Drops >= 2;
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_ClearItems, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_UseMove, 0, 0, 0);
		break;
	}

	case EStep::UseItem:
		// M4: an honest "no" (full bar, no creature out) is never a rejection; an item with no use is Invalid, once.
		AddCounterChecks(1, PTNetTags::Net_Action_UseItem, 0, 0, 1);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_GiveItem, 0, 0, 0);
		break;

	case EStep::Status:
		// M4: three statuses asked (one on an immune body: said in the staff log, not a rejection), one unknown: Invalid.
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_Status, 0, 0, 1);
		break;

	case EStep::Capture:
	{
		// M4 (Vol. 2 ch. 11): two throws by bot 1 (one forced to fail, one forced to succeed): no rejection, both rolled
		// and logged (F15), the potential of the caught creature rolled per stat, one creature caught.
		AddCounterChecks(1, PTNetTags::Net_Action_Capture, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_ForceCapture, 0, 0, 0);
		const UPTCaptureSubsystem* Capture = UPTCaptureSubsystem::Get(this);
		const int32 CapturedBefore = Capture ? Capture->GetCapturedCount() : 0;
		Runner.AddFinalCheck(TEXT("the server's roll log has the capture's chance rolls and the potential rolls"), TEXT(">= 2 chance rolls, >= 6 potential rolls, 1 capture"),
			[this, CapturedBefore](FString& Actual)
		{
			const UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
			const UPTCaptureSubsystem* Subsystem = UPTCaptureSubsystem::Get(this);
			int32 ChanceRolls = 0;
			int32 PotentialRolls = 0;
			for (const FPTRollRecord& Roll : Random ? Random->GetRecentRolls() : TArray<FPTRollRecord>())
			{
				ChanceRolls += Roll.Reason == TEXT("Capture.Chance") ? 1 : 0;
				PotentialRolls += Roll.Reason == TEXT("Capture.Potential") ? 1 : 0;
			}
			const int32 Captured = Subsystem ? Subsystem->GetCapturedCount() - CapturedBefore : -1;
			Actual = FString::Printf(TEXT("%d chance rolls, %d potential rolls, %d captures"), ChanceRolls, PotentialRolls, Captured);
			return ChanceRolls >= 2 && PotentialRolls >= 6 && Captured == 1;
		});
		break;
	}

	case EStep::Shapes:
		// The two wild creatures of this step stand still (this step only): a Passive one that wandered out of the circle
		// before the cast failed the step once in six runs (2026-10-09).
		ShapesWanderRadiusBefore = GetMutableDefault<UPTCreatureSettings>()->WanderRadius;
		GetMutableDefault<UPTCreatureSettings>()->WanderRadius = 0.f;
		// M4: the staff command put two moves of the species' list in the partner's slots: never refused.
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_EquipMove, 0, 0, 0);
		break;

	case EStep::Evolve:
		// M4 (Vol. 2 ch. 12.3): two requests by bot 1 (one below the trainer level: an honest no; one that evolves): no
		// rejection, and the server's own team has the evolved creature.
		AddCounterChecks(1, PTNetTags::Net_Action_Evolve, 0, 0, 0);
		Runner.AddFinalCheck(TEXT("the server's team of bot 1 has a creature of the evolved species"), TEXT("yes"), [State, Species = S.EvolveToSpecies](FString& Actual)
		{
			const APTPlayerState* PS = State(1);
			const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
			const bool bFound = Team && Team->GetRecords().ContainsByPredicate([Species](const FPTCreatureInstance& Record) { return Record.SpeciesId == Species; });
			Actual = bFound ? TEXT("yes") : TEXT("no");
			return bFound;
		});
		break;

	case EStep::Obstacles:
	{
		// Night item 30 (capacidades.md): beside bot 1, a tree that needs Cut and one that needs Dive (no starter
		// creature has Dive). Bot 1 gets a creature with Cut and uses both: only the first goes.
		Obstacles.Reset();
		const APawn* Trainer = Body(1);
		UWorld* World = GetWorld();
		const TPair<FGameplayTag, float> Kinds[] = { { PTTags::Capability_Cut, -120.f }, { PTTags::Capability_Dive, 120.f } };
		for (const TPair<FGameplayTag, float>& Kind : Kinds)
		{
			if (!Trainer || !World)
			{
				break;
			}
			const FVector At = Trainer->GetActorLocation() + Trainer->GetActorForwardVector() * S.ObstacleDistance + Trainer->GetActorRightVector() * Kind.Value
				- FVector(0.f, 0.f, 90.f);
			APTFieldObstacle* Obstacle = World->SpawnActorDeferred<APTFieldObstacle>(APTFieldObstacle::StaticClass(), FTransform(At));
			if (Obstacle)
			{
				Obstacle->SetRequiredCapability(Kind.Key);
				Obstacle->FinishSpawning(FTransform(At));
				Obstacles.Add(Obstacle);
			}
		}
		Runner.AddFinalCheck(TEXT("server: the tree that needs Cut was cleared, the one that needs Dive stays"), TEXT("cleared, stays"), [this](FString& Actual)
		{
			const APTFieldObstacle* CutTree = Obstacles.IsValidIndex(0) ? Obstacles[0].Get() : nullptr;
			const APTFieldObstacle* DiveTree = Obstacles.IsValidIndex(1) ? Obstacles[1].Get() : nullptr;
			Actual = !CutTree || !DiveTree ? FString(TEXT("not placed"))
				: FString::Printf(TEXT("%s, %s"), CutTree->IsCleared() ? TEXT("cleared") : TEXT("stands"), DiveTree->IsCleared() ? TEXT("cleared") : TEXT("stays"));
			return CutTree && DiveTree && CutTree->IsCleared() && !DiveTree->IsCleared();
		});
		AddCounterChecks(1, PTNetTags::Net_Action_Interact, 0, 0, 0);
		break;
	}

	case EStep::MoveUpgrade:
		// M4: upgrades, a refused one for lack of points (an honest no), two swaps of the bar and a refund: no rejection.
		AddCounterChecks(1, PTNetTags::Net_Action_UpgradeMove, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_RefundMove, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_EquipMove, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_GiveMovePoints, 0, 0, 0);
		break;

	case EStep::Dex:
		// M4 (Vol. 2 ch. 9 and 11.3): the zone's shiny rolls are in the server's roll log (F15), and bot 1 threw one
		// ball at a shiny body: nothing rejected.
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_ForceShiny, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_Capture, 0, 0, 0);
		Runner.AddFinalCheck(TEXT("the spawn zone's shiny rolls are in the server's roll log"), TEXT(">= 1 Spawn.Shiny roll"), [this](FString& Actual)
		{
			const UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
			int32 Rolls = 0;
			for (const FPTRollRecord& Roll : Random ? Random->GetRecentRolls() : TArray<FPTRollRecord>())
			{
				Rolls += Roll.Reason == TEXT("Spawn.Shiny") ? 1 : 0;
			}
			Actual = FString::Printf(TEXT("%d Spawn.Shiny rolls"), Rolls);
			return Rolls >= 1;
		});
		break;

	case EStep::CreatureDepot:
		// M4: every request of bot 1 was either done or an honest no (away from the depot, the last creature): none rejected.
		AddCounterChecks(1, PTNetTags::Net_Action_MoveCreature, 0, 0, 0);
		break;

	case EStep::Panels:
		// The moves panel and the bag used through the gamepad's list navigation: plain requests, none rejected.
		AddCounterChecks(1, PTNetTags::Net_Action_EquipMove, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_UpgradeMove, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_MoveItem, 0, 0, 0);
		break;

	case EStep::SeasonPass:
	{
		APTPlayerState* PS = State(1);
		if (PS)
		{
			PS->GetSeasonPass()->Restore({});
			PS->GetInventory()->RestoreItems({});
			PS->GetSeasonPass()->Notify(TEXT("Quest"), TEXT("Battery.SeasonPass"));
		}
		// The second claim is answered with a notice, never a rejection (an honest double click).
		AddCounterChecks(1, PTNetTags::Net_Action_PassClaim, 0, 0, 0);
		Runner.AddFinalCheck(TEXT("one reward despite a repeated RPC"), TEXT("5 potions, claimed"),
			[State](FString& Actual)
		{
			const APTPlayerState* Player = State(1);
			int32 Count = 0;
			if (Player)
			{
				for (const FPTItemInstance& Item : Player->GetInventory()->GetItems())
				{
					Count += Item.ItemId == 1 ? Item.Count : 0;
				}
			}
			Actual = FString::FromInt(Count);
			const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Active(FDateTime::UtcNow());
			return Player && Season && Count == 5 && Player->GetSeasonPass()->Claimed(Season->SeasonId, 1);
		});
		break;
	}
	case EStep::Quests:
		GetMutableDefault<UPTQuestSettings>()->bPayRewards = true;
		AddCounterChecks(1, PTNetTags::Net_Action_Debug_QuestEvent, 0, 0, 0);
		break;

	case EStep::PartnerOrders:
		// The automatic Attack is on for this step only (the other steps count every move). Stay / Come back and the one
		// commanded Attack are plain requests: none rejected.
		GetMutableDefault<UPTCombatSettings>()->bAutoBasicAttack = true;
		AddCounterChecks(1, PTNetTags::Net_Action_PartnerStay, 0, 0, 0);
		AddCounterChecks(1, PTNetTags::Net_Action_UseMove, 0, 0, 0);
		break;

	case EStep::Contested:
	{
		// M4, two players on the same body (captura.md 2 and 3): the server records what waited on each body with loot
		// seen in this step, and at the end adds up who got what. The owner's time is shortened for this step only (the
		// game's 25 s is longer than a battery body lasts).
		SeedLootFixture();
		// Two lines on every body of this step, whatever the game's drop sheet says (creatures drop no money since
		// 2026-10-13, so the sheet alone no longer guarantees a second line).
		if (UPTItemSubsystem* Items = UPTItemSubsystem::Get(this))
		{
			TArray<FPTDropEntry> Sheet;
			for (const int32 ItemId : { S.LootItem, S.ContestSecondItem })
			{
				FPTDropEntry& Entry = Sheet.AddDefaulted_GetRef();
				Entry.SpeciesId = S.TargetSpawnSpecies;
				Entry.ItemId = ItemId;
				Entry.Chance = 1.f;
			}
			Items->SetDropOverride(S.TargetSpawnSpecies, Sheet);
		}
		UPTCreatureSettings* CreatureSettings = GetMutableDefault<UPTCreatureSettings>();
		ContestOwnerSecondsBefore = CreatureSettings->BodyOwnerSeconds;
		CreatureSettings->BodyOwnerSeconds = S.ContestOwnerSeconds;
		ContestRecorded = 0;
		ContestIgnored.Reset();
		for (TActorIterator<APTCreatureCharacter> It(GetWorld()); It; ++It)
		{
			if (It->IsBody())
			{
				ContestIgnored.Add(*It); // left by the steps before
			}
		}
		for (int32 Index = 0; Index < 2; ++Index)
		{
			ContestBodies[Index].Reset();
			ContestItems[Index].Reset();
			ContestMoney[Index] = 0;
		}
		for (int32 Bot = 1; Bot <= 2; ++Bot)
		{
			const APTPlayerState* PS = State(Bot);
			ContestWalletBefore[Bot] = PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() : 0;
		}
		Runner.AddTask([this]()
		{
			const UPTLootSubsystem* Loot = UPTLootSubsystem::Get(this);
			for (TActorIterator<APTCreatureCharacter> It(GetWorld()); Loot && ContestRecorded < 2 && It; ++It)
			{
				const FPTLootResult* Waiting = It->IsBody() && !ContestIgnored.Contains(*It) ? Loot->GetWaitingLoot(*It) : nullptr;
				if (Waiting && (ContestRecorded == 0 || ContestBodies[0].Get() != *It))
				{
					ContestBodies[ContestRecorded] = *It;
					ContestMoney[ContestRecorded] = Waiting->Money;
					for (const FPTItemGrant& Grant : Waiting->Items)
					{
						ContestItems[ContestRecorded].Emplace(Grant.ItemId, Grant.Count);
					}
					UE_LOG(LogPTTest, Display, TEXT("Contested: body %d is %s, with %d item kinds and %lld money"), ContestRecorded + 1, *It->GetName(),
						Waiting->Items.Num(), Waiting->Money);
					++ContestRecorded;
				}
			}
			return ContestRecorded >= 2;
		});
		Runner.AddFinalCheck(TEXT("what waited on the first body went to the two takers, each unit to one of them (nothing twice, nothing lost)"),
			TEXT("items and money add up"), [this, State](FString& Actual)
		{
			if (ContestRecorded < 1)
			{
				Actual = TEXT("no body with loot was seen");
				return false;
			}
			bool bAddsUp = true;
			for (const TPair<int32, int32>& Item : ContestItems[0])
			{
				int32 Have[3] = { 0, 0, 0 };
				for (int32 Bot = 1; Bot <= 2; ++Bot)
				{
					const APTPlayerState* PS = State(Bot);
					Have[Bot] = PS && PS->GetInventory() ? PS->GetInventory()->CountOf(Item.Key) : 0;
				}
				bAddsUp &= Have[1] + Have[2] == Item.Value;
				Actual += FString::Printf(TEXT("item %d: %d + %d of %d; "), Item.Key, Have[1], Have[2], Item.Value);
			}
			int64 Gained[3] = { 0, 0, 0 };
			for (int32 Bot = 1; Bot <= 2; ++Bot)
			{
				const APTPlayerState* PS = State(Bot);
				Gained[Bot] = PS && PS->GetWallet() ? PS->GetWallet()->GetBalance() - ContestWalletBefore[Bot] : 0;
			}
			bAddsUp &= Gained[1] + Gained[2] == ContestMoney[0];
			Actual += FString::Printf(TEXT("money: %lld + %lld of %lld"), Gained[1], Gained[2], ContestMoney[0]);
			return bAddsUp && (ContestItems[0].Num() > 0 || ContestMoney[0] > 0);
		});
		Runner.AddFinalCheck(TEXT("the loot nobody took from the second body expired with it"), TEXT("had loot, body gone"), [this](FString& Actual)
		{
			const bool bHadLoot = ContestRecorded >= 2 && (ContestItems[1].Num() > 0 || ContestMoney[1] > 0);
			const bool bGone = ContestRecorded >= 2 && !ContestBodies[1].IsValid();
			Actual = FString::Printf(TEXT("%s, %s"), bHadLoot ? TEXT("had loot") : TEXT("no second body with loot"), bGone ? TEXT("body gone") : TEXT("body still there"));
			return bHadLoot && bGone;
		});
		Runner.AddFinalCheck(TEXT("balls: two each, three throws; only the one capture spent a ball"), TEXT("1 and 2"), [this, State, &S](FString& Actual)
		{
			int32 Balls[3] = { 0, -1, -1 };
			for (int32 Bot = 1; Bot <= 2; ++Bot)
			{
				const APTPlayerState* PS = State(Bot);
				Balls[Bot] = PS && PS->GetInventory() ? PS->GetInventory()->CountOf(S.CaptureBallItem) : -1;
			}
			Actual = FString::Printf(TEXT("bot 1: %d, bot 2: %d"), Balls[1], Balls[2]);
			return FMath::Min(Balls[1], Balls[2]) == 1 && FMath::Max(Balls[1], Balls[2]) == 2;
		});
		for (int32 Bot = 1; Bot <= 2; ++Bot)
		{
			AddCounterChecks(Bot, PTNetTags::Net_Action_TakeLoot, 0, 0, 0);
			AddCounterChecks(Bot, PTNetTags::Net_Action_Capture, 0, 0, 0);
		}
		break;
	}

	case EStep::PerfLow:
	case EStep::PerfEpic:
	case EStep::PerfCombat:
		// Measured every frame by SamplePerfNetwork; results added in FinishStep.
		break;

	case EStep::Shots:
	case EStep::MemReport:
	case EStep::None:
	case EStep::Done:
		break;
	}
}

void UPTM1ServerController::SeedLootFixture()
{
	const UPTTestSettings& S = Settings();
	const UPTItemSubsystem* Catalog = UPTItemSubsystem::Get(this);
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
	const TArray<FPTDropEntry> Sheet = Catalog ? Catalog->FindDrops(S.TargetSpawnSpecies) : TArray<FPTDropEntry>();
	int32 Seed = INDEX_NONE;
	for (int32 Candidate = 1; Candidate <= 500 && Seed == INDEX_NONE && Random; ++Candidate)
	{
		FRandomStream Stream(Candidate);
		const FPTLootResult Simulated = PTLoot::Roll(Sheet, /*bLeader*/ false,
			[&Stream](const FPTDropEntry& Entry) { return PTRandom::Succeeds(Entry.Chance, Stream.FRand()); },
			[&Stream](const FPTDropEntry& Entry) { return PTRandom::RangeValue(Entry.Min, Entry.Max, Stream.FRand()); });
		if (Simulated.Items.ContainsByPredicate([&S](const FPTItemGrant& Grant) { return Grant.ItemId == S.LootItem; }))
		{
			Seed = Candidate;
		}
	}
	if (Random && Seed != INDEX_NONE)
	{
		Random->SetSeed(Seed);
	}
	UE_LOG(LogPTTest, Display, TEXT("Fixture: loot roll seed %d (%d drop entries for species %d)"), Seed, Sheet.Num(), S.TargetSpawnSpecies);
}

void UPTM1ServerController::OnStepExit(EStep Step)
{
	switch (Step)
	{
	case EStep::Obstacles:
		for (const TWeakObjectPtr<APTFieldObstacle>& Obstacle : Obstacles)
		{
			if (Obstacle.IsValid())
			{
				Obstacle->Destroy();
			}
		}
		Obstacles.Reset();
		break;
	case EStep::Relevance:
		if (APTPlayerController* Bot3 = GetBot(3))
		{
			if (APawn* Pawn = Bot3->GetPawn())
			{
				Pawn->SetNetCullDistanceSquared(Pawn->GetClass()->GetDefaultObject<APawn>()->GetNetCullDistanceSquared());
			}
		}
		break;
	case EStep::StaffGate:
		if (APTPlayerController* Bot3 = GetBot(3))
		{
			if (APTPlayerState* PS = Bot3->GetPlayerState<APTPlayerState>())
			{
				PS->SetStaffRole(GetDefault<UPTStaffSettings>()->GetDevStaffRole());
			}
		}
		break;
	case EStep::PartnerOrders:
		GetMutableDefault<UPTCombatSettings>()->bAutoBasicAttack = false;
		break;
	case EStep::Quests:
		GetMutableDefault<UPTQuestSettings>()->bPayRewards = false;
		break;
	case EStep::Contested:
		GetMutableDefault<UPTCreatureSettings>()->BodyOwnerSeconds = ContestOwnerSecondsBefore;
		if (UPTItemSubsystem* Items = UPTItemSubsystem::Get(this))
		{
			Items->ClearDropOverrides();
		}
		break;
	case EStep::Shapes:
		GetMutableDefault<UPTCreatureSettings>()->WanderRadius = ShapesWanderRadiusBefore;
		break;
	default:
		break;
	}
}
