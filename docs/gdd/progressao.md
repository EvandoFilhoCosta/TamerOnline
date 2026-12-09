# Experience and levels

Vol. 2 ch. 12 (the trainer's progression). Written 2026-10-15. Every number here is PROVISIONAL.

## 1. Who has a level
The **trainer** (1 to 999, `UPTProgressionSettings::MaxTrainerLevel`). A creature has none: the trainer's level decides
which species obey (`min_trainer_level`) and strengthens the partner through the trainer level layer (ADR-005,
`Tools/unreal/data/trainer_level.csv`).

## 2. Experience
- `APTPlayerState::TrainerXp` is the experience inside the current level; it replicates to its owner only.
- `Tools/unreal/data/trainer_xp.csv` -> `CT_PT_TrainerXp` (`Tools/unreal/m8_xp_data.py`): the row `XpToNext`, x = level,
  value = experience to the next level, a straight line between the levels written. `PTProgression::XpToNext`.
- `PTProgression::AddXp`: a gain may pay several levels; the last level keeps nothing.

## 3. Where it comes from
- **Defeats** (`APTGameMode::GrantKillXp`): the owner of the defeat (F10) gets the victim's maximum health x
  `KillXpPerMaxHealth`. Off with `bKillXp=False` (the battery's server).
- Staff: `PTGiveXp`.
- Later: quests, the first registration of a species, events.

## 4. The creature's own experience
The creature that was out when the defeat happened adds the same amount to `FPTCreatureInstance::Xp`. Every
`CreatureXpPerMovePoint` of it is one bonus upgrade point for its moves (ADR-024; capped by `MaxBonusPoints`). It never
becomes a level.

## 5. Saved
`trainer_level` and `trainer_xp` with the character (docs/gdd/contas.md); the creature's experience inside its record.

## 6. On screen
`UPTTrainerXpWidget`: the level pill and the experience bar of screen 2.1 of the canvas.

## 6b. What a faint costs (2026-10-12)

- When the trainer faints the server takes `FaintXpLossFraction` (5 %, provisional, `[/Script/PTGameplay.PTProgressionSettings]`)
  of the experience **inside the current level**, rounded down (`PTProgression::XpAfterFaint`). The level is never lost;
  no item, money or creature is ever lost.
- The player is told at once (`ClientTrainerFainted`) and the card of screen 5.8 shows it while the server counts
  `RespawnDelay`. The trainer comes back at the map's player start (the "last Center" comes with the Centers).

## 7. How a creature grows (2026-10-16, ADR-027; decided: B, by dungeon items)
> **2026-10-13, ADR-033:** the growth item is the **cube** (element of the dungeon x tier Basic, Medium, Ultra, Mega), 20 growth steps in four bands, a daily energy for the runs. The numbers are in ADR-033 sections 3 and 4. Built on 2026-10-13 (`PTGrowth`, `Net.Action.GrowCreature`); the move unlocked at steps 2, 5, 8, 11, 14 and 17 is not.

The user chose **B**. A (the creature's own XP, §4) stays only as the source of move points. Today only A exists in code.
- **A. By fighting:** the creature's own XP (§4), 1 move point per `CreatureXpPerMovePoint`.
- **B. By materials (the user's leaning, like Genshin's characters):**
  - dungeons by **element** (fire, lightning, water ...) and **tier** (easy, medium, hard, ultra hard) drop a growth
    item of that element and tier;
  - the tier matches the creature's stage: easy for base forms (a Criatura 004 needs the easy fire dungeon), harder
    tiers for later stages;
  - the item raises the creature's **growth step**; the step unlocks moves and adds a *small* amount of health,
    attack and defense (the trainer's level layer, ADR-005, stays the main strength);
  - it is not a level race: no creature level in the HUD.
- If B wins: a `growth_items.csv` (element x tier -> item id), a `growth_step` on `FPTCreatureInstance` (save format
  bump, `PTCharacterSnapshot`), the dungeon block (README block 14) drops the items, and `Net.Action.UseGrowthItem`
  through `PTGrowth::Check`. A and B can also coexist (XP for move points, materials for steps).
- Decided 2026-10-16 ("itens de masmorra para o crescimento"). Work: README blocks 31 and 32.
