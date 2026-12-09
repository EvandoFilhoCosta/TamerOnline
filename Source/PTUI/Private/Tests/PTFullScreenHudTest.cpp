// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTHudSettings.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTFullScreenHudTest, "PT.UI.Hud.FullScreenChat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTFullScreenHudTest::RunTest(const FString& Parameters)
{
	const UPTHudSettings* Settings = GetDefault<UPTHudSettings>();
	TestTrue(TEXT("The controller manages chat as a HUD widget"), Settings->ExtraWidgets.ContainsByPredicate([](const TSoftClassPtr<UUserWidget>& Class)
	{
		return Class.ToString() == TEXT("/Script/PTUI.PTChatWidget");
	}));
	TestFalse(TEXT("Chat cannot cover a full screen"), Settings->FullScreenPersistentWidgets.ContainsByPredicate([](const TSoftClassPtr<UUserWidget>& Class)
	{
		return Class.ToString() == TEXT("/Script/PTUI.PTChatWidget");
	}));
	return true;
}

#endif
