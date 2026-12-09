# ADR-036: The owner's answers of 2026-10-20, afternoon

- **Status:** Accepted
- **Date:** 2026-10-20
- **Milestone / chapter:** dungeons (direct control) · M7 (Aurora) · economy · workflow

## Context
The owner answered the open questions of the README and set the plan for the week of 2026-10-20: finish every
feature and add many creatures this week, build and dress the map the next.

## Decisions
| # | Subject | Decision |
|---|---|---|
| 1 | Direct control | **Yes: the player possesses the creature** while steering it in a dungeon (real prediction) |
| 2 | Aurora | **No Center in Aurora.** The healer (Clara, dialogue `Healer`) stands in the professor's lab; the mother (dialogue `Mom`, answer "rest" = `Heal`) at home heals the whole team. Aurora's citizenship is sold in the lab |
| 3 | Citizenship price | Cheap for now (Aurora 500, Verdélia 800); revisited with the economy |
| 4 | Golden megaphone for diamonds | **Standby**: the owner answers later |
| 5 | Ancient reward | **Standby**: decided when the game is further along; the current one stays provisional |
| 6 | Currency | Later: three denominations (100 HD = 1 K, 100 K = 1 KK), all shown in the bag. Single currency until the economy talk |
| 7 | Performance measurements | Postponed (the PC is busy with heavy programs) |
| 8 | Dungeon keeper in the doorway | Open: the owner answers later |
| 9 | Test account | The owner's account, character `KitoALN`. Only in the `PT_LOGIN_*` environment variables of the owner's PC, never in the repository |
| 10 | The week | Features and creatures this week (guild, mail, ranking, season pass included); effects, map look and performance next week. Codex does the work; Claude briefs, reviews, builds and commits. A game build at the end of the week for the owner's weekend tests |

## Consequences
- The night prompt in the README follows this order; effects and the map's look leave it.
- `Tools/unreal/world01_build.py` places the healer and the citizenship clerk in Aurora's lab and the mother in a Aurora house.
- Megaphone, Ancient reward, currencies and the keeper's place stay as they are until answered.
