// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTItemUse.h"
#include "Abilities/PTCombatEffects.h"
#include "Creatures/PTCreatureInstance.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"

EPTItemResult PTItemUse::Check(const FPTItemDefinition& Item, const FPTItemUseContext& Context)
{
	if (!Item.IsUsable())
	{
		return EPTItemResult::NotUsable;
	}
	if (Item.Use == EPTItemUse::Revive)
	{
		// The target is a fainted record in a ball (bHasTarget: there is one); nobody fainted is "no effect".
		if (Context.SecondsSinceLastUse < Context.Cooldown)
		{
			return EPTItemResult::OnCooldown;
		}
		return Context.bHasTarget ? EPTItemResult::Ok : EPTItemResult::NoEffect;
	}
	if (!Context.bHasTarget || Context.bTargetDead)
	{
		return EPTItemResult::NoTarget;
	}
	if (Context.SecondsSinceLastUse < Context.Cooldown)
	{
		return EPTItemResult::OnCooldown;
	}
	const bool bFull = Item.Use == EPTItemUse::RestoreHealth ? Context.Health >= Context.MaxHealth : Context.Mana >= Context.MaxMana;
	return bFull ? EPTItemResult::NoEffect : EPTItemResult::Ok;
}

int32 PTItemUse::PickRevive(TConstArrayView<FPTCreatureInstance> Records, const FGuid& ActiveId)
{
	for (int32 Index = 0; Index < Records.Num(); ++Index)
	{
		if (Records[Index].CurrentHP <= 0.f && Records[Index].InstanceId != ActiveId)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

float PTItemUse::ReviveHealth(float MaxHealth, float Percent)
{
	return FMath::Max(1.f, MaxHealth * FMath::Clamp(Percent, 1.f, 100.f) / 100.f);
}

bool PTItemUse::Apply(UAbilitySystemComponent& Target, const FPTItemDefinition& Item)
{
	const FGameplayEffectSpecHandle Spec = Target.MakeOutgoingSpec(UPTGE_ItemRestore::StaticClass(), 1.f, Target.MakeEffectContext());
	if (!Spec.IsValid())
	{
		return false;
	}
	Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Item_Health, Item.Use == EPTItemUse::RestoreHealth ? Item.UseAmount : 0.f);
	Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Item_Mana, Item.Use == EPTItemUse::RestoreMana ? Item.UseAmount : 0.f);
	Target.ApplyGameplayEffectSpecToSelf(*Spec.Data);
	return true;
}
