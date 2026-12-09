# Evolution (M4)

Source: Vol. 2 ch. 12.3. Numbers are PROVISIONAL.

## 1. The rule
- A species' evolutions are data (`species.csv`: `evolves_to`, `evolve_item`, `evolve_min_trainer_level`;
  `UPTSpeciesData::Evolutions`). **By stone and trainer level**; an evolution whose `evolve_item` is 0 needs no item:
  it is by trainer level alone.
- **The player chooses when.** Nothing evolves by itself.
- **Evolving changes `SpeciesId` inside the same `FPTCreatureInstance`** (`PTEvolution::Apply`). The InstanceId, the
  potential, the enhancement, shiny, the nickname, the held item, the origin, the ball, the binding and the move
  upgrades are untouched.
- **The moves grow:** the equipped moves the new species still knows stay in their slots; a move it doesn't know
  leaves; the empty slots take the new species' starting moves in list order. No move is equipped twice.
- Health and Mana keep their fractions of the new maximums (a fainted creature evolves fainted).

Today: Criatura 004 -> Criatura 005 (Fire Stone, trainer level 16), Criatura 005 -> Criatura 006 (Fire Stone, trainer level
30). The levels are the ones the evolved species needs to be used, so a trainer can always use what it just evolved.

## 2. The action
- `Net.Action.Evolve` (`APTPlayerController::ServerEvolve(ItemInstanceId, CreatureInstanceId)`), rate limited, checked
  by `PTEvolution::TryEvolve`:

| Check | If it fails |
|---|---|
| The item is the caller's, with it (bag or backpack); the creature named is in its team | **Invalid** (rejected) |
| The creature's species has an evolution for that item (or for "no item") into a species that exists | "None of your creatures evolves with this." |
| Neither the trainer nor that creature is in combat (`State.InCombat`) | "Not during a fight." |
| The trainer's level is at least the evolution's `evolve_min_trainer_level` | "Your trainer level is too low for this evolution." |

- Every honest "no" consumes nothing. **One unit of the item is consumed only when the creature evolves.**
- **Which creature:** the one named; with none named the server picks the creature that is out if this evolves it,
  else the first of the team it evolves (one the trainer's level already allows before one it doesn't).
- A creature that is out goes back to its ball, evolves, and comes out again as the new species.
- The `Evolved` event is published (`UPTGameplayEventSubsystem`: quests and the Bestiário listen later) and
  `GameplayCue.Creature.Evolve` plays a flash where the creature is (provisional: the release flash of `APTBallFx`).

## 3. In the game
- The bag shows a line "> evolve your creature" under an evolution stone (mouse and touch; the bag's own gamepad
  navigation comes with the HUD). The answer is shown on the HUD ("Criatura 004 evolved into Criatura 005!").
- An evolution by trainer level alone has the action and the rule but no button yet: no species asks for it today.

## 4. Not yet
- The evolution sequence (the book: a short effect and the mesh swap on screen), choosing the creature in the UI,
  evolving a creature that is in the creature depot, branch evolutions with a choice (Criatura 133), trade evolutions.
- Guards: `PT.Gameplay.Evolution.Rules`, `.SameInstance`, `.Data`; battery step 4.6.
