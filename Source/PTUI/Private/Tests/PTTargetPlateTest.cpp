// Copyright TamerOnline. All Rights Reserved.

#include "Targeting/PTTargetPlateWidget.h"
#include "Characters/PTCreatureCharacter.h"
#include "Characters/PTTrainerCharacter.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTargetPlateTest, "PT.UI.Targeting.Plate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTTargetPlateTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Selected name has the localized target suffix"),
		UPTTargetPlateWidget::FormatName(FText::AsCultureInvariant(TEXT("Test creature"))).ToString(), FString(TEXT("Test creature · target")));
	APTCreatureCharacter* First = GetMutableDefault<APTCreatureCharacter>();
	TestEqual(TEXT("The plate belongs to the selected creature"), UPTTargetPlateWidget::PickCreature(First), First);
	TestNull(TEXT("Clearing selection removes the plate"), UPTTargetPlateWidget::PickCreature(nullptr));
	TestNull(TEXT("Selecting a trainer has no creature plate"), UPTTargetPlateWidget::PickCreature(GetMutableDefault<APTTrainerCharacter>()));
	return true;
}

#endif
