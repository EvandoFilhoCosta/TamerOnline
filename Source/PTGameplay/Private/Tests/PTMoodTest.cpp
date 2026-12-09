// Copyright TamerOnline. All Rights Reserved.

#include "World/PTBiomeMood.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** ADR-025 §10: a place's mood is numbers; walking into a place blends every one of them, and the nearest box wins. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoodRulesTest, "PT.Gameplay.World.Mood",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTMoodRulesTest::RunTest(const FString& Parameters)
{
	FPTMoodValues Forest;
	Forest.SunIntensity = 10.f;
	Forest.SunYaw = 170.f;
	Forest.Saturation = 1.2f;
	Forest.FogDensity = 0.f;
	Forest.SunColor = FLinearColor(1.f, 1.f, 1.f);
	FPTMoodValues Ghost;
	Ghost.SunIntensity = 2.f;
	Ghost.SunYaw = -170.f;
	Ghost.Saturation = 0.6f;
	Ghost.FogDensity = 0.04f;
	Ghost.SunColor = FLinearColor(0.f, 0.f, 1.f);

	const FPTMoodValues Half = PTMood::Lerp(Forest, Ghost, 0.5f);
	TestEqual(TEXT("Half way: the sun's strength"), Half.SunIntensity, 6.f, 0.0001f);
	TestEqual(TEXT("Half way: the saturation"), Half.Saturation, 0.9f, 0.0001f);
	TestEqual(TEXT("Half way: the fog"), Half.FogDensity, 0.02f, 0.0001f);
	TestEqual(TEXT("Half way: the sun's color"), Half.SunColor.R, 0.5f, 0.0001f);
	// 170 to -170 is 20 degrees through 180, not 340 the other way.
	TestTrue(TEXT("The sun turns the short way round"), FMath::Abs(FMath::FindDeltaAngleDegrees(Half.SunYaw, 180.f)) < 0.001f);
	TestEqual(TEXT("Alpha 0 is the old mood"), PTMood::Lerp(Forest, Ghost, 0.f).SunIntensity, 10.f);
	TestEqual(TEXT("Alpha above 1 stops at the new mood"), PTMood::Lerp(Forest, Ghost, 3.f).SunIntensity, 2.f);

	// Which box: the one the player is in with the highest priority.
	const auto Region = [](bool bInside, int32 Priority)
	{
		PTMood::FRegion Made;
		Made.bInside = bInside;
		Made.Priority = Priority;
		return Made;
	};
	TestEqual(TEXT("In no box: the map's own light"), PTMood::Pick({ Region(false, 0), Region(false, 10) }), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("Only in the whole-map box"), PTMood::Pick({ Region(true, 0), Region(false, 10) }), 0);
	TestEqual(TEXT("In a biome's box too: the biome wins"), PTMood::Pick({ Region(true, 0), Region(true, 10) }), 1);
	TestEqual(TEXT("Same priority: the first"), PTMood::Pick({ Region(true, 5), Region(true, 5) }), 0);
	TestEqual(TEXT("No boxes at all"), PTMood::Pick(TArray<PTMood::FRegion>()), static_cast<int32>(INDEX_NONE));
	return true;
}

#endif
