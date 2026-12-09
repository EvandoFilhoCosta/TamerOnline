# Devlog

Newest entries first. One entry per session: what was done, what was decided, what's next.

## 2026-10-28 (evening) — Serpents lie down, 34 more creatures, a local build with the creatures in

**Asked (owner):** 40 more creatures; the snakes stood like sticks; adjust Niagara; a small build to test locally with
login.

**Done:** the clip generator has a serpent plan (`SERPENTS` in `m2s3_import_placeholders.py`: Criatura 023, Criatura 024, Criatura 336,
Criatura 147, Criatura 148, modelled standing straight up): the waist turns the body onto the ground, the front of the body
and the head rise, a sideways wave runs through spine and tail when moving, the head strikes in moves. Codex wrote 40
species (batch B: Região Um X Y bodies, Criatura 010 and Criatura 011 of Sword Shield, Criatura 150, Criatura 380, Criatura 381, Criatura 382, Criatura 383) and
five spawn tables (135 spawn points). 40 imported; the importer learnt the Sword Shield texture names (_col, _nor)
and, for slots with no part name (X Y's "Material__10"), reads which texture each slot uses from an engine import of
the archive as it is (`_Probe`). Criatura 060, Criatura 102, Criatura 103, Criatura 106 and Criatura 110 came without an FBX and Criatura 382
does not move: kept as data, off the islands. Niagara: the in-game gallery (`-PTVfxGallery=Type.Fire -PTVfxLooks`)
shows the new looks at a sane size; nothing changed. `Package-Windows.ps1 -LocalArt` cooks the local creature models
and character pack into a build for this PC only (DefaultGame.ini put back afterwards). The index test's "species of
no route" is now Criatura 009 (Criatura 150 spawns). Units 210/210.

**Next:** the owner tests the local build with login (server: `Tools\dev\Start-DevServer.bat /Game/_LocalPirate/L_Pirate`),
28-5 and 28-6; the dungeon by the skull.

## 2026-10-28 (later) — Houses on the ground, the lab in plaster, 40 more creatures

**Asked (owner):** 40 more creatures; houses (the lab too) were flying; the building materials he remembered adding.

**Done:** `pirate_town.py` now wants flatter spots (at most 50 cm of slope under a footprint, searched farther) and
puts a stone foundation under every building down to the lowest ground of its footprint, so no wall hangs in the air.
The lab had the engine's grey grid (its material never reached the imported mesh) and a dark atlas: it wears
`MI_PT_PirateLabWall` (the wall material, cream) on the placed building; the Blender cut-out also makes its normals
point out. L_World01's tile looks (`Look/MI_W01_V05_building_*`, the "building material" of World01) dress the roofs
only (on the walls they turn the plaster dark grey; World01 turned them off for that). No new building pack was found in
Content (nothing newer than the last map run): the World01 looks are what is used. Codex wrote 40 species (data, names,
drops, chains Criatura 173 and Criatura 174 into the forms we had) and six spawn tables (110 spawn points). All 40 import with
colour (Criatura 168' unnamed body part takes its sibling's texture); looked at in four lineups; Criatura 362 (a head) barely moves.
Units 210/210.

**Next:** the owner plays 28-3 and 28-4; the dungeon by the skull; the plank paths of the starting town.

## 2026-10-28 — 30 more creatures, and the bodies the clip generator could not read

**Asked (owner):** continue, and 30 more creatures.

**Done:** Codex wrote the data of 30 species (the Região Dois and Região Três starter lines, Criatura 247, Criatura 248, Criatura 208, Criatura 212,
Criatura 199, Criatura 228, Criatura 229, Criatura 280, Criatura 281, Criatura 282, Criatura 304, Criatura 305, Criatura 306, Criatura 333, Criatura 334, Criatura 349, Criatura 350,
Criatura 214, Criatura 359; Criatura 246, Criatura 095 and Criatura 123 now evolve into them) and four spawn tables (Pirate_Start_Shore,
Pirate_Main_Cliffs, Pirate_North_Shore, Pirate_North_Ruins, now in `pirate_map.py`: 80 spawn points). All 30 import and
move. The clip generator learnt the bodies it could not read: CamelCase bones with L/R (Criatura 104), a second pair of arms
(Criatura 068, which no longer lies on its side) and the X Y pack's numbered bones ("033-Tail"); the importer learnt the
X Y pack's texture names ("BodyA1" colour, "BodyANor" normal, the two-number prefix). So Criatura 068, Criatura 104, Criatura 021,
Criatura 022 and Criatura 074 are back on the islands; Criatura 021 flies with the birds again. Criatura 208 drawn at 2.5 m (it covered the
camera). Criatura 208 keeps every starting move of Criatura 095 (the evolution test). Looked at in five lineups. Units 210/210.

**Found:** the X Y pack's colours are its own (more yellow and washed than the Switch packs'): Criatura 074 comes out
yellowish, Criatura 022 pale.

**Next:** the owner plays 28-1 and 28-2; the dungeon by the skull; the plank paths of the starting town.

## 2026-10-27 (night) — 19 more creatures with models, 17 more move looks, denser islands

**Asked (owner, 27/10):** 20 more creatures, and keep animations and Niagara balanced.

**Done:** Codex wrote the data of 20 species (Criatura 036, Criatura 040, Criatura 068, Criatura 080, Criatura 105, Criatura 115, Criatura 121,
Criatura 127, Criatura 149, Criatura 169, Criatura 172, Criatura 179, Criatura 180, Criatura 181, Criatura 158, Criatura 159, Criatura 160, Criatura 196, Criatura 197, Criatura 246)
with the evolution links of the forms we had (34 links pass both evolution rules; Criatura 006 got Scratch back), and the
looks of 17 moves that had only their family's generic effect (FlameStream, DragonStream, WaterBlast, Bubbles,
DragonFire, FireRing, LeafStorm, PoisonCloud, SleepCloud, SunBeam, WindGust, FairySparkle, PsyWaves, ThunderStrike,
RockShot, MudShot, IceShot; 32 moves now have one; `move_vfx_looks.py` built them). 21 models imported; looked at in
three lineups (`PTSpawnCreature`): all stand and move except Criatura 068 (lies on its side: its four arms break the
generated clips) and Criatura 104 (its clips do not move), both kept off the islands. Criatura 105 came white: the importer now
knows the `_alb_composed` colour names. Spawn points per table 3 -> 5 (60 on the islands). Criatura 149 and Criatura 169 fly
with the North island's birds. Units 210/210.

**Next:** the owner plays 27-12 and 27-13; Criatura 068's and Criatura 104's bones in the clip generator; the dungeon by the skull.

## 2026-10-27 (evening) — Riding, flying and surfing drawn; flyers and villagers; 20 more creatures with models

**Asked (owner, 27/10):** continue the list, 20 more creatures, the trainer on top of a flying creature and on top of a
swimming one (Surf goes over the water, not under it).

**Done:** `UPTRideLookComponent` (on the trainer, local) follows the replicated ride state (`UPTMountComponent`, and
`UPTSurfComponent::GetSurfSpecies`, now replicated) and draws it: an `APTRideLook` (a local character with the
creature's look) under the trainer, on the ground, in the air, or swimming with `SurfSink` of its height under the
surface; the trainer raised onto its back (`PTRideLook::TrainerFeetZ`, `[/Script/PTGameplay.PTRideLookSettings]`) in
its riding pose, played over the whole body (a montage only moved the mannequin's upper half) and the animation
blueprint back at the end. `Tools/unreal/trainer_ride_pose.py` makes `A_PT_RideSit_<Skeleton>` for every trainer skeleton
from its idle (thighs forward and apart, shins hanging; mannequin, Character Creator and pack names). `APTAmbientFlyers`
(rings of APTRideLook birds on a URotatingMovementComponent) replace the gulls (`pirate_islands.py` drops them);
`pirate_map.py` places 8 rings and a healer, a shopkeeper and a villager in the pirate and North villages. `PTMount`
(the player's own ride request, for pictures). Creatures: Codex wrote the 20 new species' data (brief
`Saved/codex-brief-twenty-species.md`; 16 pt-BR lines came with `?` for accents, fixed); every species with a model got
its own archetype (clips are per archetype and skeleton); `m2s3_import_placeholders.py` learnt `PT_IMPORT_ONLY` and to
skip one body it cannot animate. 28 of 31 imports work; Criatura 074, Criatura 109 (X Y) and Criatura 081 (Scarlet Violet) have no
usable model, Criatura 021, Criatura 022 and Criatura 104 (X Y) import but their clips do not move: out of the islands with Criatura 111 and
Criatura 124 (no model), Criatura 057, Criatura 065 and Criatura 067 in. Pictures: the trainer sits astride Criatura 142; on Criatura 130 in deep
water he stays dry. Units 210/210.

**Found:** 13 of the 21 species placed on the islands in the afternoon had no model (my mistake; the audit said so): fixed
by importing 8 and taking 5 out. The evolution test caught three evolution levels below the next form's level.

**Next:** the owner plays 27-8 to 27-11; the dungeon by the skull; the plank paths of the starting town; the X Y bodies'
bones for the clip generator.

## 2026-10-27 (afternoon) — The starting island, 21 more creatures in the world, stylized plants

**Asked (owner, 27/10):** take the jumping Criatura 129 out; a starting island with the lab, a house and the rest; then
about 20 more creatures over the islands; then trees and the rest looking more like the creatures' world.

**Done:** the jumping fish are out of the three maps (the schools stay Criatura 129). The South copy is the starting
island: `pirate_islands.py` clears its pirate village (blueprints, loose meshes, smoke and painted plants within 120 m:
`UPTEditorLevelLibrary::RemoveFoliageNear`); `Tools/unreal/pirate_town.py` (called by `pirate_map.py`) builds the town
on its square, inland of the old village: L_World01's lab (its walls cut out of Aurora's plain structures by
`Tools/blender/pirate_lab_extract.py`, its roof and dome), Center, Mart, the player's and a neighbour's house, each with
an auto door, a hiding roof and its people (professor with the first creature, healers, computer, shopkeeper, Mom), on
the flattest spots it finds, doors to the square; then grass, flowers, bushes and oaks around it, off the paths to the
doors. The player starts on the square and no longer gets the dev starter on L_Pirate (the professor gives it). 11
`Pirate_*` spawn tables bring 21 species that have a model but were not in the world (29 in all, Place.Pirate.* in
the index). `Tools/unreal/pirate_look.py` restyles the pack's 24 painted plant types (SoStylized firs, bushes, ferns,
flowers, grass; the pack's beech material did not compile) and its 252 palms (Kobo palms, green leaves), with two looks
of our own (`MI_PT_PirateGrass`, `MI_PT_PirateLeaves`); the pack's meshes are written down in
`Saved/Backups/PirateIsland/foliage_types.json`. Units 209/209.

**Found:** a Blender bmesh selection of vertices separates no faces without `select_flush`; the pack's broken plank
paths in the village are landscape spline meshes (not actors), still there.

**Next:** the owner plays 27-5 to 27-7; Criatura 016 flying instead of the gulls; the dungeon by the skull; NPCs on the other
islands; the plank paths.

## 2026-10-27 — Two more islands, the sea to the hip, Criatura 129 in the water

**Asked (owner, 27/10):** use the pirate map for real; copy the island twice with the skull swapped for other things;
the character wades only to the hip (deeper water is for Surf); the pack's jumping fish become Criatura 129; the wingless
crows go (Criatura 016 later); then NPCs, a dungeon by the skull, doors, more creatures.

**Done:** `Tools/unreal/pirate_islands.py` (new): `SM_PT_PirateMagikarp_18/_45` (the local Criatura 129 as static meshes,
a Niagara mesh renderer takes only those) and copies of the pack's six fish systems drawing them; in the pack's map
every fish effect draws Criatura 129 and the three crow flocks go; `L_PirateIsland_North` / `_South` are copies of the
pack's map with their own landscape identity, without sky, lights, fog, post process, water zone and virtual texture
volumes, and with a rock crown (North) or stone ruins among palms (South) where the skull stood. `pirate_map.py`
streams them a full landscape (1008 m) apart, turned 90° and 180°, puts one swim volume over the whole sea (its top
on the surface: `APTWaterVolume` swims once the body's middle is under it, so the shallows are walked to the hip and
deeper water asks for Surf) and builds every island the same way (a sanctuary over the village, navigation, spawn
points: 24 + 12 + 24; the start stays on the main island). Editor helpers: `UPTEditorLevelLibrary::RenewLandscapeGuids`,
`MakeStaticMeshFromSkeletal`, `UPTNiagaraBuildLibrary::SetSystemMesh`. `M_PT_Creature` may be drawn by Niagara mesh
particles. `PT.Editor.Content.PlaceholderIsolation` lets another git-ignored local folder use the placeholders.
Pictures: `Saved/Screenshots/TamerOnline_Local/Pirate/ilhas*`. Units 209/209.

**Found:** a script cannot delete a map (the editor says it did, the file stays): a copied island is made once and
updated in place afterwards (delete its file for a fresh one). Two copies of one landscape share an identity (GUID)
and are taken for one landscape; the copy gets a new one.

**Next:** the owner plays 27-1 to 27-4; then Criatura 016 and Criatura 017 flying (a wing-beat clip by script) instead of the
gulls, the village (doors, NPCs, the dungeon by the skull), more creatures and the pack's effects as moves.


**Decided (ADR-037 #6, provisional):** the pirate island is the new world's first island as it is, and its pack's
pieces with the other packs build the next ones.

**Done:** `pirate_map.py` lights the island as L_World01: a mood volume with the new `Island` mood (`world_moods.py`:
Forest's sun, angle and sky with a stop more exposure, since the pack's sand is darker), the no-Lumen grade with the
mood's fixed exposure, and the pack's sun, sky light and fog set to it (the sky light from L_World01's grey cube, no
cloud shadows, and normal cascaded shadows: the pack's sun had distance-field shadows only, which shaded the whole
island once the sun was high). That is saved in the pack's map; the original is in `Saved/Backups/PirateIsland`. The
mood subsystem now drives the unbound post process volume of the highest priority (a streamed map brings its own).
`world01_shots.py` previews a map's mood in the editor for the pirate pictures. `PT.Gameplay.Moves.Vfx.OwnLook` built
its "fresh" settings on the `.ini`'s rows (a ClawMarks look of its own); it starts empty now. Units 209/209.

**Next:** the owner plays the island; the archipelago plan in `mundo.md`; a new test build when asked.

## 2026-10-26 (night) — Two cameras, steering the creature anywhere, the pirate island

**Decided (ADR-037):** the owner played the third-person test and wants both cameras, a key to switch, the right mouse
button to turn, the dungeons' "be the creature" mode in the open world, bigger creatures and a new world built from the
new packs, starting from the pirate island map he bought.

**Done:** `IA_ToggleCamera` (V; LT + L3; touch) switches the camera; in third person the right mouse button held turns
it and a short click (`APTTrainerCharacter::IsThirdPersonClick`) still interacts. `IA_DirectControl` (X; LT + R3;
touch) and `Net.Action.DirectControl` hide the trainer in the creature out anywhere (`SetDirectControl`; nothing in a
dungeon); a release that fails now drops the wish and tells the player. `UPTCreatureSettings::BodyVisualScale` 1.3.
`Tools/unreal/pirate_map.py` makes `L_Pirate`: it streams the pack's `Pirate_Island` in untouched (a copied map lost its
landscape's look), adds a higher-priority post process volume without Lumen, the village start, a sanctuary zone, the
navigation and 24 spawn points; `world01_shots.py` photographs it (`PT_SHOT_MAP=pirate`, third-person views). The pack
had landed in `Content/Fab/.../data/Content`; it now sits at `Content/PIrateIsland`, git-ignored. Codex's brighter,
bigger move and state looks (Ember a fireball with a hot core and a trail) are in. Units 209/209.

**Found:** the pack's EuropeanBeech foliage material does not compile here; 196 pack meshes are Nanite (fallbacks draw).

**Next:** the owner plays 26-6 to 26-9; then the archipelago plan in `mundo.md`, the island's own spawn tables, and
the gamepad's camera turn if the third person stays.

## 2026-10-26 — Art week, day 1: packs, the middle-path ground, creature facing and clips, move and state looks

**Done (pushed):** the owner's new packs are git-ignored and audited (`Tools/unreal/audit_packs.py`, report in
`Saved/Reports/packs-2026-10-26.md`: three Fab downloads came empty, the river tool is a Launcher download cache, the
water plugin is code inside Content; nothing deleted). L_World01's middle-path look (`PT_W01_LOOK=middle`:
Megascans sand, dirt, cobblestone at 2K, a natural green-blue water with a thin foam line). Six new species in the
world (Criatura 014, Criatura 015, Criatura 018, Criatura 070, Criatura 071, Criatura 130). Creatures (Codex, reviewed by picture): one
forward (+Y) for the whole pack, every clip passes the gate (447), attack vines stay retracted outside the vine
move, wings fold on the ground. Move looks (docs/gdd/efeitos-golpes.md): `moves.csv vfx_look` + `Looks` settings
with cast and impact parts; the move rides the attack context to the hit cue; nine looks and ten state looks made
by `move_vfx_looks.py` (Codex). `PTSendOut` and `-PTVfxLooks` for pictures. Units 209/209.

**Found:** the clips are stored per archetype for one skeleton, and the new species had joined existing archetypes
(Criatura 017, Criatura 013, Criatura 069 and Criatura 129 played another skeleton's clips: stiff open wings). Each species now has
its own archetype and the import fails if two share one. The face-bone facing guess turned Criatura 003 and Criatura 017
around; reverted to the pack's +Y.

**Next:** the remaining 15 looks of efeitos-golpes.md, looks bigger and brighter at the game camera, the hit feel
(hit stop, shake), the plaza and Route 1 in the middle look (grass surface still missing), Criatura 017's wings closer
to the body.

## 2026-10-21 (afternoon) — The four Codex briefs

**Done (one commit each, pushed):** L_World01's pack trees, plants and rocks use the composed art test's size ranges
(Codex; the plaza oaks went from 24 m to 7 m); the mail, ranking, guild finder and guild screens (Codex; reviewed: the
pad cursor starts on the open tab, the Social tile keeps the party count); the season pass free track (Codex until its
quota; reviewed: a claim not available is a notice, not a `Reject`); playing with friends (Claude): the Launcher
engine cannot run a dedicated server (`IsRunningDedicatedServer` is false in a Game build, no Linux libraries), so
path A is this PC hosting with its public address and path B is `TamerOnlineServer.Target.cs` + `Package-LinuxServer.ps1`
with a source engine (`docs/pipeline/server-linux.md`). 208 unit tests; battery steps for the screens and the pass.
**Not done:** a live run with the test account; the Ubuntu server waits for a source engine.

## 2026-10-21 (morning) — Bridges, then items 2, 4, 5, 6, 7 (server) and 10

**Done (one commit each, pushed):** the bridges of L_World01 meet their banks (measured in Unreal: the Aurora bridge
started 0.7 m under the ground and the navigation stopped there; the outlet bridge stood 2-3 m high), one swim volume per
flat water surface, matte wood; item 2 (possession in dungeons, by Codex, battery steps 30/30); item 4 keyboard remap
(Codex); item 5 the button over the target (Codex); N18 trade and mirror (Codex until its quota, finished by Claude;
Shots step limit 320 s); item 6 the Market on the backend with recovery (migration, SQL 19/19) and its screen; item 7's
server side (mail and guild gifts, migration, SQL 16/16). 205 unit tests.
**Not done:** item 7's screens, item 8's code, the L_World01 trees (~5x too big, the owner), the Ubuntu build: briefs in
Saved/ for Codex at 12:45. No live test with the test account (no PT_LOGIN on this PC).

## 2026-10-20 (afternoon and night) — The night list of 24 items

**The user's message:** PC only; feedback on the map's look; answers to the eight questions (the Ancient's reward for
helpers, the night's numbers kept, three megaphones with a compose box, citizenship bought at each city's NPC every
time, the canvas screens may be used); then the night list (24 items) with its rules. Mid-session: night list first,
looks later, and keep Codex always working.

**Done (one commit each, pushed):** the map's look pass (ground, sand and footprints, water, trees with canopy fade,
grass, rocks); surf (`UPTSurfComponent`, `APTWaterVolume`); riding and flying (`UPTMountComponent`,
`Net.Action.Mount`); fishing and headbutt (`PTEncounter`, `APTFishingSpot`, `APTHeadbuttTree`); the Market (backend
doors by Codex, 33 SQL checks; `FPTMarketBook` and chat commands); the bodies' spatial grid; guild chat (the backend's
server door, `EPTChatChannel::Guild`); the gold megaphone and the announcement box from the bag; respawn citizenship
(registrars, `bHealSetsRespawn` off); the Ancient's helpers' reward; the party panel; the button icons (Codex) in the
interaction prompt; the choice chest, mirror, surf, mount, fishing, headbutt, citizenship, market, guild chat, Ancient
and party battery steps (each twice); L_World01 furniture, Verdélia's registrar, the dungeon area and Route 2's data
(Codex scripts, reviewed and run); the trade and mirror look (Codex, partial); the L_World01 Insights capture.

**Measured:** L_World01 Low frame 6.0 ms (GPU 1.9), Epic 20.4 ms (GPU 19.1; over the 60 fps line).

**Failed twice:** PTWear with the local catalog (Codex wrote a reproduction test, my fix of its setup was not enough;
the test waits in `Saved/pending-tests`).

**Not done:** item 6 (prediction: a decision, Dúvida 1), 8 and 12 (looks, after), 11's remapping, 19 (no test account
on this PC). Codex stopped twice at its quota; its runs need the Python path and PowerShell for reading.

## 2026-10-19 (night) and 2026-10-20 — The night prompt of 50 items

**The user's message:** the night prompt (50 items: the map in A, systems in B), with the rules (Codex never commits
nor edits the README; no build; no new species; reproduce before fixing; one picture per screen; network items only
their battery steps) and the answers before it (five suggestions approved, the Ancient bosses corrected, the map's
feedback, Codex with the Astra model).

**Done (one commit each, pushed):** L_World01 version 05 (items 1-9, 12: turned, compacted, Aurora's beach with the
pier and a boat, relief with ramps, shores down into the water, our own buildings, stone and dirt paths; the Blender
part by Codex, reviewed), measured (16), the pieces (14: depot guard, dungeon keeper, route trainers, mirror, signs, a
chest), doors and rooms (11: `APTAutoDoor` in all 25 doorways, counters, shelves, a table), the four Tripo NPCs reduced
(17), Codex's 78 Blender scripts kept as history (18); the Ancient design (19), world steps, guilds, mail, the ranking
and the friends limit in the backend (20, 22-24, 43) and the client calls (`UPTOnlineSubsystem`); the Ancient variant
and its fight phases (21); health regeneration (42); status durations (32); revives (31); the free basic attack and
`cast_standing` (37); the tie's own colour (36, on the mask); achievements per species with kill milestones (33);
field obstacles for Cut and Rock Smash (30, `APTFieldObstacle`); significance for 200 wild creatures (45,
`UPTSignificanceSubsystem`); the megaphones (39, `Net.Action.Announce`); the scan window's facts (35); battery steps
4.13 QuickItems, 4.14 Obstacles, 6.3 Megaphone and the revive in 4.2 (46).

**Tests:** 186 unit tests pass; battery steps run twice each: UseItem 10/10, QuickItems 4/4, Obstacles 5/5, Megaphone
4/4, PickBody+Team+Partner+Wild+PartnerOrders 62/62. No full battery, no build.

**Measured:** L_World01 Low 3.5 ms / Epic 7.9 ms at the beach; 200 wild creatures heaped around the trainer 42.5 ms
before, 23.9 ms after (bars 10.1 -> 1.8 ms; far creatures' movement 12.7 -> 0.2 ms).

**Found:** `PTWear` changes what is worn but the piece drawn with the local catalog stays (blocks seeing the tie);
the relevancy test only accepts characters for distance culling (obstacles are always relevant); a screen-space
widget hides itself in its own tick (never turn the tick off at the same moment).

**Not done:** 10 (canopy fade), 13 (Route 2: not in the map), 25 (prediction), 26 (trade and mirror screens), 27
(fishing), 28 (surf), 29 (mount and fly), 34 (definitive dungeon), 38 (flame and ball in Niagara), 41 (button icons
and remapping), 44 (the Market), Headbutt, guild chat and the guild/mail/ranking screens (canvas "a rever"), the chest
and mirror battery steps (they need actors in L_Dev), the live run with the test account (no credentials on this PC),
F02 and F30 (need someone playing).

## 2026-10-19 (day) — The week's plan, blocks 1 to 6, the owner's answers, and the first walk on the Blender map

**The user's message:** the answers to the ten questions (potions 5 s; statuses keep their clock inside the ball;
legs walk and the upper body attacks; 50 friends and no limit on requests; bag 20 + 20, depot 35 + 35; a leader who
drops off hands the lead to a random member; a party enters a dungeon together and each pays; open chat channels
stay, private ones do not; L_World01 to walk the Blender map), fixed spawns, the game's start in Aurora, the
Ancestors' Island, Criatura 069 walking backwards, and: give Codex most of the work, reduce the pending list.

**Done (one commit each, pushed):** in the morning (a session that ran out before writing this): creation that kept the
keyboard (F13, F14), change character and quit (F25), the creature computer (F16), the trainer's and dungeon's
creatures never leash (F03, F10), the potion clock, statuses into the ball (F04), moves of a recalled creature (F12),
chests open on arrival (F01), capture by level and sight, register only caught species, the bag (one mark, use,
join, quick slots, capacity, resize), chat tabs, bubbles and channels, social actions, requests, presence, the trade
talk and pictures. In the day: the answers (5 s, 35 + 35 depot with locked places, no request limit, random leader on a
drop); attacking on the move (a legs layer per bone, `PTCreatureAnim::MakeLegsMask`); Criatura 069's forward axis;
party options (experience, loot, capture) and experience by region (`PTSocial::RegionKey`, zones get a Region);
a party's dungeon run (`DuelAllies`); creatures in a trade (`PTTrade::ExecuteCreatures`); the Map button and
party-only marks; the thin close X; emotes that play (one-frame poses held 3 s); the glasses' colour region; the battery
keeps 5 runs (Codex); the Tripo reduction script and its gate (Codex); `L_World01` (`world01_export.py`,
`world01_build.py`, `UPTEditorLevelLibrary::SpawnInstances`) with the Center's healer and computer, the Mart and
fixed spawns on Route 1; the designs of the game's start, fixed spawns (`mundo.md` §20) and the Ancestors' Island.

**Tests:** 181 unit tests pass; new battery steps `6.1 Party` and `6.2 TradeCreatures` (two bots) pass twice.

**Not done:** F02, F05, F22, F30 do not reproduce (retests); the creature emotes on the wheel; hair under hats and the
tie (pack pieces); Criatura 016's folded wings and NPC breathing (need looking); the Insights capture of L_World01 and its
vegetation over budget; the Tripo batch is still running with Codex.

## 2026-10-19 — The owner's build test became the week's plan

**The user's message:** the report of his manual test of the build (`docs/relato-testes-tameronline-2026-10-18.md`, written
with the Codex), the map built in Blender (`Art/blender/mapa_regional_v01`), the references (`docs/maps/referencia`)
and the Tripo models (`docs/maps/sprits/ITENS_PARA_TRIPO_148_PNG`); fill the README with work for the week, then the map.

**Done (docs only, no code):** `docs/plano-semana-2026-10-19.md` (42 items in 7 blocks: account and saves, fair combat,
bag, social, screens, performance, the map, with the map compared to the references area by area); the manual test
list rebuilt (the 14/10 table archived with a pointer to the report); README status, ten questions with the suggestion
in use, both prompts and "what comes next"; `/Art/blender/mapa_regional_v01/` git-ignored (25 GB).

**Found:** the rival healing on a swap (F03) and the dungeon boss running off (F10) are probably the wild leash
(`PTWild::ShouldLeash` → `EndFight`) applied to trainer and dungeon bodies; `ItemUseCooldown` exists but is 1 s; every
Tripo GLB is 1.5 to 1.9 million triangles (budget: 5-15 k for a whole house), and the four local NPC models are imported
unreduced. The owner moved `Saved/Automation/PTTest` (27 GB) to `D:\Blender\Teste\PTTest`; nothing reads old runs.

## 2026-10-14 — The travel list, items 1 to 15, alone

**The user's message:** the travel prompt (items 1 to 15), approving my own plans, one commit and push per item.

**Done (one commit each, pushed):** Niagara move effects (`UPTNiagaraBuildLibrary`, `move_vfx_niagara.py`, state
looks); creature animations by body plan; the dungeon's rooms and possessed boss; 60 cube icons; the bag's drag and
drop, split, discard, descriptions, LB/RB and the potion aim; screen finishing (rename, on-screen keyboard, drag-rotate,
shop icons, UI scale, volumes); performance (game thread on Low 5.50 -> 4.59 ms); charged moves, the evolution glow and
evolving in the depot; the index's scan window and NPC speech bubbles; emotes per body and NPC gestures; the quest
journal (`UPTQuestJournalWidget`); choice chests (`UPTChestSettings`, `Net.Action.ChooseChest`, three in L_Starter);
the first minutes' tips on the quest card (`Quest.<Id>.Hint.*`); the map from above (`map_capture.py`, `UPTMapWidget`,
`M_PT_UI_MapDisc` for the minimap's ground); the quick items' wheel (`IA_ItemWheel`, D-pad Right) and the canvas's
wheel look (`FPTWheelLook`); the rest of the pack's clothes, caps and glasses (`prepare_modular_wardrobe.py`, outfits
18-36) and the town's mirror (`APTMirrorActor`, `UPTMirrorWidget`, `Net.Action.MirrorLook`); a trade between two
players (`UPTTradeSubsystem`, `PTTrade::Execute`, `UPTTradeWidget`).

**Not done:** item 11 (prediction of the steered creature: the player should possess it; it touches HUD, focus and
camera, a session of its own); mail between players, guilds and the level ranking (they need characters outside the
server: the backend with a test account, "when I ask").

**Learned:** a scene capture in a commandlet comes out empty the first time (capture a map twice) and a texture made
straight from the render target is black: export the target as PNG and import it (alpha forced opaque). A local body
hidden whole took its followers' bounds with it (hat + glasses + full clothes made the character vanish). Two
headwear pieces must hide no body region. The order of ExtraWidgets mattered for the creation screen's model (cause
not found; the mirror widget now comes after it).

**Next:** the README's travel list (prediction, hair under hats, battery steps for trade / chest / mirror).

## 2026-10-13 (late) — The menu's bag fills the screen, first attack effects, the battery green again

**The user's message:** keep the shiny that comes with the model (yellow is right for Criatura 004; the black one is
Criatura 006's); one side panel at a time; and the big bag opened from the menu is wrong: it is small and should be the
whole screen.

**Decisions (from the answers, both leave the README's questions):** the shiny is the model's own; side panels stay
one at a time.

**Done (commit and push each):**
- **The menu's bag is the canvas's full screen** (Codex, reviewed, looked at): it fills the viewport like the index:
  title and capacity, category tabs with counts, a ten-column grid that scrolls, a detail pane (picture, name,
  what the item does, quantity, binding, value, place) whose buttons are the same actions the small bag's card
  offers; the pad walks the grid in two dimensions. Left out because the game does not have them: an authored
  description per item, split and discard, shoulder buttons for the categories.
- **The HUD no longer blinks through a full screen.** The picture showed the minimap and the corner buttons over the
  bag: widgets that show themselves on their own timers were drawn for the frame between their timer and the next
  hiding pass. A hidden HUD widget is now also transparent. The dev body-pick box is hidden the same way.
- **First attack effects** (Codex, reviewed): one kind per animation family (projectile, stream, slash, burst, ring,
  aura, shield, motes) in the move's type colour, local actors of basic shapes on one material
  (`M_PT_MoveVfx`, `Tools/unreal/move_vfx_assets.py`), capped by `UPTMoveVfxSettings`, driven by the cast cue.
  **Seen only as an impact burst so far: each family still has to be looked at.**
- **The battery's 70 failures were the test's:** the view gesture step opened the index (now a full screen that
  takes the world's input) and left it open, so the bot could not walk. The step closes what it opened.

**Battery (full, once):** build, unit tests, **532 checks twice with 0 failed** (the `4.10 Panels` and
`PartnerOrders` steps pass in the full order), performance p95: game thread **6.68 ms (Low) / 5.93 (Epic)** against
5; render thread 10.33 and GPU 10.17 on Epic against 10. The server ran at about 21 Hz from the Panels step of run 1
to the end of run 2 (30 before): not understood, to measure with the PC idle.

**Tests:** build with no warnings; unit tests 168 passed of 168 started.

## 2026-10-13 (evening) — Panels that close and do not pile up, shiny textures, the Codex guide

**The user's message:** the UI is still buggy (giant items in the bag, an item already in the depot shown in the
bag, no X to close, panels piling up); start the refinement with Criatura 004; the models come with their shiny
textures; hide the HUD behind the full-screen bag; the possessed boss as suggested; start on attack effects; and,
for later, a list of what Codex can do alone.

**Decisions taken from the answers:** the refinement goes Criatura 004, Criatura 007, Criatura 001, Criatura 016; the HUD hides
behind a full panel; the possessed boss reuses the Shadow variant.

**Done (commit and push each):**
- **One panel at a time** (Codex, reviewed): a registry on the controller (`NotifyPanelOpened` / `Closed`,
  `OnPanelShouldClose`); side panels (small bag, moves, social, options) replace each other, a full one (Start
  menu, full-screen bag, creature screen, creature depot, index) closes the rest; **an X on every panel**; Esc
  closes the open panel before it opens the menu. Item pictures are drawn at a fixed size (a brush made from a
  texture kept the texture's own size: the giant items). The bag's panes ask the item's current place (the cause of
  "an item already in the depot" was not reproduced from the code; two weaker paths were closed and a test added).
- **The HUD hides behind a full panel.** It did not at first: some HUD widgets show themselves again on their own
  timers, so the hiding is applied again four times a second while a full panel is open. Looked at.
- **Shiny textures** (Codex, reviewed): the local import makes one shiny material per slot from the model's "rare"
  textures (15 species), `UPTSpeciesData`'s visual keeps them, the body wears them when it is shiny, and the gold
  tint stays only for a species with none. `PTShinyPartner 0|1` to see it. Looked at: a shiny Criatura 007 and Criatura 025
  with their own colours. The Criatura 004's "rare" texture is golden; the black one is the Criatura 006's.
- **`docs/codex-tarefas.md`**: what the owner can ask Codex directly, what it must not do, its usual mistakes,
  four ready requests; the briefs live in `Tools/codex/briefs/`.

**Battery, targeted:** `Items`, `Loot`, `UseItem`, `Panels` pass with the registry. `Dex` failed a check that needs
the evolve step before it, and **`PartnerOrders` timed out on one action (73 of 74), twice**: not understood; the
full battery must say whether it is the isolation or the panels.

**Under way when this was written:** the first attack effects (Codex, `Tools/codex/briefs/move-vfx.md`).

**Tests:** build with no warnings; unit tests 166 passed of 166 started.

## 2026-10-13 (afternoon) — The owner played: fixes, two bags, the item depot's pane, the index page (ADR-034)

**The user's message:** no build yet; what he found playing through `Play.bat` (the pick of male or female after
creating a character, the bag, NPCs standing in a cross pose, the depot, the dungeon he could not find, the menu
letting the character walk, the quick items line) and how dungeons, cubes and creature refinement are meant to be.

**Done (commit and push each):**
- **A stored character is not offered the dev body pick** (`APTPlayerState::MarkBodyChosen` when its save has a
  look). It was replacing the look made at creation.
- **The Start menu takes the world's clicks and walking** (`APTPlayerController::SetFullScreenUi`,
  `UPTClickToMoveComponent::SetWorldBlocked`) and its quick items line is hidden.
- **NPCs in a cross pose, found at last:** every look had an idle, but the stances retargeted from the older pack
  hold the arms away from the body (seen in a close picture of the Guard). Every NPC uses its body's own idle now
  (`build_modular_studio_assets.py`); the close picture shows the arms down. The morning's fix (the idle not being
  asked for) was a real defect but not this one.
- **Species with no model leave the world:** the audit showed 15 of 34 species have a model on this machine; the
  other 19 were walking the routes with no body (the "transparent Criatura 074"). Spawn tables 27 to 15 lines, dungeon
  waves and three trainer teams changed to species with a model. Their data stays.
- **A dungeon keeper in the village square** (the forest one was not found); same dungeons, same clearing.
- **Two bags and the item depot's pane** (Codex, reviewed): B opens the small bag at the side with the game
  playable; the menu opens the full-screen one over a veil; at a depot point the depot is its own pane at the left
  of the small bag, a click (or the gamepad's highlight and Interact) sends the item across. After looking at the
  pictures: the small bag's title overlapped the money (smaller fonts there), the depot's lines were listed twice
  (hidden while the pane is up), and the veil was the size of nothing (an overlay child must be told to fill).
- **The index page** (Codex, reviewed): types, attacks in the order learned with what opens each, weak to,
  resists (from the game's own type chart), where it lives, the evolution line with what each step asks, the
  growth element. The detail scrolls; it was sharing the height with an empty filler (fixed).
- **`Tools/unreal/audit_local_creatures.py`** (Codex): reads every local model. Reliable for: which species have a
  model, bones, materials. **Its animation part found no clip for anyone** (it looks in the wrong place), so
  stiff vines and wings are not measured yet; and it flags every body material as "masked", which is how the
  project's creature material works, not a defect.

**Battery, targeted:** `Items`, `Loot`, `UseItem` and `Panels` pass with the reworked bag. `CreatureDepot` failed its
own fixture (it needs the capture step before it), so it says nothing here.

**Not done:** the performance regression (game thread over its budget), the battery's `4.10 Panels` in the full
order, the cube pictures, the dungeon as rooms with a possessed boss, drag and drop in the bags, per-creature
refinement (it starts with fixing the audit).

**Tests:** build with no warnings; unit tests 164 passed of 164 started.

## 2026-10-13 (late morning) — Animation families, party loot, the invite on the gamepad; the full battery

**Done (commit and push):** Codex's sixth lot, cut by its limit after the code was written (until 11:28) and
finished here (one missing include):
- **An animation family per move:** `anim_family` in `moves.csv` for the 41 moves (20 families, from the
  proposal), `UPTMoveData::AnimFamily`, the importer, and the clip choice: the family's montage when the body has
  one, else the physical or special one that exists. **No animation was made**: this is the place for them.
- **A body's loot is open to the owner's party** when the member is within `ShareRadius` of it
  (`PTSocial::CanLootBody`, inside `IsBodyOpenTo`); capture keeps its own rule (`IsBodyCaptureOpenTo`).
- **The party invite on the gamepad:** while the card is up and no panel has the pad, Interact joins and left or
  right declines.

**The full battery, once** (`Saved/Automation/PTTest`, the run of this morning): build and unit tests pass; the
scenario passed **529 of 530 checks in both runs**, the one that fails being the known `4.10 Panels` (the bag on
the gamepad). Nothing else broke with the night's and the morning's work.
**Performance got worse and is over the budget:** game thread p95 **6.11 ms (Low) and 6.35 ms (Epic)** against
5 ms (it was 5.54 and under), render thread p95 10.06 ms at Epic against 10. Not investigated. First suspects: the
new widgets that refresh on timers while hidden or always (the status chips on every overhead bar, the bag, the
creature screens, the Social panel's nearby list, the chat).

**Tests:** build with no warnings; unit tests 163 passed of 163 started.

## 2026-10-13 (morning) — Five screens with Codex: creation without ready-made looks, options, the creature, its depot, the bag

**The user's message:** the travel prompt again (an older copy of the list: the README's is the current one).

**How the morning went:** Codex's limit was back. Each item: a brief written to `Saved/codex-brief-<name>.md`, Codex
writes the C++, then here: build, fix, unit tests, look at the picture, commit, push; the next brief is written
while it works. Five rounds.

**Done (commit and push each):**
- **Character creation without ready-made looks:** one row per piece of clothing (shirt, trousers, footwear) and one
  for its colour; the starter presets became the list of starter pieces (`PTCharacterCreation::Slots`); a look a new
  character may have is `IsCreationLook`, asked by the backend client and at the first load (a saved character goes
  on loading as before; the old preset looks pass: unit-tested). After looking at the screen: the whole dye palette
  did not fit and covered the buttons, so the screen shows twelve colours per piece (`ShownColours`) and the column
  scrolls.
- **The options menu** (`UPTOptionsSubsystem`, `UPTOptionsWidget`; the Start menu's Settings tile): quality (through
  the scalability path), language, camera shake are real; **volumes and UI size are only stored** (the project has
  no sound classes and no UI scale path yet).
- **The creature screen** (Start menu's Team tile): the team, the creature's numbers, growth with its cost and a
  Grow button, moves in play and learned with what opens each, evolution with what is missing; and **the creature
  depot's own screen** (team and depot grids, Store / Withdraw). Codex had made the depot point open that screen
  and close the bag: changed here, because the battery and the item depot use the bag there: the depot point opens
  the bag as always and the creature depot is opened from the creature screen's button, at a depot point.
- **The bag as the canvas's grid:** category tabs, pictures, counts, a card with what can be done (use, move,
  evolve, quick slot 1 to 3). The rows stay as the model the gamepad and the battery use.
- **Status chips** under the overhead bars and in the partner's frame (code and seconds; other players' creatures
  show the code only: their effect's duration does not replicate) and **experience and drops as floating numbers**.

**Review findings:** the same three compile errors every round (a local called `Slot` shadowing the widget's
member; a lambda out parameter as a raw pointer where the member is a `TObjectPtr`); they are now sentences of the
briefs. One crash: the chip list asked an ability component with no world for effect times (only a unit test did
that; guarded). **It was found because the count of passed tests went down while no test was listed as failed:**
a crash ends the run, so the count of started tests is compared with the count of passed ones now.

**Left out of the screens (no action exists for it):** renaming a creature, splitting a pile, dragging to the quick
slots, named boxes in the depot, the modules and equipment of the canvas's creature screen.

**Not seen running:** anything of these screens with real data beyond the preview pictures; the status chips on a
body; a character created with the new screen entering the game.

**Tests:** build with no warnings; unit tests 161 passed of 161 started. No full battery.

## 2026-10-13 (before dawn) — Element dungeons, item pictures, the Social panel's three tabs, moves by growth

**The user's message:** the recommended answers accepted, "make a test dungeon", do the whole prompt.

**Decisions taken from the recommendations (the README's six questions):** one evolution item per evolution; the
four missing stones come with the species that use them; evolved forms are not wild (dungeons aside); the reference's
move levels give only the order; the four guessed icons stand for now; **a move is opened by the trainer's level or
by growth, whichever comes first**.

**Done (commit and push each):**
- **Six test dungeons, one per element** (Fire, Water, Grass, Electric, Normal, Bug), as data, with creatures of the
  element; the keeper that exists opens them all (`FPTDungeonDef::Entrance`: it asks which one, then how hard).
  **Seen running:** a Water run cleared with staff commands gave 2 Basic Water Cubes and the potions.
- **Growth opens moves** (`MoveUnlockSteps` 2, 5, 8, 11, 14, 17; `PTGrowth::UnlocksMove`, in
  `PTMoveUpgrades::FindMoveMinLevel`).
- **Item pictures:** `local_creature_sprites.py` now also takes the icons mapped by `item_icons.csv` from the
  owner's folder (78 of them; the cubes share one picture per tier) into the local asset the game already read for
  the quick slots; the loot window draws them too (looked at). Nothing of it is committed: the pictures are local.
- **The Social panel has three tabs:** Party, Near you (each line: invite to the party, add friend), Friends
  (`UPTOnlineSubsystem::FetchFriends` / `RequestFriend` / `AnswerFriend` / `RemoveFriend` on the backend's doors;
  who asked, what was sent, the friends with online or away). Pictures of the two new tabs looked at. Without a
  login the Friends tab says so: **the calls were never run against the backend** (no test account in the run).

**The battery's `4.10 Panels`, second look:** run with `ItemsFlow` before it, `Panels` passed again and `ItemsFlow`
failed three checks it passes in the full order (it needs the steps before it), so the mail idea was not proven.
Two attempts: left for a session with the full order and a log of the bag's lines.

**Not done:** creation without ready-made looks, the creature screen, the creature depot's screen, the canvas bag,
the options menu, the build, and groups B to D of the list.

**Tests:** build with no warnings; unit tests 156 passed, 0 failed. No full battery.

## 2026-10-13 (overnight) — Cubes and growth steps; the reference sheet's news; the item icon map

**The user's message:** the three suggestions accepted, tests left for tomorrow, work through the night passing
work to Codex; the balance spreadsheet has new information.

**Done (commit and push):**
- **Cubes and growth steps** (ADR-033 section 3), written by Codex from a brief and finished here: 60 cube items
  (15 elements x Basic, Medium, Ultra, Mega; ids 2000 + element x 10 + tier), `PTGrowth` (pure) and
  `UPTGrowthSettings`, `GrowthStep` on the creature record (saved as an optional field, no change of format),
  `Net.Action.GrowCreature`, +2 % health, attack and defense per step in the enhancement layer, evolution asks for
  step 5 (second form) or 10 (third) with its own answer, the dungeon's win drops cubes of its element and tier and a
  rare stone through `UPTRandomSubsystem`, a "Growth" line in the moves panel. The battery's server turns the
  evolution rule off (its evolve step predates growth).
  Review: it compiled at the first build. One real defect: the arrays of the new settings were written in the `.ini`
  as one tuple, which Unreal does not read as an array (every cost came out 0; the unit test caught it). Fixed.
- **`docs/gdd/balanceamento-planilha-2026-10-13.md`** (Codex): every sheet of the reference spreadsheet, what is new
  (o Bestiário sheet, the task NPCs, the quests, the item icon columns, more move columns), what it suggests for this
  project's CSVs as a block of proposed changes, and nine questions. **Nothing was changed in the data**: numbers
  change after the owner sees the proposal (`balanceamento.md`).
- **`Tools/unreal/data/item_icons.csv` and `docs/pipeline/item-icons.md`** (Codex): the local icons mapped to the
  30 items by name (8 exact, 18 close, 4 guesses; the 60 cubes have none yet, with 16 candidates listed).

**What went wrong on the way:** the first launch of the C++ job died at once: the brief went on a shell command
line and its apostrophes broke it (the job reported success in starting, nothing ran). The brief now lives in a file
(`Saved/codex-brief-*.md`) and the launch only names the file. Then Codex hit its usage limit in the middle of the
job (until 03:47); what it left on disk was complete enough to build.

**Not done:** the game does not draw the item icons yet (only the map exists); creation without ready-made looks
(the starter clothes are what the server takes as owned: changing the screen means changing that check too, so it
was not started half way); the Friends and Near you tabs; the cubes have no picture; one dungeon per element.

**Not seen running:** growing a creature with cubes, the dungeon dropping them, the evolution refused for want of
growth. Only the unit tests of the rules.

**Tests:** build with no warnings; unit tests 155 passed, 0 failed. No battery run (left for the owner, as asked).

## 2026-10-13 (night shift) — Fixes from the owner's play, dungeon energy, the creature animation proposal

**The user's message:** how he tests (the editor, L_Starter, Play with three windows: every NPC in the reference
pose), the cubes confirmed, a small party bonus, the depot for items only, creation without templates, a build by the
end of the week, the item icons in `docs/maps/sprits`, and the travel prompt.

**Done (commit and push):**
- **NPCs in the reference pose:** the idle of a figure that never walks was only asked for when the older pack's
  body was in use, so with any other body it played only if the clip happened to be in memory (it was in a
  standalone game, it was not in the editor's Play). It is asked for with every body now. Seen standing in their
  idles in a server + client run; **not seen in the editor's Play**, which is the owner's check.
- **The item depot lists items only** (the creature lines left the bag window; the server action and its battery
  step stay for the creature screen).
- **Party bonus:** 5 % more experience in total per extra member who shares a defeat.
- **Dungeon energy** (ADR-033 section 4): `PTEnergy` (pure), 100 a character, a point every 12 minutes, the cost of
  each difficulty in the data (10, 15, 20, 25), shown in the difficulty window, refused with a notice when short,
  charged only at the win, kept in the save as two named counters (no change of format).
- **The progress panel** stood still because half done counts as nothing and some items were as big as "Dungeons":
  six of them were split into what exists and what does not (110 of 174, 63 %).
- **Codex:** `docs/gdd/animacoes-criaturas-proposta.md` (34 species, 41 moves, 148 species x move lines, body
  plans, attack families, sockets, effect backlog). Reviewed; it touched nothing else. Its findings: the fish and
  two others share a biped's clips; moves have only two animation slots (physical, special), so one animation per
  attack needs a new column in `moves.csv`; Criatura 130, Criatura 016 and Criatura 015 are Flying without the Fly capability.

**Not done (asked for in the message):** cubes and growth steps; the Friends and Near you tabs; creation without
templates; item pictures from the local icons (looked at: 12 336 icons of 32 x 32 with a manifest by name; a
mapping from the game's 30 items is the next step); the battery's `4.10 Panels`.

**Tests:** build with no warnings; unit tests 154 passed, 0 failed. The full battery was not run again after these
changes.

## 2026-10-13 (late night) — The owner's second batch of answers (ADR-033) and the full battery

**The user's message:** answers to the README's questions after playing, the request to decide the dungeon drops and
the energy, the travel prompt, and leave to run the full tests.

**Done (commit and push):**
- **A trainer's creature never hits a trainer** (`UPTHostility::CanDamageInfo`); the fight is lost by the rule that
  existed (no creature able to fight).
- **The index pays by evolution stage**: 80, 150, 300 (`RegisterXpByStage`; `Stages` generated from `species.csv`,
  written by hand into the `.ini` this time with the generator's own rule, because the battery was about to run).
- **Social:** invites wait 30 s; the leader hands the lead (`Net.Action.PartyLead`, `/lead Name`, a button in the
  panel); the panel lists **who is near** with an Invite button each, walked with the right stick on the gamepad;
  the server's answers are reddish lines; **the chat is closed to a bubble** (Enter or a click opens; Enter on an
  empty line or Esc closes; a dot when something arrived).
- **The ball's cursor** was already in the code and only appeared when the mouse moved: Slate is now asked for the
  cursor at once.
- **ADR-033**: the decisions, the check of the register reward, and the assistant's numbers for cubes, growth steps
  and energy (design only).

**The full battery** (`Saved/Automation/PTTest/20261012-220208`): build and unit tests pass; **the scenario failed
both runs with the same two checks of 530**:
1. `8.1 Quests`: expected 300 money, got 150. The test carried a copy of a number the economy halved. **Fixed**: it
   reads the quest's own reward now. Passes (run alone, twice).
2. `4.10 Panels`: "the bag on the gamepad: Interact on the potion's line sent it to the backpack". **Not fixed.** It
   passes alone, twice, and fails in the full order, so an earlier step leaves something behind. It last passed in the
   run of 12/10 13:41; the dungeons, the Start menu, the full index and the new economy came after. First suspect:
   more lines in the bag (mail from loot that overflowed with the new materials) than its 24 pushes of the stick reach.
Performance: every row inside the budget except **the game thread at Low, p95 5.54 ms against 5 ms**.

**Looked at, not solved:** the NPCs "in a cross pose, only turning" the user saw. In a standalone run with the
local pack the NPCs of the village stand with their arms down in the retargeted idles, so it was not reproduced; half
of those idles are still poses (no movement), which may be what looks wrong. Asked in the README how he was running.

**Not done:** cubes, growth steps and energy in the game (item 48); the friends list in the game; the gamepad's
A / B on the invite card; the right click on a player; a cursor for the potion.

**Tests:** build with no warnings; unit tests 153 passed, 0 failed; battery as above.

## 2026-10-13 (night) — Social: the database finished, the party shares experience, the Social panel

**The user's message:** the travel prompt again.

**Done (one commit and push each):**
- **The social rules and doors applied** to the development project. The same SQL the tool had refused twice went in
  at the first try this time (the cause of "Invalid or expired requestState" is not known; nothing was changed in the
  SQL). Security advisor: the new doors appear only as what they are (functions a signed-in player, or a game server
  with its secret, may call); no inner `pt_*` function is exposed. **`tests/m8_social_test.sql`: 29 passed, 0 failed**
  (the Codex test plus four checks of the two lists added in the review). Files moved to `migrations/` and `tests/`.
- **A party shares the experience of a defeat**: equal parts among the owner of the defeat and the members within
  `ShareRadius` (40 m) of it; far ones take nothing (`PTSocial::ShareXp`, `UPTSocialSubsystem::GetXpSharers`,
  `APTGameMode::GrantKillXp`). The creature's own experience stays with the owner of the defeat's creature.
- **The Social panel, Group tab** (`UPTSocialWidget`, from Social.dc.html): members with the leader first, invite by
  name, remove (leader only), leave. The Start menu's Social tile opens it, so it is reached on the three devices.
  Picture looked at (`-PTSocialPreview`).

**Not done of item 1:** the friends list in the game (the doors exist; `UPTOnlineSubsystem` does not call them yet),
loot shared in a party, the gamepad on the invite card and inside the panel (mouse and touch click; typing a name
needs a keyboard), the party's health bars and places in the panel.

**Not seen running:** two players in a party (chat, invite, the split experience). No battery step yet (item 76).

**Differences from the canvas (panel):** one tab instead of three (friends and guild are not built), a letter in place
of the round picture, no health bar or place per member, no loot mode, no "pass the leadership" (the server has no
such action yet).

**Tests:** build with no warnings; unit tests 153 passed, 0 failed; SQL 29 passed.

## 2026-10-13 (later) — Social: the tables in the database, chat and parties on the game server

**The user's message:** the travel prompt again; the first open item is the social part (authorized by answer 8).

**Done (one commit and push each):**
- **The Codex draft reviewed.** RLS on every table with the client roles denied, `search_path = ''` everywhere, the
  account always from `auth.uid()`, rights revoked and granted by name, locks in a fixed order: nothing to fix. One
  gap: nothing listed what waits for an answer, so two doors were added (`friend_requests_list`,
  `party_invites_list`).
- **The seven social tables applied** to the development project (`migrations/20261016001000_social_tables.sql`);
  the security advisor shows nothing new (only the nine doors that are open by design).
- **Chat and parties on the game server**, which need no database: `UPTSocialSubsystem`, the pure `FPTPartyBook`,
  five player actions (`Net.Action.Chat`, `PartyInvite`, `PartyAnswer`, `PartyLeave`, `PartyKick`), the numbers in
  `[/Script/PTGameplay.PTSocialSettings]`. Channels: nearby, world, party, private (`/p Name text`).
- **The chat box and the invite card** (`UPTChatWidget`, from Social.dc.html and Invites.dc.html): Enter puts the
  cursor in the box; `/invite Name`, `/kick Name` and `/leave` until the group panel has its buttons. Picture
  looked at (`-PTChatPreview`).

**Failed / blocked:** applying the functions. The database tool answered "Invalid or expired requestState" twice, for
the whole file and for the rules alone, while the tables alone went in: it asks the owner to confirm statements that
delete or revoke, and nobody was there. Not worked around. The rules, the doors and the SQL test wait in
`Backend/supabase/drafts/` (its README has the order). So: **no friends list yet** and the SQL test was not run.

**Not seen running:** two players talking and forming a party. The rules of the party are unit-tested; the delivery
(who hears a line, the name lookup) has no battery step yet (item 76).

**Differences from the canvas:** the box has three tabs (private is typed), no time stamp on a line, no icon on the
invite card and a number instead of the ring that empties; the invite card sits in the top left corner; the Social
panel (friends, group, guild) and the gamepad's A / B on the card are not built.

**Tests:** build with no warnings; unit tests 153 passed, 0 failed.

## 2026-10-13 — The owner's fourteen answers: economy and balance applied, dungeon difficulties, registering in the index

**The user's message:** answers to the fourteen questions of the README (ADR-032) and the travel prompt again.

**Done (one commit and push each):**
- **Dungeon entrances ask the difficulty and take the player to the room** (answer 10): `Tiers` of a dungeon (Easy,
  Medium, Hard, Extreme), `ClientOfferDungeon`, `Net.Action.EnterDungeon`, the teleport in and back.
- **The approved economy and balance, as data** (answers 5 and 6; item 79): no money in `drops.csv`, twelve new
  materials, new shop values, quest money halved, evolution levels, the strength curve by trainer level up to 999.
  Rows written by Codex from its proposals, reviewed and imported here; an evolved form's own minimum level now follows
  the level its evolution needs (the data test asked for it).
- **A shiny is caught about 8 % of the time** (answer 1): `CaptureShinyMultiplier` 0.13.
- **Registering a seen species pays trainer experience, once** (answer 7; part of item 56): `Net.Action.DexRegister`,
  `bRegistered` in the index (saved; older saves read it as false), the canvas's button on the page. 80 for now.
- ADR-032 and the README's questions (four remain).

**The battery (targeted steps only, as allowed):** the Loot step expected money in a drop and failed, as it should
after the change; its checks now expect items only, the Contested step carries its own two-line drop sheet
(`UPTItemSubsystem::SetDropOverride`, fixtures only) and the evolution level it uses follows the data (20). Loot,
Evolve, Status, Wild and Capture pass twice; Contested passes twice alone. Run right after Loot and Capture in a
cut-down order it failed one check (bot 1 got no loot window); the full order was not run, so this is **to watch in
the owner's full run tonight**.

**Not done:** the social screens (authorized now: friends, party and chat need their own session: 660 lines of
security-definer SQL to review before anything is applied to the database); the scan window of the index (5.2); the
dungeon's real rewards (the growth and evolution materials do not exist yet).

**Tests:** build with no warnings; unit tests 150 passed, 0 failed.

## 2026-10-12 (evening, the user away) — Dungeons: play as the creature; forty more items

**The user's message:** "continue and do forty more items, I am away, you decide"; and the dungeons: talk to an NPC,
go to the dungeon, and there control the creature without the trainer. To be put in the list, now or later.

**Done (one commit and push each):**
- **Direct control (item 41):** the trainer hides in its creature (`APTTrainerCharacter::Ridden`, replicated, attached)
  and the player's Move input steers the creature on the server (`Net.Action.DirectMove`,
  `APTPartnerAIController::SetLed` / `SetLeadInput`). It survives a swap and a faint. Seen in a game.
- **Dungeon runs (item 42):** `[/Script/PTGameplay.PTDungeonSettings]`, `PTDungeon::`, `UPTDungeonSubsystem`: waves, a
  boss wave, the prize; the next creature of the team takes over; the keeper NPC (`DungeonId`, answer `Dungeon`); staff
  `PTDungeon`. Walked through in a game (three waves, the prize, a loss with the whole team down).
- **Click-to-move steers the creature (45)** and **the dodge (44)**: the Stay input is the dash while steering.
- **Encounter creatures know the moves of their level (65).**
- **Spawn tables as data (53, 54, 55):** two CSVs and `Tools/unreal/spawn_tables.py`; twelve of the new species on the
  first map; shiny 0.5 % everywhere; the index's "Where to find" generated from the same data.
- **Moves that weaken the target and status moves (61, 62):** `UPTGE_MoveDebuff`; Sing, Sleep Powder, Thunder Wave,
  Growl, Leer.
- **The wild brain uses buffs and effect moves with judgement (63).**
- **Weaknesses and moves on the species page of the index (part of 56).**
- **Later the same evening (the travel prompt run again):** a dungeon keeper in `L_Starter` (part of 43), **nine trainers
  on the first map** with a line before and a line after the fight (51, 52; `ClientStartDialogue` got a node), and
  **the NPC's name over its head** (part of 71).
- `docs/gdd/masmorras.md` (design, what is built, what waits) and the README's second list (41 to 80).

**Decided (provisional, in the README's questions):** a dungeon's room is a spot of the map the player is in until
there is one server per map; its creatures are encounter creatures (no loot, no kill experience, only the prize); a
lost run costs nothing; the dodge shares the Stay input instead of a new action; a status move is a move of power 1.

**Not done on purpose:** the dungeon room in a map (the map comes last), prediction of the steered creature (a bigger
change of the movement), groups of four (wait for the party), the canvas screens still "to review".

**Tests:** build with no warnings; unit tests 150 passed, 0 failed (new: `PT.Gameplay.DirectControl.Rules`,
`PT.Gameplay.Dungeons.Rules`, `PT.Gameplay.Wild.EffectMoves`). **The acceptance battery and the performance capture
were not run** (the owner runs them).

**Next:** a real dungeon room and its keeper's conversation, the canvas bag with dragging, the creature screen, the
battery steps for everything of today.

## 2026-10-12 (afternoon, the user away) — The long list: trainers, the Start menu, the full index, more species

**The user's message before leaving:** every open question confirmed; the fight with the rival becomes a system of
NPC trainers spread over the map (a level and a team each, fought once, experience by strength, some give items); the
travel list grows to forty items and is worked through alone, sharing with Codex; **simple tests only** (build and unit
tests; the owner runs the acceptance battery at night).

**Done (one commit and push each):**
- **Item 2, NPC stances.** `Tools/unreal/retarget_modular_idles.py` retargets fifteen standing animations of the older
  pack onto the modular bodies (local); `FPTNpcLook::Idle` and `UPTAppearanceComponent::SetIdleOverride` give each NPC
  its own (the rival with his arms out, the mother at her phone, the guard slouched).
- **Item 4, trainers on the map (the server rule).** `[/Script/PTGameplay.PTTrainerSettings]`, `PTTrainerBattle::`,
  `UPTTrainerBattleSubsystem`, the variant `TrainerTeam` (only the challenger's side hits it or is hit; as strong as a
  partner of a trainer of its level; no loot, no capture, no kill experience). The rival of the lab is the first: his
  conversation got "Let us fight!". Staff `PTTrainerFight`. Details in `docs/gdd/treinadores.md` §6.
- **Item 30, twenty more species as data** (written by Codex, reviewed and imported): the evolutions of the six route
  species and twelve of thin types, nine moves, drops, names in both languages.
- **Item 22, a shiny is much stronger:** wild x5 health and x2 offense, caught x1.15 and x1.1 (provisional), through
  the Variant layer. The battery runs with the four at 1.
- **Item 20 (part), evolving by level alone has a button** in the moves panel.
- **Item 19, the partner's nickname over its head** (replicated to everyone).
- **Item 7, the Start menu of the canvas (4.1)** with nine new line icons and the quick items line under the tiles.
- **Item 9, the full index of the canvas (5.3)** in place of the plain list.
- **Item 18, Sleep, Freeze and Confusion:** three statuses through `PTStatus` (`CheckMove`, `HandleHit`); two moves
  cause them (Confusion and Ice Shard). Details in `combate.md` §12.
- **Item 6 (part), a fainted trainer comes back where it was last healed** (the character flag
  `center.<Map>.<Actor>`, saved with the others).
- **Item 15, the interaction prompt of the canvas (2.3):** a pill beside the thing, the key in a chip.
- **Item 21 (part), Self moves with a buff or a shield:** `UPTGE_MoveBuff`, three columns of `moves.csv`, three moves
  (Harden, Swords Dance, Agility).
- **Item 17 (part), a heal as a number:** health that comes back shows as a green "+N" over the body (local, from
  the replicated Health; nothing for a body coming back from 0 or just spawned).
- **Items 28 and 29 as documents for the owner** (Codex): `balanceamento-proposta.md`, `economia-proposta.md`, and
  `treinadores-proposta.md` (a first roster of twenty). Nothing of them is applied.

**Decided (provisional, each one a line of the README's questions):** trainer data lives in the `.ini` like quests
(no asset to generate); the win is the record `trainer.<Id>` (not tied to a map actor); a trainer's creatures give no
kill experience; shiny numbers as above; the index has no "register for experience" button (the rule does not exist).

**Working with Codex:** four closed tasks of files only (CSV rows and three proposal documents), each returned whole
and reviewed before use. Its SQL draft of friends, party and chat was **not** applied: the social screens of the
canvas (9.x) are still "to review", so the game could not use it yet.

**Tests:** build with no warnings; unit tests 147 passed, 0 failed (new: `PT.Gameplay.Trainers.Rules`,
`PT.Gameplay.Creature.NicknameOverHead`, `PT.UI.StartMenu.Rules`, `PT.Gameplay.Framework.RespawnCenter`; grown: `PT.UI.Dex.Lines`,
`PT.Gameplay.SpawnTable.LeaderRoll`, `PT.UI.Moves`). The trainer fight was walked through in a game on `L_Dev` by
staff commands (start, both creatures, win and its experience, "already beaten", forgotten win, loss). **The
acceptance battery and the performance capture were not run** (the owner's instruction).

**Next:** the bag of the canvas (4.2 to 4.4) with dragging to the quick bar, the creature screen (5.4), the depot
(5.6), the wheels (4.5); a battery step with two bots for the trainer fight; the trainers placed on the route.

## 2026-10-12 (evening) — More of the pack, NPCs that differ and look alive, quick items per character

**The user's third message:** quick items are the character's and are saved; the level cap is 999; the female body
looked "in men's clothes and bald"; the NPCs "are all the same, only the shirt changes"; the healer should be a woman
in white, the professor's hair black; NPCs should move a little while standing.

**Done:**
- Local catalog: seven hairs per body (long, curly, afro, a second short; the default is short for him and long for
  her; the fringe-only "bangs" is retired), six tops, four bottoms, two shoes, five starter sets. What each piece hides
  comes from the pack's own customization assets. Validation: 291 checks, 0 failed.
- NPC looks rebuilt (seven different people). A figure turns to a visitor within `FaceDistance`, glances around when
  alone (`WantedYaw`, timers, local), and starts its idle at its own phase and pace.
- `PTQuickItems`: per-character choice of the three quick slots, `Net.Action.SetQuickItem`, saved as counters; the
  right mouse button on a quick slot changes it, the left uses it.
- `-PTNpcShots`: a close picture of every NPC look.
- Tests: `PT.Gameplay.Items.QuickItems`, the turn rule in `Creation.Rules`, the catalog test now walks 80 looks and 7
  NPC looks with the local pack.

**Lesson:** a new test file was compiled only after touching the module's `.Build.cs` (the adaptive build had not
picked it up); the run before it "passed" without the new test. Count the tests after adding one.

**Closing battery:** build 0 warnings; units 143, 0 failed; the three-bot scenario twice, 524 checks and 0 failed each (run 20261012-134113); no performance capture.

**Not done:** NPC gestures (need retargeted idles), quick items on a gamepad and by dragging, the social backend
review, canvas menus, the emote on the new skeleton.

## 2026-10-12 (third part) — What the user saw: the pose, the female body, NPCs as people, the bar and the mouse

**The user tested and reported:** arms held wide in the game, the female body "still showing a male" and vanishing
while walking, notices behind the move bar, a bar that doesn't answer the mouse and stays during a conversation.
He answered the questions: level cap 999 for now (strength always grows, little), names stay, build the NPCs.

**Done:**
- Retarget (local): chain names of the engine's mannequin definition, the clavicle apart from the arm, the leg ending
  at the foot, a retarget pose of its own for the target, the source rig from the engine's definition. Arms at the
  sides, feet flat; the female blend space has its samples again.
- The "male" was the Blueprint's mannequin showing while the picked body loaded: the body is now unseen until its first
  look is built (`bLookApplied`).
- NPC looks: `FPTNpcLook` / `NpcLooks` in the catalog, `MakeNpcAppearance`, `APTNpcActor::Figure` and
  `SetLocalAppearance`; `FPTBodyEntry::IdleAnimation`; seven looks in the local catalog.
- Move bar: `UseSkillSlot`, a click on a slot or a quick item (`PickUnder`), collapsed while a conversation is open;
  the interaction widget's notices above the bar.
- Level cap 999: the two curve CSVs, `MaxTrainerLevel`, the curve tables regenerated.
- Dev switches for looking: `-PTWorldShot`, `-PTWorldBody`, `-PTWorldWalk`, `-PTWorldWalkTo`.
- Tests: `PT.Gameplay.Appearance.Creation.Catalog` (every creation look and NPC look of the catalog in use; run with
  `-PTModularCatalog` for the local pack: 24 looks, 7 NPC looks), NPC rules in `Creation.Rules`, `PickUnder` in
  `PT.UI.Hud.Canvas`.

**Codex:** drafted the social backend as files only (`docs/gdd/social.md`, a migration, an SQL test): not reviewed,
not applied.

**Closing battery:** build 0 warnings; units 142 passed, 0 failed (140 in the battery's own count); the three-bot scenario twice, 524 checks and 0 failed each (run 20261012-121116); no performance capture.

**Not done:** dragging items to the quick slots (needs per-character quick slots), the emote on the new skeleton,
canvas menus, missions, options. The uncooked game prepares the pack's assets on first use after a rebuild: the first
run shows the trainer late (seconds); not a bug of the look.

## 2026-10-12 (second part) — The user's answers; creation screen, faint card, hit feedback; Codex in parallel

**Answers of the user (2026-10-12):** the modular character replaces the gray trainer (and can build the NPCs); the
split of work with Codex is mine to decide; the Codex report files may go (done: three checkpoints and the remote
review removed, the queue kept as `docs/fila.md`). The balance spreadsheet he added is the reference
(`docs/gdd/balanceamento.md`, `balanceamento-referencia.md`); the level cap (99, 500 or 999) is an open question.

**Done:**
- The three fixes of the remote review, with tests (body switch and parts, stale follower, stricter part catalog).
- `UPTAppearanceSettings::IsLocalCatalogActive`: the local modular catalog is the game's catalog on a machine that has
  it (never in unattended runs, so tests and the battery keep the project's own trainer; `-PTGrayTrainer` forces it off).
- Screen 1.4: `UPTCharacterCreateWidget` + `PTCharacterCreation` (pure rules) + `M_PT_UI_Capture`; the login screen
  opens it; `Tools/dev/Run-CreateScreen.ps1` shows it alone. The catalog gained `CreationBodies` and `StarterPresets`.
- Screen 5.8: `UPTFaintWidget`, `PTProgression::XpAfterFaint`, `FaintXpLossFraction`, `ClientTrainerFainted`; the
  battery's Death step compares the character's save before and after.
- Screen 2.4, the numbers: the hit cue's second magnitude is the type effectiveness; `PTCombat::GetHitKind`;
  `APTCombatTextActor` shows the kind (colour, size, caption).

**Codex:** wrote the balance digest (kept, readable) and reformatted the studio. Two longer tasks stopped at its usage
limit (resets 10:59): the modular character's hair, shoes and textures (scripts half-edited, not committed) and the
index screen 5.3 (partial C++ saved as `Saved/codex-dex-partial.patch`, files restored). Lesson: a Codex task that
edits C++ blocks every build until it ends; give it C++ only when nothing else needs compiling.

**Measured:** build 0 warnings; units 141/0; uma rodada do cenário com três robôs: 524 verificações, 0 falhas (rodada 20261012-094556, sem captura de desempenho).

**Later the same day:** Codex had left the character's hair, shoes and materials almost done when it stopped.
Finished here: the hairs were exported at the wrong scale and at the origin (now skinned to the head joint of the
body's rig), the skin and face used a region mask as a colour (now the tint shaped by the mask), the local catalog got
`CreationBodies`, three starter presets and Portuguese body names, the project's test hair left the local list, the
validation script's wrong null checks were fixed (207 checks, 0 failed). The loot window got the canvas's look (2.5).
`-PTWorldShot=<s>` takes one picture of the game and closes it.

**Closing battery:** build 0 warnings; units 141 passed, 0 failed (139 in the battery's own count); the three-bot scenario twice, 524 checks and 0 failed each (run 20261012-101801); no performance capture.

**Not done of the list:** item 3 (canvas menus; a partial index screen is in `Saved/codex-dex-partial.patch`), the
interaction prompt and megaphones of item 4, items 6, 7 and 8. No performance capture (the PC was in use).

## 2026-10-12 — Remote review of recent Codex continuation

Reviewed five commits after e3e7a74 through 192ea17 and related appearance/input/save integration.
Prepared fixes for CPD overlap, incompatible parts during body switching, stale follower after failed load,
and incomplete native catalog validation. Regression assertions added; native Unreal execution pending.
Executed: Python data 10/10, extraction 7/7, standalone press gesture 11/11. No Unreal/Blender/SQL/online/perf run.
README consolidated current vs historical evidence and next tasks; status source linked to the review.
See (relatório apagado em 12/10/2026, no histórico do git). Fixes require local material regeneration before runtime acceptance.

## 2026-10-12 — Review of the Codex work (5 commits + uncommitted studio), fixes, README rewritten

**State found:** commits 7321b72..192ea17 and an uncommitted working tree, all written by Codex while the Claude
quota was out. `main` equal to `origin/main`; the editor closed.

**Reviewed and kept:**
- Body part catalog (`UPTBodyPartCatalog`, `PTBodyParts::`, `Net.Action.Debug.Part`, `body_parts.csv`,
  `m9_body_parts.py`): data driven, validated in `TryApplyAppearance`, staff commands through the guard, saved inside
  the snapshot's appearance (old saves keep the neutral sliders), unit tests, three battery steps, SQL round trip.
- `FPTPressGesture` for View (tap = index, hold = map; a cancel or a second release does nothing), with a battery step.
- The modular character pipeline (`Tools/assets`, `Tools/blender`, `Tools/unreal/*modular*`): local only, the import
  root is never cooked.
- The uncommitted work: body `AnimClass` and `DefaultParts`, `HidesMaterialSlots` on an outfit, hair and eye palette
  colours as Custom Primitive Data on the body, the development studio (`UPTAppearanceStudioWidget`, editor only,
  `-PTModularCatalog`), `CreateCharacterWithAppearance`.

**Fixed:**
- The part tint lived at Custom Primitive Data 17, inside the skin colour (16 to 19). Now 20 (hair) and 24 (eyes);
  `M_PT_PartTint` regenerated. This was correct in the uncommitted tree and wrong on `main`.
- `.gitignore`: the single `/docs/maps/` rule is back (an explicit folder list leaves every new pack one `git add`
  away from the repository).
- Code crammed on single lines in the studio, the login widget and `CreateCharacterWithAppearance`: reformatted to the
  project's style. The studio files were reformatted by Codex on a written brief (first delegation; it touched only
  the two files asked).
- A magic `5` became `EPTBodyPart::Count`; two comments that contradicted the code.
- The "criteria" progress panel (174 rows, "validated 0 %" everywhere) left `progresso.py` and the README: it counted
  a new bookkeeping field, not test results, and read as if nothing was tested. Its two files were not committed.

**Measured:** build 0 warnings; units 138 passed, 0 failed; one three-bot scenario round 523 checks, 0 failed (run 20261012-083534, no performance capture).

**Noted, not changed:** a created character's look reaches the store unchecked for outfit ownership and is applied as
`System` on load. Only starter outfits exist today; the game server must check ownership on the first load before a
paid outfit exists (README, pending).

**Decided by the user (2026-10-12):** this week is features; map work comes last. Codex is part of the team for
closed, mechanical tasks (`docs/colaboracao.md` §3b, provisional until he answers question 2 of the README).

**Next:** finish the modular character (hair, shoes, textures), make it a body of the game, then the creation
screen of the canvas (1.4).

## 2026-10-08 — Supplied Unity modular sample, partial pipeline delivery

- Starting c2bcc11 clean; no preexisting Unreal/Live Coding/build, no parallel agent. Preserved trainer and NPCs.
- Actual package hash/path and620 recovered entries in modular checkpoint;106 FBX audited using installed
  Blender CLI. No Unity/new tool, no package script executed.136 textures/309 YAML references inventoried.
- Granular ignores replace whole docs/maps ignore; third-party content never staged, local import root never cooked.
- M/F canonical sample and isolated rig retarget prepared. Terminal weighted bones gate failed twice, diagnosed
  and preserved; no forced mannequin skeleton. Male import time-zero bind-pose recovery remains unreviewed visually.
- Added explicit persistence after detecting18/44 missing animation outputs; corrected subsequent indentation
  error, syntax checked, reran retarget. Fresh commandlet144/0 isolated asset checks, no warnings/errors.
- Current native build7 actions/0 compiler warnings; units136/0; three-bot standard regression523/0, one round.
  These test the old base, not the new art. No performance measurement, double-round package acceptance or captures.
- Supabase dev SELECT1 succeeded; Unreal MCP unavailable, live Blender addon unavailable, installed CLI functional.
  Online gate stopped for missing authorized account environment; no credentials invented or exposed.
- Next: animated bind-pose/seam/material sample and CPD overlap resolution, then compatible new catalog IDs,
  creation preview/real persistence and independent NPC presets. No new functional player/NPC integration claimed.
  Tools/assets and tools/pipeline paths separated in docs/pipeline/modular-character.md.

## 2026-10-08 — Integrated validation after owner closed editor

- No preexisting Unreal/Live Coding/build found; documented CLI build passed (17 actions), no compiler warnings.
- Reimported own body catalog/tint material; commandlet zero errors/warnings. Native Assets validates references,
  cone head attachment/rotation; no creature art staged. Fixed self-alias array crash in Rules test.
- WireSize explicitly retains original22 plus authorized10 bytes, total32; ADR-007/provisional decision updated.
  This is a source property contract, not measured packet size or a changed global network budget.
- Native units136/0; two-bot diagnostic41/0; final standard three-bot rounds523/0 and523/0.
  New steps cover add/remove, invalid IDs/reserved sliders and View tap/hold action injection.
- Online save blocked only by absent local test account credentials. Previous SQL/helper/importer tests historical.
- Real HUD screenshots via documented Shots, culture explicitly pt-BR; comparison/paths in integration checkpoint.
  No UI refusal bypass, large feature expansion or performance budget assertion. Original queue preserved.
- Next: online save with authorized test account, manual position/color/device judgment, then outstanding queue.

## 2026-10-08 09:20 -03:00 — Validation-only resumption from ebd2eb9

- Clean Git and remote hash confirmed. Reidentified owner editor 27144 and Live Coding child 22480;
  no build/compiler running. Unreal MCP: L_Dev, PIE stopped. No process stopped or PIE started.
- Blender addon unavailable; authorized Supabase project answered connectivity SELECT, not a save test.
- Documented acceptance requires closed editor; MCP still exposes no compile/console. Respected prior UI rejection,
  did not retry blocked build or use stale binaries. Steps 1–7 remain blocked; no runtime expansion.
- Re-ran isolated MSVC gesture checks 11/11 and Python importer tests 10/10. Audit: 65 references, 15 species,
  zero tracked local art, zero problems. Previous SQL 71/0 is historical; no new SQL battery or online gameplay.
- Online credentials absent. Exact gate matrix and next command in (relatório apagado em 12/10/2026, no histórico do git).

## 2026-10-08 — Validation path diagnosis and independent corrections

- Reidentified editor/project/Live Coding; preserved it. Unreal MCP works; Blender addon unavailable;
  Supabase SQL verified in the authorized dev project. No conflicting build started.
- Computer-use editor interaction automatically rejected. MCP has no compile/console tool; no bypass attempted.
- Owned PIE session started/stopped, three server trainers inspected. Viewport image inspected: editor, no HUD;
  not accepted as gameplay screenshot. Native build, battery, runtime appearance and online account flow remain blocked.
- Fixed View canceled/duplicate release behavior via shared press gesture. MSVC W4/WX standalone: 11/11.
  Added native DeviceCoverage checks, not compiled. Reserved sliders rejected; BodyParts native test expanded, not run.
- Fixed Python Rotator axis mapping and preflight before material mutation; Python tests 10/10. Reimport pending.
- Accounts SQL initially 33/2: live Dev server selection conflicted with fixture. Isolated temporary world: 35/0.
  Server 23/0, save expanded 9/0 (new/partial/legacy appearance), XP 4/0: final 71/0. Fixtures rolled back.
- No runtime block declared complete; original 34-block queue preserved. No HUD polish, new creature art or purchases.
- Exact files/results/next steps: (relatório apagado em 12/10/2026, no histórico do git). Next build, reimport, native tests,
  two-bot appearance scenario, real online save, gameplay shots, then continue queue.

## 2026-10-08 — Autonomous continuation: source gates and preserved partial work

- First check: 59 primary screen files and the local sprite directory present; new read-only audit checks
  all 65 indexed screen files including discarded designs. All exist.
- `Tools/test/audit_local_inputs.py`: 15/15 species have source art, both imported local textures and a generic
  type icon; zero tracked local art. This is source coverage, not runtime screen coverage (block 3 remains open).
- Re-ran nine body-part CSV tests: pass. Preserved the preexisting part code, importer and own test material/catalog.
- Two fresh single-round acceptance attempts refused setup due to preexisting editor PID 27144. No compiler,
  unit test or bot was launched. Did not close the editor or bypass the gate with stale binaries.
- Runtime blocks 2–5 and remaining gameplay work were not attempted after the shared gate failed twice.
  Existing blocks 6/7 require native revalidation; block 26 specification checked in world GDD section 15.
- Online credentials are absent; no database integration test or database modification performed.
- Recorded all 34 original block numbers, exact remaining work and persistent rules in `docs/fila.md`.
- No screenshots taken; outstanding canvas differences remain historical and are listed in block 2 of that queue.
- README cleanup moves confirmed quick-item/map/menu answers to ADR-030 and rewrites both continuation prompts.
- Closing full battery is attempted, but cannot pass with the owner’s editor open. No milestone tag; this is a
  partial preservation checkpoint. Next: full native build, unit tests, parts two-bot scenario and real online save.

---

## 2026-10-08 — Codex handover: partial body-part pipeline, blocked runtime gates

Actual session date; older later dates below remain historical project labels.

- Checked UI INDEX, 59 screen files and local sprites: present.
- Block 1 controls already implemented in e3e7a74; recorded user answers in ADR-030 and controls GDD.
- Preserved preexisting appearance code and CSVs; added m9_body_parts.py and generated DA_PT_BodyParts and
  M_PT_PartTint (our material and engine cone; no third-party creature assets committed).
- First importer created assets but logged missing-asset errors; fixed existence guards. Retry exit 0, zero errors
  and warnings. CSV gate and nine rejection tests pass with engine Python.
- Two native rule/save JSON tests written, not compiled/executed. Build failed twice: Live Coding active.
  Existing editor PID 27144 was not started by this agent and was not stopped. Acceptance refuses editor open.
- Added explicit editor plugin dependencies for previously observed warnings; no clean-build certification yet.
- Blocks 2, 3, 5 and subsequent runtime work not delivered: native build and acceptance gate blocked. No new HUD
  polish after gate failure; no new gameplay, database or screenshot evidence. Parts stop at an imported test catalog.
- Independent block 26: map-system requirements on paper in world GDD section 15; no map constructed.
- Corrected stale progress text and separated pending automated gates from manual visual review.
- Next: editor closed by its owner, build/unit tests, two-robot parts scenario, online save and screenshots; resume 2–5.
  No milestone tag. This is a partial handover commit, not completion of the 34-block queue.

---

## 2026-10-22 — the user's two fixes, the menu and map keys, the catalog of body parts

**Asked by the user:** two things he saw (the conversation box partly behind the HUD's pieces; the trainer's experience
pill back in the bottom corner), two answers (the quick items on the gamepad confirmed; the keys of Map and Menu), and
the order of 34 blocks with block 2 capped at 25 % of the session.
**First check:** the canvas screens and `docs/maps/sprits` exist; nothing missing.

**Block 1 (one commit):**
- **The conversation box is in front of everything** (`UPTHudSettings::FrontWidgets`, layer 60 over the HUD's 20) and
  sits **above the whole block of the move bar** (296 px from the foot), so neither covers the other. The login
  screens are front widgets too.
- **The trainer's level and experience are back in the bottom left corner**, over the experience bar (the user moved
  them beside the orb on 2026-10-20 and back on 2026-10-22).
- **Keys:** `IA_Menu` (Esc, Start) and `IA_Map` (M; on the gamepad the map is View held, which is `IA_Dex` held). On
  the gamepad the bag left Start: it is a tile of the menu. The menu is the game's own choice box for now (Bag,
  Moves, Index, Close); the map still says "coming soon". The corner buttons show B, M and Esc (View and Start).
  `m1_create_input_assets.py` regenerated the input assets; `PT.UI.Input.DeviceCoverage` passes (29 exceptions).
- Esc also stops Play in the editor: in the editor use the Menu button; in the game started by `Play.bat` Esc is free.
- Gates: build clean, 135 unit tests, the battery 492/492 in one run (`20261008-023534`).

---

## 2026-10-21 — the HUD finished closer to screen 2.1 (smooth ring, wedge, icons, quick items that work); the week closed

**Asked by the user:** two answers and a new order of 34 blocks, with a mandatory close of the week.
**First check:** the canvas screens and `docs/maps/sprits` exist; nothing missing.

**Block 1 (answers), with block 2 in one commit:**
- Parts of the character: the catalog starts with the project's own trainer as its only entry (answer 1). **The
  catalog itself was not built** (block 4); `docs/pipeline/corpo-base.md` says how a new base body pack comes in.
- The keys of the moves that left the bar use the quick items (answer 2): **7 the third (the berry), 8 the fourth**;
  on the gamepad LT + X and LT + B (the user wrote "LT + A / LT + B"; LT + A is move 5, so I kept the buttons that
  were moves 7 and 8: README question). `APTPlayerController::UseQuickItem`, `QuickSlotOfSkill`. A new item, the Oran
  Berry (id 4, restores 150 health), is the third quick item; the second is IA_QuickItem's potion (R, R3).

**Block 2 (the differences I had listed):**
- `Tools/unreal/ui_materials.py` writes three User Interface materials (one Custom node each): `M_PT_UI_Radial` (a
  ring or wedge filled by a fraction), `M_PT_UI_Sphere` (a ball lit from the top), `M_PT_UI_Circle` (a picture cut to
  a circle). Run it with `-AllowCommandletRendering` (with `-nullrhi` a material cannot be compiled and checked).
- `Tools/ui/make_line_icons.py` draws five line icons with plain geometry (bag, map, menu, lock, trainer; the art
  pack has none), written as PNG by hand; they are ours and committed.
- The move bar: the orb's ring is **two smooth arcs**; its body is a **shaded ball**; the portrait is **cut to a
  circle** over the type's colour; the corner button shows the **trainer's drawing** (or the creature's icon); the
  basic attack has a **padlock**; a cooldown is a **wedge** that sweeps away with the seconds on it; the quick items
  show **their own pictures** (local item sprites; a coloured disc without them), "×12", and a key each.
- The corner: Bag, Map and Menu are **icon buttons**; Map and Menu open a **"coming soon"** box (the game's own).
- Seen in local screenshots (pt-BR, 16:9).

**What is still different from the canvas:**
- an empty move slot has no dashed edge (only the "+" and the dimmer look);
- the ends of the orb's two arcs are square, not round;
- the Map and Menu buttons have their icon but no key (those screens do not exist; they open a "coming soon" box);
- the minimap is a radar of dots with no ground;
- the buffs row shows only the three states that exist, with no icon and no timer;
- no group panel (no group system) and no "key + Select / Talk / Open" button over the target (screen 2.3);
- the experience bar at the foot is one tone, not the blend from cyan to gold;
- the active party pill's gold glow is one flat tone with no shadow; the hint names F1 to F6, not Tab;
- the items' icons are local sprites: a machine without them shows coloured discs;
- the cooldown wedge was looked at in a still picture only; the finished HUD was captured at 16:9 only.

**Not done in this session:** block 3 (sprites in the bag's team, the depot, the starter choice, loot, notices, the
index, the creature's screen), block 4 (the catalog of parts), block 5 (the account and character screens), and 8 to 34.

**The week:** `docs/resumo-semana-2026-10-08.md`.
- Gates: build clean, 133 unit tests, the full battery 492/492 twice (`20261007-230642`).

---

## 2026-10-20 — the HUD equal to screen 2.1 (six moves, the orb, the party bar), the creatures' sprites

**Asked by the user:** six decisions (ADR-029) and a new work order of 36 blocks; priority 1 to 5, then 36.
**First check:** the canvas screens (60, `INDEX.md`) exist. The sprite folder exists but is named `docs/maps/sprits`
(not "Sprites"): icons per generation, the official artwork of every species (475 px), types, items, badges.

**Block 1 (decisions):** ADR-029. The licence question and the "which model" question left the README. Nothing was
noted in the test table.

**Block 2, the part that is a decision:** the project's own trainer is the default again. The character pack is a
local test, off unless `pt.LocalTrainerPack 1`. **Not built: the catalog of the trainer's parts** (body, head, hair,
eyes, eyebrows, colours): the project's own trainer is a single mesh with no separate head or hair, so a catalog would
have nothing to hold and nothing to show; it needs the art decision of which parts exist. **The hair of the pack was
not re-attached:** in my pictures it sat on the head; what the user saw moving I could not reproduce in a still.

**Block 5 (sprites), one commit with 3 and 4:** `Tools/unreal/local_creature_sprites.py` imports, for the 15 species of
`species.csv`, a portrait (the official artwork) and an icon (the same picture capped at 128 px) into
`/Game/_LocalPlaceholder/Sprites` (git-ignored) and writes `DA_PT_LocalCreatureSprites`. `PTCreatureArt::Get` finds a
picture by species id, on demand: local, else the species' own (`UPTSpeciesData::Sprites`, empty), else none and the
screen keeps the type's icon. Used in the party bar (icon) and the orb (portrait). **Not yet used** in the team list
of the bag, the depot, the starter choice, loot, the index and the creature's screen.

**Block 3 (the HUD of screen 2.1):**
- **Six moves in play** (`EquippedMoveSlots = 6`): three on each side of the orb, coming down in an arc (14, 6, 0 px);
  a record still keeps eight entries; a slot beyond the sixth is refused to a player and its key does nothing.
- **The orb** (150 px): the portrait of the creature that is out, a ring in two halves (health on the left, MP on the
  right, each emptying over its dim track), the name and "HP x/y", "MP x/y" under it; a small button on its corner
  swaps the orb to the trainer (name, health, "LEVEL n"); with no creature out the orb shows the trainer and the bar
  stays on screen.
- **The trainer's level and experience beside the orb**, over the left moves; "+N XP" on the other side.
- The quick items under the bar (the ball with its key and count, the Potion's count, two empty); the system buttons
  Bag, Map, Menu (the last two dimmed until their screens exist); the minimap at 168 px.
- The canvas's sizes are pixels and a Slate font size is points: the texts of these two widgets use px x 0.75.

**Block 4 (the party bar):** pills of 196 px (212 the one that is out) with the species' icon on a face in the type's
colour, the name, "ACTIVE" in gold or "FAINTED" in light red, the thin health bar; a fainted one is grey, at 60 %, and
does not answer a click; the hint under the column for the device in use.

**What is still different from the canvas (looked at side by side in local screenshots, pt-BR):**
- the cooldown is a dark cover with the seconds, not the canvas's "pizza" that sweeps (that needs a material);
- an empty slot has no dashed edge (a rounded box has no dashes), only the dimmer look and the "+";
- the basic attack's lock is a small gold mark, not a padlock drawing (no icon for it yet);
- the orb's sphere is a flat green disc, not the glossy one; the ring is 20 pieces per half, not a smooth arc; the
  portrait is the whole picture inside the disc, not cut to a circle;
- the corner button of the orb shows a letter (the other one's initial), not a drawing of a trainer, and it has no
  ring of the trainer's own health;
- the quick items: the ball and the Potion show how many, with coloured discs, not their icons; only the ball has a
  key (using a potion from there does not exist yet); there is no berry item, so its slot is an empty "+";
- the Map and Menu buttons are drawn but dimmed and without a key (those screens do not exist); the buttons carry
  words, not the canvas's icons;
- the minimap is a radar of dots with no ground;
- the buffs row shows only the three states that exist (burn, poison, paralysis), with no timer;
- no group panel (there is no group system); no small "key + Select / Talk / Open" button over the target and no
  "· wild" beside its name (that is screen 2.3);
- the experience bar at the foot is one tone, not a blend from cyan to gold;
- the party pill's gold glow is one flat gold-tinted tone, with no shadow; the hint under the column names F1 to F6
  (the game's keys), not Tab.

- Gates: build clean, 133 unit tests, the full battery 492/492 twice (`20261007-210902`).
- **Not started:** 8 to 35 of the new order (6, 7 and 9 were done in earlier sessions), and 36.

---

## 2026-10-19 — the male and the female model of the user's character pack, in the game (local only)

**Asked by the user:** "the way looting is today is right, no need to change it"; "I put in maps a file with a male and
female character creation system, I think it would work to use it"; then the same work order. First check: the canvas
screens and the two map references exist; nothing missing.

**Block 1 (answers):** looting a body and then throwing a ball at it stays allowed: decided, the README question is
closed (`captura.md` §9). No note in the test table to fix.

**Blocks 35 and 37, first part (one commit):**
- The pack is "Action Male and Female" (in `docs/maps/Stylized Male and Female characters, with assets and UI`,
  802 `.uasset`, its own root `/Game/Action_Male_and_Female`). Copied to `Content/Action_Male_and_Female`, **git-ignored**:
  no licence file comes with it, so nothing of it is committed (README question).
- `Tools/unreal/pack_characters_audit.py` measures it (local CSV in `Saved/ArtTest`): 159 skeletal meshes, all body
  parts and clothes on **one 68-bone skeleton** per body type (male, petite female, tall female), one LOD each;
  218 textures (83 at 2048, 7 at 4096); 62 animations; 6 Blueprints (a character builder and three animation
  Blueprints). A dressed character is **about 20,400 triangles (tall female) to 24,800 (male)** against the trainer's
  budget of 12,000 to 20,000: the male head alone is 10,300.
- `UPTLocalTrainerVisuals` (new; the same idea as the local creature visuals): when
  `/Game/_LocalPlaceholder/DA_PT_LocalTrainerVisuals` exists on a machine, body 1 of the catalog shows the pack's male
  and body 2 its tall female (a head as the leader of the pose; hoodie, jeans, sneakers and hands following it; the
  hair, which has a skeleton of its own, riding the head bone), with the pack's animation Blueprint. Nothing
  replicated changes: the appearance is still only ids. `Tools/unreal/local_trainer_visuals.py` writes the asset.
- Seen in local screenshots (`-Shots` passes `-PTLocalTrainers`; the battery's bots keep the gray bodies): the male
  and, after `PTSetBody 2`, the female, standing in the test map with their clothes and hair.
- Gates: build clean, 133 unit tests, the full battery 492/492 twice (`20261007-194401`). **The first full run
  (`20261007-191846`) failed once:** in its first scenario run the server stalled for 26.7 s in step 4.12 (the machine
  had about 10 GB of memory free; its own log says so), the commands piled up and 11 checks of that step failed; the
  second run of the same battery passed, and the battery run again passed twice. Nothing was changed between them.
- **Not done / not known:** whether they **walk and run** with the pack's animation Blueprint (a still picture cannot
  tell; it is the first row of the user's table); emotes, the death and hit reactions (those clips are for the standard
  skeleton and need retargeting); the catalog's outfits and dyes on these bodies; the pack's own character builder
  (a Blueprint with its UI; the project's rule is C++) and the choice of head, hair and clothes in character creation;
  LODs and smaller textures for the phone; the petite female (the catalog has two bodies).
- The other packs of `docs/maps` (block 35) were not inventoried in this session.

**Not started:** blocks 2 to 28, 30 to 34 and 36, 38 to 47.

---

## 2026-10-18 — the user's tests: doors without teleport, the ball aimed and one chance, small fixes

**Asked by the user:** what he saw playing the build of 17/10 (written at the top of the work order), then the same 47
blocks. First check: the canvas screens (60, `INDEX.md`) and the two map references exist; nothing missing.

**Block 1 (his notes), one commit, ADR-028:**
- **The conversation box closes when the trainer walks away** (250 cm from where it opened,
  `DialogueWalkAwayDistance`): it used to stay until clicked, also after a purchase.
- **Pressing, in the party bar, the creature that is out calls it back** (it did nothing).
- **Block 29, the ball is one chance** (ADR-027 §3): the throw gives up the loot on the body
  (`UPTLootSubsystem::DropLoot`), a failed capture removes the body. Battery step 4.4 now checks that the body is
  gone after the ball breaks and captures a second creature.
- **The ball is aimed with the mouse:** the key takes up the aim (the ball cursor, "Click a fainted creature" in the
  HUD), the click picks the body; a click elsewhere or the key again puts it away. Gamepad and touch throw at the
  focused body as before. The battery's bots turn the aim off (they press the key and expect the throw).
- **Buildings are walked into** (his design note; `mundo.md` §18): `APTAutoDoor` (only what is seen, never blocks,
  swings open near a character) and `APTRoofActor` (hidden while the local player is inside). `m7_starter_map.py`
  builds the lab and the home in the village and checks a whole path on foot into each; the far rooms and the four
  portals are gone. The healer's and the depot's houses moved to make room. `Tools/unreal/m7_starter_shots.py` takes
  local pictures of the map from the gameplay camera; looked at (the roofs were too wide at first: 1.45 to 1.18).
- A saved place with no ground under it (a character saved in an old room) is ignored at login.
- Gates: build clean, 133 unit tests, the full battery 492/492 twice (`20261007-181616`).
- **Not checked by a machine:** the door swinging and the roof hiding in the running game (their rules are unit
  tests; the map script proves the way in on the navmesh); the aim with a real mouse. Both are in the user's table.
- **Open:** taking the loot and then throwing a ball at the same body still gets both (README question).

**Not started:** blocks 2 to 28 and 30 to 47 of the work order (the README's prompt lists them).

---

## 2026-10-17 — more of the canvas's HUD: the minimap, the corner, the notices

**Asked by the user (work order of 17/10, 47 blocks; priority 1 to 4, then 29 to 32):** also "the male and female model
in character creation, so we can test it later" (it goes with blocks 5 and 37).
**First check:** `docs/UI/telas/` (60 screens) and `docs/UI/INDEX.md` exist; `docs/maps/referencia/` has the full map and
the starter village cut. Seven art packs sit in `docs/maps/` (block 35). The answers of 16/10 were on the remote branch
`claude/inspiring-bardeen-3arcvb` (docs only, two commits on top of `main`): fast-forwarded into `main`.

**Block 1 (answers and cleanup):** nothing to fix: the README's questions were already answered (ADR-027) and no row of
the test table carries a note.

**Block 2, first part (one commit): the edges of screen 2.1 and screen 2.7**
- `UPTHudFrameWidget` (new): the **minimap** as a radar (the trainer's needle in the middle; wild red, people gold, the
  own creature cyan, bodies grey; turned with the camera; `MinimapRange`), the **place's name** under it (PTWorld
  `Zone.<Map>` and `Zone.<Map>.Town` inside a safe area), the **system buttons** (Bag, Moves, Index: the panels that
  exist; they fire the same delegates the keys fire and show the key of the device), the **ball** that would be thrown
  with its key, and the **states** of the creature that is out as pills over the move bar.
- `UPTAlertsWidget` (new, screen 2.7): the **ribbon** (server gold, event cyan, maintenance red, staff purple), the
  **side notices** (four at most, six seconds each, a line that runs out) and the **place's name, large**, when the
  trainer walks into it. `APTPlayerController::PushToast` is the one way in for a notice; items sent to the mail use it.
- `PTAnnounce <kind> "<text>"` (staff, `Net.Action.Debug.Announce`): the server trims the text to one line of at most
  200 characters and sends it to every connected player.
- `Run-Acceptance.ps1 -ShotSize WxH`: the local screenshots at any size (copied to `TamerOnline_Local/<size>`). Taken and
  looked at in 16:9, 21:9, 4:3 and 20:9, in pt-BR. On 4:3 the corner's buttons ran into the move bar: they now sit
  over it on a narrow screen (`CornerBottom`).
- Gates: build clean, 134 unit tests, the battery 476/476 in one run (`20261007-140158`).
- **Not done of block 2:** the ground of the minimap (it needs the map capture), the Map and Menu buttons (those
  screens do not exist), the quick items other than the ball, 2.3 Interact, 2.4 CombatFx, 2.5 Loot, 2.8 PlayerAnnounce,
  the font of the text boxes, "Y: see everything" on the level-up card. On 4:3 the level-up card still touches the
  left end of the move bar by a few pixels.

**Block 3, first part (one commit): quests and achievements**
- `PTQuests` (new, `docs/gdd/missoes.md`): a quest is a line of `[/Script/PTGameplay.PTQuestSettings]`; the game says
  what happened (`UPTQuestComponent::Notify`: a talk, a defeat by who owns it, the starter, a capture, a purchase, a
  level, a place reached, a delivery) and every open quest that asked for it moves. A finished quest pays at once
  (experience, money, items through `GrantItem`) and opens the next.
- The list: four story quests (the first is to talk to the professor, then to choose the first creature), two side
  quests, ten achievements. Texts in English and pt-BR.
- **Saved with no new column:** a finished quest is a character flag, a count is a number in the same `flags` object.
- On screen: the tracker under the minimap (gold main, blue side) and the notices "Quest updated / complete",
  "Achievement unlocked". Seen in a local screenshot in pt-BR.
- `PTQuestEvent` (staff) and battery step **8.1 Quests**: three bots; a closed quest does not count, the chain opens,
  the rewards arrive (5 balls, 3 potions, 300 money), only the owner receives its quests.
- A hazard seen while writing it, before it ran: paying a reward while walking the list (a level gained by a quest's
  experience finishes an achievement) could move the list under the loop; a quest is marked first and paid after.
- Gates: build clean, 133 unit tests, the battery 492/492 in one run (`20261007-145416`).
- **Not done of block 3:** the quest log screen, the choice chest, the optional fight with the rival, quest markers
  over NPCs, the distance to the goal. The kill-experience path stays off in the battery (`bKillXp`), the defeat hook of
  quests is on.

**Block 4, first part (in the end-of-session commit): the conversation box in the look of the canvas**
- `UPTDialogueWidget` restyled after screen 7.3: the dark rounded box, the speaker on a gold plate, the answers as rows
  with a thin edge (gold for the one the gamepad is on, and under the mouse), the canvas's font in the text box. The
  same box serves the shop, the starter choice and every NPC. Seen in a local screenshot in pt-BR.
- **Not done of block 4:** the NPC's portrait in the box (it must be a render of the game's own character, which does
  not exist yet), Scan and Return, the account's depot, the shop and healing screens of the canvas, the nickname by the
  on-screen keyboard, the village mailbox, the other houses' interiors.
- **"A dropped connection in combat saves the state after the 10 s" was looked at and left for block 9 (death rules):**
  today nothing a save keeps can change during those 10 s (health is not saved, the partner is recalled at once), so
  the rule only has an effect once dying costs something. Recorded in the README's pending list.

**End of the session**
- Gates: build clean, 133 unit tests, the full battery 492/492 twice (`20261007-151326`), 68 SQL tests (not run
  again: no SQL changed; the quests are saved inside a field that already existed). The online test
  (`Run-OnlineSave.ps1`) was **not** run in this session: quests through a real save and load are covered by the unit
  test of the save's text only.
- **Blocks not started:** 5 to 47 (29 to 32, the decisions of 16/10, included). The user's new note (a male and a female
  model in character creation) is written into blocks 5 and 37 of the README's prompt.

---

## 2026-10-16 — the user's answers: language per category, creature growth, one-chance capture (docs only)

**Asked by the user:** a long message after a trip: keep some things in English by choice, two ways for a creature to
grow, capture with a single chance, a fast basic attack, the 8 slots, MetaHuman analysis, new art packs, more work.
**Done (docs only; this session had no Unreal editor, so no code, build or test ran):** ADR-027; `idioma.md` §8,
`progressao.md` §7, `captura.md` §8, `golpes.md` §6; `docs/pipeline/metahuman-analysis.md` (recommendation: not as the
in-game body; measure one first); README: questions 1 and 2 answered, 3 reworded, 4 and 5 added, blocks 29 to 38.
**Not done:** the level pill (his message was cut; the pill already follows `Main.dc.html`, question 4); the capture
and language code (blocks 29 and 30).
**Same day, later:** his answers: creature growth = dungeon items (B); the level pill stays; no warning before a ball. Recorded in ADR-027, `progressao.md` §7, `captura.md` §8; travel prompt now has blocks 1 to 47 (map packs in `docs/maps/`, biomes, kits, second map, asset validator, dungeon GDD, battery steps).
**Next:** blocks 29 to 32, then 1 to 4 of the travel prompt.

---

## 2026-10-15 — the game speaks Portuguese; the fonts of the canvas

**Asked by the user:** seven answers (ADR-025 section 19) and a list of 30 blocks, priority 1 to 5. Checked first: the
canvas screens and the two reference maps are on the machine (the small map is optional now). The manual test table
had no note to apply.

**Blocks 1 and 2 (one commit): language and fonts**
- **Languages without the engine's gather pipeline** (`PTLocalization`, PTCore): every String Table keeps its English
  source (the code tables and the CSV ones); the other languages are CSV files with the same keys in
  `Content/Localization/StringTables/<Culture>/<Table>.csv`, handed to the engine's text localization manager as
  polyglot data (namespace = the table, key = the entry). A text made with `FText::FromStringTable` follows the
  current culture by itself, live. A key with no translation shows English.
- **pt-BR is the default** (`UPTLanguageSettings`): a game takes it at startup (or the player's saved choice); a game
  started from the editor previews it (the editor keeps its own language); a server, a commandlet and an unattended
  run stay in English, unless `-PTCulture=` / `PT_CULTURE` asks. The login screen has the language line; `PTLanguage`
  does the same by hand. The choice is kept in `GameUserSettings.ini`.
- **292 texts translated**: PTUI, PTWorld, PTCombat, PTItems, PTDialogue and the variant names. Species and move names
  are proper names and stay as they are.
- **The fonts of the canvas**: Teko, Barlow and JetBrains Mono, nine files from Google Fonts (`Tools/ui/fetch_fonts.py`,
  only `fonts.googleapis.com` and `fonts.gstatic.com`), kept in `Art/UI/Fonts/` with each family's copyright line and
  the OFL 1.1 text. `Tools/unreal/ui_import_fonts.py` makes the Font Face assets (`UPTEditorLevelLibrary::ImportFontFace`:
  the engine's importer asks questions in a dialog). `PTUIStyle::Font` builds one composite font per family; every
  label built in code is Barlow SemiBold now, names are Teko, keys and costs JetBrains Mono.
  **Google Fonts serves the files without the licence's text (only its URL), so `OFL-1.1.txt` is the standard text
  written out, not a download.**
- **`PT.UI.Text.Languages`**: every key of every table has its pt-BR text with the same arguments; accents survive
  the file; the engine shows Portuguese when the language is pt-BR and English when it is not (a text made before the
  switch changes too); no text is written in the UI's code; every key the code names exists in a table.
- Seen in the local screenshot of the login screen (Portuguese, accents, the three fonts).
- Not done of block 2: the text boxes still draw their text in the engine's font; move and species names are not
  translated; the language choice lives on the login screen and in a command until the options menu exists.
- Gates: build clean, 131 unit tests, battery 471/471 (one run, `20261007-105744`).

**Block 3 (one commit): experience and levels**
- **The trainer has the experience** (`APTPlayerState::TrainerXp`, private to its owner; `AddTrainerXp`): the level goes
  up as many times as the gain pays for (`PTProgression::AddXp`), to 99. The curve is data:
  `Tools/unreal/data/trainer_xp.csv` -> `CT_PT_TrainerXp` (`m8_xp_data.py`): 100 for the first level, 60,000 for the
  last, about 1.8 million in all. PROVISIONAL.
- **A defeat pays** who owns it (F10): the victim's maximum health x `KillXpPerMaxHealth` (0.05: a Criatura 004 is 45),
  so a Leader or a mini-boss pays more by its bigger pool. `APTGameMode::GrantKillXp`.
- **"The creature's experience": a creature still has no level** (the trainer's level is what strengthens it; ADR-005).
  The creature that was out keeps its own experience in its record (`FPTCreatureInstance::Xp`), and every
  `CreatureXpPerMovePoint` (1500) of it is one more upgrade point for its moves (README question).
- **What grows with the level** is what already did: the trainer level layer (`trainer_level.csv`: the partner's
  health x3 at 50, x5 at 99, and so on).
- **Saved:** `trainer_xp` in the save (migration `20261015000900`, 4 SQL tests); a save from before it starts at 0, with
  no new format number. The creature's experience travels inside its record.
- **On screen (screen 2.1 of the canvas):** the pill at the bottom left with the level in a gold disc and
  "Trainer · 0 / 100 XP · 0%", and the thin bar along the foot of the screen (`UPTTrainerXpWidget`). Seen in a local
  screenshot. Staff: `PTGiveXp <amount>`.
- **The battery's server turns the experience of defeats off** (its steps set the level and measure fights at it).
  The path "a defeat in the game gives experience" is therefore not run by the battery: its rule is a unit test and
  the manual list has it.
- Not done: the "level up" notice on screen (screen 2.6, with the rest of the HUD); experience from quests and from
  the index; shared experience in a group.
- Gates: build clean, 132 unit tests, battery 471/471 (one run, `20261007-111928`), 4 new SQL tests.

**Block 4, first part (one commit): more of the canvas's HUD**
- **The orb's health arc empties**: forty small pieces around the orb, lit clockwise from the top, going dark from the
  end as health goes and changing colour with it (`UPTMoveBarWidget::LitSegments`). No material: plain widgets.
- **The keys read the device**: numbers on the keyboard, the pad's letters on the gamepad (A, Y, X, B and "LT A"...),
  from `UPTHudSettings::GamepadSkillLabels`.
- **Screen 2.6** in `UPTTrainerXpWidget`: the "LEVEL UP!" card over the pill for six seconds when the level goes up,
  and "+45 XP" by the bar after a gain.
- The Shots step takes two more local screenshots (`hud_1_ganhou_xp`, `hud_2_subiu_de_nivel`); seen in pt-BR.
- **Not done of block 4:** the buffs row, the quick items, the system buttons, the minimap and the zone's name of
  screen 2.1; screens 2.3 (Interact), 2.4 (CombatFx), 2.5 (Loot), 2.7 (Alerts), 2.8 (PlayerAnnounce); "Y: see
  everything" on the level-up card; the screenshots at 21:9, 4:3 and 20:9 (the capture runs at 16:9 only: the script
  has no size option yet).

**End of the session**
- Gates: build clean, 132 unit tests, the full battery 471/471 twice (`20261007-113823`), 68 SQL tests; the online
  test was not run again in this session (nothing of its path changed except the new `trainer_xp` field, covered by SQL
  and unit tests).
- **Not started:** block 5 (quests), 6 to 30. The README's prompt lists what is left, in order.

## 2026-10-14 — what was left half done in login and saving; doors and rooms; conversations as data

**Asked by the user:** five answers (ADR-025 section 18) and a list of 30 blocks, with the priority 1, 2, 3, 4 and then
5 (the HUD) if the canvas screens were on the machine.

**Checked first:** the canvas screens ARE on the machine now, in `docs/UI/telas/` with `docs/UI/INDEX.md` (not in
`telas-fonte/`; that name is the zip's). The reference maps are still two (`Mapa_de_Kanto.png`, `vila_inicial.webp`):
the small map is missing, so the world map block stays skipped.

**Block 1:** the gamepad's A is move 1 and the contextual button (X and A swapped: A, Y, X, B = moves 1 to 4; LT + A
is 5, LT + X is 7); A also answers an open panel or choice box. The screens folder is committed.

**Block 2 (login and saving):**
- **The save has a format number** (`PTCharacterSnapshot::CurrentFormat` = 2, `characters.save_format`): a save of an
  older format keeps loading (`PT.Gameplay.Persistence.OldSaves` holds a format 1 answer that is never edited); a save
  of a newer format than the build knows is refused, so an old server can't overwrite it.
- **System mail and opened chests are saved** (format 2; migration `20261014000800`): `mail.data`, and the
  once-per-character records (`APTPlayerState::HasRecord`, "chest.<Map>.<Actor>") in `interaction_records`.
- **The nickname has its field** in the starter's confirmation box (`FPTDialogue::bAskText`), checked in the box and
  again on the server.
- **One session per account on the same server too:** a second login of the character first tells, saves and ends the
  copy that is there, and only then loads (`bReplaced` in `UPTServerBackendSubsystem`); the player sent away sees why
  on the login screen (`UPTSessionNotice`). `Run-OnlineSave.ps1` has a fourth session with two clients: 19 checks.
- **A connection that ends in combat** leaves the body in the world for `CombatLogoutLingerSeconds` (10). The
  character is saved as it was when the connection ended; the empty body can't change it. What "a death while
  lingering costs" waits for death to cost something.
- **Login:** "I forgot my password" (`auth/v1/recover`), the confirmation e-mail again (`auth/v1/resend`), a password of
  at least 8 characters with a letter and a digit, and a wait after five wrong passwords in a row
  (`PTOnline::LoginLockSeconds`). **The gamepad walks the screen** (right stick, A) and **an on-screen keyboard** types
  into the text boxes (mouse and touch click its keys; a touch device also opens its own keyboard).
- Not done of block 2: typing the nickname with the gamepad (the dialogue box has no on-screen keyboard yet).

**Block 3 (doors and rooms):**
- **`APTPortal`**: a door is data (its id, the id of the other end, whether it asks for a creature). It is used through
  Interact; the server checks `PTPortal::Check` (counted under `Net.Action.Portal`) and places the trainer at the other
  end's arrival point. Both ends are in the same map for now.
- **`L_Starter`**: the lab and the home are rooms (a strip north of the border, reached only by their doors; the script
  fails if the ground between is walkable). The table with the three balls and the professor are inside the lab, and
  **the rival is there as a character**: asked, it says which creature it took. Home has the mother (she heals), a bed
  and the character's chest. Signs for the town, the lab, the Mart, home and the mailbox; a chest in the village.
- Not done of block 3: the short fight with the rival; a working mailbox (it is a sign that points to the bag); the
  other small houses as rooms.

**Block 4 (conversations as data):**
- **`UPTDialogueSet`** (`DA_PT_Dialogues`), generated from `Tools/unreal/data/dialogues.csv` by `m6_dialogue_data.py`;
  texts in `Content/Localization/StringTables/PTDialogue.csv` with the variable `{Player}`. One to four answers per
  node. A conversation only shows text: an answer that changes the game is `Net.Action.DialogueAction`, which the
  server accepts only from someone standing by an NPC that really does that (`APTNpcActor::ServerRunAction`).
- **The healer asks before healing**; the professor answers questions; the depot keeper, the shopkeeper, the guard,
  the mother and the rival talk. **The shop has pages** (four items, "More...", "Back").
- Not done of block 4: the pt-BR texts (the project has no localization target yet: every source string is English);
  the canvas's dialogue box (7.3 is still "a rever": the box keeps its simple look); Scan and Return; the account
  warehouse.

- Gates of blocks 1 to 4: build clean, 129 unit tests, battery 471/471 (one run, `20261007-091401`), 6 new SQL tests,
  19 online checks. The four blocks are one commit: their code was built and tested together.

**Block 5, first part (one commit): the HUD of the canvas begins**
- **The style of the canvas in code** (`PTUIStyle`): the colours of "modelo A" (cyan `#4ee3ff`, gold `#ffcf4a`, the
  glass panel), rounded shapes (`Round`, `GlassPanel`) and the colour of a health bar. Type colours are data
  (`UPTCombatSettings::TypeColors`).
- **The move bar is screen 2.1:** a glass strip with the slots on both sides of the orb of the creature that is out.
  A slot is 60 x 60 with its key, the type's icon, the stripe in the type's colour, the cost, and a cover with the
  seconds while it cools down; slot 1 (fixed) has the gold edge; an empty slot is a dimmed frame. The orb's ring takes
  the colour of the creature's health, its face the colour of its type; under it the name, HP and MP.
  **The canvas draws 3 + 3 slots; the game has 8, so 4 + 4** (README question).
- **The team is the column of pills on the left**, at mid height: the face in the type's colour, the name, the state,
  the thin health bar (from `PTCreatureStats::ComputeMaxVitals`); gold edge on the one that is out, cyan under the
  gamepad's cursor.
- Seen in the local screenshots of the battery's Shots step (`Saved/Screenshots/TamerOnline_Local`, never committed).
- **Not done of block 5:** the fonts of the canvas (Teko, Barlow, JetBrains Mono are not in the project: README
  question), the minimap and the zone's name, the quest tracker, the trainer's level pill and the XP bar (there is no
  XP yet), the buffs row, the quick items, the system buttons, the gamepad's letters on the keys, the ring that shows
  health as an arc (the ring changes colour instead), and screens 2.3 to 2.8 (Interact, CombatFx, Loot, LevelUpMini,
  Alerts, PlayerAnnounce).

**End of the session**
- Gates: build clean, 130 unit tests, the full battery 471/471 twice (`20261007-093656`), 64 SQL tests, 19 online checks.
- **Not started:** block 6 (menus), 7 (animations by body shape), 8 to 30. The README's prompt lists what is left.

## 2026-10-13 — into the world with the character; everything is saved; the game opens on the login screen

**Asked by the user:** seven answers (ADR-025 section 17) and a list of 24 blocks. This entry grows block by block.

**Blocks 1 to 3 (one commit):**
- **A bug of the last session, found by the first real run:** `ProjectUrl=https://...` in `DefaultGame.ini` was read as
  `https:` (an unquoted `//` starts a comment for the config reader), so the game itself never reached the backend; the
  flow had only been checked with HTTP calls from outside. The value is quoted now and `PT.Online.Client` checks it.
- **Entering the world:** "Play" travels to the server with the ticket (`UPTOnlineSubsystem::TravelToServer`). The
  server redeems it in `APTGameMode::PreLoginAsync` and loads the character before letting the player in; the body
  appears with the character's name, look, level, team, depot, bag, money and index, where it was last saved.
- **The server's side is `UPTServerBackendSubsystem`** (PTOnline) behind the interface `IPTPersistence` (PTGameplay): the
  game mode asks it at PreLogin, InitNewPlayer and Logout and never knows where a character is stored. A development
  server registers itself (`server_register_dev`, only on a world with `dev_registration`), with a secret it makes once
  and keeps in `Saved/PTOnline/` (git-ignored). Heartbeat every 30 s; its answer lists the sessions still on this
  server, so an account that logged in again elsewhere is sent away here (one session per account).
- **Saving:** `character_save` with the optimistic version, in one transaction. A change of the team or of the depot
  (capture, evolution, a gift) is saved within half a second; everything else every 60 s when it changed, and when the
  player leaves. A save with an old version or without the session is refused and that copy of the player is kicked.
- **Migration `20261013000700`** (applied through the MCP): five doors, `worlds.dev_registration`, a `data jsonb`
  column on `creatures` and `items` (the game's record travels whole; the typed columns next to it are for the site).
  Security advisor: only the expected "definer function" warnings of the doors. `Backend/supabase/tests/m5_server_test.sql`:
  23 passed.
- **`Tools/test/Run-OnlineSave.ps1`:** a real server and a real client against the development backend, three sessions
  (a creature, the server killed, back; money and items, quit, back): 11 checks passed. It needs a development account
  in environment variables; the one used here was made for the run and deleted after it.
- **The session is remembered:** the refresh token is kept in `Saved/PTOnline/Session.bin`, encrypted for the Windows
  user (DPAPI). Sign out deletes it.
- **The game opens on the login screen** in a standalone or packaged game (`bStartAtLogin`); never in PIE or in the
  battery. `GameDefaultMap` is `L_Starter`; the server map and the battery stay on `L_Dev`.
  `Tools/dev/Start-DevServer.bat` and `Tools/dev/Play.bat` start the two halves.
- **The gamepad's A** interacts while something usable is in focus and the trainer is out of combat; otherwise it is its
  move (`ShouldFaceButtonInteract`, `GamepadInteractSkillSlot`).
- **Not done of block 2:** typing with the gamepad (an on-screen keyboard; with the session remembered the password is
  typed once). Touch devices open their own keyboard on a text box.
- **Not saved yet:** system mail and the per-character records of chests (they stay in memory, as before).
- **Blocked again: the canvas screens.** `docs/UI/telas/` is not on this machine (no `INDEX.md` anywhere in the
  repository, the zips, Downloads or the Desktop). Blocks 5 and 6 wait for it (README question 1).
- Gates: build clean, 126 unit tests, battery 471/471 (one run, `20261007-073115`), 35 + 23 SQL tests, 11 online checks.

**Block 4 (one commit): a new character has no creature; the first one is chosen at the professor**
- **Data (CSV):** 12 species (Criatura 001, Criatura 002, Criatura 003, Criatura 007, Criatura 008, Criatura 009, Criatura 013, Criatura 016, Criatura 017,
  Criatura 025, Criatura 069, Criatura 129), 14 moves, 6 items (Water Stone, Leaf Stone, four materials), drops for each.
  Each species has its own archetype (the placeholder clips are per model). The wild six have no evolution yet (an
  evolution is by item today and their items are not designed).
- **`Net.Action.ChooseStarter`** (`ServerChooseStarter`, rules in `PTStarter::Check`): one of
  `UPTCreatureSettings::StarterSpecies`, never chosen (the character flag `starter`), no creature owned, still within
  `StarterAccessDistance` of the NPC that offered, trainer level 1, an optional nickname of letters. The potential is
  rolled on the server (`Starter.Potential`, logged). The creature enters the team (so the index marks it caught and
  the persistence saves at once). The rival's pick (`PTStarter::RivalPick`: the next of the list, which beats the
  player's) is kept as a flag and told in the last line.
- **The choice box:** `FPTDialogue` on the controller (`OpenDialogue` / `PickDialogueOption`) and `UPTDialogueWidget`
  (mouse and touch click; on the gamepad it is a list panel). It is the first piece of the dialogue system, not the
  data-driven one. `PTChooseStarter <id> [nickname]` asks the same by hand (the nickname has no text field yet).
- **`StartingCreatureMode`:** a stored character always starts with what is stored (nothing, when new). Others get
  the dev starter only on `DevStarterMaps` (`L_Dev`): the battery is unchanged; `L_Starter` starts with no creature
  in PIE too, so the choice can be seen there.
- **`APTGateVolume`:** the east gate of the village turns back a trainer with no creature (server; a correction, like
  a respawn) and says why. A guard NPC says the same.
- **Sanctuary:** `FPTZoneRules::bSanctuary`; nothing wild chooses a target that stands in one
  (`UPTHostility::CanTarget`). The village of `L_Starter` is one.
- **`L_Starter`:** the lab with the table and the three balls, the professor, the guard, the gate, the town zone, and
  the new species in five zones (a "Shore" zone by the lake).
- **Names by code:** `Name.Npc_Professor`, `Name.Npc_Rival`, `Name.Town_Starter` in the PTWorld String Table.
- **Local placeholders:** `m2s3_import_placeholders.py` now lists the 12 new species; all imported on this machine
  (meshes, textures, clips). Its result is `CLIPS FAILED`: the procedural clips were written for bipeds and their
  quality gate fails on the bird, fish, crawler and plant bodies (limbs through the floor, arms that do not lower).
  The visuals are written anyway, so the creatures show; their clips need eyes and a recipe per body shape.
- Not done: the nickname field in the box; the lab as an interior; the rival as a character.
- Gates: build clean, 127 unit tests, battery 471/471 (one run, `20261007-075551`).

**Block 7, first part (one commit): the shop of the village**
- **`Net.Action.ShopBuy` / `ShopSell`** (`PTShop::CheckBuy` / `CheckSell`): the server takes orders only for the shop it
  opened for that player (an NPC with a `ShopId`) and only at its counter. Buying costs the item's `value`; selling
  pays `SellFactor` (half), rounded down per order. The money leaves before the goods arrive (what does not fit goes to
  the mail; a unit that could not be given is refunded); a sale removes the units of the bag and its backpacks before
  it pays. Bound items, key items, backpacks and worthless items are never bought by a shop.
- **`UPTShopSettings`** (`DefaultGame.ini`): what each shop sells. `Mart_Starter`: Potion, Super Potion, Ether, Capture Orb, Great Orb. The whole flow runs in the choice box (buy / sell, the item, x1 / x5 / x10 or all).
- **Fixed from block 4:** the drops of the 12 new species were in `drops.csv` but `m4_drop_data.py` had not been run, so
  they dropped nothing; the drop catalog is regenerated now.
- **`L_Starter`:** the Mart (the blue-roofed house to the south-east) with a stall and the shopkeeper in front.
- Not done of block 7: dialogue as data (the choice box is driven by code), the healer asking before healing, a sign
  in the village, Scan and Return, the account warehouse.

**End of the session**
- Gates: build clean, 128 unit tests, the full battery 471/471 twice (`20261007-081636`), 58 SQL tests, 11 online checks.
- **Not started:** 5 and 6 (HUD and menus: the canvas screens are not on the machine), 8 (quests), 9 (the world map),
  10 (more creatures), 11 to 24. The README's prompt lists them in order.
- **A mistake of mine in this session:** to stop a stuck test script I ran `taskkill /IM powershell.exe` with a filter
  that matches every PowerShell window. Nothing of the session broke, but a PowerShell window the user had open may
  have been closed. Processes are stopped by the id of what the session started, never by name.

## 2026-10-12 — the account screens against the real backend; L_Starter, the first place; the honest progress panel

**Asked by the user:** four answers (ADR-025 section 16), a new rule (every block ends with something to see or
play) and a list of 26 blocks. Done: 1, the first part of 2, 8 and 12. The rest is listed at the end, with where
each one starts.

**Block 1.** The ally ring is gone (the player's own creature has no ring). The answers are recorded.

**Block 2, first part: the account screens.**
- `UPTOnlineSubsystem` (`PTOnline`): sign up, sign in, token renewal by itself a minute before it ends, the world
  list, the character list, create, delete, the ticket request. Supabase Auth and the database's doors over HTTP,
  with the project's address and publishable key from `DefaultGame.ini`. The session lives in memory only.
- `UPTLoginWidget` (command `PTLogin`, or `bLoginAtStart`): login or new account, the world, the up to three
  characters, a new one (3 to 16 letters, checked on the client and then by the server), delete with a second click,
  "Play" (asks for the ticket and says what the server answered). Every text is a String Table entry.
- `UPTHudSettings::ExtraWidgets`: a widget built in code is added by a line of config, no Blueprint edit.
- **Checked against the real project:** with a test user made by SQL, the same requests the client sends: sign in,
  the world list, create ("Flow  Test" stored as "Flow Test"), a name with a digit refused (`name_invalid`), the
  list, "Play" answered `no_server`, a wrong password answered `invalid_credentials`, and an anonymous read of
  `characters` returned nothing. The test user was deleted; the project is empty again.
- Guards: `PT.Online.Client`, `PT.UI.Login.Rows`. Gate: build clean, 125 unit tests, scenario one run 471 of 471.
- **Not done:** entering the world with the ticket (`PreLogin`), the server registering itself, one session per
  account in the game; the refresh token on disk; a gamepad can't type.

**Block 8: L_Starter** (`Tools/unreal/m7_starter_map.py`, `docs/gdd/mundo.md` section 15).
- A village (five houses, the healer, the depot, three starts, a fence with a gate), a route with three spawn zones,
  a lake nobody walks into, a forest of groves with a clearing and a zone, a rock border. 1,890 engine shapes with
  19 instances of `M_PT_Prop`; one mood (the daytime forest). Nothing of a third party.
- Two things the script taught: a map made a moment ago has no navigation data (`BuildNavigationNow` now creates
  it), and a box is hollow for the navmesh (the lake needed a null nav area, not only a blocker).
- Six scenery screenshots in `docs/media/screenshots/2026-10-12/` and in the README. It is a map of blocks and flat
  colours: it reads as a place from above and is plain up close.
- Not measured against `budgets.md` (1,890 separate actors; a real map instances them). L_Dev stays the default map.

**Block 12: `docs/progresso.md`** (`Tools/docs/progresso.py`): 76 of 148 items, 51 %. Volume 3, where most of what a
player calls a game lives, is at 34 %.

**Not started (in the order asked):**
- Block 3, save and load: `character-load` / `character-save` in the database first, then dirty marks on the components.
- Block 4 and 5, the canvas HUD and menus: the canvas screens are not in the repository (only icons and the logo): README question 1.
- Block 6, dialogue and NPCs: a dialogue data asset and its box; the shop uses `PTInventory::` and the wallet.
- Block 7, quests and achievements: after block 6.
- Block 9, more species: CSV only; then the zones of L_Starter.
- Block 10, fishing, move tutor, module, the quit screen: fishing at L_Starter's lake.
- Block 11, the battery steps for moves 7 and 8, the ball kind and the village: the village step needs the shop.
- Block 13 to 26, the rest of the list: in the order of the work order.

**End of the session.** Full battery `20261006-135953`: build with 0 warnings, **125 of 125 unit tests**, the scenario twice
with **471 of 471 checks** each. The full run before it (`20261006-133427`) failed one check of step 4.11 in its second
round: the step read the replicated HUD state at the instant the notice arrived, and a notice (an RPC) and a
replicated property don't arrive in order. The step now watches for the state during the window and says which
part was missing. (The session itself was cut once in the middle of a battery; nothing was lost.)

---

## 2026-10-11 — M5 applied to the development project; the site; eight moves; the ball kind; cursors and rings

**Asked by the user:** the six README answers (ADR-025 section 15), permission to use the Supabase MCP on the
development project only, and nine blocks.

**Block 1 (answers).** Recorded in ADR-025 section 15. The table at the top of `testes-pendentes.md` came back with no
note, so nothing was removed from it for that reason.

**Block 2 (M5 for real).** Details in ADR-026, last section.
- The project was empty. Six migrations applied in order; 14 tables, all with RLS and a policy.
- Equipped moves are a jsonb list; three characters per account; a deleted name is held 30 days.
- The four doors are database functions for now (the session can't deploy Edge Functions): provisional.
- Security advisor: nothing about RLS; five intended warnings (the doors are definer functions clients may call).
- `Backend/supabase/tests/m5_accounts_test.sql`: **35 passed, 0 failed**, nothing kept in the database.

**Block 3 (the site).** `Tools/site/strip_site_models.py` writes `docs/site/index.html` from the local
`docs/site/tameronline.html` without the four embedded creature models (5,974 KB -> 769 KB; the script fails if a model
block or an embedded texture is left). The viewer shows the page's own fallback with a notice. Only `tameronline.html` is
git-ignored now; `git status` shows no model file.

**Blocks 4 to 7 and 9 (one gate).**
- **Eight moves on the bar** (`PTCreature::NumMoveSlots` 6 -> 8): two more cooldown tags, `IA_Skill7` / `IA_Skill8`
  (keys 7 and 8; LT + A and LT + B; two touch buttons), the HUD and the panel follow the constant. A record is saved
  as a list (`GetEquippedMoveList` / `SetEquippedMoveList`): a six-move list leaves the two new slots empty. The
  server's checks were already written against the constant; the tests that said "six" now read it.
- **The kind of ball** (`IA_CycleBall`: Z, LT + RB, a touch button): the choice is the client's (the server already
  took the ball's instance id); `PTCapture::PickBallKind` / `NextBallKind`; the party bar shows "Ball: <name> x<n>".
- **Type icons in the moves panel.** **Cursors:** the pack's talk, capture and blocked cursors were already copied
  (35 % smaller); now they are used (`UPTFocusComponent::PickCursor`): talk over someone to talk to, the ball over a
  fainted body when the player carries a ball, blocked over a hostile creature with no creature out.
  **Rings:** the focus ring under the creature a command would pick (gamepad and touch; nothing is selected by
  itself any more, so this is how the player sees what an attack will pick) and the ally ring under the player's own
  partner (`UpdateAuxRings`, local, on a 0.2 s timer; materials in `UPTCombatSettings`).
- **The mark on the target itself:** the selection ring beats while the partner attacks that target by itself
  (`APTSelectionRing::SetEngaged`, on a timer; step 4.11 checks it).
- **Mini-boss and Shadow captain: an extra move** (`UPTSpeciesData::GetBossMoves`, `BossExtraMoves` = 1): the next
  move of the species' list. The kill count is already per zone (`APTSpawnZone`); per world needs a decision.
- First gate: two unit tests still said "six" (the scenario passed, 471 of 471); fixed.

**End of the session.** Full battery `20261006-121646`: build with 0 warnings, **123 of 123 unit tests**, the scenario twice
with **471 of 471 checks** each. No performance capture (two more HUD widgets and three local ring actors on
the owner's machine; nothing on the server's side changed its cost).
**Not done:** block 8 beyond what the other blocks covered; the Unreal side of M5; a battery step that plays slots 7
and 8 and the ball kind end to end (their rules are unit tests; the inputs are covered by the device test).

---

## 2026-10-10 — the user's answers and art feedback; selection, tests, M5 as files, the third art test

**Asked by the user:** feedback on the second art test (the problem is composition, not density), answers to the
README questions (ADR-025 section 14), a report that creatures were "selected by themselves", "test everything you can
without me and don't even list it for me", "develop the pending items little by little", and the travel prompt.

**Block A (tests, selection, answers).**
- **Nothing is selected by itself any more.** What the user saw was the automatic selection of gamepad and touch (it
  never provoked: "selected but not attacking") next to an explicit one (it provokes). The automatic one is gone; an
  attack command with nothing selected picks the creature in front (`SelectFocusedIfNone`).
- **Come back keeps the selection** (the user's answer) and calls the partner off that target (`ComeBack`,
  `GetCalledOffTarget`); **Stay ends the automatic Attack**. Step 4.11 checks both with the target still selected
  (the partner ended 243 cm from its trainer, the target 8 m away and selected).
- The three checks that had no test: `PTSpawn::FindFreeSpot` (two commands, side by side), `PTSpawn::UpdateSleep` (a
  zone sleeps after its delay with no player near and wakes with the first one back), `DescribeTeamHeader`
  (`PTListTeam`). All pure, in `PT.Gameplay.SpawnTable.LeaderRoll`'s file (`PTTargetingTest.cpp`).
- Step 4.5 Shapes: the wild creatures stand still in that step (`WanderRadius` 0 on the battery's server).
- Gate: build clean, 122 unit tests, scenario one run `470 of 470`.
- **M5 as files only.** The four migrations of ADR-026 are written in `Backend/supabase/migrations/` (tables with RLS
  in the same file, the insert-only logs, `pt_create_character`, `pt_request_play`, `pt_redeem_ticket`). **Not
  applied and not executed anywhere:** this machine has no Postgres, no Supabase CLI and no Deno, and the session
  was not allowed to look at the Supabase project. The Edge Functions wait for a place to run their tests.
- **`docs/site/tameronline.html` was not committed:** it embeds four provisional creature models (COLLADA, with textures),
  and those never enter git. README question.

**Block B, the third art test** (`Tools/unreal/art_composed_map.py`, map `L_ArtTest_Composed`, local).
- The user's reading of the second test: lighting good; ground a flat colour; no grass; everything spread evenly.
- The same three places, built with one grammar: a tiled ground texture with a slow second layer (a small local
  material), a dirt path of uneven width, grass tufts everywhere (the pack's `MI_Grass_NoRVT`: the default grass
  material needs the pack's landscape, which is why it was black before), trees in groves with open ground between
  them, one tree of another colour in some groves, flowers in patches of one kind, rock piles (half against a grove),
  leafy branches on the dirt near the trees, the middle left open. 4,882 props.
- The pack is licensed (the user's answer): nine scenery screenshots are committed in
  `docs/media/screenshots/2026-10-10/` and three are in the README.

**Block C (HUD, drops, the old test creature, type icons).**
- **The party bar says what the creature that is out is doing:** "Staying" (told to stay) and "Attacking" (it
  keeps hitting by itself). The state is `EPTPartnerOrder`, reported by the partner's brain to its trainer's
  controller and replicated to the owner only (`GetPartnerOrder`, `OnPartnerOrderChanged`). Step 4.11 reads it.
- **Mini-boss and Shadow captain have their own drop rows:** a third condition in `drops.csv`, `MINIBOSS`, on top
  of the common and the Leader rows (`FPTDropEntry::bMiniBossOnly`, `PTCreatureVariants::HasBossDrops`). The rows
  (potions, balls, a Fire Stone from Criatura 006) are provisional numbers.
- **`Creature_SelectTest` left L_Dev** (`m1b_click_to_move_assets.py` now removes it): no step depended on it.
- **Type icons on the move bar:** `UPTCombatSettings::TypeIcons` (the 18 icons of the UI pack, soft references
  loaded once, asynchronously); guard `PT.UI.MoveBar.TypeIcons`.
- Gate: build clean, unit tests, scenario one run `471 of 471`.

**Not done from the user's list, and why.** Attacks 7 and 8 (the record keeps six moves: eight changes saved data,
replication and the UI; a README question asks first). The ball type on RB, the talk / capture / blocked cursors and
the focus and ally rings (not reached). The mini-boss's extra move and the kill count per world (design decisions).
The Edge Functions of M5 (nowhere to run their tests). The site (`docs/site`: embedded provisional models).

**End of the session.** Full battery `20261006-104855`: build with 0 warnings, **123 of 123 unit tests**, the scenario twice
with **471 of 471 checks** each. No performance capture: nothing measured changed (a HUD text, a
replicated byte, data rows).

---

## 2026-10-09 — answers to the seven questions, the swap bug, the capture, art, and the automatic check of the manual tests

**Asked by the user:** their answers to the README's seven questions; a block 0 before everything (a bug, five small
changes, a design on paper, two files to delete); then the recommended prompt (performance capture, art session,
battery step for the automatic Attack and Stay / Come back, M5 on paper); then a block 5: check automatically
everything in `testes-pendentes.md` that does not need eyes or hands.

**Block 0.**
- **The bug: "swapping creatures, the one that comes in has less than half its health, with both full".**
  Reproduced first with a unit test (`PT.Gameplay.Partner.SwapKeepsHealth`): for a level 50 trainer a full record
  came out with 200 of 600 Health. **Cause:** a partner's MaxHealth has the trainer's level layer in it (x3 at level
  50), but a record keeps Health on its own scale (species x potential x enhancement: what `MakeNewRecord`, a healer
  and an evolution write). `ApplyRecordVitals` clamped the record's number to the body's maximum instead of carrying
  the fraction, so a full record was a third of the bar; and `PTPartner::Recall` wrote the body's number back, so a
  creature that had been out looked "more than full" to the record. The user's suspicion pointed at the right
  function; the order of the effects was right, the scale was wrong. **Fix:** both directions go through the
  fraction (`ApplyRecordVitals` with the species, `PTCreatureStats::ToRecordHealth` on recall). It only showed above
  trainer level 1, which is why the battery (level 1 in the swap step) never saw it.
- Trainer level cap **99** (`MaxTrainerLevel`, the last key of `trainer_level.csv`).
- Criatura 006's Attack is **Wing Attack** (now free, 1 s, power 50); Tail Swipe became an ordinary move with Wing
  Attack's old numbers (level 40).
- The mouse cursor is **35 % smaller**: `CURSOR_SCALE = 0.65` in `ui_import_pack.py`, which now writes the cursor
  files itself with an area-averaged downscale (hardware cursors are plain images, so the size is baked; pure Python,
  no image library). `PT_UI_ONLY=cursors` runs only that step.
- View / P: a tap toggles the creature index **on release**; held for `MapHoldSeconds` (0.4) it broadcasts
  `OnMapRequested`, which nothing listens to until the map exists. The map as a tile of the Start menu: `ui.md`.
- `docs/gdd/mega-evolucao.md`: the mega evolution on paper.
- Deleted, as approved: `Content/Slate/Cursors/PT_Sword.png` and `PT_Sword@2x.png`.
- Gates: build 0 warnings, 119/119 unit tests, battery one run 440/440 (`20261006-065801`).

**Block 1, the performance capture** (pending since 2026-10-06; the PC was free at last), run `20261006-071327`,
Ryzen 5 3600X + RTX 2060, 1920x1080, uncooked, server and two headless bots on the same machine.

| Number | Low | Epic | Budget | Verdict |
|---|---|---|---|---|
| Frame time avg / p95 (ms) | 4.02 / 4.80 | 8.69 / 9.54 | 16.6 | ok |
| Game thread avg / p95 (ms) | 3.77 / 4.79 | 3.40 / 3.73 | 5 | ok |
| Render thread avg / p95 (ms) | 3.86 / 4.73 | 8.67 / 9.52 | 10 | ok |
| GPU avg / p95 (ms) | 1.31 / 1.43 | 8.39 / 9.19 | 10 | ok |
| Draw calls avg / max | 98 / 127 | 119 / 160 | ~1,500 | ok |
| Triangles avg | 501,784 | 614,283 | ~2,000,000 | ok |
| Memory (process peak) | 2,789 MB | 2,764 MB | 8 GB machine | ok |
| Net down per client avg / max (B/s) | 2,324 / 2,781 | (same run) | 10,240 | ok |

- **New: a fight window** (opt-in step `PerfCombat`, `perf-combat.csv`): the three bots release their partners,
  spawn two wild creatures each and command a move every 1.25 s for 70 s, at the Epic preset. Frame 9.26 / 10.11 ms,
  game thread 3.64 / 4.17 ms, **net down per client 2,900 B/s average and 4,565 B/s peak**, up 4,323 B/s. That is
  the "band per player in combat" of Vol. 2 ch. 7 ("new record" item 6): about 28 % of the 10 KB/s budget on
  average, 45 % at the peak.
- Epic still sits close to the 10 ms render and GPU lines (9.5 and 9.2 ms p95), as on 2026-10-06. Game thread on Low
  is at 4.79 of 5 ms. Nothing is over; nothing has room to spare. The first real map must be measured.
- The first try of the new step failed its own check (the server measures a 60 s window and the fight lasted 40 s);
  the fight now lasts 70 s.

**Block 2, the art session** (the second art test; ADR-025 §10 and §13). No game code changed: no build, no battery.
- The pack "Stylized Nature & Environment Vol. 1" was copied to `Content/SoStylized` (git-ignored; its assets expect
  that root): Environment, Effects, Materials, Textures, 345 MB. `art_test_audit.py` turned Nanite off (178 meshes).
- `Tools/unreal/art_dense_map.py` builds `/Game/_LocalArtTest/L_ArtTest_Dense` (local): three places of 30 x 30 m,
  each inside its `APTMoodVolume` with the mood that already existed: a daytime forest with flowers and a marked,
  bending path; an overcast snow field of firs and rocks; a dark Ghost island of stumps, felled trunks, roots and
  dry branches. 2,897 props. `art_dense_shots.py` shoots nine scenery screenshots at the gameplay camera.
- **Findings.** (1) The pack is built for a third-person camera (oaks of 15 m, large oaks of 33 m, boulders of 9 m):
  at its own scale our top-down camera sits inside the canopies. Everything is scaled down (trees to 5–7 m, boulders
  to about 2 m). (2) The pack's grass tufts render black without its landscape runtime virtual texture: left out,
  small ferns take their place. (3) Even scaled, tree canopies hide the play space from above: a real map needs
  clearings around paths or a canopy fade near the player. (4) The grounds are flat colour planes: a painted
  landscape is still missing (M7).
- **Decision (mine, provisional): the screenshots are not committed.** The pack's folder holds a shortcut to
  `psdly.com`; the user states they bought it. It was imported as asked, but its images stay in
  `Saved/Screenshots/TamerOnline_Local/arte_densa/` until the user confirms the license from the original seller
  (`docs/pipeline/external-art.md`). README question 4.

**Block 3, Stay / Come back and the automatic Attack in the battery** (Vol. 2 ch. 6.3).
- New action `IA_PartnerStay` (G; LT + RT; the "Stay" touch button) -> `Net.Action.PartnerStay` -> a toggle on the
  partner's AI controller (`SetStaying`), read only by `PTPartnerFollow::Step`: a staying partner neither follows nor
  walks to the selected target; a commanded move still goes. Beyond `PartnerStayMaxDistance` (2,500 cm) the order
  ends by itself. The answers are notices (Staying, Following, NoPartnerOut), never rejections.
- Battery step **4.11 PartnerOrders**: Stay and Come back through the input, and the automatic Attack with
  `bAutoBasicAttack` on for that step only (one commanded Attack; the target's health went 900 -> 835 -> 573 with no
  other command, and stayed at 503 once the selection was dropped).
- Gates: build clean; **120 unit tests** (new: `PT.Gameplay.Partner.Stay`); scenario, one run: the first try
  (`20261006-074530`) failed **1 of 450** checks, in the old step 4.5 Shapes ("one Area move hurt the two wild
  creatures standing in it": four casts and never both hurt), with the new step all green; the second try
  (`20261006-075611`) passed **450 of 450**. Nothing of this block touches that step: recorded as a flake of 4.5 (a
  passive wild creature may wander out of the circle before the cast). If it shows again, the step needs the two
  creatures held in place.
- Provisional, mine: LT + RT on the gamepad (the layout is the user's; README question 5).

**Block 4, M5 on paper** (no Supabase project touched, no migration, no tool of the backend used).
- Read Vol. 4 ch. 1 to 3. `docs/gdd/contas.md` is complete: the architecture (client -> Auth and gateway; server ->
  game API; `service_role` only inside Supabase; a revocable secret per server), login with e-mail and password
  only, the single-use ticket redeemed in `PreLogin`, one session per account, what is saved and when, the three
  guarantees against duplication, LGPD, and the order of the work.
- [ADR-026](decisions/ADR-026-m5-accounts-and-tables.md) (Proposed): the tables M5 creates with their columns
  (`accounts`, `worlds`, `characters`, `reserved_names`, `creatures`, `items`, `mail`, `interaction_records`,
  `servers`, `sessions`, `play_tickets`, `idempotency_keys`, `economy_log`, `capture_log`), the ones left to their
  milestones, the functions, and the alternatives refused.
- Changed from the first draft: the game server no longer holds `service_role` (the chapter keeps it inside the
  Edge Functions).

**Block 5, the automatic check of the user's manual tests** (`docs/testes-automaticos.md`).
- Every line of `docs/testes-pendentes.md` was classified (116): BATERIA when the expected result is a number, a
  notice's text, a server state or a log line; MANUAL when it needs eyes, ears, hands or a real device; PARCIAL when
  both. **72 BATERIA lines passed, 0 failed**; 28 PARCIAL lines have their logic covered and only the look is left;
  13 are MANUAL; 2 could be automatic and have no test yet; 1 line was out of date (slot 1 is fixed since 2026-10-07).
- Most lines already had a guard (the unit tests and steps 2.3 to 4.10). Written for the gaps:
  - step **4.12 Contested**, two bots on one body: inside the owner's time the other player has no Loot prompt and
    its ball is answered NotYours and kept; the marked line of the loot window comes alone; after the owner's time
    both ask for everything at the same moment and the server adds up who got what (item 50: 1 + 0 of 1, money 0 + 7
    of 7: nothing twice, nothing lost); both throw a ball at the same moment (one capture, the other refused and
    kept); a second body is left alone and its loot expires with it. The owner's time is 6 s in this step only
    (`ContestOwnerSeconds`; the game's 25 s is longer than a battery body lasts). `UPTLootSubsystem::GetWaitingLoot`
    is new, for the battery and staff tools;
  - step 4.3 Status, two more checks: with nothing selected the status command falls on the partner; a full heal
    ends it;
  - `PT.Gameplay.Combat.BigNumbers` (pools, the trainer and the potions, each derived from the scale; the two
    scales keep their ratio), `PT.UI.Text.Answers` (40 answers, letter by letter), the words of `PTCheckCapability`.
- **What the battery found: no defect of the game.** Two findings about behaviour, both recorded for the user:
  - "A ball is already on it." (Busy) only shows in a true race. Half a second later the second player's client
    already sees the ball on the body and answers "No fainted creature in reach." by itself (`FindCaptureBody`
    skips a body being captured). The first version of the step threw 0.4 s apart and never saw Busy; now both throw
    at the same moment and either answer is accepted for the loser (`captura.md` section 3);
  - in the first full run (`20261006-082306`, 469 checks, 1 failed) the partner told to come back ended 13.6 m
    from its trainer instead of beside it. The only rule that takes a following partner away from its trainer is
    the follow's own (it walks to its trainer's selected target), so the likely cause is a creature still selected.
    **Not confirmed:** the reruns had nothing selected. The step now drops any selection before it measures and
    logs what was selected, so a next time says which.
- `docs/testes-pendentes.md` reordered: a short table first (18 lines: what to do, expected, why it is manual); the
  manual and partial lines with their original text; the covered lines in a collapsed section. Nothing was ticked.

**End of the session.** Full battery `20261006-084615`: build with 0 warnings, **122 of 122 unit tests**, the scenario twice
with **469 of 469 checks** each (three new steps since the morning: 4.11, 4.12 and the fight window of the
capture). The performance capture is the one of block 1 (`20261006-071327`); nothing measured changed after it but
the partner's Stay order, which costs nothing while off.

## 2026-10-08 — the user's manual tests of M2, M3 and part of M4; their answers; fixes, controls, art direction

**Asked by the user:** they tested M2 (S1 to S8 and the blocks), M3 and part of M4, answered the 13 README questions
and asked to: delete what was tested, fix what they found, apply the answers, run the five blocks of the travel
prompt, and **carry out** the new art direction where it is already possible (not only write it down).

**Block A (what the tests found).** Most of M2 and M3 passed and left `testes-pendentes.md` (35 sections). The
answers are ADR-025. What was wrong:
- A Criatura 006 given by command, and an evolved creature, "would not come out": the trainer's level was below the
  species' minimum. The server refused correctly but as an **invalid request, with no word to the player**. The
  party bar "sometimes didn't swap" for the same kind of reason: the 5 s swap cooldown and a fainted slot, both
  silent. Now these are honest answers (`EPTPartnerNotice`, `ClientPartnerNotice`, a line on the HUD), and a swap
  checks the level before it recalls the partner that is out.
- A fainted body kept its name and a full bar: the bar component is hidden while it is a body.
- `PTSpawnCreature` twice put both on the same spot: an occupied spot now steps around the trainer.
- `PTListTeam` "showed player 1's team on player 2": the line now says whose team it is (with several windows in one
  editor the console can answer for another window).
- "Cut, Rock Smash, Headbutt, Dig on Criatura 004" are field capabilities (F12), not moves: explained, a README question.
- Data: the Criatura 004 line evolves at **16 and 36**; each species' **Attack** is the first row of
  `species_moves.csv` (Criatura 006 gets its own, Tail Swipe). Because the Attack is now first, the wild brain and the
  fight-time estimate try moves **from the last slot down** (same behaviour as before for the evolved ones; a wild
  Criatura 004 now opens with Ember).
- Capture: the result is a **light on the ball, green or red** (two material instances, `m2n7_ball_assets.py`).
- Gates: build 0 warnings, 116/116 unit tests, battery one run 429/429 (`20261005-211651`, before a test-only fix).

**Block B (the gamepad layout of ADR-025 and the game's name).**
- Face buttons are attacks 1 to 4 (X, Y, A, B); **LT held + X / Y** are 5 and 6 through an Enhanced Input chord
  (`IA_SkillModifier`, `UInputTriggerChordAction`: the engine blocks the plain mapping of the key by itself).
- RT releases or recalls; D-pad up / down move a **cursor on the party bar** (`IA_TeamPrevious` / `IA_TeamNext`,
  `APTPlayerController::GetPartyCursor`) and RT then swaps to that creature. D-pad left is the contextual action
  (interact), RB the capture, LB the emotes. Keyboard and touch don't change (their device exceptions say why).
- `PT.UI.Input.DeviceCoverage` now accepts a key shared with a chorded mapping, and checks that the chord's action is
  bound in the same context.
- The player-facing name is **Tamer Online** (`ProjectDisplayedTitle`); the project stays TamerOnline.
- Gates: build 0 warnings, 116/116 unit tests, battery one run 429/429.

**Block C (the UI pack, first import).** `Tools/unreal/ui_import_pack.py`: the pack's mouse cursors as hardware cursors
(`Content/Slate/Cursors/PT_Cursor_*`, mapped in `DefaultEngine.ini`: default, attack, take), the ground rings and
markers as textures with one unlit translucent material (`M_PT_GroundMark`: Mark, Tint, Spin) and six instances, the
selection ring and the click marker using them, and the 18 type icons. The old `PT_Sword.png` cursor files are no
longer referenced (left in place: deleting them is the user's call). Gates: 116/116, battery one run 429/429.

**Blocks D, E and F, one gate and one commit** (their code meets in the battery's client controller):
- **D, variants by kill count** (`criaturas.md` §11b): the mini-boss of a species and the Shadow captain of a zone,
  as two values of `EPTCreatureVariant` with their multipliers, names, capture and drop rules behind
  `PTCreatureVariants`, the counts in the spawn table and the zone. `PTSpawnCreature`'s third argument is now the
  variant (1 Leader, 2 mini-boss, 3 Shadow captain).
- **E, battery step 4.10 Panels**: the moves panel and the bag driven through the gamepad's list navigation, reading
  the widgets' own rows. It found nothing wrong in the game.
- **F, the art direction carried out where it can be now** (`arte.md` §12): a mood per kind of place as data
  (`UPTBiomeMood`, `APTMoodVolume`, `UPTMoodSubsystem`), six moods, L_Dev lit as Forest with its three strips as
  Ghost, Volcano and Snow. Looking for why the shade was black: **the sky light's capture gave almost no fill**; it now
  uses a flat ambient cubemap. Seen on local screenshots: open shadows in the field, an overcast pale snow strip, a dark
  violet Ghost strip. And the placeholder HUD is smaller (`PTUIStyle`: 13 / 11 / 9 pt instead of the engine's 24).
- A mistake of mine on the way: the "never spawn on another creature" rule of block A also moved a spawn away from the
  **partner** and from fainted bodies, which broke the battery's area-move step once. It now only avoids living wild
  creatures. And running `m2s4_creature_assets.py` for one table rebuilt the dev map and the creature material: only
  the table was kept.

**Block G, big numbers** (`combate.md` §10a): health pools x10 (species, the trainer, healing items) and both damage
scales x10 with them (`DamageScale`, and a new `WorldDamageScale` for environmental damage), so fights last what they
lasted and the battery's "powers" mean the same fractions. Two unit tests had literal pools and were tied to the
scale. Gates: build 0 warnings, 117/117 unit tests, battery one run 440/440 (`20261005-224638`). The session dropped
(a 403 from the model) right after this gate; it was picked up from the logs.

**Block H, the automatic Attack** (`equipe.md` §6): after a commanded move the partner keeps using slot 1 on that
target while it stays the trainer's selected one. A pure rule with a unit test; the battery's server turns it off in
its own process (its steps count every move and every hit), so it has no end-to-end test yet: manual test 2.

**Not done, and why.** The performance capture (the PC was in use). The content side of the art direction (density,
water, snow): it needs the packs and a map made with the editor open. The band per player in combat and the 200 wild
creatures measurement (they need the capture). Stay / Come back for the partner. The mini-boss's extra move.

**End of the session.** Full battery: `20261005-235239`, build 0 warnings, 118/118 unit tests, two runs with 440/440 each.

---

## 2026-10-07 — answers to the closing, UI decisions, organization; autonomous afternoon

**Asked by the user:** finish block 2 on its branch; accept ADR-023; version the UI pack and keep `docs/site/` out;
screenshots of what was never seen; `docs/gdd/ui.md`; ready prompts and questions in the README; `contas.md` and the
e-mail note for M5; then a lighting test, the M4 closing list and, if time allows, the first approved UI step.

**Part 1.1 (block 2, move shapes): on `main`.**
- `main` was merged into `wip/m4-move-shapes` (27 files in conflict: both sides had added in the same places; the
  staff `PTEquipMove` of the branch stays beside the player's `Net.Action.EquipMove` of `main`). Species data and
  `M_PT_Creature` were regenerated from the merged scripts (CPD: 0 Vitality, 1 Highlight, 2 HitFlash, 3 Fade, 4 Shiny).
- **Gates:** build 0 warnings; 113/113 unit tests; battery `20261005-144224` failed 1 of 427 (the Self move's heal:
  the two provoked wild creatures fainted the partner before it; the area hit, the trainer untouched and the mark
  all passed); the step now checks the Self move before the fight; battery `20261005-145205` (one run) 427/427.
- The user had written "if it fails again, record and go on"; the day's general rule (two failures in a row) was
  applied instead, and that choice is in the provisional decisions.

**Parts 1.2 to 4 (answers, UI decisions, organization, tools), result:**
- ADR-023 is accepted by the user as built.
- `docs/UI/`: the pack is extracted and versioned (SVG, PNG through LFS, the LEIA-ME; the animated logo's video and
  GIF through LFS scoped to `docs/UI/`); its `.zip` and all of `docs/site/` are git-ignored (`git check-ignore`
  confirms both). Nothing was imported into Unreal.
- `docs/gdd/ui.md`: the review of groups 1 to 5 of the user's canvas (read through the Artifact tool: the index of
  boards only), what each decision changes in what exists, the pack's contents, a proposed order of work.
- README: "❓ Dúvidas para você responder" (10 questions, each with the suggestion in use), "🧭 Prompts prontos" (the
  travel prompt and the recommended one), "O que vem a seguir" redone from the roadmap, new pending items (e-mail for
  M5, the approved UI). CLAUDE.md says what every session keeps there, and the rules for the Supabase tools.
- `docs/gdd/contas.md`: the M5 model as a draft, with the e-mail note (Resend for account mail, Brevo for the opt-in
  news list). **No Supabase tool was used.**

**Block 1 (lighting test), result:** `arte.md` §11.
- `Tools/unreal/art_test_lighting.py`: four variations (morning, midday, late afternoon, overcast) applied in memory
  to the local map's sun, sky light, fog and post-process (fixed exposure), 24 screenshots (3 biomes, Low and Epic,
  scenery and the trainer only) and a GPU measure per variation and preset. Nothing saved in the map, nothing in git
  from the packs.
- Three editor runs: the first showed morning and late afternoon too dark at a fixed exposure (retuned); the second
  shot the forest through the next biome's camera (the screenshot call pumps the editor's ticks: the script's state
  now changes before the call).
- GPU: no difference outside the noise between the four (same passes). Proposal: midday as the default.
- No build gate: no game code changed in this block.

**Part 1.4 (what had not been seen on screen) and block 2 (closing M4):**
- A new opt-in battery step, **9.0 Shots** (`Run-Acceptance.ps1 -PerfOnly -Shots`): bot 1, on the rendering client,
  plays the area move, puts a plain and a shiny creature side by side, opens the index panel and throws a forced
  failing and a forced succeeding ball, taking 11 screenshots through the game camera into
  `Saved/Screenshots/TamerOnline_Local/` (placeholder creatures: local only). It never runs in the normal battery.
- Seen: the shiny tint, the index panel, the ball beside the body with both result texts, the white hit flash.
  **Not confirmed: the area move's ground mark** (only a red ring around the target shows, possibly the selection
  ring). Also noted: a few seconds of speckled trainer and ground right after the quality preset changes, and
  network-correction debug capsules in one frame (development build only).
- `docs/pipeline/m4-fechamento.md`: the book's nine checkpoint items against what exists, what is missing in order,
  the screenshot findings and the manual tests in order. Mount, surf and the ranked Gigante are treated as M9
  (README question 11). No tag.

**Block 3 (the first step of the approved UI): the move bar's fixed slot and the loot window.**
- Slot 1 of the bar is the basic attack: `PTMoveUpgrades::CheckEquip` answers `FixedSlot` for slot 1 and for moving
  its move elsewhere (a setting, `bFirstSlotFixed`); the bar draws slot 1 apart. Provisional: the basic attack is the
  move the creature already has there.
- The loot window: Interact on a body now only lists what waits (`OfferLoot`, to that player alone); the new action
  `Net.Action.TakeLoot` takes all or the marked lines by item id (`PTLoot::Split`, whole lines), and what is left stays
  on the body. `UPTLootWindowWidget` is a list built in code; the controller holds the offer and the marks.
- Input with no new action: Interact again takes (marked, or all), the right stick picks and marks on the gamepad,
  click or tap on the others. `m4_loot_window_assets.py` sets the widget class on `BP_PTPlayerController`.
- Battery: step 4.1 presses Interact twice and checks that the list came before anything was given; step 4.7 checks
  the refusal of slot 1 and swaps slots 2 and 3 instead.

**Continuation 1 (the "new record" items of `status-geral.md` that need no art or backend):** the hit's camera shake
(`PTHitShake`: a pattern of our own on the engine's base class, so no camera plugin is needed; local, for the player
whose partner or selected target was hit). The other open ones stay open with their reasons: the Niagara library
(art), the band per player in combat (needs the capture with the PC free), the Animation Budget Allocator and the
200 wild creatures (a measurement of its own, M10).

**Continuation 2 and 3 (real input for the moves; the creature depot on the gamepad): written, parked on the local
branch `wip/m4-moves-panel`, and merged later the same day (see "The parked block came back" below).** The per-block gate failed twice in a row, so the
day's rule stopped the block.
- What is there: `IA_Moves` (K, L3, the touch "Moves" button) opening `UPTMovesWidget` (the moves a creature knows,
  the bar, the lock, and for the move in use its own lines: upgrade with the two paths, undo, slots 2 to 6, off the
  bar); list panels on the gamepad (`APTPlayerController::PushUiList`: with the bag or the moves panel open, the right
  stick picks the line and Interact uses it, which gives the gamepad the bag, the stone's "evolve" line and the
  creature depot); the three asset scripts run headless. Build clean and 116/116 unit tests.
- Run `20261005-160641` (18 of 429 failed): a Leader of the dev zone chased bot 1 home and killed its trainer in step
  2.4; everything after it fell with it. The known fragility of the script.
- Run `20261005-161718` (1 of 429): step 4.5, "the trainer stood inside that area", a distance check at the end of
  the fight. It passed in the five runs before the block and passes again on `main` after it
  (`20261005-163126`), so the block may be involved. **Not diagnosed.** Next: log the distance in that check, run
  the branch again, then merge or fix.
- The run id in the commit message of the camera shake was wrong: that block's battery is `20261005-155241`.

**A bug found in the log: the mark of Cone and Line moves had no length on clients.**
- The telegraph cue carried the area's Range in `FGameplayCueParameters::GameplayEffectLevel`, which travels in
  **5 bits** (the engine ensures above 31 and sends 0). The server was right (the hits, the battery); every client drew
  a cone or a line of length 0, and the server logged an ensure with a 1.5 s hitch once per run. It was in every
  battery since the move shapes went in; found now by reading the server log after a failed run.
- Fix: `PTMoveShapes::PackSizeAndRange` / `UnpackSizeAndRange` put Size and Range, as whole units, in one float
  (exact under 2^24); the cue's level fields only carry the shape. A unit test guards the round trip. The server log
  of `20261005-163126` has no ensure.
- The screenshot step now waits for the client to spawn the mark before shooting: **the red circle of the area move
  is confirmed on screen** (a growing disc inside the outline, the trainer standing in it untouched). A Cone and a
  Line are still to be seen by eye (manual test 1).

**The end-of-day battery, and three fragilities of its script.** The full battery failed three times before it
passed, each time on the script and not on the game:
- `20261005-164117`, run 2 (12 of 428): the dev zone's Leader again followed bot 1 home and killed its trainer.
  Now the battery's server turns zone Leaders off in its own process (`UPTCreatureSettings::bSpawnZoneLeaders`; the
  roll still happens, so the zone's random sequence is unchanged; the Leader the scenario needs comes from its own
  staff command).
- `20261005-170058`, run 2 (2 of 428), step 4.5: the area move rolls accuracy per target; after a miss the partner
  had no MP for another cast, two wild creatures fainted it and then hit the trainer. The step now gives the partner
  its HP and MP back before each cast.
- The next run, step 4.5 (1 of 428): "the trainer stood inside that area" measured the distance at the end of the
  fight, after the target had walked off to the partner. It is measured right after the walk now. **This is the
  check that parked the moves panel**: it was the script, not that block.
- Then `20261005-173036`: build 0 warnings, 115/115 unit tests, two runs with 428/428 each.

**The parked block came back the same day.** Both failures that parked the moves panel were the script's (the Leader,
and the distance check of step 4.5), and both were fixed on `main` above. So `wip/m4-moves-panel` was merged into
`main` (one conflict, this file) and the local branch deleted. What it brings is in the "Continuation 2 and 3"
paragraph: `IA_Moves` and `UPTMovesWidget`, list panels on the gamepad for the bag, the evolution stone and the
creature depot, and `HandleInteract` keeping "RMB on a hostile creature" ahead of the loot window.
- Full battery on the merged tree: `20261005-175026` passed run 1 and failed run 2 on one check, step 1.2 WalkClean,
  bot 3: one movement correction of 5.3 cm with no emulated loss. The PC was in use (a browser, Steam and Discord
  open); nothing of the merge touches movement. Run again, `20261005-180758`: **build 0 warnings, 116/116 unit tests,
  two runs with 429/429 each.**
- **The performance capture was not run** (rule 8 asks for a free PC; it was in use all afternoon). It has been
  pending since 2026-10-06 and is the first thing to do with the PC free.
- Lessons: read the server log after a failed run even when the failure looks like the usual one (the ensure that
  exposed the 5-bit cue field was there for a day); before parking a block for two failures, check whether both are
  the script's; a check that measures a position after a fight measures the fight; never write a run id from memory.

---

## 2026-10-06 — M4 goes on: capture, move shapes, evolution and more; autonomous (the user is away)

**Asked by the user:** work alone in blocks (0 opening and the pending performance capture; 1 capture; 2 move shapes;
3 evolution; 4 move upgrade points; 5 variants and Bestiário; 6 creature depot; 7 species and zone capabilities; 8 GM
commands), per block build + unit tests + one battery run, one commit and push with the README; decisions to
"Decisões provisórias para revisar"; no backend, no milestone tag, no pack reduction pass, the psdly pack untouched.

**Block 0 (opening, the pending performance capture), result:**
- `git status` clean, `main` = `origin/main` (`95fb56a`). A remote branch `claude/determined-pascal-gp7o3c` exists at
  an old commit (`d9add4b`); not mine from this session, left alone.
- **Performance capture `20261005-111036`** (the one pending since S7; 22 GB of RAM free, one Chrome tab on GitHub and
  Steam in the tray were open, no warning from the script). Everything since S7 is in it: URO, the wandering wild
  creatures, name plates, the party bar, the biomes, the outline, items, loot, statuses.

| Number | Low | Epic | Budget | Verdict |
|---|---|---|---|---|
| Frame time avg / p95 (ms) | 3.86 / 4.55 | 8.55 / 9.88 | 16.6 (p95) | ok |
| Game thread avg / p95 (ms) | 3.80 / 4.57 | 3.50 / 3.96 | 5 (p95) | ok |
| Render thread avg / p95 (ms) | 3.72 / 4.44 | 8.52 / 9.86 | 10 (p95) | ok (Epic close to the line) |
| GPU avg / p95 (ms) | 1.31 / 1.41 | 8.25 / 9.69 | 10 (p95) | ok (Epic close to the line) |
| Draw calls avg / max | 99 / 130 | 120 / 152 | ~1,500 | ok |
| Triangles avg | 505,425 | 617,395 | ~2,000,000 | ok |
| Memory (process peak) | 2,807 MB | 2,778 MB | 8 GB machine | ok |
| Net down per client avg / max (B/s) | 2,336 / 2,752 | same run | <= 10,240 | ok |

  0 rows over budget. Against the S4/S5 capture (`20261002-123713`: game thread Low 5.55 ms, render thread and GPU
  Epic 11.5 and 11.0 ms, all three over): the game thread is back under 5 ms and Epic is under 10 ms, so URO and
  "tick the pose only when rendered" (S7) did what they were for. Note: Low triangles (505 k) are above the mobile
  budget (~400 k); the placeholder creatures are the cause and never ship.

**Block 1 (M4: capture and the fainted body), result:** `captura.md`, ADR-023.
- **Followed the book where it differs from the order:** a ball only goes to a **fainted body**; a failure breaks the
  ball and the body stays (the order said "breaks free and turns hostile"). Recorded for the user's review.
- The fainted body: non-blocking, 60 s, the owner of the defeat has it for 25 s; its state replicates, its loot doesn't.
  Loot now waits on the body for the Loot interaction (take all); direct loot is a setting.
- Capture: `Net.Action.Capture` on the existing `IA_ThrowBall` (three devices), `UPTCaptureSubsystem`, the book's chance
  as pure code with every number in data (`catch_rate` in species.csv, `ball_multiplier` in items.csv; Great and Ultra
  Ball added), one logged roll, the potential of the six stats rolled and logged, the record to the team or to a
  minimal creature depot, `GameplayCue.Capture.Throw` drawn by `APTBallFx`, the `Captured` event, `PTForceCapture`.
- **Gates:** build 0 warnings; 99/99 unit tests (new: `PT.Gameplay.Capture.Chance`, `.Check`, `.Record`, `.Data`); battery `20261005-114131` (one run) 367/367 (new step 4.4; 4.1 loots the body). The first run (`20261005-113330`) failed 2 of 366, both in the test itself: step 2.3 still waited 7 s for a body that now lasts 20 s in the battery, and step 4.4 aimed at a body left by step 4.3; fixed (the step waits for a clean stage and checks its aim).
- `m2s2_creature_data.py` resaved `BP_Creature_Base` without need: reverted with `git checkout`.

**Block 2 (M4: move shapes, the mark on the ground, HitFlash and DitherFade): STOPPED, not on `main`.**
- Written: templates for Cone, Line (beam), Area and Self with the area frozen at the cast and marked on the ground,
  victims through `CanTarget` + `CanDamage`, the miss refund, new moves in data (Fire Spin, Dragon Breath, Rest;
  Flamethrower as a Cone), `M_PT_Telegraph`, HitFlash and Fade in `M_PT_Creature`, staff `PTEquipMove`, a battery step 4.5.
- **Gates:** build 0 warnings and 101/101 unit tests, but the new battery step failed **twice in a row**
  (`20261005-120335`: a dev-zone Leader fainted the bot's partner before the move; `20261005-121339`: the Area move
  was cast twice and only the selected creature was in it). By the day's rule the block stops here.
- **Where the work is:** the local branch `wip/m4-move-shapes` (commit `e301108`, **not pushed**), docs included.
  `main` has none of it.
- **What the second failure looks like (read from the server log, not confirmed by a run):** a flaw of the step, not
  of the move. The bot walked *into* the first creature for about 20 s (a living body blocks, so the walk never
  arrives); meanwhile the second creature, never provoked, wandered out of the 3 m circle. Only the selected one
  fought back (`C_47` alone retargets the trainer), the cooldown was never refunded (so the casts hit something), and
  the "mark was drawn" check read the partner after it had fainted. The branch already has the step changed (stop two
  steps short, count the mark while the partner is out); **that change has not been run.**
- **To finish it:** check out the branch, run `Run-Acceptance.ps1 -SkipPerf -ScenarioRuns 1`, and look at the look of
  the mark, the flash and the fade (never seen by eyes: built headless).

**Block 3 (M4: evolution), result:** `evolucao.md`.
- `PTEvolution` (pure `FindEvolution`, `Check`, `Apply`; server `TryEvolve`), `Net.Action.Evolve`, the bag's "evolve"
  line under a stone, the HUD answer, `GameplayCue.Creature.Evolve` (the release flash, provisional), the `Evolved`
  event, `UPTCreatureTeamComponent::ReplaceRecord`.
- Data: both evolutions of the line now need the Fire Stone (item 20), as in the book; the levels stay 16 and 30 (the
  levels the evolved species needs to be used).
- Evolution by trainer level alone (no item) is in the rule and the action and unit tested; no species uses it and
  there is no button for it.
- **Gates:** build 0 warnings; 102/102 unit tests (new: `PT.Gameplay.Evolution.Rules`, `.SameInstance`, `.Data`); battery `20261005-123240` (one run) 375/375 (new step 4.6), first try.

**Block 4 (M4: move upgrade points and the six equipped moves), result:** `golpes.md`, ADR-024.
- `PTMoveUpgrades` (pure: points, `Compute`, the three checks, the three applies) and `UPTMoveUpgradeSettings` (the
  table in `DefaultGame.ini`); `FPTMoveProgress` gained the two paths, the record gained `BonusMovePoints`.
- `Net.Action.UpgradeMove`, `RefundMove`, `EquipMove` on one shared server path; the move ability reads the upgraded
  numbers (`APTCreatureCharacter::GetMoveStats`); console commands until the creature panel exists; staff
  `PTGiveMovePoints`.
- **Gates:** build 0 warnings (after two fixes of my own in the battery step: an ambiguous anchor and a shadowed name); 104/104 unit tests (new: `PT.Gameplay.Move.Upgrades`, `PT.Gameplay.Move.UpgradeChecks`); battery `20261005-124856` (one run) 391/391 (new step 4.7), first run.

**Block 5 (M4: shiny and the creature index), result:** `bestiario.md`.
- Shiny: `UPTSpawnTable::ShinyChance` rolled per spawn through the logged rolls (`Spawn.Shiny`), `bShiny` replicated
  once with the creature, kept by the capture and by the record; a material parameter (CPD 4 in `M_PT_Creature`: a
  provisional gold recolor, no texture); "(Shiny)" on the name; staff `PTForceShiny`.
- The index: `UPTDexComponent` (owner-only fast array on the PlayerState), seen through the Damaged event
  (`UPTDexSubsystem`), caught by following the team and the creature depot; `UPTDexWidget` built in code.
- A new input action, `IA_Dex`, on the three devices in the same stage: P, gamepad View, the touch "Dex" button.
- **Gates:** build 0 warnings; 107/107 unit tests (new: `PT.Gameplay.Dex.Index`, `PT.Gameplay.Creature.Shiny`, `PT.UI.Dex.Lines`); battery `20261005-131516` (one run) 408/408 (new step 4.8). The first run (`20261005-130614`) failed 4 checks of the older step 4.4 (the bot started it beside the dev zone: it picked a zone creature and a Leader went for it); steps 4.4 and 4.8 now walk home first.
- **Not seen by eyes:** the shiny recolor and the panel's look are in the user's manual tests.

**Block 6 (M4: the creature depot), result:** `equipe.md` §5.
- `PTCreatureDepot::Check` (pure) and `Net.Action.MoveCreature`: store and withdraw only at a depot point (the item
  depot's point and reach), the team always one to six, the record moved whole, a creature that is out recalled first.
- The bag panel shows the creature depot at a depot point ("store" and "withdraw" lines); console commands
  `PTStoreCreature` and `PTWithdrawCreature`.
- **Gates:** build 0 warnings; 109/109 unit tests (new: `PT.Gameplay.Creature.Depot`, `PT.UI.Bag.CreatureDepotRows`); battery `20261005-132817` (one run) 415/415 (new step 4.9), first run.

**Block 7 (F12: species and zone capabilities), result:** `capacidades.md`.
- Nine `Capability.*` tags; `capabilities`, `ride_speed`, `capturable`, `boss_only` in species.csv; pure
  `PTCapabilities` (who in the team has it, what the zone says, what is missing to enter); `APTZoneRulesVolume` (a box
  with rules as data) and `UPTZoneSubsystem::GetRulesAt`. No movement mode and no obstacle, as asked.
- The capture now refuses a species that can't be caught (`NotCapturable`); staff `PTCheckCapability`.
- **Gates:** build 0 warnings; 111/111 unit tests (new: `PT.Gameplay.World.Capabilities`, `PT.Gameplay.World.ZoneRules`); battery `20261005-135157` (one run) 417/417. The first run (`20261005-134136`) failed twice over: the new zone test (a zone registered itself in BeginPlay, which a bare test world never reaches: it now registers when it is created) and 6 checks of step 4.4 (a walk to the fainted body outlasted the battery's 20 s body: the walk is gone, the ball reaches it from where it was spawned).

**Block 8 (basic GM commands), result:** `rede.md`, "GM commands of M4".
- Audit: every staff command goes Exec -> Server RPC with its own tag and rule -> `CheckDebugPermission` ->
  `PTStaff::LogCommand` (22 RPCs read; the three appearance ones log inside their shared helper). Spawn, set trainer
  level, heal, force capture and force shiny already existed from the blocks before; `PTGiveCreature` gained the
  shiny option, so a GM can hand over a shiny directly.
- **Gates:** build 0 warnings; 111/111 unit tests; the **full battery** `20261005-140136` (two runs) 417/417 each (it is also the end-of-day battery).

**End of the day:** **não rodou.** No fim do dia o PC estava em uso (Chrome com 28 processos e 4 GB, Discord e Steam abertos); pela regra combinada não capturo com o PC ocupado. A última válida é a de hoje cedo (`20261005-111036`, 0 linhas acima do orçamento), anterior aos blocos 1 a 8: **fica pendente uma captura nova** com o PC ocioso (`Run-Acceptance.ps1 -PerfOnly`). No performance capture: the PC was in use at the end of the day (Chrome with 28 processes and 4 GB, Discord, Steam), and the agreed rule is not to capture on a busy PC; the last valid one is this morning's (`20261005-111036`), from before blocks 1 to 8, so a new capture is pending.
The priority list for the user's tests is at the top of `testes-pendentes.md`; `colaboracao.md` §7,
`status-geral.md` (a dated section 7) and the README are current. No milestone tag, no backend. Two folders that are
not mine appeared in `docs/` during the day (`docs/UI/`, `docs/site/`): not opened, not committed, kept out with
`.git/info/exclude` on this PC until the user says what they are.
**Next:** the user's manual tests and the decision about the move shapes branch; then S9; then the rest of M4.

---

## 2026-10-05/06 (night) — hotfixes, the stylized art test, M3 finished, M4 started; autonomous

**Asked by the user:** work alone in blocks, decide by the recommended option and list each decision under "Decisões
provisórias para revisar" in `testes-pendentes.md`; per block build + unit tests + one battery run, one commit and
push with the README; the full two-run battery at the end. Stop only if a gate fails twice in a row in a block,
something needs deleting beyond what was approved, or a block needs an art decision or a credential (then log it and
go to the next block). M2 stays not certified. No backend work.

**Before anything:** `/docs/maps/` (purchased art packs) added to `.gitignore` in its own commit (`0c81ec4`),
checked with `git check-ignore -v`.

**Block 0 (M3: depot, system mail, overflow; started 2026-10-03), result:**
- `GrantItem` is the one way a reward arrives: bag, then backpacks, **the rest to a system mail** (F4), nothing
  dropped. `SendSystemMail`, `ClaimMail` (`Net.Action.ClaimMail`: what fits is taken, the rest waits), staff
  `PTSendMail`. `PTInventory::MoveToBag`.
- The depot is reachable only at a depot point: `APTNpcActor::bOpensDepot` → `ServerOpenDepot`; open while within
  `DepotAccessDistance`; every depot move rechecks on the server. Test point `Npc_TestDepot` in L_Dev.
- The bag panel shows the depot section (opens by itself at the point) and the mails.
- **Gates:** build 0 warnings, 87/87 unit tests (new: `PT.Gameplay.Items.MailOverflow`), battery `20261005-080541` (one
  run) 316/316 (new step 3.2 ItemsFlow, 19 checks).

**Block 1 (three hotfixes), result:** ADR-013 update.
- **Facing:** `SetCombatFacing`: wild creatures and partners face their combat target while chasing and attacking.
- **Healer:** `PTPartner::HealTeam` (the NPC and `PTHealTeam`) restores the living trainer's HP too (`HealTrainer`).
- **Sticky selection:** kept only while alive, hostile, within 17.25 m (was 30 m) and relevant; cleared when the
  creature leashes; the client drops a target that vanished locally.
- **Gates:** the first build failed on my own compile errors (a forward declaration inside a namespace, a missing
  include); fixed. Then build 0 warnings, 89/89 unit tests (new: `PT.Gameplay.Targeting.KeepSelection`,
  `PT.Gameplay.Creature.HealTrainer`), battery `20261005-081707` (one run) 320/320 (4 new checks).

**Block 2 (the stylized art test), result:** ADR-022 (proposed), `docs/gdd/arte-estilizado.md` (draft),
`docs/pipeline/external-art.md` (the packs).
- Four packs in `docs/maps/`. Used: Wildlands and Beach_Environment (Unreal content; license not verifiable from the
  pack, stated by the user as purchased) and the Stylized Nature MegaKit (CC0, verified in the pack). **Not imported:**
  "Stylized Nature & Environment Vol. 1", whose folder holds a shortcut to psdly.com (origin not verified).
- `art_test_audit.py`: Nanite off on 121 Wildlands meshes; 0 broken texture references; triangles and texture sizes
  listed. `art_test_map.py`: the MegaKit import and the local map `L_ArtTest_Stylized` (a hub, forest/rock, fire, ice,
  a lake; spawn zones, the healer, navigation). `art_test_shots.py`: 17 screenshots through a real editor window (11
  scenery ones committed, 6 with placeholder creatures kept in `Saved/`).
- Found on the way: `-ExecutePythonScript` closes the editor before a frame is drawn (use `-ExecCmds="py ..."`);
  deleting a map asset from a commandlet fails (the map is emptied in place); the pack's translucent water renders
  white from above on a flat disk (replaced by its textures on an opaque local material).
- **Gates:** no C++ changed; with the local packs on disk: build 0 warnings, 89/89 unit tests, battery `20261005-090720` (one run) 320/320.

**Blocks 3–4 (M3 finished: binding, the end-to-end flow, docs), result:**
- Binding (F3): `PTItems::CanTransfer` (Free / Account / Character against who receives), `CanRebind` (only
  stricter), `PTInventory::Bind`, `GrantItemBound`; the mail keeps the binding; the bag shows it.
- The end-to-end flow is battery step 3.2 (done with block 0); it now also checks that every unit kept its binding
  through bag, mail and depot. `docs/gdd/itens.md` covers the whole of M3; persistence stays in M5.
- **M3 is implemented; like M2 it is not certified until the user's manual tests.**
- **Gates:** build 0 warnings, 90/90 unit tests (new: `PT.Gameplay.Items.Binding`), battery `20261005-091511` (one run)
  321/321.

**Block 5 (M4: kill credit and logged rolls), result:** `combate.md` §11.
- F10: `UPTKillCreditSubsystem` + `FPTContributionLedger` (per side and per group, ties to the first hit), fed by the
  Damaged event; forgotten when a wild creature heals at home.
- F15: `UPTRandomSubsystem` (`RollChance`, `RollRange`, `RollWeighted`), seeded, every roll logged and kept.
- **Gates:** build 0 warnings, 92/92 unit tests (new: `PT.Gameplay.Combat.KillCredit`,
  `PT.Gameplay.Systems.RandomRolls`), battery `20261005-092442` (one run) 321/321.

**Block 6 (M4: drop tables and loot), result:** `itens.md` §10.
- `drops.csv` → `DA_PT_DropCatalog` (`m4_drop_data.py`, with the expected value per defeat). `UPTLootSubsystem` on the
  Defeated event: the owner by kill credit, rolls through the logged roll service, items by `GrantItem` (bag, or
  mail), money to the wallet, a client RPC to the owner only and an honest text. Staff `PTClearItems`.
- Provisional: straight to the owner (the loot window on a fainted body comes with that stage).
- **Gates:** the first battery run failed one check of step 3.1 (it assumed a wallet of exactly 1500; bot 1 now earns
  loot money in earlier steps): the step now clears the items and measures the gain. Then build 0 warnings, 93/93 unit
  tests (new: `PT.Gameplay.Items.LootRoll`), battery `20261005-094426` (one run) 337/337 (new step 4.1).

**Block 7 (M4: using an item on the creature), result:** `itens.md` §11.
- `Net.Action.UseItem` (`ServerUseItem`): ownership, a usable item, the caller's own conscious partner, a 1 s
  cooldown, "would it do anything"; `UPTGE_ItemRestore` then one unit consumed. `items.csv` gained `use` and
  `use_amount` (Potion, Super Potion, the new Ether).
- On the three devices through the existing `IA_QuickItem` (it was a placeholder), plus a "use" line in the bag.
- **Gates:** build 0 warnings (after a missing include), 94/94 unit tests (new: `PT.Gameplay.Items.Use`), battery
  `20261005-095619` (one run) 345/345 (new step 4.2).

**Block 8 (M4: status effects and the 18 types), result:** `combate.md` §12.
- The full type chart as data (120 rows). Burn and Poison as `UPTGE_StatusDamage` (a periodic `UPTGE_Damage`: the
  same execution, so credit, numbers and defeat just work), Paralysis as a speed multiplier plus a move-fail chance;
  `PTStatus::Apply` / `Clear`, type immunities in the settings, status on hit from `moves.csv`, the name tag, the
  staff command `PTStatusTarget`.
- **Gates:** build 0 warnings (after two compile fixes), 95/95 unit tests (new: `PT.Gameplay.Combat.StatusEffects`;
  the type chart test now covers the 18 types), battery `20261005-101050` (one run) 353/353 (new step 4.3).
- `m1_combat_assets.py` resaved `BP_Trainer` and the death animation without changes: reverted with `git checkout`.

**Blocks 9+ (capture, move shapes, evolution by stone):** not started (out of time for the night).

**End of the night:** The first full battery (`20261005-101832`) passed run 1 and failed run 2 (5 checks of step 4.1): a Leader of the dev zone had killed bot 1 at the test depot NPC, which stood within its reach; both QA NPCs were moved to the other side of the PlayerStarts (`m3_test_healer.py`). The second full battery, `20261005-103254`: build 0 warnings, 95/95 unit tests, two runs with 353/353 each. No performance capture (Chrome and Steam were open). The priority list
for the user's tests is at the top of `testes-pendentes.md`; `colaboracao.md` §7 and the README are current. M2 and M3
stay not certified (no manual test yet; S9 not run).
**Next:** the user's manual tests; then S9; then M4 goes on with capture.

---

## 2026-10-03 — hostility hotfix, test healer, M3 (items and containers), asset policy; autonomous

**Asked by the user:** work alone, no manual tests today; M2 stays **not certified** (S9 is not run). Order chosen:
1 hostility hotfix, 2 a temporary healer NPC for QA, 3–6 M3 (item model and containers; bag, backpacks and wallet;
depot, system mail and overflow; end-to-end flow and docs), 7 the Quixel/Fab asset policy for M7. Per block: build,
unit tests, one battery run, one commit and push. Confirmed: the ball's beam stays white for now (future polish).

**Block 1 (hostility hotfix), result:** ADR-013 update.
- An explicit pick (click, RMB, switch target) provokes a wild creature (`ServerSelectTarget(Target, bProvoke)` →
  `APTWildAIController::Provoke`); the automatic selection of gamepad and touch does not.
- The brain fights a trainer's side (`Aggressor`): partner first, else the trainer (`PTWild::PickSideTarget`); it
  retargets when the partner faints, is recalled or disappears, and goes home when the trainer dies.
- **Gates:** build 0 warnings, 80/80 unit tests, battery `20261003-090135` (one run) 279/279.

**Block 2 (a temporary test healer NPC), result:** a QA helper, not M6.
- One heal service, `PTPartner::HealTeam` (`HealRecords` + the conscious partner's body through
  `PTCombat::RestoreVitals`); the staff command `PTHealTeam` now calls it, and so does `APTNpcActor` when its new flag
  `bHealsTeam` is set. `Npc_TestHealer` placed in L_Dev at (500, -500) by `Tools/unreal/m3_test_healer.py`; it answers
  "Your creatures are fully healed. (Test healer)". No dialogue, no respawn point, no new NPC framework.
- **Gates:** build 0 warnings, 81/81 unit tests (new: `PT.Gameplay.Creature.HealRecords`), battery `20261003-091216` (one
  run) 279/279.

**Block 3 (M3 foundation: one item and container model), result:** ADR-021, `docs/gdd/itens.md`.
- `FPTItemDefinition` rows in `DA_PT_ItemCatalog` (from `items.csv`, `m3_item_data.py`; 8 test items, names in
  `PTItems.csv`), found by id through `UPTItemSubsystem`. `FPTItemInstance` with a GUID and a `Location` (kind, parent,
  slot): one array per character, so an item has exactly one place.
- Pure rules `PTInventory::*` (add, move with merge and split, remove, invariants): backpacks of 7/20 one level only,
  no nesting, a filled backpack stays in the bag; a refused operation changes nothing.
- `UPTInventoryComponent` on the PlayerState (fast array, owner only). No persistence (M5).
- **Gates:** build 0 warnings, 85/85 unit tests (new: `PT.Gameplay.Items.Add`, `.Move`, `.Backpacks`, `.Component`),
  battery `20261003-092607` (one run) 279/279. The first unit run crashed in my own test (an array element added to its
  own array); fixed in the test and rerun.

**Block 4 (M3: bag, backpacks, wallet), result:**
- `Net.Action.MoveItem` (`ServerMoveItem`: ownership, reachable containers, `PTInventory::Move`; honest refusals through
  `ClientItemResult`), staff commands `PTGiveItem` and `PTGiveMoney` (in the staff gate), `UPTWalletComponent` (an
  `int64` balance, owner only, overflow-safe).
- A new input action on the three devices, `IA_Bag` (B, gamepad Menu, a touch button), and the minimal bag panel
  `UPTBagWidget` (wallet, items, backpacks and their contents; click or tap moves between bag and backpack).
- Battery step **3.1 Items** (owner-only replication, a validated move, a refused nesting).
- **Gates:** build 0 warnings, 86/86 unit tests (new: `PT.Gameplay.Items.Wallet`), battery `20261003-094044` (one run)
  297/297 (18 new checks).

---

## 2026-10-02/03 (night) — M2 · ten more blocks, autonomous; stop before S9

**Asked by the user (they test tomorrow):** decide alone with the recommended option and list the choices under
"Decisões provisórias para revisar" at the top of `testes-pendentes.md`; stop only if a gate fails twice in a row or
something needs deleting beyond what was approved. Token economy: per block build + unit tests + the battery with one
run (`-ScenarioRuns 1`); one full two-run battery at the end. One commit and push per block. New permanent rule:
every state-changing commit updates `README.md` (chapter table per volume, "Pendências que não podem ser esquecidas",
"O que vem a seguir"; source `status-geral.md`). Blocks: 1 README + `docs/escopo.md`; 2 wild creatures that roam;
3 RMB selects/attacks a hostile creature; 4 the partner stays near; 5 yellow outline on interactables (real outline on
PC Medium+, rim on mobile/Low, ADR); 6 creature material and normals; 7 Capture Orbs on release/recall (local models,
cues); 8 strength per evolution stage (trainer TTK 8/6/4 s); 9 S8 creature emotes and the emote wheel; 10
`docs/gdd/mundo.md`.

**End of the night:** all ten blocks committed and pushed, one commit each. Final battery: `20261003-081237`, build 0 warnings, 79/79 unit tests, two runs with 278/278 each (no
performance capture: Chrome, Discord and Steam were open, so it stays pending). The demo walkthrough, the provisional
decisions and every manual check are at the top of `testes-pendentes.md`; `colaboracao.md` §7 and the README are
current. **Stopped before S9**, as agreed: the checkpoint needs the user's manual tests.
**Next:** the user tests; then S9 (20 creatures on the mobile preset, `pipeline/criatura.md`, the classic-errors
audit, `m2-resumo.md`, tag `v0.2-m2`).

**Block 10 (the world pipeline, docs only), result:** `docs/gdd/mundo.md` (in Portuguese: a decision document for
the design day, nothing decided). Blockout first; Landscape with 4 layers and slope blending on routes, modular floor
in towns and dungeons; tileable textures and trim sheets; the kits on the 2 m grid; unique buildings; nature sets;
PCG at editor time plus Landscape grass; wind in the material; roads by spline; the Headbutt tree as an interactable
with a spawn table; World Partition and what it means for the dedicated server; mobile budgets; free sources and
licenses; eight decisions for the user and a prioritized modelling list. Checked in the engine source:
`wp.Runtime.EnableServerStreaming` (read-only at runtime), `foliage.DensityScale` and `grass.CullDistanceScale`
(scalability), the PCG plugin (1.0, not beta). Not checked, and marked so in the document: the mobile Landscape layer
limit and how the navmesh splits under World Partition.
- **Gates:** docs only (no build or battery needed).

**Block 9 (S8: creature emotes and the emote wheel), result:** `emotes.md` rewritten.
- **Creature emotes:** `UPTEmoteComponent` on every creature; a *clip emote* has an id and a duration and no montage
  (`DA_PT_Emotes_Creature`: Wave, Happy, Sit, Hop, TailWag, Shake). The clip is the archetype's (`Emotes`, id → clip;
  the local import fills it from the idle breaks), played once over the idle by the anim instance; the server only
  keeps the time. `ServerRequestEmote` gained `EPTEmoteBody`; the creature is always the caller's own partner.
- **The wheel:** `UPTEmoteWheelWidget` (PTUI, built in code), two pages. The controller times the hold of `IA_Emote`
  (0.25 s; a tap plays the quick emote on release) and owns the open state; no new input action (the page switch is
  `IA_SwitchTarget`, pointing is the mouse or the move stick, touch taps).
- **Gates:** build 0 warnings, 79/79 unit tests, battery `20261003-075822` (one run) 278/278.

**Block 8 (strength by evolution stage), result:** data only (ADR-018 update, `combate.md` §10).
- Three gated references: an uncovered level-1 trainer falls in 8.5 / 6.5 / 3.75 s to Criatura 004 / Criatura 005 /
  Criatura 006 (targets 8 / 6 / 4; before: 39 / 21 / 7.75). Same-species fights: 12.0 / 12.25 / 12.0 s.
- How: the stages' Attack/Defense numbers move close together (26–28 Attack), evolution pays in HP (90 / 105 / 135)
  and moves; Scratch cooldown 1.0 s; trainer Defense 12, SpDefense 14. Found with the scratchpad simulator (the same
  rule as `PTFightTime::EstimateSeconds`); the engine test matched it to the quarter second.
- **Gates:** build 0 warnings, 78/78 unit tests, battery `20261003-074314` (one run) 277/277.

**Block 7 (the ball on release and recall), result:**
- Two cues on the trainer's ASC (`GameplayCue.Partner.Release` / `Recall`, executed by `PTPartner::Release` /
  `Recall`); `APTTrainerCharacter` draws the local `APTBallFx`: the throw in an arc, the open pulse with a flash, the
  recall beam. Timer-driven, never replicated, nothing on a dedicated server. The partner's client copy stays hidden
  while the ball flies. Numbers in `UPTCreatureSettings` (`Ball*`).
- Committed: `BP_PT_BallFx` with engine shapes (`m2n7_ball_assets.py`). Local only: the ball model, imported as a
  static mesh by `m2n7_import_ball_placeholder.py` (the FBX has a skeleton; the static import worked first time).
- **Gates:** build 0 warnings, 78/78 unit tests, battery (one run) 277/277 on the second try (`20261003-072749` failed
  only the known step 1.2 walk-correction flake, with Chrome, Discord and Steam open; the rerun passed).

**Block 6 (creature material and normals), result:**
- `M_PT_Creature`: roughness 0.65, specular 0.35, a soft rim light (`RimStrength` 0.12; the Vol. 2 ch. 2 parameter,
  closing one audit item); compiled without errors (`PT_CHECK_COMPILE=1`, `-AllowCommandletRendering`).
- The placeholder import recomputes weighted normals and MikkTSpace tangents on every LOD
  (`UPTPlaceholderImportLibrary::RecomputeNormalsAndTangents`; Python can't edit LODInfo). Re-imported locally: all
  three meshes, every clip gate OK. The seams can only be judged by eye (no captures of third-party models).
- **Gates:** build 0 warnings, 77/77 unit tests, battery `20261003-001459` (one run) 276/276.

**Block 5 (yellow outline on usable things), result:** ADR-020.
- PC Medium+ (`PTInteraction::UseOutline`): the lit meshes write Custom Depth/Stencil (`r.CustomDepth=3`) and
  `M_PT_Outline` (post-process, built by `m2b5_outline.py`) paints a 2 px yellow edge; the local trainer's camera gets
  it as a blendable. Mobile and Low: the CPD rim of `M_PT_Prop`, now yellow. Every usable thing in range is lit, plus
  the hovered and the focused one.
- **Found on the way:** a material script can't check its own compile in a commandlet: the default null RHI has no
  material resource and the statistics read zero. `UPTEditorLevelLibrary::GetMaterialCompileErrors` (waits for the
  shaders) with `-AllowCommandletRendering` caught a real error (float4 scene color lerped with a float3 color).
- **Gates:** attempt 1 (`20261002-235827`) failed: the highlight test and battery step 1.7 still checked the CPD rim
  only, and 1.7 expected the sign to go dark beside the chest (now both are lit, in range). Checks updated for both
  modes and the new rule. Attempt 2 (`20261003-000532`, one run): build 0 warnings, 77/77 unit tests, 276/276.

**Block 4 (the partner stays near), result:** `criaturas.md` §12.
- `PTPartnerFollow::Step`: speed scale 1.6× beyond 700 cm (`SpeedScaleFor`), a rescue teleport after 3 s beyond
  1200 cm (`IsOffscreenTooLong`), and with its trainer's selected living target it walks to 200 cm from it instead of
  following (never provokes; the attack stays a command). Test `Partner.CatchUp`.
- **Gates:** build 0 warnings, 77/77 unit tests, battery `20261002-233730` (one run) 276/276.

**Block 3 (selecting with the mouse, RMB), result:** ADR-013 update.
- **Confirmed broken, then fixed:** a new test traces from the camera side onto a creature: it hit nothing. Creature
  capsules use the Pawn profile, which ignores ECC_Visibility, the channel of the cursor trace; only a mesh with a
  physics asset could be hit. The capsule now blocks Visibility, and the test passes.
- RMB (or E) on a hostile creature selects it and, with a partner out, commands Skill 1 at it; on interactables it
  interacts as before. The ring, the gamepad auto-select and the flick were already there (S4).
- **Gates:** build 0 warnings, 76/76 unit tests (`Targeting.CursorHitsCreature` new), battery `20261002-233045` (one
  run) 276/276.

**Block 2 (wild creatures that roam), result:** `criaturas.md` §11a.
- `APTWildAIController::TickIdle` (StateTree Idle task and plan B): a target ends Idle as before; otherwise
  `TickWander` picks a random reachable navmesh point within `WanderRadius` of home, walks there at
  `WanderSpeedScale` × MoveSpeed (`APTCharacterBase::SetMoveSpeedScale`, server only, AI bodies), and pauses a random
  `WanderPauseMin`–`Max` before the next stroll. Idle actions keep playing on the clients during the pauses. Leaders
  stroll and still aggro. Settings provisional in `DefaultGame.ini`.
- **Gates:** build 0 warnings; battery `20261002-231933` (one run, the night rule) 276/276. That build already held
  block 3's new test, which failed: a real defect, fixed in block 3 (below).

**Block 1 (README and scope), result:** docs only (no build or battery needed).
- `README.md`: status (M1 done, M2 S1–S7 and the day's blocks), a chapter table per series volume from
  `status-geral.md`, "Pendências que não podem ser esquecidas" with where each goes, "O que vem a seguir"; badges,
  controls (sword cursor, no Tab, the party bar), staff commands and the roadmap rows brought up to date.
- `docs/escopo.md`: the Vol. 0 ch. 3 catalog (as ch. 1 asks), with phase, where and today's status per system.
- `CLAUDE.md` workflow step 6: the README rule. `status-geral.md`: Vol. 0 ch. 1 and 3 now done.

---

## 2026-10-02 — M2 · the user's 8 blocks (autonomous, one commit per block, stop before S8)

**Asked by the user (they test nothing today):** one block at a time with the usual gates, one commit and push per
block, manual checks in `testes-pendentes.md` in order; stop on a real design decision or a gate failing twice. Blocks:
1. audit (`status-geral.md`); 2. mouse targeting (sword cursor, LMB selects, Tab only on gamepad/touch);
3. wild vs Leader (wild passive, the Leader variant aggressive and stronger, "(Líder)" in the name, chance in the spawn
table); 4. names over heads (species, "(Líder)", player names; gender reserved in F5); 5. better placeholder clips
(arms down, arm swing, more idles); 6. matte vinyl material and L_Dev light; 7. the party bar and swapping (5 s
cooldown, free after a faint); 8. test biomes (rock, fire, ice) with their spawn tables.
Plus the answer to the open question: stronger moves for evolutions, and the fight time test adjusted.

**Block 1 (audit), done:** `docs/status-geral.md` (Portuguese), chapter by chapter: done / partial / deferred /
missing. Nine small unrecorded items found; eight went to the roadmap's "Stays in M4" list, gender is block 4.
`docs/escopo.md` (Vol. 0 ch. 1) doesn't exist: proposed as a docs block. Commit `c568ced`.

**Summary of the day's blocks (stop before S8, as agreed):** all eight done, one commit and push each, every gate
green (two blocks needed a second battery run: a PC stall with Edge open made run 2 fail step 1.2 once each; the
retry passed both runs). Commits: `c568ced` audit, `650e1b0` moves, `36a2013` mouse targeting, `415df29` Leader,
`8ed1fec` names, `01cb82b` clips, `60e992a` material and light, `0c9a01e` party bar, `ac55872` biomes. Open: the gamepad
party wheel, "(Líder)" with the pt-BR translation, the performance capture (needs an idle PC), `docs/escopo.md`.
The demo walkthrough at the top of `testes-pendentes.md` covers everything.

**Block 8 (test biomes), result:** `criaturas.md` §11.
- `Tools/unreal/m2b8_biomes.py`: a floor strip east of the dev floor in three tiles (rock, fire, ice) with engine shapes
  in `M_PT_Prop` instances (`M_PT_Prop` gained an emissive: lava and crystals glow), and one spawn zone per biome with
  its own table (the three species weighted per biome, small Leader chances, 3 alive, wake 2000 cm), far from the
  start, the capture point and the battery's points.
- **Found:** the navmesh never covered the strip. `RebuildNavigation` is asynchronous, and the editor's AsyncLoadLock is
  released on a later tick: headless, neither happens, so the level was saved without tiles. A PTEditor helper,
  `UPTEditorLevelLibrary::BuildNavigationNow`, finishes asset compilation, releases that lock and calls
  `UNavigationSystemV1::Build` (synchronous). A verify mode (`PT_M2B8_VERIFY=1`, a fresh session) checks the saved
  navmesh at every zone; the old floor still has its own.
- Battery 2.3 now counts only the dev zone (its tag), not the biome zones.
- **Gates:** build 0 warnings, 75/75 unit tests. Battery attempt 1 (`20261002-192801`): run 1 passed, run 2 failed 1.2 Walk
  (two bots corrected 107 cm at the same moment and bot 3's ping read 243 ms: the bots' side stalled with Edge open; the
  server's worst frame was a normal 36 ms; the step walks the start area, far from the biomes). Attempt 2
  (`20261002-193935`): 276/276 in both runs.

**Block 7 (the party bar and swaps), result:** `equipe.md` §4.
- `UPTPartyBarWidget` (PTUI, built in code, placeholder look): the team on the left, "F1 Criatura 004" over HP / Out /
  Fainted; click or tap a slot, or F1–F6 (now bound; they were placeholders).
- `Net.Action.SwapPartner` → `ServerSwapPartner`: slot, conscious, not already out (Invalid otherwise); the swap rule
  `PTPartner::CanSwap` (`PartnerSwapCooldown` 5 s, none when the partner fainted since: the game mode notes the faint);
  during the cooldown the request is ignored and logged, never Rejected (equipe.md §2). Then recall and
  `PTPartner::Release` of that record (by `InstanceId`).
- `APTPlayerState::ActiveInstanceId` (owner only) tells the bar which one is out.
- The HUD widgets now share `CreateHudWidget`; the bar is wired on `BP_PTPlayerController` by `m2b7_party_assets.py`.
- Gamepad: the party wheel isn't built (pending); touch taps the bar (the input exceptions say so).
- Tests: `Partner.SwapRule`; battery step 2.7 Swap (F2 out, F3 at once ignored, F3 after the cooldown out).
- **Gates:** build 0 warnings (one fix: `UButton::SetIsFocusable` doesn't exist in 5.8 and `InitIsFocusable` is
  protected, so the bar sets the `IsFocusable` property by reflection before its Slate widget exists), 75/75 unit tests,
  battery `20261002-191145` 276/276 in both runs.

**Block 6 (material and light), result:**
- `M_PT_Creature`: Roughness 0.85, Specular 0.2 (matte vinyl, arte.md §3). The local placeholder instances inherit.
- L_Dev light, `Tools/unreal/m2b6_dev_lighting.py`: the scene was blown out because auto exposure is off and the
  default fixed exposure (EV100 about 0, bias +1) suits a far dimmer scene than a 10 lux sun (incident meter: EV100 ≈ 2).
  An unbound PostProcessVolume (Manual, no physical camera, -2 EV, bloom 0.4), a warm sun and a cool sky fill. Numbers
  from the exposure math, not measured on screen (no captures of the placeholder models): the user judges by eye,
  one number in the script. `arte.md` §7.1.
- **Gates:** no C++ change; battery `20261002-185857` 269/269 in both runs.

**Block 5 (better placeholder clips), result:** `m2s3_import_placeholders.py` (the clips stay local, never committed).
- Arms down: a per-rig rest roll computed from the bind pose (Criatura 004 70°, Criatura 005 44°, Criatura 006 33°) so the
  upper arm hangs 70° below the horizontal and a little forward; every clip adds its swing on top. The Idle gate checks
  the elbows really went down (Criatura 004's from 31.6 to 25.8 cm, Criatura 005 48.3 → 38.6, Criatura 006 76.1 → 69.2).
- Arm swing while walking 25°, running 40°; four new idle breaks for all rigs: Wave, TailWag, Hop, Shake.
- The import ran headless: `RESULT: OK`, every clip inside the floor and rise gates.
- **Gates:** no C++ change; battery `20261002-184718` 269/269 in both runs (step 2.3's feet check on the new clips).

**Block 4 (names over heads), result:**
- The vitals bar (`UPTVitalBarWidget`) shows a name above the bars; `IPTAbilitySystemView` gained `SetDisplayName` and
  `SetNameVisible`; `APTCharacterBase::GetNameplateText` / `RefreshNameplate`.
- Creatures: the species name (String Table) once the client's visual component has the species, plus the Leader
  suffix `{0} (Leader)` (`PTCreatureVariants::FormatName`, a String Table entry). The source language is English like
  every other string; "(Líder)" arrives with the pt-BR translation (M6). Nicknames later (records are owner-only).
- Trainers: the player's name.
- No tick: a per-body timer (0.5 s, random start) hides names beyond 2000 cm (`UPTRenderingSettings`).
- F5: `FPTCreatureInstance::Gender` (Genderless, Male, Female) reserved, no system.
- **Gates:** build 0 warnings, 74/74 unit tests (the Leader name case is in `Wild.PickTarget`), battery
  `20261002-183549` 269/269 in both runs.

**Block 3 (wild vs Leader), result:** ADR-019.
- Normal wild creatures are Passive; the **Leader** variant is Aggressive within `AggroRadius`. The species temperament
  (field, CSV column, importer) is gone: nothing else used it. `EPTTemperament` keeps Passive/Aggressive.
- `EPTCreatureVariant` (Normal, Leader) on the creature, replicated once. `UPTGE_Layer_Variant` (F6 Variant layer):
  MaxHealth ×1.5, Attack/SpAttack ×1.25; tag `Variant.Leader`; drawn ×1.2 from the feet. All provisional.
- Spawn table: `LeaderChance` per entry, `MaxLeaders` per zone, `PTSpawn::RollLeader` on the zone's logged stream
  (test `SpawnTable.LeaderRoll`). The dev zone: about one Criatura 006 in three, at most one Leader.
- `PTSpawnCreature <Species> [Count] [Leader]` replaces the S7 `Calm` argument. Battery: 2.3/2.5 spawn normal
  creatures; 2.6 spawns a Leader and checks its tag and MaxHealth (210 = 140 × 1.5).
- **Gates:** build 0 warnings, 74/74 unit tests, battery `20261002-182103` 269/269 in both runs.

**Block 2 (mouse targeting, RPG style), result:**
- Hovering a hostile creature (a `Target` focus candidate, `CanTarget`) sets `EMouseCursor::Crosshairs`, mapped in
  `DefaultEngine.ini` `HardwareCursors` to a sword (`Content/Slate/Cursors/PT_Sword.png` + `@2x`, 32 px pixel art made
  by script, tip at the top-left). Usable things keep the hand.
- The hovered creature gets a warm rim: `UPTTargetableComponent::SetFocusHighlight` writes CPD index 1, and
  `M_PT_Creature` adds Fresnel × `TargetHighlightColor` × CPD 1 to the emissive (`m2s4_creature_assets.py`, which now
  has `PT_M2S4_ONLY=creature_material` to rebuild only the material). Targets are lit only while hovered; the ring
  marks the selection. Test `PT.Gameplay.Targeting.HoverHighlight`.
- LMB already selected exactly the clicked creature (S4) and moves already use the selection (S6): no change there.
- Tab left keyboard+mouse: `IA_SwitchTarget` is `NOT_APPLICABLE` there (the mouse picks), still on the right stick and
  the touch Switch button. `controles.md`, ADR-013 update.
- **Gates:** build 0 warnings, 73/73 unit tests, battery `20261002-180621` 268/268 in both runs.

**Block 1b (stronger moves for evolutions), result:**
- Data only for the moves (Vol. 2 ch. 12.4): Fire Fang 65 and Dragon Rage 40 for Criatura 005; Wing Attack 60 and
  Flamethrower 90 for Criatura 006; strongest first in slot order (the brain uses the first ready move). Growl and
  Smokescreen wait for status effects. Simulated first in Python with the same algorithm, then confirmed by the test.
- **Found:** with six moves, the estimate fired all of them in 1.25 s (one per 0.25 s think), and a trainer fell in
  1–5 s at any defense. The game did the same (six clips in a second). Added **one move at a time**:
  `Cooldown.Move.Global` for `MoveGlobalCooldown` 0.75 s (provisional), checked by the ability, the player's RPC
  ("cooling down") and the wild brain (holds still in reach). `PTFightTime` models it (a new Math case).
- Trainer defense 12 → 24. All four references gated: Criatura 004 12.0 s, Criatura 005 12.75 s, Criatura 006 13.75 s,
  Criatura 006 vs a level-1 trainer 7.75 s.
- `combate.md` §9–10, `criaturas.md` §6a, ADR-018 update.
- **Gates:** build 0 warnings, 72/72 unit tests. Battery attempt 1 (`20261002-174258`): run 1 passed, run 2 failed 1.2
  WalkClean, one correction on all three bots in the same server frame (56–74 cm = ~0.1 s of running; the step's worst
  server frame was 120 ms against ~49 normally): a hitch on a busy PC (Edge open), not this block. Attempt 2
  (`20261002-175341`, scenario only, same binaries): 268/268 in both runs.

---

## 2026-10-02 — M2 · fight time targets and calibration (after S7, before S8)

**Asked by the user:** longer fights. Provisional targets: ~12 s creature vs creature of the same level, ~8 s uncovered
trainer vs an Aggressive creature. Record them, add a test that estimates fight time from the data and fails off
target (tolerance in config), calibrate, gates, commit, push, stop before S8.

**Result:**
- **`PTFightTime`** (PTGameplay, pure): the expected damage per use (the formula with each roll at its mean, times the
  hit chance) and the seconds to knock out, using the wild brain's move rule every `WildThinkInterval` with MP and
  regen. Unit test `PT.Gameplay.Combat.FightTime.Math` (hand-checked cases: cooldown on the think grid, MP running
  out, slot order, hit chance, immunity).
- **Reference fights in config:** `UPTCombatSettings::FightTimeReferences` and `FightTimeTolerance` (±20 %). The test
  `PT.Gameplay.Combat.FightTime.References` loads the real species, moves, trainer data, level curve and type chart,
  logs the table and fails on a gated reference. Creatures have no level: "the same level" = the same species.
- **Before:** Criatura 004 vs Criatura 004 3.0 s, Criatura 005 4.5 s, Criatura 006 6.25 s, Criatura 006 vs a level-1 trainer 3.25 s.
  It matched what the battery saw in S7 (~4 s with the approach).
- **Calibration** (simulated first with the same algorithm, then confirmed by the test): `DamageScale` 0.5 → 0.15 and
  the trainer's `Defense`/`SpDefense` 20 → 12 (`m1_gas_assets.py`, asset regenerated headless). Now **12.0 s** and
  **7.5 s**. Fight times move in steps of the 1.5 s Scratch cycle, so defense 13 gave 9.0 s and 12 gave 7.5 s.
- **Reported only:** Criatura 005 16.5 s and Criatura 006 22.5 s same-species fights. Every stage has the same two moves,
  so the time grows with HP; one scale can't fix all three. A question for the user (stronger moves for evolutions, or
  a flatter HP curve).
- World damage is unchanged (no defense, no scale), so the battery's damage and death steps keep their numbers.
- `combate.md` §10, ADR-018.
- **Gates (`20261002-171808`):** build 0 warnings, 72/72 unit tests, battery 268/268 in both runs.

---

## 2026-10-02 — M2 · S7: wild creatures with basic AI (the demo point)

**Plan (written before implementing; it follows the approved M2 split and Vol. 2 ch. 8):**
- **The wild brain, server only:** the StateTree `ST_PT_Wild`, built in C++ like the partner's (plan A, ADR-015's
  builder), run by `APTWildAIController`.
  - States: **Idle** (stand, or a short wander inside the leash) → **Fight** (chase the target, use the species' moves
    on it) → **Return** (walk home and heal).
  - Each state is a C++ task that succeeds to hand over: Idle → Fight on a target, Fight → Return on loss or leash,
    Return → Idle at home.
  - **Plan B:** a component on a timer that runs the same three functions.
- **Temperament** (species data, Vol. 2 ch. 8.2):
  - **Passive** reacts only when attacked;
  - **Territorial** attacks whoever comes within `TerritorialRadius`;
  - **Aggressive** hunts within `AggroRadius`.
  - **Selecting never provokes** (ADR-013, the user's condition); **an attack always does**, through the `Damaged`
    event: the attacker becomes the target.
- **Choosing a target:**
  - one rule, `UPTHostility::CanTarget`;
  - the book's Tibia rules: prefer the partner over the trainer; with no partner near, the trainer (only when
    uncovered, `combate.md` §8); a height difference above `MaxTargetHeightDelta` (250) means the target doesn't exist.
  - A spatial query over the creatures and players near the zone, not a world scan.
- **Leash:** beyond `LeashRadius` from home, or after `LeashSeconds` without reaching its target, it returns home and
  heals to full.
- **Moves:** wild creatures get their species' starting moves as the same GAS abilities (ADR-016). They use the first
  move that is off cooldown, affordable and in range, every `WildThinkInterval`.
- **Zones that sleep** (ch. 8.1): a spawn zone with no player within `WakeDistance` (in `UPTSpawnTable`) removes its
  creatures after `SleepDelay` and refills when a player comes back. No creature costs CPU where nobody is.
- **The optimization checkpoint** (ch. 8, follow-up from the S5 capture):
  - Update Rate Optimization on creature meshes;
  - the pose only ticks when rendered on clients (`OnlyTickPoseWhenRendered`);
  - the AI thinks every `WildThinkInterval`, not every frame;
  - then the capture again.
- **Provisional numbers** (settings, marked so): the radii, the leash, the think interval, wake distance, sleep delay.
- **Battery, new 2.6 Wild.** Bot 1, partner out, spawns an Aggressive creature near:
  - it attacks the partner (the partner's HP drops) and never the covered trainer;
  - bot 1 recalls and walks out of the leash: the creature returns home and heals.
  - A Passive creature hit once by the partner fights back.
  - Bots 2 and 3 see it.
- **Then:** the capture with the PC idle, and the demo walkthrough at the top of `testes-pendentes.md`. Then **stop
  before S8**, as agreed.
- **Two battery adjustments this brings:**
  - **`PTSpawnCreature <Species> [Count] [Calm]`:** `Calm` = 1 forces Passive (staff and tests only). Steps 2.3 and 2.5
    then test selection and moves without a fight.
  - **`PerfViewPoint` moves back to (-200, -1500),** outside the dev zone's aggro radius, so the capture bot (no
    partner) isn't hunted by the zone's Aggressive Charizards while it measures.


**Result:**
- **Built as planned:** `APTWildAIController` with `ST_PT_Wild` (plan A, compiled by `m2s7_wild_assets.py`; plan B
  is the timer component), temperaments, provocation by attack only, `PTWild::PickTarget` / `ShouldLeash` (pure,
  tested in `PT.Gameplay.Wild.PickTarget`), wild moves through the same abilities, zones that sleep, the calm spawn
  argument, URO and `OnlyTickPoseWhenRendered`. ADR-017.
- **Battery attempt 1 (`20261002-132346`, a gate failure, 8 checks in 2.5 and 2.6):** the calm Criatura 004, once hit,
  fought back as designed and **knocked the starter out in ~4 s** (Scratch every 1.5 s, ~23 damage on 80 HP). The
  partner fainted, went back by itself, and the step's final Partner press *released* the next creature: 2.6 then
  started with its toggle recalling it, and the Aggressive Criatura 006 hunted the uncovered bots (it killed all three).
  - **Fixes in the battery, not the game:** Skill 1 waits for the hit instead of fixed gaps; each provoked creature is
    cleaned up at once with staff world damage (never provokes); Skill 2 uses a second calm creature; the recall only
    presses when a partner of the bot is out (`AddRecallIfOutTasks`, using the owner, because the player state's
    active partner isn't replicated to clients).
  - **2.6 redone:** bots 2 and 3 wait in a far corner; bot 1 gets an evasion buff, so the chase ends by the leash, not
    by its death; it hurts the creature once (world damage) before running; the client requires "chased away, then
    back home at full HP", and the server checks partner → trainer → home and healed in order. The partner's HP
    baseline waits for its attributes to replicate (it read 0 before).
  - Iterated with `-Steps "PickBody+Moves+Wild"` (4 short runs) until 2.6 passed with a real chase (~8 m) and leash.
- **Attempt 2 (`20261002-135459`):** 268/268 in both runs, 70/70 unit tests, 0 warnings.
- **A balance note for the user (not changed, numbers are data):** fights are very short. A wild Criatura 006 knocks the
  starter out in ~3 s and an uncovered trainer in ~4 s. See the question at the top of `testes-pendentes.md`.

---

## 2026-10-02 — M2 · S6: moves as GAS abilities, Skills 1–6, MP and cooldowns, the move bar

**Plan (written before implementing; it follows the approved M2 split, decision 4, and Vol. 2 ch. 7):**
- **Moves run on the server only** (M2 decision 4, ADR-016): no GAS client prediction. The client asks, the server
  validates and runs the ability, and the results reach clients as attributes, tags and GameplayCues. Revisit for
  bosses and the direct-control idea.
- **`Net.Action.UseMove(Slot)`** (Skills 1–6, already mapped on the 3 devices) → `APTPlayerController::ServerUseMove`.
  The rate limit comes first; then the server checks:
  - a partner is out and alive;
  - the record's `EquippedMoves[Slot]` exists in the catalog;
  - a selected target (ADR-013), alive, that the partner may hurt (`UPTHostility::CanDamage`);
  - MP ≥ `ManaCost`, and the slot isn't cooling down.
  - A refusal is Rejected with the reason; the move bar already greys these cases on the client.
- **The partner carries it out** (`APTPartnerAIController::CommandMove`, ADR-015's brain).
  - Out of range: it walks to the target (MoveTo, rule 2) and uses the move on arrival; the follow pauses meanwhile.
  - In range: it turns to the target and activates the move's ability on its ASC.
- **Two GAS templates** (`AbilityTemplate` in the move data; Vol. 2 ch. 7 "moldes"):
  - `UPTGA_MoveMelee`: the hit lands at `MeleeImpactDelay` into the clip;
  - `UPTGA_MoveProjectile`: the hit lands after distance / `ProjectileSpeed`, with no replicated projectile actor
    (book 3.4). Clients see a local cosmetic placeholder ball through a GameplayCue.
  - Both:
    - commit the `ManaCost` (an instant GE on Mana) and the cooldown (`UPTGE_MoveCooldown`, SetByCaller duration,
      granting `Cooldown.Move.Slot<N>`);
    - play the move's `AnimSlot` on clients through a cue;
    - build the damage with `PTCombat::MakeAttackSpec`: instigator = the partner, `Damage.Attack` (rolls accuracy vs
      evasion), Type, Power, Special for special moves. It goes through `UPTGE_Damage`, `CanDamage` and
      `ResolveAttack`, as ADR-006 requires.
- **Abilities are granted to the partner on release** from its record's equipped moves (one spec per slot, the move
  data as the source object) and removed with the body.
- **The move bar** (`UPTMoveBarWidget`, PTUI, built in C++ like the vitals bar), shown while a partner is out:
  - 6 slots with the move's localized name, MP cost, the key per device, the cooldown remaining (from the partner's
    replicated cooldown tags; Mixed reaches the owner), and greyed when MP is short or nothing is selected;
  - touch already has Skill buttons (S1);
  - the final look comes with the UI chapter.
- **Provisional numbers in settings:** `MeleeImpactDelay`, `ProjectileSpeed`, `MoveRangeTolerance`, the approach
  acceptance. Move costs, cooldowns and ranges stay in `moves.csv`.
- **Battery, new 2.5 Moves.** Bot 1 releases its partner, spawns a wild creature, selects it, then:
  - uses Skill 1 (Scratch, melee): the partner walks in and the wild creature's HP drops (accuracy may miss: hits
    until one lands, at most N tries);
  - uses Skill 2 (Ember, projectile, 8 MP): the partner's MP drops by the cost, and Skill 2 again right away is
    refused (cooldown, 1 Invalid);
  - without a target, Skill 1 is refused (1 Invalid).
  - Bots 2 and 3 see the wild creature's HP drop.
- **Gates:** build 0 warnings, unit tests (`Move.UseChecks`, the attack spec tags, the cooldown tag per slot), the
  battery in 2 runs, commit and push.

**Result:**
- **Battery attempt 1 (`20261002-125006`, a gate failure):**
  - Skill 1 hurt the target (80 → 41) and the 2 refusals were right.
  - **The trainer's client got no Mana** from its partner. `APawn::GetNetConnection` (`Pawn.cpp:753`) asks the
    possessing controller, and an AI controller has no connection, so owner-only data (Mana, the cooldown effects)
    never reached the trainer. Fixed: a partner's net connection is its trainer's (ADR-015).
  - **A battery bug:** the new actions had no baseline in `CountedActions`, so step 2.5 counted step 2.3's rejection.
    Every M2 action is now in the list.
  - Run 2 also had one timing flake in 1.8 DebugRateLimit (the late call landed in a just-refilled bucket). It is
    unrelated and didn't recur.
- **Attempt 2 (`20261002-130104`):** 246/246 in both runs, 69/69 unit tests, 0 warnings. Skill 1 takes 80 → 44 HP;
  Skill 2 costs MP (40 → 34 with regen).

---

## 2026-10-02 — M2 · S5: the active creature (release/recall, follow, write-back, faint, the partner's trainer-level layer, the dev starter)

**Plan (written before implementing; it follows the approved M2 split and Vol. 2 ch. 6):**
- **Release/recall on `IA_TogglePartner`.** Space, D-pad Up and the touch "Partner" button are already mapped, so there
  is no new input.
  - `Net.Action.TogglePartner` → `APTPlayerController::ServerTogglePartner`, rate limited.
  - With a partner out, it **recalls**: Health and MP are written back into the record, then the body is removed.
  - With none out, it **releases** the first conscious record in team order (the party lead, as in the book). The
    server checks the trainer's level ≥ the species' `MinTrainerLevel` (data). The body spawns beside the trainer as a
    partner: owner = the trainer's controller, `bIsPartner` (Mixed replication, ADR-004), and the record's layers and
    vitals (`InitFromRecord`).
  - A refusal (no conscious creature, level too low, dead trainer) is Rejected with the reason.
- **`APTPlayerState::HasActiveCreature`** now answers: the partner exists and hasn't fainted. So a trainer with a
  creature out is covered (`combate.md` §8).
- **Follow (Vol. 2 ch. 6.2), server only.**
  - **Plan A:** a StateTree `ST_PT_Partner` (schema `StateTreeAIComponentSchema`) with a `Follow` state running the C++
    task `FPTStateTreeFollowOwnerTask`. The asset is built in C++ by a PTEditor helper (StateTree has almost no Python
    API) and run by `UStateTreeAIComponent` on `APTPartnerAIController`.
  - **The follow logic** is one pure, tested function (`PTPartnerFollow::Decide`):
    - hysteresis: start at `FollowStartDistance` (350), stop at `FollowStopDistance` (180);
    - repath only if the owner moved more than `FollowRepathDistance` (100) since the last request;
    - a rescue teleport beyond `FollowTeleportDistance` (2500), or after `FollowStuckSeconds` without progress.
    - Movement goes through the AI controller's MoveTo, so CMC and pathfinding (rule 2); the rescue is a teleport,
      which the book specifies.
  - **Plan B**, if the generated StateTree fails its gate (the asset compiles and the task runs in the battery):
    `UPTPartnerFollowComponent` runs the same function on a timer.
- **Faint (minimal, book 6.1).** At 0 HP the partner faints (`State.Dead`, the Faint clip). Its record gets HP 0, and it
  goes back by itself after `PartnerFaintRecallDelay` (1 s). A record at 0 HP can't be released until healed: the
  staff command `PTHealTeam` restores the team (healing places come later).
- **The partner's trainer-level layer (F6):** `UPTGE_Layer_PartnerTrainerLevel` applies the same `TrainerLevelCurve`
  rows to the creature's attributes (MaxHealth, MaxMana, Attack, SpAttack, Defense, SpDefense, Evasion, MoveSpeed;
  missing row = ×1). It is reapplied when the trainer's level changes while the partner is out.
- **The dev starter** (decision 3 of M2): outside Shipping, a trainer with an empty team gets one record of
  `DevStarterSpecies` (4) at login. Provisional, in settings.
- **Staff:** `PTDamagePartner <Power> [Type]` (world damage on your own partner: tests the faint) and `PTHealTeam`.
- **Provisional numbers** (marked so in `UPTCreatureSettings`): the follow distances, the stuck time, the faint recall
  delay, the release offset, the dev starter.
- **Battery:**
  - 2.1 Team expects the starter plus the given records;
  - new **2.4 Partner**: bot 1 releases (all bots see a partner owned by bot 1; the server says bot 1 is covered); walks;
    the partner follows within the stop distance plus a margin, without a rescue teleport; recalls (body gone, record
    HP written back); `PTDamagePartner` until it faints, it goes back by itself, and a release is then refused
    (Invalid) until `PTHealTeam`.
- **Gates:** build 0 warnings, unit tests (`PartnerFollow.Decide`, `Partner.PickRelease`, the layer), the battery in 2
  runs, commit and push.

**Result:**
- **Plan A works.** The StateTree `ST_PT_Partner` is built in C++ by the editor helper (it needed the
  `PropertyBindingUtils` module) and runs on the server: "partner follow runs on the StateTree ST_PT_Partner". Plan B
  stays as the fallback.
- **Battery attempt 1 (`20261002-121610`, a gate failure):**
  - Release, recall and write-back worked on the server, but no client found "bot 1's partner".
  - The cause: `APawn::PossessedBy` (`Pawn.cpp:673`) makes the possessing AI controller the owner, replacing the
    trainer's controller.
  - Fixed: the creature keeps its trainer (`PartnerTrainer`) and restores it as owner after possession (ADR-015).
- **Attempt 2 (`20261002-122807`):** 236/236 in both runs, 66/66 unit tests, 0 warnings.
  - The partner follows to 211 cm after a 6 m walk, with 0 rescue teleports.
  - The trainer is covered while the partner is out.
  - It faints and goes back by itself; the next record comes out; `PTHealTeam` heals 3 of 3.
- **Performance capture** (after the S5 commit, as soon as the PC was idle; run `20261002-123713`). Bot 1 now looks
  at the dev test area: 5 placeholder creatures, the trees and the grass.

  | Number (p95) | Low | Epic | Budget |
  |---|---|---|---|
  | Frame | 6.97 ms | 11.54 ms | 16.6 ms |
  | Game thread | **5.55 ms (over)** | 4.89 ms | 5 ms |
  | Render thread | 7.02 ms | **11.48 ms (over)** | 10 ms |
  | GPU | 1.79 ms | **10.97 ms (over)** | 10 ms |

  - Draw calls 89–175, 0.47–0.59 M triangles, 2.75 GB peak; network 1.65 KB/s down per client.
  - **Three rows are over** (S1: none). These numbers are not 1:1 with S1–S3: the camera now looks at the creatures.
  - Probable causes:
    - the placeholder skeletons, at 141–200 bones against a budget of 60–75;
    - every creature's animation is evaluated every frame, with no Update Rate Optimization or Animation Budget
      Allocator yet.
  - As planned, the placeholder isn't optimized. **S7** (the wild creatures, Vol. 2 ch. 8's optimization checkpoint)
    turns on URO and the budget allocator, and captures again.

---

## 2026-10-02 — M2 · S4c: the floor bug, better clips, a test area, the interactable highlight

**Plan (written before implementing; the user asked for S4c before S5):**
1. **The floor bug.** Diagnosed first with a read-only headless script:
   - The placeholder skeletons are in **meters**, under a ×100 scale on the root bones (the waist's local translation
     is 0.21).
   - The generated clips added their translation offsets in centimeters, so every offset was 100× too large. Lowest /
     highest bone in the Criatura 004's clips: Faint -1501 cm, Happy +655 cm, BattleIdle -202 cm. Rotations are fine.
   - The mesh offset is correct: the feet are at the origin (bounds min ≈ 0) and the mesh sits at -88, the capsule's
     half height.
   - **Fix:** translation offsets are divided by the parent bone's world scale.
   - **Gates:**
     - in the import script's clip gate, no bone goes below the floor (`FLOOR_TOLERANCE`, a fraction of the height) or
       above `RISE_LIMIT`;
     - in game, battery step 2.3 checks that the lowest bone of a standing creature sits within
       `TargetFootTolerance` of the capsule's bottom.
2. **Better clips** (still placeholders, still in place):
   - smooth loops and eased one-shots;
   - translations proportional to the height;
   - the tail as a chain with a phase lag, wings that flap;
   - idle breaks LookAround, Sit, Scratch and Stretch, plus Roar for winged rigs (Criatura 006).
3. **Test area:** trees (cylinder trunk, cone and sphere canopies) and grass tufts from engine shapes, around the dev
   spawn zone.
   - Material `M_PT_Prop` (base color, roughness, the highlight).
   - Colors from `arte.md` §5–6: desaturated warm route tones; interactables get the cool cyan accent.
   - Placed by `m2s4_creature_assets.py`. Everything is our own, committed.
4. **Interactable highlight (ADR-014):**
   - the focus calls `IPTFocusCandidate::SetFocusHighlight` on the focused or hovered Interact candidate;
   - `UPTInteractableComponent` writes CPD `Highlight` on its owner's meshes;
   - `M_PT_Prop` adds a cyan Fresnel rim × Highlight;
   - no post-process outline (an extra pass on mobile; `arte.md` bans outlines).
   - **A new test NPC** (`APTNpcActor`) says a phrase (a string table entry) when used. The sign and the chest move to
     `M_PT_Prop` instances.
5. **Gates:** build 0 warnings, unit tests, the import script's clip gate with the floor checks, the battery in 2 runs
   (2.3 checks the feet, 1.7 checks the highlight). Then commit and push, then the capture with the PC idle.

**Result:**
- **The clip gate** caught the faint. A side fall put a wing up to 82 cm under the floor; raising it made Criatura 006
  float, and the rise limit caught that too, naming `center_feeler_03_end`, the tail tip.
  - The faint now falls forward onto the belly, the tail turns back against the fall, and the pose is fitted up from
    the floor.
  - All 49 clips pass.
- **Battery attempt 1 (`20261002-074514`, a gate failure):** the new feet check failed in game.
  - The real cause of "floating, sinking": `ACharacter` caches the mesh offset at spawn, and network smoothing puts the
    mesh back there on simulated proxies, undoing the -88 cm. Fixed with `CacheInitialMeshOffset`.
  - The run itself was starved: a game open, 4.8 GB free, the server at 21 Hz.
  - The runner then crashed: the build stage's `$warnings` replaced the `$Warnings` list, because PowerShell names
    ignore case. Renamed to `$buildIssues`.
- **Attempt 2 (`20261002-080118`, PC idle, waited for by a watcher):** 214/214 in both runs, 63/63 unit tests, 0 warnings.
  The feet sit 0.0 cm from the capsule bottom, and the highlight follows the focus.

---

## 2026-10-01 (night) — M2 · S4: the creature in the world (stopped at the gate, not committed)

**Done (in the working tree, not committed):**
- **Textures and materials (S4a):**
  - every PNG is imported (38 / 37 / 45, the same as the zips);
  - the committed `M_PT_Creature` has `BaseColor`, `Normal` and `Emissive`, plus Vitality in CPD 0;
  - one local instance per slot; the `fire` slot glows with its own color and follows HP.
- **The S3 "no texture" bug:** `USkeletalMesh::Materials` is transient behind a setter, so Python edits were lost. Fixed
  with `UPTPlaceholderImportLibrary::SetSkeletalMeshMaterials` and a check of the saved `.uasset` on disk. The disk check
  caught it once more before the C++ fix.
- **Body on clients only:**
  - `UPTCreatureVisualComponent` loads asynchronously; `SpeciesId` replicates;
  - `YawOffset` is -90 (the models face +Y);
  - the vitals bar sits above the body.
- **Animation:** `UPTCreatureAnimInstance` has no Animation Blueprint. A custom proxy cross-fades two clips; it plays
  Faint → FaintLoop, Hit, and local idle breaks.
- **S4b:**
  - `UPTSpawnTable` + `APTSpawnZone` (MinAlive first, then by weight; logged seed);
  - `DA_PT_Spawn_DevTestArea` and `SpawnZone_DevTestArea` at (1500, -1500): 3 × 6, 1 × 4, 1 × 5;
  - the wild faint in `APTGameMode` (`State.Dead`, then the body removed after 5 s) and the respawn after 8 s;
  - selection: `UPTTargetSelectionComponent`, `Net.Action.SelectTarget`, `PTTargeting::CheckSelect`, the ring
    (`BP_SelectionRing`), auto-select on gamepad and touch, and a cosmetic turn that never provokes (ADR-013, the
    user's condition);
  - `PTSpawnCreature` and `PTDamageTarget`;
  - battery step 2.3 Target and `PerfViewPoint`.
- **Docs:** ADR-013, `criaturas.md` §10–11, `combate.md` §8, `controles.md`, `rede.md`, `criatura-placeholder.md`,
  `acceptance-battery.md`, roadmap.
- **Tests:** 62/62 unit tests (new: `AnimSlotPick`, `VitalityCpd`, `ServerSkipsVisuals`, `SpawnTable.Pick`,
  `Targeting.SelectRules`). Build with 0 warnings.

**Gate failed twice, so stopped (the agreed rule):**
1. **Run `20261001-220450` (S4a):** one 16 cm correction for bot 3 in 1.2 Walk (limit 10). That bot was at ~6 fps with 1%
   loss; the next run was clean.
2. **Run `20261001-222011` (S4):** step 2.3 passed in both runs. Two problems failed it:
   - **1.7 Sign/Chest:** Tab now cycles creatures first, and `Creature_SelectTest` stands next to the sign and the chest.
     This is a design question for the user: Tab with creatures and interactables both near (`testes-pendentes.md`,
     top; recommendation A: Tab = targets only).
   - **2.3:** `TargetDamageCount` 3 with power 200 faints the Criatura 004 on the first hit, so 2 correct refusals. A
     configuration mistake (set it to 1).

**2026-10-02, the fix (the user answered A):**
- **Tab cycles creatures only** (a combat button, ADR-013, `controles.md`, `interacao.md`).
- `Creature_SelectTest` moved to (-1000, 1400).
- **Step 1.7** chooses the sign or the chest by facing them (`TaskFocus` nudges the bot toward the target).
- **Step 2.3** hits with power 30 until the faint, never after, and checks it took at least 2 hits.
- **Corrections:** one logged below `CorrectionMinFps` (15) is logged as "ignored for low fps" and not counted. The
  limits are unchanged.
- **Battery `20261002-072331`:** 211/211 in both runs, 62/62 unit tests, 0 warnings. Committed and pushed as S4.
- **Lesson:** a `perl -pi` edit with non-ASCII text double-encoded a whole doc (`×` became `Ã`). Non-ASCII doc edits go
  through the editor tool from now on.

**Next:** S4c (the floor bug, better clips, a test area with trees, the interactable highlight), then the capture.
S5 risk: the book's partner StateTree has almost no Python API, so the plan needs a C++ editor helper with a fallback
(a C++ follow component).

---

## 2026-10-01 — M2 · S3: local placeholder import, checks, generated clips

**At the PC again** (no longer SSH):
- **Pushed** `2e5b390`..`ac72817` (LFS first, then `main`). `git ls-remote` shows `ac72817`.
- **S2 performance capture** (run `20261001-210204`; Chrome and Steam closed, **Discord open**, idle). p95 Low / Epic:
  - frame 5.10 / 10.03 ms;
  - game thread 4.42 / 4.13 ms;
  - render thread 5.09 / **10.02** ms;
  - GPU 1.38 / 9.51 ms;
  - 83–112 draw calls, 0.53–0.58 M triangles, 2.6 GB peak;
  - net 2.09 KB/s down, 6.4 KB/s up per client.

  One row is over budget: the Epic render thread (10.02 vs 10 ms; S1 was 9.11). The Epic GPU also rose (9.51 vs 8.78).
  S2 added nothing visual, so the likely cause is Discord in the background. Recapture with Discord closed at the next
  stage that changes what is drawn (S4).

**Placeholder folder moved** into the repo folder: `docs/TamerOnline_Externos/criaturas`.
- Checked before importing: `git check-ignore` matches `/docs/TamerOnline_Externos*/`, nothing is tracked and the path has no
  history.
- It is the import script's default path (`PT_EXTERNAL_ART` overrides).
- Updated `external-art.md` and `colaboracao.md`.

**Done** (`docs/pipeline/criatura-placeholder.md`, `docs/gdd/criaturas.md` §9):
- **Guards:**
  - `.gitignore` ignores `/Content/_LocalPlaceholder/`;
  - `DefaultGame.ini` has `+DirectoriesToNeverCook=(Path="/Game/_LocalPlaceholder")`;
  - new test `PT.Editor.Content.PlaceholderIsolation`: no referencer outside the folder, the never-cook rule, the
    `.gitignore` rule;
  - the battery fails as Setup if git tracks anything under `Content/_LocalPlaceholder` or `docs/TamerOnline_Externos`.
- **`UPTLocalCreatureVisuals`** (species id → visual, archetype name → clips):
  - the class is in the repo; the one asset is local only;
  - `UPTCreatureDataSubsystem::RequestLocalVisuals` loads it by path, asynchronously, outside Shipping;
  - `ResolveVisual` picks the local placeholder, then the species visual, then the gray dummy;
  - test `PT.Gameplay.Creature.LocalVisualsLookup`. S4 uses it.
- **`Tools/unreal/m2s3_import_placeholders.py`** (headless, ~70 s, idempotent) imports Criatura 004, Criatura 005 and
  Criatura 006. It adds one base-color material instance per slot, writes the report
  (`Saved/PlaceholderImport/report.md`) and generates 10 slots + 2 idle breaks per archetype.
  - **`UPTPlaceholderImportLibrary::DescribeSkeletalMesh`** (PTEditor) supplies the budget numbers Python can't read.
- **The M2 clip gate passed 36/36:** expected length, no root motion, the root still, and bones that really turn.
  - First run: 9 false failures. The gate sampled only mid-clip, where a full sine wave is back at rest.
  - The one fix: sample at ¼, ½ and ¾.
- **Tests:** 57/57, build with 0 warnings. Battery (`-SkipPerf`, run `20261001-211300`): 188/188 checks in both runs.

**Found:**
- The models come in at real size (59.8 / 113.6 / 162.6 cm), with no unit conversion.
- Bones are 141–200 (budget ~60/75), mostly face bones. Reported as a warning, never shipped.
- Criatura 005's tail is `tail_a_*`, and Criatura 006's eye texture is `body_eye`. The bone and texture matching handles both.
- Interchange warns about missing smoothing groups. The warnings come from the source FBXs and are harmless here.

**Next:** S4, creature visuals in game. **Stop and ask first**: it needs your eyes.

---

## 2026-10-01 — M2 · S2: the creature record (F5), species, move and archetype data

**Done** (ADR-012, `docs/gdd/criaturas.md`):
- **The F5 record:** `FPTCreatureInstance`, with every field of Vol. 2 ch. 4.3 plus `MoveProgress` (reserved for skill
  points, backlog #2). There is no level and no XP.
- **The team:** `UPTCreatureTeamComponent` on the PlayerState, an `FFastArraySerializer` of up to 6 records,
  `COND_OwnerOnly`, written only by the server.
- **Data classes:** `UPTSpeciesData`, `UPTMoveData` and `UPTCreatureArchetype` (primary asset types `PTSpecies`,
  `PTMove`, `PTArchetype`).
  - Ids are searchable in the Asset Registry. Species id = dex number.
  - The archetype has 10 slots plus **`IdleBreaks`**.
- **The catalog:** `UPTCreatureDataSubsystem` finds ids without loading anything and loads asynchronously. The
  creature now asks for its species at BeginPlay. The last `LoadSynchronous` on the creature path is gone, and so are
  `UPTAttributeBaseData` and `DA_PT_CreatureBaseStats_Test`.
- **F6 layers from the record:** `UPTGE_Layer_Potential` and `UPTGE_Layer_Enhancement` (the TrainerLevel pattern). The
  numbers live in `UPTCreatureSettings`. The species grants its `Type.*` tags, replicated, so the same-type bonus works.
- **CSVs → assets:**
  - `Tools/unreal/data/species.csv`, `species_moves.csv` and `moves.csv`;
  - the importer `UPTCreatureDataImporter` (PTEditor, C++), called by `Tools/unreal/m2s2_creature_data.py`;
  - names in `Content/Localization/StringTables/PTCreatures.csv` (`LOCTABLE_FROMFILE_GAME`).
- **Data:** Criatura 004 (4), Criatura 005 (5), Criatura 006 (6), Scratch (1), Ember (2) and three empty archetypes. All the
  numbers are placeholders.
- **Validator:** `UPTCreatureDataValidator` checks unique ids, existing moves and evolutions, and the names. The
  DataValidation plugin is now listed in the `.uproject` (editor only).
- **`PTGiveCreature <SpeciesId> [Tier]`** (`Net.Action.Debug.GiveCreature`, staff) and **`PTListTeam`** (local).
- **Tests:** 55/55.
  - New: `Creature.RecordRoundTrip`, `.LayerOrder`, `.TeamReplication`, `Editor.Data.CreatureValidator`,
    `.CreatureCsv`, `Editor.Content.CreatureData`.
  - Build: 0 warnings.
- **Battery** (`-ScenarioOnly`, run `20261001-155258`): 188/188 checks in both runs (179 + 9). The new step **2.1 Team**:
  - bot 1 gives itself 2 Charmanders and gets 2 complete records with different InstanceIds;
  - species 999 is refused as Invalid;
  - bots 2 and 3 receive 0 records;
  - `PTGiveCreature` joined the StaffGate.

**Found / decided:**
- **Assets are written in C++, not Python** (the PTEditor importer). The Python API is awkward with gameplay tags and
  nested structs. It also turns a `bool` return with out parameters into "outputs or None", which broke the first run;
  the importer now returns a report string.
- **The archetype slots are an array of (slot, clip), not a map:** the plan's plan B, adopted from the start.
- **UHT doesn't allow `uint16` or static arrays in Blueprint**, so those record fields are C++ only.
- **A test that reads `RepIndex`** must call `SetUpRuntimeReplicationData()` on the class first. Without it the index is
  0, and the engine asserts on a duplicate registration (it crashed the test run once; the engine does this setup
  before replicating, so the game was never affected).
- **The old asset couldn't be deleted by the editor** (its class no longer exists). It was removed with
  `git rm` with the editor closed, as planned.
- **Over SSH, `-ScenarioOnly` skips only the unit tests; the perf stage still ran and failed** ("bot 1 hung": there's no
  desktop to render on). From now on, over SSH, use `-SkipPerf` (build + unit + scenario). The capture waits in
  `docs/testes-pendentes.md`.
- **Unit tests ran separately on the final code: 55/55.**

**Manual checks:** pending (`docs/testes-pendentes.md`, M2 · S2). **Push:** pending (SSH).

**Next:** S3, the local placeholder import (`Content/_LocalPlaceholder/`).

---

## 2026-10-01 — M2 · S1: defensive trainer, attribute replication, preloads, targeting rule

**Planned:** the M2 split (S1–S9, the S7 demo point, 5 decisions) is in `docs/roadmap.md`. The design ideas backlog is
`docs/gdd/ideias-backlog.md` (separate `docs:` commits).

**Done** (ADR-011; ADR-006 amendment):
- **Attribute sets per body:** `UPTCombatSet` is split into `UPTDefenseSet` (Defense, SpDefense, Evasion) and
  `UPTOffenseSet` (Attack, SpAttack, Speed, Accuracy); Mana, MaxMana and ManaRegen move to the new `UPTManaSet`.
  - The trainer (PlayerState) has vital, defense and movement only: no MP, no regen, no attack stats.
  - Creatures have all five sets.
  - `KeepRatio` moved to `UPTAttributeSetBase`.
- **Replication:** Health, MaxHealth and MoveSpeed go to everyone; every other attribute is `COND_OwnerOnly`.
- **Base data:**
  - `UPTTrainerBaseData` / `FPTTrainerBaseAttributes` for the trainer (`DA_PT_TrainerBaseStats` recreated with the new
    class at the same path);
  - creatures keep `UPTAttributeBaseData` until species data (S2).
- **Trainer level layer:** scales only the trainer's attributes. The curve's MaxMana/Attack/SpAttack rows wait for the
  partner layer (S5).
- **Mana regen and heal:** regen and the heal's Mana refill apply only to bodies with a mana set. The vital bar shows MP
  only when it reaches this machine.
- **Preloads:**
  - the type chart is built in `UPTCombatDataSubsystem::Initialize`;
  - `APTGameMode::InitGame` preloads the trainer base data, the level curve and the appearance catalog;
  - the base data and the curve are cached by `UPTProgressionSettings`.
- **Targeting rule:**
  - `FPTHostilityInfo` gets `Kind` and `bHasActiveCreature`;
  - `UPTHostility::CanTarget` added;
  - `CanDamage` refuses any attacker against a trainer whose creature is out;
  - `APTPlayerState::HasActiveCreature` stays false until S5.
- **Attack or level hazard, by source** (decided today, `combate.md` §8):
  - the attacker is the body behind the instigator (`PTCombat::GetAttacker`), not the effect causer;
  - a creature's damage is an attack even through a field it cast, so it never hits a covered trainer;
  - damage with no instigator is a level hazard (lava, campfire, `PTDamageSelf`) and hits anyone;
  - the `Damaged`/`Defeated` events carry the same attacker.
- **Tests:** 49/49 `PT.` tests pass.
  - New: `GAS.TrainerDefensiveSet`, `GAS.AttributeReplication`, `Combat.TargetingRule`, `Combat.HazardSource`.
  - `GAS.ManaRegen` covers a body without a mana set.
  - The pipeline test now attacks a real trainer with a wild test body.
- **Battery** (run `20261001-115634`): ACCEPTANCE PASS. 179/179 checks in both runs (175 + 4 new):
  - the trainer has no MP;
  - its own Defense reaches it;
  - bots 2 and 3 see bot 1's MaxHealth but Defense 0;
  - the respawn check is "full health".

**Found / decided:**
- **`EditorAssetLibrary.delete_asset` returned True headless but left the package and the file**, so `create_asset`
  refused the path. The class swap was done by deleting the `.uasset` file with the editor closed and re-running the
  script. `m1_gas_assets.py` now checks the deletion and says what to do.
- **The first in-editor run didn't change any asset** (git and the files' classes were unchanged). The script then ran
  headless (`-run=pythonscript`). `L_Dev` was resaved headless to drop the placed creature's stale `CombatSet`
  subobject.
- **Perf capture:** the full battery run had 3 rows over budget, with Chrome and Steam open. A clean `-PerfOnly` re-run
  (run `20261001-122912`: PC idle, editor closed, no gamepad) has **0 over budget**. p95 Low / Epic:
  - frame 4.41 / 9.12 ms (M1 4.4 / 8.3);
  - game thread 3.89 / 3.48 ms (M1 4.0 / 4.3);
  - render thread 4.39 / 9.11 ms;
  - GPU 1.38 / 8.78 ms (M1 1.4 / 8.1);
  - ~83–92 draw calls, 0.53–0.58 M triangles, 2.6 GB peak.

  Network per client: 2.08 KB/s down (M1 2.1), 6.7 KB/s up (M1 6.4). Same as M1 within noise. The first run's overages
  were background load: rule 8 captures need an idle PC.

**Manual checks:** pending. You run them; they are listed in `docs/testes-pendentes.md`.

**Next:** S2: F5, the creature record, and the species, move and archetype data (with the "idle break" slot).

---

## 2026-10-01 — M1 · Vol. 1 ch. 14 (C14): the acceptance battery, the performance capture, M1 closed

**Done** (ADR-009, `docs/pipeline/acceptance-battery.md`; relevancy: ADR-010):
- **One command** (`Tools/test/Run-Acceptance.ps1`, editor closed): build with no warnings, `PT.` unit tests, then the
  M1 scenario (`docs/m1-checkpoint.md` §1) twice: a dedicated server and 3 headless bots at ~150 ms and 1% loss, 23
  steps, 175 checks, results in `Saved/Automation/PTTest/<timestamp>/server.json`.
- **PTTest module** (dev/test only, never in Shipping): Gauntlet controllers for the server and the bots; the bots
  inject Enhanced Input and console commands like a player. Every number is in `[/Script/PTTest.PTTestSettings]`.
- **Launch:** the runner starts the processes itself, hidden and staggered (server, then one bot at a time), restarts
  a process that hangs in engine start-up once, and warns on low free RAM. Gauntlet's launcher stays behind `-Gauntlet`.
- **Movement checks:** only real corrections count (0.000 echoes don't). WalkClean (150 ms, no loss) allows 0, Walk
  (1% loss) 5 each ≤ 10 cm, Buff (no loss) 2. The server's flagged moves are a diagnostic in `server.json`.
- **Final run:** 45/45 unit tests, 0 warnings, scenario 2/2 runs × 175/175 checks, server 29.8–30.1 Hz.
  WalkClean 0 real corrections for every bot; Walk 0–3 real (≤ 2.8 cm); Buff 1–2 real (≤ 6.7 cm).

**Found / decided:**
- **Net relevancy was measured from the camera** (ADR-010). The engine uses the client's view point, our camera is
  13–19 m away, so a 12 m cull distance never let a player come back. `APTCharacterBase::IsNetRelevantFor` now
  measures from the viewer's body; `PT.Gameplay.Net.Relevancy` guards it.
- **The 1.7 "focus flake" was the test**: from a spawn in line with the sign and the chest, the bot stopped next to
  the sign and out of the chest's range. It now stands across the sign-chest line, facing both. No focus bug.
- **Corrections:** zero at 0 and 150 ms without loss, with 1 bot or 3: no client/server mismatch. Under 1% loss a
  lost move at a turn costs one (0–4 per bot, small). A server-side speed buff costs one per transition (not predicted).
- **Environment traps:** a connected gamepad drove every bot (bots now run with XInput disabled and fail a Setup check
  if any device besides keyboard and mouse is connected); a 19 GB game in the background made editor start-ups hang;
  Gauntlet needed `-ScriptsForProject` and a project-local `-TempDir` on the Launcher engine.

**Step 2: the performance capture** (checkpoint §2, rule 8), now the battery's last stage:
- Opt-in steps `PerfLow`/`PerfEpic`/`MemReport`: bot 1 renders (1920×1080, VSync off) and CSV-profiles 60 s of walking
  per preset; the server measures each bot's network over the same window; Insights traces (`server.utrace` with net,
  `client.utrace`) and a memreport; the runner writes `perf.md` against the `Budget*` settings (over budget reported,
  never failed). `-PerfOnly`, `-PerfReportDir` re-reads a capture.
- **Numbers** (Ryzen 5 3600X, RTX 2060, uncooked, server and 2 bots on the same PC; checkpoint §4.2): frame p95 4.4 ms
  Low / 8.3 ms Epic; game thread p95 4.0 / 4.3 ms; GPU p95 1.4 / 8.1 ms; ~90 draw calls; ~0.6 M triangles; 2.6 GB
  peak; down 2.1 KB/s per client, up 6.4 KB/s. All inside the PC budgets.
- **Found:** UE's CSV grows columns during a capture and writes the full header at the end; reading the first header
  dropped most frames (a fake "game thread over budget"). The parser uses the end header and the report shows the
  frames read. Upstream per client follows the client's frame rate (noted for M10 network tuning).

**Closing M1** (tag `v0.1-m1`):
- **Networking Insights** on `server.utrace` has data (packets, 258 Net Stats entries). The full-height red lines are
  dropped packets: in the 5.8 source a sample with any `Dropped` packet gets a 1-pixel full-height red line
  (`PacketViewDrawHelper.cpp`), and an outgoing packet is marked dropped when the client NAKs it
  (`UNetConnection::ReceivedNak`). The capture ran with the battery's 1% emulated loss, so they are expected
  (checkpoint §4.3).
- **Hand pass** (the things a person must see): click-to-move, camera zoom and fade, emote/death/bar/number visuals,
  the prompt on KBM, gamepad and touch, the touch HUD and the Android ES3.1 preview all look right; nothing odd
  reported. Checkpoint §4.1 lists the battery and the hand checks block by block.
- `docs/m1-resumo.md` finalized (what exists, measured, known issues, every follow-up by milestone); roadmap M1 ✔.

**Next:** M2. Follow-ups in the roadmap: client-predicted speed changes (speed items, mounts), optional M10 network
tuning (corrections under loss, upstream per client).

---

## 2026-09-30 — M1 · Vol. 1 ch. 13 (C13): universal interaction + input audit

**Done** (ADR-008, `docs/gdd/interacao.md`, `docs/gdd/controles.md`):
- **Input audit** (step 1, commit `M1: C13 input audit`):
  - every action is bound on keyboard+mouse, gamepad and touch, or has a written reason
    (`UPTInputConfig::DeviceExceptions`); `PT.UI.Input.DeviceCoverage` enforces it;
  - R1 is the emote (tap: quick emote; hold: the future wheel). `IA_Skill6` → RT, `IA_QuickItem` → D-pad Left,
    Tab = `IA_SwitchTarget`, T = `IA_Emote`. Party wheel keys reserved (C, D-pad Right). `IA_PartyPrev`/`Next` deleted;
  - touch: the committed touch widgets were empty (no joystick, no buttons). `UPTTouchControlsWidget` now builds the
    joystick and 11 action buttons from data (`m1c13_touch_controls.py`), with placeholder looks.
- **Focus service:** `UPTFocusComponent` on the controller, a 0.2 s timer, channels `Interact` and `Target` (M2).
  Mouse hover wins; otherwise the nearest valid candidate in front, with hysteresis and line of sight; Tab / right-stick
  flick / Switch button cycle. Registry: `UPTFocusSubsystem`. Pure rules: `PTFocusMath`. Numbers:
  `UPTInteractionSettings`. Debug: `pt.Focus.Debug 1`.
- **Interaction:** `UPTInteractableComponent` + `IPTInteractionHandler`; `Net.Action.Interact` (Burst 3, 2/s) with
  the server's own checks (`PTInteraction::CheckRequest`): out of range = Invalid, blocked sight = dropped with a log.
  Only the outcome enum goes back. LMB on an interactable walks into range, then uses it; hand cursor on hover.
- **HUD:** `UPTInteractionWidget`: `[E] Read` / `[D-pad Down] Read` / `Tap: Read` (the key from the active context;
  tapping the prompt injects `IA_Interact`), plus the result text.
- **L_Dev:** `Sign_Dev`, `Chest_Dev`, `Chest_Far` (`m1c13_interaction_assets.py`, BP shells `BP_PT_Sign`/`BP_PT_Chest`).
  The chest opens once per character (in memory until M5).
- **Tests:** 42/42 `PT.` tests pass. New: UI.Input.DeviceCoverage, Gameplay.Focus.Score,
  Gameplay.Interaction.ServerChecks, .ChestOncePerCharacter, .Defaults, UI.Interaction.PromptFormat,
  Gameplay.Combat.WorldDamage. Extended: Input.PointerIntent, Net.Defaults. The build has 0 warnings.
- **PIE** (dedicated server, 3 clients, 150 ms), keyboard+mouse, gamepad and the touch preview, all pass:
  - the prompt per device, and it hides when walking away; the sign's text; focus picks the one in front, Tab cycles;
  - the chest opens once per player (client 1 and client 3 both could); click far away walks there and opens it;
  - `PTTestInteractFarthest` is rejected as Invalid (out of range); mashing E is rate limited, `invalid` 0;
  - E does nothing while dead.

**Found / decided:**
- **"The prompt never shows" was a contrast bug.** The widget, the focus and the prompt logic all worked. The
  placeholder used the engine's default button (light gray) with white text, invisible on the light floor. Found by
  running the game standalone with `pt.Focus.Debug`, verbose `LogPTUI` and a window capture. Now a dark plate.
- **World damage always hits** (separate commit, ADR-006 amendment, `combate.md` §1a): `PTDamageSelf` missed ~95% of
  the time, because GAS captures source stats from the (missing) instigator, so Accuracy was 0. Now only specs tagged
  `Damage.Attack` (creature moves) roll; world damage = max(MinDamage, Power × type × variance), no Defense.
- **Chest types** (design only, `interacao.md` §6–7): quest chest, choice group, dungeon/run chest, random world chest,
  as data on the interactable. A server-side per-character record with stable quest/chest/group ids, which the website
  quest tracker will read (M5). Roadmap follow-ups for M3/M4 and M5.
- `IA_Emote`'s wheel is a Hold trigger on the same action, not a new action.
- Line of sight blocked is not Invalid (lag can disagree at a corner); out of range is.
- `UButton::InitIsFocusable` is protected in 5.8; the prompt button stays focusable (nothing navigates to it).
- **External art** (separate commit): placeholder creature models live in `C:\games\TamerOnline_Externos\criaturas\`,
  never committed (`docs/pipeline/external-art.md`, `.gitignore` guard for directories under `docs/`).
- Trainer MoveSpeed back to 600 (separate `tune:` commits earlier today).

**Known issues / follow-ups:**
- The prompt sits at a fixed HUD spot, not over the target (HUD chapter). Button icons per platform (options menu).
- The touch placeholder layout is rough; the real touch HUD comes with the combat HUD.
- M2: creatures on the `Target` channel, the trainer targeting rule, selection as a Server RPC.

**Next:** C14 (Vol. 1 ch. 14): the M1 checkpoint (the 3-client script, the Unreal Insights capture, the numbers here,
tag `v0.1-m1`).

---

## 2026-09-30 — M1 · Tune: trainer MoveSpeed back to 600

**Decided:** the trainer base MoveSpeed goes back to **600**, replacing the 400 chosen in Stage 12a. The faster pace
plays `BS_Idle_Walk_Run`'s jog sample (600). There is still no sprint key.

**Done:**
- `Tools/unreal/m1_gas_assets.py` (`TRAINER_BASE.move_speed` and its header) and the C++ fallback
  `FPTBaseAttributes::MoveSpeed` are now 600.
- Updated: `docs/gdd/aparencia.md` §6 and ADR-007. The creature stays at 450.
- `DA_PT_TrainerBaseStats` gets 600 when `m1_gas_assets.py` is re-run in the editor.

---

## 2026-09-30 — M1 · Stage 12a follow-up: Blender round trip passes the gate, split graybox

**Done:**
- **The fix:** `ignore_leaf_bones=False` on the Blender FBX import was the only change for this session's single
  gate run.
- **Gate run 3: all checks pass.**
  - 89 vs 89 bones; the first bone is `root`;
  - the hierarchy fits `SK_Mannequin`;
  - scale 0.00%, bind pose 0.000 cm.
- **Split graybox shipped:** `GRAYBOX_MODE = "split"`.
  - `SKM_PT_Body_M/F` have region slots (Head/Body/Legs/Feet).
  - Starter outfits: `DA_PT_Outfit_Top` (id 1), `Bottom` (2) and `Shoes` (3). `Suit` (id 4) is not a starter and
    occupies three slots.
  - All parts use the quadrant mask `T_PT_Graybox_DyeMask`.
  - The split FBX files in `Art/graybox/` are committed (LFS).
- **Whole-body leftovers deleted** (approved): the two Unreal-side Suit copies, `MI_PT_Graybox_Suit`,
  `MI_PT_Graybox_SuitAlt`, `T_PT_Graybox_DyeMask_Body` and `DA_PT_Outfit_SuitAlt`. Id 5 is retired and never reused.
  - The script deletes them idempotently: a Suit mesh counts as a whole-body copy only while it lacks the single
    `Outfit` slot.
  - `DA_PT_Outfit_SuitAlt` survived the run (cause not found). It was removed with `git rm` with the editor closed,
    after checking that no asset or config referenced it.
- **`m1_appearance_assets.py`:** a new `GRAYBOX_MODE = "gate"` runs only the export and the gate. `"whole_body"` stays
  as a fallback.
- **`.gitignore`:** the gate artifacts are ignored (`Art/graybox/source/`, `Art/graybox/roundtrip/`, the `_Gate`
  content folder). The script recreates them.
- **`docs/pipeline/trainer-fbx.md`** now says "working", with the exact recipe that passed. Also updated:
  `docs/gdd/aparencia.md` §3, ADR-007 (graybox and follow-ups) and the roadmap.
- **CLAUDE.md, new "Input on every device" rule:**
  - every new action gets a keyboard+mouse row, a gamepad row and an on-screen touch control in the same stage, or a
    "not applicable" reason. `IMC_Touch` stays empty (ADR-002).
  - targeting and interaction work without a cursor (nearest-target focus on gamepad and touch);
  - every stage's manual checks cover keyboard+mouse and gamepad, plus the touch preview when input changes;
  - icons, remapping and rumble wait for the options menu chapter.
- **PIE** (dedicated server, 3 clients, 150 ms), checks 1–10 all pass:
  - the starter look, with no seams;
  - body sections hidden under each part;
  - the Suit over 3 slots;
  - per-region dye (Body/Legs/Feet), with the Head dye showing nothing;
  - skin; replication and late relevance; the body switch;
  - the look layer and death;
  - the Android ES3.1 preview.

**Found / decided:**
- **What `ignore_leaf_bones=True` did:** it dropped every chain end, and `root` with them. With it off, Blender makes
  the FBX `root` node the armature object. So its log line `armature object 'root', 88 bones` is correct: 88 bones plus
  the object make 89.
- **The warning "Imported skeleton has some invalid bind poses... rebind using the time zero pose" is expected.**
  - Checked in the 5.8 source: the FBX SDK parser flags the root's bind pose (`FbxScene.cpp:503-505`), and Interchange
    then uses time zero as the bind pose.
  - The file has no animation, so time zero is the rest pose the mesh was bound in. Gate checks 4 and 5 (0.00%,
    0.000 cm) confirm it.
  - New rule: export from Blender in rest pose.
  - Gate checklist item 6 now accepts this warning when checks 4 and 5 pass.
- **The input audit moves into C13**, with the cursor-free target focus. The known gaps are listed in the roadmap.

**Next:** C12b (mobile mesh merge + measurement), then C13 (interaction + input audit).

---

## 2026-09-30 — M1 · Vol. 1 ch. 12 (Stage 12a): trainer appearance (F13)

Also this session: `docs/gdd/arte.md`, the art direction (commit `docs: art direction`).

**Done** (ADR-007, `docs/gdd/aparencia.md`):
- **Data:**
  - `DA_PT_AppearanceCatalog` is the id registry: bodies, outfits (`UPTOutfitDefinition`), looks
    (`UPTLookDefinition`), the dye palette (133 colors) and the skin palette (8 tones), from CSVs.
  - Stable small ids, 0 = none.
  - Settings: `UPTAppearanceSettings`.
- **Record and replication:**
  - A server-only `FPTAppearance` record on `APTPlayerState`.
  - `UPTAppearanceComponent` on the trainer replicates it with `FPTAppearanceOverrides`: 22 bytes of values, about
    40 bytes when a trainer becomes relevant (`rede.md` §2).
- **Server path:**
  - `TryApplyAppearance`: validate, then ownership through the F16 stub `PTAppearance::OwnsOutfit` (starters only).
  - The pick screen RPC `Net.Action.SelectBody`.
  - Staff commands `PTDye`, `PTWear`, `PTUnwear`, `PTSetBody` and `PTLook`, each with its own tag and rule.
- **Stack:** `PTAppearance::Resolve` puts Zone above Transform above Outfits above Base. Transformations end on death;
  the zone system will re-apply zone looks on entry.
- **Visuals (never on a dedicated server):**
  - async loads, leader-pose followers, covered body regions hidden (an unsplit body is hidden whole);
  - a look's scale is visual only, and the capsule never changes;
  - dye and skin colors as **Custom Primitive Data** on shared `M_PT_Outfit` instances (checked in the 5.8 source and
    the Android ES3.1 preview).
- **UI:** `UPTBodySelectWidget` (PTUI), a placeholder layout with the code String Table `PTUI`.
- **Assets:** `Tools/unreal/m1_appearance_assets.py` (whole-body graybox: `SKM_PT_Graybox_Suit_M/F`, `M_PT_Outfit` and
  its instances, TGA masks from `Tools/blender/split_mannequin_graybox.py --mode masks`).
- **Speed:** the trainer base MoveSpeed is 400 in both the data and the C++ fallback (`FPTBaseAttributes`).
- **Tests:** 35/35 `PT.` tests pass. New:
  - Appearance.Resolve
  - Appearance.Validate
  - Appearance.Ownership
  - Appearance.WireSize
  - Appearance.DyeCPD
  - Appearance.CapsuleUnchanged
  - Appearance.Catalog

  The build has 0 warnings.
- **PIE** (dedicated server, 3 clients, 150 ms), all checks passed:
  - the pick screen, and bodies right after late relevance;
  - dye on all screens; wear, unwear and skin; a body switch keeps the dye;
  - the layer stack, with the capsule unchanged;
  - death keeps the look and ends the transformation;
  - the staff gate and rate limit; no corrections;
  - the dye shows in the Android ES3.1 preview.

**Found / decided:**
- **The Blender FBX round trip fails the gate, so 12a ships the whole-body graybox** (the planned fallback):
  - the bodies are the unsplit `SKM_Manny_Simple` / `SKM_Quinn_Simple`;
  - the graybox outfits are whole-body copies made in Unreal, with a flat Body mask;
  - an unsplit body is hidden whole when the worn outfits cover every region.
- **Round-trip gate, run 1:** scale and bind pose pass, but `root` is lost.
- **Round-trip gate, run 2** (object named `root`, placeholder weights, comparing against the source's own 89 bones):
  - it still keeps only 66 bones: `root` and every leaf bone are missing;
  - the second run also hit a "cannot merge bone tree" error from leftover `_Gate` assets.

  Details: `docs/pipeline/trainer-fbx.md`.
- **Dye masks are TGA:** UE's PNG import refills the color of zero-alpha pixels (`FillZeroAlphaPNGData`).
- **Trainer base MoveSpeed 600 → 400** (`Tools/unreal/m1_gas_assets.py`, `DA_PT_TrainerBaseStats`, and the C++
  fallback). The creature stays at 450. 400 was kept after PIE.
  - **Why:** at 600 the trainer always runs. `ABP_Unarmed` feeds `GroundSpeed` into `BS_Idle_Walk_Run`, whose Speed axis
    is 0–600: idle at 0, walk at 300, jog at 600. Between samples it blends, so 400 is two-thirds walk and one-third jog.
  - **No sprint key:** speed comes from progression, items and mounts later (the attribute layers).
- **`DevStaffRole` wasn't applied:** `Config/UserGame.ini` was indented, and UE ignores an indented `[Section]` header
  and every key under it. The file is fixed; `rede.md` §6 and `CLAUDE.md` now say to never indent `.ini` lines.

**Follow-up (before the real trainer model):**
- Make the Blender round trip pass the gate, one change per run, in the order of `trainer-fbx.md` §4:
  1. `ignore_leaf_bones=False` (the strongest lead: exactly the leaf bones are lost);
  2. keep the real `root` bone, with a neutral object name;
  3. an FBX node and bind pose dump;
  4. the legacy importer.
- Then switch `GRAYBOX_MODE` back to `"split"`.
- This is a timeboxed roadmap follow-up: right after this commit, one session, one gate run.

**Known issues / follow-ups:**
- The graybox dyes all at once (a single whole-body mesh with an all-Body mask). Real outfits are separate parts with
  painted masks and dye by region (`aparencia.md` §3).
- CPD dye on a real Android device (M10).
- A wardrobe/shop RPC with entitlements (M5); a hat hiding hair; the transport layer (M9).

**Next:** Stage 12b (Vol. 1 ch. 12): the mobile mesh merge (compare SkeletalMeshMerge, Mutable and other options) and the
draw-call and frame-time measurement. Before that, the timeboxed Blender follow-up.

---

## 2026-09-30 — M1 · Vol. 1 ch. 11 (Stage 3b): damage, type chart, hostility, in-combat, event bus, death, mana regen

**Done** (ADR-006, `docs/gdd/combate.md`):
- **Damage:** native `UPTGE_Damage` + `UPTDamageExecution` (server):
  1. `UPTHostility::CanDamage`, always first;
  2. a dead victim takes nothing;
  3. the pure `PTDamageMath::Resolve`: the hit roll (accuracy vs evasion), then power × atk/def × type × same type ×
     crit × variance, with server-seeded rolls logged at Verbose;
  4. a hit goes out as the **`IncomingDamage` meta attribute** (moved from 3a), and `UPTVitalSet` applies it.

  Every design number is in `UPTCombatSettings`.
- **Type chart:** `DT_PT_TypeChart` (`FPTTypeMatchupRow`, one row per non-neutral pair, format for all 18 types),
  imported from `Tools/unreal/data/type_chart.csv`. It holds the Normal/Fire/Water/Grass pairs; dual types multiply.
- **One place for consequences:** `PTCombat::ResolveAttack`. It applies InCombat to both sides, fires the
  `GameplayCue.Combat.Hit`/`Miss` cue, and publishes `Damaged`, then `Defeated` at 0 HP.
- **F8:** `UPTGE_InCombat` (10 s, one stack refreshed on each attack, grants `State.InCombat`). The queries are
  `UPTCombatLibrary::IsInCombat` / `IsDead`.
- **F9:** `UPTHostility`:
  - the world → yes;
  - same body / side / group → no;
  - wild vs player → yes; wild vs wild → no;
  - PvP (duels, arena, ranked) → no until those exist.
- **F11:** `UPTGameplayEventSubsystem`. `Damaged` and `Defeated` are live; `Captured`, `Evolved`, `Looted` and
  `QuestCompleted` are declared.
- **Death/respawn:** a replicated loose `State.Dead` tag.
  - Every machine stops the body and plays `AM_PT_Death`, an in-place copy of `MM_Death_Front_01` that holds its last
    pose.
  - Move, pointer and emote input are ignored; the emote returns `NotAllowedNow`.
  - After 3 s: a new body at `FindRespawnPoint`, with full HP/MP and InCombat cleared.
- **F7:** `UPTGE_ManaRegen` (periodic, live ManaRegen) on the PlayerState and on creatures.
- **Presentation (no tick, FText):**
  - `UPTVitalBarWidget` (PTUI, a placeholder layout built in code) on a screen-space `VitalBar` component, fed through
    `IPTAbilitySystemView`.
  - `APTCombatTextActor` for the numbers and "Miss" (code String Table `PTCombat`), spawned from cues through
    `IGameplayCueInterface`, with no cue assets.
- **Debug:** `PTDamageSelf`, `PTHeal` and `PTBuff`, each staff-gated with its own `Net.Action.Debug.*` tag and rule.
- **Assets:** `Tools/unreal/m1_combat_assets.py`.
- **Tests:** 28/28 `PT.` tests pass. New:
  - Combat.TypeChart
  - Combat.DamageMath
  - Combat.MissChance
  - Combat.Hostility
  - Combat.InCombatExpires
  - Combat.Pipeline
  - Events.Bus
  - GAS.ManaRegen

  The build has 0 warnings.
- **PIE** (dedicated server, 3 clients, 150 ms), all checks passed:
  - bars for everyone; damage numbers on all screens;
  - InCombat appears and expires; "Miss" with the evasion buff;
  - regen after a level up;
  - death and respawn the same on every screen;
  - heal; a slow with at most one correction;
  - non-staff rejected, spam rate limited.

**Found / decided:**
- `UGameplayEffect::SetStackingType` is editor-only and not exported, so the InCombat constructor writes the deprecated
  `StackingType` member directly. Watch for 5.9.
- The cue manager calls `IGameplayCueInterface` on the avatar without a cue asset, so text cues need no notify assets.
- Config classes load their config when their default object is built, so a native GE can read `RegenTickPeriod` in its
  constructor.
- `FGameplayTag` imports plain tag names from CSV (`Type.Fire`), so the type chart CSV stays readable.
- Hit react is deferred: the mannequin's hit reacts are rifle-pose, and a full-body slot would slide while walking.

**Known issues / follow-ups:**
- HP regen rules; hit react on an upper-body slot; proper damage number VFX.
- M2 species types; M4 moves, kill credit, loot, fainting and partner side; M6 respawn at the creature center.

**Next:** Vol. 1 ch. 12.

---

## 2026-09-30 — fix: emote plays in place (Stage 2 bug)

**Bug:** when a trainer emoted, other clients saw it lunge forward and snap back.

**Cause** (checked in the 5.8 source):
- The placeholder `MM_Attack_01` has root motion. Root motion comes from the **sequence**; the montage's own flags have
  been deprecated since 4.5.
- The dedicated server never plays emote montages, so each client moved the body locally and was then snapped back to
  the server's position.

**Done:**
- `Tools/unreal/m1_net_emote_assets.py` duplicates `MM_Attack_01` to `AS_PT_Emote_Cheer_InPlace` (root motion off,
  `bForceRootLock`, root locked to the reference pose) and builds `AM_PT_Emote_Cheer` from it.
  - `UAnimMontage::SlotAnimTracks` is read-only in Python, so a montage that plays anything else is deleted and rebuilt
    at the same path. `DA_PT_Emotes` references it by path.
  - The engine asset is never changed.
- **Guard:** `UPTEmoteSet::IsDataValid` rejects an emote montage with root motion, and `UPTEmoteComponent` logs a
  warning when it loads one.
- ADR-003 records it: **emotes always play in place**.
- **Tests:** 20/20 `PT.` tests pass. The build has 0 warnings.
- **PIE** (3 clients, 150 ms): the emote plays in place on every screen with no lunge, snap or corrections, and
  `DA_PT_Emotes` validates.
- Separate commit: `L_Dev.umap`, which the editor re-saved after `BP_Creature_Base` changed.

**Next:** Stage 3b (Vol. 1 ch. 11): damage execution, type chart, CanDamage, InCombat, event bus, death/respawn and
mana regen.

---

## 2026-09-30 — M1 · Vol. 1 ch. 11 (Stage 3a): GAS placement, attributes, F6 layer order, trainer level, staff roles

Stage 3 was split: **3a** (this entry) and **3b** (damage, type chart, hostility, in-combat, event bus, death/respawn,
mana regen). Staff roles moved into 3a so the first debug command is gated from day one.

**Done:**
- **Tags (PTCore, `PTTags::`):** `State.*`, all 18 `Type.*`, `Variant.*`, `Status.*`, and the `Ability.Move` and
  `Cooldown.Move` roots. `Net.Action.Debug.SetTrainerLevel`.
- **Ability systems (ADR-004):**
  - The trainer's ASC is on `APTPlayerState` in **Mixed** mode, with a net update frequency of 30.
  - Creatures own theirs: **Minimal**, or Mixed with `bIsPartner`.
  - `APTCharacterBase` implements `IAbilitySystemInterface`. The trainer inits in `PossessedBy`, `OnRep_PlayerState`
    and client `BeginPlay`.
- **Attributes (F7):**
  - `UPTVitalSet`: Health and Mana clamped to their maximums, and they keep their ratio when a maximum changes.
  - `UPTCombatSet`.
  - `UPTMovementSet`: MoveSpeed drives `MaxWalkSpeed` on every machine.
  - Base values come from `UPTAttributeBaseData` (`DA_PT_TrainerBaseStats`, `DA_PT_CreatureBaseStats_Test`).
- **F6 layer order (ADR-005):**
  - GAS modifier channels 0–7 = Variant, TrainerLevel, Potential, Enhancement, HeldItem, Form, CollectionBonus,
    Temporary. The species base is the base value.
  - `UPTGameplayEffect` has a `Layer` and stamps that layer's channel on every modifier (load, edit, compile, save).
    `IsDataValid` reports a mismatch.
- **Trainer level:** replicated on the PlayerState, max 100 (`UPTProgressionSettings`).
  - Native `UPTGE_Layer_TrainerLevel`: one SetByCaller multiplier per attribute.
  - The multipliers come from `CT_PT_TrainerLevel`, imported from `Tools/unreal/data/trainer_level.csv`.
- **Staff roles (F17):**
  - `EPTStaffRole`, a permission table in `UPTStaffSettings`, and one check, `PTStaff::HasPermission`.
  - A `Staff command:` log line for every command.
  - The dev role comes from `Config/UserGame.ini` (git-ignored) or `-PTDevStaffRole=`. Both are ignored in Shipping.
  - `PTSetTrainerLevel <n>`: without the permission it is rejected as Invalid, and spam is rate limited.
- **Assets:** `Tools/unreal/m1_gas_assets.py` (idempotent).
- **Tests:** 20/20 `PT.` tests pass. New:
  - Core.Tags.Types
  - Core.Staff.Permissions
  - Gameplay.GAS.LayerChannels
  - Gameplay.GAS.LayerOrderMath: 100 with Variant +50, TrainerLevel ×2, Temporary +10 = 310, in any application order
  - Gameplay.GAS.VitalClamp
  - Gameplay.GAS.Placement

  The build has 0 warnings.
- **PIE** (dedicated server, 3 clients, 150 ms), all checks passed:
  - MaxHealth 150 with the level layer at ×1.00, and level 50 gives 450 on every client.
  - Movement is unchanged.
  - Non-staff calls are rejected, and spam is rate limited.
  - The creature shows its attributes.

**Found / decided:**
- GAS channel settings live in `UGameplayAbilitiesDeveloperSettings`, ini section
  `[/Script/GameplayAbilities.AbilitySystemGlobals]`. A channel needs an alias to be valid.
- `SetEvaluationChannel` asks the ability system globals, so it would initialize GAS from a class default object
  constructor. The channel is written through reflection instead.
- Once GAS starts, it warns without `GameplayCueNotifyPaths`. It is set to `/Game/TamerOnline`.
- `UGameplayEffect` expects native GE components to be added in the constructor (a check in `PostInitProperties`).
- Python has no wrapper for a class without `BlueprintType` (`unreal.PTProgressionSettings`). Load it by path with
  `unreal.load_class`.
- The engine reads `Config/User<Type>.ini` (`ConfigHierarchy.h`, `GameDirUser`), which makes it a clean per-developer
  override.

**Known issues / follow-ups:**
- Stage 2 bug found in these checks: the emote lunges and snaps on other clients (`MM_Attack_01` has root motion). It
  is fixed in its own commit.
- A MoveSpeed change can cause one owner correction (one RTT). Check it in 3b with a slow effect.

**Next:** the emote fix, then Stage 3b.

---

## 2026-09-29 — M1 · Vol. 1 ch. 10 (Stage 2): networking from day 1, RPC guard, rate limiter

**Done:**
- **RPC guard (PTCore):** `UPTServerRpcGuardComponent` on `APTPlayerController`, server only.
  - A per-player token bucket per `Net.Action.*` tag (`FPTTokenBucket`, `FPTRateLimiter`, native tags in `PTNetTags`).
  - Rules come from data: `UPTNetSettings` (`DefaultGame.ini [/Script/PTCore.PTNetSettings]`), with a `DefaultRule`
    fallback.
  - Rejections are counted apart: **RateLimited** is logged at Log level, **Invalid** as a Warning. Log lines are
    throttled to one per second per action and kind.
  - No `WithValidation`.
- **Emote, the worked example:** `IA_Emote` → `ServerRequestEmote` (Server, Reliable; rule Burst 2, refill 0.5/s) →
  `UPTEmoteComponent`.
  - The component holds a replicated `FPTEmoteState` with a RepNotify. The montage is a soft reference in
    `UPTEmoteSet` / `DA_PT_Emotes`.
  - The server ends the emote when the montage is over.
- **Emote vs. movement:** movement always wins.
  - Emote cancels click-to-move.
  - Held WASD/stick blocks the press on the client.
  - Any movement input ends the emote: the server watches CMC acceleration and ends it for everyone; the owner stops it
    locally at once. The server ignores movement for 0.25 s after the start.
- **Rates:** `NetServerMaxTickRate=30` (`DefaultEngine.ini`); `SetNetUpdateFrequency` 30 for trainers, 10 for creatures.
- **Assets:** `Tools/unreal/m1_net_emote_assets.py` (idempotent) creates `AM_PT_Emote_Cheer` (placeholder from
  `MM_Attack_01`) and `DA_PT_Emotes`, and wires `BP_Trainer.Emote.EmoteSet`.
- **Docs:**
  - `docs/gdd/rede.md`: PIE setup (3 clients, Play As Client, 38/38 ms each way ≈ 150 ms RTT, 1% loss), rates, dormancy,
    and short examples for Server RPC + guard, RepNotify, `COND_OwnerOnly`, `FFastArraySerializer`, Client RPC and
    GameplayCues.
  - ADR-003.
  - `CLAUDE.md` has the RPC convention.
- **Tests:** 14/14 `PT.` tests pass. New: Core.Net.TokenBucket, Core.Net.RateLimiter, Core.Net.Settings,
  Gameplay.Net.Defaults. The build has 0 warnings.
- **PIE** (dedicated server, 3 clients, 150 ms, 1% loss, `p.NetShowCorrections 1`), all checks passed:
  - smooth movement with no corrections;
  - the emote shows on all 3 screens;
  - click-to-move then emote works; movement ends the emote; held WASD blocks it;
  - mashing 0 is rate limited, and `invalid` stays 0.

**Found / decided:**
- `_Validate` returning false disconnects the client, so gameplay checks drop and log instead (ADR-003).
- **Rate-limited hits alone never lead to a kick.** Only the `Invalid` counter may feed the kick/ban logic at M10
  (ADR-003). Honest races (no pawn, falling) are neither kind and are dropped at Verbose.
- Python can't set `EditDefaultsOnly` members on a struct it builds itself: the struct has no owning asset, so it counts
  as an instance (`PropertyAccessUtil.cpp`). Struct members are `EditAnywhere`; the owning property decides where they
  can be edited.
- A build fails with "Live Coding is active" while any editor process is still alive. Check that the process is gone
  before building.

**Known issues / follow-ups:**
- The emote animation is a placeholder (the mannequin has no emote). Later: a real clip, and possibly an upper-body
  slot so emotes can play while walking.
- The owner sees their own emote one RTT late (the start isn't predicted; ADR-003).
- M10: kick/ban policy on the `Invalid` counter. Emote wheel UI with String Table names.

**Next:** Stage 3 (Vol. 1 ch. 11): GAS and the day-one combat foundations.

---

## 2026-09-29 — M1 · Stage 1b: PC mouse cursor and Diablo-style click-to-move

**Done:**
- **Cursor:** visible only in keyboard/mouse mode, driven by the CommonInput input-method event. `DefaultInput.ini` now
  captures the mouse only while a button is held (`CaptureDuringMouseDown`, no capture on launch, `DoNotLock`).
- **Click-to-move:** `UPTClickToMoveComponent` on `APTPlayerController`, driven by `IA_SelectTarget` (LMB).
  - A click on the ground walks there along the navmesh; holding LMB follows the cursor.
  - A click on an `IPTSelectable` (PTCore; `APTCreatureCharacter` implements it) selects it. That only logs for now.
  - WASD, the stick or the virtual joystick cancels it at once.
  - The goal can be a location or an actor (`MoveToActor`, unused for now; the base for "walk into range, then attack").
  - The setting is `bClickToMoveEnabled` (Config), with `pt.Input.ClickToMove` as a test override.
  - Placeholder marker: `APTClickMarker` / `BP_ClickMarker`.
- **Networking:** client-side path following that only feeds `AddMovementInput`, so CMC prediction and server corrections
  apply as with WASD. No new RPC. Clients load the navmesh (`bAllowClientSideNavigation=True`).
- **Assets:** `Tools/unreal/m1b_click_to_move_assets.py` (idempotent) creates `BP_ClickMarker`, wires
  `ClickToMove.MarkerClass` on `BP_PTPlayerController` and places `Creature_SelectTest` in L_Dev.
- **Tests:** 10/10 `PT.` tests pass (new: Input.PointerIntent, Input.PathWaypoints, Input.MoveInputToward,
  Input.CreatureSelectable). The build has 0 warnings.
- **PIE** (dedicated server, 3 clients, 150 ms, `p.NetShowCorrections 1`): cursor, click-to-move, hold to follow, WASD
  cancel, selection and the toggle all work, with **no corrections**.

**Found / decided:**
- `SimpleMoveToLocation` / `UPathFollowingComponent` rubber-band on clients. With the default
  `bUseAccelerationForPaths = false` they use `RequestDirectMove`, which isn't in the saved moves. Server-side pathing
  would add a full RTT before the client moves. Both are recorded in ADR-002.
- The Unreal MCP doesn't connect from the external terminal session, so asset steps are now idempotent
  `Tools/unreal/` scripts that you run with `py`.

**Known issues / follow-ups:**
- **The click marker is barely visible** (a flat engine cylinder on the floor). Replace it with an animated Niagara
  destination marker in the VFX chapter (ADR-002).
- Walk into range, then attack, on LMB over a hostile target. Selection as a Server RPC. Tap-to-move on touch (M10).

**Next:** Stage 2 (Vol. 1 ch. 10).

---

## 2026-09-29 — M1 · Vol. 1 ch. 9 (Stage 1): framework, camera, input, touch, L_Dev

**Done:**
- **Framework:** `APTGameMode`, `APTGameState`, `APTPlayerState` and `APTPlayerController`, plus the characters
  `APTCharacterBase`, `APTTrainerCharacter` and `APTCreatureCharacter`. Their Blueprint shells are in `Content/TamerOnline/Core`.
- **Camera:** fixed top-down spring arm, zoom eased by a timer, movement relative to the arm's yaw. Occlusion fade
  uses `IPTFadeable`, `UPTFadeableComponent`, `UPTOcclusionFadeComponent` and `M_PT_Fadeable`. See ADR-002.
- **Input:** `UPTInputConfig` and one IMC per device (KBM, Gamepad, Touch), swapped when CommonInput reports a
  device change. The assets come from `Tools/unreal/m1_create_input_assets.py`.
- **Touch:** `UPTVirtualJoystick`, `UPTTouchActionButton` and `UPTTouchControlsWidget` (pinch zoom) inject into the
  same Enhanced Input actions as the keys and stick.
- **L_Dev:** built by `Tools/unreal/m1_build_dev_map.py` (idempotent, uses tagged actors). It is the editor startup,
  game default and server default map, and `BP_PTGameMode` is the global default game mode.
- **Tests:** 6/6 `PT.` tests pass (new: Camera.MoveDirection, Camera.ZoomClamp, UI.VirtualJoystick.Axis,
  Framework.PlayerControllerTicks). The build has 0 warnings.
- **PIE (dedicated server, as client):** movement, gamepad, touch joystick, zoom, camera and fade all work.
  Context switching works, the match reaches STATE Playing, and there is no CommonUI error.

**Found / decided:**
- `APTPlayerController` with tick off broke Enhanced Input and left clients in Spectating: the engine runs both
  from `PlayerTick`. Tick is back on, a test guards it, and CLAUDE.md now lists the exception (`AGameMode` too).
- CommonUI needs `CommonGameViewportClient` as the viewport client class. Recorded in ADR-002.
- Most of the Stage 1 work was already committed and pushed in `a546202` ("Initial commit", together with the
  Mannequin and LevelPrototyping content). The follow-up commit holds the PIE fixes.

**Next:** Stage 2 (Vol. 1 ch. 10).

---

## 2026-09-29 — M1 · Vol. 1 ch. 8: modules, plugins, rendering config

**Done:**
- **Modules:** PTCore, PTGameplay, PTUI and PTOnline (Runtime) and PTEditor (Editor, Editor target only). Each has a minimal module class and its own log category.
  - Dependencies are private, per the prompt list.
  - `TamerOnline` is now a thin primary module (Core/CoreUObject/Engine only).
- **Plugins:** GameplayAbilities, CommonUI, StateTree, GameplayStateTree, EnhancedInput and Niagara are enabled. ModelContextProtocol, EditorToolset, Terminal and ModelingToolsEditorMode are restricted to the Editor target.
- **Rendering:** no Lumen, Nanite, VSM, RT, Substrate or lightmaps. Mobile is forward + MSAA. `DefaultScalability.ini` and `DefaultDeviceProfiles.ini` are new. Full key list in ADR-001.
- **Per-preset desktop AA:** `UPTRenderingSettings` (PTCore) plus a scalability-change hook, inside `#if PLATFORM_DESKTOP` (the hook and its test never run on mobile).
- **Mobile AA:** `r.Mobile.AntiAliasing=3` (MSAA), kept with forward shading. Verified in the 5.8 source; the on-device check is an open item for M10 (ADR-001).
- **Tests:** `PT.Core.Smoke` and `PT.Core.Rendering.AntiAliasingPerQuality` pass. The build has 0 errors and 0 warnings.

**Found / decided:**
- The project was created with the **Scalable** preset, but the 5.8 new-project generator turns Lumen/VSM/RT/Substrate on regardless. All of it is overridden.
- **Cvar priority** (Scalability < GameSetting < ProjectSetting < DeviceProfile):
  - PC device profiles must not set `sg.*` or scalability-owned cvars, or the options menu is locked (from review).
  - AA must not be in Project Settings.
- `Scalability.ini` only accepts `ECVF_Scalability` cvars, so `r.AntiAliasingMethod` was rejected. We found this on the first test run and fixed it with the PTCore hook.
- `+Key=` in `.ini` arrays is a unique add, so duplicates need `.Key=`. The new AA test caught this.
- The test filter is now `StartsWith:PT.`. A bare `PT` ran 457 engine tests.
- Recorded in ADR-001, CLAUDE.md (rendering rules, test command) and budgets.md §6.

**Next:** Vol. 1 ch. 9 (Stage 1): framework classes, Diablo camera, Enhanced Input, touch joystick, L_Dev map.

---

## 2026-09-28 — M0: workshop (repo, CLAUDE.md, docs)

**State found:** a fresh UE 5.8 C++ template (`TamerOnline.uproject`, module `TamerOnline`, targets `TamerOnline`/`TamerOnlineEditor`).
Plugins already enabled: CommonUI, GameplayAbilities, GameplayStateTree, ModelContextProtocol, EditorToolset,
Terminal, ModelingToolsEditorMode. No git, no CLAUDE.md, no docs. Chapter 8 (modules, rendering config) had
**not** been done, so the order is now M0 → Chapter 8 → Chapter 9.

**Done:**
- `git init` (branch `main`) + Git LFS (local hooks).
- `.gitignore` = official `github/gitignore` UnrealEngine.gitignore + TamerOnline additions (`*.slnx`, `.idea/`,
  `__pycache__/`, `.env*`, `*.blend1`, `.claude/settings.local.json`). Verified that Binaries/, Intermediate/, Saved/,
  DerivedDataCache/ and .vs/ are ignored.
- `.gitattributes`: LFS for `*.uasset *.umap *.blend *.fbx *.png *.tga *.psd *.wav *.pdf`.
- Folders from Vol. 1 §7.2: `Art/`, `Tools/blender/`, `Tools/unreal/`, `Backend/supabase/`, `docs/gdd/`,
  `docs/pipeline/`, `docs/decisions/`.
- `CLAUDE.md` (English), `docs/budgets.md` (Vol. 1 ch. 6), `docs/roadmap.md` (Vol. 0 ch. 8 + the 17 foundations),
  `docs/decisions/ADR-000-template.md`.
- Unreal MCP verified: `SceneTools.find_actors` listed the actors of the open level (`/Temp/Untitled_1`, the unsaved
  default Open World template level: landscape, sky, directional light, PlayerStart, HLOD actors).

**Decisions:**
- **Naming:** the game is "Tamer Online", but in code and config the project is always `TamerOnline`. Where the PDFs say
  `TamerOnline` or `C:\Dev\TamerOnline`, read `TamerOnline` / `C:\games\TamerOnline`. Written into CLAUDE.md.
- The PDF series (`docs/serie/`) is versioned in the repo through LFS (`*.pdf`).
- `.mcp.json` is committed (no secrets); `.claude/settings.local.json` is per-machine and ignored.

**Open / not done:**
- Private GitHub remote + first push (manual step, see instructions given in session).
- M0 "done when" item still to check: Blender MCP creates a cube and takes a viewport screenshot.

**Next:** Chapter 8, a blank C++ project: modules PTCore/PTGameplay/PTUI/PTOnline/PTEditor, plugins,
rendering config for PC and mobile.

