// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTCreatureComputerActor.generated.h"

class UPTInteractableComponent;
class UStaticMeshComponent;

/**
 * The creature computer of a healing centre (the owner, 18/10: the depot guard keeps items, creatures are kept at a
 * computer). Its interaction opens the depot for that player as a creature depot (APTPlayerController::ServerOpenDepot
 * with bForCreatures): the creature depot's screen opens by itself, the bag does not. The reach and the moves are the
 * depot's (UPTItemSettings::DepotAccessDistance, Net.Action.MoveCreature). Not replicated (a static map actor); the
 * meshes are set in code (project shapes).
 */
UCLASS()
class PTGAMEPLAY_API APTCreatureComputerActor : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTCreatureComputerActor();

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Computer")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Computer")
	TObjectPtr<UStaticMeshComponent> Screen;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Computer")
	TObjectPtr<UPTInteractableComponent> Interactable;
};
