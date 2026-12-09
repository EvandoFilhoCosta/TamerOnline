// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTVitalSet.h"
#include "Combat/PTCombatResolution.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

void UPTVitalSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Everyone: the health bars over every body (ADR-011).
	DOREPLIFETIME_CONDITION_NOTIFY(UPTVitalSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UPTVitalSet, MaxHealth, COND_None, REPNOTIFY_Always);
}

void UPTVitalSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	ClampValue(Attribute, NewValue);
}

void UPTVitalSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	ClampValue(Attribute, NewValue);
}

void UPTVitalSet::ClampValue(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
}

void UPTVitalSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		KeepRatio(GetHealthAttribute(), OldValue, NewValue);
	}
}

void UPTVitalSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute != GetIncomingDamageAttribute())
	{
		return;
	}
	const float Damage = GetIncomingDamage();
	SetIncomingDamage(0.f);
	if (Damage <= 0.f)
	{
		return;
	}

	const float OldHealth = GetHealth();
	SetHealth(FMath::Clamp(OldHealth - Damage, 0.f, GetMaxHealth()));

	FPTAttackOutcome Outcome;
	Outcome.Victim = &Data.Target;
	Outcome.Context = Data.EffectSpec.GetContext();
	Outcome.MoveType = PTCombat::GetMoveType(Data.EffectSpec);
	Outcome.Damage = Damage;
	Outcome.Effectiveness = PTCombat::GetTypeEffectiveness(Data.Target, Outcome.MoveType);
	Outcome.bDefeated = OldHealth > 0.f && GetHealth() <= 0.f;
	PTCombat::ResolveAttack(Outcome);
}

void UPTVitalSet::OnRep_Health(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTVitalSet, Health, OldValue); }
void UPTVitalSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue) { GAMEPLAYATTRIBUTE_REPNOTIFY(UPTVitalSet, MaxHealth, OldValue); }
