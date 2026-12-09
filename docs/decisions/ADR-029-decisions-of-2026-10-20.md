# ADR-029: Decisions of 2026-10-20 (licences, the trainer, the HUD equal to screen 2.1, sprites)

- **Status:** Accepted (the user's work order of 2026-10-20)
- **Date:** 2026-10-20
- **Milestone / chapter:** UI, M2/M4 (moves), art pipeline

## Context
The user tried the build of 2026-10-19 and wrote six decisions at the top of his work order.

## Decision
1. **Licences.** Every art pack the user puts in the project (Fab, Marketplace, compatible Unity packs, other sites)
   was bought and is licensed. The question is not asked again; the origin is written in
   `docs/pipeline/external-art.md` when known. The git rules do not change: a third party's pack stays local (out of
   git); **creature models and creature SPRITES never go to git and are never published** (they are another company's
   characters, even when bought); only generic substitutes are committed.
2. **The trainer.** The new character pack was a test and he did not like it (a thick body; the hair was not attached).
   **The project's own trainer is the default again.** The pack stays as a local test option, **off by default**
   (`pt.LocalTrainerPack 1`). Character creation must be **data**: a catalog of parts (body, head, hair, eyes,
   eyebrows, colours) so that a pack can be swapped later with no code change.
3. **The HUD is screen 2.1** (`docs/UI/telas/Main.dc.html`). The bar goes back to **six moves** (three on each side of
   the orb). Moves 7 and 8 leave the HUD and the controls. The number of slots is a setting
   (`UPTMoveUpgradeSettings::EquippedMoveSlots = 6`); a record keeps `PTCreature::NumMoveSlots` (8) entries, so a save
   written with eight keeps loading. Replaces ADR-025 §15 (eight slots).
4. **The trainer's level and experience sit beside the orb** of the creature's health, not in the corner; the thin
   experience bar along the foot of the screen stays.
5. **The world map is not built in this round.** Only its rules are written in `docs/gdd/mundo.md`.
6. The small reference map is optional.

## How it was built (2026-10-20)
- A slot at or beyond `EquippedMoveSlots` is refused to a player (`PTMoveUpgrades::CheckEquip`, `ServerUseMove`); its
  key does nothing on the client; the move bar and the moves panel draw only the slots in play. Staff commands and the
  wild creatures' own lists still use the whole record.
- `PTCreatureArt` finds a species' icon and portrait by id, on demand: the machine's local sprites
  (`UPTLocalCreatureSprites`, written by `Tools/unreal/local_creature_sprites.py` under `/Game/_LocalPlaceholder`), else
  the species' own generic pictures (`UPTSpeciesData::Sprites`, empty today), else nothing: the screen keeps the
  type's icon and colour, which are committed.
- The canvas gives sizes in pixels; a Slate font size is in points: **px x 0.75**.

## Consequences
- The gamepad's LT + face buttons (moves 5 to 8) now reach only 5 and 6; LT + X and LT + B do nothing until the user
  gives them something else (`controles.md`).
- A creature that had moves in slots 7 and 8 keeps them in its record; they are not shown or used.
- Not built: the catalog of the trainer's parts (the project's own trainer is one mesh with no separate head or hair:
  the catalog needs meshes to hold; see the README's pending list).

## Answers of 2026-10-21
1. **Parts of the character:** the user is still choosing a pack of base bodies (male and female, with hair, eyes and
   faces). Until then the catalog of parts has the project's own trainer as its only entry and test data, so that the
   new pack enters as data only (`docs/pipeline/corpo-base.md`).
2. **The keys 7 and 8, and the gamepad's LT chord of the two moves that left:** they use quick items 3 and 4 (the
   berry and the fourth slot). Provisional.
