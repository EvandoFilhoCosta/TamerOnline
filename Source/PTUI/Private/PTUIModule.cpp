// Copyright TamerOnline. All Rights Reserved.

#include "PTUI.h"
#include "Components/Image.h"
#include "Components/ButtonSlot.h"
#include "Engine/Texture2D.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Localization/PTLocalization.h"
#include "Fonts/CompositeFont.h"
#include "Engine/FontFace.h"
#include "Styling/CoreStyle.h"
#include "Internationalization/StringTableRegistry.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogPTUI);

const FName PTUIStringTables::UI(TEXT("PTUI"));

namespace PTUIFontsPrivate
{
	/** One composite font per family, built on first use from the font face assets of the settings and kept alive. */
	TSharedPtr<FStandaloneCompositeFont>& Family(EPTFont Which)
	{
		static TSharedPtr<FStandaloneCompositeFont> Fonts[3];
		return Fonts[static_cast<int32>(Which)];
	}
}

FSlateFontInfo PTUIStyle::Font(EPTFont Which, int32 Size, FName Weight)
{
	TSharedPtr<FStandaloneCompositeFont>& Composite = PTUIFontsPrivate::Family(Which);
	if (!Composite.IsValid())
	{
		Composite = MakeShared<FStandaloneCompositeFont>();
		for (const FPTFontFace& Face : GetDefault<UPTUIFontSettings>()->Faces)
		{
			// Nine small assets, loaded once when the first widget is built.
			const UFontFace* Asset = Face.Family == Which ? Cast<UFontFace>(Face.Face.TryLoad()) : nullptr;
			if (Asset)
			{
				FTypefaceEntry& Entry = Composite->DefaultTypeface.Fonts.AddDefaulted_GetRef();
				Entry.Name = Face.Weight;
				Entry.Font = FFontData(Asset);
			}
		}
	}
	if (Composite->DefaultTypeface.Fonts.IsEmpty())
	{
		// The assets are not there (a tree without the import): the engine's font, at the same size.
		FSlateFontInfo Fallback = FCoreStyle::GetDefaultFontStyle("Regular", Size);
		return Fallback;
	}
	const bool bHasWeight = Composite->DefaultTypeface.Fonts.ContainsByPredicate([Weight](const FTypefaceEntry& Entry) { return Entry.Name == Weight; });
	return FSlateFontInfo(Composite, static_cast<float>(Size), bHasWeight ? Weight : Composite->DefaultTypeface.Fonts[0].Name);
}

void PTUIStyle::SetFont(UTextBlock* Text, EPTFont Which, int32 Size, FName Weight)
{
	if (Text)
	{
		Text->SetFont(Font(Which, Size, Weight));
	}
}

void PTUIStyle::SetFontSize(UTextBlock* Text, int32 Size)
{
	SetFont(Text, EPTFont::Text, Size, TEXT("SemiBold"));
}

class FPTUIModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogPTUI, Log, TEXT("PTUI module started"));
		RegisterStringTables();
		PTLocalization::RegisterTable(PTUIStringTables::UI);
		// The last module with texts: the player's language is picked now (never in a server or an unattended run).
		PTLocalization::ApplyStartupCulture();
	}

private:
	/** Code String Tables: player-facing text of placeholder screens, localizable without an asset. */
	static void RegisterStringTables()
	{
		LOCTABLE_NEW("PTUI", "PTUI");
		LOCTABLE_SETSTRING("PTUI", "Pass.Title", "Season pass");
		LOCTABLE_SETSTRING("PTUI", "Pass.Season.Embers", "Embers and Tide");
		LOCTABLE_SETSTRING("PTUI", "Pass.Free", "FREE · everyone");
		LOCTABLE_SETSTRING("PTUI", "Pass.Premium", "PREMIUM");
		LOCTABLE_SETSTRING("PTUI", "Pass.Standby", "Premium: to be defined with the diamond store, standby.");
		LOCTABLE_SETSTRING("PTUI", "Pass.Description",
			"Play quests, defeat wild creatures, clear dungeons and register caught species to earn pass XP.");
		LOCTABLE_SETSTRING("PTUI", "Pass.Locked", "Locked");
		LOCTABLE_SETSTRING("PTUI", "Pass.Claimed", "Claimed");
		LOCTABLE_SETSTRING("PTUI", "Pass.Ready", "Ready to claim");
		LOCTABLE_SETSTRING("PTUI", "Pass.Close", "Back · close");
		LOCTABLE_SETSTRING("PTUI", "Pass.Previous", "< Previous levels");
		LOCTABLE_SETSTRING("PTUI", "Pass.Next", "Next levels >");
		LOCTABLE_SETSTRING("PTUI", "Pass.Claim", "Claim selected reward");
		LOCTABLE_SETSTRING("PTUI", "Pass.Status", "Level {0} · {1} / {2} XP · {3} hours left");
		LOCTABLE_SETSTRING("PTUI", "Pass.Reward", "LEVEL {0} · {1} ×{2}");
		LOCTABLE_SETSTRING("PTUI", "Pass.Inactive", "No active season.");
		LOCTABLE_SETSTRING("PTUI", "Pass.Controls",
			"Right stick: select · LB/RB: level group · Interact: claim · Back: close");
		LOCTABLE_SETSTRING("PTUI", "Pass.Refused", "This reward cannot be claimed now.");
		LOCTABLE_SETSTRING("PTUI", "Pass.Delivered", "Reward delivered. Bag overflow goes to your mail.");

		LOCTABLE_SETSTRING("PTUI", "BodySelect.Title", "Choose your trainer");

		// Interaction prompt (UPTInteractionWidget). {Key} is a key label, {Action} the interactable's verb ("Read").
		LOCTABLE_SETSTRING("PTUI", "Interact.Prompt.Key", "[{Key}] {Action}");
		LOCTABLE_SETSTRING("PTUI", "Interact.Prompt.Touch", "Tap: {Action}");
		LOCTABLE_SETSTRING("PTUI", "Interact.TouchBadge", "◉");
		LOCTABLE_SETSTRING("PTUI", "Target.Plate", "{Name} · target");
		// Move bar (UPTMoveBarWidget, M2 S6). {Cost} MP, {Seconds} of cooldown left.
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Detail", "{Cost} MP");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.DetailCooldown", "{Cost} MP - {Seconds}s");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Empty", "-");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Vital", "{Current}/{Max}");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Hp", "HP {0}");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Mp", "MP {0}");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Trainer", "Trainer");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Level", "LEVEL {0}");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Plus", "+");
		LOCTABLE_SETSTRING("PTUI", "MoveBar.Count", "×{0}");
		// The trainer's level pill and experience bar (screen 2.1 of the canvas).
		LOCTABLE_SETSTRING("PTUI", "Hud.TrainerXp", "Trainer · {Xp} / {Next} XP · {Percent}%");
		LOCTABLE_SETSTRING("PTUI", "Hud.TrainerMax", "Trainer · last level");
		LOCTABLE_SETSTRING("PTUI", "Hud.XpGain", "+{Xp} XP");
		// Status chips on health displays. The short codes deliberately localize.
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Burn", "BRN");
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Poison", "PSN");
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Paralysis", "PAR");
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Sleep", "SLP");
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Freeze", "FRZ");
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Confusion", "CNF");
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Seconds", "{Seconds}s");
		LOCTABLE_SETSTRING("PTUI", "Status.Chip.Format", "{Code} {Time}");
		LOCTABLE_SETSTRING("PTUI", "Number.Xp", "+{Xp} XP");
		LOCTABLE_SETSTRING("PTUI", "Number.Item", "+{Count} {Item}");
		LOCTABLE_SETSTRING("PTUI", "Number.More", "+{Count} more");
		LOCTABLE_SETSTRING("PTUI", "Hud.LevelUp.Label", "LEVEL");
		LOCTABLE_SETSTRING("PTUI", "Hud.LevelUp.Title", "LEVEL UP!");
		LOCTABLE_SETSTRING("PTUI", "Hud.LevelUp.Line", "Your creatures grow stronger with you.");
		// The Start menu (ui.md 4.1): tiles, their hints, the trainer line and the quick items line.
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Team", "Team");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Team", "Your creatures, their moves and upgrades.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Bag", "Bag");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Bag", "Everything you carry, in one place.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Dex", "Index");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Dex", "Every creature seen and caught.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Quests", "Quests");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Quests", "Main, side and daily quests.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Map", "Map");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Map", "The big map, with markers and quests.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Events", "Events");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Events", "The daily login prize, season events and the world boss.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Social", "Social");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Social", "Friends, party and guild.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Pass", "Pass");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Pass", "The season pass and the quests of the week.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Profile", "Profile");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Profile", "Trainer level and experience, bonus outfit, look and titles.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Shop", "Shop");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Shop", "Looks, VIP and diamonds. No power in battle.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Achievements", "Achievements");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Achievements", "Achievements, titles and ranking.");
		LOCTABLE_SETSTRING("PTUI", "Start.Tile.Settings", "Settings");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Settings", "Graphics, controls, audio, interface and language.");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Settings", "graphics, audio and accessibility");
		// The options panel.
		LOCTABLE_SETSTRING("PTUI", "Options.Title", "Options");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_Left2D", "Left stick");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_FaceButton_Bottom", "A");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_FaceButton_Top", "Y");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_FaceButton_Left", "X");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_FaceButton_Right", "B");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_LeftTrigger", "LT");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_RightTrigger", "RT");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_LeftShoulder", "LB");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_RightShoulder", "RB");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_RightThumbstick", "R3");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_LeftThumbstick", "L3");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_Special_Right", "Start");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_Special_Left", "View");
		LOCTABLE_SETSTRING("PTUI", "Options.WaitKeyboardHint", "Press a keyboard key. Esc cancels. Mouse and controller inputs are ignored.");
		LOCTABLE_SETSTRING("PTUI", "Options.KeySeparator", ", ");
		LOCTABLE_SETSTRING("PTUI", "Options.General", "General");
		LOCTABLE_SETSTRING("PTUI", "Options.Controls", "Controls");
		LOCTABLE_SETSTRING("PTUI", "Options.Action", "Action");
		LOCTABLE_SETSTRING("PTUI", "Options.Keyboard", "Keyboard and mouse");
		LOCTABLE_SETSTRING("PTUI", "Options.Gamepad", "Controller (fixed)");
		LOCTABLE_SETSTRING("PTUI", "Options.Touch", "Touch");
		LOCTABLE_SETSTRING("PTUI", "Options.NotApplicable", "—");
		LOCTABLE_SETSTRING("PTUI", "Options.ViaMenu", "Via Start menu");
		LOCTABLE_SETSTRING("PTUI", "Options.PartyPad", "D-pad: select; RT: release");
		LOCTABLE_SETSTRING("PTUI", "Options.MapPad", "Hold View");
		LOCTABLE_SETSTRING("PTUI", "Options.TouchStick", "On-screen joystick");
		LOCTABLE_SETSTRING("PTUI", "Options.TouchPinch", "Two-finger pinch");
		LOCTABLE_SETSTRING("PTUI", "Options.TouchPrompt", "Tap the prompt");
		LOCTABLE_SETSTRING("PTUI", "Options.TouchParty", "Tap the party slot");
		LOCTABLE_SETSTRING("PTUI", "Options.TouchButton", "On-screen button");
		LOCTABLE_SETSTRING("PTUI", "Options.Chord", "{0} + {1}");
		LOCTABLE_SETSTRING("PTUI", "Options.Waiting", "Press a key…");
		LOCTABLE_SETSTRING("PTUI", "Options.RemapHint", "Click a key to change it. Used keys swap. Esc is fixed. Pad: D-pad/stick select, A rebind, LB/RB tabs, B close.");
		LOCTABLE_SETSTRING("PTUI", "Options.WaitHint", "Press a keyboard or mouse key. Esc cancels. Controller keys are ignored.");
		LOCTABLE_SETSTRING("PTUI", "Options.PartyKeys", "{0}: choose creature · {1}: release / recall");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Move.W", "Move forward");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Move.S", "Move backward");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Move.A", "Move left");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Move.D", "Move right");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_SelectTarget", "Select / walk to cursor");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Interact", "Interact / command attack");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_ThrowBall", "Throw ball");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_QuickItem", "Quick item 1");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_TogglePartner", "Release / recall partner");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Zoom", "Camera zoom");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Emote", "Emote / emote wheel");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Bag", "Bag");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Menu", "Menu (fixed)");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Map", "Map");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Dex", "Creature index");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Moves", "Moves panel");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_ToggleCamera", "Camera: top-down / third person");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_DirectControl", "Control the creature");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_PartnerStay", "Stay / follow / dodge");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_CycleBall", "Next ball type");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill1", "Move 1");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill2", "Move 2");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill3", "Move 3");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill4", "Move 4");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill5", "Move 5");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill6", "Move 6");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill7", "Quick item 3");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Skill8", "Quick item 4");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Party1", "Release team slot 1");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Party2", "Release team slot 2");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Party3", "Release team slot 3");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Party4", "Release team slot 4");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Party5", "Release team slot 5");
		LOCTABLE_SETSTRING("PTUI", "Options.Action.IA_Party6", "Release team slot 6");
		LOCTABLE_SETSTRING("PTUI", "Options.Quality", "Quality");
		LOCTABLE_SETSTRING("PTUI", "Options.Quality.Low", "Low");
		LOCTABLE_SETSTRING("PTUI", "Options.Quality.Medium", "Medium");
		LOCTABLE_SETSTRING("PTUI", "Options.Quality.High", "High");
		LOCTABLE_SETSTRING("PTUI", "Options.Quality.Epic", "Epic");
		LOCTABLE_SETSTRING("PTUI", "Options.MasterVolume", "Master volume");
		LOCTABLE_SETSTRING("PTUI", "Options.MusicVolume", "Music");
		LOCTABLE_SETSTRING("PTUI", "Options.EffectsVolume", "Effects");
		LOCTABLE_SETSTRING("PTUI", "Options.Language", "Language");
		LOCTABLE_SETSTRING("PTUI", "Options.Language.Portuguese", "Portuguese");
		LOCTABLE_SETSTRING("PTUI", "Options.Language.English", "English");
		LOCTABLE_SETSTRING("PTUI", "Options.UiScale", "UI size");
		LOCTABLE_SETSTRING("PTUI", "Options.CameraShake", "Camera shake");
		LOCTABLE_SETSTRING("PTUI", "Options.On", "On");
		LOCTABLE_SETSTRING("PTUI", "Options.Off", "Off");
		LOCTABLE_SETSTRING("PTUI", "Options.Apply", "Apply");
		LOCTABLE_SETSTRING("PTUI", "Options.Close", "Close");
		LOCTABLE_SETSTRING("PTUI", "Panel.Close.X", "X");
		LOCTABLE_SETSTRING("PTUI", "Start.Level", "Level {0}");
		LOCTABLE_SETSTRING("PTUI", "Start.Xp", "{0}% to level {1}");
		LOCTABLE_SETSTRING("PTUI", "Start.Place", "{0} · {1}");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Soon", "coming soon");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Team", "{0}/{1} · moves");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Bag", "{0} stacks");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Dex", "{0} seen · {1} caught");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Quests", "{0} open · {1} done");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Achievements", "{0} of {1}");
		LOCTABLE_SETSTRING("PTUI", "Start.Quick.Label", "Quick items");
		LOCTABLE_SETSTRING("PTUI", "Start.Quick.Slot", "{0} · {1}");
		LOCTABLE_SETSTRING("PTUI", "Start.Quick.None", "nothing to use");
		LOCTABLE_SETSTRING("PTUI", "Start.Hint.Quick", "Change what this quick slot uses: each press picks the next item you carry.");
		LOCTABLE_SETSTRING("PTUI", "Start.Key.Open", "Open");
		LOCTABLE_SETSTRING("PTUI", "Start.Key.Back", "Back to the game");
		LOCTABLE_SETSTRING("PTUI", "Start.Leave.Character", "Change character");
		LOCTABLE_SETSTRING("PTUI", "Start.Leave.Quit", "Quit the game");
		LOCTABLE_SETSTRING("PTUI", "Hud.Button.Bag", "Bag");
		LOCTABLE_SETSTRING("PTUI", "Hud.Button.Map", "Map");
		LOCTABLE_SETSTRING("PTUI", "Hud.Button.Menu", "Menu");
		LOCTABLE_SETSTRING("PTUI", "Hud.Soon.Body", "{0}: coming soon. This screen is not built yet.");
		LOCTABLE_SETSTRING("PTUI", "Hud.Soon.Ok", "OK");
		LOCTABLE_SETSTRING("PTUI", "Hud.Menu.Body", "What do you want to open?");
		LOCTABLE_SETSTRING("PTUI", "Hud.Menu.Close", "Close");
		LOCTABLE_SETSTRING("PTUI", "Hud.Button.Moves", "Moves");
		LOCTABLE_SETSTRING("PTUI", "Hud.Button.Dex", "Index");
		LOCTABLE_SETSTRING("PTUI", "Hud.Ball", "{Name} x{Count}");
		LOCTABLE_SETSTRING("PTUI", "Hud.North", "N");
		LOCTABLE_SETSTRING("PTUI", "Hud.BallAim", "Click a fainted creature");
		// Notices (screen 2.7): the tag of the ribbon by who speaks, and the side notices the game writes itself.
		LOCTABLE_SETSTRING("PTUI", "Alert.Tag.Server", "SERVER");
		LOCTABLE_SETSTRING("PTUI", "Alert.Tag.Event", "EVENT");
		LOCTABLE_SETSTRING("PTUI", "Alert.Tag.Maintenance", "MAINTENANCE");
		LOCTABLE_SETSTRING("PTUI", "Alert.Tag.Staff", "GM");
		LOCTABLE_SETSTRING("PTUI", "Toast.Mail.Title", "New mail");
		// The quest tracker (screen 7.2 as a provisional look) and its notices.
		LOCTABLE_SETSTRING("PTUI", "Quest.Label.Main", "MAIN");
		LOCTABLE_SETSTRING("PTUI", "Quest.Label.Side", "SIDE");
		LOCTABLE_SETSTRING("PTUI", "Quest.Progress", "{Goal} · {Count}/{Needed}");
		LOCTABLE_SETSTRING("PTUI", "Journal.Title", "Quests");
		LOCTABLE_SETSTRING("PTUI", "Journal.Summary", "{0} open · {1} done");
		LOCTABLE_SETSTRING("PTUI", "Journal.Filter.All", "All");
		LOCTABLE_SETSTRING("PTUI", "Journal.Kind.Main", "Main");
		LOCTABLE_SETSTRING("PTUI", "Journal.Kind.Side", "Side");
		LOCTABLE_SETSTRING("PTUI", "Journal.Kind.Achievement", "Achievements");
		LOCTABLE_SETSTRING("PTUI", "Journal.KindDone", "{0} · done");
		LOCTABLE_SETSTRING("PTUI", "Journal.Meta", "{0} · {1}");
		LOCTABLE_SETSTRING("PTUI", "Journal.State.Open", "in progress");
		LOCTABLE_SETSTRING("PTUI", "Journal.State.Done", "done");
		LOCTABLE_SETSTRING("PTUI", "Journal.Goal", "Goal");
		LOCTABLE_SETSTRING("PTUI", "Journal.Progress", "{0} / {1}");
		LOCTABLE_SETSTRING("PTUI", "Journal.Rewards", "Rewards");
		LOCTABLE_SETSTRING("PTUI", "Journal.Reward.Xp", "{0} experience");
		LOCTABLE_SETSTRING("PTUI", "Journal.Reward.Money", "{0} coins");
		LOCTABLE_SETSTRING("PTUI", "Journal.Reward.Item", "{0} x {1}");
		LOCTABLE_SETSTRING("PTUI", "Journal.NoReward", "No reward");
		LOCTABLE_SETSTRING("PTUI", "Journal.Empty", "Nothing here yet.");
		LOCTABLE_SETSTRING("PTUI", "Toast.Quest.Updated", "Quest updated");
		LOCTABLE_SETSTRING("PTUI", "Toast.Quest.Done", "Quest complete");
		LOCTABLE_SETSTRING("PTUI", "Toast.Achievement", "Achievement unlocked");
		LOCTABLE_SETSTRING("PTUI", "Toast.Quest.Line", "{Title} · {Count}/{Needed}");
		LOCTABLE_SETSTRING("PTUI", "Toast.Mail.Body", "{Count} {Count}|plural(one=item,other=items) did not fit in the bag and went to the mail.");
		// The party bar (equipe.md): "F1 Creature004" over "HP 45" / "Out" / "Fainted".
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Slot", "F{Key} {Name}");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.HP", "HP {HP}");
		// The account screens (UPTLoginWidget, M5).
		LOCTABLE_SETSTRING("PTUI", "Login.Brand", "Tamer Online");
		LOCTABLE_SETSTRING("PTUI", "Login.Brand.Online", "Online");
		LOCTABLE_SETSTRING("PTUI", "Login.Pitch", "Catch creatures, build your team and explore an online world with thousands of trainers.");
		LOCTABLE_SETSTRING("PTUI", "Login.News", "News");
		LOCTABLE_SETSTRING("PTUI", "Login.News.1", "Backpacks and wallet are now in the inventory");
		LOCTABLE_SETSTRING("PTUI", "Login.News.2", "Wild creatures roam and defend their territory");
		LOCTABLE_SETSTRING("PTUI", "Login.Step.Login", "Step 1 of 3 · account");
		LOCTABLE_SETSTRING("PTUI", "Login.Step.Worlds", "Step 2 of 3 · world");
		LOCTABLE_SETSTRING("PTUI", "Login.Step.Characters", "Step 3 of 3 · character");
		LOCTABLE_SETSTRING("PTUI", "Login.Context.Login", "Use your account to continue.");
		LOCTABLE_SETSTRING("PTUI", "Login.Context.Worlds", "Choose where your characters live.");
		LOCTABLE_SETSTRING("PTUI", "Login.Context.Characters", "Choose a trainer or create one in an empty slot.");
		LOCTABLE_SETSTRING("PTUI", "Loading.Server", "Brazil server · channel 2");
		LOCTABLE_SETSTRING("PTUI", "Loading.Kind", "Region 1 · route");
		LOCTABLE_SETSTRING("PTUI", "Loading.Place", "Green Forest");
		LOCTABLE_SETSTRING("PTUI", "Loading.Sub", "Grass and Bug wild creatures. Suggested level 4–8.");
		LOCTABLE_SETSTRING("PTUI", "Loading.Tip.Label", "Tip");
		LOCTABLE_SETSTRING("PTUI", "Loading.Progress", "Loading the world · {Percent}%");
		LOCTABLE_SETSTRING("PTUI", "Loading.Tip.1", "Hold the team button to switch creatures without opening a menu.");
		LOCTABLE_SETSTRING("PTUI", "Loading.Tip.2", "A creature standing in front protects its trainer from attacks.");
		LOCTABLE_SETSTRING("PTUI", "Loading.Tip.3", "The town's centre heals your entire team for free.");
		LOCTABLE_SETSTRING("PTUI", "Loading.Tip.4", "Use the map to find shops, healers and dungeon entrances.");
		LOCTABLE_SETSTRING("PTUI", "Loading.Tip.5", "Keep one free team slot when you set out to catch creatures.");
		LOCTABLE_SETSTRING("PTUI", "Loading.Tip.6", "World hazards can hurt a trainer even while a creature is out.");
		LOCTABLE_SETSTRING("PTUI", "Login.Title.Login", "Sign in");
		LOCTABLE_SETSTRING("PTUI", "Login.Title.Worlds", "Choose a world");
		LOCTABLE_SETSTRING("PTUI", "Login.Title.Characters", "Your characters");
		LOCTABLE_SETSTRING("PTUI", "Login.Title.Create", "New character");
		LOCTABLE_SETSTRING("PTUI", "Create.Title", "New trainer");
		LOCTABLE_SETSTRING("PTUI", "Create.Name", "Name");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Hint", "Type a name");
		LOCTABLE_SETSTRING("PTUI", "Create.Roll", "Random");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Ok", "This name can be used");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Short", "A name has at least 3 letters");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Long", "A name has at most 16 letters");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Bad", "Only letters and single spaces");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Rules", "3 to 16 letters, no numbers. The name is unique in its world.");
		LOCTABLE_SETSTRING("PTUI", "Create.Body", "Body");
		LOCTABLE_SETSTRING("PTUI", "Create.Body.Number", "Body {0}");
		LOCTABLE_SETSTRING("PTUI", "Create.Skin", "Skin tone");
		LOCTABLE_SETSTRING("PTUI", "Create.Hair", "Hair style");
		LOCTABLE_SETSTRING("PTUI", "Create.Hair.Number", "Style {0}");
		LOCTABLE_SETSTRING("PTUI", "Create.Hair.None", "None");
		LOCTABLE_SETSTRING("PTUI", "Create.HairColor", "Hair colour");
		LOCTABLE_SETSTRING("PTUI", "Create.Slot.Hair", "Hair piece");
		LOCTABLE_SETSTRING("PTUI", "Create.Slot.Hat", "Headwear");
		LOCTABLE_SETSTRING("PTUI", "Create.Slot.Top", "Shirt");
		LOCTABLE_SETSTRING("PTUI", "Create.Slot.Bottom", "Trousers");
		LOCTABLE_SETSTRING("PTUI", "Create.Slot.Shoes", "Footwear");
		LOCTABLE_SETSTRING("PTUI", "Create.Slot.Accessory", "Accessory");
		LOCTABLE_SETSTRING("PTUI", "Create.SlotColor", "Colour");
		LOCTABLE_SETSTRING("PTUI", "Create.None", "None");
		LOCTABLE_SETSTRING("PTUI", "Create.Note", "All of this can be changed later at the town's mirror. You choose your first creature at the laboratory, inside the game.");
		LOCTABLE_SETSTRING("PTUI", "Create.TurnLeft", "Turn left");
		LOCTABLE_SETSTRING("PTUI", "Create.TurnRight", "Turn right");
		LOCTABLE_SETSTRING("PTUI", "Create.Back", "Back");
		LOCTABLE_SETSTRING("PTUI", "Create.Confirm", "Create character");
		LOCTABLE_SETSTRING("PTUI", "Faint.Tag", "Without protection");
		LOCTABLE_SETSTRING("PTUI", "Faint.Title", "You fainted");
		LOCTABLE_SETSTRING("PTUI", "Faint.Body", "Your trainer was hit with no creature standing in front of it.");
		LOCTABLE_SETSTRING("PTUI", "Faint.Place", "You come back at: {0}");
		LOCTABLE_SETSTRING("PTUI", "Faint.Xp", "Trainer experience lost: {0}");
		LOCTABLE_SETSTRING("PTUI", "Faint.XpNone", "No trainer experience lost");
		LOCTABLE_SETSTRING("PTUI", "Faint.Items", "No item is lost");
		LOCTABLE_SETSTRING("PTUI", "Faint.Count", "Back in {0} s…");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Count", "x{0}");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Wallet", "goes to your wallet");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Auto", "Take everything by itself: VIP only");
		LOCTABLE_SETSTRING("PTUI", "Studio.Title", "Character studio / NPC preview");
		LOCTABLE_SETSTRING("PTUI", "Studio.Name", "Name (3–16 letters)");
		LOCTABLE_SETSTRING("PTUI", "Studio.Male", "Male body");
		LOCTABLE_SETSTRING("PTUI", "Studio.Female", "Female body");
		LOCTABLE_SETSTRING("PTUI", "Studio.Skin", "Skin colour");
		LOCTABLE_SETSTRING("PTUI", "Studio.Hair", "Eyebrow colour");
		LOCTABLE_SETSTRING("PTUI", "Studio.Eyes", "Eye colour");
		LOCTABLE_SETSTRING("PTUI", "Studio.Shirt", "Shirt on / off");
		LOCTABLE_SETSTRING("PTUI", "Studio.Pants", "Trousers on / off");
		LOCTABLE_SETSTRING("PTUI", "Studio.ShirtColor", "Shirt colour");
		LOCTABLE_SETSTRING("PTUI", "Studio.PantsColor", "Trousers colour");
		LOCTABLE_SETSTRING("PTUI", "Studio.Left", "Rotate left");
		LOCTABLE_SETSTRING("PTUI", "Studio.Right", "Rotate right");
		LOCTABLE_SETSTRING("PTUI", "Studio.Closer", "Zoom in");
		LOCTABLE_SETSTRING("PTUI", "Studio.Farther", "Zoom out");
		LOCTABLE_SETSTRING("PTUI", "Studio.Animation", "Idle / walk / run");
		LOCTABLE_SETSTRING("PTUI", "Studio.Reset", "Restore preset");
		LOCTABLE_SETSTRING("PTUI", "Studio.Old", "Original trainer");
		LOCTABLE_SETSTRING("PTUI", "Studio.Close", "Return to game");
		LOCTABLE_SETSTRING("PTUI", "Studio.Confirm", "Create character");
		LOCTABLE_SETSTRING("PTUI", "Studio.Invalid", "Invalid appearance");
		LOCTABLE_SETSTRING("PTUI", "Studio.Status", "Body {0} · animation {1}\nNPC: female preset\nArrows / D-pad: select; Enter / A: use");
		LOCTABLE_SETSTRING("PTUI", "Login.Email", "E-mail");
		LOCTABLE_SETSTRING("PTUI", "Login.Password", "Password");
		LOCTABLE_SETSTRING("PTUI", "Login.CharacterName", "Name (3 to 16 letters)");
		LOCTABLE_SETSTRING("PTUI", "Login.SignIn", "Sign in");
		LOCTABLE_SETSTRING("PTUI", "Login.SignUp", "Create account");
		LOCTABLE_SETSTRING("PTUI", "Login.SignOut", "Sign out");
		LOCTABLE_SETSTRING("PTUI", "Login.Close", "Close");
		LOCTABLE_SETSTRING("PTUI", "Login.Back", "Back");
		LOCTABLE_SETSTRING("PTUI", "Login.NewCharacter", "+ New character");
		LOCTABLE_SETSTRING("PTUI", "Login.Create", "Create");
		LOCTABLE_SETSTRING("PTUI", "Login.Play", "Play as {Name}");
		LOCTABLE_SETSTRING("PTUI", "Login.Delete", "Delete {Name}");
		LOCTABLE_SETSTRING("PTUI", "Login.ConfirmDelete", "Really delete {Name}? Click again");
		LOCTABLE_SETSTRING("PTUI", "Login.Level", "level");
		LOCTABLE_SETSTRING("PTUI", "Login.Wait", "One moment...");
		LOCTABLE_SETSTRING("PTUI", "Login.ConfirmEmail", "Account created. Open the e-mail we sent you to confirm it, then sign in.");
		LOCTABLE_SETSTRING("PTUI", "Login.TicketReady", "Entering the world at {Address}...");
		LOCTABLE_SETSTRING("PTUI", "Login.Language", "Language: English (tap for Português)");
		LOCTABLE_SETSTRING("PTUI", "Online.Kick.InUse", "Your character is in use in another session.");
		LOCTABLE_SETSTRING("PTUI", "Online.Kick.Elsewhere", "Your account logged in somewhere else.");
		LOCTABLE_SETSTRING("PTUI", "Login.NotConfigured", "This build has no backend configured.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.NoConnection", "No answer from the server. Check your connection.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.BadCredentials", "Wrong e-mail or password.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.EmailNotConfirmed", "Confirm your e-mail first (open the message we sent you).");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.EmailInUse", "That e-mail already has an account.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.WeakPassword", "A password has at least 8 characters, with a letter and a number.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.TooManyAttempts", "Too many wrong passwords. Wait a moment and try again.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.NeedEmail", "Type your e-mail first.");
		LOCTABLE_SETSTRING("PTUI", "Login.Forgot", "I forgot my password");
		LOCTABLE_SETSTRING("PTUI", "Login.ForgotSent", "If that e-mail has an account, a message with the link to a new password is on its way.");
		LOCTABLE_SETSTRING("PTUI", "Login.Resend", "Send the confirmation e-mail again");
		LOCTABLE_SETSTRING("PTUI", "Login.ResendSent", "Sent. Open the e-mail to confirm the account, then sign in.");
		LOCTABLE_SETSTRING("PTUI", "Login.Keyboard.Shift", "Aa");
		LOCTABLE_SETSTRING("PTUI", "Login.Keyboard.Space", "space");
		LOCTABLE_SETSTRING("PTUI", "Login.Keyboard.Back", "erase");
		LOCTABLE_SETSTRING("PTUI", "Login.Keyboard.Done", "done");
		LOCTABLE_SETSTRING("PTUI", "Login.Keyboard.Typing", "Typing: {0}");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.BadEmail", "That is not a valid e-mail and password.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.TooManyEmails", "Too many e-mails sent. Wait a few minutes.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.TooManyRequests", "Too many tries. Wait a moment.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.NameTaken", "That name is taken (or reserved).");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.NameInvalid", "A name has 3 to 16 letters, single spaces, no numbers.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.NoSlot", "You already have every character this world allows.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.WorldClosed", "That world is closed for now.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.NoServer", "No game server is running right now. (Development: start Tools\\dev\\Start-DevServer.bat first.)");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.CharacterMissing", "That character is not there any more.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.NotLoggedIn", "Your session ended. Sign in again.");
		LOCTABLE_SETSTRING("PTUI", "Login.Error.Unknown", "Something went wrong. Try again.");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Out", "ACTIVE");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Hint.Keys", "click or F1 to F6 to swap");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Hint.Pad", "D-pad up and down swaps the creature");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Hint.Touch", "tap to swap");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Staying", "Staying");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Ball", "Ball: {Name} x{Count}");
		LOCTABLE_SETSTRING("PTUI", "Touch.CycleBall", "Next ball");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Attacking", "Attacking");
		LOCTABLE_SETSTRING("PTUI", "PartyBar.Fainted", "FAINTED");
		// The bag panel (UPTBagWidget, M3): title, wallet, rows and the refusal texts ("ItemResult.<EPTItemResult>").
		LOCTABLE_SETSTRING("PTUI", "Bag.Title", "Bag ({Used}/{Slots})");
		LOCTABLE_SETSTRING("PTUI", "Bag.Wallet", "Money: {Amount}");
		LOCTABLE_SETSTRING("PTUI", "Bag.Close", "B / Esc: close");
		LOCTABLE_SETSTRING("PTUI", "Bag.Depot.Title", "Item depot ({Used}/{Slots})");
		LOCTABLE_SETSTRING("PTUI", "Bag.Item", "{Name} x{Count}");
		LOCTABLE_SETSTRING("PTUI", "Bag.ItemSingle", "{Name}");
		LOCTABLE_SETSTRING("PTUI", "Bag.Backpack", "{Name} ({Used}/{Slots})");
		LOCTABLE_SETSTRING("PTUI", "Bag.Indent", "   - {0}");
		LOCTABLE_SETSTRING("PTUI", "Bag.Use", "> use on your creature");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.All", "All");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Consumables", "Consumables");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Balls", "Balls");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Stones", "Stones");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.TMs", "TMs");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Equipment", "Equipment");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Materials", "Materials");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Furniture", "Furniture");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Outfits", "Outfits");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.KeyItems", "Key items");
		LOCTABLE_SETSTRING("PTUI", "Bag.Tab.Backpacks", "Backpacks");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.MoveBag", "Move to the bag");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.MoveBackpack", "Move to a backpack");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.MoveDepot", "Move to the depot");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Use", "Use on the active creature");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Announce", "Make an announcement");
		LOCTABLE_SETSTRING("PTUI", "Bag.Announce", "Announce...");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Throw", "Throw at a fainted creature");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.SelectBall", "Use on the ball key (Q)");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Split", "Split the stack");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Merge", "Join with the other stack");
		LOCTABLE_SETSTRING("PTUI", "Bag.Resize", "Drag to the sides to make the bag wider or narrower");
		LOCTABLE_SETSTRING("PTUI", "Bag.Quick.BallOnly", "That place is the ball key's: drop a ball there.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Discard", "Throw away");
		LOCTABLE_SETSTRING("PTUI", "Bag.Split.Body", "{0}: you have {1}. How many go to a new stack?");
		LOCTABLE_SETSTRING("PTUI", "Bag.Split.One", "One");
		LOCTABLE_SETSTRING("PTUI", "Bag.Split.Half", "Half ({0})");
		LOCTABLE_SETSTRING("PTUI", "Bag.Split.NoRoom", "No free space to split this stack.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Discard.Body", "Throw away {0}? It is gone for good.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Discard.One", "Throw away one");
		LOCTABLE_SETSTRING("PTUI", "Bag.Discard.All", "Throw away all ({0})");
		LOCTABLE_SETSTRING("PTUI", "Bag.Discard.It", "Throw it away");
		LOCTABLE_SETSTRING("PTUI", "Bag.Choice.Cancel", "Cancel");
		LOCTABLE_SETSTRING("PTUI", "Bag.Aim.Hint", "Click your creature to use the item. Esc puts it away.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Quick.NotUsable", "Only items you can use go on the quick slots.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Evolve", "Evolve a creature");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Quick1", "Put in quick slot 1");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Quick2", "Put in quick slot 2");
		LOCTABLE_SETSTRING("PTUI", "Bag.Action.Quick3", "Put in quick slot 3");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Title", "Bag");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Capacity", "{Used} of {Slots} spaces - everything in one place");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Meta", "{0} - {1}");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.TabCount", "{0} {1}");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Quantity", "Quantity");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Binding", "Binding");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Value", "Sale value");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Where", "Place");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Empty", "Choose an item to see its details.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Description.Usable", "Usable on the active creature. Effect amount: {Amount}. Maximum stack: {MaxStack}.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Description.Ball", "A capture ball with a {Multiplier}x chance factor. Maximum stack: {MaxStack}.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Description.Stone", "An evolution item. Use it on a compatible creature.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Description.Backpack", "Carries {Slots} additional item stacks while it stays in the bag.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Description.Generic", "Maximum stack: {MaxStack}.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Description.Unknown", "This item's catalog data is not loaded yet.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Binding.Free", "Tradable");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Binding.Character", "Character");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Binding.Account", "Account");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Value.Coins", "{0} coins");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Value.None", "Not sold");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Where.Bag", "Bag");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Where.Backpack", "{0}");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Where.Slot", "{0} - space {1}");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Hint.Keyboard", "Mouse: choose item and action - Esc: close");
		LOCTABLE_SETSTRING("PTUI", "Bag.Full.Hint.Gamepad", "Right stick: choose - A: first action - B: close");
		LOCTABLE_SETSTRING("PTUI", "Bag.Rarity.Common", "Common");
		LOCTABLE_SETSTRING("PTUI", "Bag.Rarity.Uncommon", "Uncommon");
		LOCTABLE_SETSTRING("PTUI", "Bag.Rarity.Rare", "Rare");
		LOCTABLE_SETSTRING("PTUI", "Bag.Rarity.Epic", "Epic");
		LOCTABLE_SETSTRING("PTUI", "Bag.Rarity.Legendary", "Legendary");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.NoTarget", "No creature out to use it on.");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.NoEffect", "It would have no effect.");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.OnCooldown", "Not yet.");
		LOCTABLE_SETSTRING("PTUI", "Bag.BoundCharacter", "{0} (bound)");
		LOCTABLE_SETSTRING("PTUI", "Bag.BoundAccount", "{0} (account)");
		// Loot (M4): what the owner of a defeat received, said as it is.
		LOCTABLE_SETSTRING("PTUI", "MoveChange.Ok", "Done.");
		LOCTABLE_SETSTRING("PTUI", "MoveChange.MaxLevel", "That move already has every upgrade.");
		LOCTABLE_SETSTRING("PTUI", "MoveChange.NoPoints", "This creature has no upgrade point left.");
		LOCTABLE_SETSTRING("PTUI", "MoveChange.InCombat", "Not during a fight.");
		LOCTABLE_SETSTRING("PTUI", "MoveChange.NoMoney", "Not enough money to undo those upgrades.");
		LOCTABLE_SETSTRING("PTUI", "MoveChange.NothingToRefund", "That move has no upgrade.");
		LOCTABLE_SETSTRING("PTUI", "MoveChange.LevelTooLow", "Your trainer level is too low for that move.");
		LOCTABLE_SETSTRING("PTUI", "Bag.CreatureDepot", "Creature depot ({Count}/{Capacity})");
		LOCTABLE_SETSTRING("PTUI", "Bag.StoreCreature", "> store {Name}");
		LOCTABLE_SETSTRING("PTUI", "Bag.WithdrawCreature", "> withdraw {Name}");
		LOCTABLE_SETSTRING("PTUI", "CreatureMove.NotAtDepot", "Only at a depot.");
		LOCTABLE_SETSTRING("PTUI", "CreatureMove.LastCreature", "You always keep one creature with you.");
		LOCTABLE_SETSTRING("PTUI", "CreatureMove.TeamFull", "Your team is full.");
		LOCTABLE_SETSTRING("PTUI", "CreatureMove.DepotFull", "The creature depot is full.");
		LOCTABLE_SETSTRING("PTUI", "CreatureMove.InCombat", "Not during a fight.");
		LOCTABLE_SETSTRING("PTUI", "Bag.Evolve", "> evolve your creature");
		LOCTABLE_SETSTRING("PTUI", "Evolve.Evolved", "{From} evolved into {To}!");
		LOCTABLE_SETSTRING("PTUI", "Evolve.NothingToEvolve", "None of your creatures evolves with this.");
		LOCTABLE_SETSTRING("PTUI", "Evolve.LevelTooLow", "Your trainer level is too low for this evolution.");
		LOCTABLE_SETSTRING("PTUI", "Evolve.InCombat", "Not during a fight.");
		LOCTABLE_SETSTRING("PTUI", "Evolve.NeedsGrowth", "Its growth is at step {Step}: it needs step {Needed} to evolve.");
		LOCTABLE_SETSTRING("PTUI", "Partner.LevelTooLow", "Your trainer level is too low for that creature.");
		LOCTABLE_SETSTRING("PTUI", "Partner.Fainted", "That creature is fainted.");
		LOCTABLE_SETSTRING("PTUI", "Partner.NoConsciousCreature", "All your creatures are fainted.");
		LOCTABLE_SETSTRING("PTUI", "Partner.SwapCooldown", "Wait a moment before swapping again.");
		LOCTABLE_SETSTRING("PTUI", "Partner.Staying", "Your creature stays here.");
		LOCTABLE_SETSTRING("PTUI", "Partner.Following", "Your creature follows you again.");
		LOCTABLE_SETSTRING("PTUI", "Partner.NoPartnerOut", "No creature is out.");
		LOCTABLE_SETSTRING("PTUI", "Partner.NeedPartnerFirst", "Wild creatures live out there. Get your partner from the professor first.");
		LOCTABLE_SETSTRING("PTUI", "Partner.NeedSurf", "The water is too deep. A creature that can Surf would carry you.");
		LOCTABLE_SETSTRING("PTUI", "Partner.NeedRide", "No creature of your team can carry you yet.");
		LOCTABLE_SETSTRING("PTUI", "Partner.RideForbidden", "Riding is not allowed here.");
		LOCTABLE_SETSTRING("PTUI", "Partner.RideBusy", "You can't ride now.");
		LOCTABLE_SETSTRING("PTUI", "Partner.Riding", "You ride your creature.");
		LOCTABLE_SETSTRING("PTUI", "Partner.Flying", "You fly on your creature.");
		LOCTABLE_SETSTRING("PTUI", "Partner.OnFoot", "You are on foot again.");
		LOCTABLE_SETSTRING("PTUI", "Partner.FishCast", "You cast the line... wait for the bite.");
		LOCTABLE_SETSTRING("PTUI", "Partner.FishBite", "A bite! Press Interact now!");
		LOCTABLE_SETSTRING("PTUI", "Partner.FishCaught", "Something comes out of the water!");
		LOCTABLE_SETSTRING("PTUI", "Partner.FishEscaped", "It got away.");
		LOCTABLE_SETSTRING("PTUI", "Partner.NeedRod", "You need a fishing rod.");
		LOCTABLE_SETSTRING("PTUI", "Partner.FishSpotTaken", "Someone is already fishing here.");
		LOCTABLE_SETSTRING("PTUI", "Partner.HeadbuttNothing", "The tree shakes... nothing falls.");
		LOCTABLE_SETSTRING("PTUI", "Partner.HeadbuttFell", "The tree shakes and a creature falls!");
		LOCTABLE_SETSTRING("PTUI", "Partner.CitizenBought", "You are a citizen of this city: after a faint you come back to its Center.");
		LOCTABLE_SETSTRING("PTUI", "Partner.CitizenNoMoney", "You don't have enough money for the citizenship.");
		LOCTABLE_SETSTRING("PTUI", "Community.MoneyStep", "Adjust attached coins: {0}");
		LOCTABLE_SETSTRING("PTUI", "Community.SocialHint", "Mail, ranking and guilds · LB/RB");
		LOCTABLE_SETSTRING("PTUI", "Community.Mail", "Mail");
		LOCTABLE_SETSTRING("PTUI", "Community.Ranking", "Ranking");
		LOCTABLE_SETSTRING("PTUI", "Community.Finder", "Find a guild");
		LOCTABLE_SETSTRING("PTUI", "Community.Guild", "Guild");
		LOCTABLE_SETSTRING("PTUI", "Community.Keyboard", "Type with the pad; LB/RB finishes editing.");
		LOCTABLE_SETSTRING("PTUI", "Community.Updated", "Up to date.");
		LOCTABLE_SETSTRING("PTUI", "Community.Loading", "Loading...");
		LOCTABLE_SETSTRING("PTUI", "Community.Refresh", "Refresh");
		LOCTABLE_SETSTRING("PTUI", "Community.Confirm", "Confirm");
		LOCTABLE_SETSTRING("PTUI", "Community.Cancel", "Cancel");
		LOCTABLE_SETSTRING("PTUI", "Community.Inbox", "Inbox");
		LOCTABLE_SETSTRING("PTUI", "Community.Write", "Write a letter");
		LOCTABLE_SETSTRING("PTUI", "Community.Empty", "No entries.");
		LOCTABLE_SETSTRING("PTUI", "Community.Letter", "{0} · {1}\n{2}");
		LOCTABLE_SETSTRING("PTUI", "Community.Read", "Read");
		LOCTABLE_SETSTRING("PTUI", "Community.Unread", "New");
		LOCTABLE_SETSTRING("PTUI", "Community.Money", "{0} coins");
		LOCTABLE_SETSTRING("PTUI", "Community.ItemCount", "{0} × {1}");
		LOCTABLE_SETSTRING("PTUI", "Community.Taken", "Attachments collected");
		LOCTABLE_SETSTRING("PTUI", "Community.Take", "Take attachments");
		LOCTABLE_SETSTRING("PTUI", "Community.SelectLetter", "Select a letter to read.");
		LOCTABLE_SETSTRING("PTUI", "Community.Recipient", "Character name (pad: edit)");
		LOCTABLE_SETSTRING("PTUI", "Community.Subject", "Subject · 1–40 characters (pad: edit)");
		LOCTABLE_SETSTRING("PTUI", "Community.Body", "Letter · up to 500 characters (pad: edit)");
		LOCTABLE_SETSTRING("PTUI", "Community.MoneyHint", "Coins to attach (pad: edit)");
		LOCTABLE_SETSTRING("PTUI", "Community.Attachments", "Attachments");
		LOCTABLE_SETSTRING("PTUI", "Community.Binding", "Only unbound items can be sent. Press an item to add one; after the full stack, clear it.");
		LOCTABLE_SETSTRING("PTUI", "Community.Attach", "{0} · carrying {1} · attached {2}");
		LOCTABLE_SETSTRING("PTUI", "Community.Send", "Send letter");
		LOCTABLE_SETSTRING("PTUI", "Community.BadInput", "Check the name, lengths and coin amount.");
		LOCTABLE_SETSTRING("PTUI", "Community.LevelRanking", "Trainer level · top 100");
		LOCTABLE_SETSTRING("PTUI", "Community.RankingRule", "Level, then experience, then name. Your line is gold.");
		LOCTABLE_SETSTRING("PTUI", "Community.RankLine", "#{0} · {1} [{2}] · level {3} · {4} XP");
		LOCTABLE_SETSTRING("PTUI", "Community.OutsideRanking", "Your character is outside the first 100.");
		LOCTABLE_SETSTRING("PTUI", "Community.SearchHint", "Invitation name or tag (pad: edit)");
		LOCTABLE_SETSTRING("PTUI", "Community.Search", "Search invitations");
		LOCTABLE_SETSTRING("PTUI", "Community.DirectoryNote", "Search covers your invitations. A public guild directory is not available yet.");
		LOCTABLE_SETSTRING("PTUI", "Community.GuildName", "{0} [{1}]");
		LOCTABLE_SETSTRING("PTUI", "Community.Accept", "Accept invitation");
		LOCTABLE_SETSTRING("PTUI", "Community.Decline", "Decline invitation");
		LOCTABLE_SETSTRING("PTUI", "Community.Create", "Create guild");
		LOCTABLE_SETSTRING("PTUI", "Community.NameHint", "Guild name · 3–20 characters (pad: edit)");
		LOCTABLE_SETSTRING("PTUI", "Community.TagHint", "Tag · 2–4 characters (pad: edit)");
		LOCTABLE_SETSTRING("PTUI", "Community.Overview", "Overview");
		LOCTABLE_SETSTRING("PTUI", "Community.Members", "Members");
		LOCTABLE_SETSTRING("PTUI", "Community.LevelDonation", "Level and donation");
		LOCTABLE_SETSTRING("PTUI", "Community.Boss", "Guild boss");
		LOCTABLE_SETSTRING("PTUI", "Community.Shop", "Guild shop");
		LOCTABLE_SETSTRING("PTUI", "Community.Soon", "Coming soon · awaiting the owner’s design.");
		LOCTABLE_SETSTRING("PTUI", "Community.GuildLevel", "Level {0} · {1} XP · next threshold {2} (0 = max)");
		LOCTABLE_SETSTRING("PTUI", "Community.MemberCount", "{0} / 50 members");
		LOCTABLE_SETSTRING("PTUI", "Community.Provisional", "Provisional screen and level table. Boss, shop and level rewards await design.");
		LOCTABLE_SETSTRING("PTUI", "Community.Invite", "Invite character");
		LOCTABLE_SETSTRING("PTUI", "Community.Member", "Member");
		LOCTABLE_SETSTRING("PTUI", "Community.Officer", "Officer");
		LOCTABLE_SETSTRING("PTUI", "Community.Leader", "Leader");
		LOCTABLE_SETSTRING("PTUI", "Community.MemberLine", "{0} · {1} · level {2} · {3} points · {4} coins this week · {5}");
		LOCTABLE_SETSTRING("PTUI", "Community.Online", "Online");
		LOCTABLE_SETSTRING("PTUI", "Community.Offline", "Offline");
		LOCTABLE_SETSTRING("PTUI", "Community.Kick", "Remove {0} from the guild?");
		LOCTABLE_SETSTRING("PTUI", "Community.SetRank", "Make {0} the {1}?");
		LOCTABLE_SETSTRING("PTUI", "Community.Donation", "Donate {0} coins · +{1} guild XP · +{2} points · {3} left today");
		LOCTABLE_SETSTRING("PTUI", "Community.Weekly", "Top donations · last 7 days");
		LOCTABLE_SETSTRING("PTUI", "Community.WeekLine", "{0} · {1} coins");
		LOCTABLE_SETSTRING("PTUI", "Community.Leave", "Leave guild");
		LOCTABLE_SETSTRING("PTUI", "Community.LeaveConfirm", "Leave? The leader passes leadership; the last member ends the guild.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.Title", "Mail and guild");
		LOCTABLE_SETSTRING("PTUI", "Exchange.Offline", "Mail and guilds need the online service (not in this test session).");
		LOCTABLE_SETSTRING("PTUI", "Exchange.MailSent", "Your letter is on its way.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.MailTaken", "You took what the letter carried.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.Donated", "Thank you: your guild grows.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.NotEnoughMoney", "You don't have enough money.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.NotEnoughItems", "You don't carry those items any more.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.BadLetter", "Write a subject (up to 40 letters) and at most 500 letters.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.PlayerNotFound", "No player has that name.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.InboxFull", "That player's mailbox is full.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.MailNotFound", "That letter is gone (taken or expired).");
		LOCTABLE_SETSTRING("PTUI", "Exchange.NotInGuild", "You are not in a guild.");
		LOCTABLE_SETSTRING("PTUI", "Exchange.DonationLimit", "You already gave that today.");
		LOCTABLE_SETSTRING("PTUI", "Market.Title", "Market");
		LOCTABLE_SETSTRING("PTUI", "Market.Listed", "Your line is in the Market.");
		LOCTABLE_SETSTRING("PTUI", "Market.Bought", "Bought. The items go to your bag.");
		LOCTABLE_SETSTRING("PTUI", "Market.Cancelled", "Your line came back from the Market.");
		LOCTABLE_SETSTRING("PTUI", "Market.Delivered", "The Market delivered what it owed you.");
		LOCTABLE_SETSTRING("PTUI", "Market.Results", "{0} lines (the cheapest first). Type /buy and the number.");
		LOCTABLE_SETSTRING("PTUI", "Market.Mine", "Your lines: {0}. Type /unsell and the number to take one back.");
		LOCTABLE_SETSTRING("PTUI", "Market.NotTradeable", "That item can't go to the Market.");
		LOCTABLE_SETSTRING("PTUI", "Market.NotEnoughItems", "You don't carry that many.");
		LOCTABLE_SETSTRING("PTUI", "Market.BadPrice", "That price is not allowed.");
		LOCTABLE_SETSTRING("PTUI", "Market.TooManyLines", "You have too many lines in the Market.");
		LOCTABLE_SETSTRING("PTUI", "Market.NotFound", "That line is not in the Market any more.");
		LOCTABLE_SETSTRING("PTUI", "Market.OwnLine", "That line is yours.");
		LOCTABLE_SETSTRING("PTUI", "Market.NotEnoughMoney", "You don't have enough money.");
		LOCTABLE_SETSTRING("PTUI", "Market.NotSeller", "That line is someone else's.");
		LOCTABLE_SETSTRING("PTUI", "Market.Line", "{0}. {1} x{2} for {3} ({4})");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Money", "{0} coins");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.TabBuy", "Buy");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.TabSell", "Sell");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.TabMine", "My lines");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.LessBig", "-1k");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Less", "-");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.More", "+");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.MoreBig", "+1k");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Count", "Count");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Price", "Price of the whole line");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Note", "Every line stays a week. The Market keeps a fee of the sale; what is sold or comes back reaches you even when you are away.");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Stock", "x{0}");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.EmptySell", "You carry nothing that can go to the Market.");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.EmptyMine", "You have no lines in the Market.");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.EmptyBuy", "Nothing for sale right now.");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.YouCarry", "You carry {0}");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.SellNumbers", "Price {0} · fee {1} % · you get {2}");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.List", "List in the Market");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.LineName", "{0} x {1}");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Seller", "Sold by {0}");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.BuyNumbers", "Price {0} · you keep {1}");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.Buy", "Buy");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.BuyShort", "Price {0} · you need {1} more");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.MineNumbers", "Price {0} · you get {1} when it sells");
		LOCTABLE_SETSTRING("PTUI", "MarketUi.TakeBack", "Take it back");
		LOCTABLE_SETSTRING("PTUI", "Partner.StarterAlreadyHave", "You already have your first creature.");
		LOCTABLE_SETSTRING("PTUI", "Dialogue.Ok", "OK");
		LOCTABLE_SETSTRING("PTUI", "Capture.Creature", "The creature");
		LOCTABLE_SETSTRING("PTUI", "Capture.Captured", "Gotcha! {Name} joined your team.");
		LOCTABLE_SETSTRING("PTUI", "Capture.CapturedToDepot", "Gotcha! Your team is full: {Name} went to the creature depot (the computer at the healing centre).");
		LOCTABLE_SETSTRING("PTUI", "Capture.Failed", "The ball broke! {Name} got away.");
		LOCTABLE_SETSTRING("PTUI", "Capture.NoBall", "You have no ball.");
		LOCTABLE_SETSTRING("PTUI", "Capture.NoBody", "No fainted creature in reach.");
		LOCTABLE_SETSTRING("PTUI", "Capture.NotYours", "Someone else defeated it: wait a moment.");
		LOCTABLE_SETSTRING("PTUI", "Capture.TooFar", "Too far for the ball.");
		LOCTABLE_SETSTRING("PTUI", "Capture.NotInSight", "Something is in the way of the ball.");
		LOCTABLE_SETSTRING("PTUI", "Capture.OtherLevel", "It lies on another level: get to its level first.");
		LOCTABLE_SETSTRING("PTUI", "Capture.Busy", "A ball is already on it.");
		LOCTABLE_SETSTRING("PTUI", "Capture.OnCooldown", "Not yet.");
		LOCTABLE_SETSTRING("PTUI", "Capture.NotCapturable", "{Name} can't be caught.");
		LOCTABLE_SETSTRING("PTUI", "Capture.NoRoom", "No room: your team and your creature depot are full.");
		LOCTABLE_SETSTRING("PTUI", "Loot.Line", "Loot: {List}");
		LOCTABLE_SETSTRING("PTUI", "Loot.Separator", ", ");
		LOCTABLE_SETSTRING("PTUI", "Loot.Money", "+{Money} money");
		LOCTABLE_SETSTRING("PTUI", "Loot.Nothing", "Loot: nothing this time.");
		LOCTABLE_SETSTRING("PTUI", "Loot.Mailed", "{Line} (bag full: {Units} went to your mail)");
		// The loot window (UPTLootWindowWidget, ui.md 2.5).
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Title", "Loot");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Marked", "[x] {Line}");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Unmarked", "[  ] {Line}");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.TakeAll", "Take all");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.TakeMarked", "Take the marked ones");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Close", "Close");
		LOCTABLE_SETSTRING("PTUI", "LootWindow.Hint", "Interact again: take. Right stick: choose and mark.");
		LOCTABLE_SETSTRING("PTUI", "MoveChange.FixedSlot", "Slot 1 is the basic attack: it stays as it is.");
		// The moves panel (UPTMovesWidget, golpes.md).
		LOCTABLE_SETSTRING("PTUI", "Touch.Moves", "Moves");
		LOCTABLE_SETSTRING("PTUI", "Touch.ToggleCamera", "Camera");
		LOCTABLE_SETSTRING("PTUI", "Touch.DirectControl", "Be it");
		LOCTABLE_SETSTRING("PTUI", "Touch.PartnerStay", "Stay");
		LOCTABLE_SETSTRING("PTUI", "Moves.Title", "{Name}: {Points} upgrade points");
		LOCTABLE_SETSTRING("PTUI", "Moves.NoCreature", "No creature in your team.");
		LOCTABLE_SETSTRING("PTUI", "Moves.Equipped", "[{Slot}] {Name}");
		LOCTABLE_SETSTRING("PTUI", "Moves.Known", "[  ] {Name}");
		LOCTABLE_SETSTRING("PTUI", "Moves.Locked", "[  ] {Name} (trainer level {Level})");
		LOCTABLE_SETSTRING("PTUI", "Moves.Upgraded", "{Line} +{Upgrades}");
		LOCTABLE_SETSTRING("PTUI", "Moves.Upgrade", "      upgrade");
		LOCTABLE_SETSTRING("PTUI", "Moves.UpgradeA", "      upgrade, path A (power)");
		LOCTABLE_SETSTRING("PTUI", "Moves.UpgradeB", "      upgrade, path B (cooldown, cost)");
		LOCTABLE_SETSTRING("PTUI", "Moves.Evolve", "Evolve");
		LOCTABLE_SETSTRING("PTUI", "Moves.EvolveLocked", "Evolves at trainer level {Level}");
		LOCTABLE_SETSTRING("PTUI", "Moves.Growth", "Growth {Step}/{Max} · {Cost} x {CubeName} (you have {Have})");
		LOCTABLE_SETSTRING("PTUI", "Moves.GrowthComplete", "Growth {Step}/{Max} · complete");
		LOCTABLE_SETSTRING("PTUI", "Moves.Refund", "      undo its upgrades ({Cost} money)");
		LOCTABLE_SETSTRING("PTUI", "Moves.Equip", "      put in slot {Slot}");
		LOCTABLE_SETSTRING("PTUI", "Moves.Unequip", "      take off the bar");
		LOCTABLE_SETSTRING("PTUI", "Moves.PreviousCreature", "< previous creature");
		LOCTABLE_SETSTRING("PTUI", "Moves.NextCreature", "next creature >");
		LOCTABLE_SETSTRING("PTUI", "Bag.Depot", "Depot ({Used}/{Slots})");
		LOCTABLE_SETSTRING("PTUI", "Bag.Mail", "Mail: {Subject} ({Units} items, {Money} money) - take");
		LOCTABLE_SETSTRING("PTUI", "Mail.Overflow", "your bag was full");
		LOCTABLE_SETSTRING("PTUI", "Mail.Reward", "a reward");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.SentToMail", "Bag full: the rest went to your mail.");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.ContainerFull", "No room.");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.SlotOccupied", "That slot is taken.");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.BackpackNotEmpty", "Empty the backpack first.");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.NestingNotAllowed", "A backpack can't go into a backpack.");
		LOCTABLE_SETSTRING("PTUI", "ItemResult.NotAccessible", "You can't reach that from here.");
		LOCTABLE_SETSTRING("PTUI", "Touch.Bag", "Bag");
		LOCTABLE_SETSTRING("PTUI", "Touch.Dex", "Dex");
		// The full index (ui.md 5.3) and the names of the types ("Type.<Name>", the tag itself).
		LOCTABLE_SETSTRING("PTUI", "Dex.Full.Title", "Full index");
		LOCTABLE_SETSTRING("PTUI", "Dex.Full.Count", "seen {Seen} · caught {Caught} · of {Total}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Full.Close", "P / View: back to the game");
		LOCTABLE_SETSTRING("PTUI", "Dex.Filter.All", "All");
		LOCTABLE_SETSTRING("PTUI", "Dex.Filter.Seen", "Seen");
		LOCTABLE_SETSTRING("PTUI", "Dex.Filter.Caught", "Caught");
		LOCTABLE_SETSTRING("PTUI", "Dex.Showing", "Showing {0} to {1}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Page.Previous", "Previous page");
		LOCTABLE_SETSTRING("PTUI", "Dex.Page.Next", "Next page");
		LOCTABLE_SETSTRING("PTUI", "Dex.Hidden", "???");
		LOCTABLE_SETSTRING("PTUI", "Dex.Number", "No. {0}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Status.Caught", "Caught. You can release this creature from the trainer level it asks for.");
		LOCTABLE_SETSTRING("PTUI", "Dex.Status.Seen", "Seen, not caught yet.");
		LOCTABLE_SETSTRING("PTUI", "Dex.Status.Unseen", "Not seen yet. Explore new areas to find it.");
		LOCTABLE_SETSTRING("PTUI", "Dex.Where", "Where to find");
		LOCTABLE_SETSTRING("PTUI", "Dex.Where.None", "No record yet of where it appears");
		LOCTABLE_SETSTRING("PTUI", "Dex.Types", "Types");
		LOCTABLE_SETSTRING("PTUI", "Dex.Attacks", "Attacks");
		LOCTABLE_SETSTRING("PTUI", "Dex.Resists", "Resists");
		LOCTABLE_SETSTRING("PTUI", "Dex.Resists.None", "No recorded resistances");
		LOCTABLE_SETSTRING("PTUI", "Dex.Evolution", "Evolution");
		// The Social panel, its Group tab (ui.md 9.1).
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.Social", "{0} in the party");
		LOCTABLE_SETSTRING("PTUI", "Start.Sub.SocialNone", "no party");
		LOCTABLE_SETSTRING("PTUI", "Social.Title", "Social");
		LOCTABLE_SETSTRING("PTUI", "Social.Close", "close");
		LOCTABLE_SETSTRING("PTUI", "Social.Tab.Group", "Party");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Count", "Party · {0} of {1}");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.None", "You are not in a party");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Leader", "You are the leader");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.LeaderTag", "Leader");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Xp", "When the party shares experience, a defeat's experience is split among the members in the same region (the same route or town), at any height. The leader switches what the party shares.");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Option.Xp", "Share experience: {0}");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Option.Loot", "Members loot each other's defeats: {0}");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Option.Capture", "Members capture each other's defeats: {0}");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Option.On", "on");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Option.Off", "off");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.InviteHint", "Invite by the character's name");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Invite", "Invite");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Leave", "Leave the party");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.Remove", "Remove");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.Promoted", "{0} now leads the party.");
		LOCTABLE_SETSTRING("PTUI", "Social.Group.MakeLeader", "Make leader");
		LOCTABLE_SETSTRING("PTUI", "Social.Nearby.Title", "Near you");
		LOCTABLE_SETSTRING("PTUI", "Social.Nearby.None", "Nobody near you");
		LOCTABLE_SETSTRING("PTUI", "Social.Nearby.Invite", "Invite to the party");
		LOCTABLE_SETSTRING("PTUI", "Social.Tab.Nearby", "Near you");
		LOCTABLE_SETSTRING("PTUI", "Social.Tab.Friends", "Friends");
		LOCTABLE_SETSTRING("PTUI", "Social.Nearby.AddFriend", "Add friend");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.AddHint", "Add a friend by the character's name");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.NoLogin", "Sign in with your account to see your friends. Playing in the editor without an account has none.");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.None", "No friends yet. Add someone by name below, or from the Near you tab.");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Note", "Your friends are of the account: every character of yours sees the same list.");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Failed", "That did not work. The name may not exist, or the request is already waiting.");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Asked", "wants to be your friend");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Sent", "request sent, waiting");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Online", "online");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Offline", "away");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Add", "Add");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Accept", "Accept");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.NoCharacter", "(no character in this world)");
		// The chat box and the party invite (ui.md 9.1, 9.3).
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Say", "Nearby");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.World", "World");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Party", "Party");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Whisper", "Private");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Trade", "Selling");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Invite", "Group");
		LOCTABLE_SETSTRING("PTUI", "Social.Tab.Requests", "Requests");
		LOCTABLE_SETSTRING("PTUI", "Social.Tab.RequestsCount", "Requests {0}");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Full", "Your friends list is full ({0} friends): remove a friend to add another.");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.NewRequest", "New friend request");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.NewRequestHint", "Menu > Social > Requests");
		LOCTABLE_SETSTRING("PTUI", "PlayerMenu.Friend", "Add friend");
		LOCTABLE_SETSTRING("PTUI", "PlayerMenu.Group", "Invite to the group");
		LOCTABLE_SETSTRING("PTUI", "PlayerMenu.Trade", "Trade");
		LOCTABLE_SETSTRING("PTUI", "PlayerMenu.Message", "Private message");
		LOCTABLE_SETSTRING("PTUI", "Social.Friends.Message", "Message");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Help", "Help");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Deal", "Trade");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.NoTrade", "The trade is over: this talk reaches nobody now.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.MegaphoneNone", "You have no megaphone of that kind (the Mart sells them).");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.MegaphoneEmpty", "Write the announcement after the command.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.MegaphoneTooLong", "Too many letters for this megaphone.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.MegaphoneBlocked", "No links, phone numbers or bad words in an announcement.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.MegaphoneTooSoon", "One announcement every 2 minutes.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.MegaphoneQueued", "In the queue: your announcement shows in {0} s.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.NotInGuild", "You are not in a guild.");
		LOCTABLE_SETSTRING("PTUI", "Chat.AnnounceFrom", "[Announcement] {0}:");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Facts", "Height {0} m  ·  Weight {1} kg  ·  {2}");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Rarity.Common", "Common");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Rarity.Uncommon", "Uncommon");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Rarity.Rare", "Rare");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Announce", "Announcements");
		LOCTABLE_SETSTRING("PTUI", "Chat.Tab.Guild", "Guild");
		LOCTABLE_SETSTRING("PTUI", "Party.Panel.Header", "PARTY · SHARED LOOT");
		LOCTABLE_SETSTRING("PTUI", "Party.Panel.Leader", "LEADER · LV {0}");
		LOCTABLE_SETSTRING("PTUI", "Party.Panel.Level", "LV {0}");
		LOCTABLE_SETSTRING("PTUI", "Party.Panel.NoCreature", "NO CREATURE");
		LOCTABLE_SETSTRING("PTUI", "Alert.Tag.Player", "MEGAPHONE");
		LOCTABLE_SETSTRING("PTUI", "Alert.Tag.PlayerGold", "SERVER");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.OptionsChanged", "{0} changed what the party shares.");
		LOCTABLE_SETSTRING("PTUI", "Chat.Channel.Add", "+ {0}");
		LOCTABLE_SETSTRING("PTUI", "Chat.Channel.Remove", "- {0}");
		LOCTABLE_SETSTRING("PTUI", "Chat.Hint", "Enter to write · /p Name for a private line");
		LOCTABLE_SETSTRING("PTUI", "Chat.TooLong", "That line is too long ({0} characters at most).");
		LOCTABLE_SETSTRING("PTUI", "Chat.WhisperTo", "to {0}");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.PlayerNotFound", "Nobody called {0} is here.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.Self", "That is you.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.NotInParty", "You are not in a party.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.NotLeader", "Only the party's leader can do that.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.PartyFull", "The party is full.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.TargetInParty", "{0} is already in a party.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.TargetBusy", "{0} already has an invite waiting.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.InviteSent", "Invite sent to {0}.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.InviteGone", "That invite is no longer valid.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.InviteDeclined", "{0} declined the invite.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.Joined", "{0} joined the party.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.Left", "{0} left the party.");
		LOCTABLE_SETSTRING("PTUI", "Social.Notice.Kicked", "{0} was removed from the party.");
		LOCTABLE_SETSTRING("PTUI", "Invite.Kind", "Party");
		LOCTABLE_SETSTRING("PTUI", "Invite.Title", "{0} invited you to the party");
		LOCTABLE_SETSTRING("PTUI", "Invite.Accept", "Join the party");
		LOCTABLE_SETSTRING("PTUI", "Invite.Decline", "Decline");
		LOCTABLE_SETSTRING("PTUI", "Invite.Accept.Pad", "A · Join the party");
		LOCTABLE_SETSTRING("PTUI", "Invite.Decline.Pad", "← / → · Decline");
		LOCTABLE_SETSTRING("PTUI", "Dex.Register.Go", "Register · +{0} trainer experience");
		LOCTABLE_SETSTRING("PTUI", "Dex.Register.Done", "Registered · +{0} experience received");
		LOCTABLE_SETSTRING("PTUI", "Dex.Register.Uncaught", "Catch the creature to register it");
		LOCTABLE_SETSTRING("PTUI", "Dex.Weak", "Weak to");
		LOCTABLE_SETSTRING("PTUI", "Dex.Weak.None", "Nothing hits it harder than normal");
		LOCTABLE_SETSTRING("PTUI", "Dex.Moves", "Moves");
		LOCTABLE_SETSTRING("PTUI", "Dex.Move.Level", "{0} (lv {1})");
		LOCTABLE_SETSTRING("PTUI", "Dex.Move.Growth", "{0} (growth {1})");
		LOCTABLE_SETSTRING("PTUI", "Dex.Move.Both", "{0} (lv {1} or growth {2})");
		LOCTABLE_SETSTRING("PTUI", "Dex.Move.Typed", "{0} · {1}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Evo.Item", "{0} · lv {1}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Evo.Level", "trainer lv {0}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Evo.Growth", "trainer lv {0} · growth {1}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Evo.All", "{0} · lv {1} · growth {2}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Growth", "Growth element");
		LOCTABLE_SETSTRING("PTUI", "Dex.Growth.Line", "{0} · uses {1}");
		LOCTABLE_SETSTRING("PTUI", "Dex.MinLevel", "Trainer level to release");
		LOCTABLE_SETSTRING("PTUI", "Type.Normal", "Normal");
		LOCTABLE_SETSTRING("PTUI", "Type.Fire", "Fire");
		LOCTABLE_SETSTRING("PTUI", "Type.Water", "Water");
		LOCTABLE_SETSTRING("PTUI", "Type.Grass", "Grass");
		LOCTABLE_SETSTRING("PTUI", "Type.Electric", "Electric");
		LOCTABLE_SETSTRING("PTUI", "Type.Ice", "Ice");
		LOCTABLE_SETSTRING("PTUI", "Type.Fighting", "Fighting");
		LOCTABLE_SETSTRING("PTUI", "Type.Poison", "Poison");
		LOCTABLE_SETSTRING("PTUI", "Type.Ground", "Ground");
		LOCTABLE_SETSTRING("PTUI", "Type.Flying", "Flying");
		LOCTABLE_SETSTRING("PTUI", "Type.Psychic", "Psychic");
		LOCTABLE_SETSTRING("PTUI", "Type.Bug", "Bug");
		LOCTABLE_SETSTRING("PTUI", "Type.Rock", "Rock");
		LOCTABLE_SETSTRING("PTUI", "Type.Ghost", "Ghost");
		LOCTABLE_SETSTRING("PTUI", "Type.Dragon", "Dragon");
		LOCTABLE_SETSTRING("PTUI", "Type.Dark", "Dark");
		LOCTABLE_SETSTRING("PTUI", "Type.Steel", "Steel");
		LOCTABLE_SETSTRING("PTUI", "Type.Fairy", "Fairy");
		// The creature index panel (UPTDexWidget, M4).
		LOCTABLE_SETSTRING("PTUI", "Dex.Title", "Bestiary: {Caught} caught, {Seen} seen");
		LOCTABLE_SETSTRING("PTUI", "Dex.Line", "No. {Number} {Name}: {State}");
		LOCTABLE_SETSTRING("PTUI", "Dex.Seen", "seen");
		LOCTABLE_SETSTRING("PTUI", "Dex.Caught", "caught");
		LOCTABLE_SETSTRING("PTUI", "Dex.CaughtShiny", "caught (shiny too)");
		LOCTABLE_SETSTRING("PTUI", "Dex.Unknown", "?");
		LOCTABLE_SETSTRING("PTUI", "Dex.Empty", "Nothing yet: fight a wild creature to see it here.");
		// The team and creature screen (ui.md 5.4) and its dedicated depot (ui.md 5.6).
		LOCTABLE_SETSTRING("PTUI", "Creature.Title", "Team");
		LOCTABLE_SETSTRING("PTUI", "Creature.TeamCount", "{0} of {1} creatures");
		LOCTABLE_SETSTRING("PTUI", "Creature.HealthLine", "Health {0} / {1}");
		LOCTABLE_SETSTRING("PTUI", "Creature.StatLine", "{0} {1}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Attack", "Attack");
		LOCTABLE_SETSTRING("PTUI", "Creature.Defense", "Defense");
		LOCTABLE_SETSTRING("PTUI", "Creature.GrowthLine", "Growth {Step}/{Maximum} · {Cost} x {Cube} · carried {Held}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Growth.Maximum", "Every growth step is complete.");
		LOCTABLE_SETSTRING("PTUI", "Creature.Growth.Cubes", "More elemental cubes are required.");
		LOCTABLE_SETSTRING("PTUI", "Creature.Grow", "Grow");
		LOCTABLE_SETSTRING("PTUI", "Creature.Evolve", "Evolve");
		LOCTABLE_SETSTRING("PTUI", "Creature.OpenDepot", "Creature depot");
		LOCTABLE_SETSTRING("PTUI", "Creature.Moves", "Moves");
		LOCTABLE_SETSTRING("PTUI", "Creature.Close", "Close");
		LOCTABLE_SETSTRING("PTUI", "Creature.Nickname.None", "No nickname");
		LOCTABLE_SETSTRING("PTUI", "Creature.Nickname.ReadOnly", "Nickname: {0}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Rename", "Rename");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Title", "BESTIÁRIO");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Number", "No. {0}");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Tab.Info", "About");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Tab.Combat", "Combat");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Tab.Capture", "Capture");
		LOCTABLE_SETSTRING("PTUI", "DexScan.OpenFull", "Open the full index");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Where", "Where it lives");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Command", "Who can command it");
		LOCTABLE_SETSTRING("PTUI", "DexScan.CommandLevel", "A trainer of level {0} or above");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Weak", "Takes more damage from");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Resists", "Takes less damage from");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Stats", "Base stats");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Stat.Health", "Health");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Stat.Attack", "Attack");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Stat.Defense", "Defense");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Stat.SpAttack", "Sp. Attack");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Stat.SpDefense", "Sp. Defense");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Stat.Speed", "Speed");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Chance", "Capture chance once it faints");
		LOCTABLE_SETSTRING("PTUI", "DexScan.ChanceLine", "{0}: {1}");
		LOCTABLE_SETSTRING("PTUI", "DexScan.ChanceHint", "A status on the body helps. One throw per body.");
		LOCTABLE_SETSTRING("PTUI", "DexScan.NotCapturable", "It can't be captured.");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Mine", "Your records");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Seen", "Seen: {0}");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Caught", "Caught: {0}");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Shiny", "Caught shiny: {0}");
		LOCTABLE_SETSTRING("PTUI", "DexScan.Yes", "yes");
		LOCTABLE_SETSTRING("PTUI", "DexScan.No", "no");
		LOCTABLE_SETSTRING("PTUI", "Creature.Rename.Body", "What will you call it? Letters and spaces, up to 12.");
		LOCTABLE_SETSTRING("PTUI", "Creature.Rename.Hint", "Nickname");
		LOCTABLE_SETSTRING("PTUI", "Creature.Rename.Ok", "Done");
		LOCTABLE_SETSTRING("PTUI", "Creature.Rename.Clear", "No nickname");
		LOCTABLE_SETSTRING("PTUI", "Creature.Rename.Cancel", "Cancel");
		LOCTABLE_SETSTRING("PTUI", "Creature.Rename.Bad", "A nickname takes letters and single spaces, up to 12.");
		LOCTABLE_SETSTRING("PTUI", "Keyboard.Erase", "Erase");
		LOCTABLE_SETSTRING("PTUI", "Keyboard.Space", "Space");
		LOCTABLE_SETSTRING("PTUI", "Keyboard.Upper", "ABC");
		LOCTABLE_SETSTRING("PTUI", "Keyboard.Lower", "abc");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Ask", "Type your trainer's name.");
		LOCTABLE_SETSTRING("PTUI", "Create.Name.Done", "Done");
		LOCTABLE_SETSTRING("PTUI", "Creature.Potential.Line", "Potential · Health {Health} · Attack {Attack} · Defense {Defense}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Potential.Regular", "Regular");
		LOCTABLE_SETSTRING("PTUI", "Creature.Potential.Good", "Good");
		LOCTABLE_SETSTRING("PTUI", "Creature.Potential.Great", "Great");
		LOCTABLE_SETSTRING("PTUI", "Creature.Potential.Perfect", "Perfect");
		LOCTABLE_SETSTRING("PTUI", "Creature.Moves.Line", "Moves in play and learned\n{0}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Move.Equipped", "[{Position}] {Name} · +{Upgrade} · trainer {Trainer}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Move.UnlockTrainer", "[ ] {Name} · +{Upgrade} · trainer {Trainer}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Move.UnlockBoth", "[ ] {Name} · +{Upgrade} · trainer {Trainer} or growth {Growth}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Move.Taught", "{Name} · +{Upgrade} · taught");
		LOCTABLE_SETSTRING("PTUI", "Creature.Move.Unknown", "Unknown move");
		LOCTABLE_SETSTRING("PTUI", "Creature.Evolution.Target", "Evolution: {0}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Evolution.Final", "This species has no evolution.");
		LOCTABLE_SETSTRING("PTUI", "Creature.Evolution.Line", "Trainer {CurrentLevel}/{RequiredLevel} · item {Item}: {ItemState} · growth {CurrentGrowth}/{RequiredGrowth}");
		LOCTABLE_SETSTRING("PTUI", "Creature.Evolution.NoItem", "none");
		LOCTABLE_SETSTRING("PTUI", "Creature.Evolution.Have", "ready");
		LOCTABLE_SETSTRING("PTUI", "Creature.Evolution.Missing", "missing");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Title", "Creature depot");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Count", "{0} / {1}");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Items", "Item depot");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Close", "Leave depot");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Empty", "Choose a creature");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.CardMeta", "{Species} · growth {Growth} {Shiny}");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Shiny", "· shiny");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Store", "Store");
		LOCTABLE_SETSTRING("PTUI", "CreatureDepot.Withdraw", "Withdraw");
		// The emote wheel (UPTEmoteWheelWidget, M2 S8): the page button, and the emote names ("Emote.<FPTEmoteDefinition::Id>").
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.Trainer", "Trainer");
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.PageHint", "Click here to change the page");
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.PageHint.Creature", "Click here: the creature's emotes");
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.PageHint.Trainer", "Click here: the trainer's emotes");
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.PageHint.Pad.Creature", "Right stick: the creature's emotes");
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.PageHint.Pad.Trainer", "Right stick: the trainer's emotes");
		LOCTABLE_SETSTRING("PTUI", "Map.Note", "Seen from above · north is up");
		LOCTABLE_SETSTRING("PTUI", "Map.NoPicture", "This place has no map yet");
		LOCTABLE_SETSTRING("PTUI", "Map.Legend.You", "You");
		LOCTABLE_SETSTRING("PTUI", "Map.Legend.Partner", "Your creature");
		LOCTABLE_SETSTRING("PTUI", "Map.Legend.Healer", "Healing");
		LOCTABLE_SETSTRING("PTUI", "Map.Legend.Shop", "Shops");
		LOCTABLE_SETSTRING("PTUI", "Map.Legend.Dungeon", "Dungeons");
		LOCTABLE_SETSTRING("PTUI", "Map.Legend.Person", "People");
		LOCTABLE_SETSTRING("PTUI", "Map.Legend.Player", "Players");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Title", "Mirror");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Hint", "Every change shows on you at once");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Row.Hat", "On the head");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Row.Glasses", "Glasses");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Row.Top", "Top");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Row.Bottom", "Bottom");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Row.Shoes", "Shoes");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Row.Hair", "Hair");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Nothing", "Nothing");
		LOCTABLE_SETSTRING("PTUI", "Mirror.HairStyle", "Style {0}");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Colour", "Colour · {0}");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Save", "Save");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Leave", "Leave without saving");
		LOCTABLE_SETSTRING("PTUI", "Trade.Nearby", "Stay near each other until the trade is finished");
		LOCTABLE_SETSTRING("PTUI", "Trade.Bag", "Your bag · use − / + to adjust the offer");
		LOCTABLE_SETSTRING("PTUI", "Trade.MoneyLess", "−100");
		LOCTABLE_SETSTRING("PTUI", "Trade.MoneyMore", "+100");
		LOCTABLE_SETSTRING("PTUI", "Trade.Less", "−");
		LOCTABLE_SETSTRING("PTUI", "Trade.More", "+");
		LOCTABLE_SETSTRING("PTUI", "Trade.Exchange", "⇄");
		LOCTABLE_SETSTRING("PTUI", "Trade.Count", "{0}/{1}");
		LOCTABLE_SETSTRING("PTUI", "Trade.CreatureName", "{0} ({1})");
		LOCTABLE_SETSTRING("PTUI", "Trade.Empty", "Empty slot");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Previous", "‹");
		LOCTABLE_SETSTRING("PTUI", "Mirror.Next", "›");
		LOCTABLE_SETSTRING("PTUI", "Trade.With", "Trade with {0}");
		LOCTABLE_SETSTRING("PTUI", "Trade.You", "You give");
		LOCTABLE_SETSTRING("PTUI", "Trade.Line", "{0} · {1} of {2}");
		LOCTABLE_SETSTRING("PTUI", "Trade.Money", "{0} coins (you have {1})");
		LOCTABLE_SETSTRING("PTUI", "Trade.TheyGive", "{0} gives");
		LOCTABLE_SETSTRING("PTUI", "Trade.TheirLine", "{0} x {1}");
		LOCTABLE_SETSTRING("PTUI", "Trade.TheirMoney", "{0} coins");
		LOCTABLE_SETSTRING("PTUI", "Trade.Nothing", "Nothing yet");
		LOCTABLE_SETSTRING("PTUI", "Trade.Creatures", "Your creatures");
		LOCTABLE_SETSTRING("PTUI", "Trade.CreatureOffer", "+ {0}");
		LOCTABLE_SETSTRING("PTUI", "Trade.CreatureGiven", "Giving: {0}");
		LOCTABLE_SETSTRING("PTUI", "Trade.TheirCreature", "Creature: {0}");
		LOCTABLE_SETSTRING("PTUI", "Trade.Shiny", "{0} (shiny)");
		LOCTABLE_SETSTRING("PTUI", "Trade.Status", "You: {0} · Them: {1}");
		LOCTABLE_SETSTRING("PTUI", "Trade.State.Choosing", "choosing");
		LOCTABLE_SETSTRING("PTUI", "Trade.State.Ready", "ready");
		LOCTABLE_SETSTRING("PTUI", "Trade.State.Confirmed", "confirmed");
		LOCTABLE_SETSTRING("PTUI", "Trade.Ready", "Ready");
		LOCTABLE_SETSTRING("PTUI", "Trade.Unready", "Change");
		LOCTABLE_SETSTRING("PTUI", "Trade.Confirm", "Confirm");
		LOCTABLE_SETSTRING("PTUI", "Trade.Cancel", "Cancel");
		LOCTABLE_SETSTRING("PTUI", "Social.Nearby.Trade", "Trade");
		LOCTABLE_SETSTRING("PTUI", "ItemWheel.Title", "Quick items");
		LOCTABLE_SETSTRING("PTUI", "ItemWheel.Use", "Use");
		LOCTABLE_SETSTRING("PTUI", "ItemWheel.Point", "Point and release");
		LOCTABLE_SETSTRING("PTUI", "ItemWheel.Count", "x{0} in the bag");
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.Creature", "Creature");
		LOCTABLE_SETSTRING("PTUI", "EmoteWheel.NoCreature", "No creature out");
		LOCTABLE_SETSTRING("PTUI", "Emote.Cheer", "Cheer");
		LOCTABLE_SETSTRING("PTUI", "Emote.Laugh", "Laugh");
		LOCTABLE_SETSTRING("PTUI", "Emote.Phone", "Phone");
		LOCTABLE_SETSTRING("PTUI", "Emote.Backpack", "Backpack");
		LOCTABLE_SETSTRING("PTUI", "Emote.Pose", "Pose");
		LOCTABLE_SETSTRING("PTUI", "Emote.Relax", "Relax");
		LOCTABLE_SETSTRING("PTUI", "Emote.Wave", "Wave");
		LOCTABLE_SETSTRING("PTUI", "Emote.Happy", "Happy");
		LOCTABLE_SETSTRING("PTUI", "Emote.Sit", "Sit");
		LOCTABLE_SETSTRING("PTUI", "Emote.Hop", "Hop");
		LOCTABLE_SETSTRING("PTUI", "Emote.TailWag", "Wag tail");
		LOCTABLE_SETSTRING("PTUI", "Emote.Shake", "Shake");
		// Short key labels until the button icons (options menu chapter): "Key.<FKey name>". Missing = engine name.
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_DPad_Down", "D-pad Down");
		LOCTABLE_SETSTRING("PTUI", "Key.Gamepad_DPad_Left", "D-pad Left");
		LOCTABLE_SETSTRING("PTUI", "Key.RightMouseButton", "RMB");

		// On-screen touch buttons: "Touch.<input action name without IA_>" (UPTTouchControlsWidget::GetButtonLabel).
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill1", "1");
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill2", "2");
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill3", "3");
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill4", "4");
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill5", "5");
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill6", "6");
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill7", "7");
		LOCTABLE_SETSTRING("PTUI", "Touch.Skill8", "8");
		LOCTABLE_SETSTRING("PTUI", "Touch.ThrowBall", "Ball");
		LOCTABLE_SETSTRING("PTUI", "Touch.QuickItem", "Item");
		LOCTABLE_SETSTRING("PTUI", "Touch.TogglePartner", "Partner");
		LOCTABLE_SETSTRING("PTUI", "Touch.Emote", "Emote");
		LOCTABLE_SETSTRING("PTUI", "Touch.SwitchTarget", "Switch");
	}
};

IMPLEMENT_MODULE(FPTUIModule, PTUI);

FSoftObjectPath PTUIStyle::MaterialPath(EPTUIMaterial Which)
{
	switch (Which)
	{
	case EPTUIMaterial::Sphere: return FSoftObjectPath(TEXT("/Game/TamerOnline/UI/Materials/M_PT_UI_Sphere.M_PT_UI_Sphere"));
	case EPTUIMaterial::Circle: return FSoftObjectPath(TEXT("/Game/TamerOnline/UI/Materials/M_PT_UI_Circle.M_PT_UI_Circle"));
	case EPTUIMaterial::Capture: return FSoftObjectPath(TEXT("/Game/TamerOnline/UI/Materials/M_PT_UI_Capture.M_PT_UI_Capture"));
	case EPTUIMaterial::MapDisc: return FSoftObjectPath(TEXT("/Game/TamerOnline/UI/Materials/M_PT_UI_MapDisc.M_PT_UI_MapDisc"));
	default: return FSoftObjectPath(TEXT("/Game/TamerOnline/UI/Materials/M_PT_UI_Radial.M_PT_UI_Radial"));
	}
}

FSoftObjectPath PTUIStyle::IconPath(EPTUIIcon Which)
{
	// In EPTUIIcon order: the files of Tools/ui/make_line_icons.py.
	static const TCHAR* const Names[] = { TEXT("bag"), TEXT("map"), TEXT("menu"), TEXT("lock"), TEXT("trainer"), TEXT("team"), TEXT("dex"), TEXT("quests"),
		TEXT("events"), TEXT("social"), TEXT("pass"), TEXT("shop"), TEXT("trophy"), TEXT("settings"), TEXT("close") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EPTUIIcon::Count), "one file name per line icon");
	const TCHAR* Name = Names[FMath::Clamp(static_cast<int32>(Which), 0, static_cast<int32>(EPTUIIcon::Count) - 1)];
	return FSoftObjectPath(FString::Printf(TEXT("/Game/TamerOnline/UI/Icons/Line/T_PT_Line_%s.T_PT_Line_%s"), Name, Name));
}

UMaterialInstanceDynamic* PTUIStyle::MakeMaterial(UObject* Outer, EPTUIMaterial Which)
{
	UMaterialInterface* Material = Cast<UMaterialInterface>(MaterialPath(Which).TryLoad());
	return Material ? UMaterialInstanceDynamic::Create(Material, Outer) : nullptr;
}

UTexture2D* PTUIStyle::LineIcon(EPTUIIcon Which)
{
	return Cast<UTexture2D>(IconPath(Which).TryLoad());
}

FVector2D PTUIStyle::FitInBox(float Width, float Height, float Box)
{
	const float Longest = FMath::Max3(Width, Height, 1.f);
	return FVector2D(FMath::Max(Width, 1.f), FMath::Max(Height, 1.f)) * (Box / Longest);
}

void PTUIStyle::SetPictureFit(UImage* Image, UTexture2D* Texture, float Box)
{
	if (!Image || !Texture)
	{
		return;
	}
	const FVector2D Size = FitInBox(Texture->GetSizeX(), Texture->GetSizeY(), Box);
	FSlateBrush Brush;
	Brush.SetResourceObject(Texture);
	Brush.ImageSize = Size;
	Image->SetBrush(Brush);
	Image->SetDesiredSizeOverride(Size);
}

FSlateBrush PTUIStyle::MaterialBrush(UMaterialInterface* Material, float Size)
{
	FSlateBrush Brush;
	Brush.SetResourceObject(Material);
	Brush.ImageSize = FVector2D(Size, Size);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	return Brush;
}

UPTIndexedButton* PTUIStyle::MakeCloseButton(UWidgetTree* Tree, int32 Index, FPTOnIndexedButtonClicked OnClicked)
{
	if (!Tree)
	{
		return nullptr;
	}
	// The button may be stretched by the row it sits in; the drawn box is only the 28 x 28 inside it (the owner, 18/10:
	// the X looked big), so the button itself draws nothing and keeps its content centred.
	FSlateBrush Empty;
	Empty.DrawAs = ESlateBrushDrawType::NoDrawType;
	FButtonStyle Style;
	Style.SetNormal(Empty);
	Style.SetHovered(Empty);
	Style.SetPressed(Empty);
	Style.SetDisabled(Empty);
	Style.SetNormalPadding(FMargin(0.f));
	Style.SetPressedPadding(FMargin(0.f));
	UPTIndexedButton* Button = Tree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
	Button->Setup(Index, MoveTemp(OnClicked));
	Button->SetStyle(Style);
	USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(28.f);
	Size->SetHeightOverride(28.f);
	UBorder* Pad = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Pad->SetBrush(Round(FLinearColor(1.f, 1.f, 1.f, 0.06f), 8.f, FLinearColor(1.f, 1.f, 1.f, 0.18f), 1.f));
	Pad->SetHorizontalAlignment(HAlign_Center);
	Pad->SetVerticalAlignment(VAlign_Center);
	// A thin line X, the canvas's stroke (the owner, 18/10: the bold letter looked coarse); the letter only without it.
	if (UTexture2D* Line = LineIcon(EPTUIIcon::Close))
	{
		UImage* Mark = Tree->ConstructWidget<UImage>(UImage::StaticClass());
		FSlateBrush Brush;
		Brush.SetResourceObject(Line);
		Brush.ImageSize = FVector2D(14.f, 14.f);
		Mark->SetBrush(Brush);
		Mark->SetDesiredSizeOverride(FVector2D(14.f, 14.f));
		Mark->SetColorAndOpacity(Hex(0xf1, 0xf3, 0xf8));
		Pad->SetContent(Mark);
	}
	else
	{
		UTextBlock* Glyph = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Glyph->SetText(FText::FromStringTable(PTUIStringTables::UI, TEXT("Panel.Close.X")));
		Glyph->SetColorAndOpacity(FSlateColor(Hex(0xf1, 0xf3, 0xf8)));
		SetFont(Glyph, EPTFont::Text, 11, TEXT("Regular"));
		Pad->SetContent(Glyph);
	}
	Size->AddChild(Pad);
	Button->SetContent(Size);
	if (UButtonSlot* Inside = Cast<UButtonSlot>(Size->Slot))
	{
		Inside->SetHorizontalAlignment(HAlign_Center);
		Inside->SetVerticalAlignment(VAlign_Center);
	}
	return Button;
}
