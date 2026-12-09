# Trainers on the map (design, 2026-10-12)

> Decided by the user on 2026-10-12. Steps 1 to 3 of §5 are built (see §6); the trainers of the map come with the map. It replaces "the short fight with the rival" of the
> quest list: the rival becomes one of these trainers.

## 1. What it is
NPC trainers stand along the routes and in special places. Each has a **level** and a **team of creatures** that fits
it: a level 10 trainer has basic creatures, a level 20 one is stronger, and so on up to very strong ones (level 100
and beyond). The player's creature fights the NPC's creatures, one after the other.

## 2. Rules (the user's)
- **Once per character.** A trainer that was beaten never fights that character again (a once-per-character record,
  like a chest: `trainer.<Map>.<Actor>`).
- **The reward is experience**, more of it the stronger the trainer.
- **Some also give items or another bonus.** Which items is decided later, so each trainer can feel different.
- A trainer never attacks: its creatures do (the game's rule for every trainer).

## 3. How it fits what exists (proposal)
| Piece | What it uses |
|---|---|
| Who they are | Data: a row per trainer (id, name key, level, team of species with their moves, reward experience, reward items, the NPC look key). A CSV like the other data, never code |
| How they look | An NPC of the appearance catalog (`NpcLooks`) |
| Starting the fight | A conversation answer (`Net.Action.DialogueAction`), checked on the server: in reach, has a creature able to fight, not beaten before |
| The fight | The NPC's creatures are spawned as hostile creatures owned by the encounter, one at a time, at the trainer's level layer; the ordinary combat rules apply (ADR-006). No loot from them, no capture |
| Winning | All of them fainted: the record is written, experience through `AddTrainerXp`, items through `GrantItem` (mail when the bag is full) |
| Losing | The player's team fainted: the trainer's creatures leave, nothing is recorded, the player may try again |
| Walking away | Leaving the area ends the fight as a loss |

## 4. Open questions (suggestion in use)
| Question | Suggestion |
|---|---|
| Can the player swap creature during the fight? | Yes, with the normal swap cooldown |
| Do several players fight the same trainer at once? | Each character has its own encounter; other players see it but can't hit those creatures |
| Do the trainer's creatures give kill experience too? | No: only the trainer's reward, so the number is easy to balance |
| How much experience? | A column of the data; first values from `balanceamento.md` once the curve is settled |

## 5. Order of work
1. The data and its import, with one test trainer in `L_Dev`.
2. The server rule (start, one creature after the other, win, lose, the record), with unit tests and a two-bot step.
3. The conversation and the reward notice.
4. The rival as the first real one; the others come with the map.

## 6. What is built (2026-10-12)
- **The data** is a line of `[/Script/PTGameplay.PTTrainerSettings]` in `DefaultGame.ini` (like quests and shops, so no
  asset has to be generated): `Id`, `NameKey` (PTWorld), `Level`, `Team` (species ids, in order),
  `bLeadsWithRivalCreature`, `RewardXp`, `RewardItemId`, `RewardItemCount`. Two exist: `Rival` and `Test`.
  `PT.Gameplay.Trainers.Rules` checks the list.
- **Which NPC is a trainer:** an `APTNpcActor` whose `TrainerId`, or else its `DialogueId`, is a trainer's `Id`. The
  rival of the lab is one without a change to the map; its conversation got the answer "Let us fight!" (action `Battle`).
  An NPC with no conversation starts the fight when used.
- **The rule** is `PTTrainerBattle::` (pure) and `UPTTrainerBattleSubsystem` (server). The win is the record
  `trainer.<Id>` on the character (saved with the others), so the key does not depend on the map.
- **The trainer's creatures** are bodies of the variant `EPTCreatureVariant::TrainerTeam`: only the challenger's side
  can hurt them or be hurt by them (`UPTHostility`, `bDuelOnly`), they are as strong as a partner of a trainer of the
  trainer's level (the same level layer), they fight inside a town too, they are never caught, leave no loot and no
  kill experience, and the body leaves after `BodySeconds`.
- **Losing:** the trainer fainted, no creature left able to fight, or `LeashDistance` from the NPC. Nothing is
  recorded. (A faint costs what every faint costs.)
- **What the player sees:** a side notice (began, won with the experience, lost, already fought, needs a creature).
- **Staff:** `PTTrainerFight <Id>` starts the fight where you stand; `PTTrainerFight <Id> 1` forgets the win first;
  `PTTrainerFight <Id> 2` knocks out the trainer's creature that is out.

- **The first roster (2026-10-12, provisional):** nine trainers of `treinadores-proposta.md` stand in `L_Starter`: Lia and
  Pax in the village, Ben, Milo, June and Theo along the route, Nina by the lake, Iris and Bran in the forest (levels 1
  to 15). Each has a conversation named like its trainer id (so the NPC needs no other property), a line before the
  fight and the answer "Let us fight!". Their looks reuse the village's NPC looks for now.

Still open: the numbers (level and reward of each one, from `balanceamento-proposta.md`), the items some give, the
trainers placed along the route (with the map), a battery step with two bots, and what the NPC says before and after
(a line of its conversation for "already fought").

## The fight is between the creatures (2026-10-13, ADR-033)
A trainer's creature never hits a trainer, covered or not (`UPTHostility::CanDamageInfo`). The challenger wins by defeating every creature of the trainer and loses when it has no creature able to fight (`PTTrainerBattle::HasLost`).
