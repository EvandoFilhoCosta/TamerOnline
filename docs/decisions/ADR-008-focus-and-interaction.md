# ADR-008: One focus service and universal interaction

- **Status:** Accepted
- **Date:** 2026-09-30
- **Milestone / chapter:** M1 · Vol. 1 ch. 13 (C13)

## Context
Vol. 1 ch. 13 wants one way to use the world: NPCs, depot counters, chests, doors, house furniture and (Vol. 2) a
fainted creature's body. The client picks what is in focus on a light timer (0.2 s, no tick), shows a prompt per device,
and the server rechecks distance, line of sight and the trainer's state.

The CLAUDE.md input rule adds: targeting and interaction must work **without a mouse cursor** (nearest valid target in
front on gamepad and touch; the cursor is a PC extra). Creature selection (`IA_SelectTarget` / `IA_SwitchTarget`, M2)
has the same shape, so building a separate targeting system for it would mean two of everything.

Rules that apply: the server is the only truth (every action is a validated, rate-limited Server RPC, ADR-003); tick
off; logic in C++, look in UMG; player-facing text is `FText`; design numbers live in data.

## Decision
**One focus service, with channels.** `UPTFocusComponent` on `APTPlayerController`, local controller only:
- a timer (`FocusInterval`, 0.2 s), no tick; nothing replicated;
- channels `Interact` (now) and `Target` (creatures, M2); each has its own current focus and `OnFocusChanged`;
- candidates implement `IPTFocusCandidate` and register with `UPTFocusSubsystem` (a world registry) on `BeginPlay`,
  so there are no overlap queries;
- **mouse:** a hovered candidate in range and in sight wins; hovering one out of range shows a hand cursor, and a click
  walks into range, then uses it (click-to-move `MoveToActor` + `OnActorGoalReached`);
- **no cursor (gamepad, touch) or nothing hovered:** the nearest valid candidate in front (range, front cone or a
  small radius, a distance × angle score, line of sight on the best few), kept until another one is clearly better
  (`SwitchMargin`) so it never flickers;
- `IA_SwitchTarget` cycles through the valid candidates and keeps the pick while it stays valid;
- the rules are pure (`PTFocusMath`) and unit-tested; the numbers are in `UPTInteractionSettings`.

**One interaction contract.**
- `UPTInteractableComponent` (a scene component: its location is the interaction point) with `InteractionType`
  (`Interaction.*` tag), `PromptText`, `Range`, `bRequiresLineOfSight`, `bEnabled`.
- The owner implements `IPTInteractionHandler`: `ServerInteract` returns `Done` / `AlreadyUsed` / `NotAvailable`;
  the client side hides the prompt per player, reacts locally and supplies the result text. One actor can have
  several interactables.
- The component doesn't replicate: a component of a map-placed actor, or a default subobject of a replicated actor,
  is stably named, so the RPC can refer to it.

**Server path (ADR-003).** `Net.Action.Interact` → `APTPlayerController::ServerInteract(component)`:
rate limit → the pure `PTInteraction::CheckRequest` over facts the server gathers itself:
- target gone, no body, dead: honest drops;
- no handler, disabled, farther than Range + `ServerRangeTolerance` (75 cm): **Invalid**;
- line of sight blocked: a Log line, dropped (not Invalid).

Then the handler runs, and `ClientInteractionResult` returns only the outcome enum; the client picks the text from a
String Table.

**The prompt.** `UPTInteractionWidget` (PTUI), event driven: `[E] Read` / `[D-pad Down] Read` / `Tap: Read`. The key
comes from the active mapping context. On touch the prompt is the button (it injects `IA_Interact`). A placeholder
layout is built in code; a WBP can replace it.

**The input audit** ships with it: every action is bound on every device or has a written reason, enforced by
`PT.UI.Input.DeviceCoverage` (`controles.md`).

## Alternatives considered
| Alternative | Why not |
|---|---|
| Separate systems for interaction focus and creature targeting | Two scoring rules, two cursor behaviors and two sets of bugs for the same question: "what does the player mean?". |
| Overlap sphere around the trainer every update | A physics query per update per player, plus filtering; a registry of the few candidates is cheaper and exact. |
| Pick focus every frame (tick) | 0.2 s is what the chapter asks for and is invisible to the player; tick is off by rule. |
| Focus only by what the camera looks at, or by the cursor | Top-down camera with no aim; gamepad and touch have no cursor. |
| Interaction as a GAS ability | Adds activation, cost and tag plumbing to a request/answer that needs none of it. Abilities stay for combat. |
| Each interactable replicates its state to everyone | Per-player state (a chest opened by one player) can't be shared state; the answer goes to one client. |
| `WithValidation` for the range check | Disconnects the player (ADR-003). Out of range is counted as Invalid instead. |
| Line of sight blocked counts as Invalid | A client 150 ms behind can honestly see around a corner the server doesn't; it would feed the future kick logic with honest players. |
| The prompt positioned over the target in the world | Needs a per-frame projection (tick) for a placeholder; a fixed HUD spot is enough until the HUD chapter. |

## Consequences
- **Positive:**
  - M2 creature targeting plugs into the `Target` channel: register creatures as candidates and bind `IA_SelectTarget`.
  - Every new usable thing is a component plus a handler; the RPC, checks, prompt and focus come for free.
  - The "modified client" case (a chest across the map) is Invalid and logged; `PTTestInteractFarthest` tests it.
- **Negative / costs:**
  - The placeholder prompt sits at a fixed spot, not over the target.
  - The engine's default button is light gray: the placeholder prompt needed a dark background to be readable (found
    in PIE, where it looked like the prompt never showed).
  - Per-player chest state is in memory until M5.
- **Follow-ups:**
  - M2: the `Target` channel for creatures, the trainer targeting rule (`combate.md` §8), selection as a Server RPC.
  - M3/M4: chest rewards and chest types as data (`interacao.md` §6).
  - M5: the per-character interaction record with stable ids; the website quest tracker reads it (`interacao.md` §7).
  - Vol. 2: the fainted body's Loot and Capture interactions. Vol. 3: NPC dialogue and chat keywords.
  - HUD chapter: prompt over the target, button icons per platform.
