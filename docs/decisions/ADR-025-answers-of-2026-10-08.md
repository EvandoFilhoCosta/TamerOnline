# ADR-025: the user's answers of 2026-10-08 (name, controls, capture, evolution, art direction, balance)

Status: **accepted** (the user's own answers to the README questions and to the manual tests of M2, M3 and part of M4).
Where an answer needs work that is not done yet, the section says where it is pending.

## 1. The game's name
- For the player the game is **"Tamer Online"** (brand, screens, window title). The Unreal project, modules, targets
  and paths stay **TamerOnline** (CLAUDE.md "Naming"). "Tamer Online" is the old working title: it stays only in the name of
  the PDF series.

## 2. The basic attack ("Attack")
- Slot 1 of the move bar is the creature's **Attack**: one move per species, fixed, with no MP cost, meant to be used
  all the time. Criatura 004 and Criatura 005: Scratch. Criatura 006: its own (Tail Swipe, provisional name and numbers).
- In data it is **the first row of the species in `species_moves.csv`**. An evolution puts the new species' Attack in
  slot 1 by the existing rule (a move the new species doesn't know leaves its slot; its first starting move fills it).
- Pending: the Attack repeating by itself while a target is selected (the "automatic basic attack" of Vol. 2 ch. 6).

## 3. The gamepad layout (target; replaces the layout of ADR-002's table)
| Control | Function |
|---|---|
| X / Y / A / B | Attack 1 / 2 / 3 / 4 |
| LT (held) + X / Y / A / B | Attack 5 / 6 / 7 / 8 (the bar has six today; 7 and 8 are reserved) |
| RT | Release or recall; with another creature selected on the bar, swap to it |
| D-pad Up / Down | Previous / next creature of the team (a fainted one stays in the sequence, marked) |
| D-pad Left | Contextual action (interact today; later mount, surf...) with its prompt on screen |
| D-pad Right | Contextual action / the radial's next category |
| RB | Capture (throw the selected ball); cycling the ball type comes with more ball types on the HUD |
| LB (held) | Radial menu of interactions and emotes (the emote wheel today) |
| Start | Main menu (the bag today, until the Start menu exists) |
| View / Select | Map (the creature index today, until the map exists) |
| Left stick / Right stick | Movement / camera (switch target today; with LB held it points at the radial) |
| L3 | Moves panel (not in the user's table; kept until the Start menu holds it) |
- Rule: the player plays without opening menus; context decides what a button does.
- List panels on the gamepad (the bag, the moves panel: right stick picks, the contextual button uses) stay as they
  are until the UI stage, as the user accepted.

## 4. HUD on the phone (canvas 2.2)
- Approved; it may change later.

## 5. Capture feedback (canvas 5.1)
- No three dots. The ball shakes, then **a light on the ball: green = caught, red = it broke**, and the message.

## 6. Evolution levels
- Per species, in data (`species.csv`). For the Criatura 004 line: **16 and 36**. Other lines will have their own (a bug
  line evolves much earlier). The trainer's level cap is still open; the levels are revisited when it is decided.

## 7. Accounts (M5)
- Day one: **e-mail and password only**.

## 8. Milestones
- Mount, surf and the ranked Gigante are **M9**, not the M4 checkpoint: they need more species, the new art
  direction and a water worth surfing on.

## 9. The Leader
- Its chase is right. It may go farther later (about 35 m) when the maps are bigger; unchanged for now.

## 10. Art direction (ADR-022 goes back to "in review")
- The stylized test map was **not approved**: ugly water, repeated textures, too few objects for a top-down camera,
  shadows too dark, a world that looks empty and too clean. The creatures react well to the light; the rest does not.
- Direction: **each place has its own mood, and lighting is not realistic**:
  - forest: daytime, strong contrast, green, flowers, marked paths; no day and night cycle there;
  - snow: overcast, cold, not dark; snow in the air and on the ground (footprints later);
  - a dark island for Ghost types: felled trees, dark and atmospheric;
  - a deserted island with ruins (a sphinx) for Psychic types; a desert.
- The world must look **full**: density of props matters more than realism. Neither cartoon nor realistic.
- The pack "Stylized Nature & Environment Vol. 1" was bought by the user, who has the right to use it.
- The UI must not have oversized elements or take screen space it doesn't need.

## 11. Balance: big numbers
- The user wants large health pools and large damage numbers (an MMO feeling; gear, outfits and levels will add more
  later). Health and damage are scaled together so that fight times don't change (`combate.md`).

## 12. Field capabilities are not moves
- Cut, Rock Smash, Headbutt and Dig on Criatura 004 are **field capabilities** (F12), not fight moves. Whether each
  species keeps them is a column of `species.csv` (README question).

## 13. Answers of 2026-10-09
- Criatura 004 keeps its field capabilities.
- The trainer's level cap is **99**.
- Criatura 006's Attack is **Wing Attack** (physical, Flying, no cost; provisional). Tail Swipe is an ordinary move.
- The art session may import "Stylized Nature & Environment Vol. 1" (outside git), with screenshots for approval.
- The old sword cursor files are deleted; the cursor is drawn 35 % smaller (a number in the import script).
- Health and damage stay at x10.
- View / Select: a tap opens the creature index, **held for 0.4 s it opens the map**; the map is also a tile of the
  Start menu. Start keeps opening the bag until the menu exists.
- Mega evolution: designed on paper in `docs/gdd/mega-evolucao.md` (levels 50 to 65, a bracelet plus the species'
  stone, temporary, a bar that fills by landing hits).

## 14. Answers of 2026-10-10
- **Mega evolution:** the bar fills by hitting and is spent by the mega; **how fast it fills, how much a mega costs and
  how long it lasts stay open until there are play tests with other people** (pending, on purpose). The stone only
  has to be **in the bag** (not held by the creature); later an equip bag for mega stones may hold them so they don't
  take bag space.
- **Stay / Come back on the gamepad:** LT + RT is kept.
- **The name:** "Tamer Online"; it does not change.
- **M5:** the tables of ADR-026 are approved.
- **Selection:** a selection is kept until the creature faints or the player leaves; **Come back does not clear it**.
  The user also reported creatures "selected by themselves", some attacking and some not: that was the automatic
  selection of gamepad and touch (it never provoked) next to the explicit one (it does). **Nothing is selected by
  itself any more:** on gamepad and touch an attack command with nothing selected picks the creature in front
  (`UPTTargetSelectionComponent::SelectFocusedIfNone`), and that pick provokes like a click. Come back remembers the
  selected target as called off, so the partner returns to its trainer while the target stays selected
  (`APTPartnerAIController::ComeBack`).
- **Capture:** everyone sees the ball on the ground and its green or red light; only the player who threw gets the
  message. (Already so: the ball is a replicated cue, the message is the thrower's notice.)
- **The art pack "Stylized Nature & Environment Vol. 1":** bought at the original store, licensed, with an invoice.
  It may be used; scenery screenshots of it may be committed (the repository is private).
- **The second art test:** the lighting is good; the problem is not density but composition: flat-colour ground, no
  grass, no variation, no groups. `arte.md` section 13.
- **Manual tests:** whatever can be tested without the user is tested by the machine and **is not listed for the
  user at all**. Pending items are developed little by little, to close the volumes.
- **`docs/site/tameronline.html`:** the future site of the game (accounts, VIP shop, map). The user allowed it on GitHub;
  **not committed yet**: it embeds four provisional creature models, which never enter git (README question).

## 15. Answers of 2026-10-11 (the six README questions; every suggestion in use was accepted)
- **M5:** the development Supabase project is `<id-do-projeto>`; the session may use the Supabase MCP on it and
  only on it. Never a service-role key or a secret in the repository.
- **The site:** a copy of `docs/site/tameronline.html` **without** the provisional creature models may be committed; the
  original stays local.
- **Attacks 7 and 8:** yes, the bar has eight moves.
- **Character names:** 3 to 16 letters, single spaces, no digits; one development world; a deleted character's name is
  held for 30 days; **three characters per account** (the work order's test list; the book's five stays a column of
  `worlds`).
- **Art:** the third test is on the right track; the first real map (M7) follows that composition (`arte.md` §13).
- **Two balls on one body:** left as it is.

## 16. Answers of 2026-10-12
- **M5's doors stay database functions.** An Edge Function only where SQL is not enough.
- **The project's address and its publishable key may be in `DefaultGame.ini`** (`[/Script/PTOnline.PTOnlineSettings]`).
  The service-role key never enters the repository.
- **The Supabase permission** holds for later sessions, on the development project only, **while the work order brings
  it**.
- **Cursors and rings:** the meanings are approved, provisionally. **The ally ring is removed: the player's own creature
  has no ring.** The focus ring and the target's ring stay.
- **A rule for every block from now on:** it must end with something the user can **see or play**; a simple version on
  screen beats a complete one with no screen.

## 17. Answers of 2026-10-13
1. **The canvas screens** are to be read from `docs/UI/telas/` (HTML/CSS with an `INDEX.md`); the ones under
   `telas/descartadas/` are never built. *The folder was not on the machine in this session: nothing was built from it.*
2. **E-mail confirmation:** on in production, off in development (a setting of the Supabase panel, the user's).
3. **The game opens on the login screen** in a standalone or packaged game, behind one switch
   (`UPTOnlineSettings::bStartAtLogin`); PIE and the battery keep the command `PTLogin`.
4. **`L_Starter` is the opening map** (`GameDefaultMap`) until the official map exists; then it becomes a playable test
   field. The server map and the battery stay on `L_Dev`.
5. **The gamepad's A** interacts when something usable is near and the trainer is out of combat; otherwise it is its
   move. *The user wrote "move 1"; in the layout of section 3 A is the third face button (X, Y, A, B = 1 to 4), so A
   keeps move 3 until the user says the order changes (README question).*
6. **A new character starts with no creature.** The first one is chosen at the professor among Criatura 001, Criatura 004
   and Criatura 007. Names of towns and characters are provisional and live in a String Table by code (`Npc_Professor`).
7. **Level cap 99. Mega evolution** only after the adult form, between levels 50 and 65, with a bracelet and the
   species' stone, temporary, with a bar that fills by hitting (numbers only after player tests).

## 18. Answers of 2026-10-14
1. **The canvas screens** are in `docs/UI/telas/` (HTML/CSS) with `docs/UI/INDEX.md`, and are committed. A screen is
   built from its file. `telas/descartadas/` is never built. The index marks groups 1, 2, 4 and 5 as approved and 6 to
   14 as "a rever": the second kind is built only when the user's order names the screen, and stays provisional.
2. **The game opens on the login screen** (`bStartAtLogin`) only while the user tests it.
3. **The first creature** is chosen at the professor; names of towns and people are provisional, by code.
4. **The gamepad's A is move 1** (the user wrote it twice) and the contextual button: the face buttons are A, Y, X, B =
   moves 1 to 4 (X and A swapped from section 3); with LT held, 5 to 8 in the same order.
5. **Trainer level cap 99; mega evolution** only after the adult form, levels 50 to 65, bracelet + the species' stone,
   temporary, with a bar that fills by hitting.

## 19. Answers of 2026-10-15
1. **The screens marked "a rever"** (dialogue, healing, shop, quests) are followed as provisional.
2. **pt-BR now**, as its own block before the rest of the HUD: default language pt-BR, English as the fallback.
3. **The HUD has 8 moves, 4 + 4**: A, Y, X, B and LT + A, Y, X, B. Approved.
4. **The fonts** Teko, Barlow and JetBrains Mono may be downloaded, only from Google Fonts (OFL), with the licence kept
   and the source recorded in `docs/pipeline/external-art.md`.
5. **E-mail confirmation is off** in the development project (the user turned it off).
6. **The small reference map is optional**: the full map and the cut of the first village are enough.
7. **The canvas screens are provisional: the game decides when they disagree.**
