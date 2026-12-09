// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Attributes/PTAttributeSetBase.h"
#include "PTMovementSet.generated.h"

/**
 * Movement (F7). MoveSpeed drives the CharacterMovementComponent's MaxWalkSpeed on every machine
 * (APTCharacterBase), so slows and speed buffs are ordinary gameplay effects.
 */
UCLASS()
class PTGAMEPLAY_API UPTMovementSet : public UPTAttributeSetBase
{
	GENERATED_BODY()

public:
	PT_ATTRIBUTE_ACCESSORS(UPTMovementSet, MoveSpeed)

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

protected:
	/** Walk speed in cm/s. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MoveSpeed, Category = "Movement")
	FGameplayAttributeData MoveSpeed;

private:
	UFUNCTION()
	void OnRep_MoveSpeed(const FGameplayAttributeData& OldValue);
};
