// Copyright TamerOnline. All Rights Reserved.

#include "Progression/PTProgressionSettings.h"
#include "Attributes/PTTrainerBaseData.h"
#include "Engine/CurveTable.h"

const UCurveTable* UPTProgressionSettings::GetTrainerLevelCurve() const
{
	if (!LoadedTrainerLevelCurve && !TrainerLevelCurve.IsNull())
	{
		// Small table, loaded once per process (the server preloads it in APTGameMode::InitGame).
		const_cast<ThisClass*>(this)->LoadedTrainerLevelCurve = TrainerLevelCurve.LoadSynchronous();
		if (LoadedTrainerLevelCurve)
		{
			LoadedTrainerLevelCurve->AddToRoot(); // a settings object is outside the garbage collector in a packaged game: what it holds is rooted
		}
	}
	return LoadedTrainerLevelCurve;
}

const UPTTrainerBaseData* UPTProgressionSettings::GetTrainerBaseStats() const
{
	if (!LoadedTrainerBaseStats && !TrainerBaseStats.IsNull())
	{
		// Small asset, loaded once per process (the server preloads it in APTGameMode::InitGame).
		const_cast<ThisClass*>(this)->LoadedTrainerBaseStats = TrainerBaseStats.LoadSynchronous();
		if (LoadedTrainerBaseStats)
		{
			LoadedTrainerBaseStats->AddToRoot(); // a settings object is outside the garbage collector in a packaged game: what it holds is rooted
		}
	}
	return LoadedTrainerBaseStats;
}

const UCurveTable* UPTProgressionSettings::GetTrainerXpCurve() const
{
	if (!LoadedTrainerXpCurve && !TrainerXpCurve.IsNull())
	{
		// A tiny table every machine needs from the first frame of the HUD: loaded once, like the level curve.
		const_cast<ThisClass*>(this)->LoadedTrainerXpCurve = TrainerXpCurve.LoadSynchronous();
		if (LoadedTrainerXpCurve)
		{
			LoadedTrainerXpCurve->AddToRoot(); // a settings object is outside the garbage collector in a packaged game: what it holds is rooted
		}
	}
	return LoadedTrainerXpCurve;
}
