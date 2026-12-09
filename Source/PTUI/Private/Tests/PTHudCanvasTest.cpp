// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTCombatSettings.h"
#include "Combat/PTMoveBarWidget.h"
#include "Creatures/PTCreatureTypes.h"
#include "Framework/PTHudSettings.h"
#include "Party/PTPartyBarWidget.h"
#include "Vitals/PTTrainerXpWidget.h"
#include "PTUI.h"
#include "Hud/PTHudFrameWidget.h"
#include "Interaction/PTDialogueWidget.h"
#include "Hud/PTAlertsWidget.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTHudSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTHudCanvasTest, "PT.UI.Hud.Canvas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTHudCanvasTest::RunTest(const FString& Parameters)
{
	// The mouse on the bar: the slot under the cursor, never a hidden one, and nothing in the gaps.
	const FBox2D SlotRects[] = { FBox2D(FVector2D(0.0, 0.0), FVector2D(50.0, 50.0)), FBox2D(ForceInit), FBox2D(FVector2D(120.0, 0.0), FVector2D(170.0, 50.0)) };
	TestEqual(TEXT("A click inside the first slot"), UPTMoveBarWidget::PickUnder(SlotRects, FVector2D(10.0, 40.0)), 0);
	TestEqual(TEXT("A click inside the third slot"), UPTMoveBarWidget::PickUnder(SlotRects, FVector2D(150.0, 25.0)), 2);
	TestEqual(TEXT("A click in the gap is nobody's"), UPTMoveBarWidget::PickUnder(SlotRects, FVector2D(80.0, 25.0)), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("A click under the bar is nobody's"), UPTMoveBarWidget::PickUnder(SlotRects, FVector2D(10.0, 90.0)), static_cast<int32>(INDEX_NONE));

	// The move bar of screen 2.1: the slots split evenly around the orb.
	TestEqual(TEXT("Eight moves: four on each side of the orb"), UPTMoveBarWidget::SlotsPerSide(8), 4);
	TestEqual(TEXT("Six (the canvas's drawing): three on each side"), UPTMoveBarWidget::SlotsPerSide(6), 3);
	TestEqual(TEXT("The game's own number of slots splits evenly"), UPTMoveBarWidget::SlotsPerSide(PTCreature::NumMoveSlots) * 2, PTCreature::NumMoveSlots);

	// What the slots and the orb write.
	TestEqual(TEXT("A short cooldown shows one decimal"), UPTMoveBarWidget::FormatCooldown(2.46f).ToString().Replace(TEXT(","), TEXT(".")), FString(TEXT("2.5"))); // the separator is the culture's
	TestEqual(TEXT("A long one shows whole seconds, rounded up"), UPTMoveBarWidget::FormatCooldown(12.2f).ToString(), FString(TEXT("13")));
	TestEqual(TEXT("Never negative"), UPTMoveBarWidget::FormatCooldown(-1.f).ToString().Replace(TEXT(","), TEXT(".")), FString(TEXT("0.0")));
	TestEqual(TEXT("The orb's health"), UPTMoveBarWidget::FormatVital(299.6f, 900.f).ToString(), FString(TEXT("300/900")));
	TestEqual(TEXT("Never above the maximum"), UPTMoveBarWidget::FormatVital(950.f, 900.f).ToString(), FString(TEXT("900/900")));
	TestEqual(TEXT("Never below zero"), UPTMoveBarWidget::FormatVital(-5.f, 900.f).ToString(), FString(TEXT("0/900")));

	// The orb's health arc empties with health; the keys read the device.
	TestEqual(TEXT("Full health lights every piece"), UPTMoveBarWidget::LitSegments(1.f, 40), 40);
	TestEqual(TEXT("Half health lights half"), UPTMoveBarWidget::LitSegments(0.5f, 40), 20);
	TestEqual(TEXT("A sliver of health still shows one piece"), UPTMoveBarWidget::LitSegments(0.001f, 40), 1);
	TestEqual(TEXT("No health, no piece"), UPTMoveBarWidget::LitSegments(0.f, 40), 0);
	TestEqual(TEXT("Never more than all"), UPTMoveBarWidget::LitSegments(1.7f, 40), 40);
	const TArray<FString>& PadLabels = GetDefault<UPTHudSettings>()->GamepadSkillLabels;
	TestEqual(TEXT("The project names the pad's key of every move slot"), PadLabels.Num(), PTCreature::NumMoveSlots);
	TestEqual(TEXT("On the keyboard slot 1 reads 1"), UPTMoveBarWidget::KeyLabel(0, false, PadLabels), FString(TEXT("1")));
	TestEqual(TEXT("On the gamepad slot 1 reads A (the user's layout)"), UPTMoveBarWidget::KeyLabel(0, true, PadLabels), FString(TEXT("A")));
	TestEqual(TEXT("...slot 3 reads X"), UPTMoveBarWidget::KeyLabel(2, true, PadLabels), FString(TEXT("X")));
	TestTrue(TEXT("...and slot 5 is A with LT"), UPTMoveBarWidget::KeyLabel(4, true, PadLabels).Contains(TEXT("LT")) && UPTMoveBarWidget::KeyLabel(4, true, PadLabels).Contains(TEXT("A")));
	TestEqual(TEXT("A slot the list does not name falls back to its number"), UPTMoveBarWidget::KeyLabel(9, true, PadLabels), FString(TEXT("10")));

	// The gain by the experience bar and the level-up card.
	TestTrue(TEXT("A gain inside the level is shown"), UPTTrainerXpWidget::GainShown(3, 40, 3, 85) == 45);
	TestTrue(TEXT("No growth, nothing shown"), UPTTrainerXpWidget::GainShown(3, 40, 3, 40) == 0);
	TestTrue(TEXT("A new level shows the card, not a number that would be wrong"), UPTTrainerXpWidget::GainShown(3, 90, 4, 5) == 0);
	for (const TCHAR* Key : { TEXT("Hud.XpGain"), TEXT("Hud.LevelUp.Label"), TEXT("Hud.LevelUp.Title"), TEXT("Hud.LevelUp.Line"), TEXT("Hud.TrainerXp"), TEXT("Hud.TrainerMax") })
	{
		TestFalse(*FString::Printf(TEXT("%s has a text"), Key), FText::FromStringTable(PTUIStringTables::UI, Key).ToString().Contains(TEXT("MISSING")));
	}

	// The corner of the HUD: the radar, the place's name, the keys of the buttons.
	bool bInside = false;
	FVector2D Point = UPTHudFrameWidget::MinimapPoint(FVector2D(1500.f, 0.f), 0.f, 3000.f, 60.f, bInside);
	TestTrue(TEXT("Something ahead of the camera sits above the centre, half way at half the range"), bInside && FMath::IsNearlyEqual(Point.Y, -30.0, 0.01) && FMath::IsNearlyZero(Point.X, 0.01));
	Point = UPTHudFrameWidget::MinimapPoint(FVector2D(0.f, 1500.f), 0.f, 3000.f, 60.f, bInside);
	TestTrue(TEXT("...to the camera's right sits to the right"), bInside && FMath::IsNearlyEqual(Point.X, 30.0, 0.01) && FMath::IsNearlyZero(Point.Y, 0.01));
	Point = UPTHudFrameWidget::MinimapPoint(FVector2D(0.f, 1500.f), 90.f, 3000.f, 60.f, bInside);
	TestTrue(TEXT("The disc turns with the camera"), bInside && FMath::IsNearlyEqual(Point.Y, -30.0, 0.01) && FMath::IsNearlyZero(Point.X, 0.01));
	UPTHudFrameWidget::MinimapPoint(FVector2D(4000.f, 0.f), 0.f, 3000.f, 60.f, bInside);
	TestFalse(TEXT("Beyond the range nothing is drawn"), bInside);
	TestEqual(TEXT("A place's key is its map"), UPTHudFrameWidget::ZoneKey(TEXT("L_Starter"), false), FString(TEXT("Zone.L_Starter")));
	TestEqual(TEXT("...and its town inside the safe area"), UPTHudFrameWidget::ZoneKey(TEXT("L_Starter"), true), FString(TEXT("Zone.L_Starter.Town")));
	const UPTHudSettings* HudSettings = GetDefault<UPTHudSettings>();
	TestTrue(TEXT("The corner has its buttons"), HudSettings->SystemButtons.Num() >= 3);
	for (const FPTHudButton& Button : HudSettings->SystemButtons)
	{
		// Every button answers a key on the keyboard; on the gamepad the bag has none (it is a tile of the menu).
		TestTrue(*FString::Printf(TEXT("%s does something"), *Button.Id.ToString()), UPTHudFrameWidget::ButtonWorks(Button.Id));
		TestFalse(*FString::Printf(TEXT("%s has a keyboard key"), *Button.Id.ToString()), UPTHudFrameWidget::ButtonKey(Button, false, false).IsEmpty());
		TestEqual(*FString::Printf(TEXT("%s: a gamepad key, except the bag"), *Button.Id.ToString()), !UPTHudFrameWidget::ButtonKey(Button, true, false).IsEmpty(), Button.Id != TEXT("Bag"));
		TestTrue(*FString::Printf(TEXT("%s shows no key on touch"), *Button.Id.ToString()), UPTHudFrameWidget::ButtonKey(Button, false, true).IsEmpty());
		TestFalse(*FString::Printf(TEXT("%s has a text"), *Button.Id.ToString()),
			FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Hud.Button.%s"), *Button.Id.ToString())).ToString().Contains(TEXT("MISSING")));
	}
	TestTrue(TEXT("On a 4:3 screen the corner's buttons sit over the move bar, on a wide one beside it"),
		UPTHudFrameWidget::CornerBottom(FVector2D(1440.0, 1080.0)) > UPTHudFrameWidget::CornerBottom(FVector2D(1920.0, 1080.0)));
	TestEqual(TEXT("The ball's key on the keyboard"), UPTHudFrameWidget::ButtonKey(HudSettings->BallButton, false, false), FString(TEXT("Q")));

	// Notices (screen 2.7): the ribbon's tags, the queue of side notices, what the server makes of an announcement.
	for (uint8 Kind = 0; Kind < static_cast<uint8>(EPTAnnounceKind::Count); ++Kind)
	{
		const FString TagKey = UPTAlertsWidget::AnnounceTagKey(static_cast<EPTAnnounceKind>(Kind));
		TestFalse(*FString::Printf(TEXT("%s has a text"), *TagKey), FText::FromStringTable(PTUIStringTables::UI, TagKey).ToString().Contains(TEXT("MISSING")));
	}
	TestTrue(TEXT("The server speaks in gold, maintenance in red"), UPTAlertsWidget::AnnounceColor(EPTAnnounceKind::Server) == PTUIStyle::Gold()
		&& UPTAlertsWidget::AnnounceColor(EPTAnnounceKind::Maintenance) != PTUIStyle::Gold());
	TArray<double> Until = { 10.0, 4.0, 12.0, 13.0, 14.0, 15.0 };
	const TArray<int32> Kept = UPTAlertsWidget::KeptToasts(Until, 5.0, 4);
	TestTrue(TEXT("A notice past its time leaves and the oldest gives way when there are too many"), Kept == TArray<int32>({ 2, 3, 4, 5 }));
	TestEqual(TEXT("An announcement is trimmed to one line"), APTPlayerController::CleanAnnouncement(TEXT("  hello\nworld  ")), FString(TEXT("hello world")));
	TestTrue(TEXT("...is refused when empty"), APTPlayerController::CleanAnnouncement(TEXT("   ")).IsEmpty());
	TestEqual(TEXT("...and cut at the maximum"), APTPlayerController::CleanAnnouncement(FString::ChrN(500, TEXT('a'))).Len(), APTPlayerController::MaxAnnouncementLength);
	FFormatNamedArguments MailArgs;
	MailArgs.Add(TEXT("Count"), 3);
	TestTrue(TEXT("The mail notice says how many"), FText::Format(FText::FromStringTable(PTUIStringTables::UI, TEXT("Toast.Mail.Body")), MailArgs).ToString().Contains(TEXT("3")));

	// The quest tracker and its notices.
	const FText Goal = FText::FromString(TEXT("Defeat wild creatures"));
	TestEqual(TEXT("A quest that asks for one shows only its goal"), UPTAlertsWidget::QuestLine(Goal, 0, 1).ToString(), Goal.ToString());
	TestTrue(TEXT("One that asks for more shows how far it is"), UPTAlertsWidget::QuestLine(Goal, 3, 5).ToString().Contains(TEXT("3/5")));
	TestTrue(TEXT("...never above what it asks"), UPTAlertsWidget::QuestLine(Goal, 9, 5).ToString().Contains(TEXT("5/5")));
	TestEqual(TEXT("A count that grew is news"), UPTAlertsWidget::QuestNotice(1, false, 2, false), 1);
	TestEqual(TEXT("A quest that got done is bigger news"), UPTAlertsWidget::QuestNotice(4, false, 5, true), 2);
	TestEqual(TEXT("Nothing changed, nothing said"), UPTAlertsWidget::QuestNotice(2, false, 2, false), 0);
	TestEqual(TEXT("A quest already done says nothing again"), UPTAlertsWidget::QuestNotice(5, true, 5, true), 0);
	for (const TCHAR* Key : { TEXT("Quest.Label.Main"), TEXT("Quest.Label.Side"), TEXT("Quest.Progress"), TEXT("Toast.Quest.Updated"), TEXT("Toast.Quest.Done"),
		TEXT("Toast.Achievement"), TEXT("Toast.Quest.Line") })
	{
		TestFalse(*FString::Printf(TEXT("%s has a text"), Key), FText::FromStringTable(PTUIStringTables::UI, Key).ToString().Contains(TEXT("MISSING")));
	}

	// Screen 2.1: six moves in two arcs, a ring in two halves, the orb that can show the trainer.
	TestEqual(TEXT("Six moves in play are three on each side"), UPTMoveBarWidget::SlotsPerSide(6), 3);
	TestEqual(TEXT("The outer slot of the left side is the lowest"), UPTMoveBarWidget::SlotDrop(0, 6), 14.f);
	TestEqual(TEXT("...the one by the orb is not pushed down"), UPTMoveBarWidget::SlotDrop(2, 6), 0.f);
	TestEqual(TEXT("The right side mirrors it"), UPTMoveBarWidget::SlotDrop(5, 6), 14.f);
	TestEqual(TEXT("...by the orb, again none"), UPTMoveBarWidget::SlotDrop(3, 6), 0.f);
	TestTrue(TEXT("The health half starts at the bottom and runs up the left"), UPTMoveBarWidget::ArcAngle(0, 20, true) > 180.f && UPTMoveBarWidget::ArcAngle(19, 20, true) < 360.f
		&& UPTMoveBarWidget::ArcAngle(19, 20, true) > UPTMoveBarWidget::ArcAngle(0, 20, true));
	TestTrue(TEXT("The MP half starts at the bottom and runs up the right"), UPTMoveBarWidget::ArcAngle(0, 20, false) < 180.f && UPTMoveBarWidget::ArcAngle(19, 20, false) > 0.f
		&& UPTMoveBarWidget::ArcAngle(19, 20, false) < UPTMoveBarWidget::ArcAngle(0, 20, false));
	TestTrue(TEXT("With no creature out the orb shows the trainer"), UPTMoveBarWidget::ShowsTrainer(false, false));
	TestFalse(TEXT("With one out it shows the creature"), UPTMoveBarWidget::ShowsTrainer(true, false));
	TestTrue(TEXT("...until the corner button asks for the trainer"), UPTMoveBarWidget::ShowsTrainer(true, true));
	TestEqual(TEXT("The team's hint on the keyboard"), UPTPartyBarWidget::HintKey(false, false), FString(TEXT("PartyBar.Hint.Keys")));
	TestEqual(TEXT("...on the gamepad"), UPTPartyBarWidget::HintKey(true, false), FString(TEXT("PartyBar.Hint.Pad")));
	TestEqual(TEXT("...on touch"), UPTPartyBarWidget::HintKey(true, true), FString(TEXT("PartyBar.Hint.Touch")));
	TestTrue(TEXT("A healthy creature in the ball has no tag"), UPTPartyBarWidget::FormatState(false, 300.f).IsEmpty());

	// The finished look: every material and line icon of the HUD is in the project.
	for (const EPTUIMaterial Material : { EPTUIMaterial::Radial, EPTUIMaterial::Sphere, EPTUIMaterial::Circle, EPTUIMaterial::Capture })
	{
		TestTrue(*FString::Printf(TEXT("%s is in the project"), *PTUIStyle::MaterialPath(Material).ToString()), FPackageName::DoesPackageExist(PTUIStyle::MaterialPath(Material).GetLongPackageName()));
	}
	for (int32 IconIndex = 0; IconIndex < static_cast<int32>(EPTUIIcon::Count); ++IconIndex)
	{
		const EPTUIIcon Icon = static_cast<EPTUIIcon>(IconIndex);
		TestTrue(*FString::Printf(TEXT("%s is in the project"), *PTUIStyle::IconPath(Icon).ToString()), FPackageName::DoesPackageExist(PTUIStyle::IconPath(Icon).GetLongPackageName()));
	}
	TestEqual(TEXT("Half a cooldown left is half a wedge"), UPTMoveBarWidget::CooldownFraction(1.5f, 3.f), 0.5f);
	TestEqual(TEXT("An unknown whole shows no fraction"), UPTMoveBarWidget::CooldownFraction(1.5f, 0.f), 0.f);
	TestEqual(TEXT("Never more than the whole"), UPTMoveBarWidget::CooldownFraction(9.f, 3.f), 1.f);

	// The layers and the menu (the user's test and answers of 2026-10-22).
	TestTrue(TEXT("A box that asks something is in front of the HUD's extras"), APTPlayerController::FrontLayer > APTPlayerController::HudLayer);
	TestTrue(TEXT("The conversation box is one of the front widgets"), HudSettings->FrontWidgets.ContainsByPredicate([](const TSoftClassPtr<UUserWidget>& Class) { return Class.ToString().Contains(TEXT("PTDialogueWidget")); }));
	TestFalse(TEXT("...and no longer an ordinary extra"), HudSettings->ExtraWidgets.ContainsByPredicate([](const TSoftClassPtr<UUserWidget>& Class) { return Class.ToString().Contains(TEXT("PTDialogueWidget")); }));
	TestTrue(TEXT("The conversation box sits above the whole block of the move bar"), UPTDialogueWidget::BottomPadding >= 268.f + 18.f);
	TestTrue(TEXT("The menu has the bag as a tile"), UPTHudFrameWidget::MenuTiles().Contains(FName(TEXT("Bag"))));
	for (const FName Tile : UPTHudFrameWidget::MenuTiles())
	{
		TestFalse(*FString::Printf(TEXT("The tile %s has a text"), *Tile.ToString()),
			FText::FromStringTable(PTUIStringTables::UI, FString::Printf(TEXT("Hud.Button.%s"), *Tile.ToString())).ToString().Contains(TEXT("MISSING")));
	}

	// The quick items and their keys (the user's answer of 2026-10-21).
	using PC = APTPlayerController;
	TestEqual(TEXT("A move's own key is not a quick item"), PC::QuickSlotOfSkill(5, 6), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("The first key after the moves (7) uses the third quick item"), PC::QuickSlotOfSkill(6, 6), 2);
	TestEqual(TEXT("The next (8) uses the fourth"), PC::QuickSlotOfSkill(7, 6), 3);
	TestEqual(TEXT("There is no fifth"), PC::QuickSlotOfSkill(8, 6), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("The ball's key"), UPTMoveBarWidget::QuickKeyLabel(0, false, 6, *HudSettings), FString(TEXT("Q")));
	TestEqual(TEXT("The quick item's key"), UPTMoveBarWidget::QuickKeyLabel(1, false, 6, *HudSettings), FString(TEXT("R")));
	TestEqual(TEXT("The third quick item reads 7 on the keyboard"), UPTMoveBarWidget::QuickKeyLabel(2, false, 6, *HudSettings), FString(TEXT("7")));
	TestEqual(TEXT("...and the fourth 8"), UPTMoveBarWidget::QuickKeyLabel(3, false, 6, *HudSettings), FString(TEXT("8")));
	TestTrue(TEXT("On the gamepad they read LT with a face button"), UPTMoveBarWidget::QuickKeyLabel(2, true, 6, *HudSettings).Contains(TEXT("LT")) && UPTMoveBarWidget::QuickKeyLabel(3, true, 6, *HudSettings).Contains(TEXT("LT")));
	TestTrue(TEXT("The quick items after the ball are data"), HudSettings->QuickItemIds.Num() >= 2);

	// The pills of the team.
	TestEqual(TEXT("Half health is half a bar"), UPTPartyBarWidget::HealthFraction(450.f, 900.f), 0.5f);
	TestEqual(TEXT("A fainted one has an empty bar"), UPTPartyBarWidget::HealthFraction(0.f, 900.f), 0.f);
	TestEqual(TEXT("Never more than full"), UPTPartyBarWidget::HealthFraction(1200.f, 900.f), 1.f);
	TestEqual(TEXT("An unknown maximum shows nothing rather than a guess"), UPTPartyBarWidget::HealthFraction(300.f, 0.f), 0.f);

	// The colours of the canvas.
	TestTrue(TEXT("Health is green above half"), PTUIStyle::HealthColor(0.8f) == PTUIStyle::HealthGreen());
	TestTrue(TEXT("...gold down to a quarter"), PTUIStyle::HealthColor(0.4f) == PTUIStyle::Gold());
	TestTrue(TEXT("...red below"), PTUIStyle::HealthColor(0.1f) == PTUIStyle::Danger());
	const FSlateBrush Panel = PTUIStyle::GlassPanel(28.f);
	TestTrue(TEXT("A glass panel is a rounded box with a thin edge"), Panel.DrawAs == ESlateBrushDrawType::RoundedBox && Panel.OutlineSettings.Width == 1.f
		&& Panel.OutlineSettings.CornerRadii.X == 28.f);

	// Every type that has an icon has its colour (the stripe of a slot, the face of a pill).
	const UPTCombatSettings* Combat = GetDefault<UPTCombatSettings>();
	TestEqual(TEXT("The eighteen types have a colour"), Combat->TypeColors.Num(), 18);
	for (const TPair<FGameplayTag, TSoftObjectPtr<UTexture2D>>& Pair : Combat->TypeIcons)
	{
		TestTrue(*FString::Printf(TEXT("%s has a colour"), *Pair.Key.ToString()), Combat->TypeColors.Contains(Pair.Key));
	}
	TestFalse(TEXT("The orb's text has its entry"), FText::FromStringTable(PTUIStringTables::UI, TEXT("MoveBar.Vital")).ToString().Contains(TEXT("MISSING")));
	return true;
}

#endif
