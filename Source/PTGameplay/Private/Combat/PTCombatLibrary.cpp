// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTCombatLibrary.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

bool UPTCombatLibrary::IsInCombat(const AActor* Actor)
{
	return HasTag(Actor, PTTags::State_InCombat);
}

bool UPTCombatLibrary::IsDead(const AActor* Actor)
{
	return HasTag(Actor, PTTags::State_Dead);
}

bool UPTCombatLibrary::HasTag(const AActor* Actor, const FGameplayTag& Tag)
{
	// Bodies and PlayerStates implement IAbilitySystemInterface (the trainer's body returns its PlayerState's ASC).
	const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
	return ASC && ASC->HasMatchingGameplayTag(Tag);
}
