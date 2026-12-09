// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PTTrainerBaseData.generated.h"

class UAbilitySystemComponent;

/**
 * The trainer's base values: the first layer of F6 (ADR-005). Defensive only: the trainer never attacks and has no MP
 * (combate.md §7, ADR-011). Health starts full.
 */
USTRUCT(BlueprintType)
struct FPTTrainerBaseAttributes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vitals", meta = (ClampMin = "1"))
	float MaxHealth = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defense", meta = (ClampMin = "0"))
	float Defense = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defense", meta = (ClampMin = "0"))
	float SpDefense = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defense", meta = (ClampMin = "0"))
	float Evasion = 100.f;

	/** Walk speed in cm/s: 600 plays the jog sample of BS_Idle_Walk_Run (aparencia.md §6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0"))
	float MoveSpeed = 600.f;

	/** Server only: writes these as base values into the trainer's attribute sets, then fills Health. */
	void ApplyTo(UAbilitySystemComponent& ASC) const;
};

/** The trainer's base attributes (DA_PT_TrainerBaseStats, set in UPTProgressionSettings). */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTTrainerBaseData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attributes")
	FPTTrainerBaseAttributes Base;
};
