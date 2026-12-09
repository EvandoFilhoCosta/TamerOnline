# Conversations (dialogue as data)

Vol. 3 ch. 5. Written 2026-10-14. A conversation is data; the code only knows how to show one and what an answer may
ask of the server.

## 1. The data
- `Tools/unreal/data/dialogues.csv`: one row per node: `dialogue_id`, `node_id` (`start` begins), `speaker_key` (an
  entry of the PTWorld String Table, `Name.<Code>`; empty for a sign), `text_key`, and up to four answers
  (`oN_text`, `oN_next`, `oN_action`).
- `Content/Localization/StringTables/PTDialogue.csv`: every text. `{Player}` is the character's name.
- `Tools/unreal/m6_dialogue_data.py` writes `/Game/TamerOnline/Data/Dialogue/DA_PT_Dialogues` (`UPTDialogueSet`). Edit the
  CSV and run it; never edit the asset. `PT.Gameplay.Dialogue.Data` checks the project's data on every test run: every
  conversation has a `start`, every node has one to four answers, every answer leads somewhere that exists, every text
  is in the table, every action is one an NPC can do.

## 2. In the game
- An NPC with a `DialogueId` only talks when used: the server answers Interact with `ClientStartDialogue`.
- The box is `FPTDialogue` on the controller (`OpenDialogue`), drawn by `UPTDialogueWidget`. Mouse and touch click an
  answer; on the gamepad the open box takes the pad (right stick picks, A answers).
- **A conversation changes nothing by itself.** An answer with an action sends `Net.Action.DialogueAction(Npc, Action)`:
  the server checks the rate limit, that the trainer stands within `DialogueActionDistance` of that NPC, and that this
  NPC does that (`APTNpcActor::ServerRunAction`: `Heal`, `Depot`, `Shop`, `Starter`, `Rival`). Anything else is Invalid.
- An NPC without a `DialogueId` acts at once and says its phrase (the test NPCs of `L_Dev`, which the battery uses).
- A sign's text is a `SignKey` of the same String Table.

## 3. Not built yet
- pt-BR: the project has no localization target; every source string is English.
- The canvas's box (screen 7.3, still "a rever"): portrait, voice, the typewriter effect.
- Conditions on a node (a quest state, an item) and a conversation that gives a quest: with the quests.
- A text field inside a data conversation (the starter's nickname is asked by a box built in code).
