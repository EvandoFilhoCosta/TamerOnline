# ADR-013: Target selection, and the wild creature's faint and respawn

- **Status:** Accepted
- **Date:** 2026-10-01
- **Milestone / chapter:** M2 · S4 (Vol. 2 ch. 2, 3.2, 8.1; Vol. 1 ch. 13)

## Context
S4 puts creatures in the world and lets the player pick one, before creatures have moves (S6) or AI (S7). Several
rules meet here:
- the server is the only truth: a selection is a player action, so it is a validated, rate-limited Server RPC (ADR-003);
- one focus service (ADR-008) already has a `Target` channel reserved for creatures;
- targeting works without a mouse cursor on gamepad and touch (CLAUDE.md, ADR-002);
- `UPTHostility::CanTarget` is the one rule for who can be chosen (`combate.md` §8);
- the user's condition (2026-10-01): **selecting never provokes a wild creature.**

## Decision
**Selection**
- **The server owns it:** `UPTTargetSelectionComponent` on `APTPlayerController` holds `Selected`. It replicates, and
  a controller only replicates to its own connection, so only the owner ever receives it.
- **The request:** `Net.Action.SelectTarget` → `APTPlayerController::ServerSelectTarget(AActor*)`. The rate limit comes
  first. `PTTargeting::CheckSelect` then requires the target to exist, be alive, be within `TargetSelectRange` of the
  trainer's body, and pass `CanTarget`. A refusal is `Reject`ed with the reason. Null clears the selection.
- **How it's kept:** the server rechecks every `TargetCheckInterval`. It clears the selection when the target faints,
  disappears or goes past `TargetSelectRange × TargetKeepRangeFactor` (hysteresis).
- **How it changes:**

  | Input | What happens |
  |---|---|
  | Mouse | RPG style (updated 2026-10-02, the user): **hovering a hostile creature shows the sword cursor and a warm rim** on it; **LMB selects exactly that creature**, and the partner's moves go to it. LMB on the ground still walks. Hovering never selects or provokes. |
  | `IA_SwitchTarget` (right-stick flick, the "Switch" button) | **A combat button: it cycles creatures only** (the focus `Target` channel) and selects. Decided 2026-10-02 (the user, option A). **Gamepad and touch only** since the same day: keyboard+mouse has no Tab (the mouse picks), a `NOT_APPLICABLE` entry in `m1_create_input_assets.py`. |
  | Gamepad and touch | With nothing valid selected, the focus target (the nearest valid one in front) is selected by itself. |

- **Signs, chests and NPCs are never cycled with Tab** (decided 2026-10-02). The focus `Interact` channel picks what is in
  front of the trainer (or under the cursor), and `IA_Interact` (E or A) uses it. To choose between two interactables,
  the player faces the one they want. The battery's step 1.7 does the same: it nudges the bot toward the sign or the chest.
  `Creature_SelectTest` moved to (-1000, 1400), away from them.
- **Marking:** a ring on the ground, `APTSelectionRing` / `BP_SelectionRing` with `M_PT_SelectionRing`. It is local,
  never replicated, and sized to the target's capsule. The book asks for a ring, not a post-process outline, which costs
  an extra pass on mobile.
- **Selecting never provokes.** This includes the automatic selection on gamepad and touch. A selected wild creature
  only turns toward its selector for `FaceSeconds`, through the AI focus and the movement component (rule 2). That turn
  is **cosmetic**: no `State.InCombat`, no aggro, no threat. In S7, **only an attack provokes**.

**The wild creature's faint and respawn**
- When a wild creature reaches 0 HP, `APTGameMode::HandleDefeated` adds `State.Dead` (the faint), replicated to
  everyone. Clients play Faint → FaintLoop, and the glow that follows HP dims to `FaintVitality`. The body is destroyed
  after `FaintDespawnDelay`.
- A partner's faint is the party's job (S5).
- `APTSpawnZone` (server) listens to `OnDefeated` for its own creatures and spawns a replacement after the table's
  `RespawnDelay`. It fills each entry's `MinAlive` first, then rolls by weight up to `MaxAlive`, with a logged seed.
- `UPTSpawnTable` follows the book's format (Vol. 2 ch. 8.1). S7 adds the wake-up distance, the leash and the variant
  chances.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Selection kept only on the client, checked when a move is used | The server could never refuse an illegal choice early, and the ring would show targets the server rejects. A selection is a player action (ADR-003). |
| Selection on the PlayerState | It would replicate to everyone; it is private (only the owner needs it). |
| Selecting a creature puts it in combat (aggro on select) | Rejected by the user: the automatic selection on gamepad would pull creatures without any action. Only attacks provoke (S7). |
| Hover selects with the mouse | Every mouse pass would send RPCs and change the target by accident; a click is the intent. |
| A post-process outline for the selection | Costs an extra pass on mobile (Vol. 2 ch. 2). |
| Respawn handled by each creature | The zone knows its table and its counts; a creature shouldn't know where it came from (S7 adds sleeping zones). |

## Consequences
- **Positive:** S6 has a server-side target to cast moves at. The AI stage reuses the same table, zone, faint path and
  `CanTarget`. Gamepad and touch need no cursor.
- **Negative / costs:**
  - The ring and the turn are visual only, so a player may expect a reaction that doesn't come (by design until S7).
  - Mouse selection hits the capsule. The local placeholders have no physics asset, so a wing doesn't select.
- **Follow-ups:**
  - S5: the partner's faint.
  - S6: moves use `Selected`.
  - S7: provocation on attack, zones that sleep, the leash.
  - An explicit "clear target" input waits for the options and controls chapter.

## Update (2026-10-02): mouse targeting, RPG style
- **Hover:** `UPTFocusComponent` sets `EMouseCursor::Crosshairs` over a hovered `Target` candidate (only hostile ones
  are candidates: `CanTarget`), and `Hand` over a usable thing. `DefaultEngine.ini` maps Crosshairs to the sword
  (`Content/Slate/Cursors/PT_Sword.png` and `@2x`, a hardware cursor).
- **The rim:** the hovered creature gets `Highlight` = 1 on Custom Primitive Data index 1 of `M_PT_Creature` (a warm
  Fresnel rim; cyan stays for usable things, `arte.md` §6). Only while hovered: the ring marks the selection.
- **Tab leaves keyboard+mouse.** Cycling stays on gamepad (right stick) and touch (the Switch button): nearest first,
  then the next one in the list.

## Update (2026-10-03): RMB attacks, and the cursor really hits creatures
- **RMB (or E) on a hostile creature under the cursor** selects it and, when a partner is out, commands Skill 1 at it
  (`APTPlayerController::HandleInteract`; the two reliable RPCs keep their order). On a sign, chest or NPC it still
  interacts. LMB still selects only.
- **A defect found by the new test `PT.Gameplay.Targeting.CursorHitsCreature`:** the cursor trace (ECC_Visibility) went
  through creature capsules, because the Pawn profile ignores Visibility. Only a mesh with a physics asset (the local
  placeholders) could be hit, so hover and clicks on a creature were unreliable. Creature capsules now block
  Visibility (`APTCreatureCharacter` constructor).
- Gamepad and touch are unchanged: the nearest valid creature in front is selected by itself, the right-stick flick or
  the Switch button cycles. The ring marks the selection on every device.

## Update (2026-10-03, later): picking a hostile creature provokes it, and the fight follows the trainer's side
The user's decision (a priority defect): selecting a hostile creature to attack must start the fight at once.
- **An explicit pick provokes:** a click, RMB or the switch-target control sends `ServerSelectTarget(Target, bProvoke
  = true)`; after the usual checks the server calls `APTWildAIController::Provoke`. The **automatic** selection of
  gamepad and touch (the nearest creature ahead) sends `false` and still never provokes: otherwise walking past a
  creature with a gamepad would start a fight. The rule "selecting never provokes" of the first decision is gone for
  explicit picks.
- **The fight is with a side, not one body:** the brain keeps the trainer (controller) behind the attack or the pick
  (`Aggressor`). `PTWild::PickSideTarget`: the partner while it may be chosen, else the trainer; a fainted partner still
  out covers its trainer until it goes back (wait); nobody left = the fight is over.
- **Retarget:** when the target faints, is recalled or disappears, `TickFight` asks again instead of ending the fight;
  when the trainer dies it drops target, provoker and aggressor, stops and goes home (Return heals it).
- Unchanged: `UPTHostility::CanTarget`, the height rule, the leash, selection range, server authority.
- Guards: `PT.Gameplay.Wild.SideTarget`, battery step 2.6 (a Passive creature picked on purpose hits the partner, not
  the covered trainer; the Leader chases the uncovered trainer).

## Update (2026-10-05): facing in a fight, and a selection that lets go
- **Facing:** `APTCreatureCharacter::SetCombatFacing(Target)` (server): a creature with a combat target keeps facing
  it while it chases and attacks, wild or partner (the wild brain sets it in `TickFight`; the partner's follow sets it
  to its trainer's selected target). It is dropped when the target faints or disappears, when the fight ends or when
  the creature goes home. AI focus + the movement component's rotation; clients get the normal replicated rotation.
  The old 3 s `FaceToward` look stays for a plain selection and never overrides a fight.
- **A selection is kept only while** the target is alive, hostile, within `TargetSelectRange` × `TargetKeepRangeFactor`
  **(now 1500 × 1.15 = 17.25 m, about one screen; it was 30 m)** and relevant to the selecting client
  (`PTTargeting::ShouldKeepSelection`). The wild brain also clears every player's selection of a creature that gives
  up and goes home (leash). The owning client watches its selection locally too: a target destroyed by relevancy gets
  no OnRep, so the ring would have stayed.
- Guards: `PT.Gameplay.Targeting.KeepSelection`, battery 2.5 and 2.6 (the attacker's angle to its target after a hit,
  under `FacingMaxAngle`; the selection dropped after the leash, then selected again).
