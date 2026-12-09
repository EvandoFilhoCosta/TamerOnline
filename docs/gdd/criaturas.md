# Creatures: data and records (criaturas)

Vol. 2 ch. 4 and foundation **F5**. Decision: **ADR-012**. Attribute layers: ADR-005. Sets per body: ADR-011.
Combat: `combate.md`. Team rules: `equipe.md`.

## 1. Three kinds of data
| Data | What it is | Where |
|---|---|---|
| **Species** (`UPTSpeciesData`) | What a creature is: types, body kind, base stats, trainer level needed, evolutions, moves | `DA_PT_Species_<Key>` in `/Game/TamerOnline/Data/Creatures/Species` |
| **Move** (`UPTMoveData`) | What a creature can do: type, category, shape, power, MP cost, cooldown, range, animation slot | `DA_PT_Move_<Key>` in `.../Moves` |
| **Archetype** (`UPTCreatureArchetype`) | A body kind shared by similar species: the animation slots and the idle breaks | `DA_PT_Archetype_<Key>` in `.../Archetypes` |
| **Record** (`FPTCreatureInstance`, F5) | The creature that belongs to someone | in the team (`UPTCreatureTeamComponent`), later in the backend (M5) |

**The code never names a species** (rule 4): it reads these assets by id.

## 2. Ids (ADR-012)
- **Species id = the national dex number** (Criatura 004 = 4). Forms are a separate `FormId` (0 = normal).
- **Move ids** start at 1. A retired move stays in `moves.csv` with `retired=1`, so its id is never reused.
- Records store only ids: species, form, skin, moves and items.

## 3. Editing the data
1. Edit the spreadsheets in `Tools/unreal/data/`:
   - `species.csv`: one row per species (ids, key, types, archetype, trainer level, base stats, evolution; the temperament column left with ADR-019);
   - `species_moves.csv`: which moves a species learns, the trainer level each needs, and the starting ones;
   - `moves.csv`: one row per move.
2. Add the names to `Content/Localization/StringTables/PTCreatures.csv` (`Species.<Key>`, `Move.<Key>`). Keys are
   letters, digits and `_`.
3. Run `Tools/unreal/m2s2_creature_data.py`, in the editor (`py "..."`) or headless with the editor closed (the
   command is in the script). It creates or updates the assets and never touches visuals.
4. Run `PT.Editor.Data.CreatureCsv` and `PT.Editor.Content.CreatureData` (or Tools > Validate Data).

The numbers are **placeholders** until balancing.

## 4. The record (F5)
| Group | Fields |
|---|---|
| Identity | InstanceId (a server GUID, unique forever), SpeciesId, FormId, SkinId, Nickname |
| State | CurrentHP, CurrentMP (written back on recall, M2 S5), bShiny, Gender (Genderless/Male/Female; reserved 2026-10-02, no system yet) |
| Quality | Potential[6] (Regular/Good/Great/Perfect for HP, Attack, Defense, SpAttack, SpDefense, Speed), Enhancement[5] (HP, Attack, Defense, Evasion, Accuracy) |
| Moves | EquippedMoves[6] (what Skills 1–6 command), TaughtMoves (TM, reserved), MoveProgress (skill points, reserved) |
| Items | HeldItemId, MegaStoneId (M3) |
| Origin | Origin (Capture, Egg, Gift, Event, Starter, Debug), OriginalTrainerId (M5), CaughtAt (server UTC), BallType |
| Binding | Free, Character, Account |

There is **no level and no XP**: a creature's power is species base × trainer level (partner, M2 S5) × potential ×
enhancement (F6).

## 5. Attributes, in F6 order (ADR-005)
1. **Species base:** `FPTSpeciesBaseStats`, written as base values.
2. **Trainer level:** the partner's layer (M2 S5).
3. **Potential:** `UPTGE_Layer_Potential`, a multiplier per tier.
4. **Enhancement:** `UPTGE_Layer_Enhancement`, +X% per level up to a cap.

The species also grants its `Type.*` tags, replicated, so the same-type bonus and the type chart work. The numbers are
in `DefaultGame.ini [/Script/PTGameplay.PTCreatureSettings]`.

A creature asks the catalog for its species at BeginPlay. The species loads asynchronously, and the attributes are built
when it arrives. A wild creature has Regular potential and no enhancement; a released one uses its record (M2 S5).

## 6. The team
- `UPTCreatureTeamComponent` on the PlayerState holds up to `MaxTeamSize` (6) records.
- It replicates to **the owner only**; the server is the only writer.
- The active creature, swaps and the party wheel are in `equipe.md` (M2 S5, M4).

## 6a. Moves grow with evolution (2026-10-02, Vol. 2 ch. 12.4; provisional numbers)
Each stage keeps the earlier moves and adds stronger ones. Only damaging moves for now: Growl and Smokescreen (status
moves) wait for the status system (M4).

| Species | Moves, in slot order (trainer level needed) |
|---|---|
| Criatura 004 | Scratch (1), Ember (1) |
| Criatura 005 | Dragon Rage (25), Fire Fang (20), Ember (1), Scratch (1) |
| Criatura 006 | Flamethrower (45), Wing Attack (40), Dragon Rage (25), Fire Fang (20), Ember (1), Scratch (1) |

- The strongest come first: the wild brain uses the first ready move (`combate.md` §10).
- The trainer levels follow the book; the lock (a move above the trainer's level) comes in M4. Until then every
  starting move is equipped.
- Flamethrower is a projectile for now; it becomes a cone with the Cone template (M4).
- The numbers (`moves.csv`) are calibrated to the fight time targets (`combate.md` §10).

## 7. Staff commands (`rede.md` §6)
| Command | Effect |
|---|---|
| `PTGiveCreature <SpeciesId> [Tier 0-3]` | adds a record (Origin Debug, starting moves, full HP/MP, the same potential tier on every stat) |
| `PTListTeam` | lists your team in the log (client only; you see only your own) |

## 8. Archetypes and animation
- The slots: Idle, BattleIdle, Walk, Run, PhysicalMove, SpecialMove, Hit, Faint, FaintLoop and Happy.
- **Idle breaks** are a separate list: variations played now and then while standing, picked locally on each client
  (`ideias-backlog.md` #6).
- **Every clip plays in place** (root motion off), checked by `IsDataValid`.
- In the repository the archetypes are **empty**: placeholder clips are local only (M2 S3), and our own rigs come later.

## 9. Local placeholder visuals (M2 S3)
- On a machine that ran `Tools/unreal/m2s3_import_placeholders.py`, `/Game/_LocalPlaceholder/DA_PT_LocalCreatureVisuals`
  (`UPTLocalCreatureVisuals`) maps a species id → mesh, materials and scale, and an archetype asset name → generated
  clips and idle breaks.
- Lookup order for a species' visual (`UPTLocalCreatureVisuals::ResolveVisual`): the local placeholder, then the
  species' `Visual`, then the Blueprint's gray dummy. The local asset is loaded asynchronously by path
  (`UPTCreatureDataSubsystem::RequestLocalVisuals`), outside Shipping only. Missing = null, no error.
- Nothing committed references it (`PT.Editor.Content.PlaceholderIsolation`); the folder is git-ignored and never cooked.
  Recipe and numbers: `docs/pipeline/criatura-placeholder.md`. Rules: `docs/pipeline/external-art.md`.

## 10. The body on screen (M2 S4)
- **Clients only.** `UPTCreatureVisualComponent` on every creature shows its species' visual (§9 lookup order), loaded
  asynchronously; the dedicated server never loads a mesh, material or clip (`PTCreatureVisuals::ShouldLoadVisuals`).
  `SpeciesId` replicates so clients know what to show.
- **Applying a visual:** the mesh's feet go on the capsule's bottom, `Scale` around the feet, `YawOffset` turns the
  model to face +X (the placeholders face +Y: -90). The capsule never changes. The vitals bar moves just above the body.
- **The name over the head** (2026-10-02, the user's block 4): the vitals bar shows the body's name above the bars.
  - Creatures: the species name from the `PTCreatures` String Table; a Leader adds the `Variant.Leader.Name` format,
    `{0} (Leader)` in the source language ("(Líder)" with the pt-BR translation, M6). The player's nickname
    (`FPTCreatureInstance::Nickname`) comes later: records are owner-only, so a public nickname needs its own field.
  - Trainers: the player's name (account data, shown as is).
  - Cheap on a phone: no tick. Each body checks its distance to the local player's body on a timer
    (`UPTRenderingSettings::NameplateCheckInterval`, 0.5 s, spread at random) and hides the name beyond
    `NameplateMaxDistance` (2000 cm).
- **Material `M_PT_Creature`** (`/Game/TamerOnline/Materials/Creatures`, made by `Tools/unreal/m2s4_creature_assets.py`):
  `BaseColor`, `Normal`, `Emissive` textures; `EmissiveStrength`, `EmissiveFromBaseColor` (the base color glows),
  `VitalityEmissive` (the glow follows HP). One shared instance per material slot; no dynamic instances (ADR-007).
- **Custom Primitive Data** on the creature mesh:

  | Index | Name | Written by | Value |
  |---|---|---|---|
  | 0 | Vitality | `UPTCreatureVisualComponent` | HP fraction 0..1; `FaintVitality` (0.05) while fainted |

  The code only writes the number; the material instance decides what dims (a tail flame: `VitalityEmissive = 1`).
  The book's Niagara `NS_Body_TailFlame` on a tail socket (Vol. 2 ch. 3.2) comes with the VFX library (S6) or our
  first own model; the placeholders already have the flame as a mesh part.
- **Animation without an Animation Blueprint:** `UPTCreatureAnimInstance` picks the archetype clip by state
  (`PTCreatureAnim::PickSlot`: faint > hit > run > walk > battle idle > idle), cross-fades between clips
  (`AnimCrossfadeSeconds`) in its own proxy, plays Faint once then holds FaintLoop, and plays an idle break now and then
  while idle (picked locally, never replicated). Numbers in `UPTCreatureSettings` (Presentation).

## 11. Wild creatures: spawn zones, faint, respawn (M2 S4, ADR-013)
- **`UPTSpawnTable`** (data, Vol. 2 ch. 8.1): `Entries` (`SpeciesId`, `Weight`, `MinAlive`, `LeaderChance`),
  `MaxAlive`, `MaxLeaders`, `RespawnDelay`. Each spawn rolls a Leader with the entry's chance while the zone has fewer
  than `MaxLeaders` (ADR-019).
  No level range (creatures have no level). S7 added `WakeDistance` and `SleepDelay`; variant chances come later.
- **`APTSpawnZone`** (placed in a map, server only): keeps its table's creatures alive within `Radius`, on the navmesh.
  Every entry's `MinAlive` is filled first (the most missing first), then the rest is rolled by weight up to `MaxAlive`.
  The rolls use a seed logged at start (`spawn zone seed`). A fainted creature is replaced `RespawnDelay` s later.
- **The faint** (wild): at 0 HP the game mode adds `State.Dead`; clients play Faint → FaintLoop and the HP glow dims.
  The body is removed after `FaintDespawnDelay`. Creatures spawned by `PTSpawnCreature` have no zone, so they don't come
  back. A partner's faint is S5.
- **Zones that sleep (M2 S7):** with no player within `WakeDistance` for `SleepDelay` s, the zone removes its creatures;
  it refills when a player comes back.
- A selected creature turns toward its selector (cosmetic, it never provokes).
- **Test biomes (2026-10-02, the user's block 8; placeholders):** a strip east of the dev floor (x 2000..3800) in three
  tiles, rock (south), fire (middle) and ice (north), dressed with engine shapes in `M_PT_Prop` instances (boulders;
  basalt and glowing lava pools; ice blocks and cyan crystals; `M_PT_Prop` gained `EmissiveColor` × `EmissiveStrength`).
  One zone each at x 3100 with its own table (`DA_PT_Spawn_Biome_Rock/Fire/Ice`): the three species weighted per
  biome, Leader chance 0–15 %, at most 3 alive, waking within 2000 cm. Placed by `Tools/unreal/m2b8_biomes.py`, which
  also builds the navmesh synchronously (`UPTEditorLevelLibrary::BuildNavigationNow`; the console command is async and
  never finishes headless) and has a `PT_M2B8_VERIFY=1` check that the saved navmesh reaches every zone.
- **The dev test area in L_Dev:** `SpawnZone_DevTestArea` at (1500, -1500), radius 450, with `DA_PT_Spawn_DevTestArea`:
  3 Charizards (6), 1 Criatura 004 (4), 1 Criatura 005 (5), respawn 8 s. Placed by `Tools/unreal/m2s4_creature_assets.py`.
  The data holds species ids only; on a PC without the local placeholders they have no visual (the capsule only).

## 11b. Variants by kill count: the mini-boss and the Shadow captain (M4, Vol. 2 ch. 9; 2026-10-08)
- **Mini-boss** (`EPTCreatureVariant::MiniBoss`): after `UPTSpawnTable::MiniBossKills` defeats **of one species** in a
  zone, the next creature of that species the zone makes is its mini-boss. **Shadow captain** (`CaptainShadow`): after
  `CaptainShadowKills` defeats **of any species** in the zone. 0 turns either off. One of each alive per zone; the
  count starts again when it is born; neither counts toward the counts. The rule is pure (`PTSpawn::PickCountVariant`)
  and comes before the Leader's chance; the zone counts in its own `Defeated` handler (the event bus, F11).
- Both are **Aggressive**, never capturable (`PTCreatureVariants::IsCapturable`), use the drop sheet's bonus rows
  (`HasBonusDrops`), and get the Variant layer: mini-boss health x3, offense x1.5, drawn x1.35; Shadow captain health
  x4, offense x1.75, drawn x1.25 (`UPTCreatureSettings`, PROVISIONAL). Names: "{0} (Mini-boss)", "Shadow Captain {0}".
- The dev zone has low counts on purpose (3 and 6) so they can be seen by hand; `PTSpawnCreature <species> 1 2` makes a
  mini-boss and `... 1 3` a Shadow captain at once.
- Not yet: the Shadow's dark look and smoke (art), the mini-boss's extra move and own drop table, the count **per
  world** (it is per zone), the announcement, boss cards. The Gigante is M9 (ADR-025).

## 11a. The wild brain (M2 S7, Vol. 2 ch. 8.2, ADR-017)
- **Server only:** `APTWildAIController` runs `ST_PT_Wild` (built in C++, `Tools/unreal/m2s7_wild_assets.py`):
  **Idle → Fight → Return → Idle**. Plan B (`bWildUsesStateTree` off or the tree missing): a timer runs the same steps.
- **Temperament comes from the variant** (ADR-019, 2026-10-02; it replaced the species temperament):
  - a **normal** wild creature is **Passive**: it fights only when attacked;
  - a **Leader** is **Aggressive**: it attacks whoever comes within `AggroRadius` (1000).
- **The Leader** (`EPTCreatureVariant::Leader`, tag `Variant.Leader`): the Variant layer multiplies MaxHealth ×1.5 and
  Attack/SpAttack ×1.25; it is drawn ×1.2; "(Líder)" after its name. Numbers provisional in `UPTCreatureSettings`.
- **Only an attack provokes** (ADR-013): the attacker of a `Damaged` event becomes its target. Selecting, world damage
  and misses never provoke.
- **Target:** `UPTHostility::CanTarget` only; the partner before the trainer (a covered trainer is never a target),
  then the nearest; a height difference above `MaxTargetHeightDelta` (250) means it isn't there.
- **Fight:** the first species move that is ready, affordable and in range (the same abilities as a partner's,
  ADR-016); otherwise it walks toward the target.
- **Leash:** farther than `LeashRadius` (1500) from home, or `LeashSeconds` (12) without using a move: it walks home
  and heals to full there.
- **Thinking pace:** every `WildThinkInterval` (0.25 s), never every frame.
- **Never 100% still** (the user's night block 2, 2026-10-02): with no target, a wild creature strolls to a random
  reachable point within `WanderRadius` (400 cm) of home at `WanderSpeedScale` (0.4) of its speed (the walk clip),
  then pauses `WanderPauseMin`–`WanderPauseMax` (2–6 s), during which the clients' idle actions play (sit, look
  around, wag...). A Leader strolls too and still attacks whoever comes within `AggroRadius`. After a return home it
  rests one full pause first. `APTCharacterBase::SetMoveSpeedScale` (server, AI bodies only) slows the stroll.
- All these numbers are provisional, in `UPTCreatureSettings` (`DefaultGame.ini`).
- **Staff:** `PTSpawnCreature <Species> [Count] [Leader]`; `Leader` = 1 spawns Leaders (normal ones are passive).
- **Animation cost:** creature meshes use Update Rate Optimization and only tick the pose when rendered.

## 12. The partner (M2 S5, Vol. 2 ch. 6, ADR-015)
- **Release and recall:** `IA_TogglePartner` (Space, D-pad Up, the touch "Partner" button) → `Net.Action.TogglePartner`.
  - With a partner out, it is recalled: Health and Mana are written back into its record, then the body is removed.
  - Otherwise the **lead conscious record** (team order, HP above 0) is released beside the trainer.
  - The server checks a living trainer, no partner already out, and trainer level ≥ the species' `MinTrainerLevel`
    (`PTPartner::CheckRelease`). A refusal is Rejected with the reason.
- **The body:** the same creature Blueprint, made a partner before it spawns (`SetPartnerOf`).
  - Its owner is the trainer's controller (Mixed replication, ADR-004). `bIsPartner` replicates once, so nobody else
    can target it.
  - Its numbers come from its record (`InitFromRecord`), with the **partner trainer-level layer** on top
    (`UPTGE_Layer_PartnerTrainerLevel`: the `TrainerLevelCurve` rows on MaxHealth, MaxMana, Attack, SpAttack, Defense,
    SpDefense, Evasion and MoveSpeed). The layer is reapplied when the trainer's level changes.
- **Covered trainer:** `APTPlayerState::HasActiveCreature` is true while the partner is out and conscious
  (`combate.md` §8).
- **Follow** (server, `APTPartnerAIController`):
  - **plan A** is the StateTree `ST_PT_Partner` (Root → Follow, task `FPTStateTreeFollowOwnerTask`), built in C++ by
    `Tools/unreal/m2s5_partner_assets.py`;
  - **plan B** is `UPTPartnerFollowComponent` on a timer, with the same `PTPartnerFollow::Step`;
  - the rules: start at `FollowStartDistance` (350), stop at `FollowStopDistance` (180), repath only when the trainer
    moved `FollowRepathDistance` (100), a rescue teleport beyond `FollowTeleportDistance` (2500) or after
    `FollowStuckSeconds` (3) without progress. All provisional.
- **Faint:** at 0 HP the partner faints (`State.Dead`) and goes back to its ball after `PartnerFaintRecallDelay` (1 s).
  - Its record keeps HP 0, so it can't come out until healed; the next conscious record can.
  - The staff command `PTHealTeam` heals the team (healing places come later).
- **Dev starter** (outside Shipping): an empty team gets one `DevStarterSpecies` (4) record at login.
- A partner never outlives its trainer's session: it is recalled at logout.
- **Staying near (2026-10-03, the user's night block 4; provisional numbers):**
  - beyond `FollowCatchUpDistance` (700 cm) it walks at `FollowCatchUpSpeedScale` (1.6×) to come back;
  - beyond `FollowScreenDistance` (1200 cm) for `FollowOffscreenSeconds` (3 s) it does the rescue teleport: it never
    stays off screen for long;
  - with a living target selected by its trainer, it walks to `PartnerEngageDistance` (200 cm) from that target
    instead of following, and may leave the trainer's side; it doesn't attack by itself (the auto attack is M4);
    deselected or fainted, it comes back. Guard: `PT.Gameplay.Partner.CatchUp`.
- **The ball (2026-10-03, the user's night block 7; provisional effects):** releasing and recalling are shown, never
  decided, on the clients:
  - the server executes `GameplayCue.Partner.Release` / `GameplayCue.Partner.Recall` on the **trainer's** ASC (the
    PlayerState: always relevant, so the cue is not lost with a body that was just spawned or is about to be destroyed);
    `Location` = the creature's center, `RawMagnitude` = its capsule half height;
  - `APTTrainerCharacter::HandleGameplayCue` spawns the local `APTBallFx` (`BP_PT_BallFx`, engine shapes, built by
    `Tools/unreal/m2n7_ball_assets.py`). Release: the ball flies in an arc from the hand (`BallHandSocket`, else
    `BallHandOffset`) to the creature's feet (`BallThrowSeconds`, `BallArcHeight`), opens and a flash grows and fades
    (`BallOpenSeconds`). Recall: a beam from the creature to the ball in the hand and a shrinking flash
    (`BallRecallSeconds`);
  - a partner's copy on a client stays hidden for `BallThrowSeconds` after it appears, so the creature shows when the
    ball lands (the server never waits: gameplay is not delayed);
  - the ball model is local only: `m2n7_import_ball_placeholder.py` writes `BallMesh` / `BallScale` on the local visuals
    asset; any other machine shows the red sphere. Niagara replaces the flash and the beam with the VFX library (M4).
    Guards: `PT.Gameplay.Partner.BallArc`, battery step 2.4 (the cues reach the owner).

## Catch rate (M4; 2026-10-06)
- `species.csv` column `catch_rate` (0 to 1; `UPTSpeciesData::CatchRate`): the species' part of the capture chance
  (`captura.md` §3). PROVISIONAL: Criatura 004 0.45, Criatura 005 0.25, Criatura 006 0.10. 0 = it can't be caught.

## M_PT_Creature Custom Primitive Data (updated 2026-10-06)
| Index | Name | Meaning | Written by |
|---|---|---|---|
| 0 | Vitality | HP fraction (the glow that follows HP) | `UPTCreatureVisualComponent::UpdateVitality` |
| 1 | Highlight | 1 while hovered as a target | the targetable component |
| 2 | HitFlash | 1 for an instant when the body is hit | `UPTCreatureVisualComponent::PlayHitFlash` |
| 3 | Fade | 0 = solid, 1 = gone (dithered mask) | `UPTCreatureVisualComponent::FadeTo` |
| 4 | Shiny | 0 or 1: the shiny recolor | `UPTCreatureVisualComponent::ApplyLoaded` |

`moves.csv` gained `shape_size`, `telegraph`, `miss_refund` and `self_heal` (combate.md §13).

## Shiny (M4; 2026-10-06)
- `M_PT_Creature` Custom Primitive Data: 0 Vitality, 1 Highlight, 4 **Shiny** (2 HitFlash and 3 Fade: the table above). `UPTSpawnTable::ShinyChance` rolls it at the spawn. See `bestiario.md`.

## Capabilities (F12; 2026-10-06)
- `species.csv` gained `capabilities`, `ride_speed`, `capturable` and `boss_only` (`UPTSpeciesData::Capabilities`,
  `RideSpeed`, `bCapturable`, `bBossOnly`). See `capacidades.md`.
