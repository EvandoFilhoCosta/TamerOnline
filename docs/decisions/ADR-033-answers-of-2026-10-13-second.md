# ADR-033: The user's answers of 2026-10-13, second batch (trainer fights, index reward, cubes and energy, social)

- **Status:** Accepted (the numbers of sections 3 and 4 are the assistant's, asked for by the user; provisional until played)
- **Date:** 2026-10-13
- **Milestone / chapter:** M4 (index) · M6 (trainers) · M7 (dungeons, growth) · M8 (social) · HUD

## Context
The user played the build, answered the README's open questions in one message and asked the assistant to decide
the dungeon drops and the energy ("tome essa decisão por mim").

## Decisions
| # | Subject | Decision |
|---|---|---|
| 1 | The fight with an NPC trainer | Format **B** stays (talk, its creatures come out one at a time on the map). **A trainer's creature never hits a trainer**: the fight is between the creatures. The player wins by defeating them all, and loses when it has no creature able to fight |
| 2 | Experience for registering a species | By **evolution stage**: base form **80**, second form **150**, third form **300**. See the check in section 2 |
| 3 | Dungeon difficulties | **Four**: Easy, Medium, Hard, Extreme |
| 4 | What a dungeon gives | A **cube** of the dungeon's element and of the difficulty's tier (section 3), plus balls, things to sell and a very small chance of an evolution stone that grows with the difficulty. A daily **energy** limits the runs (section 4) |
| 5 | Party invite | Waits **30 seconds**. Sent from a list of **players near you** (the gamepad's way), from the name box, or with `/invite Name`; the answer is a reddish line only the sender sees |
| 6 | Who moderates a party | The **leader**, always; it may hand the lead to another member |
| 7 | The chat | **Closed by default**: a small bubble in the corner. Enter (or a click) opens it |
| 8 | The ball's aim | The cursor becomes the ball as soon as the key is pressed (it used to wait for the mouse to move) |

## 2. Is 80 / 150 / 300 too much? (the user asked for an opinion)
No. With today's 34 species (20 base, 8 second, 6 third forms) registering **everything** pays 4 600 experience,
about what levels 1 to 10 cost together (100 at level 1 rising to 900 at level 10). But it does not arrive together:

| When | What it pays | Against the level's cost |
|---|---|---|
| First hour (levels 1 to 5, base forms of the first route) | 80 each | Most of a level at levels 1 and 2, a third of one at level 5: a nudge to go and look at things, which is the point |
| Second forms (seen around level 10 to 25) | 150 each | A sixth of a level at 10, under 4 % at 25 |
| Third forms (level 25 and later) | 300 each | 7 % of a level at 25, 2.5 % at 50 |

It is paid once per species, so nobody levels by it. If the first levels feel too fast, the fix is the first number
alone (`RegisterXpByStage` in `DefaultGame.ini`).

## 3. Cubes: how a creature grows (replaces the "growth item" of `progressao.md` §7)
- A cube has an **element** (the dungeon's) and a **tier**: **Basic** (Easy), **Medium** (Medium), **Ultra** (Hard),
  **Mega** (Extreme). A difficulty only drops its own tier. Names are provisional.
- A creature has **20 growth steps** in four bands of five. A band uses the cubes of one tier and of the creature's
  own element (its first type):

| Band | Steps | Cube | Cubes per step | Cubes for the band |
|---|---|---|---|---|
| 1 | 1 to 5 | Basic | 2, 3, 4, 5, 6 | 20 |
| 2 | 6 to 10 | Medium | 2, 3, 4, 5, 6 | 20 |
| 3 | 11 to 15 | Ultra | 2, 3, 4, 5, 6 | 20 |
| 4 | 16 to 20 | Mega | 2, 3, 4, 5, 6 | 20 |

- A step adds **2 %** health, attack and defense (40 % at step 20; the trainer's level stays the main strength).
- Steps 2, 5, 8, 11, 14 and 17 **unlock the species' next move**.
- **Evolving asks for the band to be finished**: step 5 to reach the second form, step 10 to reach the third (on top
  of the trainer level and the item of `species.csv`).

**What a run drops** (rolled on the server, for each player of the run):

| Difficulty | Cubes | Average | Runs for a band | Evolution stone | Also |
|---|---|---|---|---|---|
| Easy | 2, and a third 35 % of the time | 2.35 Basic | 9 | 0.5 % | 2 balls, materials to sell |
| Medium | 2, and a third 25 % of the time | 2.25 Medium | 9 | 1 % | 2 better balls, materials |
| Hard | 1, and a second 60 % of the time | 1.6 Ultra | 13 | 2 % | 3 better balls, rarer materials |
| Extreme | 1, and a second 30 % of the time | 1.3 Mega | 16 | 4 % | 3 of the best balls, rarer materials |

## 4. Energy
- Every character has **100 energy**; it comes back at **1 every 12 minutes** (120 a day), whether playing or not.
- A run costs **10** (Easy), **15** (Medium), **20** (Hard) or **25** (Extreme), **charged only when the run is
  won**, at the chest: losing costs time, not energy. In a party each member pays its own and rolls its own drops.
- So a day is 12 Easy runs or about 5 Extreme ones, and one creature takes about **1 day** for band 1, **1 day** for
  band 2, **2 days** for band 3 and **3 days** for band 4. A team of six, all the way: about six weeks.

## What was built with this ADR
1 (`UPTHostility`), 2 (`UPTDexSettings::RegisterXpByStage`, `Stages` generated from `species.csv`), 5 and 6
(`InviteSeconds`, `Net.Action.PartyLead`, the "near you" list of `UPTSocialWidget`), 7 (`UPTChatWidget`), 8
(`UPTFocusComponent::ApplyCursor`). **Sections 3 and 4 are design only**: cubes, growth steps and energy are not in
the game yet (the list's item 48).

## Alternatives considered
| Alternative | Why not |
|---|---|
| Energy charged at the entrance | A lost run would cost a tenth of the day; charging at the chest keeps hard dungeons worth trying |
| Random number of cubes with no guaranteed one | A run that gives nothing for a daily resource feels like a theft |
| One cube type for every element | The user wants a dungeon per element; the element is what sends the player to each of them |
| Right click on a player for a menu (look, invite) | Works only with a mouse; the "near you" list works on the three devices. The right click can come later as an extra |

## Consequences
- A save keeps two new things when section 3 and 4 are built: the creature's growth step and the character's energy
  (with the time it was last counted). A change of the save's format.
- `progressao.md` §7's "growth item" is the cube; its `growth_items.csv` becomes element x tier.
- An NPC trainer's creatures ignore an uncovered trainer: with no creature able to fight, the fight is lost by the
  rule that already existed (`PTTrainerBattle::HasLost`).

## Addendum: the third message of 2026-10-13
| Subject | Decision |
|---|---|
| Cubes and energy (sections 3 and 4) | **Confirmed** as written. Energy is built; cubes and growth steps are next |
| Experience in a party | Equal parts **plus a small bonus** (the assistant's to choose): 5 % more in total for each member beyond the first who shares the defeat (`ShareBonusPerMember`) |
| Right click on a player | **Not now**: an idea for later |
| The Social panel | Three tabs are wanted: **Friends, Party, Near you**; choosing someone near offers "invite to the party" or "add as a friend". Today: one tab with the party and who is near |
| A cursor for the potion | Only when used from the bag (right click there); the quick slots stay as they are |
| The item depot | **Items only.** Creatures are stored at their own machine (a small computer), on their own screen (5.6) |
| Character creation | **No ready-made templates**: the player edits the default character (hair, skin colour, each piece of clothing and its colour, by body). Whole-character skins come later as a separate thing |
| Creature animations | One animation per attack and per body plan: the proposal is `docs/gdd/animacoes-criaturas-proposta.md` (written by Codex, reviewed) |
| Item pictures | The 32 x 32 icons the owner put in `docs/maps/sprits/icones_itens` (local, never committed) may be used for items and drops; creature icons from there are not used |
| The goal of the week | A build where someone creates an account and a character, picks the first creature and plays the first map |
