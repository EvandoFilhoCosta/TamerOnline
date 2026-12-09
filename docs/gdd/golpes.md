# Moves: the eight equipped ones and their upgrades (M4)

Source: Vol. 2 ch. 12.4 (the species' list, the trainer level lock, the bar) and `ideias-backlog.md` #2 (upgrade
points), decided by the user on 2026-10-06. Decision record: ADR-024. Numbers are PROVISIONAL.

## 1. The eight equipped moves (six until 2026-10-11)
- A creature knows the moves of its species' list (`species_moves.csv`) plus its taught moves (TMs, later). It equips
  **up to eight** (`FPTCreatureInstance::EquippedMoves`, `PTCreature::NumMoveSlots`), chosen by the player. Saved as a
  list (`GetEquippedMoveList`): a record from the six-move bar keeps its six and gets two empty slots.
- `Net.Action.EquipMove` (`ServerEquipMove(CreatureInstanceId, Slot 0-5, MoveId)`; MoveId 0 empties the slot):

| Check | If it fails |
|---|---|
| The creature is in the caller's team; the slot is one of the bar's; the creature knows the move | **Invalid** |
| Neither the trainer nor that creature is in combat | "Not during a fight." (the book: the bar is chosen out of battle) |
| The trainer's level is at least the move's `min_trainer_level` | "Your trainer level is too low for that move." (the lock) |
| The slot is not slot 1, and the move is not the one in slot 1 | "Slot 1 is the basic attack: it stays as it is." (`FixedSlot`) |

- **Slot 1 is the basic attack, fixed** (`ui.md` 2.1, 2026-10-07; `UPTMoveUpgradeSettings::bFirstSlotFixed`): the
  player can't swap it, empty it, or move its move to another slot. Slots 2 to 8 are the player's and show "empty"
  with no move; the bar draws slot 1 apart. PROVISIONAL: the basic attack is whatever the creature has in slot 1 (the
  first move of its species' list) until a `basic` column exists in the data. A creature with nothing in slot 1 may
  still fill it. The staff command `PTEquipMove` ignores the rule.

- A move that is already in another slot **swaps places** with the one it replaces: no move is ever equipped twice.
- A creature that is out goes back to its ball and comes out again with the new bar (its abilities are granted when
  it comes out).

## 2. Upgrade points
- **The points are the creature's.** It has one point per `TrainerLevelsPerPoint` (2) levels of the trainer who holds
  it, plus the **bonus points** it earned itself (`FPTCreatureInstance::BonusMovePoints`: quest rewards, up to
  `MaxBonusPoints` 60). Spent points = the sum of its moves' upgrade levels. Available = total - spent.
- Handed to a trainer of a lower level, the count can go negative: nothing is lost, but nothing more can be bought
  until the level catches up.

## 3. Upgrades
- One generic rule for every move (no per-species tree): **up to 5 upgrades per move**, one point each. **The third and
  the fifth are a choice between two paths** (A or B); the choice is kept on the record.
- The table is data (`DefaultGame.ini`, `[/Script/PTGameplay.PTMoveUpgradeSettings]`, `Steps`): each line multiplies
  the move's numbers on top of the levels before it.

| Level | Path | Power | Cooldown | Mana cost | Status chance |
|---|---|---|---|---|---|
| 1 | - | x1.05 | | | |
| 2 | - | x1.05 | | | |
| 3 | A | x1.10 | | | |
| 3 | B | | x0.85 | | |
| 4 | - | x1.05 | | | |
| 5 | A | x1.15 | | | |
| 5 | B | | | x0.75 | +5 % (only a move that has a status) |

  All on path A: power x1.46. All on path B: power x1.16, cooldown -15 %, mana -25 %, status +5 %.
- `Net.Action.UpgradeMove` (`ServerUpgradeMove(CreatureInstanceId, MoveId, Path)`): the creature is the caller's and
  knows the move, the path fits the level (else **Invalid**); honest answers: the move has every upgrade, no point
  left, in combat.
- The numbers a move really uses come from `APTCreatureCharacter::GetMoveStats` (`PTMoveUpgrades::Compute`): the cost
  check, the cost, the cooldown, the damage and the status chance all read them. A wild creature has no record: the
  plain data.

## 4. Refund
- `Net.Action.RefundMove` (`ServerRefundMove(CreatureInstanceId, MoveId)`): undoes **every upgrade of that move** and
  gives its points back, for `RefundCostPerLevel` (200) money per level undone, **only out of combat**. Honest
  answers: nothing to undo, in combat, not enough money. The money is taken first.

## 5. They travel with the creature
- Levels, paths and bonus points are in the instance (`MoveProgress`, `BonusMovePoints`), so a trade or the creature
  depot carries them, and an evolution keeps them (`evolucao.md`): the same instance, the same upgrades.

## 6. The moves panel (2026-10-07)
`UPTMovesWidget` (PTUI, a list built in code; the minimal version of the creature screen, `ui.md` 5.4), opened and
closed by **`IA_Moves`**: K, the left stick's click (L3), the touch "Moves" button.
- The title: the creature and its upgrade points. It opens on the creature that is out, else the first of the team;
  "previous / next creature" change it.
- One line per move the creature knows (its species' list, then taught moves): `[2] Ember +3` (the slot it is in and
  its upgrades), `[  ] Rest` (known, off the bar), `[  ] Flamethrower (trainer level 20)` (the lock).
- Using a move's line opens its own lines: **upgrade** (two lines, path A and path B, at the levels with a choice),
  **undo its upgrades** (with the price), **put in slot 2..6**, **take off the bar**. Slot 1 and its move are never
  offered (the basic attack, §1). Each line sends the same request as the commands below; the server answers on the
  HUD.
- Input: click or tap a line. On the gamepad the panel takes the pad while open (`controles.md`): right stick up /
  down picks the line, left / right changes the creature, Interact (D-pad Down) uses the line.
- Evolving is in the bag (the stone's "evolve your creature" line), which the gamepad now reaches the same way.
- Guards: `PT.UI.Moves.Rows`, battery step 4.7 (the action toggles the panel).

Console commands that send the same actions, kept for tests (TeamSlot = the creature's place in the team, 1-6):
- `PTUpgradeMove <TeamSlot> <MoveId> [A|B]`, `PTRefundMove <TeamSlot> <MoveId>`,
  `PTSetMove <TeamSlot> <MoveSlot 1-6> <MoveId>` (0 empties the slot).
- Staff: `PTGiveMovePoints <TeamSlot> <Points>` (what a quest reward will do).
The answer is shown on the HUD ("Done.", "This creature has no upgrade point left."...).

## 7. Not yet
- The creature panel (the list with locks, the upgrade buttons, the two paths explained), points from quests (M6),
  upgrading a creature that is in the creature depot, an evolved move inheriting upgrades, TMs.
- Guards: `PT.Gameplay.Move.Upgrades`, `PT.Gameplay.Move.UpgradeChecks`; battery step 4.7.

## 6. The basic attack, later (2026-10-16, ADR-027)
Slot 1 should become a **fast, free attack**: no mana, a short cooldown, meant to be pressed again and again (and the
partner's auto-attack keeps repeating it). It waits on the rigs and animations of the creatures (a swing short enough to
chain), so it is not built now. The slots-shown rule: the bar draws eight slots, a creature fills only the moves it
knows (about four for a base stage).

## 8. Six moves in play (2026-10-20, ADR-029)
The user's decision: the bar is the canvas's, three moves on each side of the orb. `UPTMoveUpgradeSettings::EquippedMoveSlots`
(6) is how many slots are in play; a record still has `PTCreature::NumMoveSlots` (8) entries, so nothing about a save
changes. A player cannot equip or use a slot beyond the sixth (`CheckEquip`, `ServerUseMove`); the bar and the moves
panel do not draw it; the keys 7 and 8 and LT + X / LT + B do nothing. Replaces "eight" in §1.

## 9. Free basic attack and moves cast standing (2026-10-20, night item 37)
- The basic attack (the move in the first slot, wild bodies too) costs no mana and waits at most
  `BasicAttackCooldown` (1 s) between uses (`[/Script/PTGameplay.PTMoveUpgradeSettings] bBasicAttackFree`;
  `PTMoveUpgrades::MakeBasicAttack`, asked by `APTCreatureCharacter::GetMoveStats`). A creature with no mana still fights.
- `moves.csv cast_standing` (1 = the creature stands still while using it, `StandingCastHoldSeconds` 0.8 s); every other
  move is used walking (the legs keep the walk). PROVISIONAL first marks: the shaped moves (cone, line, area) and the
  charged ones (8 of 41).
