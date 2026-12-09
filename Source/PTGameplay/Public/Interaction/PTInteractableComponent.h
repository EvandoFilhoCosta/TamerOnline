// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameplayTagContainer.h"
#include "Targeting/PTFocusCandidate.h"
#include "PTInteractableComponent.generated.h"

class IPTInteractionHandler;

namespace PTInteraction
{
	/** Custom Primitive Data index of Highlight (0..1) in M_PT_Prop: the cyan rim of a usable object (ADR-014). */
	constexpr int32 HighlightCpdIndex = 0;

	/** This machine draws the real outline (ADR-020): desktop, SM5, sg.PostProcessQuality >= OutlineMinQuality. */
	PTGAMEPLAY_API bool UseOutline(const UWorld* World);
}

/**
 * Makes its owner usable by players (Vol. 1 ch. 13, ADR-008): NPCs, depot counters, chests, doors, furniture, and a
 * fainted creature's body. The component's location is the interaction point: range and line of sight are measured
 * to it. What happens is up to the owner, which implements IPTInteractionHandler.
 *
 * Players reach it through the focus service (UPTFocusComponent, Interact channel) and the Net.Action.Interact Server
 * RPC on APTPlayerController. It doesn't replicate: a component of a map-placed actor, or a default subobject of a
 * replicated one, is stably named, so the RPC can refer to it either way.
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTInteractableComponent : public USceneComponent, public IPTFocusCandidate
{
	GENERATED_BODY()

public:
	UPTInteractableComponent();

	/** The owner's handler, or null (then nothing can use this). */
	IPTInteractionHandler* GetHandler() const;

	/** Range in cm: Range, or the settings' DefaultRange when it is 0. */
	float GetEffectiveRange() const;

	/** The verb on the prompt: PromptText, or the PTWorld String Table entry "Interact.<type leaf>" ("Read"). */
	FText GetPromptText() const;

	bool IsEnabled() const { return bEnabled; }
	const FGameplayTag& GetInteractionType() const { return InteractionType; }
	/** For owners' constructors; designers set it in the details panel. */
	void SetInteractionType(const FGameplayTag& InType) { InteractionType = InType; }
	void SetRange(float InRange) { Range = InRange; }
	void SetRequiresLineOfSight(bool bRequires) { bRequiresLineOfSight = bRequires; }

	// IPTFocusCandidate
	virtual FVector GetFocusLocation() const override { return GetComponentLocation(); }
	virtual float GetFocusRange() const override { return GetEffectiveRange(); }
	virtual AActor* GetFocusActor() const override { return GetOwner(); }
	virtual bool IsFocusableBy(const APlayerController& Player) const override;
	/** Lights its owner's meshes: the real outline (Custom Stencil) or the CPD rim, per PTInteraction::UseOutline. */
	virtual void SetFocusHighlight(bool bHighlighted) override;

	/**
	 * The highlight in a given mode (ADR-020): bOutline writes Custom Depth/Stencil for the post-process outline (PC
	 * Medium+), otherwise CPD Highlight for the material's rim (mobile, Low; ADR-014). Public for the test.
	 */
	void ApplyHighlight(bool bHighlighted, bool bOutline);

	bool IsHighlighted() const { return bHighlightedLocally; }
	virtual bool NeedsLineOfSight() const override { return bRequiresLineOfSight; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** What kind of interaction this is (Interaction.Read, .Open, .Talk...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (Categories = "Interaction"))
	FGameplayTag InteractionType;

	/** The verb on the prompt ("Read", "Open"). Empty = the default text for InteractionType. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FText PromptText;

	/** Range in cm from the trainer to this component. 0 = the settings' DefaultRange. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0"))
	float Range = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	bool bRequiresLineOfSight = true;

	/** A disabled interactable shows no prompt, and a request for it is Invalid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	bool bEnabled = true;

	/** Local: lit now (ADR-014). */
	bool bHighlightedLocally = false;
};
