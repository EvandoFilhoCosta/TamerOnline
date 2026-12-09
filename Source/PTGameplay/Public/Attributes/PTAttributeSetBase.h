// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "PTAttributeSetBase.generated.h"

/** Get<Attr>Attribute(), Get<Attr>(), Set<Attr>() (server: sets the base value) and Init<Attr>(). */
#define PT_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) ATTRIBUTE_ACCESSORS_BASIC(ClassName, PropertyName)

/**
 * Base of the project's attribute sets (F7). Each body gets only the sets it uses (ADR-011): a trainer has the vital,
 * defense and movement sets; a creature has those plus mana and offense. Attributes replicate with REPNOTIFY_Always
 * so client prediction stays in sync: Health, MaxHealth and MoveSpeed to everyone, the rest to the owner only.
 * Values are never negative.
 */
UCLASS(Abstract)
class PTGAMEPLAY_API UPTAttributeSetBase : public UAttributeSet
{
	GENERATED_BODY()

protected:
	/** True on the machine that owns the attribute values (the server). */
	bool IsAuthority() const;

	/** Server: keeps Current / Max constant when Max changes from OldMax to NewMax (half health stays half health). */
	void KeepRatio(const FGameplayAttribute& Current, float OldMax, float NewMax);
};
