# ADR-035: PC first, and the owner's answers of 2026-10-20

- **Status:** Accepted
- **Date:** 2026-10-20
- **Milestone / chapter:** budgets (Vol. 1 ch. 6) · M7 (the map) · social (megaphones) · world (respawn)

## Context
The owner walked L_World01 version 05 and found it plain: one-colour sand, transparent water, a bridge with no wood,
little grass, trees so big they hide the trainer under a top-down camera, rocks and lamp posts with strange textures,
and no creature met between Route 1 and Verdélia. He decided that tuning for phones was what kept the game plain.

## Decisions
| # | Subject | Decision |
|---|---|---|
| 1 | Platform | **The game is planned for PC only from now on.** Effects, vegetation and grass are chosen for a PC. A phone port, if it ever comes, removes effects and lowers vegetation and grass then; nothing is kept small today for it |
| 2 | Budgets | `docs/budgets.md` is measured against the PC presets (Low to Epic); the Android rows are kept only as history. The rendering rules of ADR-001 (no Lumen, Nanite, VSM, ray tracing) stay until a measurement shows a reason to change them (a top-down stylized view does not need them) |
| 3 | The map's look | Strong colour and contrast, as in the approved art pictures: textured sand with footprints, darker water with waves and foam at the shore, wooden bridges, a grass ground under thicker grass, paved or pebbled paths, smaller trees that never hide the trainer for long, better rocks and posts, house floors redone |
| 4 | The map's size | Kept: walking Route 1 to Verdélia takes a while on purpose (mounts and flying make it quick later) |
| 5 | Creature density | Higher: a player walking Route 1 meets creatures |
| 6 | Ancient reward | Something exclusive to who took part, plus bonuses; **provisional: a title and a keepsake** (twelve bosses, each dies once forever) |
| 7 | The night's numbers | Used as they are (basic attack 1 s, standing moves, revives, achievement experience, obstacles 2 min, Ancient phases) |
| 8 | Megaphones | Three kinds: a plain one (shortest), a better one, a very good one; each its own price, one or two sold for diamonds. **Used from the bag: a box opens to type, Send shows it** (the compose screen) |
| 9 | Tie colour, rarity | As suggested (the Head dye; rarity from the catch rate). Kill-count achievements with much more experience come later |
| 10 | Respawn citizenship | **An NPC in each city sells its citizenship.** Bought, the trainer respawns at that city's Center. Buying another city's moves it there. **Every time** a player wants a city it is bought again (even one held before) |
| 11 | Codex's v04 scripts | May be removed: the next maps are made by Claude and Codex together |
| 12 | The canvas screens | Guild, mail and ranking (8.6, 9.5, 10.1, 10.2) may be built as they are; refinements later |

## Consequences
- CLAUDE.md rule 7 reads "the budget of the PC presets" instead of "the weakest platform".
- The first work after this ADR is the map's look (decision 3) and the creature density, then the night list.
