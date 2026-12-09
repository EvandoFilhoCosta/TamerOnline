// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTMovementSet.h"
#include "Net/UnrealNetwork.h"

void UPTMovementSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Everyone: MoveSpeed drives MaxWalkSpeed on simulated proxies too (ADR-004, ADR-011).
	DOREPLIFETIME_CONDITION_NOTIFY(UPTMovementSet, MoveSpeed, COND_None, REPNOTIFY_Always);
}

void UPTMovementSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	NewValue = FMath::Max(NewValue, 0.f);
}

void UPTMovementSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	NewValue = FMath::Max(NewValue, 0.f);
}

void UPTMovementSet::OnRep_MoveSpeed(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTMovementSet, MoveSpeed, OldValue); }
