// Copyright TamerOnline. All Rights Reserved.

#include "Economy/PTMarketWidget.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMarketWidgetTest, "PT.UI.Market",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTMarketWidgetTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("A price goes up by its step"), UPTMarketWidget::StepPrice(500, UPTMarketWidget::PriceStep, 999999999), 600LL);
	TestEqual(TEXT("Never below 1"), UPTMarketWidget::StepPrice(50, -UPTMarketWidget::PriceStepBig, 999999999), 1LL);
	TestEqual(TEXT("Never above the Market's limit"), UPTMarketWidget::StepPrice(999999500, UPTMarketWidget::PriceStepBig, 999999999), 999999999LL);
	// The same rounding as the server's fee (floor): 5 % of 1,999 is 99.
	TestEqual(TEXT("What the seller keeps"), UPTMarketWidget::SellerGets(1999, 5), 1900LL);
	TestEqual(TEXT("No fee"), UPTMarketWidget::SellerGets(1000, 0), 1000LL);
	return true;
}

#endif
