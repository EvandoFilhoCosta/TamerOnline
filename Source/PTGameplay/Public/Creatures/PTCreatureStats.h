// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "Creatures/PTCreatureInstance.h"

class UAbilitySystemComponent;
class UPTSpeciesData;


/**
 * How a creature's attributes are built from data, in F6 order (ADR-005, ADR-012). Server only. The creature actor
 * and the tests share these, so the numbers can't drift between them.
 */
namespace PTCreatureStats
{
	/** Species base values (F6 base layer) and its Type.* tags (replicated loose tags: same-type bonus, type chart, UI). */
	PTGAMEPLAY_API void ApplySpecies(UAbilitySystemComponent& ASC, const UPTSpeciesData& Species);

	/**
	 * The record's Potential and Enhancement layers. Replaces the effects in InOutHandles (pass the same array each
	 * time, so re-applying never stacks).
	 */
	PTGAMEPLAY_API void ApplyRecordLayers(UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record, TArray<FActiveGameplayEffectHandle>& InOutHandles);

	/** Health and Mana from the record (written back on recall, M2 S5), clamped to the current maximums. */
	PTGAMEPLAY_API void ApplyRecordVitals(UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record, const UPTSpeciesData& Species);

	/**
	 * The Health a body has, as its record keeps it: the same fraction of the record's own maximum (ComputeMaxVitals),
	 * so a layer that only exists while someone holds the creature (the trainer's level) never leaks into the record.
	 */
	PTGAMEPLAY_API float ToRecordHealth(float BodyHealth, float BodyMaxHealth, const UPTSpeciesData& Species, const FPTCreatureInstance& Record);

	/**
	 * MaxHealth and MaxMana for a record from data alone (species base x potential x enhancement; the partner's trainer
	 * level layer comes on top when it is released, M2 S5). Fills a new record's vitals.
	 */
	PTGAMEPLAY_API void ComputeMaxVitals(const UPTSpeciesData& Species, const FPTCreatureInstance& Record, float& OutMaxHealth, float& OutMaxMana);

	/**
	 * A new record of Species: a fresh InstanceId, every Potential at Tier, the starting moves, full vitals from data.
	 * Used by PTGiveCreature and the dev starter (M2 S5); capture builds its own in M4.
	 */
	PTGAMEPLAY_API FPTCreatureInstance MakeNewRecord(const UPTSpeciesData& Species, EPTPotentialTier Tier, EPTCreatureOrigin Origin);
}
