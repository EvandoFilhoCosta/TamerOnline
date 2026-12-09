// Copyright TamerOnline. All Rights Reserved.

#include "Characters/PTCreatureCharacter.h"
#include "Characters/PTTrainerCharacter.h"
#include "Input/PTClickMoveMath.h"
#include "PTSelectable.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPointerIntentTest, "PT.Gameplay.Input.PointerIntent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPointerIntentTest::RunTest(const FString& Parameters)
{
	using PTClickMoveMath::DecidePointerIntent;

	TestTrue(TEXT("A selectable target is selected"), DecidePointerIntent(true, true, true) == EPTPointerIntent::Select);
	TestTrue(TEXT("Selecting works with click-to-move off"), DecidePointerIntent(true, true, false) == EPTPointerIntent::Select);
	TestTrue(TEXT("Ground with click-to-move on is a move"), DecidePointerIntent(true, false, true) == EPTPointerIntent::Move);
	TestTrue(TEXT("Ground with click-to-move off does nothing"), DecidePointerIntent(true, false, false) == EPTPointerIntent::None);
	TestTrue(TEXT("Nothing under the cursor does nothing"), DecidePointerIntent(false, false, true) == EPTPointerIntent::None);
	TestTrue(TEXT("An interactable is used"), DecidePointerIntent(true, false, true, true) == EPTPointerIntent::Interact);
	TestTrue(TEXT("Using wins over selecting"), DecidePointerIntent(true, true, true, true) == EPTPointerIntent::Interact);
	TestTrue(TEXT("Using works with click-to-move off"), DecidePointerIntent(true, false, false, true) == EPTPointerIntent::Interact);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPathWaypointsTest, "PT.Gameplay.Input.PathWaypoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPathWaypointsTest::RunTest(const FString& Parameters)
{
	using PTClickMoveMath::AdvanceWaypoint;
	constexpr float Radius = 40.f;

	const TArray<FVector> Path = { FVector(0, 0, 0), FVector(100, 0, 0), FVector(110, 20, 0), FVector(100, 300, 0) };

	TestEqual(TEXT("Far from the next waypoint: stay on it"), AdvanceWaypoint(Path, 1, FVector(0, 0, 0), Radius), 1);
	TestEqual(TEXT("Every waypoint already reached is skipped"), AdvanceWaypoint(Path, 1, FVector(105, 5, 0), Radius), 3);
	TestEqual(TEXT("Distance is 2D: a waypoint above or below still counts"), AdvanceWaypoint(Path, 2, FVector(110, 20, 300), Radius), 3);
	TestEqual(TEXT("At the last point the path is done"), AdvanceWaypoint(Path, 3, FVector(100, 295, 0), Radius), Path.Num());
	TestEqual(TEXT("An empty path is done"), AdvanceWaypoint(TArray<FVector>(), 0, FVector::ZeroVector, Radius), 0);
	TestEqual(TEXT("A negative index starts at 0"), AdvanceWaypoint(Path, -3, FVector(0, 0, 0), Radius), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveInputTowardTest, "PT.Gameplay.Input.MoveInputToward",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTMoveInputTowardTest::RunTest(const FString& Parameters)
{
	constexpr double Tolerance = 1.e-4;

	const FVector Dir = PTClickMoveMath::MoveInputToward(FVector(0, 0, 0), FVector(300, 400, 250));
	TestTrue(TEXT("Direction is flat and normalized"), Dir.Equals(FVector(0.6, 0.8, 0.0), Tolerance));
	TestTrue(TEXT("Zero when already at the target (height ignored)"),
		PTClickMoveMath::MoveInputToward(FVector(10, 10, 0), FVector(10, 10, 500)).IsZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureSelectableTest, "PT.Gameplay.Input.CreatureSelectable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTCreatureSelectableTest::RunTest(const FString& Parameters)
{
	// A click on a creature selects it; a click on a trainer is a move (players become selectable with party/duel UI).
	TestTrue(TEXT("Creatures are selectable"), APTCreatureCharacter::StaticClass()->ImplementsInterface(UPTSelectable::StaticClass()));
	TestFalse(TEXT("Trainers are not selectable (yet)"), APTTrainerCharacter::StaticClass()->ImplementsInterface(UPTSelectable::StaticClass()));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
