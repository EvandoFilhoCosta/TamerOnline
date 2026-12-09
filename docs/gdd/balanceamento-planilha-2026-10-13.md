# Reference workbook balance review — 2026-10-13

> **Read with care (2026-10-13):** Codex wrote this and hit its usage limit during its last checking pass. The file is whole (all five sections, the block of proposed changes closed) and its first pass had already corrected five samples, but the final verification did not finish: every proposed value must be checked against the sheet before it is applied. Nothing here has been applied.

## Scope and method

The reference workbook is a static analysis of the servidor de referência server. Its values are a ruler, not a copy target.
This review reads all sheets in `docs/maps/analise_servidor_servidor de referência.xlsx` and compares them with the current
project CSVs and with `balanceamento.md`, `balanceamento-proposta.md`, `economia-proposta.md`, and the previous
workbook summary in `balanceamento-referencia.md`.

The dimensions below are the workbook's used range, including title and header rows. Source row numbers in this
document are Excel row numbers. No project data CSV is changed by this plan.

## 1. Sheet inventory

| Sheet | Size | What it holds | Existing docs use it? |
| --- | ---: | --- | --- |
| Resumo | 53 × 8 | Global rates, formulas, alerts, ball rates, and expanded-content counts. | yes |
| criaturas | 421 × 21 | Types, minimum and wild levels, combat attributes, derived HP/XP, move count, and evolution summary. | partly |
| Bestiário | 335 × 18 | Bestiário photo/storage IDs, gender distribution, types, two level fields, evolution text, displayed moves, passives, abilities, and status. | no |
| Captura | 312 × 10 | Effective capture chance for four balls and mean Ultra Orb attempts by species/form. | partly |
| Golpes | 3,344 × 12 | Per-species move slot, learn level, cooldown, range, target, power, type, wild-use interval/chance, and raw special damage. | partly |
| XP Treinador | 505 × 5 | Levels 1–500, cumulative XP, XP to next level, stage multiplier, and overlap notes. | yes |
| Drops | 812 × 10 | Drop item, XML chance, base chance, global loot rate, estimated effective chance, quantity, and source file. | partly |
| Spawns | 264 × 10 | Aggregate spawn-point counts, respawn distribution, shiny eligibility/rate, and direct shiny spawns. | partly |
| Preços | 459 × 10 | Shop, creature-sale, service, and casino prices in source and displayed-money units. | partly |
| Evoluções | 143 × 12 | Evolution target, method, configured/effective levels, up to two item requirements, status, and inconsistencies. | partly |
| Stones | 268 × 13 | Stone/object uses, boost compatibility, drop sources, estimated chance, quantity, and source. | partly |
| Boost | 933 × 9 | Each allowed species/stone pair, +50 cap, base cost, cost step, formula, and status. | partly |
| Pesca | 25 × 11 | Fishing species, skill gate, unused level field, chance, interval, rods, bait, and notes. | yes |
| Itens | 10,393 × 18 | Expanded item catalog plus client ID, principal sprite, PNG file, and icon status. | partly |
| Ícones de itens | 14 × 4 | Extraction totals, source client files, manifest/ZIP outputs, transparent sprites, and missing mappings. | no |
| Tier e TM | 10 × 3 | Evidence that criaturas tiers and TMs are absent; boost machine and clan ranks are distinct systems. | yes |
| Clãs e ranks | 50 × 13 | Nine clans, five ranks each, level/item/capture/kill requirements, and trainer titles. | partly |
| Tasks NPC | 80 × 12 | NPC kill tasks, effective objectives/rewards, storage, repetition, status, and source. | no |
| Quests | 41 × 12 | Chests, NPC/group missions, requirements, rewards, storage, repetition, broken registrations, and sources. | no |
| Sistemas | 21 × 4 | Registered systems, their status, principal rules, and implementation sources. | partly |

## 2. What is new

### Bestiário sheet

This is a new sheet relative to the previous summary. It exposes presentation and content fields that the balance
documents did not use: photo item ID, discovery/capture storages, gender distribution, Bestiário level versus registry
level, a complete display string for moves, passives, abilities, and a completeness warning.

| Row | Species | Gender | Bestiário / registry level | Displayed move count | Passive | Abilities | Status |
| ---: | --- | --- | ---: | ---: | --- | --- | --- |
| 6 | Criatura 001 | 87.5% male / 12.5% female | 18 / 20 | 9 | none | Cut | level mismatch |
| 9 | Criatura 004 | 87.5% male / 12.5% female | 18 / 20 | 7 | none | none | level mismatch |
| 30 | Criatura 025 | 50% male / 50% female | 20 / 40 | 9 | Electric Charge | Light | level mismatch |
| 68 | Criatura 063 | 75% male / 25% female | 12 / 10 | 4 | none | Light, Blink, Teleport | level mismatch |
| 152 | Criatura 147 | 50% male / 50% female | 15 / 20 | 6 | Dragon Fury | none | level mismatch |

Project implication: `species.csv` has capabilities but no photo, storage, gender, passive, or Bestiário-level fields.
Those columns should not be forced into the current balance CSVs. They are candidates for a later Bestiário/content
schema.

### Tasks NPC sheet

This new sheet distinguishes displayed text from the effective objective/reward and records whether a task repeats.
It also states that progress requires at least 50% damage and that the reference server supports up to 30 concurrent
task slots.

| Row | NPC/key | Context | Effective objective | Effective reward | Repetition |
| ---: | --- | --- | --- | --- | --- |
| 6 | Juvenal | Aurora | 10 Criatura 063, 8 Criatura 064, 5 Criatura 065 | 5× hundred dollar note | repeatable |
| 7 | Junior | Aurora | 20 Criatura 063, 20 Criatura 064, 20 Criatura 920, 25 Criatura 065 | 5× hundred dollar note | once |
| 8 | Sand Trainer_1 | Orebound Clan | 20 Criatura 912, 20 Criatura 005, 25 Criatura 075 | clan rank promotion | per promotion |
| 9 | Sand Trainer_2 | Orebound Clan | 20 Criatura 031, 20 Criatura 095, 25 Criatura 034 | clan rank promotion | per promotion |
| 10 | Rock Trainer_1 | Orebound Clan | 20 Criatura 075, 20 Criatura 903, 25 Criatura 064, 25 Criatura 924 | clan rank promotion | per promotion |

Project implication: these counts and rewards cannot be copied because several targets and the reference currency do
not exist here. The reusable design evidence is the explicit repetition rule, contribution threshold, and separation
between displayed and effective rewards.

### Quests sheet

This new sheet provides concrete mission gates and rewards and, importantly, preserves broken or unregistered rows.
That makes it useful as a negative reference for validation as well as a reward ruler.

| Row | Quest | Minimum level | Reward | Status |
| ---: | --- | ---: | --- | --- |
| 6 | Quest 0 | 100 | 10× ten-thousand note + 25 Fire Stones | active |
| 7 | Quest 1 | 100 | 10× ten-thousand note + 25 Earth Stones | broken action-ID lookup |
| 8 | Quest 2 | 100 | 10× ten-thousand note + 25 Rock Stones | active |
| 9 | Quest 3 | 100 | 10× ten-thousand note + 25 Darkness Stones | active |
| 10 | Quest 4 | 100 | 10× ten-thousand note + 25 Leaf Stones | active |

Project implication: mission rewards can be a primary source for evolution items, but 25 stones per chest is not a
safe project number. The project still needs its own mission cadence, stone sink, and reward budget.

### Item icon columns in `Itens`

The last four columns are new to the previous summary: `Client ID`, `Sprite principal`, `Arquivo PNG`, and
`Status do ícone`. They connect server item IDs to extracted client art.

| Row | Item | Client ID | Principal sprite | PNG | Status |
| ---: | --- | ---: | ---: | --- | --- |
| 1,678 | great ball | 3,279 | 51,927 | `02391_great_ball.png` | extracted |
| 1,679 | ultra ball | 3,280 | 51,919 | `02392_ultra_ball.png` | extracted |
| 9,086 | Leaf Stone | 10,530 | 49,688 | `11441_leaf_stone.png` | extracted |
| 9,092 | Fire Stone | 10,536 | 49,736 | `11447_fire_stone.png` | extracted |
| 9,104 | Dragon Scale | 11,484 | 51,450 | `12417_dragon_scale.png` | extracted |

Project implication: use the separate `item_icons.csv` mapping and keep only file names in version control. The PNGs
remain owner-local.

### Item icon summary sheet

This new sheet documents the extraction pipeline and its failure modes.

| Row | Component | Quantity/state | Result |
| ---: | --- | --- | --- |
| 6 | server catalog | present | 12,315 server IDs have a client-ID link; 12,314 point to a DAT appearance |
| 7 | sprite metadata | present | client 8.54 validated with 12,009 item appearances |
| 8 | item sprites | present | 65,434 classic 32×32 sprites decoded |
| 9 | generated PNGs | 12,314 | one default-appearance PNG per mapped server ID |
| 10 | searchable manifest | 12,336 rows | maps server ID, client ID, name, sprite, file, and status |

The sheet also reports 297 transparent appearances, 21 item IDs without an OTB link, and one client ID outside the
DAT. Those are source inconsistencies, not project import errors.

### Updated `Golpes` data and previously unused columns

The previous summary counted 2,552 data rows. The current workbook has 3,339 data rows. The repository does not hold
the previous workbook, so a safe row-level diff is impossible, but the current sheet now supplies move rows for
species the previous summary described as having none. The wild-use interval/chance and raw special-damage columns
also remain unused by the project docs.

| Row | Species | Move | Level | Cooldown | Power | Wild interval / chance |
| ---: | --- | --- | ---: | ---: | ---: | --- |
| 25 | Criatura 003 | Tackle | 80 | 10 s | 50 | not recorded |
| 51 | Criatura 006 | Ember | 80 | 10 s | 42 | 2,664 ms / 30% |
| 64 | Criatura 007 | Water Gun | 20 | 20 s | 55 | 2,993 ms / 28% |
| 174 | Criatura 025 | Thunder Shock | 40 | 10 s | 65 | 2,805 ms / 29% |
| 960 | Criatura 130 | Hydropump | 98 | 70 s | 120 | 3,839 ms / 23% |

Project implication: the workbook can now calibrate `species_moves.csv` for all current evolution families. It is
not a safe direct source for `moves.csv` because the reference can give the same named move different power values by
species, while the project stores one global move row.

## 3. What it suggests for this project

### `species.csv`

The current 34-species scope is respected. No rows for absent species are proposed here.

- Set Criatura 069's `evolve_item` from `0` to project item `22` (`LeafStone`). The reference requires one Leaf Stone
  for Criatura 069 → Criatura 070 (Evoluções row 45).
- Set Criatura 129's `evolve_item` from `0` to project item `21` (`WaterStone`) only if the owner accepts a partial mapping.
  The reference requires Water Stone plus Crystal Stone (Evoluções row 68), and the current project schema can store
  only one item.
- Keep the already-applied project evolution levels rather than reverting to reference levels. The reference levels
  remain useful upper bounds, but the owner already chose faster project pacing.
- Treat capture values as test targets, not automatic replacements. The source-derived Capture Orb targets for useful
  anchors are: Criatura 013 100% (Captura row 18), Criatura 016 100% (row 21), Criatura 129 100% (row 134), Criatura 133 20.7253886%
  (row 138), Criatura 004 6.24024961% (row 9), Criatura 025 3.805899144% (row 30), and Criatura 003/Criatura 006/Criatura 009
  0.2666488901% (rows 8, 11, and 14). These values only become proposed `catch_rate` values if the project's field is
  confirmed to mean final Capture Orb probability.

### `moves.csv` and `species_moves.csv`

Keep the global move powers and cooldowns unchanged for now. The project's intentionally faster combat and global
move rows do not match the reference's species-specific move tuning. Use the new sheet first for learn-level pacing:

| Species / move | Current learn level | Reference level | Source | Proposal |
| --- | ---: | ---: | --- | --- |
| Criatura 016 / QuickAttack | 8 | 1 | Golpes row 118 | 1 |
| Criatura 025 / Thunderbolt | 26 | 40 | Golpes row 175 | 40 |
| Criatura 025 / ThunderWave | 12 | 40 | Golpes row 176 | 40 |
| Criatura 025 / Agility | 10 | 50 | Golpes row 181 | 50 |
| Criatura 035 / Sing | 8 | 40 | Golpes row 250 | 40 |
| Criatura 074 / Harden | 5 | 15 | Golpes row 552 | 15 |
| Criatura 095 / Harden | 5 | 50 | Golpes row 704 | 50 |
| Criatura 130 / HydroPump | 45 | 98 | Golpes row 960 | 98 |
| Criatura 071 / SleepPowder | 8 | 55 | Golpes row 529 | 55 |

These are literal reference levels. They should be accepted as a set only after checking that a captured species has
at least two usable starting moves at its project minimum trainer level.

### `drops.csv`

Use only stone items that already exist in `items.csv`. The reference's estimated effective chances are directly
available and can tighten the current stone ladder:

| Species | Existing project item | Current chance | Reference effective chance | Source | Proposal |
| --- | --- | ---: | ---: | --- | ---: |
| Criatura 005 | FireStone | 2% | 1.75% | Drops row 124 | 1.75% |
| Criatura 006 | FireStone | 4% | 3.5% | Drops row 117 | 3.5% |
| Criatura 002 | LeafStone | 2% | 3.5% | Drops row 340 | 3.5% |
| Criatura 003 | LeafStone | 2% | 3.5% | Drops row 769 | 3.5% |
| Criatura 008 | WaterStone | 2% | 3.5% | Drops row 796 | 3.5% |
| Criatura 009 | WaterStone | 2% | 3.5% | Drops row 91 | 3.5% |
| Criatura 130 | WaterStone | missing | 1.75% | Drops row 301 | add 1.75%, quantity 1 |
| Criatura 070 | LeafStone | missing | 3.5% | Drops row 799 | add 3.5%, quantity 1 |
| Criatura 071 | LeafStone | missing | 3.5% | Drops row 773 | add 3.5%, quantity 1 |

Do not lift common material drops to the reference's frequent 100% results. The current project deliberately uses a
scarcer item-funded economy.

### `items.csv`

The three existing evolution stones remain the only price changes directly supported by both the workbook and the
current catalog: FireStone 5,000 → 17,000 (Preços row 35), WaterStone 5,000 → 12,000 (row 26), and LeafStone
5,000 → 12,000 (row 27). This is not new information, but it remains unresolved in the current CSV.

During the audit, `items.csv` grew from 30 to 90 rows and gained 60 cube placeholders with value 0. The workbook has
no matching element-by-tier cube economy, so this plan proposes no cube prices. The discrepancy with the requested
16 future cubes needs an owner decision before those rows receive icons or values.

The icon mapping is independent of item balance and lives in `item_icons.csv`. No binary image belongs in a project
CSV.

### `trainer_level.csv` and `trainer_xp.csv`

No new numeric change is proposed from the added sheets. The current trainer attribute curve already implements the
project's slow post-99 growth. The reference XP curve was fully covered by the existing proposal.

The new Tasks and Quests sheets show why XP and money should be reviewed together with mission cadence. Their reward
quantities use a different economy and several absent species/items, so copying them would invent an exchange rate.
Keep `trainer_xp.csv` unchanged until project mission XP per hour is measured or budgeted.

### `spawn_tables.csv` and `spawn_entries.csv`

Keep all current `shiny_chance=0.005` values. The reference uses 2% for eligible species and 1% for Criatura 130, but the
owner already chose a rarer project target.

The workbook has aggregate point counts, not place names or coordinates. It supports rarity ordering but cannot map
species to `Place.Starter.*` keys. The following placement rows are therefore explicitly the assistant's suggestions:

| Table | Species | Current | Suggested weight | Reason |
| --- | --- | --- | ---: | --- |
| Starter_Shore | Criatura 130 | missing | 0.02 | rare evolved water encounter beside Criatura 129 |
| Starter_Route3 | Criatura 095 | missing | 0.10 | rock/ground fit for the existing Criatura 074 route |
| Starter_Route3 | Criatura 111 | missing | 0.05 | rarer rock/ground encounter |
| Starter_Forest | Criatura 002 | missing | 0.05 | rare evolved grass encounter beside Criatura 001 |

Do not place Criatura 006, Criatura 009, Criatura 003, Criatura 018, Criatura 026, Criatura 071, or Criatura 124 until an appropriate late-game or
biome-specific table exists.

### Next candidates outside the current CSV scope

Prioritize items that unlock current species chains: `ThunderStone`, `CocoonStone`, `HeartStone`, and `CrystalStone`.
Then consider `VenomStone`, `RockStone`, `PunchStone`, `DarknessStone`, `EarthStone`, `EnigmaStone`, `IceStone`, and
`MetalCoat`. All have exact local icon candidates documented in `docs/pipeline/item-icons.md`.

The shortest species expansion list is the direct evolution targets of current terminal rows: Criatura 036, Criatura 057,
Criatura 064, Criatura 075, Criatura 912, Criatura 093, Criatura 208, Criatura 110, Criatura 926, and Criatura 148. Adding these before unrelated species
lets the current roster use more of the workbook's evolution and move data.

## 4. Proposed-change block

Rows marked `assistant's suggestion` are not direct workbook values. Capture rows use exact workbook probabilities
as test targets and remain conditional on field semantics. This is a plan only; none of these CSVs was edited.

```csv
file,key,column,current value,proposed value,source sheet,source row
Tools/unreal/data/species.csv,Criatura 069,evolve_item,0,22,Evoluções,45
Tools/unreal/data/species.csv,Criatura 129,evolve_item,0,21,Evoluções,68
Tools/unreal/data/species.csv,Criatura 013,catch_rate,0.6,1.0 (reference test target),Captura,18
Tools/unreal/data/species.csv,Criatura 016,catch_rate,0.6,1.0 (reference test target),Captura,21
Tools/unreal/data/species.csv,Criatura 129,catch_rate,0.7,1.0 (reference test target),Captura,134
Tools/unreal/data/species.csv,Criatura 133,catch_rate,0.35,0.207253886 (reference test target),Captura,138
Tools/unreal/data/species.csv,Criatura 004,catch_rate,0.45,0.0624024961 (reference test target),Captura,9
Tools/unreal/data/species.csv,Criatura 025,catch_rate,0.3,0.03805899144 (reference test target),Captura,30
Tools/unreal/data/species_moves.csv,Criatura 016/QuickAttack,min_trainer_level,8,1,Golpes,118
Tools/unreal/data/species_moves.csv,Criatura 025/Thunderbolt,min_trainer_level,26,40,Golpes,175
Tools/unreal/data/species_moves.csv,Criatura 025/ThunderWave,min_trainer_level,12,40,Golpes,176
Tools/unreal/data/species_moves.csv,Criatura 025/Agility,min_trainer_level,10,50,Golpes,181
Tools/unreal/data/species_moves.csv,Criatura 035/Sing,min_trainer_level,8,40,Golpes,250
Tools/unreal/data/species_moves.csv,Criatura 074/Harden,min_trainer_level,5,15,Golpes,552
Tools/unreal/data/species_moves.csv,Criatura 095/Harden,min_trainer_level,5,50,Golpes,704
Tools/unreal/data/species_moves.csv,Criatura 130/HydroPump,min_trainer_level,45,98,Golpes,960
Tools/unreal/data/species_moves.csv,Criatura 071/SleepPowder,min_trainer_level,8,55,Golpes,529
Tools/unreal/data/drops.csv,Criatura 005/FireStone,chance,0.02,0.0175,Drops,124
Tools/unreal/data/drops.csv,Criatura 006/FireStone,chance,0.04,0.035,Drops,117
Tools/unreal/data/drops.csv,Criatura 002/LeafStone,chance,0.02,0.035,Drops,340
Tools/unreal/data/drops.csv,Criatura 003/LeafStone,chance,0.02,0.035,Drops,769
Tools/unreal/data/drops.csv,Criatura 008/WaterStone,chance,0.02,0.035,Drops,796
Tools/unreal/data/drops.csv,Criatura 009/WaterStone,chance,0.02,0.035,Drops,91
Tools/unreal/data/drops.csv,Criatura 130/WaterStone,chance,<missing>,0.0175,Drops,301
Tools/unreal/data/drops.csv,Criatura 070/LeafStone,chance,<missing>,0.035,Drops,799
Tools/unreal/data/drops.csv,Criatura 071/LeafStone,chance,<missing>,0.035,Drops,773
Tools/unreal/data/items.csv,FireStone,value,5000,17000,Preços,35
Tools/unreal/data/items.csv,WaterStone,value,5000,12000,Preços,26
Tools/unreal/data/items.csv,LeafStone,value,5000,12000,Preços,27
Tools/unreal/data/spawn_entries.csv,Starter_Shore/Criatura 130,weight,<missing>,0.02 (assistant's suggestion),Spawns,109
Tools/unreal/data/spawn_entries.csv,Starter_Route3/Criatura 095,weight,<missing>,0.10 (assistant's suggestion),Spawns,176
Tools/unreal/data/spawn_entries.csv,Starter_Route3/Criatura 111,weight,<missing>,0.05 (assistant's suggestion),Spawns,200
Tools/unreal/data/spawn_entries.csv,Starter_Forest/Criatura 002,weight,<missing>,0.05 (assistant's suggestion),Spawns,120
```

## 5. Open questions for the owner

1. Does `species.csv catch_rate` mean the final Capture Orb probability, or is another formula applied? Without that
   answer, the capture sheet is a test ruler only.
2. Should the project support two evolution items and quantities, or deliberately simplify every evolution to one
   item? The reference uses two-item requirements for Criatura 002, Criatura 129, Criatura 111, Criatura 095, and others.
3. Should missing stones be added now, starting with Thunder, Cocoon, Heart, and Crystal, or should the corresponding
   current evolutions remain item-free?
4. Should reference move levels be copied literally, scaled to the project's lower evolution levels, or used only to
   preserve early/mid/late ordering?
5. Should evolved forms appear rarely in the wild, or should most of the 12 current species absent from
   `spawn_entries.csv` remain evolution-only?
6. Are the proposed 1.75%/3.5% stone-drop chances acceptable, or should the project's scarcer-economy direction keep
   the current 2%/4% ladder?
7. Should project tasks use a contribution threshold and explicit repeatability like the reference, and what mission
   XP/money budget should replace the reference currency?
8. Are the four guessed icons (`OranBerry`, `TestRelic`, `FairyDust`, `FrostHair`) acceptable for prototypes, or should
   they remain unmapped until custom art exists?
9. Which cube scope is authoritative: the requested 16 future items or the 60 current `items.csv` rows covering 15
   elements × Basic/Medium/Ultra/Mega? The local candidate palette has 16 files, but none is assigned until this is
   resolved.
