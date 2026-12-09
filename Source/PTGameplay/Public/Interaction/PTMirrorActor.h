// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTMirrorActor.generated.h"

class UPTInteractableComponent;
class UStaticMeshComponent;
struct FPTAppearance;

enum class EPTMirrorCheck : uint8
{
	Ok,
	/** Not near a mirror (a Reject). */
	NotNear,
	/** A mirror changes clothes, hair and colours, never the body (a Reject). */
	BodyChanged,
};

/** The pure rule of the mirror (the controller and the tests share it). */
namespace PTMirror
{
	PTGAMEPLAY_API EPTMirrorCheck Check(bool bNear, const FPTAppearance& Current, const FPTAppearance& Requested);
}

/**
 * The town's mirror (ui.md 6.4, WardrobeC.dc.html; "a rever": PROVISIONAL): its interaction opens, for that player,
 * the mirror's panel (PTUI UPTMirrorWidget), which sends each change as Net.Action.MirrorLook; the server checks it
 * here (near a mirror, the same body) and then through APTPlayerState::TryApplyAppearance (the catalog's rules and
 * what the character owns). Not replicated (a static map actor). The meshes are set in code (project shapes).
 */
UCLASS()
class PTGAMEPLAY_API APTMirrorActor : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTMirrorActor();

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mirror")
	TObjectPtr<UStaticMeshComponent> Frame;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mirror")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mirror")
	TObjectPtr<UPTInteractableComponent> Interactable;
};
