# ADR-032: The user's answers of 2026-10-13 (the fourteen questions of the README)

- **Status:** Accepted
- **Date:** 2026-10-13
- **Milestone / chapter:** M4 (capture, shiny) · M6 (trainers) · M7 (dungeons) · economy and balance · social

## Context
The README carried fourteen open questions after the long sessions of 2026-10-12, each with a suggestion in use. The
user answered all of them in one message.

## Decision
| # | Subject | Decision |
|---|---|---|
| 1 | Shiny | The strength stays for now (wild: health x5, damage x2; caught: +15 % health, +10 % damage). **Catching one is harder: about 8 %** where it was about 15 % (`CaptureShinyMultiplier` 0.13) |
| 2 | Trainers | The nine of the first map stay as they are, provisionally; names, levels, teams and rewards are adjusted after playing |
| 3 | Experience from trainers' creatures | Other **players'** creatures never give experience in duels. **NPC trainers** of the map pay experience when beaten. **Open:** the format of those fights (see below) |
| 4 | Losing to a trainer | Stays: what every faint costs (5 % of the level's experience), and the player may try again |
| 5 | Economy | **Approved:** wild creatures give items and materials, never money. Players sell them to buy balls and potions; rarer materials with lower chances come later and go to the Market, between players |
| 6 | Evolution levels and health by level | **Approved** (`balanceamento-proposta.md`) |
| 7 | Registering a species in the index | **Approved**, with the scan window, and a bigger reward than 50. **Open:** 80 or 150 experience |
| 8 | Social screens | **Authorized:** friends, groups and chat (9.1 to 9.3 of the canvas) may be built |
| 9 | The twenty new species | Their provisional numbers stay until the balance stage |
| 10 | Dungeons | **Entrances in the world** (an NPC or a portal, by region). Using one shows a window to **choose the difficulty**; then the player is **teleported** to the dungeon. Their point is the **special materials that strengthen creatures and unlock their evolutions** |
| 11 | Experience and loot inside a dungeon | The focus is those materials; nothing else decided: the current behaviour stays until the rewards are reviewed |
| 12 | The dodge | **Approved** on G and LT + RT while the player steers its creature |
| 13 | The delay of the steered creature | Stays for now; to be tested before the playtest. **Later:** better creature animations, one fitting each attack of each species |
| 14 | Shiny chance and where the new species live | **Approved provisionally:** 0.5 % everywhere and the current places |

## What was applied with this ADR
- 1: `CaptureShinyMultiplier=0.13` (with a catch rate of 0.6 that is 7.8 %).
- 5 and 6: `items.csv`, `drops.csv`, `species.csv`, `trainer_level.csv` and the quest rewards (commit "the approved economy
  and balance, applied as data").
- 10: the difficulties of a dungeon (`Tiers`: Easy, Medium, Hard, Extreme, the four of `progressao.md` §7), the choice
  window and the teleport (`docs/gdd/masmorras.md` §2b). The materials themselves do not exist yet.

## Still open (in the README's questions, with the suggestion in use)
1. **The format of a fight with an NPC trainer.** A: an arena where the player steers its creature. B: talk to the
   trainer and its creatures come out one at a time on the map, up to six. Today the game does **B**. Suggestion: keep
   B on the map and use A (direct control) only inside dungeons.
2. **The experience for registering a species:** 80 or 150. Suggestion in use: **80**, as a number of the data.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Lower the shiny's catch chance with a fixed 8 % for every species | A multiplier keeps a rare species harder than a common one, shiny or not |
| Three difficulties (Easy, Medium, Extreme), as the answer says in passing | The project had already named four tiers for the growth materials; the user asked to check those names |

## Consequences
- Money enters the game only by selling to shops, quests, and later the Market: every price is now felt.
- The battery's loot checks no longer expect money, and its contested step carries its own drop sheet.
- The index needs a "registered" mark per species when item 7 is built (a change of the save's format).
