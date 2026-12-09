// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTPartnerFollow.h"
#include "Targeting/PTTargetSelectionComponent.h"
#include "Framework/PTPlayerController.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTPartnerAIController.h"
#include "PTGameplay.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

namespace PTPartnerFollowPrivate
{
	int32 TotalRescueTeleports = 0;
}

int32 PTPartnerFollow::GetTotalRescueTeleports()
{
	return PTPartnerFollowPrivate::TotalRescueTeleports;
}

EPTFollowAction PTPartnerFollow::Decide(float Distance, float OwnerMovedSinceGoal, float SecondsWithoutProgress, bool bMoving, const FPTFollowRules& Rules)
{
	if (Distance > Rules.TeleportDistance || (bMoving && SecondsWithoutProgress >= Rules.StuckSeconds))
	{
		return EPTFollowAction::Teleport;
	}
	if (bMoving)
	{
		if (Distance <= Rules.StopDistance)
		{
			return EPTFollowAction::Stop;
		}
		// Don't ask for a path every update: only when the trainer really went somewhere else.
		return OwnerMovedSinceGoal > Rules.RepathDistance ? EPTFollowAction::Move : EPTFollowAction::None;
	}
	return Distance >= Rules.StartDistance ? EPTFollowAction::Move : EPTFollowAction::None;
}

FPTFollowRules PTPartnerFollow::GetRules()
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	FPTFollowRules Rules;
	Rules.StartDistance = Settings->FollowStartDistance;
	Rules.StopDistance = Settings->FollowStopDistance;
	Rules.RepathDistance = Settings->FollowRepathDistance;
	Rules.TeleportDistance = Settings->FollowTeleportDistance;
	Rules.StuckSeconds = Settings->FollowStuckSeconds;
	Rules.CatchUpDistance = Settings->FollowCatchUpDistance;
	Rules.CatchUpSpeedScale = Settings->FollowCatchUpSpeedScale;
	Rules.ScreenDistance = Settings->FollowScreenDistance;
	Rules.OffscreenSeconds = Settings->FollowOffscreenSeconds;
	Rules.EngageDistance = Settings->PartnerEngageDistance;
	Rules.StayMaxDistance = Settings->PartnerStayMaxDistance;
	return Rules;
}

bool PTPartnerFollow::StayEnds(float Distance, const FPTFollowRules& Rules)
{
	return Distance > Rules.StayMaxDistance;
}

float PTPartnerFollow::SpeedScaleFor(float Distance, const FPTFollowRules& Rules)
{
	return Distance > Rules.CatchUpDistance ? Rules.CatchUpSpeedScale : 1.f;
}

bool PTPartnerFollow::IsOffscreenTooLong(float SecondsFar, bool bEngaging, const FPTFollowRules& Rules)
{
	return !bEngaging && SecondsFar >= Rules.OffscreenSeconds;
}

void PTPartnerFollow::Step(AAIController& Controller, FPTFollowMemory& Memory, float DeltaTime)
{
	// A commanded move (M2 S6) owns the body until it is used: the follow waits.
	APTPartnerAIController* Partner = Cast<APTPartnerAIController>(&Controller);
	if (Partner && Partner->IsBusyWithMove())
	{
		Memory.bMoving = false;
		return;
	}
	APTCreatureCharacter* Body = Cast<APTCreatureCharacter>(Controller.GetPawn());
	const APawn* Trainer = Body ? Body->GetPartnerTrainer() : nullptr;
	if (!Body || !Trainer || UPTCombatLibrary::IsDead(Body))
	{
		if (Memory.bMoving)
		{
			Controller.StopMovement();
			Memory.bMoving = false;
		}
		return;
	}
	const FPTFollowRules Rules = GetRules();
	const FVector OwnerLocation = Trainer->GetActorLocation();
	const float Distance = FVector::Dist2D(Body->GetActorLocation(), OwnerLocation);

	// The trainer's selected target (server): the partner walks to it and may leave the trainer's side (night block 4).
	// Approaching never provokes; attacking stays a command (Skills, RMB) until the auto attack (M4).
	const APTPlayerController* TrainerController = Cast<APTPlayerController>(Trainer->GetController());
	AActor* Selected = TrainerController && TrainerController->GetTargetSelection() ? TrainerController->GetTargetSelection()->GetSelected() : nullptr;
	// Called back from this very target (Come back): the selection stays, the partner stays with its trainer.
	const bool bEngaging = Selected && !UPTCombatLibrary::IsDead(Selected) && !(Partner && Partner->GetCalledOffTarget() == Selected);
	Body->SetMoveSpeedScale(SpeedScaleFor(bEngaging ? 0.f : Distance, Rules));
	// The partner faces its trainer's target while it has one (walking to it, attacking it); otherwise it turns with
	// its own movement (hotfix 2026-10-05: no more hitting with its back turned).
	Body->SetCombatFacing(bEngaging ? Selected : nullptr);
	// Told to stay (Vol. 2 ch. 6.3): it neither follows nor walks to the selected target; a commanded move still goes.
	// Left too far behind, the order ends by itself and the follow below brings it back.
	if (Partner && (Partner->IsStaying() || Partner->IsLed()))
	{
		if (!StayEnds(Distance, Rules))
		{
			if (Memory.bMoving || Memory.EngagedTarget.IsValid())
			{
				Controller.StopMovement();
			}
			Memory.bMoving = false;
			Memory.EngagedTarget.Reset();
			Memory.SecondsFar = 0.f;
			Memory.SecondsWithoutProgress = 0.f;
			Body->SetMoveSpeedScale(1.f);
			return;
		}
		Partner->SetStaying(false);
		if (APTPlayerController* Teller = Cast<APTPlayerController>(Trainer->GetController()))
		{
			Teller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::Following));
		}
	}
	if (bEngaging)
	{
		Memory.SecondsFar = 0.f;
		if (Memory.EngagedTarget.Get() != Selected || Controller.GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			if (FVector::Dist2D(Body->GetActorLocation(), Selected->GetActorLocation()) > Rules.EngageDistance)
			{
				Controller.MoveToActor(Selected, Rules.EngageDistance, /*bStopOnOverlap*/ true, /*bUsePathfinding*/ true, /*bCanStrafe*/ false);
			}
			Memory.EngagedTarget = Selected;
		}
		Memory.bMoving = false; // the follow's own walk is off while engaging
		return;
	}
	if (Memory.EngagedTarget.IsValid() || Memory.EngagedTarget.IsStale())
	{
		Memory.EngagedTarget.Reset(); // the target is gone or deselected: back to following
		Controller.StopMovement();
	}
	Memory.SecondsFar = Distance > Rules.ScreenDistance ? Memory.SecondsFar + DeltaTime : 0.f;

	// A finished path (arrived, or blocked) ends the walk; getting closer resets the stuck clock.
	if (Memory.bMoving && Controller.GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		Memory.bMoving = false;
	}
	if (Memory.bMoving)
	{
		Memory.SecondsWithoutProgress = Distance < Memory.LastDistance - 1.f ? 0.f : Memory.SecondsWithoutProgress + DeltaTime;
	}
	Memory.LastDistance = Distance;

	const float OwnerMoved = FVector::Dist2D(OwnerLocation, Memory.GoalOwnerLocation);
	const EPTFollowAction Action = IsOffscreenTooLong(Memory.SecondsFar, false, Rules) ? EPTFollowAction::Teleport
		: Decide(Distance, OwnerMoved, Memory.SecondsWithoutProgress, Memory.bMoving, Rules);
	switch (Action)
	{
	case EPTFollowAction::Move:
		Controller.MoveToLocation(OwnerLocation, Rules.StopDistance * 0.8f, /*bStopOnOverlap*/ true, /*bUsePathfinding*/ true,
			/*bProjectDestinationToNavigation*/ true, /*bCanStrafe*/ false);
		Memory.bMoving = true;
		Memory.GoalOwnerLocation = OwnerLocation;
		Memory.SecondsWithoutProgress = 0.f;
		break;
	case EPTFollowAction::Stop:
		Controller.StopMovement();
		Memory.bMoving = false;
		break;
	case EPTFollowAction::Teleport:
	{
		// Behind the trainer, on the navmesh when there is one (the book hides it with the ball's flash; a cue comes later).
		FVector Target = OwnerLocation - Trainer->GetActorForwardVector() * Rules.StopDistance;
		FNavLocation OnNav;
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Controller.GetWorld());
		if (Nav && Nav->ProjectPointToNavigation(Target, OnNav, FVector(200.f, 200.f, 300.f)))
		{
			Target = OnNav.Location + FVector(0.f, 0.f, Body->GetDefaultHalfHeight());
		}
		Controller.StopMovement();
		Body->TeleportTo(Target, Trainer->GetActorRotation());
		Memory.SecondsFar = 0.f;
		Memory.bMoving = false;
		Memory.SecondsWithoutProgress = 0.f;
		++Memory.Teleports;
		Body->NoteRescueTeleport();
		++PTPartnerFollowPrivate::TotalRescueTeleports;
		UE_LOG(LogPTGameplay, Log, TEXT("%s: rescue teleport to its trainer (%.0f cm away)"), *Body->GetName(), Distance);
		break;
	}
	case EPTFollowAction::None:
		break;
	}
}
