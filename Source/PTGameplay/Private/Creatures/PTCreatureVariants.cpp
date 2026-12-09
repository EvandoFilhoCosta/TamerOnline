// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureVariants.h"
#include "Creatures/PTCreatureSettings.h"
#include "PTGameplayTags.h"
#include "PTGameplay.h"

EPTTemperament PTCreatureVariants::GetTemperament(EPTCreatureVariant Variant, bool bIsPartner)
{
	return !bIsPartner && Variant != EPTCreatureVariant::Normal ? EPTTemperament::Aggressive : EPTTemperament::Passive;
}

FGameplayTag PTCreatureVariants::GetTag(EPTCreatureVariant Variant)
{
	switch (Variant)
	{
	case EPTCreatureVariant::Leader: return PTTags::Variant_Leader;
	case EPTCreatureVariant::MiniBoss: return PTTags::Variant_MiniBoss;
	case EPTCreatureVariant::CaptainShadow: return PTTags::Variant_Shadow;
	case EPTCreatureVariant::Ancient: return PTTags::Variant_Ancient;
	case EPTCreatureVariant::TrainerTeam:
	case EPTCreatureVariant::Normal: break;
	}
	return FGameplayTag();
}

FText PTCreatureVariants::FormatName(const FText& Name, EPTCreatureVariant Variant)
{
	const TCHAR* Key = Variant == EPTCreatureVariant::Leader ? TEXT("Variant.Leader.Name")
		: Variant == EPTCreatureVariant::MiniBoss ? TEXT("Variant.MiniBoss.Name")
		: Variant == EPTCreatureVariant::CaptainShadow ? TEXT("Variant.CaptainShadow.Name")
		: Variant == EPTCreatureVariant::Ancient ? TEXT("Variant.Ancient.Name") : nullptr;
	return Key ? FText::Format(FText::FromStringTable(PTGameplayStringTables::Creatures, Key), Name) : Name;
}

float PTCreatureVariants::GetVisualScale(EPTCreatureVariant Variant)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	switch (Variant)
	{
	case EPTCreatureVariant::Leader: return Settings->LeaderVisualScale;
	case EPTCreatureVariant::MiniBoss: return Settings->MiniBossVisualScale;
	case EPTCreatureVariant::CaptainShadow: return Settings->CaptainShadowVisualScale;
	case EPTCreatureVariant::Ancient: return Settings->AncientVisualScale;
	default: return 1.f;
	}
}

bool PTCreatureVariants::GetMultipliers(EPTCreatureVariant Variant, float& OutHealth, float& OutOffense)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	switch (Variant)
	{
	case EPTCreatureVariant::Leader:
		OutHealth = Settings->LeaderHealthMultiplier;
		OutOffense = Settings->LeaderOffenseMultiplier;
		return true;
	case EPTCreatureVariant::MiniBoss:
		OutHealth = Settings->MiniBossHealthMultiplier;
		OutOffense = Settings->MiniBossOffenseMultiplier;
		return true;
	case EPTCreatureVariant::CaptainShadow:
		OutHealth = Settings->CaptainShadowHealthMultiplier;
		OutOffense = Settings->CaptainShadowOffenseMultiplier;
		return true;
	case EPTCreatureVariant::Ancient:
		OutHealth = Settings->AncientHealthMultiplier;
		OutOffense = Settings->AncientOffenseMultiplier;
		return true;
	default:
		return false;
	}
}

void PTCreatureVariants::GetShinyMultipliers(bool bIsPartner, float& OutHealth, float& OutOffense)
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	OutHealth = bIsPartner ? Settings->ShinyPartnerHealthMultiplier : Settings->ShinyWildHealthMultiplier;
	OutOffense = bIsPartner ? Settings->ShinyPartnerOffenseMultiplier : Settings->ShinyWildOffenseMultiplier;
}

bool PTCreatureVariants::GetLayerMultipliers(EPTCreatureVariant Variant, bool bShiny, bool bIsPartner, float& OutHealth, float& OutOffense)
{
	OutHealth = 1.f;
	OutOffense = 1.f;
	// A partner has no variant: what it was in the wild stays there.
	const bool bVariant = !bIsPartner && GetMultipliers(Variant, OutHealth, OutOffense);
	if (bShiny)
	{
		float ShinyHealth = 1.f;
		float ShinyOffense = 1.f;
		GetShinyMultipliers(bIsPartner, ShinyHealth, ShinyOffense);
		OutHealth *= ShinyHealth;
		OutOffense *= ShinyOffense;
	}
	return bVariant || (bShiny && (!FMath::IsNearlyEqual(OutHealth, 1.f) || !FMath::IsNearlyEqual(OutOffense, 1.f)));
}

bool PTCreatureVariants::IsTrainerTeam(EPTCreatureVariant Variant)
{
	return Variant == EPTCreatureVariant::TrainerTeam;
}

bool PTCreatureVariants::IsCapturable(EPTCreatureVariant Variant)
{
	return Variant != EPTCreatureVariant::MiniBoss && Variant != EPTCreatureVariant::CaptainShadow && Variant != EPTCreatureVariant::TrainerTeam
		&& Variant != EPTCreatureVariant::Ancient;
}

bool PTCreatureVariants::HasBonusDrops(EPTCreatureVariant Variant)
{
	return Variant != EPTCreatureVariant::Normal;
}

bool PTCreatureVariants::HasBossDrops(EPTCreatureVariant Variant)
{
	return Variant == EPTCreatureVariant::MiniBoss || Variant == EPTCreatureVariant::CaptainShadow;
}
