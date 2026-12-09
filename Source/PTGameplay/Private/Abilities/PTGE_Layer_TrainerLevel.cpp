// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTGE_Layer_TrainerLevel.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTVitalSet.h"
#include "AbilitySystemComponent.h"
#include "Engine/CurveTable.h"

UPTGE_Layer_TrainerLevel::UPTGE_Layer_TrainerLevel()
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

const TArray<FGameplayAttribute>& UPTGE_Layer_TrainerLevel::GetScaledAttributes()
{
	static const TArray<FGameplayAttribute> Attributes = {
		UPTVitalSet::GetMaxHealthAttribute(), UPTDefenseSet::GetDefenseAttribute(), UPTDefenseSet::GetSpDefenseAttribute(),
		UPTDefenseSet::GetEvasionAttribute(), UPTMovementSet::GetMoveSpeedAttribute() };
	return Attributes;
}

float UPTGE_Layer_TrainerLevel::GetMultiplier(const UCurveTable* Curve, const FGameplayAttribute& Attribute, int32 Level)
{
	if (!Curve)
	{
		return 1.f;
	}
	const FRealCurve* Row = Curve->FindCurve(FName(Attribute.GetName()), TEXT("TrainerLevel layer"), /*bWarnIfNotFound*/ false);
	return Row ? Row->Eval(static_cast<float>(Level), 1.f) : 1.f;
}

FGameplayEffectSpecHandle UPTGE_Layer_TrainerLevel::MakeSpec(const UAbilitySystemComponent& ASC, const UCurveTable* Curve, int32 Level)
{
	FGameplayEffectSpecHandle Spec = ASC.MakeOutgoingSpec(StaticClass(), static_cast<float>(Level), ASC.MakeEffectContext());
	if (Spec.IsValid())
	{
		for (const FGameplayAttribute& Attribute : GetScaledAttributes())
		{
			Spec.Data->SetSetByCallerMagnitude(FName(Attribute.GetName()), GetMultiplier(Curve, Attribute, Level));
		}
	}
	return Spec;
}
