// Copyright TamerOnline. All Rights Reserved.

#include "Touch/PTVirtualJoystick.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTVirtualJoystickAxisTest, "PT.UI.VirtualJoystick.Axis",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTVirtualJoystickAxisTest::RunTest(const FString& Parameters)
{
	constexpr float Radius = 100.f;
	constexpr float DeadZone = 0.2f;
	constexpr double Tolerance = 1.e-4;

	TestTrue(TEXT("Inside the dead zone reads zero"), UPTVirtualJoystick::ComputeAxis(FVector2D(10.f, -10.f), Radius, DeadZone).IsZero());

	// Screen Y points down: dragging up is forward (+Y), dragging right is +X.
	TestTrue(TEXT("Up at the edge is full forward"), UPTVirtualJoystick::ComputeAxis(FVector2D(0.f, -Radius), Radius, DeadZone).Equals(FVector2D(0.f, 1.f), Tolerance));
	TestTrue(TEXT("Right at the edge is full right"), UPTVirtualJoystick::ComputeAxis(FVector2D(Radius, 0.f), Radius, DeadZone).Equals(FVector2D(1.f, 0.f), Tolerance));

	TestEqual(TEXT("Overshoot is clamped to length 1"), UPTVirtualJoystick::ComputeAxis(FVector2D(300.f, 300.f), Radius, DeadZone).Size(), 1.0, Tolerance);

	// Just past the dead zone the value starts near zero instead of jumping to 0.2.
	TestTrue(TEXT("Rescaled after the dead zone"), UPTVirtualJoystick::ComputeAxis(FVector2D(0.f, -21.f), Radius, DeadZone).Size() < 0.05f);
	TestEqual(TEXT("Halfway between dead zone and edge is 0.5"), UPTVirtualJoystick::ComputeAxis(FVector2D(0.f, -60.f), Radius, DeadZone).Size(), 0.5, Tolerance);

	TestTrue(TEXT("Zero radius is safe"), UPTVirtualJoystick::ComputeAxis(FVector2D(50.f, 50.f), 0.f, DeadZone).IsZero());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
