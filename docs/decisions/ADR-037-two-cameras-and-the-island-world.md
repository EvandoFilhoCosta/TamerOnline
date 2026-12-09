# ADR-037: Two cameras, steering the creature anywhere, and a new world on the pirate island

- **Status:** Accepted (the world plan is provisional: a test first)
- **Date:** 2026-10-26
- **Milestone / chapter:** M7 (the world) · camera (ADR-002) · direct control (`masmorras.md`)

## Context
The owner played the third-person test camera on L_World01 (commit f812382) and found the game much more alive at eye
level: the top-down view and the Blender map's blocks were a big part of the "strangeness". The same view also shows
far more of the map's faults (a part of the island floating, stair-stepped shores). The owner also bought a pirate
island map (Fab, UE 5.4: a 1 km landscape, a village of wooden shacks, a pier, palms and an ocean of the Water plugin).

## Decisions
| # | Subject | Decision |
|---|---|---|
| 1 | Camera | **Both stay.** The top-down game camera is the default; `IA_ToggleCamera` (V; LT + L3; a touch button) switches to the third-person camera. In third person the right mouse button held and dragged turns the camera (the middle one too); a right click without dragging still interacts. Only the player's machine changes |
| 2 | Steering the creature anywhere | `IA_DirectControl` (X; LT + R3; a touch button), `Net.Action.DirectControl`: the trainer hides in the creature out (one comes out when none is) and the player is the creature, in the open world too, with the dungeons' own mode (`SetDirectControl`). Inside a dungeon the request does nothing (the player is always the creature there) |
| 3 | Creature size | Every body is drawn bigger than its model, `UPTCreatureSettings::BodyVisualScale` (1.3, provisional); the capsule, hits and ranges don't change |
| 4 | The world | **A new world** is built from the new packs instead of fixing L_World01 (kept as it is, as a reference). The first test place is the pirate island: `L_Pirate`, a level of our own that streams the pack's map in, untouched (`Tools/unreal/pirate_map.py`) |
| 6 | The pirate map and its blocks (2026-10-27, provisional) | **Both**: the pirate island is the new world's first island as it is (terrain, village, sea), and the pack's pieces (shacks, fences, palms, rocks, pier), with the other packs, build the next islands. Its light is L_World01's: the `Island` mood (Forest with a stop more exposure for the darker sand) over the island, and the pack's own sun, sky light and fog set to it (the only change saved in the pack's map; the original is kept in `Saved/Backups/PirateIsland`) |
| 5 | The world's shape (provisional) | An archipelago: islands around, the gyms spread over them. The VIP area and the region plan change with it; written in `docs/gdd/mundo.md` once the test is played |

## Consequences
- A third-person camera exposes more: draw distances, foliage density and the HUD's middle need a pass when it is used
  more. The gamepad cannot turn that camera yet (the right stick changes targets): an open question in the README.
- The pack's map asks for Lumen; `L_Pirate` puts a higher-priority post process volume over it (no dynamic GI,
  screen-space reflections), rule 7 stands. 196 of its meshes are marked Nanite; with Nanite off for the project they draw
  their fallback meshes (to be measured).
- The pack's EuropeanBeech foliage material does not compile in this project (the engine's default material shows).
- Spawn points of L_Pirate use the World01 spawn tables of species that have a model; the island's own tables come
  with the world plan.
