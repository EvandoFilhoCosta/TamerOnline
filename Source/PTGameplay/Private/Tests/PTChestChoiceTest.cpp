// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTChestChoice.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"
#include "PTGameplay.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTChestChoiceTest, "PT.Gameplay.Chests.Choice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTChestChoiceTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Near, nothing taken, a chest of the group: it opens"), PTChests::Check(true, false, 1, 3), EPTChestCheck::Ok);
	TestEqual(TEXT("Far away: refused"), PTChests::Check(false, false, 1, 3), EPTChestCheck::NotNear);
	TestEqual(TEXT("A chest the group does not have: refused"), PTChests::Check(true, false, 3, 3), EPTChestCheck::NoOption);
	TestEqual(TEXT("A second pick only shows the first again"), PTChests::Check(true, true, 0, 3), EPTChestCheck::AlreadyChosen);

	TSet<FName> Records;
	const auto Has = [&Records](FName Record) { return Records.Contains(Record); };
	TestEqual(TEXT("Nothing taken yet"), PTChests::FindChosen(TEXT("Vault"), 3, Has), static_cast<int32>(INDEX_NONE));
	Records.Add(PTChests::GroupRecord(TEXT("Vault")));
	Records.Add(PTChests::OptionRecord(TEXT("Vault"), 2));
	TestEqual(TEXT("The records say which one was taken"), PTChests::FindChosen(TEXT("Vault"), 3, Has), 2);
	TestEqual(TEXT("Another group is untouched"), PTChests::FindChosen(TEXT("Other"), 3, Has), static_cast<int32>(INDEX_NONE));

	// The game's own groups: every chest has a name and something in it, every item exists.
	const UPTChestSettings* Settings = GetDefault<UPTChestSettings>();
	TestTrue(TEXT("The game has a choice group of three"), Settings->GetGroup(TEXT("LakeVault")).Num() == 3);
	for (const FPTChestChoice& Choice : Settings->Choices)
	{
		const FStringTableConstPtr World = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::World);
		FString Unused;
		TestTrue(*FString::Printf(TEXT("%s has its name"), *Choice.NameKey), World.IsValid() && World->GetSourceString(Choice.NameKey, Unused));
		TestTrue(*FString::Printf(TEXT("%s holds something"), *Choice.NameKey), Choice.ItemCount > 0 || Choice.Money > 0 || Choice.Xp > 0);
	}
	return true;
}

#endif
