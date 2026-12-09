# UI: approved decisions and the art pack

Source: the user's private design canvas "Tamer Online UI" (claude.ai, not in the repo) and the review of
2026-10-07 (groups 1 to 5). This file is the record of what was decided; the drawings stay on the canvas.
**Groups 6 to 14 are not reviewed: nothing of them is implemented.**

## 1. The general rule
- When the UI shows a creature, the trainer or the map, it shows **the game's own thing**: a render of the 3D model,
  our character, a capture of the map. Never a drawing.
- CLAUDE.md still holds: behaviour in a C++ base class, look in UMG; every text is localizable `FText`; every input
  works on keyboard+mouse, gamepad and touch in the same stage it is created.

## 2. What was reviewed (groups 1 to 5)

| # | Screen | Decision |
|---|---|---|
| 1.1 | Login, model A | **Approved** |
| 1.2, 1.3 | Login, models B (cinema) and C (side by side) | Discarded |
| 1.4 | Server, characters and character creation | **Approved with a change:** the character is the 3D one (still to be made); it starts with one default outfit where only the color changes |
| 1.5 | Loading | **Approved with two changes:** (a) a bank of background images: a Data Asset with the list per region, one drawn at random on every load; (b) the running creature is the real 3D model |
| 2.1 | Main HUD, model A (with XP) | **Approved with a change:** in the move bar **slot 1 is always the basic attack**: fixed, it can't be swapped. Slots 2 to 6 are equippable and show an "empty" state with no move. The other buttons stay as they are for now |
| 2.2 | HUD on the phone | Not mentioned in the review: **not approved yet** (see the README's questions) |
| 2.3 | Interaction, rings, cursors, destination | **Approved:** yellow outline and a small button beside the thing (Open, Talk, Take); cursors; ground rings; animated destination marker |
| 2.4 | Damage, states and drops | **Approved** |
| 2.5 | Loot window of a defeated creature | **Approved with a change:** "Take all" / "Take the marked ones". "Take everything by itself" (auto-loot) is VIP only, through F16, which ships switched off |
| 2.6 | Level up, discreet | **Approved** |
| 2.7 | Server notices and notifications | **Approved** |
| 2.8 | Player announcement, 4 megaphones | **Approved** |
| 3.1 to 3.3 | HUD styles B (Adventure), C (Arcade Pop), D (Hologram) | Discarded |
| 4.1 | Start menu | **Approved:** Team, Bag, Bestiário, Quests, Map, Events, Social, Pass, Profile, Shop, Achievements, Settings. "Look" became "Profile"; "Skills" left the menu (moves live inside the creature's screen) |
| 4.2, 4.3, 4.4 | Quick bag, full bag, bag with locked slots | **Approved** |
| 4.5 | Wheels: quick items and emotes | **Approved:** the quick item wheel exists on the gamepad only. **Swapping the creature is D-pad up / down, no longer a wheel** |
| 5.1 | Capture | **Approved with a change, still open:** only the 3D ball shaking, with 3 dots of progress, and "Escaped!" in the same way. The user is still deciding whether it stays |
| 5.2, 5.3 | Bestiário quick window (scan) and full Bestiário | **Approved** |
| 5.4 | Team and creature: modules, moves and upgrades, look, evolution | **Approved** |
| 5.5 | Moves as a separate screen | Approved as drawn, but it left the menu: it lives inside the creature's screen |
| 5.6 | Depot of the Center | **Approved** |
| 5.7 | Level, new move and evolution, big version | Discarded (the discreet 2.6 stays) |
| 5.8 | Trainer's faint | **Approved** |

Not reviewed (do not build): 6 Trainer (profile, look A/B/C, settings), 7 World and quests (map, quests, dialogue,
chest choice, events), 8 City (heal, mart, scan and return, account storage, player shop, mail), 9 Social and trade,
10 Guild, 11 Party and dungeon, 12 Premium shop and pass, 13 Window animations, 14 Brand and icons (the assets of
group 14 are the pack of §4; using them still waits for the UI stage).

## 3. What the decisions change in what already exists
- **Move bar (`UPTMoveBarWidget`, `golpes.md`):** **done on 2026-10-07 (the C++ base).** Slot 1 is the fixed basic
  attack: `Net.Action.EquipMove` refuses slot 1 (`FixedSlot`), the bar draws it apart, and slots 2 to 6 draw an empty
  state. PROVISIONAL until the user answers which move is the basic attack: the one in slot 1, the species' first
  move in `species_moves.csv` (README question).
- **Creature swap:** D-pad up / down cycles the team. Today D-pad up is `IA_TogglePartner` and D-pad down is
  `IA_Interact` on the gamepad (`controles.md`): the remap is a UI-stage change with its own decision (README question).
- **Loot (`captura.md` §2):** **done on 2026-10-07 (the C++ base and a minimal list).** Interact opens the window
  with the drops, "Take all" and "Take the marked ones"; auto-loot waits for the entitlements (F16, off).
- **Capture (`captura.md` §3):** the provisional cue (the ball flies, absorbs, shakes, closes or breaks) already
  matches "the 3D ball shaking"; the 3 dots and "Escaped!" are HUD work, pending the user's decision.
- **Bestiário panel, bag panel, creature depot lines:** the panels built in code are placeholders for 4.2 to 4.4, 5.2,
  5.3 and 5.6.
- **Loading and character creation** belong to M5 (accounts) and to the first trainer model.

## 4. The art pack (`docs/UI/`)
The user's pack "Tamer Online: brand, icons and crests" (2026-10-06), extracted in `docs/UI/` with its folders and
its `LEIA-ME.txt` (read it before importing anything). SVG and PNG are versioned (PNG through LFS); the `.zip` is
git-ignored. **Nothing is imported into Unreal yet**: that happens in the UI and icons stage.

| Folder | What it has |
|---|---|
| `logo/` | main logo, horizontal, emblem, app icon, one-color versions; the animated logo (MP4, WebM, GIF, HTML) |
| `icones/tipos/` | the 18 type icons (PNG 256 px, transparent, and SVG) |
| `icones/brasoes/` | factions, police (badge and 6 ranks), secret missions |
| `icones/guilda/` | the guild crest editor's pieces in white (shape, division, symbol), tinted in game |
| `icones/moedas/` | game coin, diamond, guild point, event token, dungeon crystal |
| `icones/sets/` | 8 equipment sets by type, each with its seal and 5 pieces (core, claw, scale, crystal, emblem) |
| `icones/cursores/` | mouse cursors (default, sword, sword-target, talk, take, capture, blocked), destination and attack markers, ground rings (attack, focus, ally, white-to-tint) |

From the LEIA-ME, for the import stage: textures in group UI, `UserInterface2D`, no mips, sRGB on, never stream;
software cursors with the hotspot at the top-left; rings and the destination marker are ground decals (one material,
tinted); a guild crest is four tinted UMG images and only the piece and color numbers travel on the network; fonts
Teko, Barlow and JetBrains Mono (OFL). Suggested places: `Art/UI/Marca/` for sources, `Content/UI/...` in Unreal.

## 5. Order of work (proposal)
1. ~~C++ bases of the move bar (slot 1 fixed, 2 to 6 equippable) and of the loot window, with minimal UMG and input on
   the three devices.~~ Done on 2026-10-07.
2. The creature's screen (moves, upgrades, evolution) replacing the console commands of `golpes.md`. **A minimal
   list exists since 2026-10-07** (`UPTMovesWidget`, `IA_Moves`); the drawn screen of 5.4 is still to do.
3. ~~Import of the pack (cursors, rings, type icons) with a versioned script in `Tools/unreal/`.~~ Done on 2026-10-08
   (`ui_import_pack.py`): the mouse cursors (default, sword over a hostile creature, hand over something usable), the
   ground rings and markers (`M_PT_GroundMark` and six instances; the selection ring is the pack's attack ring, the
   click marker its destination marker) and the 18 type icons (imported, not shown anywhere yet). Still in the pack and
   not used: the talk, capture and blocked cursors, the focus and ally rings, coins, crests, sets, the logo.
4. The rest of groups 1 to 5, in the order of the canvas; groups 6 to 14 after their review.

## 6. Decisions of 2026-10-09
- **The map** is a tile of the Start menu (4.1) and opens directly by holding View / Select (or P) for 0.4 s; a tap
  on the same button opens the creature index. Until the map exists the hold does nothing.
- **The mouse cursor** is drawn at 65 % of the pack's size (`CURSOR_SCALE` in `Tools/unreal/ui_import_pack.py`).

## 7. The canvas screens as files (2026-10-14)
The screens are in `docs/UI/telas/*.dc.html` (HTML/CSS; `docs/UI/INDEX.md` lists them with their state). A screen is
built from its file: the colours, fonts and sizes are in its `<style>` block ("modelo A": background `#0b0f1a`, cyan
`#4ee3ff`, gold `#ffcf4a`, glass panels; Teko, Barlow, JetBrains Mono). `telas/descartadas/` is never built. Approved:
groups 1, 2, 4 and 5; groups 6 to 14 are "a rever" and are built only when an order names the screen. The labels in the
files are the final text in Portuguese; the game's source strings are English until the project has a pt-BR target.

## 8. What is built from the canvas (2026-10-14)
| Screen | State in the game |
|---|---|
| 2.1 Main: move bar and orb | Built (`UPTMoveBarWidget`): 4 + 4 slots (the canvas draws 3 + 3), key, type icon and stripe, cost, cooldown cover, orb with name, HP and MP. Missing: the health arc, the gamepad's letters, the buffs row, the quick items |
| 2.1 Main: team pills | Built (`UPTPartyBarWidget`): face, name, state, health bar, edges for "out" and for the cursor |
| 2.1 Main: XP bar and level pill | Built (`UPTTrainerXpWidget`, 2026-10-15) |
| 2.1 Main: orb's health arc, the gamepad's letters on the keys | Built (2026-10-15): forty pieces that go dark; `GamepadSkillLabels` |
| 2.6 LevelUpMini | Built (2026-10-15): the card and the "+N XP"; no "see everything" yet |
| 2.1 Main: minimap, place name, system buttons, states, the ball | Built (`UPTHudFrameWidget`, 2026-10-17): the minimap is a radar of dots (no ground yet); buttons for the panels that exist (Bag, Moves, Index) |
| 2.7 Alerts | Built (`UPTAlertsWidget`, 2026-10-17): ribbon, side notices, the place's name; requests (party, trade) and the daily reward wait for those systems |
| 2.1 Main, rebuilt on 2026-10-20 (ADR-029) | Six moves in two arcs, the 150 px orb with the portrait and the ring in two halves (health, MP), the orb's corner button (trainer), the trainer's level and experience beside the orb, quick items, Bag / Map / Menu, the 168 px minimap, the party pills with the species' icon. What still differs is listed in the devlog entry of that day |
| 2.1 Main, finished further on 2026-10-21 | The HUD's materials (`M_PT_UI_Radial`, `_Sphere`, `_Circle`) and line icons: a smooth two-half ring, a shaded ball, a round portrait, a wedge cooldown, a padlock, the trainer on the orb's corner button, icon buttons with a "coming soon" box, quick items with pictures, counts and keys (7 and 8 use the third and fourth) |
| 2.1 Main: group panel, the button over the target | Built: the group panel (2026-10-20), the button over the target (2026-10-21, see 2.3) |
| 2.4 CombatFx: the numbers | Built (2026-10-12, `APTCombatTextActor`): the number in the canvas's colour and size by kind of hit (neutral, "Super effective" bigger with "!", "Not very effective", "Immune", "Miss"), the caption under it. Not built: critical hits (the game has none), heals and XP as numbers, the drop names by rarity, the chat lines, the state icons on the bars |
| 2.1 Main, quick items | 2026-10-12 (evening): the three slots after the ball are the character's choice, saved; the left button uses a slot, the right button changes its item (the ball's kind on the first). Not built: the change by gamepad, dragging from the bag |
| 2.1 Main and the mouse | 2026-10-12: a click (either button) on a move slot commands the move, on a quick item uses it; the bar is collapsed while a conversation is open; notices sit above the bar. Not built: dragging an item from the bag to a quick slot |
| 2.5 Loot | Built (2026-10-12, `UPTLootWindowWidget`): the glass window beside the body, the mark, the item's square, name, count, the money line in gold, "Take all" / "Take the marked ones", the VIP line dimmed. Differences: no item icons (a coloured square with the first letter), the title is "Loot" (no species name or damage share), no bag count, no key badges on the buttons, no entrance animation |
| 2.3, 2.8 | 2026-10-21: the prompt is the canvas's pill (dark glass, gold border, the key in a round badge in the device's colour, the action, the NPC's name under it, a fade-in) beside the thing; the attacked creature has the plate "<name> · target" with a red bar (`UPTTargetPlateWidget`, `PT.UI.TargetPlate`). Megaphones: built on 2026-10-20 |
| 1.4 CharCreate, step "Criar" | Built (2026-10-12, `UPTCharacterCreateWidget`): name with its check and "Random", body, skin, hair style (the canvas has only the colour; the game has styles too), hair colour, starter clothes, the game's own trainer turning, back and create. Differences: one flat background colour (no radial fade), no step header, no "on the head" line (no hat data yet), the button says "Create character" and returns to the list (the canvas enters the game), turn buttons instead of dragging, a gamepad gets its name from "Random" |
| 5.8 Faint | Built (2026-10-12, `UPTFaintWidget`): the card, where the trainer comes back, the experience lost, no item lost, the count. Differences: a red veil instead of the gray scene with red edges, dots instead of the three line icons, a ring that does not empty |
| 7.2 Quests (provisional) | The tracker only (two cards under the minimap, `UPTAlertsWidget`, 2026-10-17); no quest log |
| 7.3 Dialogue (provisional) | Built (`UPTDialogueWidget`, 2026-10-17): box, speaker plate, answers; no portrait, no world bubbles, no quest card |
| 1.x, 4.x, 5.x | Not built: lists in code |

A widget takes the canvas's look from `PTUIStyle` (`Hex`, `Round`, `GlassPanel`, `HealthColor`); a type's colour comes from
`UPTCombatSettings::TypeColors`. Fonts: the engine's, until the canvas's are in the project.
