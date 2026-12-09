// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTOffenseSet.h"
#include "Net/UnrealNetwork.h"

void UPTOffenseSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Owner only (ADR-011): a partner's stats reach its trainer; a wild creature's stay on the server.
	DOREPLIFETIME_CONDITION_NOTIFY(UPTOffenseSet, Attack, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTOffenseSet, SpAttack, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTOffenseSet, Speed, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTOffenseSet, Accuracy, COND_OwnerOnly, REPNOTIFY_Always);
}

void UPTOffenseSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	NewValue = FMath::Max(NewValue, 0.f);
}

void UPTOffenseSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	NewValue = FMath::Max(NewValue, 0.f);
}

void UPTOffenseSet::OnRep_Attack(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTOffenseSet, Attack, OldValue); }
void UPTOffenseSet::OnRep_SpAttack(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTOffenseSet, SpAttack, OldValue); }
void UPTOffenseSet::OnRep_Speed(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTOffenseSet, Speed, OldValue); }
void UPTOffenseSet::OnRep_Accuracy(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTOffenseSet, Accuracy, OldValue); }
