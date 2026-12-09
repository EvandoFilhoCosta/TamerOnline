# Dungeons (design and what is built, 2026-10-12)

> Asked for by the user on 2026-10-12: "we talk to an NPC and go to the dungeon's map, and there we control the
> creature without the trainer". This file is the design and the state of the work. It takes the place of idea 9 of
> `ideias-backlog.md` ("play as the creature").

## 1. What it is
A dungeon is a closed place the player enters by talking to its keeper (an NPC). Inside, **the player is its
creature**: the trainer is not there, the movement keys / stick / touch joystick walk the creature itself, and the six
moves are the creature's as always. Rooms bring waves of creatures; the last one is a boss; clearing it pays a prize.
A dungeon may be done again.

## 2. Rules
| Rule | How |
|---|---|
| Going in | The keeper's conversation answer `Dungeon` (`Net.Action.DialogueAction`), checked on the server: the dungeon exists, a creature of the team can fight, the character is not already in a run or a trainer fight |
| Inside | **Direct control**: the trainer is hidden in the creature (not drawn, hit by nothing, goes where it goes); the first able creature comes out by itself if none is out |
| The creature faints | The next able one of the team comes out and the player is it. Swapping by hand works as outside (the party bar) |
| Waves | One after the other, each a group of creatures in a ring around the middle of the room; they are **encounter creatures** (`EPTCreatureVariant::TrainerTeam`): only this character's side fights them, no loot, no capture, no kill experience, as strong as the dungeon's `Level` |
| Winning | The last wave beaten: experience (`AddTrainerXp`) and an item (`GrantItem`, the mail when the bag is full); the trainer is itself again |
| Losing | Nobody left able to fight, or going `LeashDistance` away from the room: nothing is paid, the creatures leave, the player may try again after healing |
| Leaving | For now only by losing or winning (staff: `PTDungeon <Id> 1`); a "leave" answer of the keeper comes with the room |

## 2b. The entrance (the owner's answer of 2026-10-13)
Dungeons have **entrances in the world**: an NPC or a portal, by region. Using one opens a window to **choose the
difficulty** (Easy, Medium, Hard, Extreme: the four tiers of `progressao.md` §7), and the player is **taken to the
dungeon**. The point of a dungeon is the **special materials that strengthen creatures and unlock their evolutions**.

Built: the keeper's answer makes the server offer the difficulties (`ClientOfferDungeon`, the game's own choice box);
the choice is `Net.Action.EnterDungeon` (checked: at that keeper, a difficulty it has); the trainer is teleported to
the room (its creature goes back to the ball and comes out inside), and when the run ends it stands again where it
went in. Each difficulty is a `Tiers` entry of the dungeon (name, level, reward). Not built: a portal as an entrance,
a room far from the entrance (today it is the clearing ahead of the keeper), and the materials themselves (the
rewards are stand-ins: potions and balls).

## 3. Data
A line of `[/Script/PTGameplay.PTDungeonSettings]` in `DefaultGame.ini` (ids stable forever): `Id`, `NameKey` (PTWorld),
`Level`, `Waves=((Species=(..)),(..))`, `RewardXp`, `RewardItemId`, `RewardItemCount`; and for every dungeon
`SpawnRadius`, `NextWaveDelay`, `LeashDistance`, `CheckSeconds`. One exists: `Test` (three waves, the last a single
Criatura 017). `PT.Gameplay.Dungeons.Rules` checks the list.

## 4. What is built
- **Direct control** (`APTPlayerController::SetDirectControl`): `APTTrainerCharacter::Ridden` (replicated; each machine
  hides and attaches its copy of the trainer), `APTPartnerAIController::SetLed` / `SetLeadInput` (a direct `MoveTo` a
  step ahead, refreshed; the follow is off), `Net.Action.DirectMove` (the client tells its direction when it starts,
  stops or turns and every `LeadRepeatSeconds`; the server stops a creature whose direction is older than
  `LeadInputTimeout`). The same Move input on the three devices. Numbers in `UPTCreatureSettings` ("Direct control").
- **Prediction (2026-10-21, ADR-036 decision 1):** while steering, the player's controller **possesses** the creature
  (`SetDirectControl` on the server), so its `CharacterMovementComponent` predicts the input on the client like a
  player's body; the trainer stays the PlayerState's pawn for identity and GAS (`GetTrainerBody`), the partner's AI
  controller keeps the commands and the auto attack without moving it (`SetPlayerControlledBody`) and possesses it
  again when direct control ends (dungeon end, faint, recall, disconnect). `Net.Action.DirectMove` stays only as a
  fallback. `PT.Gameplay.DirectControl.Possession` and the battery's Party step check it.
- **It survives a swap and a faint**: the wish for direct control stays, so the next creature released is steered.
- **Click-to-move** steers the creature along the clicked path (`SteerDirection`).
- **The dodge**: while steering, the Stay input (G, LT + RT, the touch "Stay" button) is a dash where the player points
  (`Net.Action.Dodge`, `APTPartnerAIController::Dodge`; `DodgeSpeed`, `DodgeLift`, `DodgeCooldown`). No frames of
  invulnerability and no mark of the recharge on the HUD yet.
- **The run** (`PTDungeon::`, `UPTDungeonSubsystem`): waves, the next creature of the team, win, loss, the reward, the
  side notices ("Wave 2 of 3", "The last wave!", "Cleared! +150 experience and a prize.").
- **The keeper**: an `APTNpcActor` with a `DungeonId` (and `DungeonRoom`, where the room is from it). **One stands in
  `L_Starter`**, at the west edge of the forest (`Npc_Starter_DungeonKeeper`, conversation `DungeonKeeper`): its answer
  "Send my creature in" starts the Test dungeon in the clearing ahead of it. No walls yet: the room is open forest.
- **Staff**: `PTDirectControl 1 / 0`; `PTDungeon <Id>` (a run where you stand), `PTDungeon <Id> 1` (leave),
  `PTDungeon <Id> 2` (the wave that is out faints).

## 5. What is not built yet (the list of the README, group H)
| # | What | Why it waits |
|---|---|---|
| H3 | **Its own map.** Today a dungeon's room is a spot of the map the player is in. A map per dungeon needs one server process per map and the travel between them (the M10 server work); until then a dungeon is a closed area of the same map, reached through a portal | server |
| H4 | **A dungeon room in a map** (walls, a door that closes, the keeper outside, the prize chest inside) and its keeper's conversation | the map comes last |
| H5 | **Prediction.** The steered creature moves on the server only, so the input is felt one trip of the network late (fine at home, soft at 150 ms). The fix is the creature as the player's own predicted pawn while steered | a bigger change of the movement |
| H7 | **Groups of up to four** in the same run, the difficulty by number of players, the prize for each | the party (social) |
| H9 | Dungeons by **element and tier** dropping the growth items (`progressao.md` §7), the daily limit, the dungeon chest "once per run" (`interacao.md`) | the growth system |
| H10 | The dungeon's HUD (11.2 of the canvas) and the entry screen (11.1) | those screens are "to review" |
| H11 | A battery step with two bots (the second can't hit the first's wave) | the battery |

## 6. Open questions (suggestion in use)
| Question | Suggestion |
|---|---|
| Does a lost run cost anything? | No (only the fainted creatures have to be healed) |
| Can a run be repeated at once? | Yes; a daily limit comes with the growth items |
| Do the creatures inside give kill experience or loot? | No: only the prize at the end, so each dungeon has one number to balance |
| Is direct control only for dungeons? | For now yes (and the staff command); a zone rule could turn it on in other places later |

## Cubes and energy (2026-10-13, ADR-033; both built; six test dungeons, one per element, share the forest keeper)
Each difficulty drops the cube of its tier and of the dungeon's element (Easy: Basic, Medium: Medium, Hard: Ultra, Extreme: Mega), balls, things to sell and a small chance of an evolution stone (0.5 %, 1 %, 2 %, 4 %). A run costs 10, 15, 20 or 25 of the character's 100 energy (1 back every 12 minutes), charged only when the run is won. The tables: `docs/decisions/ADR-033-answers-of-2026-10-13-second.md`.

## A party's run (2026-10-19, the owner's answer)
- **Without a party** a player goes in alone, at the difficulty chosen.
- **In a party**, the one who asks takes in **every member in the same region** (the same route or town,
  `UPTSocialSubsystem::RegionAt`) who can go: an able creature, not in another run or fight, and the energy for the
  difficulty. A member who can't is told why (no creature, not enough energy) and stays out; a member somewhere else
  is not taken.
- Inside, each member steers its own creature; the dungeon's creatures fight all of them
  (`APTCreatureCharacter::SetDuelAllies`, `FPTHostilityInfo::DuelAllies`) and nobody outside the run.
- **Each one pays its own energy at the win** and gets its own prize. A member whose creatures all faint (or who walks
  away) goes out alone; when the leader goes out, the next member leads the run; the last one out ends it.
- Not built (provisional): a confirmation from each member before going in; a member asked from another region.

## The dungeon area in L_World01 (2026-10-20, night item 5)
- On the island west of Verdélia (`world01_build.py`, local map): the keeper (`Npc_World01_DungeonKeeper`, dungeon
  `Test`) at the mouth, a 6 m path walled by the pack's boulders (87 pieces), three stages at `RoomSpacing` along it
  (one wave each), with recesses for the spawn ring, and a closed rear end. The stages sit level (within 150 cm); the
  walkway climbs from the mouth (a ramp). Reachable from the mouth (checked by the script).
- Not yet: the keeper stands in the path (walking in stops at it; a run teleports the player in); a door that closes;
  the prize chest inside.
