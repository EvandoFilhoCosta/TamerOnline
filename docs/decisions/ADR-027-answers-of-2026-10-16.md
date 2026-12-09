# ADR-027: Answers of 2026-10-16 (language per category, creature growth, one-shot capture)

- **Status:** Accepted for the language and the capture rules; Accepted for the creature growth too (B, answered the same day)
- **Date:** 2026-10-16
- **Milestone / chapter:** M6 (languages), M2/M4 (progression, capture), M4 (moves), UI

## Context
The user wrote a long message after a trip. It answers three README questions and adds new design. Nothing here was built
on 2026-10-16: the session had no Unreal editor (docs only). Every item has its work block in the README.

## Decision
### 1. Language per category (future, M6 "languages")
A player may keep some things in English and the rest in Portuguese. The setting will be **one language per category**
(options menu, `idioma.md` §8): interface text, dialogue, voices (when there are audio files), move and item names,
descriptions. Typical use: names of moves and items in English, descriptions in Portuguese. This also **answers README
questions 1 and 2**: species and move names are not forced either way; the player picks (default: the game language).
Code consequence: a name and its description are different String Table keys (`Move.<id>.Name`, `Move.<id>.Desc`), so
each category can read its own culture.

### 2. Creature growth: B, dungeon items (decided 2026-10-16)
- **A (today):** the creature earns its own XP in fights; every 1500 pays a move point (`progressao.md` §4).
- **B (the user's leaning):** a Genshin-like **material route**. Dungeons drop **growth items by element** (fire, lightning
  ...) and by **difficulty tier** (easy, medium, hard, ultra hard). Easy dungeons drop what a base-stage creature needs
  (a Criatura 004 needs the easy fire dungeon). The items raise the creature's growth step, which unlocks its moves and
  adds a *little* health, attack and defense. It is not a combat-level race.
- The user picked B ("itens de masmorra para o crescimento"); `progressao.md` §7. The level pill stays as it is (his answer on question 4). No confirmation before a ball is thrown (question 5).

### 3. Capture is one chance (supersedes ADR-023 "the body stays and can be tried again")
A fainted wild body offers **loot or capture, not both**. Throwing a ball gives up the loot at once (the drops are
dropped). **Success:** the creature joins. **Failure:** the creature is lost, the body is gone, no retry. See `captura.md` §8.

### 4. Basic attack (future)
The basic attack is **fast and free** (no mana, short cooldown, pressed again and again), like the light attack of a
fighting game. It waits on rigs and animations (M4 animation work). Noted in `golpes.md` §6.

### 5. Move bar
Eight slots stay (ADR-025 §15). A creature shows only the moves it knows; a base-stage creature has about four, the
other slots are empty. That is the intended behaviour, not a bug.

### 6. Trainer look
A MetaHuman-style character is being considered; the analysis is `docs/pipeline/metahuman-analysis.md`
(recommendation: not as the in-game body). The new asset packs the user bought go to the art session (`arte.md` §13).

## Consequences
- `captura.md`, `idioma.md`, `progressao.md`, `golpes.md` carry the new text; README has the work blocks 31 to 40.
- The capture change breaks two guards that expect the retry (battery 4.4 and `PT.Gameplay.Capture.*`): they change in
  the same block as the code.
