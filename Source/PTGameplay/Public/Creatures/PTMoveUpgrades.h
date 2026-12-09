// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureInstance.h"
#include "Engine/DeveloperSettings.h"
#include "PTMoveUpgrades.generated.h"

class UPTMoveData;
class UPTSpeciesData;

/** One line of the move upgrade table: what reaching Level adds (multiplied on top of the levels before it). */
USTRUCT()
struct PTGAMEPLAY_API FPTMoveUpgradeStep
{
	GENERATED_BODY()

	/** 1..MaxLevel. */
	UPROPERTY(EditAnywhere, Category = "Upgrade", meta = (ClampMin = "1"))
	int32 Level = 1;

	/** None = the level has no choice. A level with a choice has one line for A and one for B, and no None line. */
	UPROPERTY(EditAnywhere, Category = "Upgrade")
	EPTMovePath Path = EPTMovePath::None;

	UPROPERTY(EditAnywhere, Category = "Upgrade", meta = (ClampMin = "0"))
	float PowerMultiplier = 1.f;

	UPROPERTY(EditAnywhere, Category = "Upgrade", meta = (ClampMin = "0"))
	float CooldownMultiplier = 1.f;

	UPROPERTY(EditAnywhere, Category = "Upgrade", meta = (ClampMin = "0"))
	float ManaCostMultiplier = 1.f;

	/** Added to the move's status chance (0-1), only if the move has a status. */
	UPROPERTY(EditAnywhere, Category = "Upgrade")
	float StatusChanceAdd = 0.f;
};

/**
 * Move upgrades (ideias-backlog.md #2, decided 2026-10-06): one generic rule for every move, no per-species tree. The
 * table and every number are data (DefaultGame.ini, [/Script/PTGameplay.PTMoveUpgradeSettings]). PROVISIONAL numbers.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Move Upgrades"))
class PTGAMEPLAY_API UPTMoveUpgradeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Upgrades one move can get. */
	UPROPERTY(config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = "1"))
	int32 MaxLevel = 5;

	/** What each level adds; the levels with two lines (A and B) are the ones where the player picks a path. */
	UPROPERTY(config, EditAnywhere, Category = "Upgrades")
	TArray<FPTMoveUpgradeStep> Steps;

	/** A creature has one upgrade point per this many levels of its trainer (rounded down)... */
	UPROPERTY(config, EditAnywhere, Category = "Points", meta = (ClampMin = "1"))
	int32 TrainerLevelsPerPoint = 2;

	/** ...plus the points it earned itself (quests, rewards: FPTCreatureInstance::BonusMovePoints), up to this many. */
	UPROPERTY(config, EditAnywhere, Category = "Points", meta = (ClampMin = "0"))
	int32 MaxBonusPoints = 60;

	/** Undoing a move's upgrades costs this much money per level undone. */
	UPROPERTY(config, EditAnywhere, Category = "Refund", meta = (ClampMin = "0"))
	int64 RefundCostPerLevel = 200;

	/**
	 * The first slot of the bar is the creature's basic attack (ui.md 2.1): the player can't swap it, empty it or
	 * move its move to another slot. PROVISIONAL: the basic attack is whatever the creature has in that slot (the
	 * first move of its species' list). A creature with nothing there may still fill it. Staff commands ignore this.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Bar")
	bool bFirstSlotFixed = true;

	/**
	 * How many move slots are in play (the user's decision of 2026-10-20: six, three on each side of the orb, as screen
	 * 2.1 draws). A record still holds PTCreature::NumMoveSlots entries, so a save written with eight keeps loading; the
	 * slots beyond this number are not shown, not equipped by a player and not used.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Bar", meta = (ClampMin = "1"))
	int32 EquippedMoveSlots = 6;

	/**
	 * The basic attack (the move in the first slot, the one that repeats by itself) costs no mana (night item 37: a
	 * creature with no mana left still fights)...
	 */
	UPROPERTY(config, EditAnywhere, Category = "Bar")
	bool bBasicAttackFree = true;

	/** ...and waits at most this long between two uses (s; 0 = its own cooldown). PROVISIONAL. */
	UPROPERTY(config, EditAnywhere, Category = "Bar", meta = (ClampMin = "0"))
	float BasicAttackCooldown = 1.f;

	int32 GetEquippedMoveSlots() const { return FMath::Clamp(EquippedMoveSlots, 1, PTCreature::NumMoveSlots); }
	/** The same, for code that has no settings object at hand. */
	static int32 NumEquippedSlots() { return GetDefault<UPTMoveUpgradeSettings>()->GetEquippedMoveSlots(); }
};

/** A move's numbers for one creature, after its upgrades. */
struct FPTMoveStats
{
	float Power = 0.f;
	float Cooldown = 0.f;
	float ManaCost = 0.f;
	float StatusChance = 0.f;
};

/** How an upgrade, refund or equip request ended (server). Only this enum and the move id go back to the player. */
UENUM()
enum class EPTMoveChangeResult : uint8
{
	Ok,
	/** The move already has every upgrade. */
	MaxLevel,
	/** The creature has no upgrade point left. */
	NoPoints,
	/** Not while the trainer or the creature is in combat. */
	InCombat,
	/** Refund: the wallet doesn't have the cost. */
	NoMoney,
	/** Refund: the move has no upgrade. */
	NothingToRefund,
	/** Equip: the move needs a higher trainer level (the lock). */
	LevelTooLow,
	/** Equip: the first slot is the basic attack and stays as it is. */
	FixedSlot,
	/** Server only: a request an honest client never sends. */
	Invalid,
};

/** The facts of one upgrade, refund or equip request, gathered by the server from its own state. */
struct FPTMoveChangeRequest
{
	bool bHasRecord = false;
	/** The creature knows the move: its species' list or a taught move. */
	bool bKnowsMove = false;
	bool bInCombat = false;
	/** Upgrade: the move's level now, the points left, the path asked and whether the next level has a choice. */
	int32 CurrentLevel = 0;
	int32 MaxLevel = 5;
	int32 AvailablePoints = 0;
	EPTMovePath Path = EPTMovePath::None;
	bool bNextLevelHasChoice = false;
	/** Refund: the cost and the wallet. */
	int64 RefundCost = 0;
	int64 Money = 0;
	/** Equip: the slot (0-5), whether the slot is being emptied, the move's trainer level and the trainer's. */
	int32 Slot = 0;
	bool bEmptySlot = false;
	int32 MoveMinTrainerLevel = 1;
	int32 TrainerLevel = 1;
	/** Equip: the first slot is fixed (the setting), whether it holds a move, and whether the move asked is that one. */
	bool bFirstSlotFixed = false;
	bool bFirstSlotEmpty = false;
	bool bMoveInFirstSlot = false;
};

/**
 * Move upgrades and the choice of the six equipped moves (M4, ideias-backlog.md #2; Vol. 2 ch. 12.4). Pure rules; the
 * server actions are Net.Action.UpgradeMove, RefundMove and EquipMove on APTPlayerController.
 * - Points belong to the creature: one per TrainerLevelsPerPoint levels of the trainer who holds it, plus the bonus
 *   points it earned (quests). Spent points are the sum of its moves' upgrade levels.
 * - A move takes up to MaxLevel upgrades; at the levels where the table has two lines the player picks a path (A or B).
 * - Everything is in FPTCreatureInstance::MoveProgress, so upgrades travel with the creature (trade, evolution).
 * - A refund undoes all of one move's upgrades for money, out of combat only.
 */
namespace PTMoveUpgrades
{
	PTGAMEPLAY_API const FPTMoveProgress* Find(const FPTCreatureInstance& Record, int32 MoveId);
	PTGAMEPLAY_API int32 GetLevel(const FPTCreatureInstance& Record, int32 MoveId);

	/** The points spent on a creature: the sum of its moves' upgrade levels. */
	PTGAMEPLAY_API int32 SpentPoints(const FPTCreatureInstance& Record);
	/** The points a creature has in all for a trainer of TrainerLevel: from the level, plus its own bonus points. */
	PTGAMEPLAY_API int32 TotalPoints(const FPTCreatureInstance& Record, int32 TrainerLevel, const UPTMoveUpgradeSettings& Settings);
	/** Total minus spent; negative when the creature was handed to a trainer of a lower level (nothing is lost). */
	PTGAMEPLAY_API int32 AvailablePoints(const FPTCreatureInstance& Record, int32 TrainerLevel, const UPTMoveUpgradeSettings& Settings);

	/** Does reaching Level ask for a path (the table has lines A and B for it)? */
	PTGAMEPLAY_API bool HasChoice(int32 Level, const UPTMoveUpgradeSettings& Settings);

	/** A move's numbers after Progress (null = none): every step up to its level, with the paths it chose. */
	PTGAMEPLAY_API FPTMoveStats Compute(const UPTMoveData& Move, const FPTMoveProgress* Progress, const UPTMoveUpgradeSettings& Settings);

	/** The same numbers as the basic attack (the first slot's move): no mana with bBasicAttackFree, a short cooldown. */
	PTGAMEPLAY_API void MakeBasicAttack(FPTMoveStats& Stats, const UPTMoveUpgradeSettings& Settings);

	PTGAMEPLAY_API EPTMoveChangeResult CheckUpgrade(const FPTMoveChangeRequest& Request);
	PTGAMEPLAY_API EPTMoveChangeResult CheckRefund(const FPTMoveChangeRequest& Request);
	PTGAMEPLAY_API EPTMoveChangeResult CheckEquip(const FPTMoveChangeRequest& Request);

	/** One more level for MoveId, on Path if that level has a choice (the checks passed). */
	PTGAMEPLAY_API void ApplyUpgrade(FPTCreatureInstance& Record, int32 MoveId, EPTMovePath Path, const UPTMoveUpgradeSettings& Settings);
	/** Undoes every upgrade of MoveId; returns how many levels were undone. */
	PTGAMEPLAY_API int32 ApplyRefund(FPTCreatureInstance& Record, int32 MoveId);
	/** MoveId into Slot (0 empties it); a move already equipped elsewhere swaps places, so none is equipped twice. */
	PTGAMEPLAY_API void ApplyEquip(FPTCreatureInstance& Record, int32 Slot, int32 MoveId);

	/** The trainer level MoveId needs for a creature of Species (its list; 1 for a taught move). INDEX_NONE if unknown. */
	PTGAMEPLAY_API int32 FindMoveMinLevel(const UPTSpeciesData& Species, const FPTCreatureInstance& Record, int32 MoveId);
}
