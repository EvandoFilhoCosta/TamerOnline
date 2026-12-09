// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PTInteractionHandler.generated.h"

class APlayerController;
class UPTInteractableComponent;

/** How an interaction ended on the server. Sent back to the player (only this enum goes on the wire). */
UENUM(BlueprintType)
enum class EPTInteractionOutcome : uint8
{
	/** It happened (the sign was read, the chest opened). */
	Done,
	/** An honest "not again": e.g. this player already opened this chest. */
	AlreadyUsed,
	/** An honest "not now": the target can't be used at the moment. */
	NotAvailable,
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTInteractionHandler : public UInterface
{
	GENERATED_BODY()
};

/**
 * What an actor does when one of its UPTInteractableComponents is used (Vol. 1 ch. 13, ADR-008).
 * The owner of the component implements it. One actor may carry several interactables (a fainted body: Loot and
 * Capture), so every call says which one.
 */
class PTGAMEPLAY_API IPTInteractionHandler
{
	GENERATED_BODY()

public:
	/** Server: runs the interaction after APTPlayerController::ServerInteract passed its checks. */
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) = 0;

	/** Client: false hides the prompt for this player (e.g. a chest this player already opened). */
	virtual bool IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& Interactable) const { return true; }

	/** Client: the server's answer arrived. Local reactions only (open a lid for this player). */
	virtual void OnInteractionConfirmed(APlayerController& Player, UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) {}

	/** Client: the text the HUD shows for this answer (a sign's text; empty = nothing). */
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const;
};
