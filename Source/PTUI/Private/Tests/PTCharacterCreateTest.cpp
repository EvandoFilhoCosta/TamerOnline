// Copyright TamerOnline. All Rights Reserved.

#include "Online/PTCharacterCreateWidget.h"
#include "PTOnlineTypes.h"
#include "PTUI.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** The creation screen (ui.md 1.4): what it says about a name, how its lists wrap, and that its data has texts. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCharacterCreateScreenTest, "PT.UI.Login.CharacterCreate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTCharacterCreateScreenTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("A good name"), UPTCharacterCreateWidget::NameMessageKey(TEXT("Brasa Rubra")), FString(TEXT("Create.Name.Ok")));
	TestEqual(TEXT("Too short"), UPTCharacterCreateWidget::NameMessageKey(TEXT("Al")), FString(TEXT("Create.Name.Short")));
	TestEqual(TEXT("Too long"), UPTCharacterCreateWidget::NameMessageKey(TEXT("Abcdefghijklmnopq")), FString(TEXT("Create.Name.Long")));
	TestEqual(TEXT("A number"), UPTCharacterCreateWidget::NameMessageKey(TEXT("Leo1")), FString(TEXT("Create.Name.Bad")));

	TestEqual(TEXT("A list wraps forward"), UPTCharacterCreateWidget::Step(2, 1, 3), 0);
	TestEqual(TEXT("...and back"), UPTCharacterCreateWidget::Step(0, -1, 3), 2);
	TestEqual(TEXT("An unknown position starts at the first"), UPTCharacterCreateWidget::Step(INDEX_NONE, 1, 3), 0);
	TestEqual(TEXT("An empty list has no step"), UPTCharacterCreateWidget::Step(0, 1, 0), 0);

	const UPTCharacterCreateSettings* Settings = GetDefault<UPTCharacterCreateSettings>();
	TestTrue(TEXT("\"Random\" has names to offer"), Settings->RandomNames.Num() >= 8);
	for (const FString& Name : Settings->RandomNames)
	{
		TestTrue(*FString::Printf(TEXT("The offered name \"%s\" is a name the game accepts"), *Name), PTOnline::CheckCharacterName(Name) == EPTNameCheck::Ok);
	}
	for (const TCHAR* Key : { TEXT("Create.Title"), TEXT("Create.Name"), TEXT("Create.Roll"), TEXT("Create.Name.Ok"), TEXT("Create.Name.Short"), TEXT("Create.Name.Long"),
		TEXT("Create.Name.Bad"), TEXT("Create.Body"), TEXT("Create.Skin"), TEXT("Create.Hair"), TEXT("Create.HairColor"), TEXT("Create.Slot.Hair"), TEXT("Create.Slot.Hat"),
		TEXT("Create.Slot.Top"), TEXT("Create.Slot.Bottom"), TEXT("Create.Slot.Shoes"), TEXT("Create.Slot.Accessory"), TEXT("Create.SlotColor"), TEXT("Create.None"),
		TEXT("Create.Back"), TEXT("Create.Confirm") })
	{
		const FText Text = FText::FromStringTable(PTUIStringTables::UI, Key);
		TestFalse(*FString::Printf(TEXT("%s has a text"), Key), Text.IsEmpty() || Text.ToString().Contains(TEXT("MISSING")));
	}
	return true;
}

#endif
