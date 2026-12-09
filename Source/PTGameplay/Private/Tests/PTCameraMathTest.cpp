// Copyright TamerOnline. All Rights Reserved.

#include "Camera/PTCameraMath.h"
#include "Combat/PTHitShake.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCameraMoveDirectionTest, "PT.Gameplay.Camera.MoveDirection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTCameraMoveDirectionTest::RunTest(const FString& Parameters)
{
	constexpr double Tolerance = 1.e-4;

	// "Up" on the stick walks away from the camera: along +X when the arm yaw is 0, along +Y when it is 90.
	TestTrue(TEXT("Forward at yaw 0 is +X"), PTCameraMath::MoveDirectionFromYaw(0.f, FVector2D(0.f, 1.f)).Equals(FVector(1.f, 0.f, 0.f), Tolerance));
	TestTrue(TEXT("Forward at yaw 90 is +Y"), PTCameraMath::MoveDirectionFromYaw(90.f, FVector2D(0.f, 1.f)).Equals(FVector(0.f, 1.f, 0.f), Tolerance));
	TestTrue(TEXT("Right at yaw 0 is +Y"), PTCameraMath::MoveDirectionFromYaw(0.f, FVector2D(1.f, 0.f)).Equals(FVector(0.f, 1.f, 0.f), Tolerance));

	// Analog input keeps its magnitude, and the direction never leaves the ground plane.
	const FVector Half = PTCameraMath::MoveDirectionFromYaw(33.f, FVector2D(0.f, 0.5f));
	TestEqual(TEXT("Half stick keeps half length"), Half.Size(), 0.5, Tolerance);
	TestEqual(TEXT("Direction is flat"), Half.Z, 0.0, Tolerance);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCameraZoomClampTest, "PT.Gameplay.Camera.ZoomClamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTCameraZoomClampTest::RunTest(const FString& Parameters)
{
	constexpr float Min = 1300.f;
	constexpr float Max = 1900.f;
	constexpr float Step = 100.f;

	TestEqual(TEXT("One notch in shortens the arm"), PTCameraMath::ClampZoom(1600.f, 1.f, Step, Min, Max), 1500.f);
	TestEqual(TEXT("One notch out lengthens the arm"), PTCameraMath::ClampZoom(1600.f, -1.f, Step, Min, Max), 1700.f);
	TestEqual(TEXT("Zooming in past the limit stops at the minimum"), PTCameraMath::ClampZoom(1350.f, 5.f, Step, Min, Max), Min);
	TestEqual(TEXT("Zooming out past the limit stops at the maximum"), PTCameraMath::ClampZoom(1850.f, -5.f, Step, Min, Max), Max);
	return true;
}

/** Vol. 2 ch. 7.3: the hit shake stays on the screen plane, never passes its amplitude and dies out. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTHitShakeOffsetTest, "PT.Gameplay.Camera.HitShake",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTHitShakeOffsetTest::RunTest(const FString& Parameters)
{
	const float Duration = 0.2f;
	const float Amplitude = 5.f;
	const float Frequency = 20.f;
	TestTrue(TEXT("Nothing before it starts"), PTHitShake::ComputeOffset(0.f, Duration, Amplitude, Frequency).IsZero());
	TestTrue(TEXT("Nothing when it ends"), PTHitShake::ComputeOffset(Duration, Duration, Amplitude, Frequency).IsZero());
	TestTrue(TEXT("Nothing after it"), PTHitShake::ComputeOffset(1.f, Duration, Amplitude, Frequency).IsZero());
	TestTrue(TEXT("A zero duration never shakes"), PTHitShake::ComputeOffset(0.01f, 0.f, Amplitude, Frequency).IsZero());
	float Largest = 0.f;
	bool bOnScreenPlane = true;
	for (int32 Step = 1; Step < 100; ++Step)
	{
		const FVector Offset = PTHitShake::ComputeOffset(Duration * Step / 100.f, Duration, Amplitude, Frequency);
		Largest = FMath::Max(Largest, static_cast<float>(Offset.Size()));
		bOnScreenPlane &= FMath::IsNearlyZero(Offset.X);
	}
	TestTrue(TEXT("It moves, and never farther than the amplitude"), Largest > 1.f && Largest <= Amplitude + UE_KINDA_SMALL_NUMBER);
	TestTrue(TEXT("It never moves toward or away from the scene"), bOnScreenPlane);
	const float Early = static_cast<float>(PTHitShake::ComputeOffset(0.0125f, Duration, Amplitude, Frequency).Size());
	const float Late = static_cast<float>(PTHitShake::ComputeOffset(0.1625f, Duration, Amplitude, Frequency).Size());
	TestTrue(TEXT("The same point of the wave is smaller later"), Late < Early);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
