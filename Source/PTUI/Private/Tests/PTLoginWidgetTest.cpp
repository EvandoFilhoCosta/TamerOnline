// Copyright TamerOnline. All Rights Reserved.

#include "Online/PTLoginWidget.h"
#include "PTOnlineTypes.h"
#include "PTUI.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** M5: the lines of each account screen, and a text for every error the backend client can report. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTLoginRowsTest, "PT.UI.Login.Rows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTLoginRowsTest::RunTest(const FString& Parameters)
{
	const auto CountOf = [](const TArray<FPTLoginRow>& Rows, EPTLoginAction Action)
	{
		return Rows.FilterByPredicate([Action](const FPTLoginRow& Row) { return Row.Action == Action; }).Num();
	};
	TArray<FPTLoginRow> Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::Login, {}, {}, 3, INDEX_NONE, false);
	TestTrue(TEXT("Login: sign in, create account, forgot the password, close"), Rows.Num() == 5 && Rows[0].Action == EPTLoginAction::SignIn && Rows[1].Action == EPTLoginAction::SignUp
		&& Rows[2].Action == EPTLoginAction::ForgotPassword && Rows[3].Action == EPTLoginAction::Language && Rows[4].Action == EPTLoginAction::Close);

	Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::Worlds, { TEXT("Dev") }, {}, 3, INDEX_NONE, false);
	TestTrue(TEXT("Worlds: one line per world, then sign out"), Rows.Num() == 2 && Rows[0].Action == EPTLoginAction::PickWorld && Rows[0].Index == 0 && Rows[1].Action == EPTLoginAction::SignOut);

	Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::Characters, {}, {}, 3, INDEX_NONE, false);
	TestTrue(TEXT("No character yet: only \"new\" and \"back\""), Rows.Num() == 2 && Rows[0].Action == EPTLoginAction::NewCharacter);

	const TArray<FString> Two = { TEXT("Ana"), TEXT("Bia") };
	Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::Characters, {}, Two, 3, INDEX_NONE, false);
	TestTrue(TEXT("Two of three: both listed, a new one offered, nothing to play until one is picked"),
		CountOf(Rows, EPTLoginAction::PickCharacter) == 2 && CountOf(Rows, EPTLoginAction::NewCharacter) == 1 && CountOf(Rows, EPTLoginAction::Play) == 0);
	Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::Characters, {}, Two, 3, 1, false);
	TestTrue(TEXT("One picked: play and delete for that one"), CountOf(Rows, EPTLoginAction::Play) == 1 && CountOf(Rows, EPTLoginAction::DeleteCharacter) == 1
		&& Rows.ContainsByPredicate([](const FPTLoginRow& Row) { return Row.Action == EPTLoginAction::Play && Row.Index == 1; }) && Rows[1].bSelected && !Rows[0].bSelected);
	Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::Characters, {}, Two, 3, 1, true);
	TestTrue(TEXT("Delete asks once more, and offers nothing else for that character"), CountOf(Rows, EPTLoginAction::ConfirmDelete) == 1
		&& CountOf(Rows, EPTLoginAction::Play) == 0 && CountOf(Rows, EPTLoginAction::DeleteCharacter) == 0);
	const TArray<FString> Three = { TEXT("Ana"), TEXT("Bia"), TEXT("Caio") };
	Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::Characters, {}, Three, 3, INDEX_NONE, false);
	TestEqual(TEXT("Every slot used: no new character"), CountOf(Rows, EPTLoginAction::NewCharacter), 0);

	Rows = UPTLoginWidget::BuildRows(EPTLoginScreen::CreateCharacter, {}, {}, 3, INDEX_NONE, false);
	TestTrue(TEXT("New character: create, back"), Rows.Num() == 2 && Rows[0].Action == EPTLoginAction::Create && Rows[1].Action == EPTLoginAction::Back);

	// Every error key the client can produce has a text.
	const TCHAR* Answers[] = { TEXT("name_taken"), TEXT("name_invalid"), TEXT("no_slot"), TEXT("world_closed"), TEXT("no_server"), TEXT("character_missing"),
		TEXT("not_logged_in"), TEXT("invalid_credentials"), TEXT("email_not_confirmed"), TEXT("user_already_exists"), TEXT("weak_password"),
		TEXT("email_address_invalid"), TEXT("over_email_send_rate_limit"), TEXT("over_request_rate_limit"), TEXT("boom") };
	for (const TCHAR* Body : Answers)
	{
		const FString Key = PTOnline::ErrorKey(Body, 400);
		const FText Text = FText::FromStringTable(PTUIStringTables::UI, Key);
		TestFalse(*FString::Printf(TEXT("%s -> %s has a text"), Body, *Key), Text.IsEmpty() || Text.ToString().Contains(TEXT("MISSING")));
	}
	TestFalse(TEXT("No connection has a text"), FText::FromStringTable(PTUIStringTables::UI, PTOnline::ErrorKey(FString(), 0)).ToString().Contains(TEXT("MISSING")));

	// The game opens on the login screen: a standalone or packaged game only.
	using W = UPTLoginWidget;
	TestTrue(TEXT("Standalone, the switch on: it opens"), W::ShouldOpenAtStart(true, false, false, true));
	TestFalse(TEXT("The switch off"), W::ShouldOpenAtStart(false, false, false, true));
	TestFalse(TEXT("Never in the battery"), W::ShouldOpenAtStart(true, true, false, true));
	TestFalse(TEXT("Never in the editor's PIE"), W::ShouldOpenAtStart(true, false, true, true));
	TestFalse(TEXT("Not again once in a server"), W::ShouldOpenAtStart(true, false, false, false));
	// Forgot the password, and the confirmation e-mail again.
	const TArray<FPTLoginRow> LoginRows = W::BuildRows(EPTLoginScreen::Login, {}, {}, 3, INDEX_NONE, false);
	TestTrue(TEXT("The login screen offers the forgotten password line"), LoginRows.ContainsByPredicate([](const FPTLoginRow& Row) { return Row.Action == EPTLoginAction::ForgotPassword; }));
	TestFalse(TEXT("...and the confirmation again only when it was asked for"), LoginRows.ContainsByPredicate([](const FPTLoginRow& Row) { return Row.Action == EPTLoginAction::ResendConfirmation; }));
	TestTrue(TEXT("...then it does"), W::BuildRows(EPTLoginScreen::Login, {}, {}, 3, INDEX_NONE, false, true).ContainsByPredicate([](const FPTLoginRow& Row) { return Row.Action == EPTLoginAction::ResendConfirmation; }));

	// The on-screen keyboard (gamepad and touch).
	FString AllKeys;
	for (const FString& KeyRow : W::KeyboardRows())
	{
		AllKeys += KeyRow;
	}
	TestTrue(TEXT("An e-mail can be typed: letters, digits, @ . _ -"), AllKeys.Contains(TEXT("@")) && AllKeys.Contains(TEXT(".")) && AllKeys.Contains(TEXT("_")) && AllKeys.Contains(TEXT("-"))
		&& AllKeys.Contains(TEXT("a")) && AllKeys.Contains(TEXT("z")) && AllKeys.Contains(TEXT("0")) && AllKeys.Contains(TEXT("9")));
	TestEqual(TEXT("A key types"), W::TypeKey(TEXT("as"), TEXT("h"), false, 64), FString(TEXT("ash")));
	TestEqual(TEXT("Shift types the capital"), W::TypeKey(TEXT(""), TEXT("a"), true, 64), FString(TEXT("A")));
	TestEqual(TEXT("Erase takes the last one"), W::TypeKey(TEXT("ash"), TEXT("erase"), false, 64), FString(TEXT("as")));
	TestEqual(TEXT("Erase on nothing is nothing"), W::TypeKey(TEXT(""), TEXT("erase"), false, 64), FString());
	TestEqual(TEXT("Space"), W::TypeKey(TEXT("a"), TEXT("space"), false, 64), FString(TEXT("a ")));
	TestEqual(TEXT("Never past the limit"), W::TypeKey(TEXT("abc"), TEXT("d"), false, 3), FString(TEXT("abc")));
	const int32 LastRow = W::KeyboardRows().Num();
	TestTrue(TEXT("Right from the last key of a row wraps to its first"), W::MoveKey(FIntPoint(1, 9), 0, 1) == FIntPoint(1, 0));
	TestTrue(TEXT("Up from the first row wraps to the special keys"), W::MoveKey(FIntPoint(0, 0), -1, 0).X == LastRow);
	TestTrue(TEXT("Down to the special keys lands inside them"), W::MoveKey(FIntPoint(LastRow - 1, 9), 1, 0) == FIntPoint(LastRow, W::NumSpecialKeys - 1));
	TestTrue(TEXT("...and back up lands inside the letters"), W::MoveKey(FIntPoint(LastRow, 0), -1, 0).Y < 10);
	for (const TCHAR* Key : { TEXT("Login.Forgot"), TEXT("Login.ForgotSent"), TEXT("Login.Resend"), TEXT("Login.ResendSent"), TEXT("Login.Error.TooManyAttempts"),
		TEXT("Login.Error.NeedEmail"), TEXT("Login.Keyboard.Shift"), TEXT("Login.Keyboard.Space"), TEXT("Login.Keyboard.Back"), TEXT("Login.Keyboard.Done"), TEXT("Login.Keyboard.Typing") })
	{
		TestFalse(*FString::Printf(TEXT("%s has a text"), Key), FText::FromStringTable(PTUIStringTables::UI, Key).ToString().Contains(TEXT("MISSING")));
	}
	TestFalse(TEXT("The kick texts exist"), FText::FromStringTable(PTUIStringTables::UI, TEXT("Online.Kick.InUse")).ToString().Contains(TEXT("MISSING"))
		|| FText::FromStringTable(PTUIStringTables::UI, TEXT("Online.Kick.Elsewhere")).ToString().Contains(TEXT("MISSING")));
	return true;
}

#endif
