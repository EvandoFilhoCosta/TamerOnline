# Species and zone capabilities (foundation F12)

Source: Vol. 0 ch. 2 (F12), Vol. 2 ch. 4 (the species data) and ch. 14 (mount, surf, fly, where each is forbidden),
Vol. 3 ch. 14 (field obstacles). Built in M4 as **data and one question**; nothing uses it in play yet.

## 1. A capability is a tag
`Capability.Ride`, `.Surf`, `.Fly`, `.Cut`, `.RockSmash`, `.Headbutt`, `.Dig`, `.Teleport`, `.Dive` (native tags,
`PTTags::Capability_*`). The code never names a species: it asks "does this species have this tag".

## 2. The species' side (data)
`species.csv` columns, generated into `UPTSpeciesData`:

| Column | Field | Meaning |
|---|---|---|
| `capabilities` | `Capabilities` (tag container) | names separated by `|`: `Cut|RockSmash|Headbutt` |
| `ride_speed` | `RideSpeed` | the mount's walk speed (cm/s); only with `Ride` |
| `capturable` | `bCapturable` | 0 = a ball never catches it (the book's IsCapturable) |
| `boss_only` | `bBossOnly` | 1 = it only exists as a boss (the book's IsBossOnly) |

Today (PROVISIONAL, the field moves of the originals): Criatura 004 and Criatura 005 `Cut|RockSmash|Headbutt|Dig`;
Criatura 006 `Cut|RockSmash|Headbutt|Fly|Ride` (ride speed 900).
`UPTSpeciesData::CanBeCaught()` (capturable, not boss only, a catch rate above 0) is asked by the capture: a ball is
not thrown at such a body ("... can't be caught.", nothing consumed).

## 3. The zone's side (data)
`APTZoneRulesVolume`: a box placed in a map with an `FPTZoneRules`:
- `Forbidden`: capabilities nobody may use inside (no mount in a dungeon, no fly in a cave, no surf in an event area);
- `RequiresVip`: capabilities that ask VIP inside (the rule exists as data; nobody has VIP yet, and Vol. 4 keeps it off);
- `RequiredToEnter`: capabilities a team must have to be there at all (an island only reached by Surf).

It is only data: it blocks nothing and replicates nothing (the map loads it on the server and on the clients).
`UPTZoneSubsystem::GetRulesAt(Location)` adds up the rules of every zone that contains the point; no zone = no rule.

## 4. The one question
```
With   = PTCapabilities::FindCreatureWith(team records, Capability, trainer level, FindSpecies)
Rules  = UPTZoneSubsystem::GetRulesAt(where the trainer stands)
Answer = PTCapabilities::Check(Capability, With != null, Rules, has VIP)
```
- Any creature of the team counts (fainted too: a field capability is the party's, like the HMs), but not one the
  trainer's level can't use yet.
- Answers: `Allowed`, `ForbiddenHere` (said first, whoever asks), `NoCreature`, `NeedsVip`, `UnknownCapability`.
- `PTCapabilities::MissingToEnter(Rules, team capabilities)` for a place that requires some.
- The server asks it before any movement mode or obstacle (rule 1); clients may ask it too to grey out a button.

## 5. What is not built (on purpose)
- Riding, flying and Surf are built (below); Dive, Dig and Teleport are not.
- **No field obstacle:** Cut trees, cracked rocks and Headbutt trees are M10 (Vol. 3 ch. 14).
- **No zone in a map yet**, no VIP, no story licence for Surf.
- Staff: `PTCheckCapability <Name>` answers the question for your team where you stand (to the log).

Guards: `PT.Gameplay.World.Capabilities`, `PT.Gameplay.World.ZoneRules`.

## Field obstacles (2026-10-20, night item 30)
`APTFieldObstacle` (`World/PTFieldObstacle.h`): a small tree that needs `Capability.Cut`, a cracked rock that needs
`Capability.RockSmash`. Interact asks the one capability question on the server (`FindCreatureWith` + `GetRulesAt` +
`Check`); cleared, it goes for everyone (replicated, always relevant: few, and they change the way) and comes back after
`FieldObstacleReturnSeconds` (120 s, PROVISIONAL). Without the capability the player reads "Obstacle.Needs.<Capability>".
L_World01 has one of each (Aurora's plaza, Route 1). Headbutt (a shaken tree that gives an encounter) is not built yet.

## Surf (2026-10-20, night item 1)
- Deep water is an `APTWaterVolume` (a water physics volume; `World/PTSurf.h`) whose top is the water's surface. The
  CharacterMovementComponent swims once the body's middle goes under the top, so the shallows (L_World01's shores go
  down 1.5 m) are walked and only deep water asks for Surf. `world01_build.py` puts one under each water surface;
  L_Dev has a pool for the battery (`Tools/unreal/m10_dev_field_pieces.py`).
- `UPTSurfComponent` on the trainer, server only, on the movement mode event (no tick): swimming asks the one question
  (`FindCreatureWith(Capability.Surf)` + `GetRulesAt` + `Check`). With it (`PTSurf::Decide`) the trainer surfs at
  `SurfSpeed` and the walking partner goes back to its ball; without it the trainer is put back at the last dry place
  (written every `DryCheckSeconds`) and told `EPTPartnerNotice::NeedSurf` (never a `Reject`: an honest request).
- Numbers: `[/Script/PTGameplay.PTSurfSettings]` (PROVISIONAL). Not built yet: the trainer drawn riding the creature
  on the water (today the trainer swims; a look for the aesthetics pass).
- Guards: `PT.Gameplay.World.Surf`, battery `Surf` (4.15).

## Riding and flying (2026-10-20, night item 2)
- `Net.Action.Mount` (`APTPlayerController::ServerMount`) toggles. Input: Interact with nothing to use (E, D-pad
  Left, the touch Interact button), as `controles.md` planned; never the right mouse button (a stray click).
- `UPTMountComponent` on the trainer (`World/PTMount.h`): the one question with `Capability.Ride` (a creature of the
  team at the trainer's level, then the zone). The rider's `ride_speed` (species.csv) becomes the walk speed (the
  speed scale is set on the server and the owner from the replicated state, so movement stays predicted). If that
  species also has `Capability.Fly` and the zone allows Fly, the trainer flies (`MOVE_Flying`) at `FlyHeight` over
  the ground or a water surface (never into deep water), at `ride_speed x FlySpeedFactor`. The owner holds the
  height as movement input (`PTMount::Lift`); the server lands one higher than `FlyHeight + FlyHeightTolerance`.
- The walking partner goes back to its ball. A fight, a faint, letting a creature out, or deep water (Surf decides)
  end the ride. Every answer is a notice (`NeedRide`, `RideForbidden`, `RideBusy`, `Riding`, `Flying`,
  `OnFoot`), never a `Reject`.
- Numbers: `[/Script/PTGameplay.PTMountSettings]` (PROVISIONAL). Not built yet: the trainer drawn on the creature
  (today it walks or floats; a look for the aesthetics pass).
- Guards: `PT.Gameplay.World.Mount`, battery `Mount` (4.18).

## Field encounters: fishing and headbutt (2026-10-20, night items 3 and 4)
- One helper, `PTEncounter::Spawn` (`Spawning/PTEncounter.h`): a wild creature out of a spawn table (species and
  shiny through `UPTRandomSubsystem`, logged), the zones' body class loaded asynchronously. What comes out is data:
  `Fishing_Calm` and `Headbutt_Route` in `spawn_tables.csv` / `spawn_entries.csv`.
- **Fishing** (`APTFishingSpot`, `World/PTFishing.h`): needs the rod (item 41 Old Rod, sold at the Mart). Interact
  casts; the bite comes after a wait rolled on the server (`BiteMinMs`..`BiteMaxMs`); the same button inside
  `ReactSeconds` (+ `LatencyGraceSeconds`) brings the creature out on the shore (`LandOffset`); too early or too
  late and it gets away. One player per spot. The float shows the line to everyone near (replicated state, always
  relevant). Every step is a notice. Numbers: `[/Script/PTGameplay.PTFishingSettings]` (PROVISIONAL).
- **Headbutt** (`APTHeadbuttTree`, `World/PTHeadbutt.h`): the one question with `Capability.Headbutt`; the tree
  shakes for everyone; by `EncounterChance` a creature falls beside it; then it rests `RestSeconds`.
  `[/Script/PTGameplay.PTHeadbuttSettings]` (PROVISIONAL).
- Placed by script: L_Dev (`m10_dev_field_pieces.py`: a spot at the pool, a tree), L_World01 (`world01_build.py`:
  3 spots, 4 trees on Route 1). Props: `Tools/blender/fishing_props.py` -> `fishing_assets.py`.
- Not built yet: the rod drawn in the trainer's hand and a cast animation (the aesthetics pass).
- Guards: `PT.Gameplay.World.Fishing`, battery `Fishing` (4.19) and `Headbutt` (4.20).
