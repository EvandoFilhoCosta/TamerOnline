# Controls (controles)

The binding of every input action on each device, from the C13 input audit (Vol. 1 ch. 13, 2026-09-30).
Decisions: ADR-002 (input architecture), ADR-008 (focus). Rule: CLAUDE.md "Input on every device".

**Current overrides (ADR-030, validated 2026-10-08):** M=map, Esc=menu, B=bag;
View tap=Dex, hold 0.4 s=map, Start=menu. Keyboard7/8 and LT+X/B are quick items3/4,
not moves7/8. Touch uses icon buttons. These override historical tables below on every device.
Native DeviceCoverage passed in the 136-unit run; two-bot ViewGesture passed. Physical device
navigation/feel stays manual; the final map screen remains pending.

- **Source of truth:** `Tools/unreal/m1_create_input_assets.py` (`IMC_KBM`, `IMC_Gamepad`, the not-applicable reasons,
  the reserved keys) and `Tools/unreal/m1c13_touch_controls.py` (the on-screen buttons). Change the scripts, re-run
  them, then update this table.
- **Guard:** `PT.UI.Input.DeviceCoverage` fails if an action has neither a binding nor a written reason on a device,
  if a reason is left on an action that is now bound, or if one key drives two actions in one context.

## 0. The gamepad layout (ADR-025, the user's, 2026-10-08): this replaces the Gamepad column below
The Gamepad column of the table in §1 describes the layout before 2026-10-08 where it differs from this one.

| Control | Action | What it does |
|---|---|---|
| A / Y / X / B | `IA_Skill1`..`4` | Attacks 1 to 4 (2026-10-14: **A is move 1**, X is 3). **A is contextual:** with something usable in focus and the trainer out of combat it interacts instead (`GamepadInteractSkillSlot`, `ShouldFaceButtonInteract`); with a list panel or a choice box open it answers it |
| LT (held) + A / Y | `IA_SkillModifier` + `IA_Skill5`..`6` | Attacks 5 and 6 (chord blocks plain face mapping) |
| LT (held) + X / B | `IA_QuickItem3` / `IA_QuickItem4` | Quick items 3 and 4; former move 7/8 combinations (ADR-030) |
| RT | `IA_TogglePartner` | Releases or recalls; **with the bar's cursor on another creature, swaps to it** |
| LT (held) + RT | `IA_SkillModifier` + `IA_PartnerStay` | The partner stays where it is / comes back (2026-10-09; **not in the user's table: provisional**). Alone, RT still releases and recalls |
| D-pad Up / Down | `IA_TeamPrevious` / `IA_TeamNext` | Moves the party bar's cursor (blue). A fainted creature stays in the sequence, dimmed |
| D-pad Left | `IA_Interact` | The contextual action: interact; with nothing to use, ride or get off (2026-10-20, `Net.Action.Mount`; Surf needs no button). Uses the line of an open list panel |
| D-pad Right (held) | `IA_ItemWheel` | The quick items' wheel (ui.md 4.5, 2026-10-14): the left stick points, the release uses the item on the creature out. Keyboard and touch: not applicable (quick keys, buttons and the bag) |
| RB | `IA_ThrowBall` | Capture: throws the first ball at the fainted body in reach |
| LB | `IA_Emote` | Tap: the quick emote. Hold: the radial (the emote wheel today) |
| Right stick | `IA_SwitchTarget` | Next target; the line of an open list panel or of the loot window |
| Start / View | `IA_Menu` / `IA_Dex` | The menu (2026-10-22: the bag is one of its tiles) / View tapped is the creature index, View held 0.4 s the map |
| L3 / R3 | `IA_Moves` / `IA_QuickItem` | The moves panel / the quick item (neither is in the user's table: provisional) |

Not built yet from the user's text: the ball type cycling on RB, the radial's categories, the contextual prompt for
mount and surf (M9), attacks 7 and 8, the camera on the right stick (the camera is fixed today).

## 1. The table
| Action | Keyboard + mouse | Gamepad | Touch |
|---|---|---|---|
| `IA_Move` | WASD | Left stick (dead zone 0.2) | Virtual joystick (bottom left) |
| `IA_Zoom` | Mouse wheel | N/A: the right stick switches targets; fixed camera distance (D4 console). A distance option comes with the options menu. | Two-finger pinch |
| `IA_SelectTarget` | LMB: click a creature = select exactly that one (server-checked, ADR-013); hovering a hostile creature shows the sword cursor and its rim / click the ground = click-to-move / click an interactable (walk into range, then use it) | N/A: no pointer. With nothing selected, the nearest valid creature in front is selected by itself; `IA_SwitchTarget` changes it. | N/A: same as gamepad. Tap-to-select comes with tap-to-move (M10). |
| `IA_SwitchTarget` | N/A (2026-10-02): the mouse picks the target (hover + LMB). No Tab | Right stick flick (dead zone 0.7, once per push): next creature, selected; creatures only (a combat button, ADR-013); interactables are chosen by facing them | "Switch" button, same rule |
| `IA_Interact` | E; RMB (the hovered target). On a hostile creature under the cursor, RMB (or E) **selects it and, with a partner out, commands Skill 1 at it** (Tibia habit, 2026-10-03); on a sign, chest or NPC it interacts as before | D-pad Down | Tap the prompt |
| `IA_Skill1`–`4` | 1–4: the partner uses the move in that slot on the selected target (M2 S6, ADR-016) | A / B / X / Y, same | Buttons 1–4, same |
| `IA_Skill5`–`8` | 5–8 | LT + X / Y / A / B | Buttons 5–8 |
| `IA_CycleBall` | Z: the next kind of ball the player carries | LT + RB | "Next ball" button |
| `IA_ToggleCamera` | V: the top-down game camera or the third-person one (the owner, 26/10); in third person the right (or middle) mouse button held and dragged turns the camera, a right click without dragging still interacts | LT + L3 (provisional; the stick does not turn the camera yet) | "Camera" button |
| `IA_DirectControl` | X: the trainer hides in the creature out (one comes out when none is) and the player steers it, anywhere (the owner, 26/10; `masmorras.md`); again, the trainer comes back. Nothing in a dungeon | LT + R3 (provisional) | "Be it" button |
| `IA_ThrowBall` | Q: throws the first ball of the bag at the focused (or nearest) fainted body (M4, `captura.md`) | LT, same | "Ball" button, same |
| `IA_QuickItem` | R: uses the quick item on the active creature (M4: a Health potion if it is hurt, else a Mana potion; `itens.md` §11) | D-pad Left, same | "Item" button, same |
| `IA_TogglePartner` | Space: release the lead creature, or recall the partner (M2 S5, ADR-015) | D-pad Up, same | "Partner" button, same |
| `IA_PartnerStay` | G: the partner stays where it is; again, it comes back (`equipe.md` §6b). **Steering the creature (direct control, `masmorras.md`) the same input is its dodge** | LT + RT, same | "Stay" button, same |
| `IA_Party1`–`6` | F1–F6: release that team slot, recalling the partner first (the party bar, 2026-10-02); a click on the bar's slot does the same | N/A: D-pad Up / Down move the party bar's cursor and RT releases or swaps to it (ADR-025) | N/A: tap the slot on the party bar |
| `IA_Emote` | T (tap: quick emote; hold: emote wheel, point with the mouse and release, or click) | RB / R1 (same; the move stick points while held) | "Emote" button (same; tap an entry) |
| `IA_Dex` | P: opens and closes the creature index panel (M4, `bestiario.md`) | View / Select, same | "Dex" button, same |
| `IA_Moves` | K: opens and closes the moves panel of a creature (M4, `golpes.md` §6); click a line | L3 (the left stick's click), same; the panel takes the pad while open | "Moves" button, same; tap a line |
| `IA_Bag` | B: opens and closes the bag panel (M3, `itens.md` §9) | not applicable: a tile of the menu (Start) since 2026-10-22 | "Bag" button, same; tap an item to move it |
| `IA_Menu` | Esc: the menu (provisional: the game's choice box with Bag, Moves, Index) | Start | the HUD's Menu icon button |
| `IA_Map` | M: the map (it does not exist yet: a "coming soon" box) | View held (it is `IA_Dex` held) | the HUD's Map icon button |
| *Party wheel* (M4) | C (reserved) | none (D-pad Right is the quick items' wheel since 2026-10-14) | a button, added with the wheel |

- **Skills 1–6 are commands for the active creature's moves** (`combate.md` §7). The trainer never attacks.
- **The emote wheel is not a new action** (M2 S8): the controller times the hold of `IA_Emote` (0.25 s) instead of a
  Hold trigger, because a tap must still reach it on release. While the wheel is open, `IA_SwitchTarget` switches its
  page and `IA_Move` points (held) or closes it (left open) (`emotes.md` §2).
- **List panels on the gamepad** (2026-10-07; the bag and the moves panel): while one is open **and the player is on
  the gamepad**, it has the pad (`APTPlayerController::PushUiList`): `IA_SwitchTarget` (right stick) up / down picks
  the line, left / right is the panel's side action (the moves panel: another creature), and `IA_Interact` (D-pad
  Down) uses the line. Closing the panel gives the pad back to the world. Mouse and touch are never captured: E and
  RMB keep working with a panel open. PROVISIONAL until the UI stage brings CommonUI focus navigation.
- **The loot window is not a new action** (2026-10-07, `captura.md` §2): while it is open, `IA_Interact` takes the
  marked lines (or everything when none is marked) and `IA_SwitchTarget` (the gamepad's right stick) picks the line
  (up / down) and marks it (left / right). Mouse and touch click or tap the lines and the buttons. PROVISIONAL until
  the UI stage decides the final gamepad layout (README question on the D-pad).
- **The party wheel** gets its action (`IA_PartyWheel`) and its three bindings in the M4 stage that builds it. The
  script refuses any other binding on the reserved keys.
- **Retired:** `IA_PartyPrev` / `IA_PartyNext` (D-pad Left/Right cycling). The party wheel replaces them. Deleted in C13.

## 2. What changed in the C13 audit
- R1 was both `IA_Skill6` and the planned emote wheel. R1 is now the emote; Skill 6 moved to RT and Quick Item from RT to
  D-pad Left.
- New bindings: Tab for `IA_SwitchTarget`, T for `IA_Emote` (0 was out of reach from WASD while the mouse picks), R1
  for `IA_Emote` on gamepad.
- Touch got its action buttons: the committed touch widgets were empty. `UPTTouchControlsWidget` now builds the
  joystick and 11 buttons from data, with placeholder looks and labels from the `PTUI` String Table.

## 3. Prompts and labels
- The interaction prompt reads the key from the active mapping context: `[E] Read`, `[D-pad Down] Read`, `Tap: Read`
  (`interacao.md` §4).
- Short key labels are `PTUI` String Table entries `Key.<key name>` until the button icons of the options menu chapter.
  Remapping and rumble wait for the same chapter.

## Cursors and ground rings of the UI pack (2026-10-11)
| Cursor | When (`UPTFocusComponent::PickCursor`) | Engine slot (`HardwareCursors`) |
|---|---|---|
| Sword | over a hostile creature, with a creature out | Crosshairs |
| Blocked | over a hostile creature with no creature out (the trainer never attacks) | SlashedCircle |
| Talk | over an interactable of type `Interaction.Talk` | GrabHand |
| Ball | over a fainted body, when the player carries a ball | EyeDropper |
| Hand | over anything else usable (a chest, a sign, a body with no ball) | Hand |

| Ring | Under | Who sees it |
|---|---|---|
| Attack (the selection) | the selected target; **it beats while the partner attacks it by itself** | the owner |
| Focus | the creature an attack command would pick, on gamepad and touch, while it is not the selection | the owner |
The meanings were approved by the user on 2026-10-12, provisionally. The player's own creature has **no** ring (the ally
ring of 2026-10-11 was removed at the user's request).

## Confirmed controls (2026-10-08, Codex handover)
- Quick items 3 and 4: keyboard 7 / 8; gamepad LT + X / LT + B (the former moves 7 and 8). Confirmed by the user.
- Keyboard: M map, Esc menu; B keeps opening the bag.
- Gamepad: View tap opens the index; View held for 0.4 seconds opens the map; Start opens the menu, whose Bag tile opens the bag.
- Touch: the corresponding icon buttons inject the same input actions.
- These bindings already exist in the implementation; the map screen remains pending.

## View cancellation (2026-10-08 continuation)
A canceled press requests neither screen. A completed tap requests Dex once; a hold requests Map once and suppresses
the subsequent tap. Duplicate release/timer events are ignored. The shared helper passes 11 standalone MSVC checks;
PT.UI.Input.DeviceCoverage includes the regression checks and passed in the native 136-unit run.
Two-bot ViewGesture checks tap/hold through injected Enhanced Input actions, not physical touch/gamepad.

## Remapping the keyboard (2026-10-21, week list item 4)

- Options → Controls lists every keyboard and mouse binding with the gamepad's (fixed, ADR-025) and touch's beside it.
  Click a key (or pick it with the pad and press A), press the new key: it is used at once; a key already used by another
  action swaps with it. Escape is fixed (menu and cancel). A wait begun with the pad accepts only keyboard keys.
- The rule is `PTInputRemap::Assign` (`PT.UI.Input.Remap`); each local controller plays a runtime copy of `IMC_KBM` with
  the overrides (the assets are untouched); saved on the PC by `UPTOptionsSubsystem::KeyboardKeys`.
- The move bar, quick items, the HUD's buttons, the party hints and the tutorial texts read the current keys.
- Differs from the canvas (6.5, "a rever"): the options shell keeps its two tabs; all 33 bindings are listed one by one.
