// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTWildAIController.h"
#include "Creatures/PTCreatureVariants.h"
#include "Abilities/PTCombatEffects.h"
#include "AbilitySystemGlobals.h"
#include "NavigationSystem.h"
#include "Attributes/PTManaSet.h"
#include "Characters/PTCharacterBase.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTCombatResolution.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTHostility.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTMoveData.h"
#include "Combat/PTMoveShapes.h"
#include "Attributes/PTVitalSet.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Combat/PTKillCredit.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/OverlapResult.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Navigation/PathFollowingComponent.h"
#include "StateTree.h"
#include "StateTreeExecutionContext.h"
#include "TimerManager.h"

// --- Pure rules ----------------------------------------------------------------------------------------------------

float PTWild::ReactRadius(EPTTemperament Temperament, float AggroRadius)
{
	// Passive: only when attacked (ADR-013). Aggressive (a Leader, ADR-019): whoever comes within AggroRadius.
	return Temperament == EPTTemperament::Aggressive ? AggroRadius : 0.f;
}

int32 PTWild::PickTarget(const TArray<FPTWildCandidate>& Candidates, float Radius, float MaxHeightDelta)
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const FPTWildCandidate& Candidate = Candidates[Index];
		if (!Candidate.bCanTarget || Candidate.Distance > Radius || FMath::Abs(Candidate.HeightDelta) > MaxHeightDelta)
		{
			continue;
		}
		if (Best == INDEX_NONE)
		{
			Best = Index;
			continue;
		}
		const FPTWildCandidate& Current = Candidates[Best];
		// Creatures first (it prefers the partner to the trainer), then the nearest.
		if (Candidate.bIsCreature != Current.bIsCreature ? Candidate.bIsCreature : Candidate.Distance < Current.Distance)
		{
			Best = Index;
		}
	}
	return Best;
}

EPTWildSideTarget PTWild::PickSideTarget(bool bPartnerTargetable, bool bTrainerTargetable, bool bTrainerAlive, bool bPartnerBodyOut)
{
	if (bPartnerTargetable)
	{
		return EPTWildSideTarget::Partner;
	}
	if (bTrainerAlive && bTrainerTargetable)
	{
		return EPTWildSideTarget::Trainer;
	}
	return bTrainerAlive && bPartnerBodyOut ? EPTWildSideTarget::Wait : EPTWildSideTarget::None;
}

bool PTWild::ShouldUseSelfMove(bool bHeals, bool bHurt, bool bBuffs, bool bHasBuff)
{
	return (bHeals && bHurt) || (bBuffs && !bHasBuff);
}

bool PTWild::IsWastedEffectMove(float Power, float EffectOnlyPower, bool bLeavesStatus, bool bTargetHasStatus, bool bLeavesDebuff, bool bTargetHasDebuff)
{
	if (Power > EffectOnlyPower || (!bLeavesStatus && !bLeavesDebuff))
	{
		return false; // it hurts, or it is a plain weak attack
	}
	return (!bLeavesStatus || bTargetHasStatus) && (!bLeavesDebuff || bTargetHasDebuff);
}

bool PTWild::ShouldGiveUp(bool bEncounter, float DistanceFromHome, float SecondsWithoutMove, float LeashRadius, float LeashSeconds)
{
	return !bEncounter && ShouldLeash(DistanceFromHome, SecondsWithoutMove, LeashRadius, LeashSeconds);
}

bool PTWild::HoldsWithoutTarget(bool bEncounter, EPTWildSideTarget Choice)
{
	return bEncounter || Choice == EPTWildSideTarget::Wait;
}

bool PTWild::HealsAtHome(bool bEncounter)
{
	return !bEncounter;
}

bool PTWild::ShouldLeash(float DistanceFromHome, float SecondsWithoutMove, float LeashRadius, float LeashSeconds)
{
	return DistanceFromHome > LeashRadius || SecondsWithoutMove > LeashSeconds;
}

// --- Controller ----------------------------------------------------------------------------------------------------

APTWildAIController::APTWildAIController()
{
	StateTree = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTree"));
	StateTree->SetStartLogicAutomatically(false);
	FallbackBrain = CreateDefaultSubobject<UPTWildBrainComponent>(TEXT("FallbackBrain"));
}

void APTWildAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Home = InPawn ? InPawn->GetActorLocation() : FVector::ZeroVector;
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DamagedHandle = Events->OnDamaged().AddUObject(this, &ThisClass::HandleDamaged);
	}
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	if (!Settings->bWildUsesStateTree || Settings->WildStateTree.IsNull())
	{
		StartBrain(nullptr);
		return;
	}
	TreeHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Settings->WildStateTree.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this]()
		{
			StartBrain(GetDefault<UPTCreatureSettings>()->WildStateTree.Get());
		}));
}

void APTWildAIController::StartBrain(UStateTree* Tree)
{
	if (!GetPawn())
	{
		return;
	}
	if (Tree)
	{
		StateTree->SetStateTree(Tree);
		StateTree->StartLogic();
		bUsingStateTree = StateTree->IsRunning();
	}
	if (!bUsingStateTree)
	{
		FallbackBrain->StartThinking();
	}
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: wild brain runs on %s"), *GetNameSafe(GetPawn()), bUsingStateTree ? TEXT("the StateTree") : TEXT("plan B"));
}

void APTWildAIController::OnUnPossess()
{
	StateTree->StopLogic(TEXT("unpossessed"));
	FallbackBrain->StopThinking();
	bUsingStateTree = false;
	Super::OnUnPossess();
}

void APTWildAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDamaged().Remove(DamagedHandle);
	}
	Super::EndPlay(EndPlayReason);
}

namespace
{
	/** The trainer behind an actor: a partner's owner, or a trainer body's own controller. */
	AController* FindTrainerOf(const AActor* Actor)
	{
		if (const APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(Actor))
		{
			return Creature->IsPartner() ? Cast<AController>(Creature->GetOwner()) : nullptr;
		}
		const APawn* Pawn = Cast<APawn>(Actor);
		return Pawn ? Pawn->GetController() : nullptr;
	}
}

void APTWildAIController::HandleDamaged(const FPTDamagedEvent& Event)
{
	// An attack provokes (ADR-013): world damage has no attacker.
	if (Event.Victim.Get() == GetPawn() && Event.Attacker.IsValid() && !Event.bMiss)
	{
		Provoker = Event.Attacker;
		if (AController* Trainer = FindTrainerOf(Event.Attacker.Get()))
		{
			Aggressor = Trainer;
		}
	}
}

void APTWildAIController::Provoke(AController* Trainer)
{
	// A player picked it to attack (ServerSelectTarget, explicit): it fights that side from its next think on.
	if (Trainer && HasAuthority() && GetPawn() && !UPTCombatLibrary::IsDead(GetPawn()) && !Target.IsValid())
	{
		Aggressor = Trainer;
	}
}

AActor* APTWildAIController::ResolveSideTarget(EPTWildSideTarget& OutChoice) const
{
	OutChoice = EPTWildSideTarget::None;
	const APawn* Body = GetPawn();
	const AController* Trainer = Aggressor.Get();
	if (!Body || !Trainer)
	{
		return nullptr;
	}
	const float MaxHeight = GetDefault<UPTCreatureSettings>()->MaxTargetHeightDelta;
	const auto MayChoose = [Body, MaxHeight](const AActor* Other)
	{
		return Other && !UPTCombatLibrary::IsDead(Other) && UPTHostility::CanTarget(Body, Other)
			&& FMath::Abs(Other->GetActorLocation().Z - Body->GetActorLocation().Z) <= MaxHeight;
	};
	const APTPlayerState* PS = Trainer->GetPlayerState<APTPlayerState>();
	APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
	APawn* TrainerBody = Trainer->GetPawn();
	OutChoice = PTWild::PickSideTarget(MayChoose(Partner), MayChoose(TrainerBody), TrainerBody && !UPTCombatLibrary::IsDead(TrainerBody), Partner != nullptr);
	return OutChoice == EPTWildSideTarget::Partner ? static_cast<AActor*>(Partner) : OutChoice == EPTWildSideTarget::Trainer ? TrainerBody : nullptr;
}

void APTWildAIController::EndFight()
{
	if (APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetPawn()))
	{
		Body->SetCombatFacing(nullptr); // back to turning with its movement (the walk home)
	}
	Target.Reset();
	Provoker.Reset();
	Aggressor.Reset();
	bChasing = false;
	StopMovement();
}

EPTTemperament APTWildAIController::GetTemperament() const
{
	const APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetPawn());
	return Body ? Body->GetTemperament() : EPTTemperament::Passive;
}

bool APTWildAIController::AcquireTarget()
{
	APawn* Body = GetPawn();
	if (!Body || UPTCombatLibrary::IsDead(Body))
	{
		return false;
	}
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	// An attacker first, if it may still be chosen.
	if (AActor* Attacker = Provoker.Get())
	{
		if (!UPTCombatLibrary::IsDead(Attacker) && UPTHostility::CanTarget(Body, Attacker))
		{
			Target = Attacker;
			SecondsWithoutMove = 0.f;
			return true;
		}
		Provoker.Reset();
	}
	// The side that attacked or picked it (the partner first, else the trainer), if someone there may be chosen.
	if (Aggressor.IsValid())
	{
		EPTWildSideTarget Choice;
		if (AActor* SideTarget = ResolveSideTarget(Choice))
		{
			Target = SideTarget;
			SecondsWithoutMove = 0.f;
			UE_LOG(LogPTGameplay, Log, TEXT("%s (wild) answers %s: targets %s"), *Body->GetName(), *GetNameSafe(Aggressor.Get()), *SideTarget->GetName());
			return true;
		}
		if (Choice == EPTWildSideTarget::None)
		{
			Aggressor.Reset();
		}
	}
	const float Radius = PTWild::ReactRadius(GetTemperament(), Settings->AggroRadius);
	if (Radius <= 0.f)
	{
		return false;
	}
	// A spatial query (physics broadphase), not a scan of the world (book 8.3).
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PTWildAcquire), false, Body);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Body->GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Radius), Params);
	TArray<FPTWildCandidate> Candidates;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const APTCharacterBase* Other = Cast<APTCharacterBase>(Overlap.GetActor());
		if (!Other || Other == Body || UPTCombatLibrary::IsDead(Other) || Candidates.ContainsByPredicate([Other](const FPTWildCandidate& C) { return C.Actor == Other; }))
		{
			continue;
		}
		FPTWildCandidate& Candidate = Candidates.AddDefaulted_GetRef();
		Candidate.Actor = Other;
		Candidate.Distance = FVector::Dist2D(Other->GetActorLocation(), Body->GetActorLocation());
		Candidate.HeightDelta = Other->GetActorLocation().Z - Body->GetActorLocation().Z;
		Candidate.bIsCreature = Other->IsA<APTCreatureCharacter>();
		Candidate.bCanTarget = UPTHostility::CanTarget(Body, Other);
	}
	const int32 Pick = PTWild::PickTarget(Candidates, Radius, Settings->MaxTargetHeightDelta);
	if (Pick == INDEX_NONE)
	{
		return false;
	}
	Target = const_cast<AActor*>(Candidates[Pick].Actor);
	Aggressor = FindTrainerOf(Target.Get());
	SecondsWithoutMove = 0.f;
	UE_LOG(LogPTGameplay, Log, TEXT("%s (wild) targets %s"), *Body->GetName(), *GetNameSafe(Target.Get()));
	return true;
}

bool APTWildAIController::TickFight(float DeltaTime)
{
	APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetPawn());
	AActor* Current = Target.Get();
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const UPTCombatSettings* Combat = GetDefault<UPTCombatSettings>();
	SecondsWithoutMove += DeltaTime;
	if (!Body || UPTCombatLibrary::IsDead(Body))
	{
		EndFight();
		return false;
	}
	const bool bEncounter = PTCreatureVariants::IsTrainerTeam(Body->GetVariant());
	if (PTWild::ShouldGiveUp(bEncounter, FVector::Dist2D(Body->GetActorLocation(), Home), SecondsWithoutMove, Settings->LeashRadius, Settings->LeashSeconds))
	{
		// It gives up and goes home: whoever had it selected loses the selection (hotfix 2026-10-05), so the mark
		// doesn't stay on a creature that left; it can be selected again normally.
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APTPlayerController* Player = Cast<APTPlayerController>(It->Get());
			UPTTargetSelectionComponent* Selection = Player ? Player->GetTargetSelection() : nullptr;
			if (Selection && Selection->GetSelected() == Body)
			{
				Selection->ServerClear();
			}
		}
		EndFight();
		return false;
	}
	const bool bTargetGone = !Current || UPTCombatLibrary::IsDead(Current) || !UPTHostility::CanTarget(Body, Current)
		|| FMath::Abs(Current->GetActorLocation().Z - Body->GetActorLocation().Z) > Settings->MaxTargetHeightDelta;
	if (bTargetGone)
	{
		// The partner fainted, was recalled or disappeared: the fight goes on with its trainer. The trainer died (or
		// nobody of that side may be chosen): it drops the target and goes home.
		EPTWildSideTarget Choice;
		AActor* Next = ResolveSideTarget(Choice);
		if (!Next)
		{
			if (PTWild::HoldsWithoutTarget(bEncounter, Choice))
			{
				// A fainted partner on its way back to the ball still covers its trainer: hold (the leash clock runs).
				// A trainer's or a dungeon's creature always holds: its challenger sends the next one (F03, F10).
				Body->SetCombatFacing(nullptr);
				Target.Reset();
				bChasing = false;
				StopMovement();
				return true;
			}
			EndFight();
			return false;
		}
		if (Next != Current)
		{
			UE_LOG(LogPTGameplay, Log, TEXT("%s (wild) retargets %s"), *Body->GetName(), *Next->GetName());
		}
		Target = Next;
		Current = Next;
		bChasing = false;
	}
	Body->SetCombatFacing(Current); // it faces what it fights, chasing and attacking, until the fight ends
	// The first move that is ready, affordable and in reach (ADR-016: the same abilities as a partner's).
	const UAbilitySystemComponent* ASC = Body->GetAbilitySystemComponent();
	const float Distance = FVector::Dist2D(Body->GetActorLocation(), Current->GetActorLocation());
	float ShortestRange = TNumericLimits<float>::Max();
	float ShortestReach = TNumericLimits<float>::Max();
	const bool bBetweenMoves = ASC->HasMatchingGameplayTag(PTTags::Cooldown_Move_Global);
	// From the last slot down: slot 1 is the Attack (no cost, always ready), so it only fills the gaps between the others.
	for (int32 Slot = PTCreature::NumMoveSlots - 1; Slot >= 0; --Slot)
	{
		const UPTMoveData* Move = Body->GetMoveInSlot(Slot);
		if (!Move)
		{
			continue;
		}
		const bool bReady = !bBetweenMoves && !ASC->HasMatchingGameplayTag(PTTags::GetMoveSlotCooldownTag(Slot))
			&& ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()) >= Move->ManaCost;
		if (Move->Shape == EPTMoveShape::Self)
		{
			// A move on itself, wherever its target is (it never sets the chase distance): a heal only when it is hurt
			// enough, a buff only when it has none running.
			const bool bHurt = ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute())
				< ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) * Combat->WildSelfMoveHealthFraction;
			FGameplayEffectQuery OwnBuff;
			OwnBuff.EffectDefinition = UPTGE_MoveBuff::StaticClass();
			const bool bWanted = PTWild::ShouldUseSelfMove(Move->SelfHealFraction > 0.f, bHurt,
				Move->SelfBuffSeconds > 0.f && Move->SelfBuffAttribute.IsValid(), ASC->GetActiveEffects(OwnBuff).Num() > 0);
			if (bReady && bWanted && Body->UseMoveOn(Slot, nullptr))
			{
				SecondsWithoutMove = 0.f;
				return true;
			}
			continue;
		}
		// A move that only leaves an effect is not thrown at a target that already has it (the Attack fills the gap).
		if (const UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Current))
		{
			FGameplayEffectQuery Weakened;
			Weakened.EffectDefinition = UPTGE_MoveDebuff::StaticClass();
			const bool bLeavesDebuff = Move->TargetDebuffSeconds > 0.f && Move->TargetDebuffAttribute.IsValid();
			if (PTWild::IsWastedEffectMove(Move->Power, Combat->EffectOnlyMovePower, Move->OnHitStatus.IsValid(), Move->OnHitStatus.IsValid() && TargetASC->HasMatchingGameplayTag(Move->OnHitStatus),
				bLeavesDebuff, bLeavesDebuff && TargetASC->GetActiveEffects(Weakened).Num() > 0))
			{
				continue;
			}
		}
		const float MoveReach = PTMoveShapes::GetReach(*Move);
		ShortestRange = FMath::Min(ShortestRange, MoveReach);
		const float Reach = MoveReach + Combat->MoveRangeTolerance + Body->GetSimpleCollisionRadius() + Current->GetSimpleCollisionRadius();
		ShortestReach = FMath::Min(ShortestReach, Reach);
		if (bReady && Distance <= Reach && Body->UseMoveOn(Slot, Current))
		{
			StopMovement();
			bChasing = false;
			SecondsWithoutMove = 0.f;
			return true;
		}
	}
	if (bBetweenMoves && !bChasing && Distance <= ShortestReach)
	{
		return true; // in reach and between two moves (MoveGlobalCooldown): hold still
	}
	if (!bChasing || GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		// One path request toward the moving target; the engine keeps it pointed at it.
		MoveToActor(Current, ShortestRange < TNumericLimits<float>::Max() ? FMath::Max(ShortestRange * 0.8f, 10.f) : 100.f, true, true);
		bChasing = true;
	}
	return true;
}

bool APTWildAIController::TickIdle(float DeltaTime)
{
	if (AcquireTarget())
	{
		StopWandering();
		return true;
	}
	TickWander(DeltaTime);
	return false;
}

void APTWildAIController::TickWander(float DeltaTime)
{
	APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetPawn());
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	if (!Body || Settings->WanderRadius <= 0.f)
	{
		return;
	}
	if (bWandering)
	{
		if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			// Arrived (or the path ended): stand a while; the clients' idle actions play now.
			StopWandering();
			WanderPauseLeft = FMath::FRandRange(Settings->WanderPauseMin, FMath::Max(Settings->WanderPauseMin, Settings->WanderPauseMax));
		}
		return;
	}
	WanderPauseLeft -= DeltaTime;
	if (WanderPauseLeft > 0.f)
	{
		return;
	}
	FNavLocation Point;
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav || !Nav->GetRandomReachablePointInRadius(Home, Settings->WanderRadius, Point))
	{
		WanderPauseLeft = Settings->WanderPauseMax; // nowhere to go now; try again later
		return;
	}
	Body->SetMoveSpeedScale(Settings->WanderSpeedScale);
	MoveToLocation(Point.Location, 30.f);
	bWandering = true;
}

void APTWildAIController::StopWandering()
{
	if (bWandering)
	{
		StopMovement();
		bWandering = false;
	}
	if (APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetPawn()))
	{
		Body->SetMoveSpeedScale(1.f);
	}
}

bool APTWildAIController::TickReturn()
{
	APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetPawn());
	if (!Body)
	{
		return true;
	}
	if (FVector::Dist2D(Body->GetActorLocation(), Home) <= GetDefault<UPTCreatureSettings>()->HomeArriveDistance)
	{
		StopMovement();
		bReturning = false;
		WanderPauseLeft = GetDefault<UPTCreatureSettings>()->WanderPauseMax; // a breather before strolling again
		// Book 8.2: back home, it heals (a wild creature only: an encounter creature keeps its wounds).
		if (UAbilitySystemComponent* ASC = PTWild::HealsAtHome(PTCreatureVariants::IsTrainerTeam(Body->GetVariant())) ? Body->GetAbilitySystemComponent() : nullptr)
		{
			PTCombat::RestoreVitals(*ASC);
		}
		// Healed at home: whoever hurt it before has no claim on a later defeat (F10).
		if (UPTKillCreditSubsystem* Credit = UPTKillCreditSubsystem::Get(this))
		{
			Credit->Forget(Body);
		}
		return true;
	}
	if (!bReturning || GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		MoveToLocation(Home, GetDefault<UPTCreatureSettings>()->HomeArriveDistance * 0.5f);
		bReturning = true;
	}
	return false;
}

// --- Plan B --------------------------------------------------------------------------------------------------------

UPTWildBrainComponent::UPTWildBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UPTWildBrainComponent::StartThinking()
{
	State = EPTWildState::Idle;
	GetWorld()->GetTimerManager().SetTimer(Timer, this, &ThisClass::Think, FMath::Max(GetDefault<UPTCreatureSettings>()->WildThinkInterval, 0.05f), true);
}

void UPTWildBrainComponent::StopThinking()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
}

void UPTWildBrainComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopThinking();
	Super::EndPlay(EndPlayReason);
}

void UPTWildBrainComponent::Think()
{
	APTWildAIController* Brain = Cast<APTWildAIController>(GetOwner());
	if (!Brain)
	{
		return;
	}
	switch (State)
	{
	case EPTWildState::Idle:
		State = Brain->TickIdle(GetDefault<UPTCreatureSettings>()->WildThinkInterval) ? EPTWildState::Fight : EPTWildState::Idle;
		break;
	case EPTWildState::Fight:
		State = Brain->TickFight(GetDefault<UPTCreatureSettings>()->WildThinkInterval) ? EPTWildState::Fight : EPTWildState::Return;
		break;
	case EPTWildState::Return:
		State = Brain->TickReturn() ? EPTWildState::Idle : EPTWildState::Return;
		break;
	}
	Brain->SetDebugState(State);
}

// --- StateTree tasks -----------------------------------------------------------------------------------------------

namespace PTWildTasksPrivate
{
	APTWildAIController* Brain(const FPTWildTaskInstanceData& Data)
	{
		return Cast<APTWildAIController>(Data.AIController.Get());
	}

	/** Thinks every WildThinkInterval, not every frame (book 8: the AI far from players thinks less). */
	bool ShouldThink(FPTWildTaskInstanceData& Data, float DeltaTime, float& OutElapsed)
	{
		Data.SinceThink += DeltaTime;
		if (Data.SinceThink < GetDefault<UPTCreatureSettings>()->WildThinkInterval)
		{
			return false;
		}
		OutElapsed = Data.SinceThink;
		Data.SinceThink = 0.f;
		return true;
	}
}

EStateTreeRunStatus FPTStateTreeWildIdleTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (APTWildAIController* Brain = PTWildTasksPrivate::Brain(Context.GetInstanceData(*this)))
	{
		Brain->SetDebugState(EPTWildState::Idle);
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FPTStateTreeWildIdleTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	float Elapsed = 0.f;
	APTWildAIController* Brain = PTWildTasksPrivate::Brain(Context.GetInstanceData(*this));
	if (!Brain || !PTWildTasksPrivate::ShouldThink(Context.GetInstanceData(*this), DeltaTime, Elapsed))
	{
		return EStateTreeRunStatus::Running;
	}
	return Brain->TickIdle(Elapsed) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FPTStateTreeWildFightTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (APTWildAIController* Brain = PTWildTasksPrivate::Brain(Context.GetInstanceData(*this)))
	{
		Brain->SetDebugState(EPTWildState::Fight);
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FPTStateTreeWildFightTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	float Elapsed = 0.f;
	APTWildAIController* Brain = PTWildTasksPrivate::Brain(Context.GetInstanceData(*this));
	if (!Brain || !PTWildTasksPrivate::ShouldThink(Context.GetInstanceData(*this), DeltaTime, Elapsed))
	{
		return EStateTreeRunStatus::Running;
	}
	return Brain->TickFight(Elapsed) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}

EStateTreeRunStatus FPTStateTreeWildReturnTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (APTWildAIController* Brain = PTWildTasksPrivate::Brain(Context.GetInstanceData(*this)))
	{
		Brain->SetDebugState(EPTWildState::Return);
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FPTStateTreeWildReturnTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	float Elapsed = 0.f;
	APTWildAIController* Brain = PTWildTasksPrivate::Brain(Context.GetInstanceData(*this));
	if (!Brain || !PTWildTasksPrivate::ShouldThink(Context.GetInstanceData(*this), DeltaTime, Elapsed))
	{
		return EStateTreeRunStatus::Running;
	}
	return Brain->TickReturn() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}
