// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Interaction/PTInteractionHandler.h"
#include "World/PTCapabilities.h"
#include "PTFieldObstacle.generated.h"

class UPTInteractableComponent;
class UStaticMeshComponent;

/** The pure rules of a field obstacle (night item 30, docs/gdd/capacidades.md): the controller and the tests share them. */
namespace PTFieldObstacle
{
	/** Whether a capability answer clears the obstacle: only Allowed does. */
	PTGAMEPLAY_API bool Clears(EPTCapabilityCheck Check);
	/** The String Table key (PTWorld) of the "you need..." line: "Obstacle.Needs.<Capability>" ("Cut", "RockSmash"). */
	PTGAMEPLAY_API FString NeedsKey(const FGameplayTag& Capability);
}

/**
 * A field obstacle (F12): a small tree to Cut, a rock to Smash. It blocks the way until a trainer with a creature that
 * has the capability uses it (Interact, Net.Action.Interact); the server asks the same question as every capability
 * (PTCapabilities::FindCreatureWith + UPTZoneSubsystem::GetRulesAt + PTCapabilities::Check). Cleared, it goes for
 * everyone (replicated) and comes back after UPTInteractionSettings::FieldObstacleReturnSeconds. The look is set by
 * the map script (project shapes).
 */
UCLASS()
class PTGAMEPLAY_API APTFieldObstacle : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTFieldObstacle();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual bool IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& Interactable) const override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

	bool IsCleared() const { return bCleared; }
	const FGameplayTag& GetRequiredCapability() const { return RequiredCapability; }
	/** Before it is used (a map script, a test's fixture): what clears it. */
	void SetRequiredCapability(const FGameplayTag& Capability) { RequiredCapability = Capability; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Obstacle")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Obstacle")
	TObjectPtr<UPTInteractableComponent> Interactable;

	/** What clears it: Capability.Cut or Capability.RockSmash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Obstacle", meta = (Categories = "Capability"))
	FGameplayTag RequiredCapability;

private:
	UFUNCTION()
	void OnRep_Cleared();
	void SetCleared(bool bNewCleared);

	UPROPERTY(ReplicatedUsing = OnRep_Cleared)
	bool bCleared = false;

	FTimerHandle ReturnTimer;
};
