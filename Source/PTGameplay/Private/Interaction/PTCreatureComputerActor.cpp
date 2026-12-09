// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTCreatureComputerActor.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTInteractableComponent.h"
#include "PTGameplayTags.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

APTCreatureComputerActor::APTCreatureComputerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// A desk-high cabinet and its screen, from the engine's basic shapes (the town is made of project shapes only).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Screen"));
	Screen->SetupAttachment(GetRootComponent());
	if (Cube.Succeeded())
	{
		Body->SetStaticMesh(Cube.Object);
		Screen->SetStaticMesh(Cube.Object);
	}
	Body->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Body->SetRelativeScale3D(FVector(0.6f, 0.9f, 1.2f));
	Screen->SetRelativeLocation(FVector(31.f, 0.f, 95.f));
	Screen->SetRelativeScale3D(FVector(0.02f, 0.7f, 0.45f));
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// In front of the screen (+X), off the floor so the line-of-sight trace doesn't end on the floor's surface.
	Interactable = CreateDefaultSubobject<UPTInteractableComponent>(TEXT("Interactable"));
	Interactable->SetupAttachment(GetRootComponent());
	Interactable->SetRelativeLocation(FVector(70.f, 0.f, 90.f));
	Interactable->SetInteractionType(PTTags::Interaction_Open);
}

EPTInteractionOutcome APTCreatureComputerActor::ServerInteract(APlayerController& Player, UPTInteractableComponent& InInteractable)
{
	APTPlayerController* User = Cast<APTPlayerController>(&Player);
	if (!User)
	{
		return EPTInteractionOutcome::NotAvailable;
	}
	User->ServerOpenDepot(this, /*bForCreatures*/ true);
	return EPTInteractionOutcome::Done;
}

FText APTCreatureComputerActor::GetResultMessage(const UPTInteractableComponent& InInteractable, EPTInteractionOutcome Outcome) const
{
	return Outcome == EPTInteractionOutcome::Done ? FText::GetEmpty() : IPTInteractionHandler::GetResultMessage(InInteractable, Outcome);
}
