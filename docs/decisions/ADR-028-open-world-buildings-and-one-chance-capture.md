# ADR-028: Buildings are walked into, portals lead elsewhere; the ball is aimed and is one chance

- **Status:** Accepted (the user's tests of 2026-10-18)
- **Date:** 2026-10-18
- **Milestone / chapter:** M7 (world), M4 (capture), M6 (NPCs)

## Context
The user played the build of 2026-10-17 and wrote what he saw. Two things were design, not bugs:
1. The lab and the home of `L_Starter` were rooms far away, reached by a door that teleported (2026-10-14). He wants an
   **open world**: the building stands in the map, its door opens by itself when one comes near, one walks in and out
   (stairs inside, later), and nothing teleports.
2. The ball key threw at once at the nearest fainted body. With several bodies on the ground (an area move) he wants to
   **choose**: on the PC the key turns the mouse into an aim and the click picks the body. And the retry was still
   there: a failed capture must remove the body (ADR-027 §3, not built until now).

## Decision
### 1. Buildings
- A building one enters is part of the map: floor, walls with a doorway, an `APTAutoDoor` and an `APTRoofActor`.
- The door is **only what is seen**: it never blocks the movement or the navmesh (so the server and a client can never
  disagree about it) and swings open on each machine while a character is near.
- The roof hides on a machine while that machine's player is inside the footprint (the camera looks from above).
- `m7_starter_map.py` builds the lab and the home this way and checks that there is a whole path on foot from the
  square into each. `L_Starter` has no portal any more.

### 2. Portals (`APTPortal` stays)
A portal leads to **another area**: a quest's path (several portals, one goes on and the others send back to the
start), the VIP zone, the trade center, a secret place. A chest may be a prize or a "trap chest" that teleports
(the name is provisional). None of that is built yet; the class and `Net.Action.Portal` are kept for it.

### 3. The ball
- **One chance** (ADR-027 §3, now in code): the throw gives up the loot that waited on the body; a failed capture
  removes the body. The player is told "The ball broke! X got away."
- **The aim** (mouse only): the ball key takes up the aim (the cursor becomes the ball, the HUD says "Click a fainted
  creature"); a click on a fainted body in reach throws at it; a click anywhere else, or the key again, puts the ball
  away. Gamepad and touch keep throwing at the focused body (there is no cursor to aim with).

### 4. Small rules from the same tests
- The conversation box closes by itself once the trainer walked `DialogueWalkAwayDistance` (250 cm) from where it opened.
- Pressing, in the party bar, the creature that is out calls it back.

## Consequences
- A character saved inside one of the old rooms would load into nothing: a saved place with no ground under it is
  ignored (the character starts at the map's start).
- CLAUDE.md, `mundo.md` §18, `captura.md` §8 and §9, `dialogo.md` carry the rules.
- Open (README question): taking the loot first and then throwing a ball at the same body still gets both.
