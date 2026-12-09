// Copyright TamerOnline. All Rights Reserved.

#include "Status/PTStatusChips.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTStatusChipsTest, "PT.UI.Status.Chips",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTStatusChipsTest::RunTest(const FString& Parameters)
{
	const TArray<FPTStatusChip> Chips = PTStatusChips::Definitions();
	const TArray<FGameplayTag> Expected = { PTTags::Status_Burn, PTTags::Status_Poison, PTTags::Status_Paralysis,
		PTTags::Status_Sleep, PTTags::Status_Freeze, PTTags::Status_Confusion };
	TestEqual(TEXT("There are six status chips"), Chips.Num(), Expected.Num());
	for (int32 Index = 0; Index < Chips.Num() && Expected.IsValidIndex(Index); ++Index)
	{
		TestTrue(*FString::Printf(TEXT("Chip %d has the fixed status order"), Index), Chips[Index].Tag == Expected[Index]);
		TestFalse(*FString::Printf(TEXT("Chip %d has a localized code"), Index), Chips[Index].Code.ToString().Contains(TEXT("MISSING")));
		TestTrue(*FString::Printf(TEXT("Chip %d has a two or three letter code"), Index), Chips[Index].Code.ToString().Len() >= 2 && Chips[Index].Code.ToString().Len() <= 3);
	}
	UAbilitySystemComponent* Body = NewObject<UAbilitySystemComponent>();
	Body->AddLooseGameplayTag(PTTags::Status_Confusion);
	Body->AddLooseGameplayTag(PTTags::Status_Burn);
	const TArray<FPTStatusChip> Owned = PTStatusChips::List(*Body);
	TestTrue(TEXT("Owned tags are listed in fixed order, not insertion order"), Owned.Num() == 2
		&& Owned[0].Tag == PTTags::Status_Burn && Owned[1].Tag == PTTags::Status_Confusion);
	TestEqual(TEXT("A fraction rounds up"), PTStatusChips::WholeSeconds(2.1f), 3);
	TestEqual(TEXT("A status never says zero"), PTStatusChips::WholeSeconds(0.f), 1);
	TestTrue(TEXT("The time is whole seconds with its suffix"), PTStatusChips::SecondsText(2).ToString().Contains(TEXT("2"))
		&& PTStatusChips::SecondsText(2).ToString().Contains(TEXT("s")) && !PTStatusChips::SecondsText(2).ToString().Contains(TEXT("0")));
	FPTStatusChip Known = Chips[0];
	Known.SecondsLeft = 1;
	TestTrue(TEXT("A known time follows the code"), PTStatusChips::ChipText(Known).ToString().Contains(Known.Code.ToString())
		&& PTStatusChips::ChipText(Known).ToString().Contains(TEXT("1")));
	TestEqual(TEXT("An unknown time leaves only the icon code"), PTStatusChips::ChipText(Chips[0]).ToString(), Chips[0].Code.ToString());
	return true;
}

#endif
