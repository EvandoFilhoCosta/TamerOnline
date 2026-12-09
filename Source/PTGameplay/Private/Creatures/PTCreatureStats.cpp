// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureStats.h"
#include "Abilities/PTGE_CreatureLayers.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTSpeciesData.h"
#include "AbilitySystemComponent.h"

namespace PTCreatureStats
{
	void ApplySpecies(UAbilitySystemComponent& ASC, const UPTSpeciesData& Species)
	{
		Species.BaseStats.ApplyTo(ASC);
		// Replicated to everyone (5.8: TagOnly), so clients can show the types; the server counts them as owned tags.
		ASC.AddLooseGameplayTags(Species.Types, 1, EGameplayTagReplicationState::TagOnly);
	}

	void ApplyRecordLayers(UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record, TArray<FActiveGameplayEffectHandle>& InOutHandles)
	{
		for (const FActiveGameplayEffectHandle& Handle : InOutHandles)
		{
			if (Handle.IsValid())
			{
				ASC.RemoveActiveGameplayEffect(Handle);
			}
		}
		InOutHandles.Reset();

		for (const FGameplayEffectSpecHandle& Spec : { UPTGE_Layer_Potential::MakeSpec(ASC, Record), UPTGE_Layer_Enhancement::MakeSpec(ASC, Record) })
		{
			if (Spec.IsValid())
			{
				InOutHandles.Add(ASC.ApplyGameplayEffectSpecToSelf(*Spec.Data.Get()));
			}
		}
	}

	float ToRecordHealth(float BodyHealth, float BodyMaxHealth, const UPTSpeciesData& Species, const FPTCreatureInstance& Record)
	{
		// The record's scale is its own maximum (ComputeMaxVitals): what MakeNewRecord, a healer and an evolution write.
		float RecordMaxHealth = 0.f;
		float RecordMaxMana = 0.f;
		ComputeMaxVitals(Species, Record, RecordMaxHealth, RecordMaxMana);
		return BodyMaxHealth > 0.f ? FMath::Clamp(BodyHealth / BodyMaxHealth, 0.f, 1.f) * RecordMaxHealth : 0.f;
	}

	void ApplyRecordVitals(UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record, const UPTSpeciesData& Species)
	{
		const float MaxHealth = ASC.GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute());
		const float MaxMana = ASC.GetNumericAttribute(UPTManaSet::GetMaxManaAttribute());
		// The record keeps Health on its own scale (species x potential x enhancement), while the body's MaxHealth also
		// has the layers of whoever holds it (the trainer's level): the same **fraction** comes out. Clamping the number
		// itself brought a full creature out at a third of its bar for a level 50 trainer (the bug of 2026-10-09).
		float RecordMaxHealth = 0.f;
		float RecordMaxMana = 0.f;
		ComputeMaxVitals(Species, Record, RecordMaxHealth, RecordMaxMana);
		const float Fraction = RecordMaxHealth > 0.f ? FMath::Clamp(Record.CurrentHP / RecordMaxHealth, 0.f, 1.f) : 0.f;
		ASC.SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), Fraction * MaxHealth);
		ASC.SetNumericAttributeBase(UPTManaSet::GetManaAttribute(), FMath::Clamp(Record.CurrentMP, 0.f, MaxMana));
	}

	void ComputeMaxVitals(const UPTSpeciesData& Species, const FPTCreatureInstance& Record, float& OutMaxHealth, float& OutMaxMana)
	{
		const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
		// MaxHealth is in both layers (MultiplyAdditive: the bonuses add up within one channel, channels multiply).
		OutMaxHealth = Species.BaseStats.MaxHealth
			* Settings->GetPotentialMultiplier(Record.GetPotential(EPTPotentialStat::Health))
			* Settings->GetEnhancementMultiplier(Record.GetEnhancement(EPTEnhancementStat::Health))
			* PTGrowth::StatMultiplier(Record.GrowthStep, GetDefault<UPTGrowthSettings>()->StatBonusPerStep);
		OutMaxMana = Species.BaseStats.MaxMana; // no layer scales MaxMana today
	}
}

FPTCreatureInstance PTCreatureStats::MakeNewRecord(const UPTSpeciesData& Species, EPTPotentialTier Tier, EPTCreatureOrigin Origin)
{
	FPTCreatureInstance Record;
	Record.InstanceId = FGuid::NewGuid();
	Record.SpeciesId = static_cast<uint16>(Species.SpeciesId);
	for (EPTPotentialTier& Potential : Record.Potential)
	{
		Potential = Tier;
	}
	const TArray<uint16> Starting = Species.GetStartingMoves();
	for (int32 Slot = 0; Slot < Starting.Num(); ++Slot)
	{
		Record.EquippedMoves[Slot] = Starting[Slot];
	}
	Record.Origin = Origin;
	Record.CaughtAt = FDateTime::UtcNow();
	ComputeMaxVitals(Species, Record, Record.CurrentHP, Record.CurrentMP);
	return Record;
}
