// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTGuild.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTGuildTest, "PT.Gameplay.Social.Guild",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTGuildTest::RunTest(const FString& Parameters)
{
	// The level from the guild's experience (the thresholds are data; these are made up).
	const TArray<int64> Levels = { 1000, 2500, 4500 };
	TestEqual(TEXT("Level 1 at the start"), PTGuild::LevelOf(0, Levels), 1);
	TestEqual(TEXT("Level 2 at its threshold"), PTGuild::LevelOf(1000, Levels), 2);
	TestEqual(TEXT("Level 3 between"), PTGuild::LevelOf(3000, Levels), 3);
	TestEqual(TEXT("The top level"), PTGuild::LevelOf(99999, Levels), 4);
	TestEqual(TEXT("The next level's experience"), PTGuild::NextLevelXp(3000, Levels), 4500LL);
	TestEqual(TEXT("None past the top"), PTGuild::NextLevelXp(5000, Levels), 0LL);

	// A letter as the record takes it.
	TestTrue(TEXT("A short letter"), PTGuild::IsLetterValid(TEXT("Hello"), TEXT("Two potions")));
	TestFalse(TEXT("No subject"), PTGuild::IsLetterValid(TEXT("  "), TEXT("Body")));
	TestFalse(TEXT("A subject too long"), PTGuild::IsLetterValid(FString::ChrN(41, TEXT('a')), FString()));
	TestFalse(TEXT("A body too long"), PTGuild::IsLetterValid(TEXT("Hi"), FString::ChrN(501, TEXT('a'))));
	TestEqual(TEXT("player_not_found"), PTGuild::RefusalOf(TEXT("player_not_found")), EPTExchangeNotice::PlayerNotFound);
	TestEqual(TEXT("donation_limit"), PTGuild::RefusalOf(TEXT("donation_limit")), EPTExchangeNotice::DonationLimit);
	TestEqual(TEXT("not_in_guild"), PTGuild::RefusalOf(TEXT("not_in_guild")), EPTExchangeNotice::NotInGuild);
	TestEqual(TEXT("inbox_full"), PTGuild::RefusalOf(TEXT("inbox_full")), EPTExchangeNotice::InboxFull);

	// The notes of a letter, a taking and a gift come back whole, and are forgotten one by one.
	TMap<FName, int32> Notes;
	Notes.Add(TEXT("Market.Buy.x"), 5);
	const FGuid Send = FGuid::NewGuid();
	const FGuid Take = FGuid::NewGuid();
	const FGuid Give = FGuid::NewGuid();
	PTExchangeNotes::NoteSend(Notes, Send, 250, { TPair<int32, int32>(1, 3), TPair<int32, int32>(11, 1) });
	PTExchangeNotes::NoteTake(Notes, Take);
	PTExchangeNotes::NoteGive(Notes, Give, 500);
	const TArray<PTExchangeNotes::FPending> Pending = PTExchangeNotes::Pending(Notes);
	TestEqual(TEXT("Three pending requests"), Pending.Num(), 3);
	using EKind = PTExchangeNotes::FPending::EKind;
	const PTExchangeNotes::FPending* Letter = Pending.FindByPredicate([&Send](const PTExchangeNotes::FPending& P) { return P.Request == Send; });
	TestTrue(TEXT("The letter's money and items"), Letter && Letter->Kind == EKind::Send && Letter->Money == 250 && Letter->Items.Num() == 2
		&& Letter->Items[0].Key == 1 && Letter->Items[0].Value == 3 && Letter->Items[1].Key == 11 && Letter->Items[1].Value == 1);
	const PTExchangeNotes::FPending* Taking = Pending.FindByPredicate([&Take](const PTExchangeNotes::FPending& P) { return P.Request == Take; });
	TestTrue(TEXT("The taking"), Taking && Taking->Kind == EKind::Take);
	const PTExchangeNotes::FPending* Gift = Pending.FindByPredicate([&Give](const PTExchangeNotes::FPending& P) { return P.Request == Give; });
	TestTrue(TEXT("The gift's money"), Gift && Gift->Kind == EKind::Give && Gift->Money == 500);
	PTExchangeNotes::Forget(Notes, Send);
	PTExchangeNotes::Forget(Notes, Take);
	PTExchangeNotes::Forget(Notes, Give);
	TestEqual(TEXT("Only the other notes stay"), Notes.Num(), 1);
	return true;
}

#endif
