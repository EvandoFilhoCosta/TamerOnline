# ADR-018: Fight time targets, checked from the data

- **Status:** Accepted
- **Date:** 2026-10-02
- **Milestone / chapter:** M2 · after S7 (the demo point); `combate.md` §10

## Context
- After S7, fights were very short: a wild Criatura 006 knocked out the starter in ~3 s and an uncovered trainer in ~4 s.
- The user set provisional targets (2026-10-02): ~12 s for a creature against one of the same level, ~8 s for an
  uncovered trainer against an Aggressive creature. They will be tuned after playing.
- Rule 4: numbers are data. A balance change should be checked by a test, not by feel alone.

## Decision
- **A pure estimate**, `PTFightTime::EstimateSeconds`: the wild brain's move rule (first ready, affordable move in slot
  order, every `WildThinkInterval`), the damage formula's expected value per use, mana regen. No approach time.
- **Reference fights in config:** `UPTCombatSettings::FightTimeReferences` (attacker species, defender species or a
  trainer at a level, target, gate) and `FightTimeTolerance` (±20 %). Creatures have no level: "the same level" means
  the same species.
- **The gate:** `PT.Gameplay.Combat.FightTime.References` loads the real data and fails when a gated reference is off.
  It logs the whole table every run.
- **Calibration:** `DamageScale` 0.5 → 0.15 (the demo fight, Criatura 004 vs Criatura 004: 12.0 s); the trainer's
  `Defense` / `SpDefense` 20 → 12 (Criatura 006 vs a level-1 trainer: 7.5 s). All provisional.
- **Criatura 005 and Criatura 006 same-species fights are reported only** (16.5 s, 22.5 s): every stage has the same two
  moves, so fight time grows with HP. Open for the user.

## Consequences
- Every later data change (a species, a move, the formula) shows its effect on fight time in the unit tests.
- World damage is unchanged (no defense, no damage scale).
- The trainer's defense changes (12 in the first pass, 24 after the update below): it only matters when it has no
  partner out.

## Alternatives considered
- **Raise HP instead of lowering damage:** also changes world damage (traps, `PTDamageSelf`, the battery's lethal
  numbers). Damage scale and defense touch attacks only.
- **A simulation with real actors:** slow and noisy; the expected-value estimate is enough to set targets.

## Update (2026-10-02, same day): stronger moves for evolutions and one move at a time
- The user chose stronger moves for evolutions (the list grows with evolution). Criatura 005 adds Fire Fang and Dragon
  Rage; Criatura 006 adds Wing Attack and Flamethrower (`criaturas.md` §6a).
- **One move at a time:** with six moves, the estimate (and the brain) fired all of them in the first 1.25 s, and a
  trainer fell in 1–5 s at any sane defense. Every move now grants `Cooldown.Move.Global` for `MoveGlobalCooldown`
  (0.75 s, provisional), checked by the ability, the player's RPC and the wild brain.
- The trainer's defense goes 12 → 24. All four references are gated now: 12.0 / 12.75 / 13.75 s and 7.75 s.

## Update (2026-10-03): the trainer's fight time by evolution stage
- The user's night block 8: an uncovered trainer falls in ~8 s to a basic creature, ~6 s to a middle one, ~4 s to a
  final one. Three gated references replace the single Criatura 006 one.
- The stages were 5x apart against a trainer (39 / 21 / 7.75 s) and the targets ask for 2x, while every same-species
  fight must stay at 12 s. Trainer stats alone can't do that (they move the three together), so the **species' offense
  and defense move close together** and evolution pays in HP and moves (`combate.md` §10). Scratch's cooldown 1.5 →
  1.0 s; the trainer's Defense 12, SpDefense 14.
- Result: 12.0 / 12.25 / 12.0 s and 8.5 / 6.5 / 3.75 s, all six gated within ±20 %.
- **Rejected:** a damage multiplier against trainers per stage (a rule only for one kind of target, outside the one
  damage formula of ADR-006); keeping the stats and living on the edge of the tolerance (9.5 / 6.5 / 3.75 s at best).

