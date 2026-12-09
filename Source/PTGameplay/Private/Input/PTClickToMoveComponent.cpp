// Copyright TamerOnline. All Rights Reserved.

#include "Input/PTClickToMoveComponent.h"
#include "Framework/PTPlayerController.h"
#include "Combat/PTCombatLibrary.h"
#include "Interaction/PTInteractableComponent.h"
#include "PTGameplay.h"
#include "PTSelectable.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

namespace PTClickToMovePrivate
{
	TAutoConsoleVariable<int32> CVarClickToMove(
		TEXT("pt.Input.ClickToMove"),
		-1,
		TEXT("Click-to-move override for testing. -1 = use the setting (default), 0 = off, 1 = on."),
		ECVF_Cheat);

	bool IsSelectable(const AActor* Actor)
	{
		const IPTSelectable* Selectable = Cast<IPTSelectable>(Actor);
		return Selectable && Selectable->IsSelectable();
	}

	/** The first interactable of Actor that this player can use, or null. */
	UPTInteractableComponent* FindInteractable(const AActor* Actor, const APlayerController* Player)
	{
		if (!Actor || !Player)
		{
			return nullptr;
		}
		TInlineComponentArray<UPTInteractableComponent*> Interactables(Actor);
		for (UPTInteractableComponent* Interactable : Interactables)
		{
			if (Interactable->IsFocusableBy(*Player))
			{
				return Interactable;
			}
		}
		return nullptr;
	}
}

UPTClickToMoveComponent::UPTClickToMoveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UPTClickToMoveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopMove();
	if (Marker)
	{
		Marker->Destroy();
		Marker = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

bool UPTClickToMoveComponent::IsClickToMoveEnabled() const
{
	const int32 Override = PTClickToMovePrivate::CVarClickToMove.GetValueOnGameThread();
	return Override >= 0 ? Override > 0 : bClickToMoveEnabled;
}

void UPTClickToMoveComponent::SetClickToMoveEnabled(bool bEnabled)
{
	bClickToMoveEnabled = bEnabled;
	if (!IsClickToMoveEnabled())
	{
		Cancel();
	}
}

APlayerController* UPTClickToMoveComponent::GetLocalController() const
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	return PC && PC->IsLocalController() ? PC : nullptr;
}

APawn* UPTClickToMoveComponent::GetControlledPawn() const
{
	const APlayerController* PC = GetLocalController();
	return PC ? PC->GetPawn() : nullptr;
}

// --- Pointer input ---

void UPTClickToMoveComponent::SetWorldBlocked(bool bBlocked)
{
	bWorldBlocked = bBlocked;
	if (bBlocked)
	{
		Cancel();
	}
}

void UPTClickToMoveComponent::OnPointerPressed()
{
	PressIntent = EPTPointerIntent::None;
	if (bWorldBlocked)
	{
		return;
	}

	// A dead trainer neither walks nor selects (ADR-006).
	if (UPTCombatLibrary::IsDead(GetControlledPawn()))
	{
		return;
	}

	FHitResult Hit;
	EPTPointerIntent Intent = EPTPointerIntent::None;
	const bool bHit = TraceUnderCursor(Hit, Intent);
	if (OnPointerOverride.IsBound() && OnPointerOverride.Execute(bHit ? Hit.GetActor() : nullptr))
	{
		return;
	}
	if (!bHit)
	{
		return;
	}

	PressIntent = Intent;
	switch (Intent)
	{
	case EPTPointerIntent::Select:
		// The controller asks the server (Net.Action.SelectTarget, ADR-013).
		OnSelectClicked.ExecuteIfBound(Hit.GetActor());
		break;
	case EPTPointerIntent::Move:
		MoveToLocation(Hit.Location);
		break;
	case EPTPointerIntent::Interact:
		// The controller interacts, or walks into range first (MoveToActor, then OnActorGoalReached).
		OnInteractClicked.ExecuteIfBound(PTClickToMovePrivate::FindInteractable(Hit.GetActor(), GetLocalController()));
		break;
	default:
		break;
	}
}

void UPTClickToMoveComponent::OnPointerHeld()
{
	if (bWorldBlocked)
	{
		return;
	}
	if (PressIntent != EPTPointerIntent::Move || !IsClickToMoveEnabled())
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World || World->GetTimeSeconds() - LastRepathTime < RepathInterval)
	{
		return;
	}

	// Any hit counts while dragging, selectable or not: holding the pointer means "keep walking" (D4 behaviour).
	FHitResult Hit;
	EPTPointerIntent Unused;
	if (!TraceUnderCursor(Hit, Unused))
	{
		return;
	}

	FVector Destination;
	if (ProjectToNavigation(Hit.Location, Destination)
		&& FVector::DistSquared2D(Destination, LastPathDestination) >= FMath::Square(RepathMinDistance))
	{
		MoveToLocation(Hit.Location);
	}
}

void UPTClickToMoveComponent::OnPointerReleased()
{
	// The walk to the last destination continues; only the cursor stops steering it.
	PressIntent = EPTPointerIntent::None;
}

bool UPTClickToMoveComponent::TraceUnderCursor(FHitResult& OutHit, EPTPointerIntent& OutIntent) const
{
	const APlayerController* PC = GetLocalController();
	if (!PC)
	{
		OutIntent = EPTPointerIntent::None;
		return false;
	}

	const bool bHit = PC->GetHitResultUnderCursor(PointerTraceChannel, false, OutHit);
	const bool bSelectable = bHit && PTClickToMovePrivate::IsSelectable(OutHit.GetActor());
	const bool bInteractable = bHit && PTClickToMovePrivate::FindInteractable(OutHit.GetActor(), PC) != nullptr;
	OutIntent = PTClickMoveMath::DecidePointerIntent(bHit, bSelectable, IsClickToMoveEnabled(), bInteractable);
	return bHit;
}

// --- Moves ---

bool UPTClickToMoveComponent::MoveToLocation(const FVector& Location)
{
	FVector Destination;
	if (!ProjectToNavigation(Location, Destination) || !BuildPath(Destination))
	{
		return false;
	}

	FPTMoveGoal NewGoal;
	NewGoal.Location = PathPoints.Last(); // The reachable end: the clicked point, or the nearest point of a partial path.
	NewGoal.AcceptRadius = GoalAcceptRadius;
	Goal = NewGoal;

	ShowMarker(NewGoal.Location);
	return true;
}

bool UPTClickToMoveComponent::MoveToActor(AActor* Target, float Range)
{
	FVector Destination;
	if (!Target || !ProjectToNavigation(Target->GetActorLocation(), Destination) || !BuildPath(Destination))
	{
		return false;
	}

	FPTMoveGoal NewGoal;
	NewGoal.TargetActor = Target;
	NewGoal.Location = Target->GetActorLocation();
	NewGoal.AcceptRadius = FMath::Max(Range, GoalAcceptRadius);
	Goal = NewGoal;

	HideMarker();
	return true;
}

void UPTClickToMoveComponent::Cancel()
{
	StopMove();
	PressIntent = EPTPointerIntent::None;
}

void UPTClickToMoveComponent::StopMove()
{
	// A walk that was steering a creature ends with a stop for it (only then: the keys cancel a walk that is not there every frame).
	if (PathPoints.Num() > 0)
	{
		if (APTPlayerController* Steering = Cast<APTPlayerController>(GetOwner()))
		{
			Steering->SteerDirection(FVector::ZeroVector);
		}
	}
	Goal.Reset();
	PathPoints.Reset();
	WaypointIndex = 0;
	HideMarker();
}

bool UPTClickToMoveComponent::ProjectToNavigation(const FVector& Point, FVector& OutProjected) const
{
	const APawn* Pawn = GetControlledPawn();
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Pawn || !NavSys)
	{
		return false;
	}

	FNavLocation NavLocation;
	if (!NavSys->ProjectPointToNavigation(Point, NavLocation, ProjectExtent, &Pawn->GetNavAgentPropertiesRef()))
	{
		return false;
	}
	OutProjected = NavLocation.Location;
	return true;
}

bool UPTClickToMoveComponent::BuildPath(const FVector& Destination)
{
	APawn* Pawn = GetControlledPawn();
	if (!Pawn)
	{
		return false;
	}

	const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(this, Pawn->GetNavAgentLocation(), Destination, Pawn);
	if (!Path || !Path->IsValid() || Path->PathPoints.Num() < 2)
	{
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: no path to %s"), *GetNameSafe(GetOwner()), *Destination.ToCompactString());
		return false;
	}

	PathPoints = Path->PathPoints;
	WaypointIndex = 1; // Point 0 is the start.
	LastPathDestination = Destination;
	LastRepathTime = GetWorld()->GetTimeSeconds();
	BestWaypointDistSq = TNumericLimits<double>::Max();
	TimeWithoutProgress = 0.f;
	return true;
}

void UPTClickToMoveComponent::UpdateMove(float DeltaTime)
{
	if (!Goal.IsSet())
	{
		return;
	}

	APawn* Pawn = GetControlledPawn();
	if (!Pawn || PathPoints.Num() < 2)
	{
		StopMove();
		return;
	}

	const FVector Location = Pawn->GetActorLocation();

	if (Goal->IsActorGoal())
	{
		const AActor* Target = Goal->TargetActor.Get();
		if (!Target)
		{
			StopMove();
			return;
		}
		Goal->Location = Target->GetActorLocation();

		// The target moved: repath (throttled). Keep following the old path if the new one fails.
		const UWorld* World = GetWorld();
		FVector Destination;
		if (World->GetTimeSeconds() - LastRepathTime >= RepathInterval
			&& FVector::DistSquared2D(Goal->Location, LastPathDestination) >= FMath::Square(RepathMinDistance)
			&& ProjectToNavigation(Goal->Location, Destination))
		{
			BuildPath(Destination);
		}
	}

	// Done at the goal, or at the end of a partial path.
	const bool bAtGoal = FVector::DistSquared2D(Location, Goal->Location) <= FMath::Square(Goal->AcceptRadius);
	const bool bAtPathEnd = FVector::DistSquared2D(Location, PathPoints.Last()) <= FMath::Square(GoalAcceptRadius);
	if (bAtGoal || bAtPathEnd)
	{
		AActor* ReachedActor = bAtGoal && Goal->IsActorGoal() ? Goal->TargetActor.Get() : nullptr;
		StopMove();
		if (ReachedActor)
		{
			OnActorGoalReached.Broadcast(ReachedActor);
		}
		return;
	}

	// The last point is left to the goal check above, with its own (smaller) radius.
	const int32 PreviousIndex = WaypointIndex;
	WaypointIndex = FMath::Min(PTClickMoveMath::AdvanceWaypoint(PathPoints, WaypointIndex, Location, WaypointAcceptRadius), PathPoints.Num() - 1);
	if (WaypointIndex != PreviousIndex)
	{
		BestWaypointDistSq = TNumericLimits<double>::Max();
		TimeWithoutProgress = 0.f;
	}

	// Stuck (blocked by another character or a prop the navmesh doesn't know): give up instead of pushing forever.
	const FVector& Waypoint = PathPoints[WaypointIndex];
	const double DistSq = FVector::DistSquared2D(Location, Waypoint);
	if (DistSq < BestWaypointDistSq - 1.0)
	{
		BestWaypointDistSq = DistSq;
		TimeWithoutProgress = 0.f;
	}
	else if ((TimeWithoutProgress += DeltaTime) >= StuckTimeout)
	{
		UE_LOG(LogPTGameplay, Verbose, TEXT("%s: click-to-move stuck, stopping"), *GetNameSafe(GetOwner()));
		StopMove();
		return;
	}

	// Same path as a movement key: the CharacterMovementComponent predicts it and the server replays it.
	// (In direct control the same direction steers the creature: the trainer is its passenger and stands where it stands.)
	const FVector Toward = PTClickMoveMath::MoveInputToward(Location, Waypoint);
	APTPlayerController* Steering = Cast<APTPlayerController>(GetOwner());
	if (!Steering || !Steering->SteerDirection(Toward))
	{
		Pawn->AddMovementInput(Toward, 1.f);
	}
}

// --- Marker ---

void UPTClickToMoveComponent::ShowMarker(const FVector& Location)
{
	PendingMarkerLocation = Location;
	if (Marker)
	{
		Marker->SetActorLocation(Location);
		Marker->SetActorHiddenInGame(false);
		return;
	}
	if (MarkerClass.IsNull() || bMarkerLoadRequested)
	{
		return;
	}

	bMarkerLoadRequested = true;
	TWeakObjectPtr<ThisClass> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(MarkerClass.ToSoftObjectPath(), [WeakThis]()
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			Self->SpawnMarker();
		}
	});
}

void UPTClickToMoveComponent::SpawnMarker()
{
	UClass* Class = MarkerClass.Get();
	UWorld* World = GetWorld();
	if (!Class || !World || Marker)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	Marker = World->SpawnActor<AActor>(Class, PendingMarkerLocation, FRotator::ZeroRotator, Params);
	if (Marker)
	{
		// The load finished after the move may already be over.
		Marker->SetActorHiddenInGame(!Goal.IsSet() || Goal->IsActorGoal());
	}
}

void UPTClickToMoveComponent::HideMarker()
{
	if (Marker)
	{
		Marker->SetActorHiddenInGame(true);
	}
}
