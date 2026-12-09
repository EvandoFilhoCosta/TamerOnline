// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PTSelectable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTSelectable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something the player can select with the pointer (creature, NPC, interactable) instead of walking to it (ADR-002).
 * A pointer press on a selectable selects it; a press anywhere else is a click-to-move.
 */
class PTCORE_API IPTSelectable
{
	GENERATED_BODY()

public:
	/** False while this can't be selected right now (e.g. hidden or despawning). */
	virtual bool IsSelectable() const { return true; }
};
