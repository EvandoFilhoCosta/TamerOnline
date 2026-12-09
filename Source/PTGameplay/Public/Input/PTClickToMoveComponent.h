// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "Input/PTClickMoveMath.h"
#include "PTClickToMoveComponent.generated.h"

class APawn;
class APlayerController;
class UPTInteractableComponent;

/** The pointer pressed on something the player can use (ADR-008). */
DECLARE_DELEGATE_OneParam(FPTOnInteractClicked, UPTInteractableComponent* /*Interactable*/);
/** A click on a selectable actor (a creature): select it (ADR-013). */
DECLARE_DELEGATE_OneParam(FPTOnSelectClicked, AActor* /*Target*/);
DECLARE_DELEGATE_RetVal_OneParam(bool, FPTOnPointerOverride, AActor* /*Under the cursor, or null*/);
/** An actor goal (MoveToActor) was reached: the pawn is within the move's range of it. */
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnActorGoalReached, AActor* /*Target*/);

/** Where a click-to-move is heading: a fixed point, or an actor to walk into range of. */
struct FPTMoveGoal
{
	/** Set for an actor goal (e.g. walk into range, then attack). Unset for a location goal. */
	TWeakObjectPtr<AActor> TargetActor;

	/** The destination on the navmesh (location goal) or the target's last known location (actor goal). */
	FVector Location = FVector::ZeroVector;

	/** The move is done within this 2D distance of the goal. */
	float AcceptRadius = 0.f;

	/** Stays true after the target is destroyed, so the move can notice and stop. */
	bool IsActorGoal() const { return !TargetActor.IsExplicitlyNull(); }
};

/**
 * Diablo-style click-to-move for the local player (ADR-002, Stage 1b).
 *
 * Client-side path following: the path is found on the client's copy of the navmesh and walked by calling
 * AddMovementInput toward the next waypoint every frame. To the CharacterMovementComponent this is the same as holding
 * a movement key, so client prediction, ServerMove and server corrections work unchanged and no RPC is added.
 * (SimpleMoveTo / PathFollowingComponent use RequestDirectMove, which is not part of the saved moves and rubber-bands.)
 *
 * Lives on APTPlayerController and only does anything on the local controller. It has no tick of its own: the
 * controller calls UpdateMove from PlayerTick, which runs before the pawn's movement tick.
 */
UCLASS(Config = Game, ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTClickToMoveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTClickToMoveComponent();

	// --- Pointer input (bound by the controller to the pointer action) ---
	/** Pointer pressed: select what is under the cursor, or start moving there. */
	void OnPointerPressed();
	/** A screen that covers the whole game is open (the Start menu): a click is for it, never for the world. */
	void SetWorldBlocked(bool bBlocked);
	bool bWorldBlocked = false;
	/** Pointer held (every frame): keep moving toward the cursor if the press was a move. */
	void OnPointerHeld();
	/** Pointer released: stop following the cursor and finish the walk to the last destination. */
	void OnPointerReleased();

	// --- Moves ---
	/** Walks to the navmesh point nearest Location. Returns false if there is no path. */
	bool MoveToLocation(const FVector& Location);
	/** Walks until within Range (2D) of Target, repathing while it moves. Returns false if there is no path. */
	bool MoveToActor(AActor* Target, float Range);
	/** Stops the current move. A held pointer stays blocked until it is pressed again. */
	void Cancel();
	/** Steers the pawn along the path. Called by the controller every frame. */
	void UpdateMove(float DeltaTime);

	bool IsMoving() const { return Goal.IsSet(); }

	/** Bound by the controller: a press on an interactable (an Interact pointer intent). */
	FPTOnInteractClicked OnInteractClicked;

	/** Local: the pointer pressed on a selectable actor. */
	FPTOnSelectClicked OnSelectClicked;
	/** Asked first on every press: true means the click was used (the ball's aim) and does nothing else. */
	FPTOnPointerOverride OnPointerOverride;

	/** Fires when a MoveToActor arrives (not when it is cancelled, gets stuck or ends a partial path short). */
	FPTOnActorGoalReached OnActorGoalReached;

	/** The config value, overridden by the cvar pt.Input.ClickToMove when it is 0 or 1. */
	bool IsClickToMoveEnabled() const;
	/** Runtime switch for the options menu (later). Turning it off cancels a click-to-move in progress. */
	void SetClickToMoveEnabled(bool bEnabled);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Player setting: LMB on the ground walks there. Selecting targets works either way. */
	UPROPERTY(EditDefaultsOnly, Config, Category = "Click To Move")
	bool bClickToMoveEnabled = true;

	/** Channel traced under the cursor to find the clicked ground or target. */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move")
	TEnumAsByte<ECollisionChannel> PointerTraceChannel = ECC_Visibility;

	/** A waypoint counts as reached within this 2D distance (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move", meta = (ClampMin = "1"))
	float WaypointAcceptRadius = 40.f;

	/** The destination counts as reached within this 2D distance (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move", meta = (ClampMin = "1"))
	float GoalAcceptRadius = 15.f;

	/** Search box used to snap the clicked point onto the navmesh (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move")
	FVector ProjectExtent = FVector(100.f, 100.f, 250.f);

	/** While the pointer is held (or an actor goal moves), the path is rebuilt at most this often (s). */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move", meta = (ClampMin = "0"))
	float RepathInterval = 0.1f;

	/** ...and only when the destination moved at least this far (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move", meta = (ClampMin = "0"))
	float RepathMinDistance = 50.f;

	/** The move stops if the pawn makes no progress toward its waypoint for this long (s). */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move", meta = (ClampMin = "0.1"))
	float StuckTimeout = 1.f;

	/** Placeholder marker shown at the destination. Local only. */
	UPROPERTY(EditDefaultsOnly, Category = "Click To Move")
	TSoftClassPtr<AActor> MarkerClass;

private:
	APlayerController* GetLocalController() const;
	APawn* GetControlledPawn() const;

	/** Trace under the cursor; OutIntent says what a press there means. */
	bool TraceUnderCursor(FHitResult& OutHit, EPTPointerIntent& OutIntent) const;
	bool ProjectToNavigation(const FVector& Point, FVector& OutProjected) const;
	/** Finds a path from the pawn to Destination and restarts following it. Partial paths are accepted. */
	bool BuildPath(const FVector& Destination);
	void StopMove();

	void ShowMarker(const FVector& Location);
	void HideMarker();
	void SpawnMarker();

	TOptional<FPTMoveGoal> Goal;
	TArray<FVector> PathPoints;
	int32 WaypointIndex = 0;

	/** Destination the current path was built for, and when. */
	FVector LastPathDestination = FVector::ZeroVector;
	double LastRepathTime = -1.0;

	/** Stuck detection: best distance to the current waypoint so far, and time without beating it. */
	double BestWaypointDistSq = TNumericLimits<double>::Max();
	float TimeWithoutProgress = 0.f;

	/** What the current pointer press means; None also blocks a hold after Cancel(). */
	EPTPointerIntent PressIntent = EPTPointerIntent::None;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Marker;

	FVector PendingMarkerLocation = FVector::ZeroVector;
	bool bMarkerLoadRequested = false;
};
