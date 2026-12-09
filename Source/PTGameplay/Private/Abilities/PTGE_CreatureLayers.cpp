// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGE_CreatureLayers.h"
#include "Creatures/PTCreatureVariants.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTCreatureSettings.h"
#include "AbilitySystemComponent.h"

namespace PTCreatureLayersPrivate
{
	/** One MultiplyAdditive modifier per attribute, its magnitude a SetByCaller named after the attribute. */
	void AddScalingModifiers(TArray<FGameplayModifierInfo>& Modifiers, const TArray<FGameplayAttribute>& Attributes)
	{
		for (const FGameplayAttribute& Attribute : Attributes)
		{
			FSetByCallerFloat SetByCaller;
			SetByCaller.DataName = FName(Attribute.GetName());

			FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
			Modifier.Attribute = Attribute;
			Modifier.ModifierOp = EGameplayModOp::MultiplyAdditive;
			Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		}
	}

	template <typename GetMultiplierFn>
	FGameplayEffectSpecHandle MakeLayerSpec(const UAbilitySystemComponent& ASC, TSubclassOf<UGameplayEffect> EffectClass,
		const TArray<FGameplayAttribute>& Attributes, GetMultiplierFn GetMultiplier)
	{
		FGameplayEffectSpecHandle Spec = ASC.MakeOutgoingSpec(EffectClass, 1.f, ASC.MakeEffectContext());
		if (Spec.IsValid())
		{
			for (int32 Index = 0; Index < Attributes.Num(); ++Index)
			{
				Spec.Data->SetSetByCallerMagnitude(FName(Attributes[Index].GetName()), GetMultiplier(Index));
			}
		}
		return Spec;
	}
}

UPTGE_Layer_Potential::UPTGE_Layer_Potential()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Layer = EPTAttributeLayer::Potential;
	PTCreatureLayersPrivate::AddScalingModifiers(Modifiers, GetScaledAttributes());
	StampLayerChannel();
}

const TArray<FGameplayAttribute>& UPTGE_Layer_Potential::GetScaledAttributes()
{
	static const TArray<FGameplayAttribute> Attributes = {
		UPTVitalSet::GetMaxHealthAttribute(), UPTOffenseSet::GetAttackAttribute(), UPTDefenseSet::GetDefenseAttribute(),
		UPTOffenseSet::GetSpAttackAttribute(), UPTDefenseSet::GetSpDefenseAttribute(), UPTOffenseSet::GetSpeedAttribute() };
	static_assert(static_cast<int32>(EPTPotentialStat::Count) == 6, "one attribute per EPTPotentialStat");
	return Attributes;
}

FGameplayEffectSpecHandle UPTGE_Layer_Potential::MakeSpec(const UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	return PTCreatureLayersPrivate::MakeLayerSpec(ASC, StaticClass(), GetScaledAttributes(), [&Record, Settings](int32 Index)
	{
		return Settings->GetPotentialMultiplier(Record.GetPotential(static_cast<EPTPotentialStat>(Index)));
	});
}

UPTGE_Layer_Enhancement::UPTGE_Layer_Enhancement()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Layer = EPTAttributeLayer::Enhancement;
	PTCreatureLayersPrivate::AddScalingModifiers(Modifiers, GetScaledAttributes());
	StampLayerChannel();
}

const TArray<FGameplayAttribute>& UPTGE_Layer_Enhancement::GetScaledAttributes()
{
	static const TArray<FGameplayAttribute> Attributes = {
		UPTVitalSet::GetMaxHealthAttribute(), UPTOffenseSet::GetAttackAttribute(), UPTDefenseSet::GetDefenseAttribute(),
		UPTDefenseSet::GetEvasionAttribute(), UPTOffenseSet::GetAccuracyAttribute() };
	static_assert(static_cast<int32>(EPTEnhancementStat::Count) == 5, "one attribute per EPTEnhancementStat");
	return Attributes;
}

FGameplayEffectSpecHandle UPTGE_Layer_Enhancement::MakeSpec(const UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const UPTGrowthSettings* Growth = GetDefault<UPTGrowthSettings>();
	return PTCreatureLayersPrivate::MakeLayerSpec(ASC, StaticClass(), GetScaledAttributes(), [&Record, Settings, Growth](int32 Index)
	{
		const float GrowthMultiplier = Index <= static_cast<int32>(EPTEnhancementStat::Defense)
			? PTGrowth::StatMultiplier(Record.GrowthStep, Growth->StatBonusPerStep) : 1.f;
		return Settings->GetEnhancementMultiplier(Record.GetEnhancement(static_cast<EPTEnhancementStat>(Index))) * GrowthMultiplier;
	});
}

UPTGE_Layer_Variant::UPTGE_Layer_Variant()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Layer = EPTAttributeLayer::Variant;
	PTCreatureLayersPrivate::AddScalingModifiers(Modifiers, GetScaledAttributes());
	StampLayerChannel();
}

const TArray<FGameplayAttribute>& UPTGE_Layer_Variant::GetScaledAttributes()
{
	static const TArray<FGameplayAttribute> Attributes = {
		UPTVitalSet::GetMaxHealthAttribute(), UPTOffenseSet::GetAttackAttribute(), UPTOffenseSet::GetSpAttackAttribute() };
	return Attributes;
}

FGameplayEffectSpecHandle UPTGE_Layer_Variant::MakeSpec(const UAbilitySystemComponent& ASC, EPTCreatureVariant Variant, bool bShiny, bool bIsPartner)
{
	float Health = 1.f;
	float Offense = 1.f;
	if (!PTCreatureVariants::GetLayerMultipliers(Variant, bShiny, bIsPartner, Health, Offense))
	{
		return FGameplayEffectSpecHandle();
	}
	return PTCreatureLayersPrivate::MakeLayerSpec(ASC, StaticClass(), GetScaledAttributes(), [Health, Offense](int32 Index)
	{
		return Index == 0 ? Health : Offense;
	});
}
