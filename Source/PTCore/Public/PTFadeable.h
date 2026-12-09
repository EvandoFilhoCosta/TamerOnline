// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PTFadeable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTFadeable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something that can fade out when it blocks the local camera's view of the player (ADR-002).
 * Purely cosmetic and local: callers run on the owning client only, never on the server.
 */
class PTCORE_API IPTFadeable
{
	GENERATED_BODY()

public:
	/** True while this blocks the view; false once it no longer does. Implementations animate the fade themselves. */
	virtual void SetOccluding(bool bOccluding) = 0;
};
