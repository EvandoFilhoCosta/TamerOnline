// Copyright TamerOnline. All Rights Reserved.

#include "World/PTPortal.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTInteractableComponent.h"
#include "PTGameplayTags.h"
#include "EngineUtils.h"

EPTPortalCheck PTPortal::Check(bool bHasDestination, bool bInRange, bool bInCombat, bool bRequiresCreature, int32 OwnedCreatures)
{
	if (!bHasDestination)
	{
		return EPTPortalCheck::NoDestination;
	}
	if (!bInRange)
	{
		return EPTPortalCheck::TooFar;
	}
	if (bInCombat)
	{
		return EPTPortalCheck::InCombat;
	}
	return bRequiresCreature && OwnedCreatures <= 0 ? EPTPortalCheck::NeedsCreature : EPTPortalCheck::Ok;
}

const TCHAR* PTPortal::LexToString(EPTPortalCheck Check)
{
	switch (Check)
	{
	case EPTPortalCheck::Ok: return TEXT("ok");
	case EPTPortalCheck::NoDestination: return TEXT("the destination portal is not in this world");
	case EPTPortalCheck::TooFar: return TEXT("too far from the portal");
	case EPTPortalCheck::InCombat: return TEXT("in combat");
	default: return TEXT("the way needs a creature");
	}
}

APTPortal::APTPortal()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	// In front of the door (+X), off the floor so the line-of-sight trace doesn't end on the floor's surface.
	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(40.f, 0.f, 90.f));
	Interactable->SetInteractionType(PTTags::Interaction_Open);
}

FVector APTPortal::GetArrivalPoint() const
{
	return GetActorLocation() + GetActorRotation().RotateVector(ArrivalOffset);
}

APTPortal* APTPortal::FindPortal(const UObject* WorldContext, FName Id)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (World && !Id.IsNone())
	{
		for (TActorIterator<APTPortal> It(World); It; ++It)
		{
			if (It->PortalId == Id)
			{
				return *It;
			}
		}
	}
	return nullptr;
}

EPTInteractionOutcome APTPortal::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	APTPlayerController* Controller = Cast<APTPlayerController>(&Player);
	return Controller && Controller->ServerUsePortal(*this) ? EPTInteractionOutcome::Done : EPTInteractionOutcome::NotAvailable;
}

FText APTPortal::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	// Going through says nothing; a refusal is told by the notice the server sends (or the default "not now").
	return Outcome == EPTInteractionOutcome::Done ? FText::GetEmpty() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}
