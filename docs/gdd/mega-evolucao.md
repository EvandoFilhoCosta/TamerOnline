# Mega evolution (design on paper only; nothing is built)

**Answers of 2026-10-10 (ADR-025 §14), which win over the text below:** the stone only has to be **in the bag** (no
held item needed; an equip bag for mega stones may come later); how the bar fills, what a mega costs and how long it
lasts are **left open until play tests with other people**.

Status: **draft, 2026-10-09**, written from the user's brief: *levels 50 to 65, a bracelet plus the species' stone,
temporary, a bar that fills by landing hits*. Every number here is a starting point for the user to change. Nothing in
code or data exists yet; this file is what a future stage reads before it starts.

## 1. What it is
- A **temporary form** of a creature during a fight: stronger, bigger, with its own look, for a short time. It is not
  an evolution: the record keeps its `SpeciesId`; nothing about the creature changes when it ends.
- It is the late-game power moment of a trained partner, so it asks for three things at once: a **trainer level**,
  **two items**, and a **bar earned in the fight**.

## 2. What the player needs
| Requirement | Rule | Where it lives |
|---|---|---|
| Trainer level | The trainer's level is at least the species' mega level, **between 50 and 65** depending on the species (a stronger mega asks for more) | a column of `species.csv` (`mega_min_trainer_level`), like `evolve_min_trainer_level` |
| Bracelet | One **Mega Bracelet**, worn by the trainer: a key item, one per character, not consumed | an item of `items.csv` (a new category or an equipment slot when equipment exists); bound to the character (F3 binding) |
| The species' stone | The **mega stone of that species**, held by the creature: not consumed | an item of `items.csv` per species that has a mega; "held by the creature" needs a held-item field on `FPTCreatureInstance` (F5), which does not exist yet |
| The bar | The **mega bar** is full | a meter on the partner (§3) |

- A species without a mega stone simply has no mega. Which species have one is data.
- The bracelet and the stone are not spent: the cost of a mega is the bar.

## 3. The bar
- It belongs to the **partner that is out** and starts empty every time a creature comes out.
- It **fills by landing hits**: each hit that deals damage adds to it (proposal: by the damage dealt as a fraction of
  the target's maximum health, so a weak target can't be farmed faster than a strong one; a miss adds nothing; damage
  taken adds nothing). Status ticks and environmental damage don't count.
- Full bar + the three requirements of §2 = the mega button lights up.
- It **empties when the creature is recalled or faints**, so swapping creatures restarts it. (Open: keep a part of it
  on a swap? The first version keeps none.)
- Out of combat it decays slowly (proposal: after `InCombatDuration`), so it can't be filled on a weak creature and
  carried across the map.

## 4. Using it
- A player action, never automatic: `Net.Action.MegaEvolve` on `APTPlayerController`, rate limited, with the server
  checking level, bracelet, stone, bar, a living partner and "not already mega". An honest "no" tells the player why
  (the same pattern as the partner notices).
- Input on the three devices in the stage that builds it (CLAUDE.md "Input on every device"). The gamepad layout
  (ADR-025) has LT + A / B reserved for attacks 7 and 8; the mega needs its own decision there.
- **While it lasts** (proposal: 30 s, in data):
  - a mega layer on the attributes, in the F6 order next to the Variant layer (proposal: health x1.5 without losing
    the current fraction, offense x1.3; per species in data when a mega has its own identity);
  - its own look: mesh or material by soft reference from the species data (rule 6), a bigger body, a name suffix;
  - optionally one **mega move** that only exists in this form (it would take slot 6 for the duration).
- **It ends** when the time runs out, when the creature faints or is recalled, or when the fight ends. Health keeps
  its fraction when the layer leaves. The bar is empty afterwards.
- One mega at a time per trainer.

## 5. Rules that follow from the project's own rules
- The server decides everything (rule 1); clients only see replicated state: a flag on the body (like `bShiny`) and
  the bar (owner only; other players see the form, not the meter).
- Data, not code (rule 4): which species, which stone, which level, the multipliers, the duration and the look are
  rows and assets. The code only knows "mega form", never a species.
- The fight-time targets (`combate.md` §10) get a reference for a mega fight, so the numbers are judged against a
  target and not by feel.
- PvP and group content (M8, M9) will need their own limits (a mega in a duel, megas against the Gigante).

## 6. What it depends on (so it can't be built yet)
- A **held item** on the creature record (F5) and the items for stones and the bracelet.
- More species with final models: a mega needs its own mesh or at least its own material, and today every creature
  is a placeholder.
- The HUD for the bar (the UI stage), and the user's review of where it sits on the canvas.
- Suggested milestone: **E1** (forms and eggs, Vol. 2 ch. 15), after the first real species set.

## 7. Open questions for the user
1. Does the bar fill by hits landed (count) or by damage dealt (proposal above)?
2. How long does it last: 30 s, or until the fight ends?
3. Is the mega stone held by the creature (needs the held-item field) or is it enough to have it in the bag?
4. One level per species between 50 and 65, or a fixed level for all?
5. Does the mega have its own move?
