// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

PTGAMEPLAY_API DECLARE_LOG_CATEGORY_EXTERN(LogPTGameplay, Log, All);

/** Ids of the code String Tables registered by the PTGameplay module (FText::FromStringTable(Id, Key)). */
namespace PTGameplayStringTables
{
	/** Combat feedback: "Miss". */
	PTGAMEPLAY_API extern const FName Combat;

	/** World interaction: prompt verbs ("Read", "Open"), sign and chest texts, interaction results. */
	PTGAMEPLAY_API extern const FName World;

	/** Creature data names, from Content/Localization/StringTables/PTCreatures.csv: "Species.<Key>", "Move.<Key>". */
	PTGAMEPLAY_API extern const FName Creatures;

	/** Item names, from Content/Localization/StringTables/PTItems.csv: "Item.<Key>". */
	PTGAMEPLAY_API extern const FName Items;
}
