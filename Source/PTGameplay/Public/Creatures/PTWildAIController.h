// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Components/ActorComponent.h"
#include "Creatures/PTCreatureTypes.h"
#include "StateTreeTaskBase.h"
#include "PTWildAIController.generated.h"

class UStateTree;
class UStateTreeAIComponent;
struct FPTDamagedEvent;
struct FStreamableHandle;

/** What a wild creature sees of one possible target (pure; PT.Gameplay.Wild.PickTarget). */
struct FPTWildCandidate
{
	const AActor* Actor = nullptr;
	float Distance = 0.f;
	float HeightDelta = 0.f;
	/** A creature (a partner): preferred over a trainer (book 8.2, the Tibia rules). */
	bool bIsCreature = false;
	/** UPTHostility::CanTarget allows it (a covered trainer never is). */
	bool bCanTarget = false;
};

/** PTWild::PickSideTarget's answer. */
enum class EPTWildSideTarget : uint8
{
	Partner,
	Trainer,
	Wait,
	None,
};

namespace PTWild
{
	/**
	 * Should a creature use a move on itself now (pure; 2026-10-12)? A heal when it is hurt enough; a buff when it has
	 * none running. A move that does both goes for either reason.
	 */
	PTGAMEPLAY_API bool ShouldUseSelfMove(bool bHeals, bool bHurt, bool bBuffs, bool bHasBuff);

	/**
	 * Is a move that only leaves an effect (a status move, Growl: power at most EffectOnlyPower) wasted on this target
	 * (pure)? When everything it could leave is already there. A move that hurts is never wasted.
	 */
	PTGAMEPLAY_API bool IsWastedEffectMove(float Power, float EffectOnlyPower, bool bLeavesStatus, bool bTargetHasStatus, bool bLeavesDebuff, bool bTargetHasDebuff);

	/** How far a temperament looks for targets on its own: Passive 0 (only when attacked), Aggressive AggroRadius. */
	PTGAMEPLAY_API float ReactRadius(EPTTemperament Temperament, float AggroRadius);

	/**
	 * The target among Candidates, or INDEX_NONE: allowed (CanTarget), within Radius, not more than MaxHeightDelta above
	 * or below; creatures before trainers, then the nearest.
	 */
	PTGAMEPLAY_API int32 PickTarget(const TArray<FPTWildCandidate>& Candidates, float Radius, float MaxHeightDelta);

	/**
	 * Who a creature in a fight with a trainer's side goes for (pure; the hostility hotfix, 2026-10-03): the partner
	 * while it may be chosen, else the trainer; a fainted partner still on its way back to the ball = wait a moment (the
	 * trainer is covered until then); nobody left (the trainer is dead or gone) = the fight is over.
	 */
	PTGAMEPLAY_API EPTWildSideTarget PickSideTarget(bool bPartnerTargetable, bool bTrainerTargetable, bool bTrainerAlive, bool bPartnerBodyOut);

	/** Give up the fight: too far from home, or too long without using a move. */
	PTGAMEPLAY_API bool ShouldLeash(float DistanceFromHome, float SecondsWithoutMove, float LeashRadius, float LeashSeconds);

	/**
	 * The same for any creature (pure; F03 and F10 of 18/10): an encounter creature (a trainer's team, a dungeon's
	 * wave: PTCreatureVariants::IsTrainerTeam) never gives up; its fight ends by its battle's or dungeon's own rules.
	 */
	PTGAMEPLAY_API bool ShouldGiveUp(bool bEncounter, float DistanceFromHome, float SecondsWithoutMove, float LeashRadius, float LeashSeconds);

	/**
	 * Its side has nobody it may choose right now (pure): a wild creature drops the fight and goes home; an encounter
	 * creature holds where it is and waits for the next creature its challenger sends out (it never heals meanwhile).
	 */
	PTGAMEPLAY_API bool HoldsWithoutTarget(bool bEncounter, EPTWildSideTarget Choice);

	/** Back home it heals (Vol. 2 ch. 8.2): a wild creature only, never an encounter creature (pure). */
	PTGAMEPLAY_API bool HealsAtHome(bool bEncounter);
}

/** The three wild states (the StateTree's, and plan B's). */
enum class EPTWildState : uint8
{
	Idle,
	Fight,
	Return,
};

/**
 * A wild creature's brain on the server (M2 S7, Vol. 2 ch. 8): Idle (stand at home; look for a target by temperament,
 * or answer an attack) → Fight (chase, use the species' moves) → Return (walk home, heal). Runs the StateTree
 * ST_PT_Wild (plan A) or, without it, UPTWildBrainComponent (plan B); both call the three functions below.
 * What provokes it (ADR-013, updated 2026-10-03): an attack (the Damaged event), its temperament, or a player who
 * selects it on purpose (a click, RMB, the switch-target control; never the automatic selection of gamepad and touch).
 * The fight is with that trainer's side: the partner while one is out, else the trainer; when the partner faints, is
 * recalled or disappears it goes for the trainer; when the trainer dies it drops the target and goes home.
 */
UCLASS()
class PTGAMEPLAY_API APTWildAIController : public AAIController
{
	GENERATED_BODY()

public:
	APTWildAIController();

	/** Server: Trainer picked this creature to attack. It answers at its next think if that side has a legal target. */
	void Provoke(AController* Trainer);

	/** The trainer whose side this creature fights (set by an attack, a selection, or its own choice of target). */
	AController* GetAggressor() const { return Aggressor.Get(); }

	/** Idle: finds a target (the attacker first, then by temperament). True when there is one. */
	bool AcquireTarget();

	/** Idle, every think: a target ends it (true); otherwise the creature strolls around home with pauses. */
	bool TickIdle(float DeltaTime);

	/** Fight: chases and uses moves. False when the fight is over (target gone or fainted, or the leash). */
	bool TickFight(float DeltaTime);

	/** Return: walks home; at home heals to full. True when done. */
	bool TickReturn();

	AActor* GetTarget() const { return Target.Get(); }
	const FVector& GetHome() const { return Home; }
	bool IsUsingStateTree() const { return bUsingStateTree; }
	EPTWildState GetDebugState() const { return DebugState; }
	void SetDebugState(EPTWildState State) { DebugState = State; }

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UStateTreeAIComponent> StateTree;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<class UPTWildBrainComponent> FallbackBrain;

private:
	void StartBrain(UStateTree* Tree);
	void HandleDamaged(const FPTDamagedEvent& Event);
	EPTTemperament GetTemperament() const;

	TWeakObjectPtr<AActor> Target;
	TWeakObjectPtr<AActor> Provoker;
	/** The trainer (controller) of the side it fights: the partner's owner, or the trainer's own controller. */
	TWeakObjectPtr<AController> Aggressor;
	/** The partner, else the trainer, of Aggressor's side that may be chosen now (hostility, alive, same floor). */
	AActor* ResolveSideTarget(EPTWildSideTarget& OutChoice) const;
	void EndFight();
	FVector Home = FVector::ZeroVector;
	float SecondsWithoutMove = 0.f;
	bool bChasing = false;
	bool bReturning = false;
	bool bWandering = false;
	float WanderPauseLeft = 0.f;
	void TickWander(float DeltaTime);
	void StopWandering();
	bool bUsingStateTree = false;
	EPTWildState DebugState = EPTWildState::Idle;
	FDelegateHandle DamagedHandle;
	TSharedPtr<FStreamableHandle> TreeHandle;
};

/** Plan B: the same three states on a timer (UPTCreatureSettings::WildThinkInterval). */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTWildBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTWildBrainComponent();
	void StartThinking();
	void StopThinking();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Think();
	EPTWildState State = EPTWildState::Idle;
	FTimerHandle Timer;
};

/** The StateTree tasks' shared memory: the controller (bound to the schema's AIController context) and a think clock. */
USTRUCT()
struct FPTWildTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> AIController = nullptr;

	float SinceThink = 0.f;
};

/** Idle: succeeds when the creature has a target. */
USTRUCT(meta = (DisplayName = "PT Wild Idle", Category = "TamerOnline"))
struct PTGAMEPLAY_API FPTStateTreeWildIdleTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
	using FInstanceDataType = FPTWildTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

/** Fight: succeeds when the fight is over. */
USTRUCT(meta = (DisplayName = "PT Wild Fight", Category = "TamerOnline"))
struct PTGAMEPLAY_API FPTStateTreeWildFightTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
	using FInstanceDataType = FPTWildTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

/** Return: succeeds at home, healed. */
USTRUCT(meta = (DisplayName = "PT Wild Return", Category = "TamerOnline"))
struct PTGAMEPLAY_API FPTStateTreeWildReturnTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
	using FInstanceDataType = FPTWildTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
