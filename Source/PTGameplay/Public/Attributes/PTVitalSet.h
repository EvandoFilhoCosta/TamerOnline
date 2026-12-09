// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Attributes/PTAttributeSetBase.h"
#include "PTVitalSet.generated.h"

/**
 * Health (F7), on every body. Health stays in [0, MaxHealth]. When MaxHealth changes (level up, buff), the current value
 * keeps its ratio: at half health before, half health after (server side). Health and MaxHealth replicate to everyone
 * (the health bars, ADR-011).
 */
UCLASS()
class PTGAMEPLAY_API UPTVitalSet : public UPTAttributeSetBase
{
	GENERATED_BODY()

public:
	PT_ATTRIBUTE_ACCESSORS(UPTVitalSet, Health)
	PT_ATTRIBUTE_ACCESSORS(UPTVitalSet, MaxHealth)
	PT_ATTRIBUTE_ACCESSORS(UPTVitalSet, IncomingDamage)

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	/** Server: turns IncomingDamage into lost Health, then hands the hit to PTCombat::ResolveAttack. */
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

protected:
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Vitals")
	FGameplayAttributeData Health;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Vitals")
	FGameplayAttributeData MaxHealth;

	/**
	 * Meta attribute: the damage of the hit being applied (output of UPTDamageExecution). Server only, never
	 * replicated; it is consumed and reset to 0 in PostGameplayEffectExecute.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Vitals|Meta")
	FGameplayAttributeData IncomingDamage;

private:
	void ClampValue(const FGameplayAttribute& Attribute, float& NewValue) const;

	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);
};
