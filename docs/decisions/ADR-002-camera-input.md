# ADR-002: Top-down camera and input architecture

- **Status:** Accepted
- **Date:** 2026-09-29
- **Milestone / chapter:** M1 · Vol. 1 ch. 9

## Context
Tamer Online is played from a fixed top-down view (Diablo 4 style) on PC (keyboard/mouse, gamepad) and later
Android (touch). The camera must be readable, cheap, never rotate freely, and never show a wall instead of the
player. Input must work the same on three device families and swap by itself when the player picks up another
device. Everything has to hold up with a dedicated server and 150 ms of latency, so nothing here may add
network traffic.

## Decision
**Camera (on `APTTrainerCharacter`).**
- A `USpringArmComponent` with **absolute rotation**: pitch -52°, yaw 0°, length 1600, FOV 50, no collision test,
  and camera lag at speed 8. All values are `EditDefaultsOnly` and applied in `PostInitializeComponents`, so the
  `BP_Trainer` shell can override them.
- Movement is relative to the **arm's yaw**, not the controller's rotation (`PTCameraMath::MoveDirectionFromYaw`).
  The character turns toward its movement (`bOrientRotationToMovement`, `bUseControllerRotationYaw = false`).
- Zoom moves a target length, clamped to 1300–1900. A timer (60 Hz, running only while the arm is moving) eases
  `TargetArmLength` toward it. There is no Tick.
- The arm, camera and occlusion component are active only on the **locally controlled** trainer. They are off on
  the server and on other clients' copies (`NotifyControllerChanged`).

**Occlusion fade.**
- `IPTFadeable` (PTCore) is the contract. `UPTFadeableComponent` (PTGameplay) implements it on props: on first use
  it creates dynamic material instances and animates the scalar `FadeAmount` to `MaxFade` (0.8) and back with a short
  timer.
- `UPTOcclusionFadeComponent` on the local trainer runs every **0.1 s** (timer). It does a sphere sweep
  (`SweepMultiByObjectType`, WorldStatic + WorldDynamic) from the camera to the trainer and diffs the result against
  the previous set. The sweep uses object types, so it reports every hit on the way, not only the first one that blocks.
- The material `M_PT_Fadeable` is Masked with `DitherTemporalAA(1 - FadeAmount)` into Opacity Mask.
- All of this is local and cosmetic: no replication, no server work.

**Input (Enhanced Input).**
- `UPTInputConfig` (data asset) lists every action plus one mapping context per device: `IMC_KBM`, `IMC_Gamepad`,
  `IMC_Touch`. Key bindings live only in the IMC assets, which are created by
  `Tools/unreal/m1_create_input_assets.py`.
- **Exactly one context is active at a time.** `APTPlayerController` listens to
  `UCommonInputSubsystem::OnInputMethodChangedNative` and swaps contexts. CommonInput already detects the last device
  used and has anti-thrashing built in.
- The controller binds the actions. Move and Zoom are forwarded to the trainer. `IA_SelectTarget` drives click-to-move
  and selection (Stage 1b, below). Every other action only logs to `LogPTGameplay` until its system exists. From Stage 2 on, actions that change the game become validated Server RPCs
  sent from the controller.
- **Touch feeds the same actions.** `UPTVirtualJoystick`, `UPTTouchActionButton` and the pinch gesture in
  `UPTTouchControlsWidget` call `UEnhancedInputLocalPlayerSubsystem::InjectInputForAction`. The pawn can't tell touch
  from a stick. Injection doesn't need a key mapping (`EnhancedPlayerInput.cpp`), so `IMC_Touch` is empty for now.
- The touch HUD is created by the controller from a soft class and shows itself only while the input type is Touch.
  `pt.Input.ForceTouch 1` locks the touch mode for testing on PC.
- The game viewport client is `CommonGameViewportClient` (`DefaultEngine.ini`). CommonUI's input routing
  needs it; without it `LogUIActionRouter` reports an error once per world.
- `APTPlayerController` keeps tick **on**, an exception to the tick-off rule. The engine processes Enhanced Input and
  retries `ClientRestart` from `PlayerTick`. With tick off, no action fires and a client can stay in Spectating.
  `PT.Gameplay.Framework.PlayerControllerTicks` guards this.
- **`IA_SwitchTarget` was added** (Axis2D; right stick with dead zone 0.7 plus the Pressed trigger). Ch. 9 maps
  "right stick flick = switch target" but defines no action for it, and a flick is a different gesture from
  LMB-select.

**Mouse cursor and click-to-move (Stage 1b, Diablo 4 PC style).**
- **Cursor.** `APTPlayerController` shows the cursor only in MouseAndKeyboard mode (`ApplyCursorFor`, driven by the same
  CommonInput input-method event that swaps contexts). It is hidden for Gamepad and Touch. CommonUI's analog cursor also
  hides the platform cursor on gamepad. In `DefaultInput.ini` the viewport captures the mouse **only while a button is held**
  (`CaptureDuringMouseDown`), with `bCaptureMouseOnLaunch=False` and `DoNotLock`, so a click never hides or grabs the cursor
  and a hold that leaves the window still gets its release. Before this, `CapturePermanently_IncludingInitialMouseDown`
  hid and captured the cursor on the first click.
- **Pointer action.** `IA_SelectTarget` (LMB in `IMC_KBM`) is the pointer. `UPTClickToMoveComponent` on the controller traces
  under the cursor (Visibility), and `PTClickMoveMath::DecidePointerIntent` decides:
  - an `IPTSelectable` actor (PTCore; creatures now, NPCs and interactables later) is **selected**. For now that only logs.
    It works even with click-to-move off, and a hold that starts on a target never moves.
  - any other hit is a **move** if click-to-move is on.
- **Move.** The clicked point is projected onto the navmesh and the path is found **on the client**
  (`FindPathToLocationSynchronously`; partial paths walk to the nearest reachable point). A placeholder `BP_ClickMarker`
  (`APTClickMarker`, local only) marks the goal. Holding LMB re-reads the cursor and repaths at most every 0.1 s, and only
  when the destination moved 50 cm or more. Dragging over a creature keeps walking. On release the trainer finishes the
  walk to the last point.
- **Steering is plain movement input.** Every frame, `APTPlayerController::PlayerTick` (after input, before the pawn's CMC
  tick) calls `UpdateMove`, which calls `AddMovementInput` toward the next waypoint. The move stops at the goal (15 cm), at
  the end of a partial path, or after 1 s without progress.
- **WASD, stick and virtual joystick always win.** Any non-zero `IA_Move` cancels click-to-move, and a held LMB stays
  inactive until it is pressed again. A switch to gamepad or touch, or a pawn change, also cancels it.
- **The goal can be a location or an actor** (`FPTMoveGoal`, `MoveToActor(Target, Range)`: repaths as the target moves and
  stops within range). The actor case is unused for now. It is the base for "walk into range, then attack".
- **Setting.** `bClickToMoveEnabled` is `Config` (`DefaultGame.ini [/Script/PTGameplay.PTClickToMoveComponent]`), and
  `SetClickToMoveEnabled()` is ready for the options menu. `pt.Input.ClickToMove -1/0/1` overrides it for testing.
- **Networking.** This is client-side path following that only produces movement input. To CharacterMovement a click-move
  is the same as holding WASD in that direction: the acceleration goes into the saved moves, the server replays it with
  its own collision, `MaxWalkSpeed` and `MaxAcceleration`, and it corrects the client if they disagree
  (`bServerAcceptClientAuthoritativePosition` stays false). No RPC is added. The server stays the authority on position.
  A cheating client could ignore the navmesh, but it can already do that with WASD.
  - Clients need the navmesh: `bAllowClientSideNavigation=True` (`DefaultEngine.ini`), which makes clients load the saved
    `RecastNavMesh` (`bNetLoadOnClient`).

**Input audit and focus (C13, 2026-09-30).**
- Every action is bound on keyboard+mouse, gamepad and touch, or has a written reason in
  `UPTInputConfig::DeviceExceptions`. `PT.UI.Input.DeviceCoverage` enforces it. The table is `docs/gdd/controles.md`.
- R1 is `IA_Emote` (tap: quick emote; hold: the emote wheel later). `IA_Skill6` → RT, `IA_QuickItem` → D-pad Left,
  `IA_SwitchTarget` gets Tab, the emote key is T. The party wheel keys are reserved (C, D-pad Right).
  `IA_PartyPrev`/`Next` are retired.
- Touch: `UPTTouchControlsWidget` builds the joystick and the action buttons from data (the committed touch widgets
  were empty). `IMC_Touch` stays empty.
- `IA_Interact` and `IA_SwitchTarget` stop being placeholders; they go through the focus service (ADR-008). LMB on an
  interactable is a third pointer intent, **Interact** (walk into range, then use it), and wins over Select.
- The hover cursor follow-up is done for interactables (a hand cursor); creatures get it with the `Target` channel (M2).

## Alternatives considered
| Alternative | Why not |
|---|---|
| Camera rotation from the controller (`bUsePawnControlRotation`) | Allows free rotation by accident and puts movement direction in controller state; a fixed absolute arm is simpler and deterministic. |
| Tick for zoom and fade | Tick is off by default (CLAUDE.md); a timer that runs only while something is changing costs nothing at rest. |
| Line trace per frame on the Visibility channel | Stops at the first blocking hit, so only one of two stacked walls would fade; per frame is also more work than 10 Hz needs. |
| All three IMCs always active | Works, but shows the wrong prompts later and makes rebinding conflicts harder; one context per device matches CommonUI's model. |
| Engine `DefaultVirtualJoysticks` touch interface | A Slate touch interface outside UMG/CommonUI: no safe-zone layout control, no styling, a different input path. |
| Click-to-move with `SimpleMoveToLocation` / `UPathFollowingComponent` (TopDown template) | With `bUseAccelerationForPaths = false` (the default, `NavigationTypes.h`) path following calls `RequestDirectMove`, which sets `RequestedVelocity`. That value is not in the saved moves, so the server simulates zero input and corrects the client, which rubber-bands. Setting the flag to true would work, but it brings an AI component with its own tick and state machine to a player controller for what is about 60 lines of steering. |
| Server-side pathing (Server RPC with the destination; the server moves the pawn) | The owning client waits a full round trip (about 150 ms) before it moves, and the server-driven movement fights the client's own prediction. It also adds an RPC to validate and rate-limit. |
| Steer straight at the cursor, no path | Walks into walls and props. Diablo walks around them. (Holding LMB still repaths toward the cursor.) |

## Consequences
- **Positive:** Input is data (IMCs and one config asset). Touch, stick and keys share one code path. The camera and
  fade are local only and add zero network cost. Every camera number can be changed in the Blueprint shell.
- **Negative / costs:** Fadeable props need the fade material parameter and a component. **Known limitation:**
  `DitherTemporalAA` relies on temporal AA to blend the dither. On the PC Low preset (FXAA) and on mobile (MSAA) the
  fade shows a visible dot pattern.
- **Follow-ups:**
  - M7 (modular kit) or M10 (Android): add a cheaper fade variant for Low/mobile. Options are a translucent material
    swap while fading, or a coarser stable screen-door pattern, chosen by a static switch or by quality level.
  - When combat UI arrives: button prompts per device (CommonUI input data), touch skill buttons with icons and
    cooldowns.
  - Stage 2: placeholder actions become validated Server RPCs.
- **Click-to-move consequences (Stage 1b):**
  - Clients hold the navmesh in memory. It is tiny for L_Dev; measure it for Android at M10 and with world streaming.
  - The pointer trace uses Visibility plus a navmesh projection, so a click on a (faded) prop walks to the nearest
    reachable point near it. A dedicated pointer trace channel can come later if that feels wrong.
  - CommonUI activatable HUD layers must keep this input config: `CaptureDuringMouseDown`, cursor not hidden during
    capture. Otherwise CommonUI would hide or capture the cursor again.
- **Click-to-move follow-ups:**
  - **LMB on a hostile target: walk into range, then attack** (Diablo 4). Use `MoveToActor(Target, MoveRange)`, and on
    arrival fire the move through its validated Server RPC. Selection itself becomes a Server RPC as well (distance, line
    of sight, `UPTHostility::CanDamage`).
  - **Tap-to-move on touch is out of scope for now.** Touch keeps the virtual joystick. Revisit at M10 (Android); the same
    component can take a touch trace (`GetHitResultUnderFinger`).
  - **Known issue: the click marker is barely visible.** `BP_ClickMarker` is a flat, 2 cm, grey engine cylinder
    on the floor, so it disappears into the ground at the top-down camera distance. Follow-up for the VFX chapter: a proper
    animated destination marker (Niagara), swapped in by data through `MarkerClass`.
  - A hover cursor or outline over selectable targets. A force-move modifier (e.g. Shift) that walks even over a target.
