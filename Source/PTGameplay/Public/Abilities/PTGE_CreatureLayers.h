// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/PTGameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "Creatures/PTCreatureTypes.h"
#include "PTGE_CreatureLayers.generated.h"

class UAbilitySystemComponent;
struct FPTCreatureInstance;

/**
 * The Potential layer of F6 (ADR-005, ADR-012): one infinite effect, one MultiplyAdditive modifier per potential stat,
 * each a SetByCaller named after its attribute. The multipliers come from the record's tiers and UPTCreatureSettings,
 * so this class holds no numbers (the same pattern as UPTGE_Layer_TrainerLevel).
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_Layer_Potential : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Layer_Potential();

	/** In EPTPotentialStat order: MaxHealth, Attack, Defense, SpAttack, SpDefense, Speed. */
	static const TArray<FGameplayAttribute>& GetScaledAttributes();

	/** A ready spec for this record's potential. */
	static FGameplayEffectSpecHandle MakeSpec(const UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record);
};

/** The Enhancement layer of F6: like Potential, from the record's enhancement levels (E1 adds the system). */
UCLASS()
class PTGAMEPLAY_API UPTGE_Layer_Enhancement : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Layer_Enhancement();

	/** In EPTEnhancementStat order: MaxHealth, Attack, Defense, Evasion, Accuracy. */
	static const TArray<FGameplayAttribute>& GetScaledAttributes();

	static FGameplayEffectSpecHandle MakeSpec(const UAbilitySystemComponent& ASC, const FPTCreatureInstance& Record);
};

/**
 * The Variant layer of F6 (ADR-005, first after the species base): a Leader's (and a shiny's) MaxHealth, Attack and SpAttack
 * multipliers (UPTCreatureSettings, ADR-019). Like the others, the numbers come in the spec, not the class.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_Layer_Variant : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Layer_Variant();

	/** MaxHealth, Attack, SpAttack. */
	static const TArray<FGameplayAttribute>& GetScaledAttributes();

	/**
	 * A ready spec for this variant, and for a shiny its own multipliers on top (PTCreatureVariants::GetLayerMultipliers);
	 * an invalid handle when there is nothing to multiply.
	 */
	static FGameplayEffectSpecHandle MakeSpec(const UAbilitySystemComponent& ASC, EPTCreatureVariant Variant, bool bShiny = false, bool bIsPartner = false);
};
