// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/PTGameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "PTGE_Layer_PartnerTrainerLevel.generated.h"

class UAbilitySystemComponent;
class UCurveTable;

/**
 * The trainer level layer of F6 on a partner creature (M2 S5, combate.md §7): its trainer's level strengthens it.
 * The same CurveTable as the trainer's layer (one row per attribute, x = trainer level, missing row = x1), applied to
 * the creature's scaled attributes, offense and mana included. Native, no numbers here (SetByCaller).
 */
UCLASS()
class PTGAMEPLAY_API UPTGE_Layer_PartnerTrainerLevel : public UPTGameplayEffect
{
	GENERATED_BODY()

public:
	UPTGE_Layer_PartnerTrainerLevel();

	/** The creature attributes this layer scales (never the current Health or Mana). */
	static const TArray<FGameplayAttribute>& GetScaledAttributes();

	/** A ready spec: every SetByCaller magnitude is filled from Curve at Level (UPTGE_Layer_TrainerLevel::GetMultiplier). */
	static FGameplayEffectSpecHandle MakeSpec(const UAbilitySystemComponent& ASC, const UCurveTable* Curve, int32 Level);
};
