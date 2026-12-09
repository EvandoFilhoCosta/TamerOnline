// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTPartnerAIController.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTPartner.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTCombatSettings.h"
#include "Creatures/PTMoveData.h"
#include "Combat/PTMoveShapes.h"
#include "Framework/PTPlayerController.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Character.h"
#include "PTGameplayTags.h"
#include "PTGameplay.h"
#include "Components/StateTreeAIComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "StateTree.h"
#include "StateTreeExecutionContext.h"
#include "TimerManager.h"

// --- StateTree task ------------------------------------------------------------------------------------------------

EStateTreeRunStatus FPTStateTreeFollowOwnerTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	Context.GetInstanceData(*this).Memory = FPTFollowMemory();
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FPTStateTreeFollowOwnerTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (Data.AIController)
	{
		PTPartnerFollow::Step(*Data.AIController, Data.Memory, DeltaTime);
	}
	return EStateTreeRunStatus::Running;
}

// --- Plan B component ----------------------------------------------------------------------------------------------

UPTPartnerFollowComponent::UPTPartnerFollowComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UPTPartnerFollowComponent::StartFollowing()
{
	Memory = FPTFollowMemory();
	const float Interval = FMath::Max(GetDefault<UPTCreatureSettings>()->FollowInterval, 0.02f);
	GetWorld()->GetTimerManager().SetTimer(Timer, this, &ThisClass::Update, Interval, true);
}

void UPTPartnerFollowComponent::StopFollowing()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
}

void UPTPartnerFollowComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopFollowing();
	Super::EndPlay(EndPlayReason);
}

void UPTPartnerFollowComponent::Update()
{
	if (AAIController* Controller = Cast<AAIController>(GetOwner()))
	{
		PTPartnerFollow::Step(*Controller, Memory, GetDefault<UPTCreatureSettings>()->FollowInterval);
	}
}

// --- Controller ----------------------------------------------------------------------------------------------------

APTPartnerAIController::APTPartnerAIController()
{
	StateTree = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTree"));
	StateTree->SetStartLogicAutomatically(false);
	FallbackFollow = CreateDefaultSubobject<UPTPartnerFollowComponent>(TEXT("FallbackFollow"));
}

void APTPartnerAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	GetWorldTimerManager().SetTimer(AutoTimer, this, &ThisClass::UpdateOrders, FMath::Max(GetDefault<UPTCombatSettings>()->AutoAttackInterval, 0.05f), true);
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	if (!Settings->bPartnerUsesStateTree || Settings->PartnerStateTree.IsNull())
	{
		StartBrain(nullptr);
		return;
	}
	// Asynchronous (rule 6): the partner stands still for a moment at most.
	TreeHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Settings->PartnerStateTree.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this]()
		{
			StartBrain(GetDefault<UPTCreatureSettings>()->PartnerStateTree.Get());
		}));
}

void APTPartnerAIController::StartBrain(UStateTree* Tree)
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
		FallbackFollow->StartFollowing();
	}
	UE_LOG(LogPTGameplay, Log, TEXT("%s: partner follow runs on %s"), *GetNameSafe(GetPawn()),
		bUsingStateTree ? *FString::Printf(TEXT("the StateTree %s"), *GetNameSafe(Tree)) : TEXT("the plan-B follow component"));
}

void APTPartnerAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(AutoTimer);
	if (!PlayerControlledBody.IsValid())
	{
		AutoTarget.Reset();
	}
	bStaying = false;
	CalledOffTarget.Reset();
	ReportOrder(); // nothing is out: the bar goes back to plain
	StateTree->StopLogic(TEXT("unpossessed"));
	FallbackFollow->StopFollowing();
	bUsingStateTree = false;
	Super::OnUnPossess();
	if (PlayerControlledBody.IsValid())
	{
		GetWorldTimerManager().SetTimer(AutoTimer, this, &ThisClass::UpdateOrders, FMath::Max(GetDefault<UPTCombatSettings>()->AutoAttackInterval, 0.05f), true);
	}
	else
	{
		EndCommand();
	}
}

int32 APTPartnerAIController::GetRescueTeleports() const
{
	const APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetCommandBody());
	return Body ? Body->GetRescueTeleports() : 0;
}

// --- Commands (M2 S6) ----------------------------------------------------------------------------------------------

FVector APTPartnerAIController::LeadGoal(const FVector& From, const FVector& Direction, float StepDistance)
{
	const FVector Flat = Direction.GetSafeNormal2D();
	return Flat.IsNearlyZero() ? From : From + Flat * FMath::Max(StepDistance, 0.f);
}

bool APTPartnerAIController::CanDodge(bool bInLed, bool bDead, bool bHeld, double Now, double LastDodge, float Cooldown)
{
	return bInLed && !bDead && !bHeld && Now - LastDodge >= Cooldown;
}

bool APTPartnerAIController::Dodge()
{
	ACharacter* Body = Cast<ACharacter>(GetCommandBody());
	const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Body);
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bHeld = ASC && (ASC->HasMatchingGameplayTag(PTTags::Status_Sleep) || ASC->HasMatchingGameplayTag(PTTags::Status_Freeze));
	if (!Body || !CanDodge(bLed, UPTCombatLibrary::IsDead(Body), bHeld, Now, LastDodgeTime, Settings->DodgeCooldown))
	{
		return false;
	}
	LastDodgeTime = Now;
	const FVector Direction = PlayerControlledBody.IsValid() ? Body->GetVelocity().GetSafeNormal2D(UE_SMALL_NUMBER, Body->GetActorForwardVector().GetSafeNormal2D()) : (LeadDirection.IsNearlyZero() ? Body->GetActorForwardVector().GetSafeNormal2D() : LeadDirection);
	// Through the movement component (rule 2): a launch, not a placement.
	Body->LaunchCharacter(Direction * Settings->DodgeSpeed + FVector(0.0, 0.0, Settings->DodgeLift), /*bXYOverride*/ true, /*bZOverride*/ true);
	return true;
}

void APTPartnerAIController::SetLed(bool bInLed)
{
	if (bLed == bInLed)
	{
		return;
	}
	bLed = bInLed;
	LeadDirection = FVector::ZeroVector;
	if (!IsBusyWithMove())
	{
		StopMovement();
	}
	if (bLed)
	{
		GetWorldTimerManager().SetTimer(LeadTimer, this, &ThisClass::StepLead, FMath::Max(GetDefault<UPTCreatureSettings>()->LeadRefreshSeconds, 0.05f), true);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(LeadTimer);
	}
}

void APTPartnerAIController::SetLeadInput(const FVector& Direction)
{
	if (!bLed)
	{
		return;
	}
	const FVector Flat = Direction.GetSafeNormal2D();
	const bool bWasMoving = !LeadDirection.IsNearlyZero();
	LeadDirection = Flat;
	LeadInputTime = GetWorld()->GetTimeSeconds();
	if (Flat.IsNearlyZero())
	{
		if (bWasMoving && !IsBusyWithMove())
		{
			StopMovement();
		}
		return;
	}
	StepLead(); // at once: the turn is felt when it arrives, not at the next refresh
}

void APTPartnerAIController::StepLead()
{
	const APawn* Body = GetPawn();
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	if (!bLed || !Body || LeadDirection.IsNearlyZero())
	{
		return;
	}
	// No news for a while (the connection dropped, the key was let go and the stop was lost): it stops by itself.
	if (GetWorld()->GetTimeSeconds() - LeadInputTime > Settings->LeadInputTimeout || UPTCombatLibrary::IsDead(Body))
	{
		LeadDirection = FVector::ZeroVector;
		StopMovement();
		return;
	}
	if (IsBusyWithMove())
	{
		EndCommand(); // steering wins over walking up to a target: the player moved on purpose
	}
	// A straight walk to a point ahead (no path: the player steers), through the movement component (rule 2).
	MoveToLocation(LeadGoal(Body->GetActorLocation(), LeadDirection, Settings->LeadStepDistance), 5.f, /*bStopOnOverlap*/ false, /*bUsePathfinding*/ false,
		/*bProjectDestinationToNavigation*/ false, /*bCanStrafe*/ false);
}

APawn* APTPartnerAIController::GetCommandBody() const
{
	return PlayerControlledBody.IsValid() ? PlayerControlledBody.Get() : GetPawn();
}

void APTPartnerAIController::SetPlayerControlledBody(APTCreatureCharacter* Body)
{
	EndCommand();
	PlayerControlledBody = Body;
	bLed = Body != nullptr;
	GetWorldTimerManager().ClearTimer(LeadTimer);
	StopMovement();
}

void APTPartnerAIController::Destroyed()
{
	GetWorldTimerManager().ClearTimer(AutoTimer);
	GetWorldTimerManager().ClearTimer(LeadTimer);
	EndCommand();
	Super::Destroyed();
}

void APTPartnerAIController::SetStaying(bool bStay)
{
	bStaying = bStay;
	if (bStaying)
	{
		AutoTarget.Reset(); // staying ends the automatic Attack; a commanded move starts it again
	}
	if (bStaying && !IsBusyWithMove())
	{
		StopMovement();
	}
	ReportOrder();
}

void APTPartnerAIController::ComeBack(AActor* SelectedNow)
{
	bStaying = false;
	CalledOffTarget = SelectedNow;
	AutoTarget.Reset();
	EndCommand();
	StopMovement();
	ReportOrder();
}

void APTPartnerAIController::CommandMove(int32 Slot, AActor* Target, float Charge)
{
	CalledOffTarget.Reset(); // a new order: it fights again
	CommandTarget = Target;
	CommandSlot = Slot;
	CommandCharge = Charge;
	CommandStart = GetWorld()->GetTimeSeconds();
	bApproaching = false;
	UpdateCommand();
	if (CommandTarget.IsValid())
	{
		GetWorldTimerManager().SetTimer(CommandTimer, this, &ThisClass::UpdateCommand, 0.1f, true);
	}
}

void APTPartnerAIController::UpdateCommand()
{
	APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetCommandBody());
	AActor* Target = CommandTarget.Get();
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const UPTMoveData* Move = Body ? Body->GetMoveInSlot(CommandSlot) : nullptr;
	if (!Body || !Target || !Move || UPTCombatLibrary::IsDead(Body) || UPTCombatLibrary::IsDead(Target)
		|| GetWorld()->GetTimeSeconds() - CommandStart > Settings->MoveApproachTimeout)
	{
		EndCommand();
		return;
	}
	const float MoveReach = PTMoveShapes::GetReach(*Move);
	const float Reach = MoveReach + Settings->MoveRangeTolerance + Body->GetSimpleCollisionRadius() + Target->GetSimpleCollisionRadius();
	if (FVector::Dist2D(Body->GetActorLocation(), Target->GetActorLocation()) <= Reach)
	{
		if (!PlayerControlledBody.IsValid())
		{
			StopMovement();
		}
		if (Body->UseMoveOn(CommandSlot, Target, CommandCharge) && Target != Body)
		{
			AutoTarget = Target; // engaged: the Attack goes on by itself (UpdateAutoAttack)
		}
		EndCommand();
		return;
	}
	if (!bApproaching && !PlayerControlledBody.IsValid())
	{
		// One path request; the engine keeps it pointed at the moving target until it arrives.
		MoveToActor(Target, FMath::Max(MoveReach * 0.8f, 10.f), /*bStopOnOverlap*/ true, /*bUsePathfinding*/ true);
		bApproaching = true;
	}
}

EPTPartnerOrder APTPartnerAIController::DescribeOrder(bool bStaying, bool bEngaged)
{
	return bEngaged ? EPTPartnerOrder::Attack : bStaying ? EPTPartnerOrder::Stay : EPTPartnerOrder::Follow;
}

void APTPartnerAIController::UpdateOrders()
{
	UpdateAutoAttack();
	ReportOrder();
}

void APTPartnerAIController::ReportOrder()
{
	const APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetCommandBody());
	APTPlayerController* Trainer = Body ? Cast<APTPlayerController>(Body->GetOwner()) : nullptr;
	if (Trainer)
	{
		Trainer->SetPartnerOrder(DescribeOrder(bStaying, AutoTarget.IsValid() && GetDefault<UPTCombatSettings>()->bAutoBasicAttack));
	}
}

bool APTPartnerAIController::ShouldAutoAttack(bool bEnabled, bool bBusy, bool bHasTarget, bool bTargetIsSelected, bool bTargetDead, bool bPartnerDead, bool bAttackReady)
{
	return bEnabled && !bBusy && bHasTarget && bTargetIsSelected && !bTargetDead && !bPartnerDead && bAttackReady;
}

void APTPartnerAIController::UpdateAutoAttack()
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(GetCommandBody());
	AActor* Target = AutoTarget.Get();
	if (!Settings->bAutoBasicAttack || !Body || !Target)
	{
		AutoTarget.Reset();
		return;
	}
	// The trainer's selected target is the only one worth hitting: another selection, or none, ends the engagement.
	const APTPlayerController* Trainer = Cast<APTPlayerController>(Body->GetOwner());
	const AActor* Selected = Trainer && Trainer->GetTargetSelection() ? Trainer->GetTargetSelection()->GetSelected() : nullptr;
	const bool bTargetDead = UPTCombatLibrary::IsDead(Target);
	if (Selected != Target || bTargetDead)
	{
		AutoTarget.Reset();
		return;
	}
	const UAbilitySystemComponent* ASC = Body->GetAbilitySystemComponent();
	const bool bReady = ASC && Body->GetMoveInSlot(0) && !ASC->HasMatchingGameplayTag(PTTags::Cooldown_Move_Global)
		&& !ASC->HasMatchingGameplayTag(PTTags::GetMoveSlotCooldownTag(0));
	if (ShouldAutoAttack(true, IsBusyWithMove(), true, true, bTargetDead, UPTCombatLibrary::IsDead(Body), bReady))
	{
		CommandMove(0, Target); // walks into reach if it must, like a commanded move
	}
}

void APTPartnerAIController::EndCommand()
{
	GetWorldTimerManager().ClearTimer(CommandTimer);
	CommandTarget.Reset();
	CommandSlot = INDEX_NONE;
	bApproaching = false;
}
