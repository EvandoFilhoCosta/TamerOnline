// Copyright TamerOnline. All Rights Reserved.

#include "PTOnlineSubsystem.h"
#include "PTServerBackendSubsystem.h"
#include "PTOnlineTypes.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** M5: the client's own checks and what it reads from the backend's answers (no network). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTOnlineClientTest, "PT.Online.Client",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTOnlineClientTest::RunTest(const FString& Parameters)
{
	// The character name: the same rule as the database (3 to 16 letters, single spaces, no digits).
	TestTrue(TEXT("A plain name"), PTOnline::CheckCharacterName(TEXT("Ana")) == EPTNameCheck::Ok);
	TestTrue(TEXT("Two words"), PTOnline::CheckCharacterName(TEXT("Ana Souza")) == EPTNameCheck::Ok);
	TestTrue(TEXT("Accents are letters"), PTOnline::CheckCharacterName(TEXT("José da Silva")) == EPTNameCheck::Ok);
	TestEqual(TEXT("Spaces around and doubled are cleaned first"), PTOnline::NormalizeName(TEXT("  Ana   Souza ")), FString(TEXT("Ana Souza")));
	TestTrue(TEXT("...so such a name passes"), PTOnline::CheckCharacterName(TEXT("  Ana   Souza ")) == EPTNameCheck::Ok);
	TestTrue(TEXT("Two letters: too short"), PTOnline::CheckCharacterName(TEXT("Ab")) == EPTNameCheck::TooShort);
	TestTrue(TEXT("Only spaces: too short"), PTOnline::CheckCharacterName(TEXT("    ")) == EPTNameCheck::TooShort);
	TestTrue(TEXT("Sixteen letters: the limit"), PTOnline::CheckCharacterName(TEXT("Abcdefghijklmnop")) == EPTNameCheck::Ok);
	TestTrue(TEXT("Seventeen: too long"), PTOnline::CheckCharacterName(TEXT("Abcdefghijklmnopq")) == EPTNameCheck::TooLong);
	TestTrue(TEXT("A digit"), PTOnline::CheckCharacterName(TEXT("Ana2")) == EPTNameCheck::BadCharacter);
	TestTrue(TEXT("A sign"), PTOnline::CheckCharacterName(TEXT("Ana_K")) == EPTNameCheck::BadCharacter);
	TestTrue(TEXT("A hyphen"), PTOnline::CheckCharacterName(TEXT("Ana-Souza")) == EPTNameCheck::BadCharacter);

	// "Change character" (F25): the login comes back to the world just played, once, and only when asked.
	{
		UPTOnlineSubsystem* Online = NewObject<UPTOnlineSubsystem>(NewObject<UGameInstance>());
		Online->AskReturnToCharacters();
		TestEqual(TEXT("Nothing played yet: nowhere to return to"), Online->TakeReturnWorld(), 0);
		Online->SetPlayedWorld(2);
		TestEqual(TEXT("Played but not asked: the worlds screen as always"), Online->TakeReturnWorld(), 0);
		Online->AskReturnToCharacters();
		TestEqual(TEXT("Asked: the world just played"), Online->TakeReturnWorld(), 2);
		TestEqual(TEXT("...once"), Online->TakeReturnWorld(), 0);
	}

	// The answers of the backend, as it writes them.
	const FPTOnlineSession Session = PTOnline::ParseSession(TEXT("{\"access_token\":\"aaa\",\"token_type\":\"bearer\",\"expires_in\":3600,\"refresh_token\":\"rrr\",\"user\":{\"id\":\"u-1\",\"email\":\"a@b.c\"}}"));
	TestTrue(TEXT("A login answer is a session"), Session.IsValid() && Session.RefreshToken == TEXT("rrr") && Session.UserId == TEXT("u-1") && Session.ExpiresIn == 3600);
	TestFalse(TEXT("A sign-up that waits for the e-mail has no session"), PTOnline::ParseSession(TEXT("{\"id\":\"u-1\",\"email\":\"a@b.c\",\"confirmation_sent_at\":\"x\"}")).IsValid());
	TestFalse(TEXT("Garbage is no session"), PTOnline::ParseSession(TEXT("<html>")).IsValid());

	const TArray<FPTOnlineWorld> Worlds = PTOnline::ParseWorlds(TEXT("[{\"id\":1,\"name\":\"Dev\",\"state\":0,\"max_characters\":3}]"));
	TestTrue(TEXT("The world list"), Worlds.Num() == 1 && Worlds[0].Id == 1 && Worlds[0].Name == TEXT("Dev") && Worlds[0].MaxCharacters == 3);
	const TArray<FPTOnlineCharacter> Characters = PTOnline::ParseCharacters(
		TEXT("[{\"id\":\"c-1\",\"name\":\"Ana Souza\",\"body\":0,\"appearance\":{},\"trainer_level\":7,\"last_played_at\":null},{\"id\":\"c-2\",\"name\":\"Bia\",\"body\":1,\"appearance\":{},\"trainer_level\":1,\"last_played_at\":null}]"));
	TestTrue(TEXT("The character list, in the server's order"), Characters.Num() == 2 && Characters[0].Name == TEXT("Ana Souza") && Characters[0].TrainerLevel == 7 && Characters[1].Body == 1);
	TestEqual(TEXT("An empty list"), PTOnline::ParseCharacters(TEXT("[]")).Num(), 0);

	FString Ticket;
	FString Address;
	TestTrue(TEXT("A play answer has the ticket and the address"), PTOnline::ParsePlayTicket(TEXT("[{\"ticket\":\"t-1\",\"address\":\"127.0.0.1:7777\",\"server_id\":\"s-1\"}]"), Ticket, Address)
		&& Ticket == TEXT("t-1") && Address == TEXT("127.0.0.1:7777"));
	TestFalse(TEXT("An error answer has no ticket"), PTOnline::ParsePlayTicket(TEXT("{\"code\":\"P0001\",\"message\":\"no_server\"}"), Ticket, Address));

	// What went wrong, as a text key the screen shows.
	TestEqual(TEXT("The database's name_taken"), PTOnline::ErrorKey(TEXT("{\"code\":\"P0001\",\"message\":\"name_taken\"}"), 400), FString(TEXT("Login.Error.NameTaken")));
	TestEqual(TEXT("no_slot"), PTOnline::ErrorKey(TEXT("{\"message\":\"no_slot\"}"), 400), FString(TEXT("Login.Error.NoSlot")));
	TestEqual(TEXT("no_server"), PTOnline::ErrorKey(TEXT("{\"message\":\"no_server\"}"), 400), FString(TEXT("Login.Error.NoServer")));
	TestEqual(TEXT("A wrong password"), PTOnline::ErrorKey(TEXT("{\"code\":400,\"error_code\":\"invalid_credentials\",\"msg\":\"Invalid login credentials\"}"), 400), FString(TEXT("Login.Error.BadCredentials")));
	TestEqual(TEXT("An e-mail not confirmed yet"), PTOnline::ErrorKey(TEXT("{\"error_code\":\"email_not_confirmed\",\"msg\":\"Email not confirmed\"}"), 400), FString(TEXT("Login.Error.EmailNotConfirmed")));
	TestEqual(TEXT("No answer at all"), PTOnline::ErrorKey(FString(), 0), FString(TEXT("Login.Error.NoConnection")));
	TestEqual(TEXT("An expired token"), PTOnline::ErrorKey(TEXT("{\"message\":\"JWT expired\"}"), 401), FString(TEXT("Login.Error.NotLoggedIn")));
	TestEqual(TEXT("Anything else"), PTOnline::ErrorKey(TEXT("{\"message\":\"boom\"}"), 500), FString(TEXT("Login.Error.Unknown")));

	TestEqual(TEXT("One slash between the project and the path"), PTOnline::MakeUrl(TEXT("https://x.supabase.co/"), TEXT("/auth/v1/token")), FString(TEXT("https://x.supabase.co/auth/v1/token")));

	// The project's own settings: only what a client may hold.
	const UPTOnlineSettings* Settings = GetDefault<UPTOnlineSettings>();
	TestFalse(TEXT("The key in the config is never a service-role key"), Settings->PublishableKey.Contains(TEXT("service_role")) || Settings->PublishableKey.StartsWith(TEXT("sb_secret_")));

	// "Play": only a server address and a ticket make a travel URL.
	const FString PlayTicket = TEXT("0f8fad5b-d9cb-469f-a165-70867728950e");
	TestEqual(TEXT("The travel URL carries the ticket"), UPTOnlineSubsystem::MakeTravelUrl(TEXT("127.0.0.1:7777"), PlayTicket), FString(TEXT("127.0.0.1:7777?ticket=") + PlayTicket));
	TestTrue(TEXT("No ticket: nowhere to go"), UPTOnlineSubsystem::MakeTravelUrl(TEXT("127.0.0.1:7777"), TEXT("")).IsEmpty());
	TestTrue(TEXT("An address with options of its own is refused"), UPTOnlineSubsystem::MakeTravelUrl(TEXT("127.0.0.1:7777?Name=x"), PlayTicket).IsEmpty());

	// The game server's side.
	using namespace PTServerBackend;
	TestTrue(TEXT("A configured project's server uses the backend"), ShouldRun(true, true, false, false, false));
	TestFalse(TEXT("Never without a backend"), ShouldRun(false, true, false, true, false));
	TestFalse(TEXT("Never in an unattended run (the battery, a headless script)"), ShouldRun(true, true, true, false, false));
	TestTrue(TEXT("...unless the run asks for it"), ShouldRun(true, true, true, true, false));
	TestFalse(TEXT("-PTNoBackend wins"), ShouldRun(true, true, false, true, true));
	TestTrue(TEXT("No backend: everyone comes in, as before"), CheckAdmission(false, false, true, true).IsEmpty());
	TestTrue(TEXT("Development: no ticket still plays"), CheckAdmission(true, true, false, false).IsEmpty());
	TestEqual(TEXT("Tickets required: no ticket, no entry"), CheckAdmission(true, true, false, true), FString(TEXT("ticket_required")));
	TestEqual(TEXT("A ticket on a server that did not register"), CheckAdmission(true, false, true, false), FString(TEXT("server_not_ready")));
	TestTrue(TEXT("A ticket on a registered server goes on to be redeemed"), CheckAdmission(true, true, true, true).IsEmpty());
	FString Uuid;
	TestTrue(TEXT("An rpc's uuid"), ParseUuid(TEXT("\"0F8FAD5B-D9CB-469F-A165-70867728950E\""), Uuid) && Uuid == PlayTicket);
	TestFalse(TEXT("null is no uuid"), ParseUuid(TEXT("null"), Uuid));
	TestFalse(TEXT("An error is no uuid"), ParseUuid(TEXT("{\"message\":\"registration_closed\"}"), Uuid));
	TArray<FString> List;
	TestTrue(TEXT("The heartbeat's list"), ParseUuidList(FString::Printf(TEXT("[\"%s\"]"), *PlayTicket), List) && List.Num() == 1 && List[0] == PlayTicket);
	List.Reset();
	TestTrue(TEXT("An empty list is an answer"), ParseUuidList(TEXT("[]"), List) && List.IsEmpty());
	TestFalse(TEXT("null (a wrong secret) is not"), ParseUuidList(TEXT("null"), List));
	TestEqual(TEXT("The save's body"), MakeSaveBody(TEXT("s"), TEXT("k"), TEXT("c"), 3, TEXT("{\"money\":1}")),
		FString(TEXT("{\"p_server\":\"s\",\"p_secret\":\"k\",\"p_character\":\"c\",\"p_version\":3,\"p_data\":{\"money\":1}}")));
	TestFalse(TEXT("Development never requires a ticket by default"), Settings->bRequireTicket);

	// The least a password must be, and the wait after wrong ones.
	TestTrue(TEXT("Eight characters with a letter and a digit"), PTOnline::IsPasswordAcceptable(TEXT("abcdefg1")));
	TestFalse(TEXT("Seven characters"), PTOnline::IsPasswordAcceptable(TEXT("abcdef1")));
	TestFalse(TEXT("Only letters"), PTOnline::IsPasswordAcceptable(TEXT("abcdefgh")));
	TestFalse(TEXT("Only digits"), PTOnline::IsPasswordAcceptable(TEXT("12345678")));
	TestEqual(TEXT("Four wrong passwords: no wait yet"), PTOnline::LoginLockSeconds(4), 0);
	TestEqual(TEXT("The fifth: half a minute"), PTOnline::LoginLockSeconds(5), 30);
	TestTrue(TEXT("Each one after waits longer, up to five minutes"), PTOnline::LoginLockSeconds(6) > PTOnline::LoginLockSeconds(5) && PTOnline::LoginLockSeconds(100) == 300);
	// An unquoted https://... in an .ini is read as "https:" (the rest looks like a comment): the value must be quoted.
	TestTrue(TEXT("The backend's address in the config is whole (quoted in the .ini)"), Settings->ProjectUrl.IsEmpty() || (Settings->ProjectUrl.StartsWith(TEXT("https://")) && Settings->ProjectUrl.Len() > 16));
	return true;
}

#endif

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTOnlineFriendsTest, "PT.Online.Friends.Answers", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTOnlineFriendsTest::RunTest(const FString& Parameters)
{
	// What the doors answer (Backend/supabase/migrations/20261016001200_social_doors.sql).
	const TArray<FPTOnlineFriend> Friends = PTOnline::ParseFriends(TEXT("[{\"account_id\":\"a1\",\"names\":[\"Ana\",\"Anabela\"],\"online\":true},{\"account_id\":\"b2\",\"names\":[\"Bob\"],\"online\":false},{\"account_id\":\"\",\"names\":[\"Ghost\"]},{\"account_id\":\"c3\",\"names\":[]}]"));
	TestEqual(TEXT("Two friends: one with no account or no name is left out"), Friends.Num(), 2);
	TestTrue(TEXT("The first, with its characters, online"), Friends.Num() == 2 && Friends[0].AccountId == TEXT("a1") && Friends[0].Names.Num() == 2 && Friends[0].Names[0] == TEXT("Ana") && Friends[0].bOnline);
	TestTrue(TEXT("The second is away"), Friends.Num() == 2 && Friends[1].Names[0] == TEXT("Bob") && !Friends[1].bOnline);
	const TArray<FPTOnlineFriendRequest> Requests = PTOnline::ParseFriendRequests(TEXT("[{\"request_id\":\"r1\",\"account_id\":\"a1\",\"names\":[\"Duda\"],\"incoming\":true},{\"request_id\":\"r2\",\"names\":[],\"incoming\":false},{\"names\":[\"NoId\"]}]"));
	TestEqual(TEXT("Two requests: one with no id is left out"), Requests.Num(), 2);
	TestTrue(TEXT("One received"), Requests.Num() == 2 && Requests[0].bIncoming && Requests[0].Names[0] == TEXT("Duda"));
	TestTrue(TEXT("One sent, to someone with no character in this world"), Requests.Num() == 2 && !Requests[1].bIncoming && Requests[1].Names.IsEmpty());
	TestTrue(TEXT("Not JSON is nobody"), PTOnline::ParseFriends(TEXT("oops")).IsEmpty() && PTOnline::ParseFriendRequests(FString()).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTOnlineGuildsTest, "PT.Online.Guilds.Answers", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTOnlineGuildsTest::RunTest(const FString& Parameters)
{
	// What the doors answer (Backend/supabase/migrations/20261019001400_guilds.sql, 20261019001500_mail_ranking.sql).
	const FPTOnlineGuild Guild = PTOnline::ParseGuild(TEXT(R"({"guild":"g1","name":"Lumina","tag":"LUM","members":[{"character":"c1","name":"Bob","rank":2,"level":50,"online":true},{"character":"c2","name":"Alice","rank":0,"level":30,"online":false},{"name":"NoId"}]})"));
	TestTrue(TEXT("A guild with its name and tag"), Guild.IsMember() && Guild.Name == TEXT("Lumina") && Guild.Tag == TEXT("LUM"));
	TestTrue(TEXT("Two members: one with no character is left out; the leader first, online"), Guild.Members.Num() == 2 && Guild.Members[0].Rank == 2
		&& Guild.Members[0].Level == 50 && Guild.Members[0].bOnline && Guild.Members[1].Name == TEXT("Alice") && !Guild.Members[1].bOnline);
	const FPTOnlineGuild Gifts = PTOnline::ParseGuild(TEXT(R"({"guild":"g1","xp":123456789012,"today":{"0":2,"1":1,"bad":9,"-1":2},"members":[{"character":"c1","points":234567890123,"week":345678901234}]})"));
	TestTrue(TEXT("Guild XP and member points/week keep int64 values"), Gifts.Xp == 123456789012LL && Gifts.Members.Num() == 1 && Gifts.Members[0].Points == 234567890123LL && Gifts.Members[0].Week == 345678901234LL);
	TestTrue(TEXT("Daily counts use valid tier indices"), Gifts.Today.Num() == 2 && Gifts.Today.FindRef(0) == 2 && Gifts.Today.FindRef(1) == 1);
	const FPTOnlineGuild None = PTOnline::ParseGuild(TEXT(R"({"invites":[{"invite":"i1","guild":"Lumina","tag":"LUM"},{"guild":"NoId"}]})"));
	TestTrue(TEXT("No guild: the invitations that wait"), !None.IsMember() && None.Invites.Num() == 1 && None.Invites[0].InviteId == TEXT("i1"));
	TestTrue(TEXT("Not JSON is no guild"), !PTOnline::ParseGuild(TEXT("oops")).IsMember());
	const TArray<FPTOnlineRankLine> Ranking = PTOnline::ParseRanking(TEXT(R"([{"place":1,"name":"Bob","trainer_level":50,"trainer_xp":123456789012,"guild_tag":"LUM"},{"place":2,"name":"Carol","trainer_level":10,"trainer_xp":5,"guild_tag":null}])"));
	TestTrue(TEXT("The ranking in its order, a big experience kept"), Ranking.Num() == 2 && Ranking[0].Place == 1 && Ranking[0].Xp == 123456789012LL && Ranking[0].GuildTag == TEXT("LUM"));
	TestTrue(TEXT("No guild: no tag"), Ranking.Num() == 2 && Ranking[1].GuildTag.IsEmpty() && Ranking[1].Level == 10);
	const TArray<FPTOnlineMail> Inbox = PTOnline::ParseMail(TEXT(R"([{"mail_id":"m1","from_name":"Alice","subject":"Hi","body":"A gift","money":100,"items":[{"item_id":1,"count":2},{"item_id":0,"count":1}],"read_at":null,"taken_at":null},{"mail_id":"m2","read_at":"2026-10-20T10:00:00Z","taken_at":"2026-10-20T10:01:00Z","items":[]}])"));
	TestTrue(TEXT("A mail with money and one good item line (item 0 is left out), unread"), Inbox.Num() == 2 && Inbox[0].Money == 100 && Inbox[0].Items.Num() == 1
		&& Inbox[0].Items[0].Key == 1 && Inbox[0].Items[0].Value == 2 && !Inbox[0].bRead && !Inbox[0].bTaken);
	TestTrue(TEXT("A read and taken one"), Inbox.Num() == 2 && Inbox[1].bRead && Inbox[1].bTaken);
	// The game server's door (20261020001600_guild_server_door.sql): a member, and a character in no guild.
	FString GuildId, Tag;
	int32 Rank = -1;
	TestTrue(TEXT("A member's guild"), PTServerBackend::ParseGuildMember(TEXT(R"([{"character_id":"c1","guild_id":"g1","guild_tag":"LUM","rank":2}])"), GuildId, Tag, Rank)
		&& GuildId == TEXT("g1") && Tag == TEXT("LUM") && Rank == 2);
	TestFalse(TEXT("No guild: no row"), PTServerBackend::ParseGuildMember(TEXT("[]"), GuildId, Tag, Rank));
	TestFalse(TEXT("Not an answer"), PTServerBackend::ParseGuildMember(TEXT("{\"message\":\"bad\"}"), GuildId, Tag, Rank));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTOnlineMarketTest, "PT.Online.Market.Answers", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTOnlineMarketTest::RunTest(const FString& Parameters)
{
	// The doors of 20261021001800_market_requests.sql, as the game server reads them.
	const TArray<FPTMarketLine> Lines = PTServerBackend::ParseMarketLines(
		TEXT(R"([{"id":"0b8f6a2e-1c3d-4e5f-8a9b-0c1d2e3f4a5b","item_id":7,"count":3,"price":4000000001,"seller_name":"Alice","expires_at":"2026-10-28T00:00:00Z"}])"));
	TestTrue(TEXT("A browse line"), Lines.Num() == 1 && Lines[0].Id.IsValid() && Lines[0].ItemId == 7 && Lines[0].Count == 3
		&& Lines[0].Price == 4000000001LL && Lines[0].SellerName == TEXT("Alice"));
	const TArray<FPTMarketReturnRow> Returns = PTServerBackend::ParseMarketReturns(
		TEXT(R"([{"id":"1b8f6a2e-1c3d-4e5f-8a9b-0c1d2e3f4a5b","kind":"money","money":950,"item_id":null,"count":null},{"id":"2b8f6a2e-1c3d-4e5f-8a9b-0c1d2e3f4a5b","kind":"item","item_id":7,"count":3,"money":null}])"));
	TestTrue(TEXT("Two returns"), Returns.Num() == 2 && Returns[0].Money == 950 && Returns[1].ItemId == 7 && Returns[1].Count == 3);
	FPTMarketAnswer Read = PTServerBackend::ReadMarketAnswer(200, TEXT("\"0b8f6a2e-1c3d-4e5f-8a9b-0c1d2e3f4a5b\""));
	TestTrue(TEXT("200: the record agreed"), Read.bReached && Read.Refusal == EPTMarketNotice::None);
	Read = PTServerBackend::ReadMarketAnswer(200, TEXT("null"));
	TestTrue(TEXT("null: refused"), Read.bReached && Read.Refusal == EPTMarketNotice::NotFound);
	Read = PTServerBackend::ReadMarketAnswer(400, TEXT(R"({"code":"P0001","message":"listing_limit"})"));
	TestTrue(TEXT("400 with the raised error: a refusal"), Read.bReached && Read.Refusal == EPTMarketNotice::TooManyLines);
	Read = PTServerBackend::ReadMarketAnswer(0, FString());
	TestFalse(TEXT("No status: no answer (ask again)"), Read.bReached);
	Read = PTServerBackend::ReadMarketAnswer(503, TEXT("busy"));
	TestFalse(TEXT("5xx: no answer"), Read.bReached);

	// The mail and guild doors (20261021001900_mail_guild_once.sql).
	int64 Money = 0;
	TArray<TPair<int32, int32>> Items;
	TestTrue(TEXT("A taken letter"), PTServerBackend::ParseMailGift(TEXT(R"({"kind":"mail_take","money":50,"items":[{"item_id":1,"count":2},{"item_id":11,"count":1}]})"), Money, Items)
		&& Money == 50 && Items.Num() == 2 && Items[1].Key == 11 && Items[1].Value == 1);
	TestFalse(TEXT("null is no letter"), PTServerBackend::ParseMailGift(TEXT("null"), Money, Items));
	FPTExchangeAnswer Exchange = PTServerBackend::ReadExchangeAnswer(400, TEXT(R"({"code":"P0001","message":"donation_limit"})"));
	TestTrue(TEXT("The raised error is kept"), Exchange.bReached && Exchange.Refusal == TEXT("donation_limit"));
	Exchange = PTServerBackend::ReadExchangeAnswer(0, FString());
	TestFalse(TEXT("No status: no answer"), Exchange.bReached);
	return true;
}

#endif
