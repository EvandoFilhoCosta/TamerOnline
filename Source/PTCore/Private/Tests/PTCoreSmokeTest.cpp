// Copyright TamerOnline. All Rights Reserved.

#include "PTCore.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCoreSmokeTest, "PT.Core.Smoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTCoreSmokeTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("PTCore module is loaded"), FModuleManager::Get().IsModuleLoaded(TEXT("PTCore")));
	TestEqual(TEXT("Log category name"), LogPTCore.GetCategoryName(), FName(TEXT("LogPTCore")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
