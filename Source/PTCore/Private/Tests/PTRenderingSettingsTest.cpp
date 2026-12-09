// Copyright TamerOnline. All Rights Reserved.

#include "PTRenderingSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"

// Desktop only, like the hook it tests: it writes r.AntiAliasingMethod, which must never be touched on mobile.
#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_DESKTOP

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTRenderingAntiAliasingTest, "PT.Core.Rendering.AntiAliasingPerQuality",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTRenderingAntiAliasingTest::RunTest(const FString& Parameters)
{
	const UPTRenderingSettings* Settings = GetDefault<UPTRenderingSettings>();

	// Table from DefaultGame.ini: Low = FXAA, Medium/High = TAA, Epic/Cine = TSR.
	EAntiAliasingMethod Method = AAM_None;
	TestTrue(TEXT("Low has an entry"), Settings->GetAntiAliasingMethodForQuality(0, Method));
	TestEqual(TEXT("Low uses FXAA"), static_cast<int32>(Method), static_cast<int32>(AAM_FXAA));
	TestTrue(TEXT("Medium has an entry"), Settings->GetAntiAliasingMethodForQuality(1, Method));
	TestEqual(TEXT("Medium uses TAA"), static_cast<int32>(Method), static_cast<int32>(AAM_TemporalAA));
	TestTrue(TEXT("Epic has an entry"), Settings->GetAntiAliasingMethodForQuality(3, Method));
	TestEqual(TEXT("Epic uses TSR"), static_cast<int32>(Method), static_cast<int32>(AAM_TSR));
	TestFalse(TEXT("Out-of-range level has no entry"), Settings->GetAntiAliasingMethodForQuality(99, Method));

	// Applying must actually change the cvar. If r.AntiAliasingMethod were set in Project Settings
	// (higher priority), this would fail: that is the regression this test guards against.
	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"));
	if (!TestNotNull(TEXT("r.AntiAliasingMethod exists"), CVar))
	{
		return false;
	}
	const int32 Original = CVar->GetInt();

	UPTRenderingSettings::ApplyAntiAliasingForQuality(0);
	TestEqual(TEXT("Applying Low sets FXAA"), CVar->GetInt(), static_cast<int32>(AAM_FXAA));
	UPTRenderingSettings::ApplyAntiAliasingForQuality(3);
	TestEqual(TEXT("Applying Epic sets TSR"), CVar->GetInt(), static_cast<int32>(AAM_TSR));

	CVar->Set(Original, ECVF_SetByGameSetting);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && PLATFORM_DESKTOP
