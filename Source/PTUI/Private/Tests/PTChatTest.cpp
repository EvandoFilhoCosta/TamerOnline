// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTPartyPanelWidget.h"
#include "Input/PTButtonIcons.h"
#include "Misc/AutomationTest.h"
#include "Social/PTChatWidget.h"
#include "Social/PTChatBubblesWidget.h"
#include "Social/PTPlayerMenuWidget.h"
#include "Social/PTSocialWidget.h"
#include "PTUI.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"

#if WITH_DEV_AUTOMATION_TESTS

/** F09 (18/10): a chat tab shows its own channel (and private lines and the server's notices), never the others. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTChatTabsTest, "PT.UI.Social.ChatTabs", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTChatTabsTest::RunTest(const FString& Parameters)
{
	using W = UPTChatWidget;
	TestTrue(TEXT("Nearby shows nearby"), W::ShowsLine(EPTChatChannel::Say, EPTChatChannel::Say, false));
	TestFalse(TEXT("World does not show nearby"), W::ShowsLine(EPTChatChannel::World, EPTChatChannel::Say, false));
	TestFalse(TEXT("The group tab does not show nearby"), W::ShowsLine(EPTChatChannel::Party, EPTChatChannel::Say, false));
	TestFalse(TEXT("Nearby does not show the group"), W::ShowsLine(EPTChatChannel::Say, EPTChatChannel::Party, false));
	TestTrue(TEXT("The trade tab shows the trade talk"), W::ShowsLine(EPTChatChannel::Deal, EPTChatChannel::Deal, false));
	TestFalse(TEXT("...and only there"), W::ShowsLine(EPTChatChannel::Say, EPTChatChannel::Deal, false));
	TestTrue(TEXT("A private line shows everywhere"), W::ShowsLine(EPTChatChannel::World, EPTChatChannel::Whisper, false));
	TestTrue(TEXT("A notice of the server shows everywhere"), W::ShowsLine(EPTChatChannel::Party, EPTChatChannel::Say, true));
	// The bubbles over the speakers (owner, 18/10): nearby and group lines only, short.
	using B = UPTChatBubblesWidget;
	TestTrue(TEXT("A nearby line gets a bubble"), B::ShowsBubble(EPTChatChannel::Say));
	TestTrue(TEXT("A group line gets a bubble (only members receive it)"), B::ShowsBubble(EPTChatChannel::Party));
	TestFalse(TEXT("The world channel does not"), B::ShowsBubble(EPTChatChannel::World));
	TestFalse(TEXT("A private line does not"), B::ShowsBubble(EPTChatChannel::Whisper));
	TestEqual(TEXT("A short line stays whole"), B::BubbleText(TEXT(" hi "), 90), FString(TEXT("hi")));
	// The player menu (Ctrl + right click on a player): four lines, each with its text.
	TestEqual(TEXT("Friend, group, trade, message"), UPTPlayerMenuWidget::Lines().Num(), 4);
	for (const FName& Line : UPTPlayerMenuWidget::Lines())
	{
		TestFalse(*FString::Printf(TEXT("PlayerMenu.%s has a text"), *Line.ToString()), FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("PlayerMenu.%s"), *Line.ToString())).ToString().Contains(TEXT("MISSING")));
	}
	// The friends limits (owner, 18/10; 50 friends and 20 waiting requests, provisional).
	TestEqual(TEXT("Room under both limits"), UPTSocialWidget::FriendRoomLeft(10, 2, 50, 20), 18);
	TestEqual(TEXT("Fifty friends: nobody more"), UPTSocialWidget::FriendRoomLeft(50, 0, 50, 20), 0);
	TestEqual(TEXT("Twenty waiting: nobody more until they answer"), UPTSocialWidget::FriendRoomLeft(5, 20, 50, 20), 0);
	TestEqual(TEXT("No limit on waiting requests"), UPTSocialWidget::FriendRoomLeft(5, 200, 50, 0), 45);
	TestEqual(TEXT("A full list accepts nobody"), UPTSocialWidget::FriendRoomLeft(50, 0, 50, 0), 0);
	TestEqual(TEXT("A long line is cut"), B::BubbleText(FString::ChrN(120, TEXT('a')), 20).Len(), 20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTChatTextsTest, "PT.UI.Social.Texts", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPTChatTextsTest::RunTest(const FString& Parameters)
{
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTUIStringTables::UI);
	if (!TestTrue(TEXT("The UI String Table is registered"), Table.IsValid()))
	{
		return false;
	}
	// Every answer the server can give has its line, and every channel its name: none shows a raw key.
	for (uint8 Value = 1; Value < static_cast<uint8>(EPTSocialNotice::Count); ++Value)
	{
		const FString Key = UPTChatWidget::NoticeKey(static_cast<EPTSocialNotice>(Value));
		TestTrue(*FString::Printf(TEXT("%s has a text"), *Key), Table->FindEntry(FTextKey(Key)).IsValid());
	}
	for (uint8 Value = 0; Value < static_cast<uint8>(EPTChatChannel::Count); ++Value)
	{
		const FString Key = UPTChatWidget::ChannelKey(static_cast<EPTChatChannel>(Value));
		TestTrue(*FString::Printf(TEXT("%s has a text"), *Key), Table->FindEntry(FTextKey(Key)).IsValid());
	}
	// The Group tab: the server sends the leader first.
	TestTrue(TEXT("The first name leads"), UPTSocialWidget::IsLeader({TEXT("Ana"), TEXT("Duda")}, TEXT("Ana")));
	TestFalse(TEXT("The second does not"), UPTSocialWidget::IsLeader({TEXT("Ana"), TEXT("Duda")}, TEXT("Duda")));
	TestFalse(TEXT("No party, no leader"), UPTSocialWidget::IsLeader({}, TEXT("Ana")));
	// "Near you": who is in sight, less this player and its party.
	TestEqual(TEXT("Near you leaves out oneself and the party"), UPTSocialWidget::PickNearby({TEXT("Leo"), TEXT("Me"), TEXT("Ana"), TEXT("Bia"), TEXT("Leo")}, {TEXT("Me"), TEXT("Ana")}, TEXT("Me")),
		TArray<FString>({TEXT("Bia"), TEXT("Leo")}));
	TestEqual(TEXT("The pad's walk stops at the last line"), UPTSocialWidget::MoveHighlight(1, 1, 2), 1);
	TestEqual(TEXT("...and at the first"), UPTSocialWidget::MoveHighlight(0, -1, 2), 0);
	TestEqual(TEXT("...and stays in a list that shrank"), UPTSocialWidget::MoveHighlight(5, 0, 2), 1);
	TestEqual(TEXT("The key of a notice"), UPTChatWidget::NoticeKey(EPTSocialNotice::PartyFull), FString(TEXT("Social.Notice.PartyFull")));
	return true;
}


/** Night item 9: the party panel's tags and colours, as screen 2.1 draws them. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPartyPanelTest, "PT.UI.PartyPanel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTPartyPanelTest::RunTest(const FString& Parameters)
{
	FPTPartyPanelLine Line;
	Line.Level = 18;
	Line.SpeciesId = 25;
	Line.bLeader = true;
	TestTrue(TEXT("The leader with its level"), UPTPartyPanelWidget::TagOf(Line).ToString().Contains(TEXT("18")));
	Line.SpeciesId = 0;
	TestFalse(TEXT("Nothing out: no level, the warning"), UPTPartyPanelWidget::TagOf(Line).ToString().Contains(TEXT("18")));
	TestTrue(TEXT("Healthy is green"), UPTPartyPanelWidget::HealthColor(0.8f) == PTUIStyle::HealthGreen());
	TestTrue(TEXT("Low is red, not gold"), UPTPartyPanelWidget::HealthColor(0.1f) != PTUIStyle::Gold() && UPTPartyPanelWidget::HealthColor(0.1f) != PTUIStyle::HealthGreen());
	return true;
}

/** Night item 11: which icon a key has (Tools/ui/make_button_icons.py names). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTButtonIconsTest, "PT.UI.ButtonIcons", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPTButtonIconsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("A letter"), PTButtonIcons::IconName(TEXT("E")), FString(TEXT("kb_e")));
	TestEqual(TEXT("A digit"), PTButtonIcons::IconName(TEXT("Three")), FString(TEXT("kb_3")));
	TestEqual(TEXT("An F-key"), PTButtonIcons::IconName(TEXT("F2")), FString(TEXT("kb_f2")));
	TestEqual(TEXT("The pad's A"), PTButtonIcons::IconName(TEXT("Gamepad_FaceButton_Bottom")), FString(TEXT("pad_a")));
	TestEqual(TEXT("D-pad Left (Interact on the pad)"), PTButtonIcons::IconName(TEXT("Gamepad_DPad_Left")), FString(TEXT("pad_dpad_left")));
	TestEqual(TEXT("The right mouse button"), PTButtonIcons::IconName(TEXT("RightMouseButton")), FString(TEXT("mouse_right")));
	TestTrue(TEXT("A key with no icon: the letter is drawn"), PTButtonIcons::IconName(TEXT("NumPadSeven")).IsEmpty());
	return true;
}
#endif
