// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTAttributeSetBase.h"

bool UPTAttributeSetBase::IsAuthority() const
{
	const AActor* Owner = GetOwningActor();
	return Owner && Owner->HasAuthority();
}

void UPTAttributeSetBase::KeepRatio(const FGameplayAttribute& Current, float OldMax, float NewMax)
{
	// Server only: clients receive the result. OldMax 0 is the first initialization, which sets the value itself.
	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	if (!ASC || !IsAuthority() || OldMax <= 0.f || FMath::IsNearlyEqual(OldMax, NewMax))
	{
		return;
	}
	const float Value = ASC->GetNumericAttributeBase(Current);
	ASC->SetNumericAttributeBase(Current, Value * (NewMax / OldMax));
}
