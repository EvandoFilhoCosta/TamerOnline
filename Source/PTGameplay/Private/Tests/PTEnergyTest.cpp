// Copyright TamerOnline. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Dungeons/PTDungeon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTEnergyTest, "PT.Gameplay.Dungeons.Energy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTEnergyTest::RunTest(const FString& Parameters)
{
	// The rule, with its own numbers: 100 at most, a point every 12 minutes.
	const int32 Max = 100;
	const int32 Step = 12;
	const int32 Now = 1000000;
	TestEqual(TEXT("A character that never spent any is full"), PTEnergy::Current(0, 0, Now, Max, Step), Max);
	int32 Stored = 0;
	int32 At = 0;
	TestTrue(TEXT("A run is paid from full"), PTEnergy::Spend(Stored, At, 25, Now, Max, Step));
	TestEqual(TEXT("75 left"), PTEnergy::Current(Stored, At, Now, Max, Step), 75);
	TestEqual(TEXT("Eleven minutes later: nothing back yet"), PTEnergy::Current(Stored, At, Now + 11, Max, Step), 75);
	TestEqual(TEXT("Twelve minutes later: one point"), PTEnergy::Current(Stored, At, Now + 12, Max, Step), 76);
	TestEqual(TEXT("It never passes the maximum"), PTEnergy::Current(Stored, At, Now + 100000, Max, Step), Max);
	// Spending again seven minutes into a point keeps those seven minutes.
	TestTrue(TEXT("A second run"), PTEnergy::Spend(Stored, At, 25, Now + 19, Max, Step));
	TestEqual(TEXT("76 less 25"), PTEnergy::Current(Stored, At, Now + 19, Max, Step), 51);
	TestEqual(TEXT("Five more minutes finish the point that was on its way"), PTEnergy::Current(Stored, At, Now + 24, Max, Step), 52);
	TestFalse(TEXT("Not enough is refused"), PTEnergy::Spend(Stored, At, 60, Now + 24, Max, Step));
	TestEqual(TEXT("...and nothing changed"), PTEnergy::Current(Stored, At, Now + 24, Max, Step), 52);
	TestFalse(TEXT("A negative cost is refused"), PTEnergy::Spend(Stored, At, -5, Now + 24, Max, Step));

	// The project's data (ADR-033): every difficulty of every dungeon costs something a full character can pay, and
	// a harder one never costs less.
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	TestTrue(TEXT("A character holds energy"), Settings->MaxEnergy > 0 && Settings->EnergyMinutesPerPoint > 0);
	for (const FPTDungeonDef& Dungeon : Settings->Dungeons)
	{
		int32 Last = 0;
		for (int32 Index = 0; Index < Dungeon.NumTiers(); ++Index)
		{
			FPTDungeonTier Tier;
			Dungeon.GetTier(Index, Tier);
			TestTrue(*FString::Printf(TEXT("%s difficulty %d can be paid by a full character"), *Dungeon.Id.ToString(), Index + 1), Tier.EnergyCost <= Settings->MaxEnergy);
			TestTrue(*FString::Printf(TEXT("%s difficulty %d costs no less than the one before"), *Dungeon.Id.ToString(), Index + 1), Tier.EnergyCost >= Last);
			Last = Tier.EnergyCost;
		}
	}
	return true;
}

#endif
