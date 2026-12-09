// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTCombatResolution.h"
#include "Combat/PTStatus.h"
#include "Abilities/PTCombatEffects.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "Combat/PTCombatSettings.h"
#include "Combat/PTTypeChart.h"
#include "Combat/PTTypeChart.h"
#include "Engine/GameInstance.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

namespace PTCombat
{
	float GetTypeEffectiveness(const UAbilitySystemComponent& Victim, const FGameplayTag& MoveType)
	{
		if (!MoveType.IsValid())
		{
			return 1.f; // typeless damage
		}
		const AActor* Owner = Victim.GetOwner();
		const UGameInstance* GameInstance = Owner ? Owner->GetGameInstance() : nullptr;
		UPTCombatDataSubsystem* CombatData = GameInstance ? GameInstance->GetSubsystem<UPTCombatDataSubsystem>() : nullptr;
		return CombatData ? CombatData->GetTypeChart().GetEffectiveness(MoveType, Victim.GetOwnedGameplayTags()) : 1.f;
	}

	EHitKind GetHitKind(float Effectiveness, bool bMiss)
	{
		if (bMiss)
		{
			return EHitKind::Miss;
		}
		if (Effectiveness <= 0.f)
		{
			return EHitKind::Immune;
		}
		return Effectiveness > 1.f + UE_KINDA_SMALL_NUMBER ? EHitKind::Strong : Effectiveness < 1.f - UE_KINDA_SMALL_NUMBER ? EHitKind::Weak : EHitKind::Normal;
	}

	void ResolveAttack(const FPTAttackOutcome& Outcome)
	{
		UAbilitySystemComponent* Victim = Outcome.Victim;
		if (!Victim || !ensureMsgf(Victim->IsOwnerActorAuthoritative(), TEXT("PTCombat::ResolveAttack is server only")))
		{
			return;
		}

		// 1. In combat: whoever deals or takes an attack, hit or miss. World damage has no attacker.
		UAbilitySystemComponent* Attacker = Outcome.Context.GetInstigatorAbilitySystemComponent();
		ApplyInCombat(*Victim);
		if (Attacker && Attacker != Victim)
		{
			ApplyInCombat(*Attacker);
		}

		// 2. Cosmetics through a cue (replicated, batched, never played on the dedicated server).
		FGameplayCueParameters CueParams(Outcome.Context);
		CueParams.RawMagnitude = Outcome.Damage;
		CueParams.NormalizedMagnitude = Outcome.Effectiveness;
		if (Outcome.MoveType.IsValid())
		{
			CueParams.AggregatedSourceTags.AddTag(Outcome.MoveType);
		}
		Victim->ExecuteGameplayCue(Outcome.bMiss ? PTTags::GameplayCue_Combat_Miss : PTTags::GameplayCue_Combat_Hit, CueParams);

		// 2b. A hit ends the statuses a hit ends (a sleeper wakes, fire thaws).
		if (!Outcome.bMiss)
		{
			PTStatus::HandleHit(*Victim, Outcome.Damage, Outcome.MoveType);
		}

		// 3. Events for everything else (death, kill credit, quests).
		if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(Victim->GetOwner()))
		{
			FPTDamagedEvent Damaged;
			Damaged.Attacker = GetAttacker(Outcome.Context);
			Damaged.Victim = Victim->GetAvatarActor();
			Damaged.Damage = Outcome.Damage;
			Damaged.bMiss = Outcome.bMiss;
			Damaged.MoveType = Outcome.MoveType;
			Events->Publish(Damaged);

			if (Outcome.bDefeated)
			{
				FPTDefeatedEvent Defeated;
				Defeated.Attacker = Damaged.Attacker;
				Defeated.Victim = Damaged.Victim;
				Events->Publish(Defeated);
			}
		}
	}

	AActor* GetAttacker(const FGameplayEffectContextHandle& Context)
	{
		if (const UAbilitySystemComponent* InstigatorASC = Context.GetInstigatorAbilitySystemComponent())
		{
			// The body that acts: a trainer's ASC lives on its PlayerState, a creature's on itself (ADR-004).
			if (AActor* Avatar = InstigatorASC->GetAvatarActor())
			{
				return Avatar;
			}
		}
		return Context.GetInstigator(); // null: a level hazard, whatever the causer
	}

	FGameplayTag GetMoveType(const FGameplayEffectSpec& Spec)
	{
		FGameplayTagContainer AssetTags;
		Spec.GetAllAssetTags(AssetTags);
		for (const FGameplayTag& Tag : AssetTags)
		{
			if (Tag.MatchesTag(PTTags::Type) && Tag != PTTags::Type)
			{
				return Tag;
			}
		}
		return FGameplayTag();
	}

	void RestoreVitals(UAbilitySystemComponent& ASC)
	{
		// A full heal also ends every status (M4): the healer, a creature back home, a respawn.
		PTStatus::Clear(ASC);
		ASC.SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), ASC.GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()));
		if (ASC.HasAttributeSetForAttribute(UPTManaSet::GetManaAttribute())) // creatures only (ADR-011)
		{
			ASC.SetNumericAttributeBase(UPTManaSet::GetManaAttribute(), ASC.GetNumericAttribute(UPTManaSet::GetMaxManaAttribute()));
		}
	}

	void ApplyInCombat(UAbilitySystemComponent& ASC)
	{
		const FGameplayEffectSpecHandle Spec = ASC.MakeOutgoingSpec(UPTGE_InCombat::StaticClass(), 1.f, ASC.MakeEffectContext());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Duration, GetDefault<UPTCombatSettings>()->InCombatDuration);
			ASC.ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
	}

	void ApplyPassiveEffects(UAbilitySystemComponent& ASC)
	{
		// Mana regen only where there is mana: creatures. Trainers have no MP (combate.md §7, ADR-011).
		if (ASC.HasAttributeSetForAttribute(UPTManaSet::GetManaAttribute()))
		{
			ASC.ApplyGameplayEffectToSelf(GetDefault<UPTGE_ManaRegen>(), 1.f, ASC.MakeEffectContext());
		}
		// Health comes back out of combat, for trainers and creatures alike (night item 42).
		if (ASC.HasAttributeSetForAttribute(UPTVitalSet::GetHealthAttribute()) && GetDefault<UPTCombatSettings>()->HealthRegenPerTick > 0.f)
		{
			ASC.ApplyGameplayEffectToSelf(GetDefault<UPTGE_HealthRegen>(), 1.f, ASC.MakeEffectContext());
		}
	}

	FGameplayEffectSpecHandle MakeAttackSpec(UAbilitySystemComponent& Attacker, AActor* AttackerBody, float Power, const FGameplayTag& Type, bool bSpecial, const UObject* SourceMove)
	{
		FGameplayEffectContextHandle Context = Attacker.MakeEffectContext();
		Context.AddInstigator(Attacker.GetOwnerActor(), AttackerBody);
		Context.AddSourceObject(SourceMove);
		const FGameplayEffectSpecHandle Spec = Attacker.MakeOutgoingSpec(UPTGE_Damage::StaticClass(), 1.f, Context);
		if (!Spec.IsValid())
		{
			return Spec;
		}
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Damage_Power, Power);
		Spec.Data->AddDynamicAssetTag(PTTags::Damage_Attack);
		if (Type.IsValid())
		{
			Spec.Data->AddDynamicAssetTag(Type);
		}
		if (bSpecial)
		{
			Spec.Data->AddDynamicAssetTag(PTTags::Damage_Special);
		}
		return Spec;
	}

	FGameplayEffectSpecHandle MakeWorldDamageSpec(UAbilitySystemComponent& Victim, float Power, const FGameplayTag& Type, bool bSpecial)
	{
		// No instigator and no causer: the world. No Damage.Attack: nothing rolls against the victim's evasion.
		const FGameplayEffectContextHandle WorldContext(UAbilitySystemGlobals::Get().AllocGameplayEffectContext());
		const FGameplayEffectSpecHandle Spec = Victim.MakeOutgoingSpec(UPTGE_Damage::StaticClass(), 1.f, WorldContext);
		if (!Spec.IsValid())
		{
			return Spec;
		}
		Spec.Data->SetSetByCallerMagnitude(PTTags::SetByCaller_Damage_Power, Power);
		if (Type.IsValid())
		{
			Spec.Data->AddDynamicAssetTag(Type);
		}
		if (bSpecial)
		{
			Spec.Data->AddDynamicAssetTag(PTTags::Damage_Special);
		}
		return Spec;
	}
}
