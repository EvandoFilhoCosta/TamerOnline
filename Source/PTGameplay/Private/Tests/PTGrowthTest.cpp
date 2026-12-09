// Copyright TamerOnline. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Creatures/PTGrowth.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTGrowthRulesTest, "PT.Gameplay.Growth.Rules", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTGrowthRulesTest::RunTest(const FString& Parameters)
{
	const UPTGrowthSettings* Settings = GetDefault<UPTGrowthSettings>();
	TestEqual(TEXT("Step 1 is in band 0"), PTGrowth::BandOf(1, Settings->StepsPerBand), 0);
	TestEqual(TEXT("Step 5 is in band 0"), PTGrowth::BandOf(5, Settings->StepsPerBand), 0);
	TestEqual(TEXT("Step 6 is in band 1"), PTGrowth::BandOf(6, Settings->StepsPerBand), 1);
	TestEqual(TEXT("Step 20 is in band 3"), PTGrowth::BandOf(20, Settings->StepsPerBand), 3);

	for (int32 Current = 0; Current < Settings->MaxSteps; ++Current)
	{
		const int32 Expected = 2 + Current % Settings->StepsPerBand;
		TestEqual(*FString::Printf(TEXT("Cost of step %d"), Current + 1), PTGrowth::CostOfNextStep(Current, *Settings), Expected);
	}
	TestEqual(TEXT("There is no cost after step 20"), PTGrowth::CostOfNextStep(Settings->MaxSteps, *Settings), 0);
	for (int32 Band = 0; Band < Settings->MaxSteps / Settings->StepsPerBand; ++Band)
	{
		int32 Total = 0;
		for (int32 InBand = 0; InBand < Settings->StepsPerBand; ++InBand)
		{
			Total += PTGrowth::CostOfNextStep(Band * Settings->StepsPerBand + InBand, *Settings);
		}
		TestEqual(*FString::Printf(TEXT("Band %d costs 20 cubes"), Band), Total, 20);
	}

	TestEqual(TEXT("Fire Basic cube id"), PTGrowth::CubeItemId(1, 0, Settings->FirstCubeItemId), 2010);
	TestEqual(TEXT("Fairy Mega cube id"), PTGrowth::CubeItemId(14, 3, Settings->FirstCubeItemId), 2143);
	int32 Element = 0;
	int32 Tier = 0;
	TestTrue(TEXT("2143 is a cube"), PTGrowth::CubeOfItem(2143, 2000, 15, 4, Element, Tier) && Element == 14 && Tier == 3);
	TestFalse(TEXT("A tier past Mega is no cube"), PTGrowth::CubeOfItem(2004, 2000, 15, 4, Element, Tier));
	TestFalse(TEXT("A potion is no cube"), PTGrowth::CubeOfItem(1, 2000, 15, 4, Element, Tier));
	TestEqual(TEXT("The Fire Basic cube's icon"), PTGrowth::CubeIconPath(2010, *Settings).GetAssetName(), FString(TEXT("T_PT_Cube_Fire_Basic")));
	TestTrue(TEXT("Every cube has its icon asset"), [&]()
	{
		for (int32 E = 0; E < Settings->ElementOrder.Num(); ++E)
		{
			for (int32 Each = 0; Each < Settings->TierNames.Num(); ++Each)
			{
				if (!FPackageName::DoesPackageExist(PTGrowth::CubeIconPath(PTGrowth::CubeItemId(E, Each, Settings->FirstCubeItemId), *Settings).GetLongPackageName()))
				{
					return false;
				}
			}
		}
		return Settings->TierNames.Num() == 4;
	}());
	TestEqual(TEXT("Step 0 has no stat bonus"), PTGrowth::StatMultiplier(0, Settings->StatBonusPerStep), 1.f);
	TestEqual(TEXT("Step 10 has a 20 percent stat bonus"), PTGrowth::StatMultiplier(10, Settings->StatBonusPerStep), 1.2f);
	TestEqual(TEXT("Step 20 has a 40 percent stat bonus"), PTGrowth::StatMultiplier(20, Settings->StatBonusPerStep), 1.4f);

	TestEqual(TEXT("A valid affordable step is allowed"), PTGrowth::Check(true, 0, Settings->MaxSteps, 2, 2), EPTGrowthCheck::Ok);
	TestEqual(TEXT("Another player's creature is refused"), PTGrowth::Check(false, 0, Settings->MaxSteps, 2, 2), EPTGrowthCheck::NotYours);
	TestEqual(TEXT("The maximum is refused"), PTGrowth::Check(true, Settings->MaxSteps, Settings->MaxSteps, 99, 0), EPTGrowthCheck::AtMaximum);
	TestEqual(TEXT("Missing cubes are refused"), PTGrowth::Check(true, 0, Settings->MaxSteps, 1, 2), EPTGrowthCheck::NotEnoughCubes);

	TestFalse(TEXT("Step 4 cannot evolve into stage 2"), PTGrowth::CanEvolve(4, 2, Settings->EvolveSteps, true));
	TestTrue(TEXT("Step 5 can evolve into stage 2"), PTGrowth::CanEvolve(5, 2, Settings->EvolveSteps, true));
	TestFalse(TEXT("Step 9 cannot evolve into stage 3"), PTGrowth::CanEvolve(9, 3, Settings->EvolveSteps, true));
	TestTrue(TEXT("Step 10 can evolve into stage 3"), PTGrowth::CanEvolve(10, 3, Settings->EvolveSteps, true));
	TestTrue(TEXT("Growth does not gate evolution when disabled"), PTGrowth::CanEvolve(0, 3, Settings->EvolveSteps, false));

	TestEqual(TEXT("There are 15 cube elements"), Settings->ElementOrder.Num(), 15);
	TestEqual(TEXT("There is one cube cost for each step in a band"), Settings->CubesPerStep.Num(), Settings->StepsPerBand);
	bool bAscendingEvolution = !Settings->EvolveSteps.IsEmpty();
	int32 Previous = 0;
	for (const int32 Step : Settings->EvolveSteps)
	{
		bAscendingEvolution &= Step > Previous && Step <= Settings->MaxSteps;
		Previous = Step;
	}
	TestTrue(TEXT("Evolution steps ascend and do not exceed the maximum"), bAscendingEvolution);
	// Growth opens moves: the first learned move at the first unlock step, none beyond the list.
	const TArray<int32> Unlocks = {2, 5, 8};
	TestFalse(TEXT("Step 1 opens no move"), PTGrowth::UnlocksMove(1, 0, Unlocks));
	TestTrue(TEXT("Step 2 opens the first"), PTGrowth::UnlocksMove(2, 0, Unlocks));
	TestFalse(TEXT("...not the second"), PTGrowth::UnlocksMove(2, 1, Unlocks));
	TestTrue(TEXT("Step 8 opens the third"), PTGrowth::UnlocksMove(8, 2, Unlocks));
	TestFalse(TEXT("A move beyond the list is never opened by growth"), PTGrowth::UnlocksMove(20, 3, Unlocks));
	TestEqual(TEXT("The project opens six moves by growth (ADR-033)"), GetDefault<UPTGrowthSettings>()->MoveUnlockSteps.Num(), 6);
	return true;
}

#endif
