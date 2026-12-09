# Shiny and the creature index (M4)

Source: Vol. 2 ch. 2 (the shiny material), ch. 9 (variants) and ch. 11.3 (the index). Numbers are PROVISIONAL.
In code the index is the "dex" (`UPTDexComponent`); "Bestiário" is only player-facing text.

## 1. Shiny
- **Stronger (2026-10-12, PROVISIONAL numbers):** a wild shiny has its own multipliers on top of its variant's
  (`ShinyWildHealthMultiplier` 5, `ShinyWildOffenseMultiplier` 2: "very hard to defeat"); once it is someone's it
  keeps a small edge (`ShinyPartnerHealthMultiplier` 1.15, `ShinyPartnerOffenseMultiplier` 1.1). All four are
  `UPTCreatureSettings`; they go through the Variant layer (`PTCreatureVariants::GetLayerMultipliers`). The
  experience of the defeat follows the health, so a shiny pays five times more. The battery runs with all four at 1.
- **Decided when a wild creature spawns:** each spawn zone has a `ShinyChance` (`UPTSpawnTable`; the dev zone: 2 %).
  One roll per spawn through `UPTRandomSubsystem` (reason `Spawn.Shiny`, logged with the odds and the number drawn:
  F15), only in zones whose chance is above 0.
- `APTCreatureCharacter::IsShiny()`: replicated once with the body, like the variant. A caught shiny is a shiny record
  (`FPTCreatureInstance::bShiny`), so its body is shiny every time it comes out, and it stays shiny when it evolves.
- **Look:** a material parameter, never another mesh or texture. `M_PT_Creature` reads `Shiny` from Custom Primitive
  Data index 4 (0 or 1): the painted color loses its hue and takes `ShinyColor` (gold) x `ShinyBrightness`.
  PROVISIONAL: the book's shiny recolors four regions of a mask with the species' own four colors; that needs the
  mask texture of the final models. The name shows "(Shiny)".
- **Capture:** `CaptureShinyMultiplier` (0.25) makes it much harder (`captura.md` §3).
- Staff: `PTForceShiny <0|1>`: the creatures you spawn with `PTSpawnCreature` are shiny.
- Not yet: the sparkle when it appears, shiny-only drops, the other variants of the book (Shadow, mini-boss,
  Gigante), the team summary others can see.

## 2. The creature index
- `UPTDexComponent` on the PlayerState: one entry per species with `bCaught` and `bCaughtShiny`; an entry exists from
  the moment the species was **seen**. Replicated to **the owner only** (private data, like the bag and the team). The
  server is the only writer; nothing is ever removed and caught never goes back.
- **Seen:** the first time the player's side (the trainer or its creature) and a wild creature of the species hit each
  other, in either direction, even on a miss. `UPTDexSubsystem` listens to the Damaged event; nothing calls it.
- **Caught:** owning one. The PlayerState listens to its team and its creature depot: a capture, an evolution, a gift
  and the starter all register the species (and the shiny, the first time a shiny one is owned).
- **The panel** (`UPTDexWidget`, built in code): "Bestiário: 2 caught, 3 seen" and one line per species by number
  ("No. 004 Criatura 004: caught (shiny too)", "No. 006 Criatura 006: seen"). Read only.
- **Input on the three devices** (`IA_Dex`): **P**, the gamepad **View / Select** button, the touch **"Dex"** button.
- Not yet: the species page (moves, weaknesses, abilities, where it lives), the potential as stars, the XP for a
  first registration (the trainer XP system), persistence (M5), a species seen from far away without a fight.

Guards: `PT.Gameplay.Dex.Index`, `PT.Gameplay.Creature.Shiny`, `PT.UI.Dex.Lines`, `PT.UI.Input.DeviceCoverage`;
battery step 4.8.

## The scan window's facts (2026-10-20, night item 35)
The Info tab starts with what the creature is (`Species.<Key>.Kind`), its line of the index (`Species.<Key>.Desc`,
original short texts, English and pt-BR in PTCreatures) and its size and rarity: `species.csv` `height_m` and
`weight_kg`, and a rarity read from the catch rate (PROVISIONAL: 0.45 or more common, 0.25 or more uncommon, else rare;
`UPTDexScanWidget::RarityKey`).
