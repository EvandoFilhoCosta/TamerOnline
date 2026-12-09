// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PTFocusCandidate.generated.h"

class APlayerController;

/** The focus channels of the one focus service (ADR-008). Each has its own candidates and its own current focus. */
UENUM(BlueprintType)
enum class EPTFocusChannel : uint8
{
	/** Things the player can use: signs, chests, NPCs (UPTInteractableComponent). */
	Interact,
	/** Creatures to select or attack (IA_SelectTarget / IA_SwitchTarget; M2). */
	Target,
	Count UMETA(Hidden),
};
ENUM_RANGE_BY_COUNT(EPTFocusChannel, EPTFocusChannel::Count);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTFocusCandidate : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something the local player's focus can land on (ADR-008). Registered with UPTFocusSubsystem under one channel.
 * Implemented by UPTInteractableComponent now, by the creature's targeting component at M2.
 */
class PTGAMEPLAY_API IPTFocusCandidate
{
	GENERATED_BODY()

public:
	/** The point distance and line of sight are measured to. */
	virtual FVector GetFocusLocation() const = 0;
	/** Farthest distance (cm) from the trainer at which this can be focused. */
	virtual float GetFocusRange() const = 0;
	/** The actor that owns this candidate (what the cursor hovers). */
	virtual AActor* GetFocusActor() const = 0;
	/** False hides this from one player (e.g. a chest that player already opened). */
	virtual bool IsFocusableBy(const APlayerController& Player) const = 0;
	virtual bool NeedsLineOfSight() const { return true; }

	/** Local: the player would use this now (hovered or focused): show it (ADR-014). Cosmetic, never replicated. */
	virtual void SetFocusHighlight(bool bHighlighted) {}
};
