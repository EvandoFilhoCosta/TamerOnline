// Copyright TamerOnline. All Rights Reserved.

#include "PTGameplay.h"
#include "Localization/PTLocalization.h"
#include "Internationalization/StringTableRegistry.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogPTGameplay);

const FName PTGameplayStringTables::Combat(TEXT("PTCombat"));
const FName PTGameplayStringTables::World(TEXT("PTWorld"));
const FName PTGameplayStringTables::Creatures(TEXT("PTCreatures"));
const FName PTGameplayStringTables::Items(TEXT("PTItems"));

class FPTGameplayModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogPTGameplay, Log, TEXT("PTGameplay module started"));
		RegisterStringTables();
	}

private:
	/** Code String Tables: player-facing text that gameplay code shows, localizable without an asset. */
	static void RegisterStringTables()
	{
		LOCTABLE_NEW("PTCombat", "PTCombat");
		LOCTABLE_SETSTRING("PTCombat", "Miss", "Miss");
		LOCTABLE_SETSTRING("PTCombat", "Hit.Immune", "Immune");
		LOCTABLE_SETSTRING("PTCombat", "Hit.Strong", "Super effective");
		LOCTABLE_SETSTRING("PTCombat", "Hit.Weak", "Not very effective");
		LOCTABLE_SETSTRING("PTCombat", "Hit.StrongNumber", "{0}!");

		// Interaction (Vol. 1 ch. 13). Prompt verbs: "Interact.<Interaction.* leaf>".
		LOCTABLE_NEW("PTWorld", "PTWorld");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Default", "Use");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Read", "Read");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Open", "Open");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Talk", "Talk");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Loot", "Loot");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Look", "Look");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Fish", "Fish");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Citizen", "Registrar");
		LOCTABLE_SETSTRING("PTWorld", "Ancient.Reward.Title", "Ancient Slayer");
		LOCTABLE_SETSTRING("PTWorld", "Ancient.Reward.Body", "You helped bring down the Ancient of the island {0}: its title is yours, with {1} experience and the helpers' rewards.");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.Title", "Make an announcement");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.Body", "{0}. Up to {1} letters. No links, phone numbers or swearing; one announcement every {2} minutes.");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.ReachChat", "A highlighted line in everyone's chat");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.ReachRegion", "A ribbon on top for everyone in this region");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.ReachServer", "A gold ribbon for the whole server");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.Hint", "Your message ({0} letters)");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.Send", "Announce");
		LOCTABLE_SETSTRING("PTWorld", "Megaphone.Compose.Cancel", "Cancel");
		LOCTABLE_SETSTRING("PTWorld", "Interact.Shake", "Headbutt");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Title", "Trade");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Invite.Title", "Trade");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Invite.Body", "{0} wants to trade with you.");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Invite.Yes", "Trade");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Invite.No", "Not now");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Notice.Invited", "You asked {0} to trade.");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Notice.Declined", "{0} does not want to trade now.");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Notice.Busy", "{0} can't trade now.");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Notice.TooFar", "{0} is too far away to trade.");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Notice.Cancelled", "The trade was called off.");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Notice.Done", "The trade is done.");
		LOCTABLE_SETSTRING("PTWorld", "Trade.Notice.Failed", "The trade did not happen: something is no longer there or does not fit.");
		LOCTABLE_SETSTRING("PTWorld", "Result.AlreadyUsed", "There is nothing more to do here.");
		LOCTABLE_SETSTRING("PTWorld", "Result.NotAvailable", "You can't do that right now.");
		LOCTABLE_SETSTRING("PTWorld", "Obstacle.Needs.Cut", "A small tree is in the way. A creature that can Cut could clear it.");
		LOCTABLE_SETSTRING("PTWorld", "Obstacle.Needs.RockSmash", "A cracked rock blocks the way. A creature that can Rock Smash could break it.");
		LOCTABLE_SETSTRING("PTWorld", "Obstacle.Needs.Headbutt", "Something rustles up there. A creature that can Headbutt could shake the tree.");
		LOCTABLE_SETSTRING("PTWorld", "Sign.Default", "Welcome to the dev map. Signs, chests and NPCs all use the same interaction.");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Opened", "You open the chest. It's empty for now.");
		LOCTABLE_SETSTRING("PTWorld", "Chest.AlreadyOpened", "You already opened this chest.");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Title", "Choose 1 chest");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Body", "All three stay in the room, but you can open only one. The others disappear for you.");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Option", "{0}: {1}");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Item", "{0} x {1}");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Money", "{0} coins");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Xp", "{0} experience");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Back", "Back");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Once", "You can choose only once");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Sure", "Open the {0}? The other two disappear for you. The choice stays with your character.");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Open", "Open");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Opened", "You opened the {0}");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.InBag", "The items are in your bag. What does not fit goes to the mail.");
		LOCTABLE_SETSTRING("PTWorld", "Chest.Choice.Taken", "You already chose a chest here.");
		LOCTABLE_SETSTRING("PTWorld", "Chest.LakeVault.0", "Blue Chest");
		LOCTABLE_SETSTRING("PTWorld", "Chest.LakeVault.1", "Green Chest");
		LOCTABLE_SETSTRING("PTWorld", "Chest.LakeVault.2", "Golden Chest");
		// Status effects next to a creature's name (M4): "Creature004 [PSN]".
		LOCTABLE_SETSTRING("PTCombat", "Heal.Number", "+{0}");
		LOCTABLE_SETSTRING("PTCombat", "Status.NameFormat", "{0} [{1}]");
		LOCTABLE_SETSTRING("PTCombat", "Status.Short.Burn", "BRN");
		LOCTABLE_SETSTRING("PTCombat", "Status.Short.Poison", "PSN");
		LOCTABLE_SETSTRING("PTCombat", "Status.Short.Paralysis", "PAR");
		// The same states as pills over the move bar (screen 2.1 of the canvas).
		LOCTABLE_SETSTRING("PTCombat", "Status.Short.Sleep", "SLP");
		LOCTABLE_SETSTRING("PTCombat", "Status.Short.Freeze", "FRZ");
		LOCTABLE_SETSTRING("PTCombat", "Status.Short.Confusion", "CNF");
		LOCTABLE_SETSTRING("PTCombat", "Status.Name.Sleep", "Asleep");
		LOCTABLE_SETSTRING("PTCombat", "Status.Name.Freeze", "Frozen");
		LOCTABLE_SETSTRING("PTCombat", "Status.Name.Confusion", "Confused");
		LOCTABLE_SETSTRING("PTCombat", "Status.Name.Burn", "Burned");
		LOCTABLE_SETSTRING("PTCombat", "Status.Name.Poison", "Poisoned");
		LOCTABLE_SETSTRING("PTCombat", "Status.Name.Paralysis", "Paralyzed");
		// The name of a place under the minimap: "Zone.<Map>", "Zone.<Map>.Town" inside its safe area. Provisional names.
		LOCTABLE_SETSTRING("PTWorld", "Zone.L_Starter", "Route 1");
		LOCTABLE_SETSTRING("PTWorld", "Zone.L_Starter.Town", "Aurora Town");
		LOCTABLE_SETSTRING("PTWorld", "Zone.L_Dev", "Test grounds");
		LOCTABLE_SETSTRING("PTWorld", "Npc.Depot", "Your depot is open while you stay close. (Test depot)");
		LOCTABLE_SETSTRING("PTWorld", "Npc.Healer", "Your creatures are fully healed. (Test healer)");
		// Names of people and places are provisional and live here by code, for the user to rename (2026-10-13).
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Professor", "Professor Arruda");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Rival", "your rival");
		LOCTABLE_SETSTRING("PTWorld", "Name.Town_Starter", "Aurora Town");
		// Trainer fights (treinadores.md): the side notices. {0} = the experience paid.
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_Test", "Test trainer");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_VillageHelperLia", "Lia");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_RouteScoutBen", "Ben");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_BugCatcherMilo", "Milo");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_PicnickerJune", "June");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_YoungsterTheo", "Theo");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_FisherNina", "Nina");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_ForestKeeperIris", "Iris");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_ElectricianPax", "Pax");
		LOCTABLE_SETSTRING("PTWorld", "Name.Trainer_HikerBran", "Bran");
		// The places of the first map, as the index names them (provisional names).
		LOCTABLE_SETSTRING("PTWorld", "Place.Starter.Route1", "Route 1 · the first field");
		LOCTABLE_SETSTRING("PTWorld", "Place.World01.Route1", "Route 1 · the tall grass");
		LOCTABLE_SETSTRING("PTWorld", "Place.World01.Route2", "Route 2 · the forest approach");
		// The pirate islands (L_Pirate, provisional names).
		LOCTABLE_SETSTRING("PTWorld", "Place.Pirate.Start", "Starting island · the meadows");
		LOCTABLE_SETSTRING("PTWorld", "Place.Pirate.Cove", "Pirate cove · hills and woods");
		LOCTABLE_SETSTRING("PTWorld", "Place.Pirate.North", "North island · the rock crown");
		LOCTABLE_SETSTRING("PTWorld", "Ancient.Fallen", "Ancient boss {0} of 12 has fallen: a new island has appeared on the map!");
		LOCTABLE_SETSTRING("PTWorld", "Place.Starter.Route2", "Route 1 · by the flowers");
		LOCTABLE_SETSTRING("PTWorld", "Place.Starter.Shore", "Route 1 · the lake shore");
		LOCTABLE_SETSTRING("PTWorld", "Place.Starter.Route3", "Route 1 · near the rocks");
		LOCTABLE_SETSTRING("PTWorld", "Place.Starter.Forest", "The forest past Route 1");
		// Dungeon runs (masmorras.md): the side notices.
		LOCTABLE_SETSTRING("PTWorld", "Name.Dungeon_Test", "Fire dungeon");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_DungeonKeeper", "Dungeon keeper");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Wave", "Wave {Wave} of {Waves}");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.NextRoom", "Room cleared! Walk on to the next room ({Wave} of {Waves}).");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Choose.Body", "How hard do you want it? Only your creature goes in.");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Choose.OptionCost", "{0} · level {1} · {2} energy");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Choose.BodyEnergy", "{0} Your energy: {1} of {2}. It is only spent when you win.");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.NoEnergy", "Not enough energy: this difficulty asks {Wave} and you have {Waves}. It comes back with time.");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Which.Title", "Dungeons");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Which.Body", "Which one? Each gives the cubes of its element.");
		LOCTABLE_SETSTRING("PTWorld", "Name.Dungeon_Water", "Water dungeon");
		LOCTABLE_SETSTRING("PTWorld", "Name.Dungeon_Grass", "Grass dungeon");
		LOCTABLE_SETSTRING("PTWorld", "Name.Dungeon_Electric", "Electric dungeon");
		LOCTABLE_SETSTRING("PTWorld", "Name.Dungeon_Normal", "Normal dungeon");
		LOCTABLE_SETSTRING("PTWorld", "Name.Dungeon_Bug", "Bug dungeon");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Choose.Option", "{0} · level {1}");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Choose.No", "Not now");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Tier.Only", "Go in");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Tier.Easy", "Easy");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Tier.Medium", "Medium");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Tier.Hard", "Hard");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Tier.Extreme", "Extreme");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Boss", "The last wave!");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Won", "Cleared! +{Xp} experience.");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.WonItem", "Cleared! +{Xp} experience and a prize.");
		LOCTABLE_SETSTRING("PTWorld", "Dungeon.Lost", "You were driven out. Heal your team and come back.");
		LOCTABLE_SETSTRING("PTWorld", "Growth.Title", "Creature growth");
		LOCTABLE_SETSTRING("PTWorld", "Growth.Grew", "Growth reached step {Step}.");
		LOCTABLE_SETSTRING("PTWorld", "Growth.AtMaximum", "Growth is already complete.");
		LOCTABLE_SETSTRING("PTWorld", "Growth.NotEnoughCubes", "You need {Missing} more cubes.");
		LOCTABLE_SETSTRING("PTWorld", "Trainer.Started", "The fight begins!");
		LOCTABLE_SETSTRING("PTWorld", "Trainer.Won", "You won! +{0} experience.");
		LOCTABLE_SETSTRING("PTWorld", "Trainer.WonItem", "You won! +{0} experience and a gift.");
		LOCTABLE_SETSTRING("PTWorld", "Trainer.Lost", "You lost. Come back when you are ready.");
		LOCTABLE_SETSTRING("PTWorld", "Trainer.AlreadyBeaten", "We have already fought, and you won.");
		LOCTABLE_SETSTRING("PTWorld", "Trainer.NoCreature", "You need a creature that can fight.");
		LOCTABLE_SETSTRING("PTWorld", "Npc.Professor", "A trainer and a creature grow together. Come back whenever you want advice.");
		LOCTABLE_SETSTRING("PTWorld", "Npc.Guard", "The route is full of wild creatures. Get your partner from the professor first.");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Shopkeeper", "Shopkeeper");
		LOCTABLE_SETSTRING("PTWorld", "Npc.Shop", "Take a look at what I have.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Greeting", "Welcome! You have {0} money. What do you need?");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Buy", "Buy");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Sell", "Sell");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Leave", "Leave");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Back", "Back");
		LOCTABLE_SETSTRING("PTWorld", "Shop.More", "More...");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Mom", "Mom");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Healer", "Nurse");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Depot", "Depot keeper");
		LOCTABLE_SETSTRING("PTWorld", "Name.Npc_Guard", "Gate guard");
		LOCTABLE_SETSTRING("PTWorld", "Shop.BuyWhat", "What will it be? You have {0} money.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.ItemPrice", "{0} - {1}");
		LOCTABLE_SETSTRING("PTWorld", "Shop.HowMany", "{0}: how many? ({1} each; you have {2} money.)");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Quantity", "x{0} ({1})");
		LOCTABLE_SETSTRING("PTWorld", "Shop.SellWhat", "What do you want to sell?");
		LOCTABLE_SETSTRING("PTWorld", "Shop.SellItem", "{0} x{1} - {2} each");
		LOCTABLE_SETSTRING("PTWorld", "Shop.SellHowMany", "{0}: how many? (I pay {1} each; you have {2}.)");
		LOCTABLE_SETSTRING("PTWorld", "Shop.SellAll", "All {0} ({1})");
		LOCTABLE_SETSTRING("PTWorld", "Shop.NothingToSell", "You have nothing I can buy.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Bought", "You bought {1} {0} for {2}. You have {3} money left.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Sold", "You sold {1} {0} for {2}. You have {3} money now.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Result.NotEnoughMoney", "You don't have enough money for that.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Result.NotOwned", "You don't have that many.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Result.TooFar", "Come closer to the counter.");
		LOCTABLE_SETSTRING("PTWorld", "Shop.Result.WalletFull", "Your wallet can't hold more money.");
		LOCTABLE_SETSTRING("PTWorld", "Starter.Choose", "So you are the new trainer. Three creatures wait on the table. Which one goes with you?");
		LOCTABLE_SETSTRING("PTWorld", "Starter.Option", "{0}");
		LOCTABLE_SETSTRING("PTWorld", "Starter.NotNow", "Not now");
		LOCTABLE_SETSTRING("PTWorld", "Starter.Confirm", "{0}, then? It will be your partner from now on. This choice is made only once.");
		LOCTABLE_SETSTRING("PTWorld", "Starter.Yes", "Yes, {0}!");
		LOCTABLE_SETSTRING("PTWorld", "Starter.Back", "Let me think");
		LOCTABLE_SETSTRING("PTWorld", "Starter.NicknameHint", "Nickname (optional, up to 12 letters)");
		LOCTABLE_SETSTRING("PTWorld", "Starter.BadNickname", "A nickname has up to 12 letters, with single spaces and no numbers. Try another, or leave it empty.");
		LOCTABLE_SETSTRING("PTWorld", "Starter.Done", "{0} is yours. Take good care of it. By the way, {1} was here a moment ago and left with {2}.");
		LOCTABLE_SETSTRING("PTWorld", "Npc.Default", "Wild creatures live past the trees. Pick one as your target and keep your distance.");

		// Creature and move names are data, not code (rule 4, ADR-012): a CSV string table under Content, keys
		// "Species.<Key>" and "Move.<Key>". Edit the CSV; the Localization pipeline gathers it like any string table.
		LOCTABLE_FROMFILE_GAME("PTCreatures", "PTCreatures", "Localization/StringTables/PTCreatures.csv");
		// Item names, the same way (M3): keys "Item.<Key>".
		LOCTABLE_FROMFILE_GAME("PTItems", "PTItems", "Localization/StringTables/PTItems.csv");
		// Conversations and signs are data too (docs/gdd/dialogo.md): Tools/unreal/data/dialogues.csv names these keys.
		LOCTABLE_FROMFILE_GAME("PTDialogue", "PTDialogue", "Localization/StringTables/PTDialogue.csv");
		// Every table keeps its English source; the other languages are handed to the engine here (idioma.md).
		for (const TCHAR* Table : { TEXT("PTCombat"), TEXT("PTWorld"), TEXT("PTCreatures"), TEXT("PTItems"), TEXT("PTDialogue") })
		{
			PTLocalization::RegisterTable(Table);
		}
	}
};

IMPLEMENT_MODULE(FPTGameplayModule, PTGameplay);
