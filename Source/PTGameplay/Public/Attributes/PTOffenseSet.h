// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Attributes/PTAttributeSetBase.h"
#include "PTOffenseSet.generated.h"

/**
 * What a body attacks with (F7), on creatures only: the trainer never attacks (combate.md §7). Attack and SpAttack feed
 * the damage formula, Accuracy the hit roll; Speed is reserved for move timing. Owner only (ADR-011). Never negative.
 */
UCLASS()
class PTGAMEPLAY_API UPTOffenseSet : public UPTAttributeSetBase
{
	GENERATED_BODY()

public:
	PT_ATTRIBUTE_ACCESSORS(UPTOffenseSet, Attack)
	PT_ATTRIBUTE_ACCESSORS(UPTOffenseSet, SpAttack)
	PT_ATTRIBUTE_ACCESSORS(UPTOffenseSet, Speed)
	PT_ATTRIBUTE_ACCESSORS(UPTOffenseSet, Accuracy)

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

protected:
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Attack, Category = "Offense")
	FGameplayAttributeData Attack;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_SpAttack, Category = "Offense")
	FGameplayAttributeData SpAttack;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Speed, Category = "Offense")
	FGameplayAttributeData Speed;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Accuracy, Category = "Offense")
	FGameplayAttributeData Accuracy;

private:
	UFUNCTION()
	void OnRep_Attack(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_SpAttack(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_Speed(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_Accuracy(const FGameplayAttributeData& OldValue);
};
