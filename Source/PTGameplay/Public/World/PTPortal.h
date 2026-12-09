// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTPortal.generated.h"

class UPTInteractableComponent;

/** Why a portal did not take the player (server), or Ok. */
UENUM()
enum class EPTPortalCheck : uint8
{
	Ok,
	/** The portal's destination is not in this world (a data mistake: logged, counted under Net.Action.Portal). */
	NoDestination,
	TooFar,
	/** Nobody leaves a fight through a door. */
	InCombat,
	/** The way needs a creature (the same rule as APTGateVolume). */
	NeedsCreature,
};

namespace PTPortal
{
	PTGAMEPLAY_API EPTPortalCheck Check(bool bHasDestination, bool bInRange, bool bInCombat, bool bRequiresCreature, int32 OwnedCreatures);
	PTGAMEPLAY_API const TCHAR* LexToString(EPTPortalCheck Check);
}

/**
 * A door from one place to another (mundo.md section 17): the lab's door, a house, a cave mouth. It is data: its id, the
 * id of the portal it leads to, what it asks. The player uses it like anything else (Interact, with its range and its
 * rate limit); the server then checks the portal's own rule (PTPortal::Check, counted under Net.Action.Portal) and puts
 * the trainer at the destination's arrival point. That is a placement, like a respawn, never movement. Both ends are
 * in the same map for now (interiors are rooms of the map, off to the side); a destination in another map waits for
 * the server-to-server travel of M10. A static map actor: nothing replicates.
 */
UCLASS()
class PTGAMEPLAY_API APTPortal : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTPortal();

	FName GetPortalId() const { return PortalId; }
	FName GetDestinationId() const { return DestinationId; }
	bool RequiresCreature() const { return bRequiresCreature; }
	/** Where someone who comes out of this portal stands (world). */
	FVector GetArrivalPoint() const;
	/** The portal of this world with that id, or null. */
	static APTPortal* FindPortal(const UObject* WorldContext, FName Id);

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<UPTInteractableComponent> Interactable;

	/** Unique in its map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	FName PortalId;

	/** The PortalId of the other end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	FName DestinationId;

	/** Only a trainer that owns a creature goes through. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bRequiresCreature = false;

	/** Where an arriving trainer stands, from this actor (cm): in front of the door, out of its own reach line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal", meta = (MakeEditWidget))
	FVector ArrivalOffset = FVector(160.f, 0.f, 0.f);
};
