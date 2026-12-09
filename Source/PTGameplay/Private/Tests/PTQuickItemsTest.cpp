// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTQuickItems.h"
#include "Framework/PTPersistence.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** The quick items a character chose (ui.md 2.1): which slots exist, what a slot uses, the next choice, the save. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTQuickItemsTest, "PT.Gameplay.Items.QuickItems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTQuickItemsTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Slots 1 to 3 are the character's; 0 is the ball, 4 does not exist"), PTQuickItems::IsValidSlot(1) && PTQuickItems::IsValidSlot(3)
		&& !PTQuickItems::IsValidSlot(0) && !PTQuickItems::IsValidSlot(4));
	TestEqual(TEXT("Nothing chosen: the project's default"), PTQuickItems::Resolve(0, 4), 4);
	TestEqual(TEXT("A choice wins over the default"), PTQuickItems::Resolve(2, 4), 2);

	const int32 Carried[] = { 4, 1, 4, 2 };
	TestEqual(TEXT("From \"not chosen\" the next is the lowest item carried"), PTQuickItems::Next(0, Carried), 1);
	TestEqual(TEXT("Then the next one, by id"), PTQuickItems::Next(1, Carried), 2);
	TestEqual(TEXT("A stack counts once"), PTQuickItems::Next(2, Carried), 4);
	TestEqual(TEXT("After the last it is \"not chosen\" again"), PTQuickItems::Next(4, Carried), 0);
	TestEqual(TEXT("A choice no longer carried starts over"), PTQuickItems::Next(9, Carried), 1);
	TestEqual(TEXT("Carrying nothing usable: only \"not chosen\""), PTQuickItems::Next(0, TConstArrayView<int32>()), 0);
	TestEqual(TEXT("...and a lost choice goes back to it"), PTQuickItems::Next(7, TConstArrayView<int32>()), 0);

	// Saved as counters of the character (inside the save's flags): written under its name, read back from a stored answer.
	FPTCharacterSnapshot Saved;
	Saved.Counters.Add(PTQuickItems::CounterName(2), 4);
	TestTrue(TEXT("The choice of slot 2 is written as \"Quick.2\""), PTCharacterSnapshot::ToSaveJson(Saved).Contains(TEXT("\"Quick.2\":4")));
	TestFalse(TEXT("A slot with no choice writes nothing"), PTCharacterSnapshot::ToSaveJson(Saved).Contains(TEXT("Quick.1")));
	const FString Stored = FString::Printf(TEXT("{\"id\":\"0f8fad5b-d9cb-469f-a165-70867728950e\",\"name\":\"Quick\",\"version\":3,\"format\":%d,\"flags\":{\"Quick.2\":4,\"starter\":true}}"),
		PTCharacterSnapshot::CurrentFormat);
	FPTCharacterSnapshot Loaded;
	TestTrue(TEXT("A stored character with a chosen quick item loads"), PTCharacterSnapshot::FromLoadJson(Stored, Loaded));
	const int32* Back = Loaded.Counters.Find(PTQuickItems::CounterName(2));
	TestTrue(TEXT("...and its choice comes back"), Back && *Back == 4);
	return true;
}

#endif
