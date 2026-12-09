// Copyright TamerOnline. All Rights Reserved.

#include "Dungeons/PTDungeon.h"
#include "Framework/PTPlayerController.h"
#include "Interaction/PTDialogueData.h"
#include "PTGameplay.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTDungeonTest, "PT.Gameplay.Dungeons.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTDungeonTest::RunTest(const FString& Parameters)
{
	using namespace PTDungeon;
	FPTDungeonDef Dungeon;
	Dungeon.Id = TEXT("Some");
	Dungeon.Waves.AddDefaulted_GetRef().Species = { 13, 13 };

	// The request, as the server checks it.
	TestTrue(TEXT("A character with a creature goes in"), Check(&Dungeon, true, false) == EPTDungeonCheck::Ok);
	TestTrue(TEXT("No such dungeon"), Check(nullptr, true, false) == EPTDungeonCheck::UnknownDungeon);
	TestTrue(TEXT("Nobody able to fight"), Check(&Dungeon, false, false) == EPTDungeonCheck::NoCreature);
	TestTrue(TEXT("One run (or fight) at a time"), Check(&Dungeon, true, true) == EPTDungeonCheck::Busy);
	FPTDungeonDef Empty;
	Empty.Id = TEXT("Empty");
	TestTrue(TEXT("A dungeon with no wave is not one"), Check(&Empty, true, false) == EPTDungeonCheck::UnknownDungeon);

	// Where a wave appears: a ring around the middle.
	const FVector Middle(1000.0, 2000.0, 90.0);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FVector Point = SpawnPoint(Middle, Index, 5, 700.f, 37.f);
		TestEqual(*FString::Printf(TEXT("Creature %d stands on the ring"), Index), static_cast<float>(FVector::Dist2D(Point, Middle)), 700.f, 0.5f);
		TestEqual(*FString::Printf(TEXT("...at the room's height (%d)"), Index), Point.Z, Middle.Z);
	}
	TestTrue(TEXT("Two creatures of a wave never share a spot"), FVector::Dist2D(SpawnPoint(Middle, 0, 3, 700.f), SpawnPoint(Middle, 1, 3, 700.f)) > 600.0);
	TestEqual(TEXT("A wave of one stands at the start of the ring"), SpawnPoint(Middle, 0, 1, 700.f), Middle + FVector(700.0, 0.0, 0.0));

	// Losing.
	TestFalse(TEXT("Inside with a creature: the run goes on"), HasLost(true, 500.f, 4000.f));
	TestTrue(TEXT("Every creature fainted"), HasLost(false, 500.f, 4000.f));
	TestTrue(TEXT("Went away"), HasLost(true, 4001.f, 4000.f));

	// The project's list.
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	const FStringTableConstPtr World = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::World);
	const TArray<FString> Problems = Settings->Validate(
		[&World](const FString& Key) { return World.IsValid() && World->FindEntry(FTextKey(Key)).IsValid(); },
		[](int32 SpeciesId) { return SpeciesId > 0; }, // the catalogs are assets: here an id only has to be one
		[](int32 ItemId) { return ItemId > 0; });
	for (const FString& Problem : Problems)
	{
		AddError(Problem);
	}
	const FPTDungeonDef* Test = Settings->Find(TEXT("Test"));
	TestTrue(TEXT("There is a test dungeon with three waves and a prize"), Test && Test->Waves.Num() == 3 && Test->RewardXp > 0 && Test->RewardItemCount > 0);
	// The difficulties its entrance offers (the owner, 2026-10-13).
	TestEqual(TEXT("The test dungeon has four difficulties"), Test ? Test->NumTiers() : 0, 4);
	FPTDungeonTier Hard;
	TestTrue(TEXT("The third one is stronger and pays more than the first"), Test && Test->GetTier(2, Hard) && Hard.Level > Test->Tiers[0].Level && Hard.RewardXp > Test->Tiers[0].RewardXp);
	TestFalse(TEXT("There is no fifth"), Test && Test->GetTier(4, Hard));
	TestTrue(TEXT("A difficulty it does not have is refused"), Check(Test, true, false, 4) == EPTDungeonCheck::UnknownTier && Check(Test, true, false, -1) == EPTDungeonCheck::UnknownTier);
	TestTrue(TEXT("...and the last one it has is fine"), Check(Test, true, false, 3) == EPTDungeonCheck::Ok);
	FPTDungeonTier Only;
	TestTrue(TEXT("A dungeon that lists none has one difficulty: its own numbers"), Dungeon.NumTiers() == 1 && Dungeon.GetTier(0, Only) && Only.Level == Dungeon.Level && !Dungeon.GetTier(1, Only));
	if (Test)
	{
		const TArray<FText> Options = APTPlayerController::MakeDungeonOptions(*Test);
		TestEqual(TEXT("The window lists the four and 'not now'"), Options.Num(), 5);
		TestTrue(TEXT("...each with its level"), Options.Num() == 5 && Options[1].ToString().Contains(TEXT("10")));
	}
	TestTrue(TEXT("...whose last wave is one creature (the boss)"), Test && Test->Waves.Last().Species.Num() == 1);
	TestTrue(TEXT("A conversation may open a dungeon"), PTDialogue::KnownActions().Contains(FName(TEXT("Dungeon"))));

	// A broken list is caught.
	UPTDungeonSettings* Broken = NewObject<UPTDungeonSettings>();
	FPTDungeonDef Bad;
	Bad.Id = TEXT("Bad");
	Bad.Level = 0;
	Bad.RewardItemId = 999;
	Bad.RewardItemCount = 1;
	Broken->Dungeons.Add(Bad);
	Bad.Waves.AddDefaulted();
	Bad.Waves.AddDefaulted_GetRef().Species = { 5 };
	Broken->Dungeons.Add(Bad);
	const TArray<FString> Found = Broken->Validate([](const FString&) { return false; }, [](int32) { return false; }, [](int32) { return false; });
	const auto Has = [&Found](const TCHAR* Part) { return Found.ContainsByPredicate([Part](const FString& Line) { return Line.Contains(Part); }); };
	TestTrue(TEXT("An id used twice"), Has(TEXT("twice")));
	TestTrue(TEXT("A missing name"), Has(TEXT("no text")));
	TestTrue(TEXT("A level below 1"), Has(TEXT("level 0")));
	TestTrue(TEXT("No wave"), Has(TEXT("no wave")));
	TestTrue(TEXT("An empty wave"), Has(TEXT("wave 1 is empty")));
	TestTrue(TEXT("A species that does not exist"), Has(TEXT("species 5 does not exist")));
	TestTrue(TEXT("An item that does not exist"), Has(TEXT("item 999")));

	// What the player reads.
	FText Title;
	FText Body;
	APTPlayerController::MakeDungeonNotice(static_cast<uint8>(EPTDungeonNotice::Wave), TEXT("Test"), 1, 3, 0, 0, Title, Body);
	TestTrue(TEXT("A wave says which one it is"), Body.ToString().Contains(TEXT("1")) && Body.ToString().Contains(TEXT("3")));
	TestFalse(TEXT("...under the dungeon's name"), Title.IsEmpty());
	FText Last;
	APTPlayerController::MakeDungeonNotice(static_cast<uint8>(EPTDungeonNotice::Wave), TEXT("Test"), 3, 3, 0, 0, Title, Last);
	TestFalse(TEXT("The last wave reads differently"), Last.EqualTo(Body));
	APTPlayerController::MakeDungeonNotice(static_cast<uint8>(EPTDungeonNotice::Won), TEXT("Test"), 3, 3, 150, 2, Title, Body);
	TestTrue(TEXT("Clearing it says the experience"), Body.ToString().Contains(TEXT("150")));
	APTPlayerController::MakeDungeonNotice(static_cast<uint8>(EPTDungeonNotice::Lost), TEXT("Test"), 0, 3, 0, 0, Title, Body);
	TestFalse(TEXT("Losing has its text"), Body.IsEmpty());

	// Rooms in a row and the possessed boss (2026-10-14).
	TestEqual(TEXT("The first room is where the run starts"), PTDungeon::RoomMiddle(FVector(100.f, 0.f, 0.f), FVector(0.f, 2.f, 0.f), 0, 1400.f), FVector(100.f, 0.f, 0.f));
	TestEqual(TEXT("The third room is two spacings on along the way in"), PTDungeon::RoomMiddle(FVector::ZeroVector, FVector(0.f, 3.f, 0.f), 2, 1000.f), FVector(0.f, 2000.f, 0.f));
	TestTrue(TEXT("The first creature of the last wave is the boss"), PTDungeon::IsBoss(2, 3, 0));
	TestFalse(TEXT("Its companions are not"), PTDungeon::IsBoss(2, 3, 1));
	TestFalse(TEXT("No boss before the last wave"), PTDungeon::IsBoss(1, 3, 0));
	TestEqual(TEXT("The boss is stronger"), PTDungeon::CreatureLevel(5, 2, 3, 0, 2), 7);
	TestEqual(TEXT("The others are at the difficulty's level"), PTDungeon::CreatureLevel(5, 0, 3, 0, 2), 5);
	FText NextTitle, NextBody;
	APTPlayerController::MakeDungeonNotice(static_cast<uint8>(EPTDungeonNotice::NextRoom), TEXT("Test"), 2, 3, 0, 0, NextTitle, NextBody);
	TestFalse(TEXT("The next room has its text"), NextBody.IsEmpty());
	for (const FPTDungeonDef& Each : GetDefault<UPTDungeonSettings>()->Dungeons)
	{
		TestEqual(*FString::Printf(TEXT("%s has an entrance of its own"), *Each.Id.ToString()), Each.GetEntrance(), Each.Id);
	}
	return true;
}

#endif
