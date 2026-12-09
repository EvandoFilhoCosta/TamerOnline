// Copyright TamerOnline. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Social/PTSocial.h"
#include "Combat/PTHostility.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSocialChatTest, "PT.Gameplay.Social.Chat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTSocialChatTest::RunTest(const FString& Parameters)
{
	const UPTSocialSettings* Settings = GetDefault<UPTSocialSettings>();
	const int32 Max = Settings->MaxChatLength;
	// Channels a player adds (the owner, 18/10): selling and help have a bit each; the others none.
	TestTrue(TEXT("Selling and help are channels a player adds"), PTSocial::OptionalChannelBit(EPTChatChannel::Trade) != 0 && PTSocial::OptionalChannelBit(EPTChatChannel::Help) != 0
		&& PTSocial::OptionalChannelBit(EPTChatChannel::Trade) != PTSocial::OptionalChannelBit(EPTChatChannel::Help));
	TestEqual(TEXT("Nearby, world, group and private are always there"), PTSocial::OptionalChannelBit(EPTChatChannel::Say) | PTSocial::OptionalChannelBit(EPTChatChannel::World)
		| PTSocial::OptionalChannelBit(EPTChatChannel::Party) | PTSocial::OptionalChannelBit(EPTChatChannel::Whisper), 0);
	TestEqual(TEXT("A line loses the spaces around it"), PTSocial::CleanMessage(TEXT("  hello there  "), Max), FString(TEXT("hello there")));
	TestEqual(TEXT("A line break becomes a space: one line only"), PTSocial::CleanMessage(TEXT("a\nb\r\tc"), Max), FString(TEXT("a b  c")));
	TestTrue(TEXT("Only spaces is nothing to say"), PTSocial::CleanMessage(TEXT("   \n "), Max).IsEmpty());
	TestEqual(TEXT("A line of exactly the maximum passes"), PTSocial::CleanMessage(FString::ChrN(Max, TEXT('x')), Max).Len(), Max);
	TestTrue(TEXT("One character more is refused, never cut"), PTSocial::CleanMessage(FString::ChrN(Max + 1, TEXT('x')), Max).IsEmpty());
	TestTrue(TEXT("The Say channel reaches somewhere"), Settings->SayRadius > 0.f);

	FString Name;
	FString Text;
	TestTrue(TEXT("/p Name text is a whisper"), PTSocial::ParseWhisper(TEXT("/p Ana  see you at the lake "), Name, Text));
	TestEqual(TEXT("The whisper's name"), Name, FString(TEXT("Ana")));
	TestEqual(TEXT("The whisper's text"), Text, FString(TEXT("see you at the lake")));
	TestTrue(TEXT("/P works too"), PTSocial::ParseWhisper(TEXT(" /P Ana hi"), Name, Text));
	TestFalse(TEXT("A whisper with no text is not one"), PTSocial::ParseWhisper(TEXT("/p Ana"), Name, Text));
	TestFalse(TEXT("A plain line is not a whisper"), PTSocial::ParseWhisper(TEXT("hello /p Ana hi"), Name, Text));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSocialPartyTest, "PT.Gameplay.Social.Party", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTSocialPartyTest::RunTest(const FString& Parameters)
{
	const UPTSocialSettings* Settings = GetDefault<UPTSocialSettings>();
	const int32 Max = Settings->MaxPartySize;
	const float Wait = Settings->InviteSeconds;
	TestEqual(TEXT("A party has four members (social.md §3)"), Max, 4);

	// A trainer's creature never hits a trainer, not even an uncovered one: the fight is between the creatures (ADR-033).
	{
		const UObject* Challenger = GetDefault<UPTSocialSettings>();
		FPTHostilityInfo Foe;
		Foe.Kind = EPTBodyKind::Creature;
		Foe.Faction = EPTFaction::Wild;
		Foe.bDuelOnly = true;
		Foe.DuelSide = Challenger;
		FPTHostilityInfo Trainer;
		Trainer.Kind = EPTBodyKind::Trainer;
		Trainer.Side = Challenger;
		Trainer.bHasActiveCreature = false;
		FPTHostilityInfo Partner;
		Partner.Kind = EPTBodyKind::Creature;
		Partner.Side = Challenger;
		TestFalse(TEXT("A trainer's creature does not hit the challenger's trainer"), UPTHostility::CanDamageInfo(&Foe, Trainer));
		TestTrue(TEXT("It hits the challenger's creature"), UPTHostility::CanDamageInfo(&Foe, Partner));
		TestTrue(TEXT("And is hit by it"), UPTHostility::CanDamageInfo(&Partner, Foe));
	}

	FPTPartyBook Book;
	int32 From = 0;
	TArray<int32> Touched;
	TestEqual(TEXT("Nobody by that name"), Book.Invite(1, 0, 0.0, Max, Wait), EPTSocialNotice::PlayerNotFound);
	TestEqual(TEXT("Not oneself"), Book.Invite(1, 1, 0.0, Max, Wait), EPTSocialNotice::Self);
	TestEqual(TEXT("An invite goes out"), Book.Invite(1, 2, 0.0, Max, Wait), EPTSocialNotice::InviteSent);
	TestEqual(TEXT("One invite at a time for the invited"), Book.Invite(3, 2, 1.0, Max, Wait), EPTSocialNotice::TargetBusy);
	TestTrue(TEXT("An invite alone makes no party"), Book.MembersOf(1).IsEmpty());
	TestEqual(TEXT("Declined"), Book.Answer(2, false, 2.0, Max, From), EPTSocialNotice::InviteDeclined);
	TestEqual(TEXT("The one who asked hears it"), From, 1);
	TestEqual(TEXT("An answer with no invite"), Book.Answer(2, true, 2.0, Max, From), EPTSocialNotice::InviteGone);

	TestEqual(TEXT("Invited again"), Book.Invite(1, 2, 10.0, Max, Wait), EPTSocialNotice::InviteSent);
	TestEqual(TEXT("Too late: the invite ran out"), Book.Answer(2, true, 10.0 + Wait, Max, From), EPTSocialNotice::InviteGone);
	Book.Invite(1, 2, 100.0, Max, Wait);
	TestEqual(TEXT("Accepted in time"), Book.Answer(2, true, 100.0 + Wait - 1.0, Max, From), EPTSocialNotice::Joined);
	TestEqual(TEXT("Who asked leads"), Book.MembersOf(2), TArray<int32>({1, 2}));
	TestTrue(TEXT("1 leads"), Book.Leads(1));
	TestFalse(TEXT("2 does not"), Book.Leads(2));

	TestEqual(TEXT("Only the leader invites"), Book.Invite(2, 3, 200.0, Max, Wait), EPTSocialNotice::NotLeader);
	TestEqual(TEXT("Someone in a party is not invited"), Book.Invite(5, 2, 200.0, Max, Wait), EPTSocialNotice::TargetInParty);
	for (int32 Player = 3; Player <= Max; ++Player)
	{
		Book.Invite(1, Player, 200.0, Max, Wait);
		TestEqual(TEXT("The party fills"), Book.Answer(Player, true, 201.0, Max, From), EPTSocialNotice::Joined);
	}
	TestEqual(TEXT("A full party"), Book.MembersOf(1).Num(), Max);
	TestEqual(TEXT("No invite from a full party"), Book.Invite(1, 9, 300.0, Max, Wait), EPTSocialNotice::PartyFull);

	// An invite sent while there was room, answered after the party filled.
	FPTPartyBook Race;
	Race.Invite(1, 2, 0.0, 2, Wait);
	Race.Invite(1, 3, 0.0, 2, Wait);
	Race.Answer(2, true, 1.0, 2, From);
	TestEqual(TEXT("The last seat was taken meanwhile"), Race.Answer(3, true, 1.0, 2, From), EPTSocialNotice::PartyFull);

	TestEqual(TEXT("Only the leader hands the lead"), Book.Promote(2, 3, Touched), EPTSocialNotice::NotLeader);
	TestEqual(TEXT("Not to someone outside"), Book.Promote(1, 9, Touched), EPTSocialNotice::PlayerNotFound);
	TestEqual(TEXT("Not to oneself"), Book.Promote(1, 1, Touched), EPTSocialNotice::Self);
	TestEqual(TEXT("The lead changes hands"), Book.Promote(1, 3, Touched), EPTSocialNotice::Promoted);
	TestTrue(TEXT("3 leads now"), Book.Leads(3) && !Book.Leads(1));
	TestEqual(TEXT("Nobody left the party"), Book.MembersOf(1).Num(), Max);
	TestEqual(TEXT("And back"), Book.Promote(3, 1, Touched), EPTSocialNotice::Promoted);
	TestEqual(TEXT("The order of the others is kept"), Book.MembersOf(1), TArray<int32>({1, 3, 2, 4}));
	TestEqual(TEXT("Only the leader removes"), Book.Kick(2, 3, Touched), EPTSocialNotice::NotLeader);
	TestEqual(TEXT("The leader does not remove itself"), Book.Kick(1, 1, Touched), EPTSocialNotice::Self);
	TestEqual(TEXT("Not a member"), Book.Kick(1, 9, Touched), EPTSocialNotice::PlayerNotFound);
	TestEqual(TEXT("Removed"), Book.Kick(1, 4, Touched), EPTSocialNotice::Kicked);
	TestEqual(TEXT("Everyone who was there hears it"), Touched.Num(), Max);
	TestTrue(TEXT("The removed has no party"), Book.MembersOf(4).IsEmpty());

	TestEqual(TEXT("The leader leaves"), Book.Leave(1, Touched), EPTSocialNotice::Left);
	TestTrue(TEXT("The next in line leads"), Book.Leads(3));
	TestEqual(TEXT("Two remain"), Book.MembersOf(3), TArray<int32>({3, 2}));
	TestEqual(TEXT("One more leaves"), Book.Leave(3, Touched), EPTSocialNotice::Left);
	TestTrue(TEXT("A party of one is no party"), Book.MembersOf(2).IsEmpty());
	TestEqual(TEXT("Nothing to leave"), Book.Leave(2, Touched), EPTSocialNotice::NotInParty);
	{
		// A leader who drops off hands the lead to the member picked for it; the party goes on (the owner, 19/10).
		FPTPartyBook Dropped;
		Dropped.Parties.Add({1, 2, 3, 4});
		TestEqual(TEXT("The leader drops off"), Dropped.Leave(1, Touched, 2), EPTSocialNotice::Left);
		TestTrue(TEXT("The picked member leads"), Dropped.Leads(4));
		TestEqual(TEXT("The party goes on with three"), Dropped.MembersOf(4).Num(), 3);
		TestEqual(TEXT("A member drops off: only it leaves"), Dropped.Leave(3, Touched, 1), EPTSocialNotice::Left);
		TestTrue(TEXT("The lead stays"), Dropped.Leads(4) && Dropped.MembersOf(4).Num() == 2);
	}
	{
		// What a party shares: each option on or off by itself, only the leader switches (the owner, 18/10).
		FPTPartyBook Sharing;
		int32 Asker = 0;
		TestEqual(TEXT("Invite"), Sharing.Invite(1, 2, 0.0, 4, 30.f), EPTSocialNotice::InviteSent);
		TestEqual(TEXT("Joined"), Sharing.Answer(2, true, 1.0, 4, Asker, PTPartyOption::Xp), EPTSocialNotice::Joined);
		TestEqual(TEXT("A new party shares what it was made with"), Sharing.OptionsOf(2), PTPartyOption::Xp);
		TestEqual(TEXT("No party shares nothing"), Sharing.OptionsOf(9), uint8(0));
		TestEqual(TEXT("A member does not switch"), Sharing.SetOptions(2, PTPartyOption::All, Touched), EPTSocialNotice::NotLeader);
		TestEqual(TEXT("The leader switches loot on and experience off"), Sharing.SetOptions(1, PTPartyOption::Loot, Touched), EPTSocialNotice::OptionsChanged);
		TestEqual(TEXT("Both hear it"), Touched.Num(), 2);
		TestEqual(TEXT("Loot only"), Sharing.OptionsOf(2), PTPartyOption::Loot);
		TestEqual(TEXT("Stray bits are dropped"), (Sharing.SetOptions(1, 0xFF, Touched), Sharing.OptionsOf(1)), PTPartyOption::All);
		TestEqual(TEXT("The party ends"), Sharing.Leave(2, Touched), EPTSocialNotice::Left);
		TestTrue(TEXT("Its options go with it"), Sharing.Options.IsEmpty());
	}
	// The region of a place: the zone's region, else the map and whether it is a town; never the height.
	TestEqual(TEXT("A zone's region"), PTSocial::RegionKey(TEXT("L_World01"), TEXT("Route1"), false), FString(TEXT("L_World01.Route1")));
	TestEqual(TEXT("A town of the map"), PTSocial::RegionKey(TEXT("L_Starter"), NAME_None, true), FString(TEXT("L_Starter.Town")));
	TestEqual(TEXT("The rest of the map"), PTSocial::RegionKey(TEXT("L_Starter"), NAME_None, false), FString(TEXT("L_Starter")));
	TestNotEqual(TEXT("Two routes are two regions"), PTSocial::RegionKey(TEXT("L_World01"), TEXT("Route1"), false), PTSocial::RegionKey(TEXT("L_World01"), TEXT("Route2"), false));
	TestTrue(TEXT("No party is left in the book"), Book.Parties.IsEmpty());

	// The experience of a defeat, split among who is near.
	TestEqual(TEXT("Alone: all of it"), PTSocial::ShareXp(100, 1), static_cast<int64>(100));
	TestEqual(TEXT("Two: half each"), PTSocial::ShareXp(100, 2), static_cast<int64>(50));
	TestEqual(TEXT("Three: rounded down"), PTSocial::ShareXp(100, 3), static_cast<int64>(33));
	TestEqual(TEXT("Never less than 1 when there is any"), PTSocial::ShareXp(2, 4), static_cast<int64>(1));
	TestEqual(TEXT("Nothing stays nothing"), PTSocial::ShareXp(0, 4), static_cast<int64>(0));
	TestEqual(TEXT("No sharer counts as one"), PTSocial::ShareXp(100, 0), static_cast<int64>(100));
	TestTrue(TEXT("A member nearby is within a real distance"), Settings->ShareRadius > 0.f);
	// The small bonus of playing together (the owner, 2026-10-13): 5 % more in total per extra member here.
	TestEqual(TEXT("Alone there is no bonus"), PTSocial::ShareXp(100, 1, 0.05f), static_cast<int64>(100));
	TestEqual(TEXT("Two: 105 in total"), PTSocial::ShareXp(100, 2, 0.05f), static_cast<int64>(52));
	TestEqual(TEXT("Four: 115 in total"), PTSocial::ShareXp(100, 4, 0.05f), static_cast<int64>(28));
	TestTrue(TEXT("The project's bonus is small"), Settings->ShareBonusPerMember >= 0.f && Settings->ShareBonusPerMember <= 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSocialLootShareTest, "PT.Gameplay.Social.LootShare", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTSocialLootShareTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The defeat owner loots at once"), PTSocial::CanLootBody(true, false, false, false));
	TestTrue(TEXT("A nearby party member loots at once"), PTSocial::CanLootBody(false, true, true, false));
	TestFalse(TEXT("A far party member waits"), PTSocial::CanLootBody(false, true, false, false));
	TestFalse(TEXT("A nearby outsider waits"), PTSocial::CanLootBody(false, false, true, false));
	TestTrue(TEXT("After priority the body is open to everybody"), PTSocial::CanLootBody(false, false, false, true));
	return true;
}

/** Night item 39 (ui.md 2.8): what a megaphone line may say and when; the region's queue. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTSocialMegaphoneTest, "PT.Gameplay.Social.Megaphone", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTSocialMegaphoneTest::RunTest(const FString& Parameters)
{
	const TArray<FString> Words = { TEXT("idiot") };
	TestTrue(TEXT("A plain line goes"), PTMegaphone::Check(TEXT("Selling a shiny, whisper me"), 60, 999.0, 120.f, Words) == EPTSocialNotice::Count);
	TestTrue(TEXT("An empty one does not"), PTMegaphone::Check(TEXT("   "), 60, 999.0, 120.f, Words) == EPTSocialNotice::MegaphoneEmpty);
	TestTrue(TEXT("Too many letters"), PTMegaphone::Check(FString::ChrN(61, TEXT('a')), 60, 999.0, 120.f, Words) == EPTSocialNotice::MegaphoneTooLong);
	TestTrue(TEXT("A link is kept out"), PTMegaphone::Check(TEXT("best deals at www.example.com"), 60, 999.0, 120.f, Words) == EPTSocialNotice::MegaphoneBlocked);
	TestTrue(TEXT("A phone number too, with spaces and dashes"), PTMegaphone::HasLinkOrPhone(TEXT("call 11 9876-5432")) && !PTMegaphone::HasLinkOrPhone(TEXT("level 25 and 30")));
	TestTrue(TEXT("A blocked word in any case, only as a whole word"), PTMegaphone::HasBlockedWord(TEXT("you IDIOT!"), Words) && !PTMegaphone::HasBlockedWord(TEXT("idiotic plan"), Words));
	TestTrue(TEXT("Too soon after the last one"), PTMegaphone::Check(TEXT("again"), 60, 30.0, 120.f, Words) == EPTSocialNotice::MegaphoneTooSoon);
	TestEqual(TEXT("A free ribbon starts now"), PTMegaphone::QueueStart(10.0, 5.0), 10.0);
	TestEqual(TEXT("A busy one waits for its end"), PTMegaphone::QueueStart(10.0, 16.0), 16.0);
	const UPTMegaphoneSettings* Settings = GetDefault<UPTMegaphoneSettings>();
	TestTrue(TEXT("The project has the simple megaphone (chat) and the region one (ribbon)"), Settings->Tiers.ContainsByPredicate([](const FPTMegaphoneTier& T) { return T.RibbonSeconds <= 0.f; })
		&& Settings->Tiers.ContainsByPredicate([](const FPTMegaphoneTier& T) { return T.RibbonSeconds > 0.f; }));
	return true;
}

#endif
