// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureSettings.h"

UPTCreatureSettings::UPTCreatureSettings()
{
	// Placeholders until balancing (the real values live in DefaultGame.ini).
	PotentialMultipliers = { 1.f, 1.05f, 1.1f, 1.15f };
}

float UPTCreatureSettings::GetPotentialMultiplier(EPTPotentialTier Tier) const
{
	const int32 Index = static_cast<int32>(Tier);
	return PotentialMultipliers.IsValidIndex(Index) ? PotentialMultipliers[Index] : 1.f;
}

float UPTCreatureSettings::GetEnhancementMultiplier(int32 Level) const
{
	return 1.f + EnhancementBonusPerLevel * FMath::Clamp(Level, 0, MaxEnhancementLevel);
}
