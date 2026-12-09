// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTManaSet.h"
#include "Net/UnrealNetwork.h"

void UPTManaSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Owner only (ADR-011): a partner's MP reaches its trainer; a wild creature's stays on the server.
	DOREPLIFETIME_CONDITION_NOTIFY(UPTManaSet, Mana, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTManaSet, MaxMana, COND_OwnerOnly, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTManaSet, ManaRegen, COND_OwnerOnly, REPNOTIFY_Always);
}

void UPTManaSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	ClampValue(Attribute, NewValue);
}

void UPTManaSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	ClampValue(Attribute, NewValue);
}

void UPTManaSet::ClampValue(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxMana());
	}
	else
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
}

void UPTManaSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxManaAttribute())
	{
		KeepRatio(GetManaAttribute(), OldValue, NewValue);
	}
}

void UPTManaSet::OnRep_Mana(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTManaSet, Mana, OldValue); }
void UPTManaSet::OnRep_MaxMana(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTManaSet, MaxMana, OldValue); }
void UPTManaSet::OnRep_ManaRegen(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTManaSet, ManaRegen, OldValue); }
