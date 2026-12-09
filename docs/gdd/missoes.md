# Quests and achievements (M8)

Vol. 3 ch. 9. First part built on 2026-10-17. In code: `Source/PTGameplay/Public/Quests/PTQuests.h`.

## 1. The rule
- A quest is **data**: a line of `[/Script/PTGameplay.PTQuestSettings] Quests` in `Config/DefaultGame.ini`. The code does
  not know any quest by name.
- The game never says "this quest advanced". It says **what happened** (`UPTQuestComponent::Notify`), and every open
  quest that asked for that moves. The same happening can move a quest and an achievement.
- The server is the only writer. The list of a character is replicated to its owner only.

## 2. What a quest is
| Field | Meaning |
|---|---|
| `Id` | Stable forever: a save keeps it |
| `Kind` | `Main` (gold in the tracker), `Side` (blue), `Achievement` (open from the start, no chain) |
| `Goal` | `Talk`, `Defeat`, `Event`, `Deliver`, `Reach` (below) |
| `Target` | What the goal is about; empty = any (not for Deliver and Reach) |
| `ItemId`, `Count` | The item of a delivery; how many times |
| `Requires` | The quest that must be done first (a quest is **open** when it is not done and that one is) |
| `RewardXp`, `RewardMoney`, `RewardItemId`, `RewardItemCount` | Paid at once when it finishes |

Texts: `PTDialogue.csv`, keys `Quest.<Id>.Title` and `Quest.<Id>.Goal` (and the pt-BR file).

## 3. The goals and who tells them
| Goal | Target | Who calls `Notify` |
|---|---|---|
| Talk | the NPC's `DialogueId` | `APTNpcActor::ServerInteract`, when the conversation opens |
| Defeat | species id as text | `APTGameMode`, for who owns the defeat (F10, `UPTKillCreditSubsystem`) |
| Event | `Starter`, `Capture`, `Buy`, `Level` | the starter choice, a successful capture, a shop purchase, each trainer level gained |
| Deliver | the NPC's `DialogueId` | the same talk: if the bag (and its backpacks) holds `Count` of `ItemId`, they are taken, all or nothing |
| Reach | `<Map>` or `<Map>.Town` | the component itself, once per `ReachCheckSeconds`, only while a Reach quest is open |

A quest that is not open does not count what happens (the five defeats of "Restless wilds" only count after leaving the
village).

## 4. Rewards
Experience through `AddTrainerXp`, money through the wallet, items through `GrantItem` (what does not fit goes to the
mail, like loot). A quest is first marked done, then paid: a reward (a level) may finish an achievement in turn.

## 5. The save
No new column. A finished quest is a character flag `quest.<Id>`; a count half way is a number under the same name, in
the same `flags` object of the save (`FPTCharacterSnapshot::Counters`). A reader older than this skips the numbers.

## 6. On screen
- The tracker (screen 7.2 of the canvas as a provisional look): under the minimap, the first open main quest (gold) and
  the first open side quest (blue), with the goal, "3/5" and a thin bar. Drawn by `UPTAlertsWidget`.
- Side notices: "Quest updated", "Quest complete", "Achievement unlocked" (`PushToast`). What a character already had
  when it came in is not announced.

## 7. The list today
Story: talk to the professor → choose the first creature → leave the village → defeat 5 wild creatures.
Side: bring a Potion to the mother; capture a wild creature. Ten achievements (first creature, 10 / 50 / 200 defeats,
1 / 10 captures, levels 5 and 10, a first purchase, five conversations).

## 8. Staff and tests
- `PTQuestEvent <Goal> <Target> [Amount]` (`Net.Action.Debug.QuestEvent`): tells your own quests that something
  happened, through the same call the game uses.
- `PT.Gameplay.Quests.Rules` (the rules, the project's list, the save) and battery step 8.1 Quests (three bots).

## 9. Not built
- A quest log screen (all quests, finished ones, achievements): only the tracker exists.
- The choice chest (pick one reward of several), a quest giver that offers and a quest that must be accepted, turn-in
  at an NPC, a marker over the NPC's head, the distance to the goal ("320 m").
- The optional short fight with the rival.
- Daily and repeatable quests.
- Quests as a CSV with a generated asset (today the list is small enough for the `.ini`, like the shops).

## Achievements per species (2026-10-20, night item 33)
Two per species of the spawn tables (the ones that appear in the world), written by
`Tools/unreal/species_achievements.py` into a generated block of `[/Script/PTGameplay.PTQuestSettings]` and the texts
of PTDialogue (English and pt-BR): `AchCatch_<SpeciesId>` (catch one: the capture says Event `Capture.<SpeciesId>`)
and three kill milestones, `AchDefeat_<SpeciesId>_10`, `_50` and `AchDefeat_<SpeciesId>` (100): achievements are open from the start, so they count together and the journal shows the smallest one not done first (the next milestone). PROVISIONAL rewards, all experience: 40 for the catch, 30, 80 and 150 for the milestones.
Run the script again after editing `spawn_entries.csv`.
