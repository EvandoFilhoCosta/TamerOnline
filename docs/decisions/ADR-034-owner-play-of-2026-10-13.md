# ADR-034: What the owner decided after playing on 2026-10-13

- **Status:** Accepted
- **Date:** 2026-10-13
- **Milestone / chapter:** UI (bags, menu, index) · M7 (dungeons) · creatures (models and animation)

## Context
The owner created a character with the new screen, played through `Play.bat`, and reported what was wrong and how
several things are meant to work. He also said no build is to be made yet: there is too much left to refine.

## Decisions
| # | Subject | Decision |
|---|---|---|
| 1 | The build of the week | **Not now.** It leaves the list until the owner asks for it again |
| 2 | Two bags | **B opens a small bag at the side** (quick, the game stays visible and playable; mostly for mouse and keyboard). **The menu's bag is full screen** and hides the game (better with a gamepad) |
| 3 | The item depot | **Its own window at the side, with the small bag beside it.** Mouse: click or drag. Gamepad: a selection walks over the items and the pressed one goes to the other side. Items only: creatures have their own machine and screen |
| 4 | The menu (Start) | It covers the game, so **while it is open the world takes no click and no walking**. The small side panels (options, social) do not block the world. The quick items line leaves the menu |
| 5 | New creatures | **None is added before the ones that have a model are refined.** A species with no model does not walk the routes, dungeons or trainer teams. New ones come in small lots the owner puts in the folder, each talked through |
| 6 | Creature animation | Each creature gets animation that follows its own body, and one animation per attack (ADR-033's addendum). A form and its small evolution may share (Criatura 004, Criatura 005); a different body does not (Criatura 006). A caterpillar attacks with its head or a flick of its tail; a bird on the ground hops and half opens its wings |
| 7 | Dungeons | Rooms in a row with a fair number of creatures **of the dungeon's element**, and **a boss of that element at the end**: a "possessed" creature (another colour and an aura), which changes with the difficulty. One entrance per dungeon, in its region; the shared test keeper is only for testing |
| 8 | Capture inside a dungeon | **No** (provisional): the player is a creature there |
| 9 | Cube pictures | One picture per tier (Basic, Medium, Ultra, Mega look different), in the tier's colour, **on a background of the element's colour** |
| 10 | The index | The page of a seen species lists its attacks and its weaknesses, and more of what the game knows |
| 11 | The look of the UI | It still feels like pasted pictures with a border: a refinement pass **at the end** |

## What was done with this ADR
- 4 and 5 are in the game (`APTPlayerController::SetFullScreenUi`; spawn tables, dungeon waves and trainer teams use
  only the 15 species that have a model).
- A stored character is no longer offered the dev body pick (it replaced the look made at creation), NPCs use their
  body's own idle (the stances retargeted from the older pack held the arms out: what the owner saw as a cross pose),
  and a second dungeon keeper stands in the village square.
- 2, 3 and 10 were given to Codex the same day (`Saved/codex-brief-bags.md`).
- 6: `Tools/unreal/audit_local_creatures.py` reads every local model (which species have one, bones, materials).
  Its animation part does not find the clips yet.

## Consequences
- The list of the README loses the build and gains: the dungeon as rooms with a possessed boss, the cube pictures,
  the per-creature refinement (models with wrong materials, stiff vines and wings).
- Species data of the 19 species with no model stays in the CSVs; only their appearances in the world were removed.
