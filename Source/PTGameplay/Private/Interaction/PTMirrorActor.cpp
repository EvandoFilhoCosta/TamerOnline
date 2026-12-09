// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTMirrorActor.h"
#include "Appearance/PTAppearanceTypes.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTInteractableComponent.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

EPTMirrorCheck PTMirror::Check(bool bNear, const FPTAppearance& Current, const FPTAppearance& Requested)
{
	if (!bNear)
	{
		return EPTMirrorCheck::NotNear;
	}
	return Requested.BodyId != Current.BodyId ? EPTMirrorCheck::BodyChanged : EPTMirrorCheck::Ok;
}

APTMirrorActor::APTMirrorActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// A tall frame and its glass, from the engine's basic shapes (the town is made of project shapes only).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(GetRootComponent());
	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(GetRootComponent());
	if (Cube.Succeeded())
	{
		Frame->SetStaticMesh(Cube.Object);
		Glass->SetStaticMesh(Cube.Object);
	}
	Frame->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	Frame->SetRelativeScale3D(FVector(0.12f, 0.9f, 2.f));
	Glass->SetRelativeLocation(FVector(7.f, 0.f, 105.f));
	Glass->SetRelativeScale3D(FVector(0.02f, 0.75f, 1.8f));
	Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// In front of the glass (+X), off the floor so the line-of-sight trace doesn't end on the floor's surface.
	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(60.f, 0.f, 90.f));
	Interactable->SetInteractionType(PTTags::Interaction_Look);
}

EPTInteractionOutcome APTMirrorActor::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	APTPlayerController* Looker = Cast<APTPlayerController>(&Player);
	if (!Looker)
	{
		return EPTInteractionOutcome::NotAvailable;
	}
	Looker->ClientOpenMirror(this);
	return EPTInteractionOutcome::Done;
}

FText APTMirrorActor::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	return Outcome == EPTInteractionOutcome::Done ? FText::GetEmpty() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}
