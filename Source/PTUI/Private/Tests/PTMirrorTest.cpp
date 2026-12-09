// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTMirrorWidget.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Interaction/PTMirrorActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMirrorTest, "PT.UI.Mirror.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTMirrorTest::RunTest(const FString& Parameters)
{
	FPTAppearance Current;
	Current.BodyId = 3;
	FPTAppearance Requested = Current;
	Requested.Dye[1] = 4;
	TestEqual(TEXT("Near, the same body: the mirror takes it"), PTMirror::Check(true, Current, Requested), EPTMirrorCheck::Ok);
	TestEqual(TEXT("Away from the mirror: refused"), PTMirror::Check(false, Current, Requested), EPTMirrorCheck::NotNear);
	Requested.BodyId = 4;
	TestEqual(TEXT("A mirror never changes the body"), PTMirror::Check(true, Current, Requested), EPTMirrorCheck::BodyChanged);

	// The hair line turns through the styles and wraps.
	FPTMirrorRow Hair;
	Hair.Kind = UPTMirrorWidget::HairRow;
	Hair.Choices = { 4, 5, 6 };
	FPTAppearance Look = Current;
	Look.Parts[static_cast<int32>(EPTBodyPart::Hair)] = 6;
	const UPTAppearanceCatalog* NoOutfits = GetDefault<UPTAppearanceCatalog>();
	TestEqual(TEXT("The hair line knows the style worn"), UPTMirrorWidget::CurrentChoice(Look, Hair, *NoOutfits), 2);
	const FPTAppearance Next = UPTMirrorWidget::Turn(Look, Hair, 1, *NoOutfits);
	TestEqual(TEXT("After the last style comes the first"), static_cast<int32>(Next.Parts[static_cast<int32>(EPTBodyPart::Hair)]), 4);
	const FPTAppearance Back = UPTMirrorWidget::Turn(Next, Hair, -1, *NoOutfits);
	TestEqual(TEXT("Back again"), static_cast<int32>(Back.Parts[static_cast<int32>(EPTBodyPart::Hair)]), 6);
	return true;
}

#endif
