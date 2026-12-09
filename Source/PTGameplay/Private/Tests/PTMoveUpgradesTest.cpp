// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTMoveUpgrades.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"
#include "Misc/AutomationTest.h"
#include "PTGameplayTags.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTMoveUpgradesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	FPTMoveUpgradeStep Step(int32 Level, EPTMovePath Path, float Power, float Cooldown = 1.f, float Mana = 1.f, float Status = 0.f)
	{
		FPTMoveUpgradeStep Result;
		Result.Level = Level;
		Result.Path = Path;
		Result.PowerMultiplier = Power;
		Result.CooldownMultiplier = Cooldown;
		Result.ManaCostMultiplier = Mana;
		Result.StatusChanceAdd = Status;
		return Result;
	}

	/** A table with known numbers, so the project's .ini can change without breaking the arithmetic checked here. */
	UPTMoveUpgradeSettings* MakeSettings()
	{
		UPTMoveUpgradeSettings* Settings = NewObject<UPTMoveUpgradeSettings>(GetTransientPackage());
		Settings->MaxLevel = 5;
		Settings->TrainerLevelsPerPoint = 2;
		Settings->MaxBonusPoints = 10;
		Settings->RefundCostPerLevel = 200;
		Settings->Steps = { Step(1, EPTMovePath::None, 1.1f), Step(2, EPTMovePath::None, 1.1f), Step(3, EPTMovePath::A, 1.5f),
			Step(3, EPTMovePath::B, 1.f, 0.5f), Step(4, EPTMovePath::None, 1.f), Step(5, EPTMovePath::A, 2.f), Step(5, EPTMovePath::B, 1.f, 1.f, 0.5f, 0.1f) };
		return Settings;
	}

	FPTMoveChangeRequest GoodRequest()
	{
		FPTMoveChangeRequest Request;
		Request.bHasRecord = Request.bKnowsMove = true;
		Request.AvailablePoints = 1;
		Request.MaxLevel = 5;
		return Request;
	}
}

/** M4 (ideias-backlog.md #2): points, the five upgrades, the two choices, what they change, and the refund. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveUpgradesRulesTest, "PT.Gameplay.Move.Upgrades", PTMoveUpgradesTest::Flags)

bool FPTMoveUpgradesRulesTest::RunTest(const FString& Parameters)
{
	using namespace PTMoveUpgradesTest;
	const UPTMoveUpgradeSettings* Settings = MakeSettings();
	FPTCreatureInstance Record;
	Record.InstanceId = FGuid::NewGuid();
	Record.SpeciesId = 4;

	// Points: from the trainer's level, plus the creature's own, minus what it spent.
	TestEqual(TEXT("Trainer level 9: four points"), PTMoveUpgrades::TotalPoints(Record, 9, *Settings), 4);
	Record.BonusMovePoints = 3;
	TestEqual(TEXT("...plus the creature's own bonus points"), PTMoveUpgrades::TotalPoints(Record, 9, *Settings), 7);
	Record.BonusMovePoints = 50;
	TestEqual(TEXT("The bonus points are capped"), PTMoveUpgrades::TotalPoints(Record, 9, *Settings), 14);
	Record.BonusMovePoints = 3;
	TestTrue(TEXT("Levels 3 and 5 have a choice, the others don't"), PTMoveUpgrades::HasChoice(3, *Settings) && PTMoveUpgrades::HasChoice(5, *Settings)
		&& !PTMoveUpgrades::HasChoice(1, *Settings) && !PTMoveUpgrades::HasChoice(4, *Settings));

	// Five upgrades of move 2: path B at the first choice, path A at the second.
	PTMoveUpgrades::ApplyUpgrade(Record, 2, EPTMovePath::None, *Settings);
	PTMoveUpgrades::ApplyUpgrade(Record, 2, EPTMovePath::None, *Settings);
	PTMoveUpgrades::ApplyUpgrade(Record, 2, EPTMovePath::B, *Settings);
	PTMoveUpgrades::ApplyUpgrade(Record, 2, EPTMovePath::None, *Settings);
	PTMoveUpgrades::ApplyUpgrade(Record, 2, EPTMovePath::A, *Settings);
	PTMoveUpgrades::ApplyUpgrade(Record, 1, EPTMovePath::None, *Settings);
	const FPTMoveProgress* Progress = PTMoveUpgrades::Find(Record, 2);
	TestTrue(TEXT("The level and both paths are on the record"), Progress && Progress->UpgradeLevel == 5 && Progress->FirstPath == EPTMovePath::B && Progress->SecondPath == EPTMovePath::A);
	TestEqual(TEXT("Spent: the sum of the levels"), PTMoveUpgrades::SpentPoints(Record), 6);
	TestEqual(TEXT("Available: total minus spent"), PTMoveUpgrades::AvailablePoints(Record, 9, *Settings), 1);
	TestEqual(TEXT("With a trainer of a lower level the count goes negative; nothing is lost"), PTMoveUpgrades::AvailablePoints(Record, 1, *Settings), -3);

	// What the upgrades change.
	UPTMoveData* Move = NewObject<UPTMoveData>(GetTransientPackage());
	Move->MoveId = 2;
	Move->Power = 100.f;
	Move->Cooldown = 4.f;
	Move->ManaCost = 10.f;
	Move->OnHitStatus = PTTags::Status_Burn;
	Move->OnHitStatusChance = 0.1f;
	const FPTMoveStats Base = PTMoveUpgrades::Compute(*Move, nullptr, *Settings);
	TestTrue(TEXT("No upgrade: the data as it is"), Base.Power == 100.f && Base.Cooldown == 4.f && Base.ManaCost == 10.f && Base.StatusChance == 0.1f);
	const FPTMoveStats Upgraded = PTMoveUpgrades::Compute(*Move, Progress, *Settings);
	TestEqual(TEXT("Power: 1.1 x 1.1 x (path B: 1) x 1 x (path A: 2)"), Upgraded.Power, 242.f, 0.01f);
	TestEqual(TEXT("Cooldown: path B at level 3 halves it"), Upgraded.Cooldown, 2.f, 0.001f);
	TestEqual(TEXT("Mana: untouched on these paths"), Upgraded.ManaCost, 10.f, 0.001f);
	FPTMoveProgress Other = *Progress;
	Other.FirstPath = EPTMovePath::A;
	Other.SecondPath = EPTMovePath::B;
	const FPTMoveStats OtherBuild = PTMoveUpgrades::Compute(*Move, &Other, *Settings);
	TestEqual(TEXT("The other build: power 1.1 x 1.1 x 1.5"), OtherBuild.Power, 181.5f, 0.01f);
	TestEqual(TEXT("...half the mana"), OtherBuild.ManaCost, 5.f, 0.001f);
	TestEqual(TEXT("...and a better status chance"), OtherBuild.StatusChance, 0.2f, 0.0001f);
	FPTMoveProgress Three = *Progress;
	Three.UpgradeLevel = 3;
	TestEqual(TEXT("Only the levels reached count"), PTMoveUpgrades::Compute(*Move, &Three, *Settings).Power, 121.f, 0.01f);
	Move->OnHitStatus = FGameplayTag();
	Move->OnHitStatusChance = 0.f;
	TestEqual(TEXT("A move with no status gains none"), PTMoveUpgrades::Compute(*Move, &Other, *Settings).StatusChance, 0.f);

	// They are part of the instance: a copy (a trade) and a save keep them.
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	FPTCreatureInstance::StaticStruct()->SerializeBin(Writer, &Record);
	FPTCreatureInstance Loaded;
	FMemoryReader Reader(Bytes);
	FPTCreatureInstance::StaticStruct()->SerializeBin(Reader, &Loaded);
	TestTrue(TEXT("Upgrades, paths and bonus points survive serialization (they travel with the creature)"), Loaded == Record && Loaded.BonusMovePoints == 3
		&& PTMoveUpgrades::Find(Loaded, 2) && PTMoveUpgrades::Find(Loaded, 2)->FirstPath == EPTMovePath::B);

	// The refund undoes one move only.
	TestEqual(TEXT("A refund undoes every level of that move"), PTMoveUpgrades::ApplyRefund(Record, 2), 5);
	TestTrue(TEXT("...and leaves the other moves' upgrades"), PTMoveUpgrades::GetLevel(Record, 2) == 0 && PTMoveUpgrades::GetLevel(Record, 1) == 1);
	TestEqual(TEXT("The points are back"), PTMoveUpgrades::AvailablePoints(Record, 9, *Settings), 6);

	// Night item 37: the basic attack costs no mana and waits at most BasicAttackCooldown.
	UPTMoveUpgradeSettings* Basic = NewObject<UPTMoveUpgradeSettings>();
	Basic->bBasicAttackFree = true;
	Basic->BasicAttackCooldown = 1.f;
	FPTMoveStats Stats;
	Stats.ManaCost = 8.f;
	Stats.Cooldown = 3.f;
	PTMoveUpgrades::MakeBasicAttack(Stats, *Basic);
	TestTrue(TEXT("The basic attack is free and quick"), Stats.ManaCost == 0.f && FMath::IsNearlyEqual(Stats.Cooldown, 1.f));
	Stats.Cooldown = 0.5f;
	PTMoveUpgrades::MakeBasicAttack(Stats, *Basic);
	TestTrue(TEXT("...a quicker cooldown of its own stays"), FMath::IsNearlyEqual(Stats.Cooldown, 0.5f));
	Basic->bBasicAttackFree = false;
	Stats.ManaCost = 4.f;
	PTMoveUpgrades::MakeBasicAttack(Stats, *Basic);
	TestEqual(TEXT("With the setting off it keeps its mana cost"), Stats.ManaCost, 4.f);
	return true;
}

/** M4: the server's checks for an upgrade, a refund and the choice of the six moves. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveUpgradesChecksTest, "PT.Gameplay.Move.UpgradeChecks", PTMoveUpgradesTest::Flags)

bool FPTMoveUpgradesChecksTest::RunTest(const FString& Parameters)
{
	using namespace PTMoveUpgradesTest;
	TestTrue(TEXT("Upgrade: everything in order"), PTMoveUpgrades::CheckUpgrade(GoodRequest()) == EPTMoveChangeResult::Ok);
	FPTMoveChangeRequest Request = GoodRequest();
	Request.AvailablePoints = 0;
	TestTrue(TEXT("Upgrade: no point left"), PTMoveUpgrades::CheckUpgrade(Request) == EPTMoveChangeResult::NoPoints);
	Request = GoodRequest();
	Request.CurrentLevel = 5;
	TestTrue(TEXT("Upgrade: the move has every upgrade"), PTMoveUpgrades::CheckUpgrade(Request) == EPTMoveChangeResult::MaxLevel);
	Request = GoodRequest();
	Request.bInCombat = true;
	TestTrue(TEXT("Upgrade: not in combat"), PTMoveUpgrades::CheckUpgrade(Request) == EPTMoveChangeResult::InCombat);
	Request = GoodRequest();
	Request.bKnowsMove = false;
	TestTrue(TEXT("Upgrade: a move the creature doesn't know is never asked by an honest client"), PTMoveUpgrades::CheckUpgrade(Request) == EPTMoveChangeResult::Invalid);
	Request = GoodRequest();
	Request.bNextLevelHasChoice = true;
	TestTrue(TEXT("Upgrade: a level with a choice needs a path"), PTMoveUpgrades::CheckUpgrade(Request) == EPTMoveChangeResult::Invalid);
	Request.Path = EPTMovePath::B;
	TestTrue(TEXT("...and takes it"), PTMoveUpgrades::CheckUpgrade(Request) == EPTMoveChangeResult::Ok);
	Request = GoodRequest();
	Request.Path = EPTMovePath::A;
	TestTrue(TEXT("Upgrade: a path where there is no choice makes no sense"), PTMoveUpgrades::CheckUpgrade(Request) == EPTMoveChangeResult::Invalid);

	Request = GoodRequest();
	Request.CurrentLevel = 3;
	Request.RefundCost = 600;
	Request.Money = 600;
	TestTrue(TEXT("Refund: paid"), PTMoveUpgrades::CheckRefund(Request) == EPTMoveChangeResult::Ok);
	Request.Money = 599;
	TestTrue(TEXT("Refund: not enough money"), PTMoveUpgrades::CheckRefund(Request) == EPTMoveChangeResult::NoMoney);
	Request.Money = 600;
	Request.bInCombat = true;
	TestTrue(TEXT("Refund: only out of combat"), PTMoveUpgrades::CheckRefund(Request) == EPTMoveChangeResult::InCombat);
	Request.bInCombat = false;
	Request.CurrentLevel = 0;
	TestTrue(TEXT("Refund: nothing to undo"), PTMoveUpgrades::CheckRefund(Request) == EPTMoveChangeResult::NothingToRefund);

	Request = GoodRequest();
	Request.Slot = 5;
	Request.MoveMinTrainerLevel = 20;
	Request.TrainerLevel = 20;
	TestTrue(TEXT("Equip: a move the trainer's level allows"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::Ok);
	Request.TrainerLevel = 19;
	TestTrue(TEXT("Equip: a move above the trainer's level is locked"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::LevelTooLow);
	Request.bEmptySlot = true;
	Request.bKnowsMove = false;
	TestTrue(TEXT("Equip: emptying a slot is always allowed"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::Ok);
	Request = GoodRequest();
	// Six slots are in play (2026-10-20); a record still holds eight, so a save written with eight keeps loading.
	const int32 InPlay = UPTMoveUpgradeSettings::NumEquippedSlots();
	TestEqual(TEXT("Six move slots are in play"), InPlay, 6);
	TestTrue(TEXT("A record still has room for eight"), PTCreature::NumMoveSlots == 8);
	Request.Slot = InPlay - 1;
	TestTrue(TEXT("Equip: the last slot in play is a slot"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::Ok);
	Request.Slot = InPlay;
	TestTrue(TEXT("Equip: a slot that is not in play is refused (the old seventh)"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::Invalid);
	Request.Slot = PTCreature::NumMoveSlots;
	TestTrue(TEXT("Equip: a slot outside the record"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::Invalid);
	// A record saved when the bar had six moves: its list is shorter, the new slots come empty; a list is never cut short on the way out.
	FPTCreatureInstance Old;
	Old.SetEquippedMoveList({ 1, 2, 0, 7, 0, 9 });
	TestTrue(TEXT("A six-move record keeps its six slots"), Old.EquippedMoves[0] == 1 && Old.EquippedMoves[1] == 2 && Old.EquippedMoves[3] == 7 && Old.EquippedMoves[5] == 9);
	TestTrue(TEXT("...and its two new slots are empty"), Old.EquippedMoves[6] == 0 && Old.EquippedMoves[7] == 0);
	TestEqual(TEXT("Saved: one entry per slot of the bar"), Old.GetEquippedMoveList().Num(), PTCreature::NumMoveSlots);
	FPTCreatureInstance Back;
	Back.SetEquippedMoveList(Old.GetEquippedMoveList());
	TestTrue(TEXT("A list read back is the same bar"), FMemory::Memcmp(Back.EquippedMoves, Old.EquippedMoves, sizeof(Old.EquippedMoves)) == 0);
	FPTCreatureInstance Long;
	Long.SetEquippedMoveList({ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -4, 70000 });
	TestTrue(TEXT("A longer list is cut at the bar's size; a bad id is an empty slot"), Long.EquippedMoves[7] == 8 && Long.GetEquippedMoveList().Num() == PTCreature::NumMoveSlots);
	Request = GoodRequest();
	Request.bInCombat = true;
	TestTrue(TEXT("Equip: the bar is chosen out of battle"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::InCombat);
	// The first slot is the basic attack (ui.md 2.1).
	Request = GoodRequest();
	Request.bFirstSlotFixed = true;
	Request.Slot = 0;
	TestTrue(TEXT("Equip: the first slot can't be swapped"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::FixedSlot);
	Request.bEmptySlot = true;
	TestTrue(TEXT("Equip: the first slot can't be emptied"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::FixedSlot);
	Request.bEmptySlot = false;
	Request.bFirstSlotEmpty = true;
	TestTrue(TEXT("Equip: a creature with no basic attack may fill the first slot"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::Ok);
	Request = GoodRequest();
	Request.bFirstSlotFixed = true;
	Request.Slot = 3;
	TestTrue(TEXT("Equip: the other five slots stay free"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::Ok);
	Request.bMoveInFirstSlot = true;
	TestTrue(TEXT("Equip: the basic attack can't be moved to another slot"), PTMoveUpgrades::CheckEquip(Request) == EPTMoveChangeResult::FixedSlot);

	// The six slots: no move twice.
	FPTCreatureInstance Record;
	Record.EquippedMoves[0] = 1;
	Record.EquippedMoves[1] = 2;
	PTMoveUpgrades::ApplyEquip(Record, 2, 7);
	PTMoveUpgrades::ApplyEquip(Record, 0, 7);
	TestTrue(TEXT("Equipping a move that is in another slot swaps the two"), Record.EquippedMoves[0] == 7 && Record.EquippedMoves[1] == 2 && Record.EquippedMoves[2] == 1);
	PTMoveUpgrades::ApplyEquip(Record, 1, 0);
	TestEqual(TEXT("Move 0 empties the slot"), static_cast<int32>(Record.EquippedMoves[1]), 0);

	// Which moves a creature knows, and at which trainer level.
	UPTSpeciesData* Species = NewObject<UPTSpeciesData>(GetTransientPackage());
	FPTSpeciesMove Known;
	Known.MoveId = 3;
	Known.MinTrainerLevel = 20;
	Species->Moves.Add(Known);
	Record.TaughtMoves.Add(9);
	TestEqual(TEXT("A move of the species' list: its trainer level"), PTMoveUpgrades::FindMoveMinLevel(*Species, Record, 3), 20);
	TestEqual(TEXT("A taught move: no level lock"), PTMoveUpgrades::FindMoveMinLevel(*Species, Record, 9), 1);
	TestEqual(TEXT("Any other move: unknown"), PTMoveUpgrades::FindMoveMinLevel(*Species, Record, 5), static_cast<int32>(INDEX_NONE));

	// The project's own table (DefaultGame.ini) is whole: every level has one plain line, or exactly the lines A and B.
	const UPTMoveUpgradeSettings* Project = GetDefault<UPTMoveUpgradeSettings>();
	int32 Choices = 0;
	for (int32 Level = 1; Level <= Project->MaxLevel; ++Level)
	{
		int32 Plain = 0;
		int32 A = 0;
		int32 B = 0;
		for (const FPTMoveUpgradeStep& Step : Project->Steps)
		{
			Plain += Step.Level == Level && Step.Path == EPTMovePath::None ? 1 : 0;
			A += Step.Level == Level && Step.Path == EPTMovePath::A ? 1 : 0;
			B += Step.Level == Level && Step.Path == EPTMovePath::B ? 1 : 0;
		}
		TestTrue(*FString::Printf(TEXT("The upgrade table's level %d: one plain line, or one A and one B"), Level), (Plain == 1 && A == 0 && B == 0) || (Plain == 0 && A == 1 && B == 1));
		Choices += A;
	}
	TestTrue(TEXT("The table has at most two levels with a choice (the record keeps two paths)"), Choices <= 2);
	TestEqual(TEXT("The design: five upgrades per move"), Project->MaxLevel, 5);
	TestTrue(TEXT("The design: the third and the fifth are choices"), PTMoveUpgrades::HasChoice(3, *Project) && PTMoveUpgrades::HasChoice(5, *Project));
	return true;
}

#endif
