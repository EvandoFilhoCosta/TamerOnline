// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTDexWidget.h"
#include "Creatures/PTDexComponent.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "Combat/PTTypeChart.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** M4: the creature index panel's lines: by species number, with the name and what the player did with it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDexWidgetLinesTest, "PT.UI.Dex.Lines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTDexWidgetLinesTest::RunTest(const FString& Parameters)
{
	const auto Entry = [](int32 SpeciesId, bool bCaught, bool bShiny)
	{
		FPTDexEntry Result;
		Result.SpeciesId = static_cast<uint16>(SpeciesId);
		Result.bCaught = bCaught;
		Result.bCaughtShiny = bShiny;
		return Result;
	};
	const TArray<FPTDexEntry> Entries = { Entry(6, false, false), Entry(4, true, true), Entry(5, true, false), Entry(25, false, false) };
	const TArray<FText> Lines = UPTDexWidget::BuildLines(Entries, [](int32 SpeciesId)
	{
		return SpeciesId == 4 ? FText::FromString(TEXT("Creature004")) : SpeciesId == 5 ? FText::FromString(TEXT("Creature005"))
			: SpeciesId == 6 ? FText::FromString(TEXT("Creature006")) : FText::GetEmpty();
	});
	if (!TestEqual(TEXT("One line per species"), Lines.Num(), 4))
	{
		return false;
	}
	TestEqual(TEXT("By species number; a shiny caught says so"), Lines[0].ToString(), FString(TEXT("No. 004 Creature004: caught (shiny too)")));
	TestEqual(TEXT("Caught"), Lines[1].ToString(), FString(TEXT("No. 005 Creature005: caught")));
	TestEqual(TEXT("Only seen"), Lines[2].ToString(), FString(TEXT("No. 006 Creature006: seen")));
	TestEqual(TEXT("A name that is not loaded yet"), Lines[3].ToString(), FString(TEXT("No. 025 ?: seen")));
	// The full screen (ui.md 5.3).
	using W = UPTDexWidget;
	TestEqual(TEXT("A number has three digits"), W::NumberText(4), FString(TEXT("004")));
	TestEqual(TEXT("...also a big one"), W::NumberText(151), FString(TEXT("151")));
	TestTrue(TEXT("'All' shows everything"), W::PassesFilter(0, false, false));
	TestTrue(TEXT("'Seen' shows what was seen"), W::PassesFilter(1, true, false) && !W::PassesFilter(1, false, false));
	TestTrue(TEXT("'Caught' shows only what was caught"), W::PassesFilter(2, true, true) && !W::PassesFilter(2, true, false));
	const TArray<int32> Ids = { 1, 2, 3, 4, 5, 6, 25, 26, 133 };
	const auto Next = [](int32 Id) { return Id == 4 ? 5 : Id == 5 ? 6 : Id == 25 ? 26 : 0; };
	TestEqual(TEXT("The line of the middle form starts at the first"), W::EvolutionLine(5, Ids, Next), TArray<int32>({ 4, 5, 6 }));
	TestEqual(TEXT("...and of the last form too"), W::EvolutionLine(6, Ids, Next), TArray<int32>({ 4, 5, 6 }));
	TestEqual(TEXT("Two forms"), W::EvolutionLine(25, Ids, Next), TArray<int32>({ 25, 26 }));
	TestEqual(TEXT("A species that does not evolve is alone"), W::EvolutionLine(133, Ids, Next), TArray<int32>({ 133 }));
	TestEqual(TEXT("A loop in the data never hangs"), W::EvolutionLine(1, Ids, [](int32 Id) { return Id == 1 ? 2 : Id == 2 ? 1 : 0; }).Num(), 2);
	TestEqual(TEXT("Right goes to the next species"), W::MoveSelection(0, 0, 1, 44), 1);
	TestEqual(TEXT("...across the end of a row"), W::MoveSelection(7, 0, 1, 44), 8);
	TestEqual(TEXT("...and stops at the last"), W::MoveSelection(43, 0, 1, 44), 43);
	TestEqual(TEXT("Down is a row of eight"), W::MoveSelection(3, 1, 0, 44), 11);
	TestEqual(TEXT("...into the next page"), W::MoveSelection(35, 1, 0, 44), 43);
	TestEqual(TEXT("...and stays when there is no cell below"), W::MoveSelection(38, 1, 0, 44), 38);
	TestEqual(TEXT("Up from the first row stays"), W::MoveSelection(3, -1, 0, 44), 3);
	TestEqual(TEXT("A page is five rows of eight"), W::PageSize, 40);
	TestEqual(TEXT("A starting move shows its name"), W::MoveLine(FText::FromString(TEXT("Scratch")), 1, FText::FromString(TEXT("{0} (lv {1})"))).ToString(), FString(TEXT("Scratch")));
	TestEqual(TEXT("A later one shows its level"), W::MoveLine(FText::FromString(TEXT("Ember")), 8, FText::FromString(TEXT("{0} (lv {1})"))).ToString(), FString(TEXT("Ember (lv 8)")));
	TestEqual(TEXT("A growth move shows its step"), W::MoveUnlockLine(FText::FromString(TEXT("Ember")), 1, 3,
		FText::FromString(TEXT("{0} (lv {1})")), FText::FromString(TEXT("{0} (growth {1})")), FText::FromString(TEXT("{0} (lv {1} or growth {2})"))).ToString(), FString(TEXT("Ember (growth 3)")));
	TestEqual(TEXT("A move can show both unlock paths"), W::MoveUnlockLine(FText::FromString(TEXT("Flame")), 8, 3,
		FText::FromString(TEXT("{0} (lv {1})")), FText::FromString(TEXT("{0} (growth {1})")), FText::FromString(TEXT("{0} (lv {1} or growth {2})"))).ToString(), FString(TEXT("Flame (lv 8 or growth 3)")));
	TestEqual(TEXT("An evolution lists level, item and growth"), W::EvolutionNeedLine(16, FText::FromString(TEXT("Stone")), 5,
		FText::FromString(TEXT("lv {0}")), FText::FromString(TEXT("{0} lv {1}")), FText::FromString(TEXT("lv {0} growth {1}")),
		FText::FromString(TEXT("{0} lv {1} growth {2}"))).ToString(), FString(TEXT("Stone lv 16 growth 5")));
	TestEqual(TEXT("With no chart nothing is a weakness"), W::WeakTypes(FPTTypeChart(), FGameplayTagContainer(PTTags::Type_Fire), PTTags::GetAllTypeTags()).Num(), 0);
	TestEqual(TEXT("With no chart nothing is a resistance"), W::ResistTypes(FPTTypeChart(), FGameplayTagContainer(PTTags::Type_Fire), PTTags::GetAllTypeTags()).Num(), 0);
	TestEqual(TEXT("A caught species can be registered"), W::RegisterKey(true, false), FName(TEXT("Dex.Register.Go")));
	TestEqual(TEXT("Once registered the button says so"), W::RegisterKey(true, true), FName(TEXT("Dex.Register.Done")));
	TestEqual(TEXT("One only seen asks to be caught first (18/10)"), W::RegisterKey(false, false), FName(TEXT("Dex.Register.Uncaught")));
	// ADR-033: the reward grows with the evolution stage (80, 150, 300 at the time of writing: only the order is checked).
	const UPTDexSettings* DexSettings = GetDefault<UPTDexSettings>();
	TestEqual(TEXT("Three stages have a reward"), DexSettings->RegisterXpByStage.Num(), 3);
	TestTrue(TEXT("A base form pays"), DexSettings->GetRegisterXp(4) > 0);
	TestEqual(TEXT("Creature004 is a base form"), DexSettings->GetStage(4), 1);
	TestEqual(TEXT("Creature005 is a second form"), DexSettings->GetStage(5), 2);
	TestEqual(TEXT("Creature006 is a third form"), DexSettings->GetStage(6), 3);
	TestTrue(TEXT("Each stage pays more than the one before"), DexSettings->GetRegisterXp(4) < DexSettings->GetRegisterXp(5) && DexSettings->GetRegisterXp(5) < DexSettings->GetRegisterXp(6));
	TestEqual(TEXT("A stage beyond the list pays the last"), UPTDexSettings::PickRegisterXp({10, 20}, 5), static_cast<int64>(20));
	TestEqual(TEXT("No list pays nothing"), UPTDexSettings::PickRegisterXp({}, 1), static_cast<int64>(0));
	// Where a species lives: generated from the spawn data.
	const FText None = FText::FromString(TEXT("none"));
	TestEqual(TEXT("No place: the 'no record' line"), W::WhereLines({}, None).ToString(), FString(TEXT("none")));
	TestEqual(TEXT("Two places: two lines"), W::WhereLines({ FText::FromString(TEXT("A")), FText::FromString(TEXT("B")) }, None).ToString(), FString(TEXT("A\nB")));
	TestTrue(TEXT("The project says where species live"), DexSettings->Places.Num() >= 10);
	TestTrue(TEXT("Creature016 lives in more than one place"), DexSettings->FindPlaces(16).Num() >= 2);
	TestEqual(TEXT("Never more places than asked"), DexSettings->FindPlaces(16, 1).Num(), 1);
	TestEqual(TEXT("A species of no route has no place"), DexSettings->FindPlaces(9).Num(), 0); // Creature009: only from evolving
	const FStringTableConstPtr WorldTable = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::World);
	for (const FPTDexPlace& Place : DexSettings->Places)
	{
		TestTrue(*FString::Printf(TEXT("%s has a text"), *Place.PlaceKey), WorldTable.IsValid() && WorldTable->FindEntry(FTextKey(Place.PlaceKey)).IsValid());
		TestTrue(*FString::Printf(TEXT("Species %d is a species"), Place.SpeciesId), Place.SpeciesId > 0);
	}
	TestEqual(TEXT("An empty index has no lines"), UPTDexWidget::BuildLines(TArray<FPTDexEntry>(), [](int32) { return FText::GetEmpty(); }).Num(), 0);
	return true;
}

#endif
