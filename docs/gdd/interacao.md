# Interaction (interação)

Vol. 1 ch. 13. Decisions: **ADR-008** (focus service and universal interaction), ADR-003 (RPC validation), ADR-002
(input). Bindings: `docs/gdd/controles.md`.

NPCs, depot counters, chests, doors, house furniture and (Vol. 2) a fainted creature's body all use **one** contract,
and each device has one way to use it.

## 1. The contract
- **`UPTInteractableComponent`** (a scene component) on any usable actor. Its location is the interaction point:
  range and line of sight are measured to it. Designer fields:
  - `InteractionType`: a tag, `Interaction.Read`, `.Open` or `.Talk` (Loot and Capture come with Vol. 2);
  - `PromptText`: the verb on the prompt ("Read"); empty = the PTWorld String Table entry for the type;
  - `Range`: in cm; 0 = the settings' `DefaultRange` (250);
  - `bRequiresLineOfSight`, `bEnabled`.
- **`IPTInteractionHandler`** on the owner says what happens:
  - server: `ServerInteract` → `Done`, `AlreadyUsed` or `NotAvailable`;
  - client: `IsInteractableFor` (hide the prompt for one player), `OnInteractionConfirmed` (local reaction),
    `GetResultMessage` (the text the HUD shows).
- One actor may carry several interactables (the fainted body: Loot and Capture); every call says which one.

## 2. Focus: one service, with or without a cursor
`UPTFocusComponent` on the player controller, local only, on a timer (`FocusInterval` 0.2 s, no tick). It has
**channels**: `Interact` now, `Target` for creature selection from M2 (`IA_SelectTarget` / `IA_SwitchTarget`), so
there is a single targeting system.
- Candidates register with `UPTFocusSubsystem` (a world registry, no overlap queries).
- **Mouse:** a hovered candidate in range and in sight wins. Hovering one out of range shows the hand cursor; a click
  walks into range (`ClickWalkRangeFactor`), then interacts. WASD cancels the walk.
- **Gamepad, touch, or mouse with nothing hovered:** the nearest valid candidate in front of the trainer:
  - within its range; inside the front cone (`FrontConeHalfAngle` 70°) or within `CloseRadius` (120 cm);
  - score = distance × (1 + `AnglePenalty` × (1 − cos angle) / 2), lower wins;
  - line of sight checked on the best few (`MaxLineOfSightChecks`);
  - the current focus stays until another one is `SwitchMargin` (20%) better: no flicker.
- `IA_SwitchTarget` cycles through the valid candidates and keeps the choice while it stays valid. **Since 2026-10-02
  (ADR-013) it cycles the `Target` channel only (creatures, a combat button).** Signs, chests and NPCs are chosen by
  facing them (the nearest valid one in front, or the one under the cursor) and used with `IA_Interact`.
- Dead (Fainted later): no focus.
- Numbers: `DefaultGame.ini [/Script/PTGameplay.PTInteractionSettings]`.
- Debug: `pt.Focus.Debug 1` logs every candidate once per second (distance, range, score, line of sight).

## 3. Server path (`Net.Action.Interact`, ADR-003)
`IA_Interact` (E, RMB, D-pad Down, a tap on the prompt) → `ServerInteract(component)`, rule Burst 3 / 2 per second.
The server gathers the facts from its own state and checks, in order (`PTInteraction::CheckRequest`):

| Check | Fails as |
|---|---|
| The target still exists; the trainer has a body and isn't dead | honest drop (Verbose) |
| The owner has a handler; the interactable is enabled | Invalid |
| Distance ≤ Range + `ServerRangeTolerance` (75 cm of latency slack) | **Invalid** ("out of range: N cm > M cm") |
| Line of sight | dropped with a Log line (lag can disagree at a corner) |

Then the handler runs, and `ClientInteractionResult` sends back only the outcome enum; the client picks the text.
`PTTestInteractFarthest` (not in Shipping) sends a request for the farthest interactable with no client checks: the
"modified client" test.

## 4. The prompt (HUD)
`UPTInteractionWidget` (PTUI), event driven:
- keyboard+mouse `[E] Read`, gamepad `[D-pad Down] Read`, touch `Tap: Read`. On touch the prompt itself is the button.
- The key comes from the active mapping context, so it follows `controles.md` and future remapping. Short labels are
  PTUI String Table entries `Key.<key>` until the icons of the options menu chapter.
- The result text (a sign, "the chest is empty") closes after `MessageDuration`, on walking away, or on using the
  same target again.
- Placeholder look built in code (dark plates, white text); a WBP child can replace it.

## 5. Test objects in L_Dev
Created by `Tools/unreal/m1c13_interaction_assets.py`: `Sign_Dev`, `Chest_Dev` (side by side in front of
PlayerStart_2), `Chest_Far` (for the click-walk and the out-of-range test).
- **Sign** (`APTSignActor`): the text is map data (`SignText`, default PTWorld `Sign.Default`); the server only confirms.
- **Chest** (`APTChestActor`): opens **once per character**, the first case of the quest-chest type (§6). The lid
  opens locally for that player; the prompt hides for them.
  - **Not persisted:** a server restart forgets it. Until M5 there are no characters, so the key is the player's net
    id. No reward yet (items M3, loot M4).

## 6. Chest types (design, 2026-09-30; not built yet)
A chest's behavior is **data on the interactable** (a type and its parameters), never a new class per chest. The server
keeps every "who opened what" record; clients only see the result.

| Type | Rule | Record (server) | Needs |
|---|---|---|---|
| **Quest chest** | Once per **character lifetime**. | (character id, chest id), forever | M5 persistence |
| **Choice group** | Several chests (e.g. 3) share a group; taking one **locks the others for that character, forever**. | (character id, group id) → the chest taken | M5 persistence |
| **Dungeon / run chest** | Can be opened again on **each run** of a dungeon instance. | (run id, character id), dropped when the run ends | dungeon instances (M7) |
| **Random world chest** | Spawns, rolls items from a **loot table** when opened, despawns, **respawns later**. | spawner state (next respawn time); the roll is logged | M3 items, M4 loot tables, F15 |

- **Rewards** come from the item model (M3) and drop/loot tables (M4). Every roll that matters happens on the server
  and is logged (F15). A reward that doesn't fit in the bag goes by mail (F4).
- The current `APTChestActor` is the quest chest with an in-memory record.

## 7. The per-character record and the website quest tracker
Quest completion and once-per-lifetime chests will also feed a **website quest tracker** that shows which quests each
character has finished. So:
- **Stable ids:** every quest and every chest with lifetime state gets a stable id in data (like the appearance ids:
  never reused, never a name or a path). Choice groups get one too.
- **Server-side only:** the record (completed quest ids, opened lifetime chests, choice-group picks, with timestamps)
  lives with the character in the backend (M5). The game server writes it; the client never does.
- **The website reads it** from the backend, read-only, per character. It never asks the game server.
- The same record answers "can this character open this chest?" on the server, so the game and the website can't
  disagree.

## 8. Open
- Interaction while mounted, surfing or in a transform look (state rules like Dead).
- NPC dialogue (Vol. 3): `Interaction.Talk`, plus Tibia-style chat keywords ("hi", "trade", "bye") as a second way in.
- The fainted body's two interactions (Loot, Capture) and which one the prompt shows first (Vol. 2).
- Button icons per platform (options menu chapter).

## Highlight: what the player is about to use (M2 S4c, ADR-014)
- The hovered `Interact` candidate (mouse), else the focused one (any device), lights up with a **cyan rim**.
- It is local and cosmetic. The focus calls `IPTFocusCandidate::SetFocusHighlight`, and `UPTInteractableComponent` writes
  CPD `Highlight` (index 0) on its owner's meshes. `M_PT_Prop` turns that into a Fresnel rim.
- There is no post-process outline: that would be an extra pass on mobile, and `arte.md` bans outlines.
- Objects that light up must use `M_PT_Prop` (or the same nodes). The sign, the chest and the test NPC (`BP_PT_Npc`,
  `Interaction.Talk`, phrase `PTWorld Npc.Default`) do.

## Test healer NPC (temporary QA helper, 2026-10-03)
Not the creature center (M6). `APTNpcActor::bHealsTeam`: used through the normal interaction (`Net.Action.Interact`:
distance, line of sight, server authority), the server runs `PTPartner::HealTeam`, the same service as the staff
command `PTHealTeam`: every record of the player's team back to full HP and MP (fainted ones conscious again) and the
conscious partner's body too, **and the living trainer's HP** (2026-10-05; a dead trainer is not revived). Feedback: the interaction result text "Npc.Healer". One instance in L_Dev
(`Npc_TestHealer`, `Tools/unreal/m3_test_healer.py`). Guard: `PT.Gameplay.Creature.HealRecords`.
