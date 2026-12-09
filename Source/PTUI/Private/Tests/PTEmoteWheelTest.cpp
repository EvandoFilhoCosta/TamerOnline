// Copyright TamerOnline. All Rights Reserved.

#include "Emote/PTEmoteWheelWidget.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** M2 S8: the direction of the stick or the mouse picks an entry; entry 0 is at the top, the others clockwise. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTEmoteWheelIndexTest, "PT.UI.EmoteWheel.IndexFromDirection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTEmoteWheelIndexTest::RunTest(const FString& Parameters)
{
	using PTEmoteWheel::IndexFromDirection;
	TestEqual(TEXT("Up: entry 0"), IndexFromDirection(FVector2D(0.f, 1.f), 4, 0.5f), 0);
	TestEqual(TEXT("Right: entry 1 of 4"), IndexFromDirection(FVector2D(1.f, 0.f), 4, 0.5f), 1);
	TestEqual(TEXT("Down: entry 2 of 4"), IndexFromDirection(FVector2D(0.f, -1.f), 4, 0.5f), 2);
	TestEqual(TEXT("Left: entry 3 of 4"), IndexFromDirection(FVector2D(-1.f, 0.f), 4, 0.5f), 3);
	TestEqual(TEXT("A little left of up still is entry 0"), IndexFromDirection(FVector2D(-0.3f, 1.f), 4, 0.5f), 0);
	TestEqual(TEXT("Inside the dead zone: nothing"), IndexFromDirection(FVector2D(0.2f, 0.2f), 4, 0.5f), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("No entries: nothing"), IndexFromDirection(FVector2D(0.f, 1.f), 0, 0.5f), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("One entry: any direction"), IndexFromDirection(FVector2D(0.f, -1.f), 1, 0.5f), 0);
	TestEqual(TEXT("Six entries, down-right"), IndexFromDirection(FVector2D(0.87f, -0.5f), 6, 0.5f), 2);
	return true;
}

#endif
