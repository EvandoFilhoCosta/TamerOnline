// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Components/ActorComponent.h"
#include "Creatures/PTPartnerFollow.h"
#include "StateTreeTaskBase.h"
#include "PTPartnerAIController.generated.h"

class UStateTree;
enum class EPTPartnerOrder : uint8;
class UStateTreeAIComponent;
struct FStreamableHandle;

/** The follow task's memory (StateTree instance data). The controller binds to the schema's AIController context. */
USTRUCT()
struct FPTStateTreeFollowOwnerTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> AIController = nullptr;

	FPTFollowMemory Memory;
};

/**
 * StateTree task: follow the partner's trainer (Vol. 2 ch. 6.2) with PTPartnerFollow::Step. Runs until the state is
 * left (S6 adds Fight, S7 the wild brain). Server only: the partner's controller exists only there.
 */
USTRUCT(meta = (DisplayName = "PT Follow Owner", Category = "TamerOnline"))
struct PTGAMEPLAY_API FPTStateTreeFollowOwnerTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FPTStateTreeFollowOwnerTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

/** Plan B (no StateTree asset, or it failed to load): the same follow on a timer (UPTCreatureSettings::FollowInterval). */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTPartnerFollowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTPartnerFollowComponent();

	void StartFollowing();
	void StopFollowing();
	bool IsFollowing() const { return Timer.IsValid(); }
	const FPTFollowMemory& GetMemory() const { return Memory; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Update();

	FPTFollowMemory Memory;
	FTimerHandle Timer;
};

/**
 * The partner's brain on the server (M2 S5): runs the StateTree ST_PT_Partner (UPTCreatureSettings::PartnerStateTree,
 * loaded asynchronously) with a UStateTreeAIComponent; without it, the plan-B follow component. The log says which.
 */
UCLASS()
class PTGAMEPLAY_API APTPartnerAIController : public AAIController
{
	GENERATED_BODY()

public:
	APTPartnerAIController();

	/** Which brain runs (the battery and the log read it). */
	bool IsUsingStateTree() const { return bUsingStateTree; }

	/** The rescue teleports so far, from whichever brain runs. */
	int32 GetRescueTeleports() const;

	/**
	 * Server (M2 S6): use the move in Slot on Target. In range (the move's Range + MoveRangeTolerance, body to body) at
	 * once; otherwise walk to it first (MoveTo, rule 2), giving up after MoveApproachTimeout. The follow waits meanwhile.
	 */
	void CommandMove(int32 Slot, AActor* Target, float Charge = 0.f);

	/** What it is doing, for its owner's HUD (pure): staying wins over an engagement that a command restarted. */
	static EPTPartnerOrder DescribeOrder(bool bStaying, bool bEngaged);

	/** A command is being carried out (the follow pauses). */
	bool IsBusyWithMove() const { return CommandTarget.IsValid(); }

	/**
	 * Stay / Come back (Vol. 2 ch. 6.3): while staying, the follow neither walks after the trainer nor to the selected
	 * target (PTPartnerFollow::Step). A new body starts following: the order doesn't outlive a recall.
	 */
	void SetStaying(bool bStay);

	/**
	 * The Come back order: it follows again and stops fighting. The trainer's selection stays (the user's answer of
	 * 2026-10-10), so SelectedNow is remembered as called off: the follow no longer walks to it until a move is
	 * commanded or another target is selected.
	 */
	void ComeBack(AActor* SelectedNow);
	AActor* GetCalledOffTarget() const { return CalledOffTarget.Get(); }
	bool IsStaying() const { return bStaying; }

	/**
	 * Direct control (masmorras.md): while led the creature does not follow its trainer; it walks where its player
	 * points (SetLeadInput), through its own movement (a direct MoveTo ahead of it, refreshed while the input lasts).
	 * Commanded moves and the automatic Attack go on as always.
	 */
	void SetLed(bool bInLed);
	/** Retain commands/auto attack while the player owns movement. Never pathfind for this body. */
	void SetPlayerControlledBody(class APTCreatureCharacter* Body);
	APawn* GetCommandBody() const;
	virtual void Destroyed() override;
	bool IsLed() const { return bLed; }
	/** Server: the direction the player points (world, flat; zero = stop). It expires by itself if no news comes. */
	void SetLeadInput(const FVector& Direction);
	/**
	 * Server: the dodge of a led creature: a dash where its player points (where it faces when the player points
	 * nowhere), through the movement component (LaunchCharacter). False while it recharges, or when it can't (not led,
	 * fainted, asleep or frozen).
	 */
	bool Dodge();
	/** Can it dodge now (pure)? */
	static bool CanDodge(bool bLed, bool bDead, bool bHeld, double Now, double LastDodge, float Cooldown);
	/** Where a led creature is sent, a step ahead of where it stands (pure). */
	static FVector LeadGoal(const FVector& From, const FVector& Direction, float StepDistance);

	/** The target the automatic Attack keeps hitting (ADR-025 §2), or null. */
	AActor* GetAutoTarget() const { return AutoTarget.Get(); }

	/**
	 * Should the automatic Attack go now (pure)? Only with the setting on, no command running, an engaged target that
	 * is still the trainer's selected one and alive, a living partner, and the Attack and the global cooldown ready.
	 */
	static bool ShouldAutoAttack(bool bEnabled, bool bBusy, bool bHasTarget, bool bTargetIsSelected, bool bTargetDead, bool bPartnerDead, bool bAttackReady);

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UStateTreeAIComponent> StateTree;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UPTPartnerFollowComponent> FallbackFollow;

private:
	void StartBrain(UStateTree* Tree);

	TSharedPtr<FStreamableHandle> TreeHandle;
	void UpdateCommand();
	void EndCommand();
	TWeakObjectPtr<AActor> CommandTarget;
	int32 CommandSlot = INDEX_NONE;
	float CommandCharge = 0.f;
	double CommandStart = 0.0;
	bool bApproaching = false;
	FTimerHandle CommandTimer;
	void UpdateAutoAttack();
	/** The timer: the automatic Attack, then what the HUD should show. */
	void UpdateOrders();
	void ReportOrder();
	TWeakObjectPtr<AActor> AutoTarget;
	FTimerHandle AutoTimer;
	bool bUsingStateTree = false;
	bool bStaying = false;
	bool bLed = false;
	TWeakObjectPtr<class APTCreatureCharacter> PlayerControlledBody;
	FVector LeadDirection = FVector::ZeroVector;
	double LeadInputTime = 0.0;
	FTimerHandle LeadTimer;
	double LastDodgeTime = -1000.0;
	void StepLead();
	TWeakObjectPtr<AActor> CalledOffTarget;
};
