// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Attributes/PTAttributeSetBase.h"
#include "PTDefenseSet.generated.h"

/**
 * What a body uses when it is attacked (F7), on every body: Defense and SpDefense against the damage formula, Evasion
 * against the hit roll. Trainers have only this side of combat (combate.md §7). Owner only (ADR-011). Never negative.
 */
UCLASS()
class PTGAMEPLAY_API UPTDefenseSet : public UPTAttributeSetBase
{
	GENERATED_BODY()

public:
	PT_ATTRIBUTE_ACCESSORS(UPTDefenseSet, Defense)
	PT_ATTRIBUTE_ACCESSORS(UPTDefenseSet, SpDefense)
	PT_ATTRIBUTE_ACCESSORS(UPTDefenseSet, Evasion)

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

protected:
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Defense, Category = "Defense")
	FGameplayAttributeData Defense;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_SpDefense, Category = "Defense")
	FGameplayAttributeData SpDefense;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Evasion, Category = "Defense")
	FGameplayAttributeData Evasion;

private:
	UFUNCTION()
	void OnRep_Defense(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_SpDefense(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_Evasion(const FGameplayAttributeData& OldValue);
};
