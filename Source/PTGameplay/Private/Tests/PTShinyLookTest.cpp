// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureVisualComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTShinyLookTest, "PT.Gameplay.Creatures.ShinyLook",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTShinyLookTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("A normal creature uses neither shiny treatment"),
		PTCreatureVisuals::ChooseShinyLook(false, 3) == PTCreatureVisuals::EPTShinyLook::None);
	TestTrue(TEXT("A shiny species with authored materials uses its textures"),
		PTCreatureVisuals::ChooseShinyLook(true, 3) == PTCreatureVisuals::EPTShinyLook::Textures);
	TestTrue(TEXT("A shiny species without authored materials uses the tint"),
		PTCreatureVisuals::ChooseShinyLook(true, 0) == PTCreatureVisuals::EPTShinyLook::Tint);
	return true;
}
