// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTInteractionWidget.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTInteractionPromptFormatTest, "PT.UI.Interaction.PromptFormat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTInteractionPromptFormatTest::RunTest(const FString& Parameters)
{
	const FText Read = FText::AsCultureInvariant(TEXT("Read"));
	TestEqual(TEXT("Keyboard prompt"), UPTInteractionWidget::FormatPrompt(false, UPTInteractionWidget::GetKeyLabel(EKeys::E), Read).ToString(), FString(TEXT("[E] Read")));
	TestEqual(TEXT("Gamepad prompt uses the short String Table label"),
		UPTInteractionWidget::FormatPrompt(false, UPTInteractionWidget::GetKeyLabel(EKeys::Gamepad_DPad_Down), Read).ToString(), FString(TEXT("[D-pad Down] Read")));
	// Where the pill sits (ui.md 2.3): beside the thing, on the screen.
	using W = UPTInteractionWidget;
	const FVector2D Screen(1600.0, 900.0);
	const FVector2D Size(120.0, 28.0);
	const FVector2D Right = W::PromptPosition(FVector2D(600.0, 400.0), Size, Screen);
	TestTrue(TEXT("To the right of the thing, about its height"), Right.X > 600.0 && Right.X < 700.0 && FMath::Abs(Right.Y - 400.0) < 40.0);
	const FVector2D Left = W::PromptPosition(FVector2D(1560.0, 400.0), Size, Screen);
	TestTrue(TEXT("At the right edge it goes to the other side"), Left.X + Size.X < 1560.0);
	const FVector2D Corner = W::PromptPosition(FVector2D(-50.0, -50.0), Size, Screen);
	TestTrue(TEXT("Never outside the screen"), Corner.X >= 0.0 && Corner.Y >= 0.0);
	const FVector2D Bottom = W::PromptPosition(FVector2D(800.0, 2000.0), Size, Screen);
	TestTrue(TEXT("...at the bottom either"), Bottom.Y + Size.Y <= 900.0);
	TestEqual(TEXT("Touch prompt has no key"), UPTInteractionWidget::FormatPrompt(true, FText::GetEmpty(), Read).ToString(), FString(TEXT("Tap: Read")));
	return true;
}

#endif
