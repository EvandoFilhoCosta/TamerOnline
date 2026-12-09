// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PTAbilitySystemView.generated.h"

class UAbilitySystemComponent;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPTAbilitySystemView : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something that displays a body's ability system (vitals bar, later nameplates and buff icons). The body pushes its
 * current ASC, and null when it loses it; the view listens to attribute and tag changes, never polls.
 * Lets PTGameplay talk to widgets in PTUI without depending on that module.
 */
class PTGAMEPLAY_API IPTAbilitySystemView
{
	GENERATED_BODY()

public:
	virtual void SetAbilitySystem(UAbilitySystemComponent* AbilitySystem) = 0;

	/** The name over the body (localizable FText; empty shows none). */
	virtual void SetDisplayName(const FText& Name) {}

	/** Far bodies hide their name (the body decides, on a timer). */
	virtual void SetNameVisible(bool bVisible) {}
};
