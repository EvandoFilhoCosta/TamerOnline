// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTDexScanWidget.h"
#include "Interaction/PTNpcBarkWidget.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDexScanTest, "PT.UI.DexScan.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTDexScanTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("The strongest stat fills its bar"), UPTDexScanWidget::StatFill(80.f, 80.f), 1.f);
	TestEqual(TEXT("Half the strongest fills half"), UPTDexScanWidget::StatFill(40.f, 80.f), 0.5f);
	// Night item 35: how rare a species reads, by its catch rate.
	TestEqual(TEXT("Easy to catch: common"), UPTDexScanWidget::RarityKey(0.6f), FString(TEXT("DexScan.Rarity.Common")));
	TestEqual(TEXT("A middle rate: uncommon"), UPTDexScanWidget::RarityKey(0.3f), FString(TEXT("DexScan.Rarity.Uncommon")));
	TestEqual(TEXT("Hard: rare"), UPTDexScanWidget::RarityKey(0.1f), FString(TEXT("DexScan.Rarity.Rare")));
	TestEqual(TEXT("Nothing to compare fills nothing"), UPTDexScanWidget::StatFill(40.f, 0.f), 0.f);
	TestFalse(TEXT("A chance shows as a whole percent"), UPTDexScanWidget::PercentText(0.384f).IsEmpty());
	TestTrue(TEXT("Close and never spoke: it speaks"), UPTNpcBarkWidget::ShouldSpeak(200.f, 450.f, 10.0, 0.0, 30.f));
	TestFalse(TEXT("Too far: it says nothing"), UPTNpcBarkWidget::ShouldSpeak(600.f, 450.f, 10.0, 0.0, 30.f));
	TestFalse(TEXT("It spoke a moment ago: it waits"), UPTNpcBarkWidget::ShouldSpeak(200.f, 450.f, 20.0, 10.0, 30.f));
	TestTrue(TEXT("After the wait it speaks again"), UPTNpcBarkWidget::ShouldSpeak(200.f, 450.f, 50.0, 10.0, 30.f));
	return true;
}

#endif
