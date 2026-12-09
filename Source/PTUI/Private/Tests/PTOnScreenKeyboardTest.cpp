// Copyright TamerOnline. All Rights Reserved.

#include "Common/PTOnScreenKeyboard.h"
#include "Misc/AutomationTest.h"
#include "PTUI.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTOnScreenKeyboardTest, "PT.UI.Keyboard.Layout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTOnScreenKeyboardTest::RunTest(const FString& Parameters)
{
	using K = UPTOnScreenKeyboard;
	int32 Letters = 0;
	bool bErase = false;
	bool bSpace = false;
	for (const TArray<FString>& Row : K::Layout())
	{
		TestTrue(TEXT("A row fits the ten columns"), Row.Num() <= 10);
		for (const FString& Key : Row)
		{
			Letters += Key.Len() == 1 && FChar::IsAlpha(Key[0]) ? 1 : 0;
			bErase |= Key == TEXT("");
			bSpace |= Key == TEXT(" ");
		}
	}
	TestEqual(TEXT("Every letter has a key"), Letters, 26);
	TestTrue(TEXT("Erase and the space bar are there"), bErase && bSpace);
	TestEqual(TEXT("A letter in capitals"), K::KeyChar(TEXT("A"), true), TCHAR('A'));
	TestEqual(TEXT("A letter in small letters"), K::KeyChar(TEXT("A"), false), TCHAR('a'));
	TestEqual(TEXT("Erase types nothing"), K::KeyChar(TEXT(""), true), TCHAR(0));

	TestTrue(TEXT("A wide picture fits the box by its width"), PTUIStyle::FitInBox(200.f, 100.f, 190.f).Equals(FVector2D(190.f, 95.f), 0.01));
	TestTrue(TEXT("A tall picture fits the box by its height"), PTUIStyle::FitInBox(50.f, 100.f, 58.f).Equals(FVector2D(29.f, 58.f), 0.01));
	return true;
}

#endif
