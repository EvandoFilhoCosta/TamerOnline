// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/PTGameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "PTGE_Layer_TrainerLevel.generated.h"

class UAbilitySystemComponent;
class UCurveTable;

/**
 * The trainer level layer of F6 (ADR-005): one infinite effect that multiplies every scaled attribute.
 * The multipliers are data: one CurveTable row per attribute (row name = attribute name, x = trainer level; a missing
 * row is x1). They reach the effect as SetByCaller magnitudes named after the attribute, so this class holds no numbers.
 * Native, not an asset: its modifiers follow the code-defined attributes and need no content reference.
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_Layer_TrainerLevel : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Layer_TrainerLevel();

	/**
	 * Attributes this layer scales: the trainer's own (ADR-011), never the current Health. The curve's other rows
	 * (MaxMana, Attack, SpAttack) wait for the partner's trainer-level layer (M2 S5).
	 */
	static const TArray<FGameplayAttribute>& GetScaledAttributes();

	/** The multiplier for Attribute at Level: the curve row named after the attribute, or 1 without a row or table. */
	static float GetMultiplier(const UCurveTable* Curve, const FGameplayAttribute& Attribute, int32 Level);

	/** A ready spec: every SetByCaller magnitude is filled from Curve at Level. */
	static FGameplayEffectSpecHandle MakeSpec(const UAbilitySystemComponent& ASC, const UCurveTable* Curve, int32 Level);
};
