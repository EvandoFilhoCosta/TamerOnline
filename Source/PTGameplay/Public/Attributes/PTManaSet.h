// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Attributes/PTAttributeSetBase.h"
#include "PTManaSet.generated.h"

/**
 * Mana (F7), on creatures only: moves cost the creature's own MP, and trainers have none (combate.md §7, ADR-011).
 * Mana stays in [0, MaxMana] and keeps its ratio when MaxMana changes (server side). Replicates to the owner only:
 * a partner's trainer sees its MP, nobody else does.
 */
UCLASS()
class PTGAMEPLAY_API UPTManaSet : public UPTAttributeSetBase
{
	GENERATED_BODY()

public:
	PT_ATTRIBUTE_ACCESSORS(UPTManaSet, Mana)
	PT_ATTRIBUTE_ACCESSORS(UPTManaSet, MaxMana)
	PT_ATTRIBUTE_ACCESSORS(UPTManaSet, ManaRegen)

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

protected:
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "Mana")
	FGameplayAttributeData Mana;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "Mana")
	FGameplayAttributeData MaxMana;

	/** Mana restored per regen tick (UPTGE_ManaRegen). */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ManaRegen, Category = "Mana")
	FGameplayAttributeData ManaRegen;

private:
	void ClampValue(const FGameplayAttribute& Attribute, float& NewValue) const;

	UFUNCTION()
	void OnRep_Mana(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_MaxMana(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_ManaRegen(const FGameplayAttributeData& OldValue);
};
