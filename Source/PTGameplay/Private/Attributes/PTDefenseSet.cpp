// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTDefenseSet.h"
#include "Net/UnrealNetwork.h"

void UPTDefenseSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Owner only (ADR-011): only the server's damage execution reads another body's defense.
	DOREPLIFETIME_CONDITION_NOTIFY(UPTDefenseSet, Defense, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTDefenseSet, SpDefense, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTDefenseSet, Evasion, COND_OwnerOnly, REPNOTIFY_Always);
}

void UPTDefenseSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	NewValue = FMath::Max(NewValue, 0.f);
}

void UPTDefenseSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	NewValue = FMath::Max(NewValue, 0.f);
}

void UPTDefenseSet::OnRep_Defense(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTDefenseSet, Defense, OldValue); }
void UPTDefenseSet::OnRep_SpDefense(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTDefenseSet, SpDefense, OldValue); }
void UPTDefenseSet::OnRep_Evasion(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTDefenseSet, Evasion, OldValue); }
