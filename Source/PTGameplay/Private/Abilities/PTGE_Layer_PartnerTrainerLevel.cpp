// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGE_Layer_PartnerTrainerLevel.h"
#include "Abilities/PTGE_Layer_TrainerLevel.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "AbilitySystemComponent.h"

UPTGE_Layer_PartnerTrainerLevel::UPTGE_Layer_PartnerTrainerLevel()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Layer = EPTAttributeLayer::TrainerLevel;

	for (const FGameplayAttribute& Attribute : GetScaledAttributes())
	{
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataName = FName(Attribute.GetName());

		FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::MultiplyAdditive;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
	}
	StampLayerChannel();
}

const TArray<FGameplayAttribute>& UPTGE_Layer_PartnerTrainerLevel::GetScaledAttributes()
{
	static const TArray<FGameplayAttribute> Attributes = {
		UPTVitalSet::GetMaxHealthAttribute(), UPTManaSet::GetMaxManaAttribute(),
		UPTOffenseSet::GetAttackAttribute(), UPTOffenseSet::GetSpAttackAttribute(),
		UPTDefenseSet::GetDefenseAttribute(), UPTDefenseSet::GetSpDefenseAttribute(), UPTDefenseSet::GetEvasionAttribute(),
		UPTMovementSet::GetMoveSpeedAttribute() };
	return Attributes;
}

FGameplayEffectSpecHandle UPTGE_Layer_PartnerTrainerLevel::MakeSpec(const UAbilitySystemComponent& ASC, const UCurveTable* Curve, int32 Level)
{
	FGameplayEffectSpecHandle Spec = ASC.MakeOutgoingSpec(StaticClass(), static_cast<float>(Level), ASC.MakeEffectContext());
	if (Spec.IsValid())
	{
		for (const FGameplayAttribute& Attribute : GetScaledAttributes())
		{
			Spec.Data->SetSetByCallerMagnitude(FName(Attribute.GetName()), UPTGE_Layer_TrainerLevel::GetMultiplier(Curve, Attribute, Level));
		}
	}
	return Spec;
}
