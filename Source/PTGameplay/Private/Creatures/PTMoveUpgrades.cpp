// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"

const FPTMoveProgress* PTMoveUpgrades::Find(const FPTCreatureInstance& Record, int32 MoveId)
{
	return Record.MoveProgress.FindByPredicate([MoveId](const FPTMoveProgress& Progress) { return Progress.MoveId == MoveId; });
}

int32 PTMoveUpgrades::GetLevel(const FPTCreatureInstance& Record, int32 MoveId)
{
	const FPTMoveProgress* Progress = Find(Record, MoveId);
	return Progress ? Progress->UpgradeLevel : 0;
}

int32 PTMoveUpgrades::SpentPoints(const FPTCreatureInstance& Record)
{
	int32 Spent = 0;
	for (const FPTMoveProgress& Progress : Record.MoveProgress)
	{
		Spent += Progress.UpgradeLevel;
	}
	return Spent;
}

int32 PTMoveUpgrades::TotalPoints(const FPTCreatureInstance& Record, int32 TrainerLevel, const UPTMoveUpgradeSettings& Settings)
{
	return FMath::Max(TrainerLevel, 0) / FMath::Max(Settings.TrainerLevelsPerPoint, 1) + FMath::Min<int32>(Record.BonusMovePoints, Settings.MaxBonusPoints);
}

int32 PTMoveUpgrades::AvailablePoints(const FPTCreatureInstance& Record, int32 TrainerLevel, const UPTMoveUpgradeSettings& Settings)
{
	return TotalPoints(Record, TrainerLevel, Settings) - SpentPoints(Record);
}

bool PTMoveUpgrades::HasChoice(int32 Level, const UPTMoveUpgradeSettings& Settings)
{
	return Settings.Steps.ContainsByPredicate([Level](const FPTMoveUpgradeStep& Step) { return Step.Level == Level && Step.Path != EPTMovePath::None; });
}

void PTMoveUpgrades::MakeBasicAttack(FPTMoveStats& Stats, const UPTMoveUpgradeSettings& Settings)
{
	if (Settings.bBasicAttackFree)
	{
		Stats.ManaCost = 0.f;
	}
	if (Settings.BasicAttackCooldown > 0.f)
	{
		Stats.Cooldown = FMath::Min(Stats.Cooldown, Settings.BasicAttackCooldown);
	}
}

FPTMoveStats PTMoveUpgrades::Compute(const UPTMoveData& Move, const FPTMoveProgress* Progress, const UPTMoveUpgradeSettings& Settings)
{
	FPTMoveStats Stats;
	Stats.Power = Move.Power;
	Stats.Cooldown = Move.Cooldown;
	Stats.ManaCost = Move.ManaCost;
	Stats.StatusChance = Move.OnHitStatusChance;
	if (!Progress)
	{
		return Stats;
	}
	// The paths chosen, in the order the choices come (the first level with a choice, then the second).
	int32 Choice = 0;
	for (int32 Level = 1; Level <= FMath::Min<int32>(Progress->UpgradeLevel, Settings.MaxLevel); ++Level)
	{
		EPTMovePath Path = EPTMovePath::None;
		if (HasChoice(Level, Settings))
		{
			Path = Choice == 0 ? Progress->FirstPath : Progress->SecondPath;
			++Choice;
		}
		for (const FPTMoveUpgradeStep& Step : Settings.Steps)
		{
			if (Step.Level == Level && Step.Path == Path)
			{
				Stats.Power *= Step.PowerMultiplier;
				Stats.Cooldown *= Step.CooldownMultiplier;
				Stats.ManaCost *= Step.ManaCostMultiplier;
				Stats.StatusChance += Move.OnHitStatus.IsValid() ? Step.StatusChanceAdd : 0.f;
			}
		}
	}
	Stats.StatusChance = FMath::Clamp(Stats.StatusChance, 0.f, 1.f);
	return Stats;
}

EPTMoveChangeResult PTMoveUpgrades::CheckUpgrade(const FPTMoveChangeRequest& Request)
{
	// A creature or a move the player doesn't have, a path where there is no choice, or none where there is one.
	const bool bPathFits = Request.bNextLevelHasChoice == (Request.Path != EPTMovePath::None);
	if (!Request.bHasRecord || !Request.bKnowsMove)
	{
		return EPTMoveChangeResult::Invalid;
	}
	if (Request.CurrentLevel >= Request.MaxLevel)
	{
		return EPTMoveChangeResult::MaxLevel;
	}
	if (!bPathFits)
	{
		return EPTMoveChangeResult::Invalid;
	}
	if (Request.bInCombat)
	{
		return EPTMoveChangeResult::InCombat;
	}
	return Request.AvailablePoints >= 1 ? EPTMoveChangeResult::Ok : EPTMoveChangeResult::NoPoints;
}

EPTMoveChangeResult PTMoveUpgrades::CheckRefund(const FPTMoveChangeRequest& Request)
{
	if (!Request.bHasRecord)
	{
		return EPTMoveChangeResult::Invalid;
	}
	if (Request.CurrentLevel <= 0)
	{
		return EPTMoveChangeResult::NothingToRefund;
	}
	if (Request.bInCombat)
	{
		return EPTMoveChangeResult::InCombat;
	}
	return Request.Money >= Request.RefundCost ? EPTMoveChangeResult::Ok : EPTMoveChangeResult::NoMoney;
}

EPTMoveChangeResult PTMoveUpgrades::CheckEquip(const FPTMoveChangeRequest& Request)
{
	if (!Request.bHasRecord || Request.Slot < 0 || Request.Slot >= UPTMoveUpgradeSettings::NumEquippedSlots() || (!Request.bEmptySlot && !Request.bKnowsMove))
	{
		return EPTMoveChangeResult::Invalid;
	}
	if (Request.bFirstSlotFixed && ((Request.Slot == 0 && !Request.bFirstSlotEmpty) || Request.bMoveInFirstSlot))
	{
		return EPTMoveChangeResult::FixedSlot; // the basic attack: equipping it elsewhere would swap it out of its slot
	}
	if (Request.bInCombat)
	{
		return EPTMoveChangeResult::InCombat; // Vol. 2 ch. 12.4: the bar is chosen out of battle
	}
	return Request.bEmptySlot || Request.TrainerLevel >= Request.MoveMinTrainerLevel ? EPTMoveChangeResult::Ok : EPTMoveChangeResult::LevelTooLow;
}

void PTMoveUpgrades::ApplyUpgrade(FPTCreatureInstance& Record, int32 MoveId, EPTMovePath Path, const UPTMoveUpgradeSettings& Settings)
{
	FPTMoveProgress* Progress = Record.MoveProgress.FindByPredicate([MoveId](const FPTMoveProgress& Entry) { return Entry.MoveId == MoveId; });
	if (!Progress)
	{
		Progress = &Record.MoveProgress.AddDefaulted_GetRef();
		Progress->MoveId = static_cast<uint16>(MoveId);
	}
	const int32 NewLevel = Progress->UpgradeLevel + 1;
	if (HasChoice(NewLevel, Settings))
	{
		// The first level with a choice fills FirstPath, the next one SecondPath.
		int32 ChoicesBefore = 0;
		for (int32 Level = 1; Level < NewLevel; ++Level)
		{
			ChoicesBefore += HasChoice(Level, Settings) ? 1 : 0;
		}
		(ChoicesBefore == 0 ? Progress->FirstPath : Progress->SecondPath) = Path;
	}
	Progress->UpgradeLevel = static_cast<uint8>(NewLevel);
}

int32 PTMoveUpgrades::ApplyRefund(FPTCreatureInstance& Record, int32 MoveId)
{
	const int32 Levels = GetLevel(Record, MoveId);
	Record.MoveProgress.RemoveAll([MoveId](const FPTMoveProgress& Entry) { return Entry.MoveId == MoveId; });
	return Levels;
}

void PTMoveUpgrades::ApplyEquip(FPTCreatureInstance& Record, int32 Slot, int32 MoveId)
{
	if (Slot < 0 || Slot >= PTCreature::NumMoveSlots)
	{
		return;
	}
	const uint16 Move = static_cast<uint16>(MoveId);
	for (int32 Other = 0; Move != 0 && Other < PTCreature::NumMoveSlots; ++Other)
	{
		if (Other != Slot && Record.EquippedMoves[Other] == Move)
		{
			Record.EquippedMoves[Other] = Record.EquippedMoves[Slot]; // it was already equipped: the two slots swap
		}
	}
	Record.EquippedMoves[Slot] = Move;
}

int32 PTMoveUpgrades::FindMoveMinLevel(const UPTSpeciesData& Species, const FPTCreatureInstance& Record, int32 MoveId)
{
	if (const FPTSpeciesMove* Entry = Species.Moves.FindByPredicate([MoveId](const FPTSpeciesMove& Move) { return Move.MoveId == MoveId; }))
	{
		// Growth opens moves too: the n-th move the species learns after its starting ones, at the n-th unlock step.
		if (!Entry->bStarting)
		{
			int32 Order = 0;
			for (const FPTSpeciesMove& Other : Species.Moves)
			{
				Order += !Other.bStarting && &Other != Entry && (Other.MinTrainerLevel < Entry->MinTrainerLevel
					|| (Other.MinTrainerLevel == Entry->MinTrainerLevel && &Other < Entry)) ? 1 : 0;
			}
			if (PTGrowth::UnlocksMove(Record.GrowthStep, Order, GetDefault<UPTGrowthSettings>()->MoveUnlockSteps))
			{
				return 1;
			}
		}
		return Entry->MinTrainerLevel;
	}
	return Record.TaughtMoves.Contains(static_cast<uint16>(MoveId)) ? 1 : INDEX_NONE;
}
