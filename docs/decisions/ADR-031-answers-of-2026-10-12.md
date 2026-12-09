# ADR-031: The user's answers of 2026-10-12 (character, Codex, balance reference)

- **Status:** Accepted
- **Date:** 2026-10-12
- **Milestone / chapter:** M9 (appearance) · balance · how we work

## Context
The user answered the three questions of the README and added a spreadsheet: the analysis of an old TamerOnline-style
server he ran (`docs/maps/analise_servidor_servidor de referência.xlsx`, local only). Codex (ChatGPT) now works on the
repository too.

## Decision
1. **The modular character replaces the gray trainer** as the game's character and may be used to build the NPCs
   (the professor, the rival and the others). Because the pack is bought and never committed, the repository keeps the
   gray trainer; a machine that has the pack uses the pack's catalog (`UPTAppearanceSettings::IsLocalCatalogActive`).
2. **How Codex is used is Claude's call.** Claude plans, reviews, writes the documents the user reads and commits;
   Codex gets closed tasks with a written brief and never commits. The goal is more work per week, not less review.
3. **Codex's loose report files are deleted**; everything it produces is reviewed by Claude.
4. **The spreadsheet is the balance reference, not a copy** (`docs/gdd/balanceamento.md`): the player starts at level
   1; the game should end up a little harder than the reference; trainer equipment will add strength later; money
   will stop dropping from creatures; a shiny is much stronger than the reference's; quests give part of the rewards.
5. **This week is features; map work comes last.**

## Alternatives considered
| Alternative | Why not |
|---|---|
| Commit the pack so every machine has the new character | A bought pack is never committed (ADR-029); how it ships inside a packaged game is a later decision |
| Let Codex write the README and the state documents | Its texts were hard for the user to read and it invented a progress count |
| Copy the reference server's numbers | The game has other sources of strength (equipment, quests) and wants a different difficulty |

## Consequences
- **Positive:** the user sees his own character in the game; two workers; a ruler for the numbers.
- **Negative / costs:** tests and the battery run on the gray trainer, so the new bodies are checked by local
  screenshots and by the local asset validation only; a Codex task that edits C++ blocks every build until it ends.
- **Follow-ups:** the level cap (99, 500 or 999) is open (README question); NPC presets; emotes on the new skeleton;
  the balance pass in the order of `balanceamento.md` section 5.

## Addendum, the same day (the user's second message)
- **Level cap 999 for now** (he will think again: the range is long). Strength always grows with the level, but little
  after the first hundred: `trainer_xp.csv` and `trainer_level.csv` got points up to 999; nothing changed from 1 to 99.
- The names of the bodies and of the starter sets stay; **the NPCs are built with the new character** (seven looks in the
  local catalog); Claude may add work to the week's list.
- New requests, done: the move bar leaves during a conversation and answers the mouse (either button uses the move or
  the quick item); notices sit above the bar. Asked and not done: dragging an item from the bag to a quick slot
  (needs quick slots saved per character; README question).

## Addendum 2, the same evening (the user's third message)
- **Quick items are the character's and are saved**: what the player puts in a quick slot stays there after leaving
  and coming back (`PTQuickItems`, `Net.Action.SetQuickItem`, counters `Quick.1` to `Quick.3`). How a gamepad changes
  them is for later (he will look at it: a settings or menu line).
- **The level cap is 999**, said twice. It may change after closed tests with players.
- **NPCs are free to vary**: the healer is a woman dressed in white; the professor may be a man or a woman and has
  black hair (seen from above the gray looked odd); the shopkeeper may be either.
- He saw the female body "in men's clothes" and "bald": the default hair was the shaved style on both bodies and only
  five pieces of clothing had come in. Now the defaults are short (him) and long (her) and twelve pieces are in.
- He asked for NPCs that move while standing (tap a foot, look around). Done by code: they turn to who comes near and
  glance around. Real gestures need animations (README question).

## Addendum 3, before the user left for the afternoon
- All four open questions accepted as suggested: retarget idles for NPC gestures (and make more if possible); quick
  items on a gamepad through a line of the Start menu; the NPCs stay as they are; dragging from the bag comes with the
  canvas's bag.
- **The fight with the rival is postponed** and becomes part of a bigger system: NPC trainers spread on the map, each
  with a level and a team, fought once per character, paying experience (more for the stronger ones) and sometimes
  items (`docs/gdd/treinadores.md`).
- **The week's list grows to forty items** (the README's travel prompt), taking in the pending list; solve as much as
  possible, split work with Codex, use the recommended answer for any doubt.
- **Only simple tests for now** (build and unit tests): the full battery is growing and the user runs it at night.

