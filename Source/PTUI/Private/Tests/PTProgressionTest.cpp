// Copyright TamerOnline. All Rights Reserved.

#include "Progression/PTProgression.h"
#include "Creatures/PTCreatureInstance.h"
#include "Framework/PTPersistence.h"
#include "Progression/PTProgressionSettings.h"
#include "Vitals/PTTrainerXpWidget.h"
#include "Hud/PTFaintWidget.h"
#include "Engine/CurveTable.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTProgressionXpTest, "PT.Gameplay.Progression.Xp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTProgressionXpTest::RunTest(const FString& Parameters)
{
	using namespace PTProgression;
	// The rule, with a made-up curve: 100 for every level.
	const auto Flat = [](int32) { return static_cast<int64>(100); };
	FPTXpResult Result = AddXp(1, 0, 40, 99, Flat);
	TestTrue(TEXT("Not enough for the level: the experience is kept"), Result.Level == 1 && Result.Xp == 40 && Result.LevelsGained == 0);
	Result = AddXp(1, 40, 60, 99, Flat);
	TestTrue(TEXT("Exactly enough: the next level, nothing left over"), Result.Level == 2 && Result.Xp == 0 && Result.LevelsGained == 1);
	Result = AddXp(1, 90, 250, 99, Flat);
	TestTrue(TEXT("A big gain pays several levels and keeps the rest"), Result.Level == 4 && Result.Xp == 40 && Result.LevelsGained == 3);
	Result = AddXp(98, 0, 100000, 99, Flat);
	TestTrue(TEXT("The last level is the last, with nothing kept"), Result.Level == 99 && Result.Xp == 0 && Result.LevelsGained == 1);
	Result = AddXp(99, 0, 500, 99, Flat);
	TestTrue(TEXT("At the last level experience changes nothing"), Result.Level == 99 && Result.Xp == 0 && Result.LevelsGained == 0);
	Result = AddXp(3, 10, -50, 99, Flat);
	TestTrue(TEXT("A negative gain takes nothing"), Result.Level == 3 && Result.Xp == 10);

	TestTrue(TEXT("A defeat pays by the victim's health"), KillXp(900.f, 0.05f) == 45);
	TestTrue(TEXT("A bigger pool (a Leader, a mini-boss) pays more by itself"), KillXp(2700.f, 0.05f) > KillXp(900.f, 0.05f));
	TestTrue(TEXT("Never less than 1"), KillXp(1.f, 0.05f) == 1);
	// A faint (ui.md 5.8) costs a part of the experience inside the level, never more.
	TestTrue(TEXT("A faint takes its fraction, rounded down"), XpAfterFaint(1000, 0.05f) == 950 && XpAfterFaint(19, 0.05f) == 19 && XpAfterFaint(20, 0.05f) == 19);
	TestTrue(TEXT("...nothing from nothing, and never below zero"), XpAfterFaint(0, 0.05f) == 0 && XpAfterFaint(-5, 0.05f) == 0 && XpAfterFaint(100, 5.f) == 0);
	TestTrue(TEXT("...and a fraction of zero or less takes nothing"), XpAfterFaint(100, 0.f) == 100 && XpAfterFaint(100, -1.f) == 100);
	TestEqual(TEXT("The project's faint cost is a small part"), GetDefault<UPTProgressionSettings>()->FaintXpLossFraction <= 0.25f, true);
	TestTrue(TEXT("The faint card says what was lost"), UPTFaintWidget::XpLineKey(12) == TEXT("Faint.Xp") && UPTFaintWidget::XpLineKey(0) == TEXT("Faint.XpNone"));
	TestTrue(TEXT("...and counts whole seconds down to 1"), UPTFaintWidget::SecondsShown(3.f) == 3 && UPTFaintWidget::SecondsShown(2.1f) == 3 && UPTFaintWidget::SecondsShown(0.2f) == 1
		&& UPTFaintWidget::SecondsShown(-0.3f) == 1);
	TestEqual(TEXT("A creature's experience pays an upgrade point each time it crosses the step"), MovePointsEarned(1400, 1600, 1500), 1);
	TestEqual(TEXT("...none inside a step"), MovePointsEarned(100, 1400, 1500), 0);
	TestEqual(TEXT("...and two when it crosses two"), MovePointsEarned(1000, 4000, 1500), 2);
	TestEqual(TEXT("Half way into a level"), Fraction(50, 100), 0.5f);
	TestEqual(TEXT("The last level is a full bar"), Fraction(0, 0), 1.f);

	// The project's own curve (trainer_xp.csv).
	const UPTProgressionSettings* Settings = GetDefault<UPTProgressionSettings>();
	const UCurveTable* Curve = Settings->GetTrainerXpCurve();
	if (!TestNotNull(TEXT("The experience curve exists (run Tools/unreal/m8_xp_data.py)"), Curve))
	{
		return false;
	}
	TestEqual(TEXT("The trainer's last level is 999"), Settings->MaxTrainerLevel, 999);
	int64 Previous = 0;
	bool bRising = true;
	for (int32 Level = 1; Level < Settings->MaxTrainerLevel; ++Level)
	{
		const int64 Need = XpToNext(Curve, Level, Settings->MaxTrainerLevel);
		bRising &= Need > 0 && Need >= Previous;
		Previous = Need;
	}
	TestTrue(TEXT("Every level asks for experience, and never less than the one before"), bRising);
	TestTrue(TEXT("The last level asks for none"), XpToNext(Curve, Settings->MaxTrainerLevel, Settings->MaxTrainerLevel) == 0);
	TestTrue(TEXT("The first level is a few defeats away, not one and not a hundred"),
		XpToNext(Curve, 1, 99) >= 2 * KillXp(900.f, Settings->KillXpPerMaxHealth) && XpToNext(Curve, 1, 99) <= 20 * KillXp(900.f, Settings->KillXpPerMaxHealth));

	// It is saved with the character; a save from before experience existed starts at 0.
	FPTCharacterSnapshot Snapshot;
	Snapshot.TrainerLevel = 14;
	Snapshot.TrainerXp = 6240;
	TestTrue(TEXT("The save carries the trainer's experience"), PTCharacterSnapshot::ToSaveJson(Snapshot).Contains(TEXT("\"trainer_xp\":6240")));
	FPTCharacterSnapshot Loaded;
	TestTrue(TEXT("...and it comes back"), PTCharacterSnapshot::FromLoadJson(TEXT("{\"id\":\"0f8fad5b-d9cb-469f-a165-70867728950e\",\"name\":\"X\",\"body\":0,\"appearance\":{},\"trainer_level\":14,")
		TEXT("\"trainer_xp\":6240,\"money\":0,\"region\":\"\",\"pos\":[0,0,0],\"dex\":[],\"flags\":{},\"version\":1,\"staff_role\":0,\"creatures\":[],\"items\":[]}"), Loaded)
		&& Loaded.TrainerXp == 6240 && Loaded.TrainerLevel == 14);
	FPTCreatureInstance Record;
	Record.Xp = 1234;
	TestTrue(TEXT("A creature keeps its own experience in its record"), Record.Xp == 1234);

	// What the pill writes.
	TestEqual(TEXT("62 percent"), UPTTrainerXpWidget::Percent(6240, 10000), 62);
	TestEqual(TEXT("Never 100 before the level is complete"), UPTTrainerXpWidget::Percent(9999, 10000), 99);
	TestEqual(TEXT("The last level is 100"), UPTTrainerXpWidget::Percent(0, 0), 100);
	const FString Line = UPTTrainerXpWidget::FormatXp(6240, 10000).ToString();
	TestTrue(TEXT("The pill shows the experience, what the level asks and the percent"), Line.Contains(TEXT("62")) && Line.Contains(TEXT("XP")) && !Line.Contains(TEXT("{")));
	TestFalse(TEXT("The last level has its own text"), UPTTrainerXpWidget::FormatXp(0, 0).ToString().Contains(TEXT("XP")));
	return true;
}

#endif
