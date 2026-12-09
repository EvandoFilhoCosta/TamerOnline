// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTSignActor.generated.h"

class UPTInteractableComponent;
class UStaticMeshComponent;

/**
 * A readable sign (Vol. 1 ch. 13 test object). The server only confirms the request; the text is map data every
 * client already has, so only the outcome travels. Not replicated: a static map actor.
 * The mesh is set in the Blueprint shell (BP_PT_Sign).
 */
UCLASS()
class PTGAMEPLAY_API APTSignActor : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTSignActor();

	/** SignText, or the PTWorld String Table entry "Sign.Default" when it is empty. */
	FText GetSignText() const;

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sign")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sign")
	TObjectPtr<UPTInteractableComponent> Interactable;

	/** The entry of the PTDialogue String Table of what it says, when SignText is empty ("Sign.Town"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sign")
	FName SignKey;

	/** What the sign says (localizable; use a String Table entry). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sign", meta = (MultiLine = "true"))
	FText SignText;
};
