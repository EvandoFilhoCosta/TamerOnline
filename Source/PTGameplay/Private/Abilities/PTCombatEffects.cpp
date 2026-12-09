// Copyright TamerOnline. All Rights Reserved.

#include "Abilities/PTCombatEffects.h"
#include "Abilities/PTDamageExecution.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "Attributes/PTMovementSet.h"
#include "Combat/PTCombatSettings.h"
#include "PTGameplayTags.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagRequirementsGameplayEffectComponent.h"
#include "Attributes/PTVitalSet.h"

namespace PTCombatEffectsPrivate
{
	FGameplayEffectModifierMagnitude SetByCallerTag(const FGameplayTag& Tag)
	{
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = Tag;
		return FGameplayEffectModifierMagnitude(SetByCaller);
	}

	FGameplayEffectModifierMagnitude SetByCallerName(const FName& Name)
	{
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataName = Name;
		return FGameplayEffectModifierMagnitude(SetByCaller);
	}
}

UPTGE_InCombat::UPTGE_InCombat()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Duration);

	// One stack per target; a new application restarts the duration. StackingType is deprecated for direct access since
	// 5.7, but its setter is editor-only and not exported, so a native effect still sets the member (ADR-006).
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	StackLimitCount = 1;
	StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
	StackExpirationPolicy = EGameplayEffectStackingExpirationPolicy::ClearEntireStack;

	// Native GE components must be created in the constructor (checked in UGameplayEffect::PostInitProperties).
	UTargetTagsGameplayEffectComponent* GrantedTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("GrantedTags"));
	FInheritedTagContainer Tags;
	Tags.Added.AddTag(PTTags::State_InCombat);
	GrantedTags->SetAndApplyTargetTagChanges(Tags);
	GEComponents.Add(GrantedTags);
}

UPTGE_ManaRegen::UPTGE_ManaRegen()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	// Config is loaded when a class default object is built, so the settings are valid here.
	Period = FScalableFloat(GetDefault<UPTCombatSettings>()->RegenTickPeriod);
	bExecutePeriodicEffectOnApplication = false;

	// Mana += the target's ManaRegen at each tick (read live, so level and buffs count).
	FAttributeBasedFloat RegenAmount;
	RegenAmount.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
		UPTManaSet::GetManaRegenAttribute(), EGameplayEffectAttributeCaptureSource::Target, /*bSnapshot*/ false);

	FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
	Modifier.Attribute = UPTManaSet::GetManaAttribute();
	Modifier.ModifierOp = EGameplayModOp::AddBase;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(RegenAmount);

	Layer = EPTAttributeLayer::Temporary;
	StampLayerChannel();
}

UPTGE_HealthRegen::UPTGE_HealthRegen()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Period = FScalableFloat(GetDefault<UPTCombatSettings>()->RegenTickPeriod);
	bExecutePeriodicEffectOnApplication = false;

	// Health += MaxHealth x HealthRegenPerTick at each tick (read live).
	FAttributeBasedFloat RegenAmount;
	RegenAmount.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
		UPTVitalSet::GetMaxHealthAttribute(), EGameplayEffectAttributeCaptureSource::Target, /*bSnapshot*/ false);
	RegenAmount.Coefficient = FScalableFloat(GetDefault<UPTCombatSettings>()->HealthRegenPerTick);

	FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
	Modifier.Attribute = UPTVitalSet::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::AddBase;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(RegenAmount);

	// It waits while the body fights or lies fainted (the effect stays, its ticks pause).
	UTargetTagRequirementsGameplayEffectComponent* Requirements = CreateDefaultSubobject<UTargetTagRequirementsGameplayEffectComponent>(TEXT("OutOfCombat"));
	Requirements->OngoingTagRequirements.IgnoreTags.AddTag(PTTags::State_InCombat);
	Requirements->OngoingTagRequirements.IgnoreTags.AddTag(PTTags::State_Dead);
	GEComponents.Add(Requirements);

	Layer = EPTAttributeLayer::Temporary;
	StampLayerChannel();
}

UPTGE_Damage::UPTGE_Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Executions.AddDefaulted_GetRef().CalculationClass = UPTDamageExecution::StaticClass();
}

UPTGE_Debug_Buff::UPTGE_Debug_Buff()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Duration);

	for (const FGameplayAttribute& Attribute : GetBuffableAttributes())
	{
		FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::MultiplyAdditive;
		Modifier.ModifierMagnitude = PTCombatEffectsPrivate::SetByCallerName(FName(Attribute.GetName()));
	}
	Layer = EPTAttributeLayer::Temporary;
	StampLayerChannel();
}

const TArray<FGameplayAttribute>& UPTGE_Debug_Buff::GetBuffableAttributes()
{
	static const TArray<FGameplayAttribute> Attributes = { UPTDefenseSet::GetEvasionAttribute(), UPTMovementSet::GetMoveSpeedAttribute() };
	return Attributes;
}

UPTGE_MoveBuff::UPTGE_MoveBuff()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Duration);
	for (const FGameplayAttribute& Attribute : GetBuffableAttributes())
	{
		FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::MultiplyAdditive;
		Modifier.ModifierMagnitude = PTCombatEffectsPrivate::SetByCallerName(FName(Attribute.GetName()));
	}
	Layer = EPTAttributeLayer::Temporary;
	StampLayerChannel();
}

const TArray<FGameplayAttribute>& UPTGE_MoveBuff::GetBuffableAttributes()
{
	static const TArray<FGameplayAttribute> Attributes = { UPTOffenseSet::GetAttackAttribute(), UPTOffenseSet::GetSpAttackAttribute(),
		UPTDefenseSet::GetDefenseAttribute(), UPTDefenseSet::GetSpDefenseAttribute(), UPTDefenseSet::GetEvasionAttribute(), UPTMovementSet::GetMoveSpeedAttribute() };
	return Attributes;
}

FGameplayAttribute UPTGE_MoveBuff::FindAttribute(FName Name)
{
	const FGameplayAttribute* Found = GetBuffableAttributes().FindByPredicate([Name](const FGameplayAttribute& Each) { return FName(Each.GetName()) == Name; });
	return Found ? *Found : FGameplayAttribute();
}

bool UPTGE_MoveBuff::Apply(UAbilitySystemComponent& Body, const FGameplayAttribute& Attribute, float Multiplier, float Seconds, TSubclassOf<UPTGE_MoveBuff> EffectClass)
{
	const TSubclassOf<UPTGE_MoveBuff> Class = EffectClass ? EffectClass : TSubclassOf<UPTGE_MoveBuff>(StaticClass());
	if (!GetBuffableAttributes().Contains(Attribute) || Multiplier <= 0.f || Seconds <= 0.f || !Body.IsOwnerActorAuthoritative())
	{
		return false;
	}
	// One at a time: the new one takes the place of the old (the same move used again starts its time over).
	FGameplayEffectQuery Old;
	Old.EffectDefinition = Class;
	Body.RemoveActiveEffects(Old);
	const FGameplayEffectSpecHandle Spec = Body.MakeOutgoingSpec(Class, 1.f, Body.MakeEffectContext());
	if (!Spec.IsValid())
	{
		return false;
	}
	for (const FGameplayAttribute& Each : GetBuffableAttributes())
	{
		Spec.Data->SetSetByCallerMagnitude(FName(Each.GetName()), Each == Attribute ? Multiplier : 1.f);
	}
	Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Duration, Seconds);
	Spec.Data->DynamicGrantedTags.AddTag(GetLookTag(Class->IsChildOf(UPTGE_MoveDebuff::StaticClass()), Attribute, Multiplier));
	return Body.ApplyGameplayEffectSpecToSelf(*Spec.Data.Get()).WasSuccessfullyApplied();
}

FGameplayTag UPTGE_MoveBuff::GetLookTag(bool bFromEnemy, const FGameplayAttribute& Attribute, float Multiplier)
{
	if (bFromEnemy || Multiplier < 1.f)
	{
		return PTTags::Effect_Debuff;
	}
	const bool bDefense = Attribute == UPTDefenseSet::GetDefenseAttribute() || Attribute == UPTDefenseSet::GetSpDefenseAttribute();
	return bDefense ? PTTags::Effect_Shield : PTTags::Effect_Buff;
}

namespace PTCombatEffectsPrivate
{
	/** One of this status per body; applying it again restarts its time. */
	void OnePerTarget(UGameplayEffect& Effect)
	{
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
		Effect.StackingType = EGameplayEffectStackingType::AggregateByTarget;
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
		Effect.StackLimitCount = 1;
		Effect.StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
		Effect.StackExpirationPolicy = EGameplayEffectStackingExpirationPolicy::ClearEntireStack;
	}
}

UPTGE_StatusDamage::UPTGE_StatusDamage()
{
	// UPTGE_Damage set the execution; here it runs every tick for a while instead of once.
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Duration);
	Period = FScalableFloat(GetDefault<UPTCombatSettings>()->StatusTickPeriod);
	bExecutePeriodicEffectOnApplication = false;
	PTCombatEffectsPrivate::OnePerTarget(*this);
}

void UPTGE_StatusDamage::GrantStatus(const FGameplayTag& Status)
{
	UTargetTagsGameplayEffectComponent* GrantedTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("GrantedTags"));
	FInheritedTagContainer Tags;
	Tags.Added.AddTag(Status);
	GrantedTags->SetAndApplyTargetTagChanges(Tags);
	GEComponents.Add(GrantedTags);
}

UPTGE_Status_Burn::UPTGE_Status_Burn()
{
	GrantStatus(PTTags::Status_Burn);
}

UPTGE_Status_Poison::UPTGE_Status_Poison()
{
	GrantStatus(PTTags::Status_Poison);
}

UPTGE_Status_Paralysis::UPTGE_Status_Paralysis()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Duration);
	Layer = EPTAttributeLayer::Temporary;
	PTCombatEffectsPrivate::OnePerTarget(*this);

	FGameplayModifierInfo& Speed = Modifiers.AddDefaulted_GetRef();
	Speed.Attribute = UPTMovementSet::GetMoveSpeedAttribute();
	Speed.ModifierOp = EGameplayModOp::Multiplicitive;
	Speed.ModifierMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Status_SpeedMultiplier);
	StampLayerChannel();

	UTargetTagsGameplayEffectComponent* GrantedTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("GrantedTags"));
	FInheritedTagContainer Tags;
	Tags.Added.AddTag(PTTags::Status_Paralysis);
	GrantedTags->SetAndApplyTargetTagChanges(Tags);
	GEComponents.Add(GrantedTags);
}

void UPTGE_StatusHold::InitHold(const FGameplayTag& Status)
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Duration);
	Layer = EPTAttributeLayer::Temporary;
	PTCombatEffectsPrivate::OnePerTarget(*this);

	FGameplayModifierInfo& Speed = Modifiers.AddDefaulted_GetRef();
	Speed.Attribute = UPTMovementSet::GetMoveSpeedAttribute();
	Speed.ModifierOp = EGameplayModOp::Multiplicitive;
	Speed.ModifierMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Status_SpeedMultiplier);
	StampLayerChannel();

	UTargetTagsGameplayEffectComponent* GrantedTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("GrantedTags"));
	FInheritedTagContainer Tags;
	Tags.Added.AddTag(Status);
	GrantedTags->SetAndApplyTargetTagChanges(Tags);
	GEComponents.Add(GrantedTags);
}

UPTGE_Status_Sleep::UPTGE_Status_Sleep()
{
	InitHold(PTTags::Status_Sleep);
}

UPTGE_Status_Freeze::UPTGE_Status_Freeze()
{
	InitHold(PTTags::Status_Freeze);
}

UPTGE_Status_Confusion::UPTGE_Status_Confusion()
{
	InitHold(PTTags::Status_Confusion);
}

UPTGE_ItemRestore::UPTGE_ItemRestore()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Layer = EPTAttributeLayer::Temporary;

	FGameplayModifierInfo& Health = Modifiers.AddDefaulted_GetRef();
	Health.Attribute = UPTVitalSet::GetHealthAttribute();
	Health.ModifierOp = EGameplayModOp::Additive;
	Health.ModifierMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Item_Health);
	FGameplayModifierInfo& Mana = Modifiers.AddDefaulted_GetRef();
	Mana.Attribute = UPTManaSet::GetManaAttribute();
	Mana.ModifierOp = EGameplayModOp::Additive;
	Mana.ModifierMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Item_Mana);
	StampLayerChannel();
}

UPTGE_MoveCost::UPTGE_MoveCost()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Layer = EPTAttributeLayer::Temporary;

	FGameplayModifierInfo& Cost = Modifiers.AddDefaulted_GetRef();
	Cost.Attribute = UPTManaSet::GetManaAttribute();
	Cost.ModifierOp = EGameplayModOp::Additive;
	Cost.ModifierMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Move_ManaCost);
	StampLayerChannel();
}

UPTGE_MoveCooldown::UPTGE_MoveCooldown()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = PTCombatEffectsPrivate::SetByCallerTag(PTTags::SetByCaller_Duration);
	Layer = EPTAttributeLayer::Temporary;
	StampLayerChannel();
}
