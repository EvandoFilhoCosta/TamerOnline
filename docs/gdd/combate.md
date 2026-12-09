# Combat (combate)

Vol. 1 ch. 11. Decisions: **ADR-006** (pipeline), ADR-005 (attribute layers), ADR-004 (where the ability systems live).

## 1. An attack, in order (server)
1. `UPTHostility::CanDamage(attacker, victim)`. No attacker = the world, always allowed.
2. A dead victim takes nothing.
3. **Hit roll, creature attacks only** (spec tagged `Damage.Attack`): chance = clamp(BaseHitChance × Accuracy ÷
   Evasion, MinHitChance, MaxHitChance). A miss shows "Miss" and still puts both sides in combat. Environmental damage
   skips this step (§1a).
4. **Damage** = max(MinDamage, Power × Atk ÷ max(Def, 1) × DamageScale × Effectiveness × SameType × Crit × Variance).
   - Atk/Def are Attack/Defense, or SpAttack/SpDefense when the move is special (`Damage.Special`).
   - Effectiveness is the type chart product over the victim's types; 0 = immune, which deals 0.
   - A creature's types come from its species (`Type.*` tags granted when the species loads; `criaturas.md` §5).
   - SameType = `SameTypeBonus` if the attacker has the move's type.
   - Crit = `CritMultiplier` with `CritChance`. Variance is uniform in [VarianceMin, VarianceMax].
5. Health −= damage (clamped). Then: InCombat on both sides → floating number on every screen → `Damaged` event →
   `Defeated` at 0.

All rolls happen on the server and are logged (`LogPTGameplay` Verbose: `Damage roll: ...`).

## 1a. Environmental damage: no attacker, always hits (decided 2026-09-30)
- **Damage with no attacker** (traps, poison and burn ticks, lava, staff debug) **never rolls accuracy and always
  hits**. Only a creature's attack rolls accuracy vs evasion.
- **The marker is data on the spec:** creature moves add `Damage.Attack` (from M2). A damage spec without it is
  environmental. Neither the causer nor the instigator decides it: a poison tick keeps its instigator (the creature
  that poisoned, for kill credit, F10) and still always hits.
- **Who may be hit is a separate question, decided by the instigator** (§8): with a creature as instigator the damage
  is an attack for hostility (a covered trainer is spared); with no instigator it is a level hazard (anyone is hit).
- **Damage** = max(MinDamage, Power × Effectiveness × Variance). There are no attacker stats to use, so Attack,
  Defense, DamageScale, crit and the same-type bonus don't apply. Power is the number the designer sets. The type chart
  still applies (lava can be Fire), and immune still takes 0.
- **Why:** the world has no Accuracy. The old path captured it from the missing instigator as 0, so world damage hit
  only at MinHitChance (5%). Attack was 0 as well, so a hit dealt only MinDamage (1).
- One helper builds it: `PTCombat::MakeWorldDamageSpec` (no instigator, no causer, no `Damage.Attack`).
- Test: `PT.Gameplay.Combat.WorldDamage` (always hits against huge evasion; 0 Health kills the trainer).

## 2. Numbers (`DefaultGame.ini [/Script/PTGameplay.PTCombatSettings]`)
| Setting | Default | Meaning |
|---|---|---|
| BaseHitChance / MinHitChance / MaxHitChance | 1 / 0.05 / 1 | hit roll |
| DamageScale | 0.15 | global damage scale (provisional; was 0.5, calibrated to §10 on 2026-10-02) |
| CritChance / CritMultiplier | 0.0625 / 1.5 | critical hits |
| SameTypeBonus | 1.5 | attacker has the move's type |
| VarianceMin / VarianceMax | 0.85 / 1.0 | random spread |
| MinDamage | 1 | smallest non-immune hit |
| InCombatDuration | 10 s | F8 |
| RespawnDelay | 3 s | trainer death |
| RegenTickPeriod | 1 s | F7 mana regen (restart required) |
| DebugMaxPower / DebugMaxBuffMultiplier / DebugMaxBuffSeconds | 500 / 20 / 120 | staff command limits |

## 3. Type chart
- `DT_PT_TypeChart`, row struct `FPTTypeMatchupRow` (AttackType, DefenseType, Multiplier). Imported by
  `Tools/unreal/m1_combat_assets.py` from **`Tools/unreal/data/type_chart.csv`**; edit the CSV, not the table.
- **Only non-neutral pairs** get a row; a missing pair is ×1. Row name convention: `Attack_Defense` (e.g. `Fire_Grass`).
- Dual types multiply (Fire vs Grass/Water = 2 × 0.5 = 1).
- Now: Normal, Fire, Water, Grass. The tags for all 18 types exist (`PTTags`), so adding a type is data only.

## 4. Who can hurt whom (F9)
1. The world (traps, GM) → yes.
2. A trainer whose creature is out → no (§8).
3. Same body, same player (a trainer and its partners), same group (party or pack) → no.
4. Exactly one side wild → yes. Wild vs wild → no.
5. Player vs player → only in an accepted duel, the free arena or ranked (none exists yet → no).

## 5. States
- **State.InCombat (F8):** 10 s after the last attack dealt or taken, hit or miss. Ask `UPTCombatLibrary::IsInCombat`
  (logout, teleport, premium shop and mount will).
- **State.Dead:** a trainer at 0 HP. The body stops and holds a death pose on every screen; move, click and emote input
  are ignored. After 3 s: a new body at a PlayerStart (a creature center from M6), full HP, InCombat cleared.
  Ask `UPTCombatLibrary::IsDead`.
- **Mana regen (F7):** +ManaRegen every second, up to MaxMana, on creatures (trainers have no MP, ADR-011). HP regen
  rules come later.

## 6. Staff debug commands (console; GM/GOD only, see `rede.md` §6)
| Command | Effect |
|---|---|
| `PTDamageSelf <Power> <Type> [1]` | world damage to yourself: always hits for Power × type × variance (§1a; the special flag has no effect on world damage) |
| `PTHeal` | full HP (and MP on a body that has it; not while dead) |
| `PTBuff <Evasion\|MoveSpeed> <Mult> <Seconds>` | temporary multiplier (Evasion 10 → mostly "Miss") |
| `PTSetTrainerLevel <n>` | trainer level (ADR-005) |

## 7. Who fights: creatures, not trainers (design decision, 2026-09-30)
- **The trainer never attacks.** Only creatures deal damage. A trainer has no attack ability and no basic attack.
- **The trainer's actions:**
  - move;
  - throw a capture ball;
  - use items on creatures (e.g. medicine);
  - cosmetic emotes (`emotes.md`).
- **Skills 1–6 are commands:** each one uses a move of the active creature (its six equipped moves, F5), paid with
  **the creature's own MP** and scaled by the trainer level (M4).
- **Trainer attributes are defensive only:** HP, Defense, SpDefense and Evasion, plus MoveSpeed for movement.
  - **MP belongs to creatures:** moves cost the creature's MP (F7), so the trainer has no MP and no MP regen.
  - No Attack, SpAttack, Accuracy or Speed on the trainer.
  - **Built in M2 S1 (ADR-011):** the trainer has the vital, defense and movement sets; creatures add the mana and offense
    sets.
- **The trainer level mainly scales the partner creature** (a hook on the partner's trainer-level layer, F6, M2 S5), not
  the trainer's attack.

## 8. Targeting a trainer (F9; the query since M2 S1)
- **A trainer can be targeted only when it has no active creature in the field:**
  - its creature fainted and no conscious creature is left; or
  - it hasn't released one yet.
- **Who follows the rule:** player target selection (M2 S4) and AI target choice (M2 S7), through one query next to
  `CanDamage`: **`UPTHostility::CanTarget(Chooser, Target)`**. It needs a chooser (the world never picks a target), then
  applies the damage rule.
- **Area attacks never hit a trainer whose creature is out** (decided 2026-10-01, `ideias-backlog.md` #4). A trainer is
  hit only with no creature in the field: it fainted with none left, or the release timing failed. Attacks never reach
  a covered trainer, whether aimed at it or not; the danger for the trainer is the gap between creatures.
  - In code (M2 S1): `FPTHostilityInfo` carries the body's `Kind` and `bHasActiveCreature`, and `CanDamageInfo` refuses
    any attacker against a covered trainer.
  - "Active creature" comes from `APTPlayerState::HasActiveCreature`: true while a released partner is out and conscious
    (M2 S5, ADR-015).
- **Attack or level hazard: decided by the source** (decided 2026-10-01). The attacker is the body behind the damage
  spec's **instigator** (`PTCombat::GetAttacker`), never the actor that carried it:
  - **damage whose instigator is a creature is an attack.** A fire field a creature cast is that creature attacking, so it
    follows the attack rule and never hits a trainer whose creature is out;
  - **damage with no instigator is a level hazard:** lava, a campfire, fire ground placed in the map by design, and
    `PTDamageSelf`. No creature is behind it, so it hits anyone on it, trainer and creature alike, even a trainer whose
    creature is out.
  - Guard: `PT.Gameplay.Combat.HazardSource`. The hit roll is a separate question (§1a): only `Damage.Attack` specs
    roll accuracy, so a creature's poison tick is an attack for hostility but still always hits.
- **Today:** trainers aren't `IPTSelectable`, so they can't be click-selected. Wild creatures choose their targets
  through `CanTarget` (M2 S7, `criaturas.md` §11a): the partner first, an uncovered trainer only with no partner out.
  Guards: `PT.Gameplay.Combat.TargetingRule`, `PT.Gameplay.Wild.PickTarget`, the battery step 2.6 Wild.
- **Player target selection (M2 S4, ADR-013):**
  - It is a server decision. `Net.Action.SelectTarget` is checked by `PTTargeting::CheckSelect`: the target is alive,
    within `TargetSelectRange` of the trainer's body, and passes `CanTarget`. Only the owner receives the selection.
  - It changes on a click and on `IA_SwitchTarget`. **Nothing is selected by itself** (2026-10-10, ADR-025 §14): on
    gamepad and touch an attack command with nothing selected picks the focused creature first
    (`SelectFocusedIfNone`; guard `PT.Gameplay.Targeting.SelectRules`). It is kept until the target faints,
    disappears or goes past the keep range.
  - **Selecting never provokes a wild creature, not even the automatic selection** (decided 2026-10-01). The creature
    only turns toward its selector (cosmetic: no `State.InCombat`, no aggro). Since S7, **only an attack provokes**: the
    attacker of a hit (not a miss) becomes the creature's target. World damage has no attacker and never provokes.
  - Guards: `PT.Gameplay.Targeting.SelectRules` and the battery step 2.3 Target.
- **Open, to decide in M4:**
  - what does a creature that is being recalled count as?

- **Picked to attack (2026-10-03, ADR-013 update):** an explicit selection of a wild creature provokes it at once.
  With a partner out it attacks the partner; with none, the trainer. If the partner faints, is recalled or disappears
  it turns to the trainer; when the trainer dies it drops the target and goes home. (The automatic selection of
  gamepad and touch, which did not provoke, was removed on 2026-10-10.)

## 9. Moves (M2 S6, ADR-016)
- **Skills 1–6** → `Net.Action.UseMove(Slot)`. The server checks partner, move, selected target (`CanDamage`), MP and
  cooldown, then the partner walks into range and uses the move. The trainer never attacks.
- **Two templates:** melee (the hit lands `MeleeImpactDelay` into the clip) and projectile (the hit lands after its
  flight at `ProjectileSpeed`; no projectile actor on the network, a local cosmetic ball).
- **Numbers:**
  - per move in `moves.csv`: Power, ManaCost, Cooldown, Range;
  - the provisional template numbers in `UPTCombatSettings` (Moves).
- **Cost and cooldown** are GEs on the creature (`UPTGE_MoveCost`, and `UPTGE_MoveCooldown` with
  `Cooldown.Move.Slot<N>`). The move bar shows both; the server enforces both.
- **One move at a time** (2026-10-02, provisional): every move also grants `Cooldown.Move.Global` for
  `MoveGlobalCooldown` (0.75 s). No move of that creature starts meanwhile: the ability, the player's RPC (refused as
  "cooling down") and the wild brain (which holds still in reach) all check it. The move bar doesn't draw it yet.
- **Damage:** `PTCombat::MakeAttackSpec`, a `Damage.Attack` spec (it rolls accuracy vs evasion, §1a) from the creature's
  ASC.

## 10. Fight time targets (decided 2026-10-02, provisional; ADR-018)
- **The targets** (the user's, to tune after playing):
  - **a creature against a creature of the same level: ~12 s.** Creatures have no level, so "the same level" means the
    same species;
  - **an uncovered trainer against a creature: by evolution stage** (2026-10-03, the user's night block 8): basic
    **~8 s**, middle **~6 s**, final **~4 s** (it was one target, ~8 s against a Criatura 006).
- **Fight time** = seconds from the first move until the defender's HP is gone. It is estimated from the data by
  `PTFightTime::EstimateSeconds`: every think interval (`WildThinkInterval`) the attacker uses its first move that is off
  cooldown and affordable, in slot order (the wild brain's rule); each use deals the formula's expected value (hit
  chance, mean variance, expected critical bonus, same-type bonus, type chart). Mana comes back every `RegenTickPeriod`.
  Walking, impact delays and projectile flight are left out: it measures the exchange, not the approach.
- **The gate:** `PT.Gameplay.Combat.FightTime.References` estimates the reference fights in
  `UPTCombatSettings::FightTimeReferences` from the real data and fails when a gated one is off its target by more than
  `FightTimeTolerance` (±20 %). The table goes to the test log every run.
- **Calibration (2026-10-02, provisional):**
  - `DamageScale` 0.5 → 0.15;
  - **every stage brings stronger moves** (the user's answer, the list grows with evolution, Vol. 2 ch. 12.4):
    Criatura 005 adds Fire Fang and Dragon Rage, Criatura 006 adds Wing Attack and Flamethrower (§9, `criaturas.md` §6a);
  - **one move at a time:** after any move, none of the creature's moves may start for `MoveGlobalCooldown` (0.75 s).
    Without it the brain fired all six moves in the first 1.25 s and a trainer fell in ~1–5 s at any sane defense;
  - the trainer's `Defense` and `SpDefense` 20 → 24 (`Tools/unreal/m1_gas_assets.py`).
  - World damage (traps, `PTDamageSelf`) uses none of these, so it is unchanged.

- **Calibration by stage (2026-10-03, provisional; data only):** before it, a trainer fell in 39 / 21 / 7.75 s
  (Criatura 004 / Criatura 005 / Criatura 006): the stages were 5x apart, the targets ask for 2x. So:
  - **the stages' offense and defense move close together** (`species.csv`): Attack 26 / 27 / 28, SpAttack 29 / 32 /
    33, Defense 22 / 24 / 26, SpDefense 24 / 26 / 27 (Criatura 004 was 15 / 17 / 13 / 14, Criatura 005 20 / 24 / 18 / 19).
    Offense and defense rise together, so the same-species fights keep their 12 s;
  - **evolution now pays in HP and in moves:** MaxHealth 90 / 105 / 135 (was 80 / 105 / 140) and the growing move list
    (§9). A Criatura 006 still takes down a Criatura 004 in ~5.5 s and needs ~22 s of the Criatura 004's attacks to fall;
  - Scratch's cooldown 1.5 → 1.0 s (a basic creature with two moves waited too long between them);
  - the trainer's `Defense` 24 → 12 and `SpDefense` 24 → 14; MaxHealth stays 150 (world damage is unchanged).

| Reference fight | 2026-10-02 | Now | Target | Gate |
|---|---|---|---|---|
| Criatura 004 vs Criatura 004 (the demo fight) | 12.0 s | 12.0 s | 12 s | yes |
| Criatura 005 vs Criatura 005 | 12.75 s | 12.25 s | 12 s | yes |
| Criatura 006 vs Criatura 006 | 13.75 s | 12.0 s | 12 s | yes |
| Criatura 004 (basic) vs an uncovered level-1 trainer | 39.0 s | 8.5 s | 8 s | yes |
| Criatura 005 (middle) vs an uncovered level-1 trainer | 21.0 s | 6.5 s | 6 s | yes |
| Criatura 006 (final) vs an uncovered level-1 trainer | 7.75 s | 3.75 s | 4 s | yes |

- The slot order matters: the brain uses the first ready move, so a species lists its strongest moves first.
- **What the estimate doesn't know:** a player chooses moves (a partner may hit less often than the wild rule), and the
  approach adds a few seconds in game.

## 10a. Big numbers (2026-10-08, ADR-025 §11; PROVISIONAL)
The user wants large health pools and large damage numbers. Everything was multiplied by 10 **together**, so no fight
lasts longer or shorter than before (the fight-time references of §10 pass unchanged):
- health: `species.csv` `max_health` (Criatura 004 900, Criatura 005 1050, Criatura 006 1350), the trainer's base (1500),
  healing items (`items.csv`: Potion 400, Super Potion 1000);
- damage: `DamageScale` 0.15 -> 1.5 for attacks, and a new `WorldDamageScale` 10 for environmental damage
  (`Power x WorldDamageScale x Effectiveness x Variance`), so status ticks, traps and every staff or battery "power"
  still take the same fraction of a body.
- Mana, costs, cooldowns and the other stats did not change. To undo: both scales back and the three data files.
- Still to decide with the user: whether the numbers should grow further with the trainer's level, gear and outfits.

## 11. Kill credit and rolls that matter (M4, F10 and F15; 2026-10-05)
- **Kill credit (F10):** `UPTKillCreditSubsystem` (server, one per world) listens to the Damaged event and keeps a
  ledger per victim: damage per **side** (a player: the trainer and its creatures count together) and per **group**
  (a party, M8). `GetOwner(Victim)` = the side whose group did the most, inside it the side that did the most; ties
  go to who hit first. World damage and wild attackers claim nothing. A wild creature that heals at home is forgotten.
  Loot (below), capture priority and quest credit ask this service; nothing calls it from the damage code.
- **Rolls (F15):** `UPTRandomSubsystem` (server): `RollChance`, `RollRange`, `RollWeighted`. Every roll is logged with
  its reason, its subject, the odds and the number drawn (`LogPTGameplay`, and a ring of the last 256 for tests and
  staff tools). Drops, capture, rolled potential, eggs and enhancement use it. Per-hit combat rolls (accuracy,
  variance, critical) keep their own stream: they are not rewards. The economy log table (Vol. 4) comes with the
  backend.
- Guards: `PT.Gameplay.Combat.KillCredit`, `PT.Gameplay.Systems.RandomRolls`.

## 12. Status effects and the 18 types (M4; 2026-10-05, provisional numbers)
- **The type chart is complete:** `Tools/unreal/data/type_chart.csv` has the 120 non-neutral matchups of the 18 types
  (a pair without a row is ×1; ×0 is an immunity), imported into `DT_PT_TypeChart` by `m1_combat_assets.py`. Dual
  types multiply (Rock vs Fire+Flying = ×4; Ground vs Fire+Flying = ×0).
- **Three statuses, all project GameplayEffects, applied only through `PTStatus::Apply`:**

| Status | Effect | Numbers (`UPTCombatSettings`) | Immune types |
|---|---|---|---|
| Burn (`Status.Burn`) | Fire damage every tick | `BurnTickPower` 4 every `StatusTickPeriod` 1 s for `BurnSeconds` 6 | Fire |
| Poison (`Status.Poison`) | Poison damage every tick | `PoisonTickPower` 3 for `PoisonSeconds` 8 | Poison, Steel |
| Paralysis (`Status.Paralysis`) | MoveSpeed × `ParalysisSpeedMultiplier` 0.5; each move fails with `ParalysisFailChance` 0.25 | `ParalysisSeconds` 5 | Electric |
| Sleep (`Status.Sleep`, 2026-10-12) | MoveSpeed × `HoldSpeedMultiplier` 0.05 and no move starts; **any damage wakes it** | `SleepSeconds` 6 | none |
| Freeze (`Status.Freeze`, 2026-10-12) | The same hold; **only Fire damage ends it early** | `FreezeSeconds` 4 | Ice |
| Confusion (`Status.Confusion`, 2026-10-12) | Each move fails with `ConfusionSelfHitChance` 0.33 and then hurts the creature itself (world damage of `ConfusionSelfPower` 20) | `ConfusionSeconds` 6 | none |

A move may also **weaken its target** for a while (2026-10-12; `target_debuff`, `target_debuff_multiplier` below 1,
`target_debuff_seconds` of `moves.csv`; `UPTGE_MoveDebuff`, one per victim, apart from the victim's own buff): Growl
(Attack × 0.7) and Leer (Defense × 0.7). A **status move** (Sing, Thunder Wave, Sleep Powder) is a move of power 1
with a high `status_chance`: it goes through the same hit as every attack (accuracy, hostility, combat state).

Whether a status stops a move is one question, `PTStatus::CheckMove` (pure rule: `MoveBlock`); what a hit ends is
`PTStatus::HandleHit` (`EndsOnHit`), called where an attack's Damaged event is published. No move of `moves.csv` causes the
three new ones yet (the `status` column accepts `Sleep`, `Freeze`, `Confusion`); staff: `PTStatusTarget Sleep`.

- **Burn and Poison are damage like any other** (ADR-006): `UPTGE_StatusDamage` is a `UPTGE_Damage` with a duration
  and a period, so every tick goes through the same damage execution: hostility, the type chart (a Water body takes
  half from Burn), floating numbers, kill credit for whoever caused it, defeat. No Damage.Attack tag: a tick never
  misses and ignores Attack and Defense.
- **One of each per body;** applying it again restarts its time. A full heal (`PTCombat::RestoreVitals`: the healer, a
  wild creature back home, a respawn) ends every status. A recalled partner loses its statuses (provisional: the
  record doesn't keep them yet).
- **From moves:** `moves.csv` columns `status` and `status_chance`: a hit that landed may leave it. Today Ember, Fire
  Fang and Flamethrower: Burn 10 %. (Every creature in the game is Fire for now, so Burn only shows on trainers.)
- **Seen by everyone:** the status tags replicate; a creature's name shows `[BRN]`, `[PSN]`, `[PAR]` until the status
  icons exist. Staff: `PTStatusTarget <Burn|Poison|Paralysis>` (the selected target, or your partner).
- **Not yet:** Sleep, Confusion, Freeze (tags reserved), status icons and VFX, a status on a creature in the ball.
- Guards: `PT.Gameplay.Combat.StatusEffects`, the type chart test (120 rows, immunities), battery step 4.3.

## 13. Move shapes (M4; 2026-10-06, provisional numbers)
Source: Vol. 2 ch. 7.1 and 7.3. A move's `shape` (moves.csv) picks the ability template that runs it:

| Shape | Template | What it hits | `shape_size` | Today |
|---|---|---|---|---|
| Single | `UPTGA_MoveMelee` / `UPTGA_MoveProjectile` (by range) | the selected target | - | Scratch, Ember, Fire Fang, Dragon Rage, Wing Attack |
| Cone | `UPTGA_MoveCone` | everything in an angle in front of the creature, toward the target, up to `range` | the full angle (degrees) | Flamethrower (50 degrees, 700 cm, mark 0.4 s) |
| Line | `UPTGA_MoveBeam` | everything on a line from the creature toward the target, `range` long | the width (cm) | Dragon Breath (140 cm wide, 900 cm, mark 0.5 s) |
| Area | `UPTGA_MoveArea` | everything in a circle on the target (no farther than `range`), or around the creature when `range` is 0 | the radius (cm) | Fire Spin (300 cm, up to 600 cm away, mark 0.7 s) |
| Self | `UPTGA_MoveSelf` | the creature itself, no target | - | Rest (restores `self_heal` 50 % of MaxHealth); Harden, Swords Dance, Agility (`self_buff`: an attribute × `self_buff_multiplier` for `self_buff_seconds`, through `UPTGE_MoveBuff`; one buff at a time; a shield is Defense) |

- **The area is frozen when the move is cast** (`PTMoveShapes::Make`): where the creature stood, toward where the
  target stood. It is **marked on the ground** for `telegraph` seconds (`GameplayCue.Move.Telegraph`, drawn locally by
  `APTTelegraphFx`: a faint outline and a red fill growing until the hit). When the time is up **the server hits every
  body standing in it** (`PTMoveShapes::CollectVictims`), measured on the ground with each body's radius, each with
  its own accuracy roll. Stepping out of the mark dodges it; walking into it gets hit.
- **Who can be hit** is only the hostility rule: `UPTHostility::CanTarget` and `CanDamage` (combate.md §8). So an area
  never hits the caster's own side, and **never a trainer whose creature is out**, even standing in the middle of it.
- **No target needed** for a Self move and for an Area with `range` 0 (`PTMoveShapes::NeedsTarget`): the partner uses
  them where it stands. Everything else is aimed at the selected target, as before; the partner walks into reach first
  (`PTMoveShapes::GetReach`: the range, plus most of an Area's radius).
- **A miss gives part of the cooldown back** (`miss_refund`, 0 to 1; 0.5 on every attack today): the slot's cooldown
  effect is moved back in time, so the bar on the owner follows. For a shaped move "it missed" means somebody was in
  the area and nobody was hit; an empty area is a wasted move, with the full cooldown.
- **Wild creatures** use the same templates. A Self move (a heal) only below `WildSelfMoveHealthFraction` (50 %).
- The mark is two flat engine shapes with `M_PT_Telegraph` (unlit, a dithered mask instead of translucency; the
  opacity is Custom Primitive Data). Niagara replaces it with the VFX library.
- **Not learned by default:** Fire Spin, Dragon Breath and Rest are in the species' lists with `starting=0`, so the
  reference fight times and the wild creatures don't change. Staff: `PTEquipMove <MoveId> <Slot 1-6>` puts a move of
  the species' list in a slot of the lead creature (the player's own way to choose its six moves comes with the move
  upgrades).
- Not yet: the charge of a beam as its own clip, status-only cones (Sleep Powder), buffs and
  shields on Self moves.
- The bodies' grid (2026-10-20, night item 21): `PTMoveShapes::CollectVictims` asks `UPTBodyGridSubsystem`
  (`World/PTSpatialGrid.h`) for the bodies in the cells the area touches, then checks the exact shape. Every
  `APTCharacterBase` registers at BeginPlay; a query rebuilds the grid when it is older than `MaxAgeSeconds` (no
  tick). Numbers: `[/Script/PTGameplay.PTSpatialGridSettings]` (PROVISIONAL). The significance pass keeps its loop: it
  must visit every creature to set the far ones' movement interval.
- Guards: `PT.Gameplay.Move.Shapes`, `PT.Gameplay.Move.ShapeData`, battery step 4.5.

- **The telegraph cue's numbers (fixed 2026-10-07):** `GameplayCue.Move.Telegraph` carries `Location` (the origin),
  `Normal` (the direction), `RawMagnitude` (the seconds), `AbilityLevel` (the shape) and `NormalizedMagnitude` =
  `PTMoveShapes::PackSizeAndRange(Size, Range)`. Never put a number above 31 in a cue's `AbilityLevel` or
  `GameplayEffectLevel`: they travel in 5 bits and arrive as 0 (that is how Cone and Line marks lost their length).

## 14. HitFlash and DitherFade (M4; 2026-10-06)
- **The hit's camera shake (2026-10-07, `PTHitShake`):** cosmetic and local, nothing replicates. When a creature
  loses Health on a client, the camera of that machine's player shakes if the creature is **its own partner** or
  **its selected target**. A short wave on the screen plane that dies out (`UPTCombatSettings`: `HitShakeAmplitude`
  5 cm, `HitShakeSeconds` 0.18, `HitShakeFrequency` 22; `bHitShake` turns it off). One instance per camera: a new
  hit restarts it instead of stacking. The switch for the player (accessibility) comes with the options menu.
- `M_PT_Creature` reads two more Custom Primitive Data floats (criaturas.md has the layout): **HitFlash** (index 2: the
  emissive goes white for `HitFlashSeconds` 0.12 s when a creature takes damage, the last hit included) and **Fade**
  (index 3: 0 = solid, 1 = gone; a dithered opacity mask, so the material is Masked and nothing is translucent).
- The fade is used when a ball absorbs a fainted body (and gives it back if the ball breaks) and over a fainted body's
  last `BodyFadeSeconds` (1.5 s). The recall of a partner still disappears at once (the recall would have to wait for
  the fade): pending.
- Both are written by `UPTCreatureVisualComponent` on the machines that draw, on short timers, never on a tick.
