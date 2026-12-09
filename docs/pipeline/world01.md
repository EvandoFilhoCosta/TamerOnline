# L_World01: the regional Blender map in Unreal (test slice, 2026-10-19)

Item 40 of the week's plan: walk the Blender map (`Art/blender/mapa_regional_v01`, local only) with the character to
judge sizes and enter the buildings. **Local only:** the models, the textures and the level live in
`/Game/_LocalWorld01/` (git-ignored, like the bought packs). Only the two scripts are versioned.

## Run it

1. Export each area from Blender (headless, never saves the `.blend`):

   ```
   blender --background Art/blender/mapa_regional_v01/viridian_003/TamerOnline_Pallet_Rota1_Viridian_v04.blend --python Tools/blender/world01_export.py -- --area Pallet_Reference --out Saved/World01/Aurora
   ```

   Same for `Route1_Reference` (`Saved/World01/Route1`) and `Viridian_Reference` (`Saved/World01/Verdélia`).
2. Build the level (editor closed, with rendering so the materials compile):

   ```
   UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/world01_build.py" -unattended -AllowCommandletRendering
   ```

   `PT_WORLD01_AREAS` picks the areas (default `Aurora,Route1,Verdélia`); `PT_WORLD01_START=x,y` (cm) moves the
   start for a picture. To import a model again, delete its folder under `Content/_LocalWorld01/` first.
3. Play: open `/Game/_LocalWorld01/L_World01` in the editor and press Play (the start is beside Aurora's plaza).

## What the scripts do

| Blender (`world01_export.py`) | Unreal (`world01_build.py`) |
|---|---|
| Plain meshes of each collection (terrain, paths, structures, fences, water) joined into one FBX; above 150 k triangles decimated (Aurora's paths 1.3 M → 150 k) | One actor each; the ground and the buildings collide with their own triangles, the roofs and the water do not |
| Each `ASSET_*` model once, at its origin; every copy's place in `placements.json` (centimetres, Y flipped) | One actor of hierarchical instances per model (`UPTEditorLevelLibrary::SpawnInstances`), three LODs (100 / 50 / 20 %); flowers, ferns, bushes are walked through |
| Every packed image written with its extension to `Textures/` (the map packs them without one, and Unreal then finds no texture) | The ground's procedural materials replaced by the project's (`MI_PT_Starter_Meadow`, `_Path`, `_Earth`, `_Stone`, `_Water`...) by a word of the material's name |
| | A copied roof is an `APTRoofActor` (hidden while the player is inside): Aurora's houses, Verdélia's Center and Mart |
| | Sun, sky light, fog, the forest mood, one zone per area (its region for the party's experience; Aurora and Verdélia are towns), four player starts, the navigation |

## Measured (2026-10-19)

Each copied model is capped on export (`ASSET_CAPS` in the export script: plants 1,200 triangles, trees 5,000, rocks
2,500, buildings 15,000, the plaza's tree 12,000), the plain meshes at 150,000 per collection.

| Area | Plain meshes | Models | Copies | Triangles, before the caps | After the caps (all copies, before LODs) |
|---|---|---|---|---|---|
| Aurora | 9 | 16 | 1,257 | 11.68 million | 2.53 million |
| Route 1 | 4 | 13 | 1,213 | 17.09 million | 3.71 million |
| Verdélia | 16 | 24 | 2,934 | 26.18 million | 5.60 million |

In the game, beside Aurora's plaza (CSV profile, 1600 x 900, default quality, 25 frames; L_Dev on the same machine
for a ruler):

| Map | Frame (median) | Game thread | Render thread | GPU | Draw calls | Triangles drawn |
|---|---|---|---|---|---|---|
| L_Dev | 6.6 ms | 3.9 ms | 6.7 ms | 6.1 ms | 157 | 0.31 million |
| L_World01 | 6.9 ms | 2.9 ms | 7.0 ms | 6.5 ms | 192 | 2.04 million (the budget is about 2 million) |

Version 05 (2026-10-20, turned, compacted, the pack's trees and grass, textures capped at 2048), at the beach start
(CSV profile, 1600 x 900):

| Preset | Frame (median / p95) | Game thread | Render thread | GPU | Draw calls | Triangles drawn |
|---|---|---|---|---|---|---|
| Low (scalability 0) | 3.5 / 4.1 ms | 2.6 ms | 3.5 ms | 1.7 ms | 228 | 1.23 million |
| Epic (scalability 3) | 7.9 / 8.5 ms | 2.5 ms | 7.9 ms | 7.6 ms | 351 | 1.76 million |

Against docs/budgets.md: the game thread is under 5 ms on Low; the triangles are under the 2 million visible. Not yet
an Insights trace (the CSV profile only). The whole slice is 370 x 640 m.

## 200 wild creatures (2026-10-20, night item 45)

Measured at the beach start (CSV profile, 1600 x 900, default quality; 200 Criatura 016 spawned by the staff command, all within
about 30 m of the trainer, the worst case):

| Step | Frame (median) | Game thread | Movement | UI | GPU | Draw calls |
|---|---|---|---|---|---|---|
| Before (all heaped, pushing each other) | 42.5 ms | 42.6 ms | 19.0 ms | 10.4 ms | 11.6 ms | 5,793 |
| Before (spread while walking) | 35.2 ms | 35.3 ms | 13.4 ms | 10.1 ms | 12.9 ms | 5,782 |
| Vital bars: only the nearest 24 within 25 m | 25.4 ms | 25.5 ms | 14.2 ms | 1.8 ms | 9.6 ms | 4,875 |
| ...and no floor sweep while standing (`bAlwaysCheckFloor` off) | 23.9 ms | 23.9 ms | 12.7 ms | 1.7 ms | 9.1 ms | 4,606 |
| ...every creature on the far tick (FarMovementDistance 0, an upper bound) | 12.5 ms | 12.4 ms | 0.2 ms | 0.6 ms | 9.5 ms | 4,923 |

`UPTSignificanceSubsystem` (`[/Script/PTGameplay.PTSignificanceSettings]`, PROVISIONAL): every 0.5 s, a wild creature
farther than 30 m from every player moves on a 0.2 s tick (server), and only the nearest 24 within 25 m draw their vital
bar (each machine). In a spread map most creatures are far from every player, so their movement mostly stops costing;
200 heaped around one player are still about 24 ms (movement 12.7 ms, animation 2 ms). A real grid of who is near whom
(the players are few, a loop is enough for now) waits for the server build (M10).

## Known gaps (the map is still to be refined, the owner, 19/10)

- Verdélia's Center has the healer and creature computer, and the Mart its shopkeeper. Aurora has **no Center**: its lab contains the professor (first creature), healer (`Healer`, `heals_team`) and citizenship clerk (`Citizen`, city `Aurora`, respawn reference = lab healer). Citizenship prices remain Aurora 500 / Verdélia 800 in `DefaultGame.ini`.
- Mom (`Mom`, `heals_team`) faces the door in the Aurora house nearest the plaza tree (XY distance; coordinates break ties). Rival (`Rival` look) and VillageHelperLia (`Mom` look) stand outside by the plaza. Their existing dialogues are reused. The build logs their positions and checks navigation, furniture clearance and doorways after placing the rooms.
- Each roof of Aurora's plain buildings is exported on its own and hides like the copied ones (`export_roofs`).
- Some rocks and lamps keep a plain grey material (`Material_00N` of the map).
- **Fixed spawns on Route 1** (mundo.md §20): eight points in the tall grass (`grass_spots` of the export), two per species, first forms only (Criatura 016, Criatura 013, Criatura 069, Criatura 025: tables `World01_Route1_*` of `spawn_tables.csv`). The route's tree tops hide the camera from above (a fading canopy is still to do).
- **Doors and rooms** (night item 11): an `APTAutoDoor` (1.6 x 2.4 m) in the front doorway of every version-05 building (25: Aurora's houses, the lab found by its roof, Verdélia's Center, Mart and houses; `DOOR_DEPTHS`), and the basic furniture (`FURNITURE`, engine cubes in project materials): the Center's counter with the healer and the computer behind it, the Mart's counter and two shelves, the lab's table and a bench. The people inside face the door.
- A new character starts on Aurora's beach by the boat; the depot guard, the dungeon keeper, four route trainers, the mirror and two field obstacles stand in the map (PIECES). No signs or chests yet; no water rules (surf) yet.

## The look (2026-10-20, ADR-035: the owner's walk)

`Tools/unreal/world01_look.py` (local: it uses the packs' textures) makes the ground and the water, and adjusts the
nature pack's leaves; `world01_build.py` uses them when they exist.
- **Ground:** `M_W01_Ground` projects a pack texture from the world on three planes with a large second sample against
  repetition (grass, sand, dirt, stone, cliff, wood). The **baked grounds** of version 05 (`V05_*_baked_ground`, flat
  and blurry) become `M_W01_Blend`: the bake, read blurred, only says where grass (green), dirt and stone (grey) are,
  and the packs' textures are drawn there.
- **Water:** `M_W01_Water` and `M_W01_Ocean`: darker, the colour by depth, a thin foam line at the shore, two panning
  normal maps, a small wave.
- **Trees (2026-10-21):** the same native-mesh scale ranges as `Tools/unreal/art_composed_map.py`: regular oaks,
  pines and birches 0.30–0.42; large oaks (the plaza and umbrella trees) 0.20–0.25. Palms are absent from that test
  and use the regular-tree range. Bushes use 0.45–0.75, ferns 0.50–0.80, flowers 0.45–0.70, rocks 0.35–0.70 and
  tall boulders 0.25–0.40 (the test's MID_ROCK range). Each placement picks a stable size inside its range, keeping
  only the Blender copy's position and yaw, never its scale. Previously World01 used much larger factors with
  another 0.85–1.15 multiplier; the replacement function already discarded Blender scale. Trees have wind and sway;
  the leaves of the trees near the trainer
  dither away (`UPTViewOcclusionSubsystem` sets per-instance custom data 0 on the instanced trees tagged `PTCanopy`;
  the pack's `M_Leaves` reads it; a material can read only two parameter collections and the pack uses both).
- **Grass:** over every ground that is grass (by the material's name, or a baked ground that is green there:
  `UPTEditorLevelLibrary::SurfaceAt` / `GroundColorAt`, `bSupportUVFromHitResults`), never under water; plus the tufts
  around the tall-grass patches.
- **Rocks and posts:** the pack's rocks and boulders replace the map's; the lamp posts take the beach pack's black metal.
- **Footprints:** `UPTFootprintComponent` on every character: on a ground whose material name has "Sand", a print every
  60 cm that fades after 9 s (`M_PT_Footprint`, a decal never culled by its screen size).
- **Bridges (2026-10-21, the owner: from Aurora the bridge dropped the player in the water):**
  `Tools/blender/world01_v05_14_bridges.py` (v05 step 14) lays each deck from bank lip to bank lip and moves its rails
  and posts with it. Measured in Unreal before: Aurora's north bridge started 0.6-0.7 m under Aurora's ground (the
  navigation from Aurora to Route 1 ended at the bank, a partial path); Route 1's outlet bridge stood 2-3 m above its
  banks. After: both crossings give complete navigation paths (Verdélia's two already did). The map's plain wood
  (bridges, rails, fences, the pier) is the project's matte `MI_PT_Starter_Fence`: the beach pack's planks looked
  orange and wet. Still: grass tufts poke through Route 1's lowered deck.
- **Water volumes (same day):** one swim volume per flat water surface (`water` boxes in `placements.json`); a stream or
  cascade (top and bottom more than 30 cm apart) gets none. Before, one box around all of an area's water covered dry
  banks (Route 1: between the pond and the lake; Verdélia: 104 sample points of land).
- **Creatures:** Route 1 has 24 spawn points (six per species, three alive each, Criatura 025 two).
