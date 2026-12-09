# M1 checkpoint (Vol. 1 ch. 14)

The acceptance test of the foundation: the script (§1), the performance capture (§2), the "12 classic errors" audit
(§3) and the results (§4). The summary of the whole milestone is `docs/m1-resumo.md`.

---

## 1. Acceptance script (PIE)

**Automated (2026-10-01):** the acceptance battery (`Tools/test/Run-Acceptance.ps1`, ADR-009) runs this script with a
dedicated server and 3 bots, twice. It covers what code can check; the manual pass below stays for what a person must
see and feel (camera, prompts, each device).

**Setup** (`docs/gdd/rede.md` §1):
- 3 players, *Play As Client* (dedicated server), *Run Under One Process* on.
- Network emulation *Everyone*, Custom: 38/38 ms and 1% loss in each direction (≈150 ms RTT; check `stat net` → Ping).
- `p.NetShowCorrections 1` on every client.
- `Config/UserGame.ini` with `DevStaffRole=GOD` (no indentation).

**Devices:** run each block with **keyboard+mouse** and a **gamepad**. Blocks 2, 3, 4 and 7 also run in the **touch
preview** (`pt.Input.ForceTouch 1`); take one look in the Android ES3.1 Mobile Preview. Always watch the *other*
windows, not only the one you're driving.

### 1.1 M/F pick
- [ ] Client 1 picks M, client 2 picks F, client 3 picks M. All three windows show the right body on everyone.
- [ ] Client 3 walks out of relevance and comes back: the body is still right on the other two.
- [ ] A second pick (`Net.Action.SelectBody`) is refused: `Invalid` in the server log.

### 1.2 Movement
- [ ] WASD: smooth on the other screens, and no correction is drawn while walking.
- [ ] Click-to-move: a click shows the marker and walks there; holding LMB steers. `pt.Input.ClickToMove 0` turns it
  off and `1` turns it back on.
- [ ] Gamepad left stick: same as WASD. Picking up the stick cancels a click-to-move.
- [ ] Touch: the virtual joystick walks and the others see it smoothly.
- [ ] `PTBuff MoveSpeed 2 5`: at most one correction when it starts and ends.

### 1.3 Camera
- [ ] Mouse wheel and pinch: the zoom stops at 1300 and 1900, and nothing jumps at the limits.
- [ ] Gamepad: the distance stays fixed. That is correct: zoom is N/A on gamepad (`controles.md`).
- [ ] Walking behind a `FadeableProp_*` fades it, and it comes back after. Only your own camera reacts.

### 1.4 Emote
- [ ] T, R1 and the touch button play the emote in place on all 3 screens (no lunge).
- [ ] Mashing it gives 2 plays, then throttled `RPC rejected … Net.Action.Emote` lines in the server log. No kick.
- [ ] Move input cancels it. While dead it is refused.

### 1.5 Appearance
- [ ] `PTDye Body 40` and `PTDye Skin 3` show on all 3 screens.
- [ ] `PTWear 4` puts the Suit over 3 slots; `PTUnwear 4` takes it off.
- [ ] `PTSetBody 2` changes the body and keeps the dye.
- [ ] `PTLook Transform <id>` applies the look; death ends it.

### 1.6 World damage, death, respawn
- [ ] `PTDamageSelf 30 Fire`: the bar and the number show on every screen, never "Miss".
- [ ] `PTDamageSelf 500 Normal` (500 is `DebugMaxPower`; more is rejected as Invalid): the death pose on all 3; move, emote and E are ignored.
- [ ] 3 s later a new body appears with full HP/MP, the same look and no InCombat, the same on all 3 screens.
- [ ] `PTHeal` refills (and is refused while dead).

### 1.7 Sign and chest
- [ ] Near `Sign_Dev` the prompt shows for the device: `[E] Read` / `[D-pad Down] Read` / `Tap: Read`. Walking away
  hides it.
- [ ] Reading the sign shows its text.
- [ ] Tab, a right-stick flick and the touch Switch button cycle the focus between the sign and the chest.
- [ ] `Chest_Dev` opens once for client 1; a second try is refused. Client 3 can still open it once.
- [ ] LMB on `Chest_Far` walks there and opens it.
- [ ] `PTTestInteractFarthest` is refused and logged as `Invalid` (out of range).

### 1.8 Staff gate and rate limits
- [ ] With `DevStaffRole=None` (edit `UserGame.ini`, then restart PIE), every `PT*` debug command is rejected as
  `Invalid` "no staff permission".
- [ ] Back to `GOD`: mashing `PTHeal` / `PTDye` is throttled (3, then 1 per second).
- [ ] Mashing E is throttled, and the `invalid` counter stays at 0.

### 1.9 Logs
- [ ] The server log has no `LogPT*` warnings or errors, except the expected rejections above.

---

## 2. Performance capture (Unreal Insights)

**Automated (2026-10-01):** the acceptance battery's Perf stage runs this capture and writes the §4.2 table to
`<run>\perf-run\perf\perf.md`, with the CSVs and the Insights traces (`docs/pipeline/acceptance-battery.md`). The
manual recipe below stays for digging into a trace by hand.

Two captures:
- **Capture 1 (PIE)** measures the network under the checkpoint conditions.
- **Capture 2 (standalone)** measures frame time. PIE is useless for frame time: the editor, the server and three
  clients share one process.

Checked in the 5.8 source:
- `Trace.Start` is deprecated (`TraceAuxiliary.cpp`); use `Trace.Send` or `Trace.File`.
- `-NetTrace=<n>` and `NetTrace.SetTraceVerbosity <n>` enable the net channel's data.
- The CSV profiler writes `FrameTime`, `GameThreadTime`, `RenderThreadTime`, `GPUTime`, `RHI/DrawCalls`,
  `RHI/PrimitivesDrawn` and `PhysicalUsedMB`.

### 2.1 Capture 1: PIE, network (editor open)
1. Start `C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealInsights.exe`. It also starts the trace server.
2. Start PIE with the §1 setup.
3. In the **editor's** console (one process holds the server and all 3 clients), run:
   ```
   NetTrace.SetTraceVerbosity 1
   Trace.Send 127.0.0.1 default,net,counters,stats
   Trace.Bookmark C14_start
   ```
   The alternative is the status bar: *Trace* → *Channels* → enable *Net*, then *Start Trace*.
4. Play for 60 s: all 3 clients walking, one emote each, one sign read.
5. Stop:
   ```
   Trace.Bookmark C14_end
   Trace.Stop
   ```
6. In Insights, open the session and go to **Networking Insights**.
   - Pick the **server** game instance, then each of the 3 connections, direction **Outgoing**.
   - Select the range between the two bookmarks. *Net Stats* shows the total bytes.
   - bytes ÷ seconds = **downstream B/s for that client**.
   - Repeat with **Incoming** (upstream per client).
   - Write down the 3 biggest objects or properties by size.
7. Cross-check: `stat net` on each client (*In Rate*, *Out Rate*, *Ping*, *Packet loss*).

### 2.2 Capture 2: standalone, frame (editor CLOSED)
This is uncooked `-game`; a packaged build is measured in M10/M11. Start Unreal Insights first, then in PowerShell:
```
$UE="C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"; $P="C:\games\TamerOnline\TamerOnline.uproject"
# 1. the dedicated server
& $UE $P /Game/TamerOnline/Maps/L_Dev -server -log -port=7777 -trace=default,net,counters,stats -NetTrace=1 -tracehost=127.0.0.1
# 2. the measured client
& $UE $P 127.0.0.1:7777 -game -windowed -ResX=1920 -ResY=1080 -log -trace=default,counters,stats,memory -statnamedevents -tracehost=127.0.0.1 -ExecCmds="r.VSync 0"
# 3. clients 2 and 3 (run this line twice)
& $UE $P 127.0.0.1:7777 -game -windowed -ResX=960 -ResY=540 -log
```
The staff role comes from `UserGame.ini` as in PIE, so the server can also take `-PTDevStaffRole=GOD`.

In the measured client's console (`~`), with the other two in view, walking around the props:
1. `scalability 0` (PC Low), then `CsvProfile Start`, walk for 60 s, `CsvProfile Stop`.
2. `scalability 3` (Epic), then the same 60 s CSV.
3. `memreport -full` once.
4. `stat unit` and `stat rhi` on screen, as a sanity check.

The files land in `Saved/Profiling/CSV/*.csv` and `Saved/Profiling/MemReports/`, both git-ignored.
- `memory` is a launch-only channel. If its overhead shows in the frames, run again without it and use the CSV memory.
- To close the processes: `exit` in each client, and Ctrl+C in the server's window.

### 2.3 What to read
Send the CSV and memreport paths, or read these yourself:

| Number | Where |
|---|---|
| Frame time avg / p95 (ms) | CSV `FrameTime` (Insights: the Frames track; select the range, then Timers → `FEngineLoop::Tick`) |
| Game thread avg / p95 | CSV `GameThreadTime` (Insights: GameThread track) |
| Render thread avg / p95 | CSV `RenderThreadTime` |
| GPU avg / p95 | CSV `GPUTime` |
| Draw calls avg / max; triangles | CSV `RHI/DrawCalls`, `RHI/PrimitivesDrawn` (`stat rhi`) |
| Memory | CSV `PhysicalUsedMB` peak; memreport *Process Physical Memory* and the texture pool |
| Network per client (B/s) | Capture 1 (under lag); Capture 2's server trace (no lag) |
| Hardware | CPU, GPU, RAM. The budget's PC Low reference is a GTX 1050 Ti class GPU. |

---

## 3. Audit: the 12 classic errors (Vol. 1 ch. 14.2)

The audit is read-only over all of `Source/` (156 files) on 2026-09-30. The fixes are in commit
`M1: C14 audit fixes (classic errors)`.

| # | Symptom → cause | Result |
|---|---|---|
| 1 | Random crash → UObject pointer without `UPROPERTY` | **OK.** Every `TObjectPtr` member has a `UPROPERTY`. Non-owning pointers are `TWeakObjectPtr` (`PTFocusComponent.h:84`, `PTPlayerController.h:244`, `PTOcclusionFadeComponent.h:44`, the event structs in `PTGameplayEventSubsystem.h`). The raw pointers live only in stack structs (`PTHostility.h:23`, `PTCombatResolution.h:14`, `PTFocusComponent.h:65`). Timers use `(this, &Fn)`; async loads capture `TWeakObjectPtr`. |
| 2 | Header changed, editor acts odd → Live Coding | **OK (process).** CLAUDE.md rule: every C++ change was a full command-line build with the editor closed. |
| 3 | Replicated variable doesn't arrive → not in `GetLifetimeReplicatedProps` | **OK.** Every replicated property is registered and `Super` is called (`PTVitalSet.cpp:10`, `PTCombatSet.cpp:8`, `PTMovementSet.cpp:8`, `PTPlayerState.cpp:60`, `PTAppearanceComponent.cpp:27`, `PTEmoteComponent.cpp:25`). The replicating components set `SetIsReplicatedByDefault`. Net frequency is 30 for players (`PTTrainerCharacter.cpp:39`) and 10 for creatures (`PTCreatureCharacter.cpp:21`). |
| 4 | Server RPC doesn't fire → called from an actor the client doesn't own | **OK.** All 11 Server RPCs are on `APTPlayerController` (`PTPlayerController.h:167-211`), `Server, Reliable`, never `WithValidation`, and each starts with `CheckRateLimit` (`PTPlayerController.cpp`, the first line of every `_Implementation`). |
| 5 | Changed a C++ default and the BP_ didn't change → the Blueprint saved the old value | **OK.** New report test `PT.Editor.Content.BlueprintOverrides`: 10 shells checked, 9 overrides, all asset/class wiring (input config, widget classes, death montage, base stats, touch buttons). No design number is shadowed. |
| 6 | GAS works on the server, not on the client → `InitAbilityActorInfo` missing on the client | **OK.** The trainer inits in `PossessedBy` (`PTTrainerCharacter.cpp:67`), `OnRep_PlayerState` (`:85`) and `BeginPlay` (`:61`, the order race). **Fixed:** the creature refreshes the actor info in `PossessedBy`; the PlayerState passes an explicit null avatar (`PTPlayerState.cpp:50`). |
| 7 | Client doesn't move → input context not added / wrong device | **OK.** The contexts are added in the controller's `BeginPlay` and swapped per device (`PTPlayerController.cpp:92`, `:369`); they survive respawn. **Fixed:** `EndPlay` removes the active context. |
| 8 | Opening the game loads everything → hard asset references in core classes | **OK.** There is no `ConstructorHelpers`. Meshes, montages, widget classes and tables are soft (`PTPlayerController.h:129-137`, `PTEmoteSet.h:29`). **Fixed:** the trainer level curve is loaded once and kept (`UPTProgressionSettings::GetTrainerLevelCurve`). Other runtime `LoadSynchronous` calls are follow-ups (see below). |
| 9 | FPS drops with many idle actors → tick on everywhere | **OK.** Tick is off in every constructor. The documented exception is `APTPlayerController` (`PTPlayerController.cpp:80`, tested in `PTFrameworkTest.cpp:15`). There are no `Tick` overrides. The spring arm ticks only on the local trainer. Three touch widgets use `NativeTick`, all with early exits. |
| 10 | Works alone, breaks with lag → tested without emulation | **OK (process).** Every stage ran 3 clients at 150 ms (devlog). |
| 11 | The MCP deleted or moved assets → a long session without a commit | **OK (process).** Asset steps are versioned `Tools/unreal/*.py` scripts; every session starts from a clean tree. |
| 12 | Renamed a folder and references broke → redirectors left behind | **OK.** New guard test `PT.Editor.Content.NoRedirectors` (fails on any redirector under `/Game`): 0 found. |

Also checked:
- "criaturas" in `Source/`: 0 matches.
- TODO/FIXME/HACK: 0.
- `FString` in UI text: none.
- `SetActorLocation` for movement: none. The click marker (`PTClickToMoveComponent.cpp:362`), the combat text
  (`PTCombatTextActor.cpp:56`) and the chest lid are cosmetic.

**Larger findings (follow-ups; also in `docs/roadmap.md` and `docs/m1-resumo.md`):**
- **Spawned interactables (before the M3/M4 random world chests).** `ServerInteract(UPTInteractableComponent*)` only
  resolves for objects placed in the map, because the sign and chest don't replicate (`PTPlayerController.h:167`,
  `PTInteractionActors.cpp:17,53`). A chest spawned at runtime would reach the server as null and be dropped. Make
  interactables net-addressable (replicated, or a stable id) before the spawner.
- **Trainer attribute visibility (M2).** The trainer's MP and combat stats replicate `COND_None` to every client
  (`PTVitalSet.cpp:13`, `PTCombatSet.cpp:9`). This resolves with the existing "trainer attributes defensive only"
  follow-up. Decide then which stats are public.
- **Runtime synchronous loads.** Creature `BaseStats` in `BeginPlay` (`PTCreatureCharacter.cpp:45`) → species data with
  a preload (M2). The type chart on the first combat (`PTTypeChart.cpp:53`, cached after) → load it in the subsystem's
  `Initialize` (M2). `CombatTextClass` per hit (`PTCharacterBase.cpp:216`, free with the native default) → goes away
  with pooled damage numbers (M4).
- **Damage tuning defaults written twice** (`PTDamageMath.h:11`, `PTCombatSettings.h:31`; only the tests read the
  struct's) → one source when moves arrive (M4).

---

## 4. Results

*Filled in on 2026-10-01: the acceptance battery (run `20261001-101339`) and the hand checks the same day.*

### 4.1 Script
The battery checks the logic over the network: a dedicated server, 3 bots, 150 ms and 1% loss, 2 consecutive runs, 175/175
checks each (`docs/pipeline/acceptance-battery.md`). The hand pass covers what a person must see; it is listed as
reported, block by block.

| Block | Battery (auto) | By hand | Notes |
|---|---|---|---|
| 1.1 M/F pick | ✔ picks seen by all; bot 3 leaves and comes back with the right body; second pick `Invalid` | — | Relevancy is measured from the body (ADR-010). |
| 1.2 Movement | ✔ WalkClean 0 real corrections; Walk (1% loss) 0–3, ≤ 2.8 cm; Buff 1–2 | ✔ click-to-move | Corrections are counted real (error > 0) on each bot. |
| 1.3 Camera | — | ✔ zoom, fade | |
| 1.4 Emote | ✔ mash plays the burst; movement cancels | ✔ emote visuals | |
| 1.5 Appearance | ✔ dye, wear/unwear (3 slots), set body keeps the dye, look | — | |
| 1.6 Damage / death / respawn | ✔ damage hits; death; respawn with full HP/MP and the same look | ✔ death pose, vitals bar, damage number | |
| 1.7 Sign and chest | ✔ sign; SwitchTarget sign ↔ chest; chest once per character; far chest; farthest `Invalid` | ✔ prompt readable on KBM, gamepad and touch | |
| 1.8 Staff gate / rate limits | ✔ 9 debug commands `Invalid` without a role; `PTHeal`/`PTDye` and E throttled, `invalid` 0 | — | |
| 1.9 Logs | ✔ server logs: only the expected rejections | — | Read from both runs' `server.log`. |
| Touch and mobile | — | ✔ touch HUD; Android ES3.1 preview | |

Odd things noted by hand: none reported.

### 4.2 Numbers vs `docs/budgets.md`
Measured by the acceptance battery's Perf stage, run `20261001-101339` (2026-10-01; `perf-run\perf\perf.md`, the CSVs
and the Insights traces). Machine: AMD Ryzen 5 3600X (6 cores), NVIDIA GeForce RTX 2060, 32 GB RAM. Build: uncooked
`-game`, Development editor binaries, 1920×1080, VSync off. The measured client shares the machine with the server
and two headless bots; network under 75 ms each way and 1% loss, the worst bot and window. 60 s per preset
(15,988 frames at Low, 10,743 at Epic).

| Number | Low (sg 0) | Epic (sg 3) | Budget (PC) | Verdict |
|---|---|---|---|---|
| Frame time avg / p95 | 3.75 / 4.43 ms | 5.59 / 8.34 ms | 16.6 ms | OK |
| Game thread avg / p95 | 3.38 / 3.95 ms | 3.65 / 4.32 ms | ≤ 5.0 ms (30%) | OK (includes the other 3 processes' load) |
| Render thread avg / p95 | 3.73 / 4.40 ms | 5.49 / 8.32 ms | ≤ 10.0 ms (60%) | OK |
| GPU avg / p95 | 1.29 / 1.39 ms | 5.18 / 8.08 ms | ≤ 10.0 ms (60%) | OK on an RTX 2060; the PC Low reference (GTX 1050 Ti class) is still to measure |
| Draw calls avg / max | 86 / 94 | 95 / 192 | ~1,500 | OK |
| Triangles avg | 534 K | 604 K | ~2 M | OK |
| Memory (process peak) | 2,586 MB | 2,615 MB | 8 GB machine | OK (memreport: 2,536 MB used, 2,647 MB peak; uncooked editor binaries) |
| Net down per client (avg / max) | 2,082 / 2,234 B/s | — | ≤ ~10 KB/s | OK, 3 trainers in view |
| Net up per client | 6,417 B/s | — | — | Follows the client's frame rate (movement updates); M10 network tuning |

### 4.3 Networking Insights: the red bars in the packet graph
`server.utrace` of the same run has data (up to ~12,000 packets; 258 Net Stats entries, among them the GAS
attributes, `BP_Trainer_C` and `BP_Creature_Base_C`). Some samples show a thin red line over the full height of the
packet graph. In the 5.8 source:
- `PacketViewDrawHelper.cpp` (`FPacketViewDrawHelper::DrawCached`): a sample whose packets include one with
  `ENetProfilerDeliveryStatus::Dropped` gets a 1-pixel red line from the top to the bottom of the graph, always full
  height (it marks the drop, not the size). The bar itself is drawn light red (`GetColorByStatus`).
- `NetConnection.cpp` (`UNetConnection::ReceivedNak`): an **outgoing** packet is traced as dropped when the server
  receives a NAK, i.e. the client reports it never got it. Incoming packets are traced as dropped only on bunch
  errors or a skipped ack.

**Not a problem:** this run had emulated loss. Every bot runs with `-PktLoss=1 -PktIncomingLoss=1` (75 ms each way;
`perf.md` says so, and the client CSV's command line shows it), so about 1% of the server's packets to each bot are
dropped on arrival and NAKed. One drop marks the whole sample, so zoomed out the red lines look more frequent than
1%. A capture with `-PktLoss 0` should show none; any red there would be real.
