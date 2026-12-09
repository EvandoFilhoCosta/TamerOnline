// Copyright TamerOnline. All Rights Reserved.

#include "Hud/PTNumberTexts.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNumberTextsTest, "PT.UI.Numbers.Texts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTNumberTextsTest::RunTest(const FString& Parameters)
{
	const FText Potion = FText::AsCultureInvariant(TEXT("Potion"));
	const FString Xp = PTNumberTexts::Experience(380).ToString();
	const FString Item = PTNumberTexts::Item(2, Potion).ToString();
	const FString More = PTNumberTexts::More(4).ToString();
	TestTrue(TEXT("Experience has a plus, its amount and XP"), Xp.StartsWith(TEXT("+")) && Xp.Contains(TEXT("380")) && Xp.Contains(TEXT("XP")));
	TestTrue(TEXT("An item has a plus, its count and localized name"), Item.StartsWith(TEXT("+")) && Item.Contains(TEXT("2")) && Item.Contains(Potion.ToString()));
	TestTrue(TEXT("Additional item kinds have a short count"), More.StartsWith(TEXT("+")) && More.Contains(TEXT("4")) && !More.Contains(TEXT("{")));
	return true;
}

#endif
