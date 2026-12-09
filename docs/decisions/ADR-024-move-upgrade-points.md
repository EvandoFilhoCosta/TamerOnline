# ADR-024: Move upgrade points belong to the creature; five upgrades with two choices

- **Status:** accepted (implemented 2026-10-06; the user reviews the numbers in `docs/testes-pendentes.md`)
- **Milestone:** M4

## Context
`ideias-backlog.md` #2 left the skill points open: where they come from, who owns them, refunds, what an upgrade
changes, whether they travel in a trade. The user closed them in the order of 2026-10-06: points from the trainer's
level and from quests, kept on the creature; five upgrades per move; a choice between two paths at the third and the
fifth; a refund that costs money and only out of combat; upgrades travel in a trade; `MoveProgress` is the storage; a
validated server action; numbers in a data table.

## Decision
- Points: `trainer level / TrainerLevelsPerPoint` + the creature's own `BonusMovePoints` (a new field of the record),
  minus the sum of its upgrade levels. Nothing else is stored: no counter that can drift.
- `FPTMoveProgress` gains `FirstPath` and `SecondPath`: the paths picked at the first and second level that has a
  choice. Which levels have a choice is the table's business.
- The table is `UPTMoveUpgradeSettings::Steps` in `DefaultGame.ini` (multipliers per level and path). It is a settings
  table rather than a CSV-generated asset because it is one small generic rule, not content per move; it can move to
  a Data Table without touching the rules.
- One place computes a move's effective numbers (`PTMoveUpgrades::Compute`), read by the move ability.
- Three actions (`UpgradeMove`, `RefundMove`, `EquipMove`) share one server path that loads the species, gathers the
  facts, runs a pure check and stores a copy of the record.

## Consequences
- A traded creature keeps its upgrades and its bonus points; with a lower-level trainer its available count can be
  negative (no loss, no new upgrade until the level catches up).
- Every saved creature now carries `BonusMovePoints` and two path bytes per upgraded move (F5: added now, before
  persistence).
- A wild creature never has upgrades (no record).
- The HUD is still missing: the actions are reachable from console commands until the creature panel is built.
