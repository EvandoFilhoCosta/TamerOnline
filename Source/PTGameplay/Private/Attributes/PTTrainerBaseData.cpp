// Copyright TamerOnline. All Rights Reserved.

#include "Attributes/PTTrainerBaseData.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTVitalSet.h"
#include "AbilitySystemComponent.h"

void FPTTrainerBaseAttributes::ApplyTo(UAbilitySystemComponent& ASC) const
{
	ASC.SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), MaxHealth);
	ASC.SetNumericAttributeBase(UPTDefenseSet::GetDefenseAttribute(), Defense);
	ASC.SetNumericAttributeBase(UPTDefenseSet::GetSpDefenseAttribute(), SpDefense);
	ASC.SetNumericAttributeBase(UPTDefenseSet::GetEvasionAttribute(), Evasion);
	ASC.SetNumericAttributeBase(UPTMovementSet::GetMoveSpeedAttribute(), MoveSpeed);

	// Start full, at whatever MaxHealth is after the other layers.
	ASC.SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), ASC.GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()));
}
