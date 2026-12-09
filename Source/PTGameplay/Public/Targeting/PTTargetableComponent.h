// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Targeting/PTFocusCandidate.h"
#include "PTTargetableComponent.generated.h"

/** Why the server refuses a selection (ADR-013). */
enum class EPTSelectCheck : uint8
{
	Ok,
	Missing,
	Dead,
	OutOfRange,
	NotTargetable,
};

namespace PTTargeting
{
	/**
	 * Can Chooser (a trainer's body) select Target, within Range (cm, body to body)? Alive, in range, and
	 * UPTHostility::CanTarget (combate.md §8). Selecting never provokes the target (ADR-013).
	 */
	PTGAMEPLAY_API EPTSelectCheck CheckSelect(const AActor* Chooser, const AActor* Target, float Range);

	/**
	 * Is a selection kept (pure; hotfix 2026-10-05)? Only while the target still passes the selection checks within the
	 * keep range (alive, hostile, near) and is still relevant to the selecting client. Anything else clears it.
	 */
	PTGAMEPLAY_API bool ShouldKeepSelection(EPTSelectCheck CheckAtKeepRange, bool bRelevantToSelector);

	PTGAMEPLAY_API const TCHAR* LexToString(EPTSelectCheck Check);
}

/**
 * Makes its owner (a creature) a candidate of the focus Target channel (ADR-008) on the players' machines: what the
 * cursor hovers, the nearest valid target on gamepad and touch, the next one on IA_SwitchTarget. Purely local; the
 * selection itself is a Server RPC (Net.Action.SelectTarget) that the server checks again (ADR-013).
 */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTTargetableComponent : public UActorComponent, public IPTFocusCandidate
{
	GENERATED_BODY()

public:
	UPTTargetableComponent();

	// IPTFocusCandidate
	virtual FVector GetFocusLocation() const override;
	virtual float GetFocusRange() const override;
	virtual AActor* GetFocusActor() const override { return GetOwner(); }
	virtual bool IsFocusableBy(const APlayerController& Player) const override;
	/** Lights the owner's skeletal meshes through CPD (PTCreatureVisuals::HighlightCpdIndex): the hovered target. */
	virtual void SetFocusHighlight(bool bHighlighted) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
