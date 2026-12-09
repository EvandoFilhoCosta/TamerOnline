# Acceptance battery (automated M1 checkpoint)

The M1 checkpoint's acceptance script (`docs/m1-checkpoint.md` §1) run by machines: a dedicated server and 3 headless
bots under lag and loss, every check written down, then the performance capture (§2). Decision and design: **ADR-009**.

## Run it
Editor **closed** (the build needs it, and the editor's Live Coding locks the DLLs):

```
powershell -ExecutionPolicy Bypass -File Tools\test\Run-Acceptance.ps1
```

It runs, in order, stopping at the first failed build:
1. **Build** `TamerOnlineEditor`. Fails on any compiler warning or error (only our modules compile here).
2. **Unit tests** `StartsWith:PT.`.
3. **The scenario, twice** (`-ScenarioRuns`). It only passes when every run passes.
4. **The performance capture** (see below). **A game window opens for about 4 minutes**: leave the PC alone.

| Switch | Use |
|---|---|
| `-SkipBuild`, `-SkipUnit`, `-ScenarioOnly`, `-SkipPerf` | Skip stages. |
| `-PerfOnly` | Build, then only the performance capture: `PerfLow`, `PerfEpic`, **`PerfCombat`** (a 70 s fight of the three bots, `perf-combat.csv`, its own table in `perf.md`: the band per player in combat) and the memreport. |
| `-PerfOnly -Shots` | Build, then only the local screenshots step (`9.0 Shots`): the area move, the shiny beside a plain creature, the index panel and the ball sequence, 11 files in `Saved/Screenshots/TamerOnline_Local/`. They show placeholder creatures: never committed. |
| `-PerfReportDir <run>\perf-run` | Re-read an existing capture and rewrite its `perf.md`; launches nothing. |
| `-ScenarioRuns N` | Runs of the scenario (default 2). |
| `-KeepRuns N` | Keep the newest N timestamp run folders including the new run (default 5); 0 keeps everything. |
| `-PktLag 75 -PktLoss 1` | Emulated lag (ms, each way, on each bot) and loss (%, each way). Default ≈ 150 ms round trip, 1% loss. |
| `-Gauntlet` | Launch through Gauntlet instead of the runner (no stagger, no hang retry); falls back to the runner. |
| `-Steps "PickBody+Walk+Buff"`, `-Bots 1` | **Diagnostic runs only**: some steps (by key), fewer bots. A full acceptance run uses neither. |

Results: `Saved\Automation\PTTest\<timestamp>\`: `build.log`, `unit\`, `scenario-N\server.json` (every check of every
bot, plus the per-step server tick and diagnostics), the logs (`gauntlet\...` or `server.log`/`botN.log`) and
`summary.json`; the capture in `perf-run\perf\`.

## How it works
- **The runner starts the processes** from the editor binary, uncooked and hidden: the `-server`, and once it listens
  (`PTTEST SERVER READY`), one `-game -nullrhi` bot at a time, `LaunchStaggerSeconds` apart. Uncooked editors that
  start in the same second, or short of memory, sometimes hang during engine start-up, before our code runs. So every
  process must log `PTTest module started` within `StartupHangSeconds`; one that doesn't is killed (only its PID) and
  started once more (`<role>.retry.log`); a second hang is a **Setup** failure and the run stops. Before each run the
  runner warns if free RAM is below `MinFreeRamGB`. All four numbers are in `PTTestSettings`.
- **Gauntlet** (`-Gauntlet`; `RunUAT RunUnreal`, node `TamerOnline.Automation.M1Acceptance` in `Build/Scripts/`) is the other
  launcher: it starts every role at once and can't restart one. The runner passes it `-ScriptsForProject` (the
  project is outside the engine tree, so UAT doesn't find our script module otherwise) and `-TempDir` under
  `Saved\Automation` (Gauntlet's default is inside the engine install, where the roles can't write).
- **The PTTest module** (dev/test only, never in Shipping) holds the Gauntlet controllers: `UPTM1ServerController`
  walks the steps and `UPTM1ClientController` (one per bot, `-PTBot=N`) plays its part. They talk through
  `UPTTestBotLink`, a component the server adds to each player controller.
- **Bots act like players**: they inject Enhanced Input actions and movement (no shortcuts into gameplay code), so
  the checks cover the input → Server RPC → validation → replication path.
- Every number (timeouts, distances, counts, the staff commands) is in `DefaultGame.ini
  [/Script/PTTest.PTTestSettings]`; rate-limit expectations come from `PTNetSettings`.

## Reading the movement checks (1.2)
Corrections are counted on each bot from the engine's `p.NetShowCorrections` lines, and **only real ones** (an
error above 0). A line with error 0.000 is an echo, an adjustment for a move already in flight, and doesn't count.
The server's count is every *flagged move* (several can lead to one adjustment): it is written to `server.json` as
`server_flagged_moves_*`, a diagnostic only.

| Step | Network | Allowed | What it catches |
|---|---|---|---|
| WalkClean | the run's lag, **no loss** | 0 real corrections | any client/server movement mismatch |
| Walk | the run's lag **and loss** | `MaxWalkCorrections` (5), each ≤ `MaxWalkCorrectionError` (10 cm) | loss making movement visibly wrong |
| Buff | the run's lag, **no loss** | `MaxBuffCorrections` (2) | more than one correction per speed transition |

Measured (2026-10-01, 30 Hz server): no loss → 0 per bot in 10 s of walking, at 0 ms and at 150 ms, with 1 bot or 3;
1% loss → 0–4 real per bot, 1.7–7.8 cm. A server-side speed buff costs 1 real correction (the client can't predict
it; roadmap follow-up "client-predicted speed changes").
- **2026-10-01, M2 S4 (run `20261001-220450`):** one 16 cm correction for bot 3 in Walk run 1, the first above the 10 cm
  limit. That bot was running at about 6 fps (58 frames in 10 s; bots often run at 6–80 fps here). Run 2 was clean.
- **Since then (M2 S4 fix):** a correction logged while the bot runs below `CorrectionMinFps` (15, the instant frame
  rate) is the bot's own hitch: it is logged as "ignored for low fps" and not counted. The limits never change.

## Step 1.7 and Tab (M2 S4, ADR-013)
The bot chooses between the sign and the chest by facing them (short movement nudges, `TaskFocus`), never with Tab:
Tab cycles creatures only. `Creature_SelectTest` stands at (-1000, 1400), away from them.

## Step 2.3 Target (M2 S4, ADR-013)
- **Bot 1:**
  - spawns a creature (`PTSpawnCreature 4`) and selects it through `UPTTargetSelectionComponent` (the same Server RPC as a
    click);
  - checks the server's answer and that selecting doesn't provoke;
  - checks the creature has its visual when the PC has the local placeholders (and has none when it doesn't);
  - hits it with `PTDamageTarget TargetDamagePower` (30) until it faints, never after (at most `TargetDamageMaxHits`),
    and checks it took at least 2 hits, that `State.Dead` arrived and that Vitality dimmed;
  - tries to select the fainted body (Invalid), then checks the body is removed and the selection left it.
- **Bots 2 and 3** wait until they see the faint, and hold only their own player controller, so bot 1's selection can't
  reach them.
- **The server** checks the dev spawn zone keeps `TargetZoneAlive` creatures, and the counters: SpawnCreature and
  DamageTarget 0 Invalid, SelectTarget exactly 1 Invalid (the fainted body).
- **Since ADR-019** it spawns a normal creature (`PTSpawnCreature 4`): normal wild creatures are Passive, so this step
  tests selection, not a fight.
- **The performance capture** now walks bot 1 to `PerfViewPoint` first, so the zone's creatures are on screen. Captures
  from S4 on are not 1:1 comparable with S1–S3. Since M2 S7 the point is (-200, -1500): the zone is still in view, but
  outside the `AggroRadius` of its Leader (the only aggressive one since ADR-019), so the measured bot isn't hunted.

## Step 2.7 Swap (the party bar, equipe.md §2)
- **Bot 1** heals its team, recalls any partner, then presses **F2** (`IA_Party2`): slot 2 comes out. It presses **F3**
  at once: ignored (the swap cooldown), slot 2 stays out. After `PartnerSwapCooldown` it presses **F3** again: slot 3
  comes out. It reads the active record from its PlayerState (`ActiveInstanceId`, owner only).
- **The server** counts SwapPartner and TogglePartner with 0 Invalid and 0 rate-limited: the ignored swap is a game
  rule, not a rejection.

## The performance capture (checkpoint §2)
The same launch with three opt-in steps (`PerfLow`, `PerfEpic`, `MemReport`; the scenario never runs them).
- **Bot 1 is the measured client**: it renders in a visible 1920×1080 window, VSync off. Bots 2 and 3 stay headless
  and walk nearby, so trainers are in view. Per preset (`scalability PerfLowLevel / PerfEpicLevel`), bot 1 waits
  `PerfSettleSeconds` (the uncooked shader hitches) and CSV-profiles `PerfSeconds` of walking.
- **The server measures network per bot** over the same window, from the bot's connection: average down/up (total
  bytes ÷ seconds) and the busiest second down. It runs under the run's lag and loss.
- **Insights traces** are always written: `server.utrace` (`default,net`, NetTrace on: Networking Insights) and
  `client.utrace` (`default,counters`). The table comes from the CSVs, not the traces.
- **Output** in `<run>\perf-run\perf\`: `perf-low.csv`, `perf-epic.csv`, both traces, bot 1's memreport, and
  `perf.md` / `perf.json`. The table has frame, game, render and GPU time (avg / p95), draw calls, triangles,
  memory and network, with a verdict against the `Budget*` settings (kept in sync with `docs/budgets.md`).
- **Over budget is reported, never failed** (budgets are starting numbers). The stage fails only if the capture
  itself fails: a CSV or column missing, no network numbers, or a failed check in the perf run.
- **Reading it:** all four processes share one machine, so the game-thread time includes their load. Upstream per client
  follows the client's frame rate (movement updates go out more often at higher fps), so the uncapped bots overstate it.
  A packaged, client-only measurement comes in M10/M11.

## Gotchas
- **A gamepad on the PC drives every bot** (XInput is read by background processes; a resting stick walked them off
  the map). Bots start with `-DisablePlugins=XInputDevice`, and a bot that still sees an input device besides keyboard
  and mouse fails the run with a `Setup` check.
- **Spawns are not fixed**: a check that needs two bots close (relevance, the sign and chest) must place them itself.
- **The server must reach 30 Hz** (`server_tick_*` in `server.json`). The first runner launch used minimized windows
  with `-log` consoles and ran the server at ~21 Hz; processes now start hidden, without a console.
- **A game or another heavy app in the background** starves the four editors (a 19 GB game made two start-ups hang):
  heed the free-RAM warning.
- `pt.Focus.Debug` is on in the bots during the 1.7 steps: the bot logs show what the focus sees, once per second.
- **Placeholder art is never tracked** (M2 S3): before anything else, the runner fails with `Setup: placeholder art
  untracked` if `git ls-files` lists anything under `Content/_LocalPlaceholder` or `docs/TamerOnline_Externos`. The battery
  passes with or without the local placeholder assets on disk (the server never loads visuals).

## Step 2.4 Partner (M2 S5, ADR-015)
- **Bot 1**, through `IA_TogglePartner` (the same input as a player):
  - releases its partner and walks `PartnerWalkDistance`; after `PartnerSettleSeconds` the partner must be within
    `FollowStartDistance` + `PartnerFollowMargin`;
  - recalls it (the body is gone), releases again and hits it with `PTDamagePartner` until it faints, never after;
  - the fainted partner goes back by itself; the next conscious record comes out; recall; `PTHealTeam`, and every
    record has HP again.
- **Bots 2 and 3** see bot 1's partner, marked as a partner (the replicated flag).
- **The server** checks:
  - the brain that runs (the StateTree, plan A, unless `bPartnerUsesStateTree` is off);
  - bot 1 is covered while its partner is out;
  - no rescue teleport during a normal follow;
  - no partner left at the end;
  - 0 Invalid for TogglePartner, DamagePartner and HealTeam.
- **Step 2.1 Team** counts the dev starter each trainer gets at login.

## Step 2.5 Moves (M2 S6, ADR-016)
- **Bot 1:**
  - releases its partner, spawns a wild creature (`PTSpawnCreature`) and selects it;
  - presses **Skill 1** (Scratch, melee) until the target's HP drops (accuracy may miss: at most `MovesMaxTries`,
    `MovesTryGap` apart, longer than the cooldown);
  - presses **Skill 2** (Ember, a projectile with an MP cost) twice: the partner's MP drops, and the second press is
    refused (cooldown);
  - clears the selection and presses Skill 1: refused (no target). Then it recalls the partner.
- **Bots 2 and 3** see the wild creature's HP drop (replicated attributes).
- **The server** counts exactly 2 Invalid for UseMove, and 0 for TogglePartner, SelectTarget and DamageTarget.
- **Since M2 S7:** the creatures are normal (Passive since ADR-019), and a hit makes them fight back (fast: a provoked
  Criatura 004 knocks the starter out in ~4 s). So:
  - Skill 1 waits for the hit, not a fixed gap; the server checks that the hit creature **targets the partner**; bot 1
    cleans it up at once with staff world damage (`WildFinishPower`; world damage never provokes);
  - Skill 2 uses a **second** normal (passive) creature, cleaned up right after the cooldown refusal;
  - the recall only presses Partner when a partner of bot 1 is still out (`AddRecallIfOutTasks`): a fainted partner
    goes back by itself, and a toggle would release the next one.

## Step 2.6 Wild (M2 S7, ADR-017)
- **Bots 2 and 3** walk to `WildBystanderPoint` (1700, 1700), beyond every `AggroRadius`, so the creature can only pick
  bot 1's side. They check they see bot 1's partner hurt (replicated HP), wait for the creature to faint and walk back.
- **Bot 1**, at its start:
  - `PTHealTeam`, then `PTBuff Evasion` ×`WildEvasionMultiplier` (most attacks miss it: the chase must end by the
    leash, not by the trainer's death);
  - releases its partner (covered), takes both HPs once the partner's attributes have replicated, and spawns a
    **Leader** (`PTSpawnCreature WildSpecies 1 1`, 6; Aggressive, ADR-019);
  - waits until the partner's HP drops (at most `WildHitTimeout`); its own HP must not drop while the partner is out
    (`combate.md` §8);
  - hurts the creature once with world damage (`WildHurtPower`), so the heal at home can be seen;
  - recalls (if still out), stays `WildChaseSeconds` so the creature picks the uncovered trainer, then runs to
    `WildEscapePoint` (-1700, -1700): beyond the creature's `LeashRadius` and `AggroRadius`, within `TargetSelectRange`;
  - checks it saw the creature more than `WildChaseDistance` from where it was found, then back within
    `WildBackDistance` at full HP (at most `WildReturnTimeout`); cleans it up from there and walks back.
- **The server** checks, in order: an Aggressive creature targets bot 1's partner; it is a Leader with its Variant layer
  (`Variant.Leader`, MaxHealth × `LeaderHealthMultiplier`); its brain is the planned one
  (StateTree, or the timer when `bWildUsesStateTree` is off); then it targets bot 1's body; out of the leash it has no
  target, is within 2 × `HomeArriveDistance` of home and has full HP. Counters: SpawnCreature, TogglePartner,
  SelectTarget and DamageTarget with 0 Invalid.

## Step 3.1 Items (M3, ADR-021)
- **Bot 1** gives itself 15 of item 1 (`PTGiveItem`), 1500 money (`PTGiveMoney`; a negative amount is refused) and a
  backpack; moves the stack from the bag into the backpack (`Net.Action.MoveItem`); then asks to put the backpack into
  itself: the server answers an honest "no" (`ClientItemResult`), nothing changes and the invariants hold on its copy.
- **Bots 2 and 3** never receive bot 1's items or balance (owner only).
- **The server** checks the invariants on its own copy, that bots 2 and 3 got nothing, 0 Invalid for MoveItem and
  GiveItem, and exactly 1 Invalid for GiveMoney (the negative amount). The staff gate (1.8) covers both new commands.

## Step 3.2 ItemsFlow (M3 end to end: F3, F4)
- **Bot 1** is granted 30 unique items (more than its bag and backpack hold): 25 land in the bag and backpack, 5 wait
  in one system mail. A claim with the bag full is an honest "no" and the mail keeps the 5. It walks to
  `Npc_TestDepot`, uses it (the depot opens), stores 6 items one request at a time, claims again (the mail empties and
  disappears), brings one item back from the depot, walks home (the depot closes) and asks for a depot move from
  there: refused.
- **The server** checks on its copy: all 30 units exist, 5 in the depot, no mail, the invariants hold; 0 Invalid for
  GiveItem, ClaimMail and Interact, exactly 1 Invalid for MoveItem (the move from far away).

## Step 4.1 Loot (M4: F10, F15)
- **The server** first picks a seed for the roll service with which the step's item drops (it simulates the same
  rolls in sheet order), so the check is deterministic without touching the odds.
- **Bot 1** empties its items, releases its partner, spawns a wild creature, weakens it with world damage (no credit)
  and has the partner finish it with Skill 1. It must be told of its loot once, find the dropped item **in its bag**
  and its wallet up by exactly the money it was told.
- **Bots 2 and 3** are told of no loot. **The server** checks its loot record (owner bot 1, everything granted is in
  bot 1's containers and wallet), that nobody else got loot, and that the Drop rolls are in the roll log.
- Since M4, earlier steps' defeats give bot 1 loot: step 3.1 starts with `PTClearItems` and measures money as a gain.

## Step 4.2 UseItem (M4)
- **Bot 1** gets two Health potions, two Mana potions and an item with no use. With no creature out the quick item
  (`IA_QuickItem`) is an honest "no" and nothing is consumed. With the partner out and hurt (`PTDamagePartner`) the
  quick item heals it and one potion is gone. A Mana potion at full mana answers "no effect" and is kept. Asking to
  use the item with no use is refused by the server.
- **The server** counts UseItem with 0 rate-limited and exactly 1 Invalid (the item with no use).

## Step 4.3 Status (M4)
- **Bot 1** spawns a wild creature (a Fire type) and uses `PTStatusTarget`: Burn does nothing (immune: no tag, no
  damage); Poison's tag reaches the client and Health drops with no attack; Paralysis lowers its MoveSpeed. An
  unknown status is refused. **The server** counts exactly 1 Invalid for the staff status command.

## Step 4.4 Capture (M4), and the body in 4.1 and 2.3
- **The battery's server shortens a fainted body's life** to `BatteryBodyLifetime` (20 s; the game's is 60 s), so step
  2.3 can still check that the body is removed.
- **4.1 Loot** now checks the body: after the partner defeats the creature nothing is given; the drops wait on the
  body; bot 1 walks to it and takes them with Interact.
- **4.4 Capture:** bot 1 weakens a wild creature with staff damage until it faints and walks to the body. With no ball
  the throw (`IA_ThrowBall`) is an honest "no". With `PTForceCapture 2` the ball is consumed, the body stays and the
  team is the same. With `PTForceCapture 1` the creature is in the team (or the creature depot) with the ball's id and
  Origin Capture, two balls are gone and the body is gone. **The server** counts Capture with 0 rate-limited and 0
  invalid, and reads its roll log: at least 2 `Capture.Chance` rolls, 6 `Capture.Potential` rolls, 1 capture.

## Step 4.5 Shapes (M4)
- **Bot 1** puts Fire Spin (Area) and Rest (Self) in its lead's slots 3 and 4 with `PTEquipMove`, releases it, spawns
  two wild creatures side by side and walks up to one. Skill 3 on that one: **both** lose health from the one move,
  the trainer (standing inside the circle) loses none, and the partner's copy on the client drew the mark on the
  ground. Then, hurt by `PTDamagePartner`, Skill 4 heals the partner. **The server** counts the equip command with 0
  rejected.

## Step 4.6 Evolve (M4)
- **Bot 1** gives itself a spare creature (`PTGiveCreature 4`) and two Fire Stones. One trainer level short of what
  the data asks: an honest "no", both stones kept, the creature the same. At that level: the **same InstanceId** is
  species 5, its moves stayed in their slots and it has more of them, its potential, origin, ball, shiny and binding
  are untouched, and one stone is gone. The trainer level is put back afterwards. **The server** counts Evolve with
  0 rejected and finds the evolved species in its own copy of the team.

## Step 4.7 MoveUpgrade (M4)
- **Bot 1** sets its trainer level to 4 and gives its lead one bonus point: exactly three points. Three upgrades of
  one move (the third on path A) use them; a fourth is an honest "no points". The second move goes into the first
  slot (the two swap) and back. The refund undoes the three levels, costs 3 x `RefundCostPerLevel` and gives the
  points back. The trainer level is put back afterwards. **The server** counts the three actions and the staff
  command with 0 rejected.

## Step 4.8 Dex (M4)
- **Bot 1:** its index already has what it owns as caught (its starter's species and the one evolved in 4.6), with seen
  >= caught. Two presses of `IA_Dex` toggle the panel twice. With `PTForceShiny 1` the creature it spawns is shiny on
  its client; fainted and captured (forced), the record is shiny and the index registers the shiny capture.
- **Bots 2 and 3:** the shiny wild creature is shiny on their machines too, and they receive nothing of bot 1's index.
- **The server** finds the zone's `Spawn.Shiny` rolls in its roll log and counts no rejection.

## Step 4.9 CreatureDepot (M4)
- **Bot 1**, away from any depot point, asks to store its last creature: an honest "no". At `Npc_TestDepot` (opened
  with Interact) the same request stores it: the record in the depot equals the one that left the team, field by
  field, and the team is one smaller. It keeps storing until one creature is left, and that one is refused. Then
  everything is withdrawn: the team has its size and its lead again. **The server** counts MoveCreature with 0
  rejected.

## Step 4.12 Contested (M4, 2026-10-09): two players on one body
- **The server** shortens the owner's time on a body to `ContestOwnerSeconds` for this step (the game's is longer
  than a battery body lasts), picks the loot seed of step 4.1, and records what waits on each new body with loot
  (`UPTLootSubsystem::GetWaitingLoot`).
- **Bot 1** defeats a wild creature with its partner (it owns the body), opens the loot window, marks one line and
  takes it alone. **Bot 2**, beside it, counts from the moment it sees the body: inside the owner's time it has no
  Loot prompt and its ball is answered NotYours and kept; after it the body lists what is left.
- **Both** ask for everything at the same moment, then both throw a ball at the same moment (each with the result
  forced to succeed). One captures; the other is refused (Busy, or NoBody when its client already saw the ball) and
  keeps its ball. Which bot wins is not fixed.
- **Bot 1** then defeats a second creature and leaves it: the body is removed with its loot.
- **The server's checks:** the units and the money of the first body, added over the two bots, are exactly what
  waited there; the second body had loot and is gone; the balls are 1 and 2; TakeLoot and Capture have 0 rejected.
- Step 4.3 Status also gained two checks on 2026-10-09: with nothing selected the status command falls on the bot's
  own partner, and a full heal ends it.

## Step 4.11 PartnerOrders (M4, 2026-10-09)
- 2026-10-11: while the partner attacks by itself the selection ring on that target must be beating (`IsEngaged`).
- 2026-10-10: with the target still selected, Stay must end the automatic Attack and Come back must bring the
  partner to its trainer (not to the target); the owner's `GetPartnerOrder` must read Stay, then Attack. Step 4.5
  Shapes runs with `WanderRadius` 0 on the battery's server (its two wild creatures stand still).
- The Stay part runs with nothing selected (a selected creature draws the partner to it instead of to its trainer):
  the bot drops any selection first and the log says what it was.
- **The server** turns `bAutoBasicAttack` on when the step starts and off when it ends (every other step counts
  each move, so it runs with the automatic Attack off).
- **Bot 1, Stay / Come back** through `IA_PartnerStay`: with no creature out the answer is the notice
  NoPartnerOut; with the partner out, Staying; the bot walks `OrderWalkDistance` away and the partner must not have
  moved more than `OrderStayDrift`; the same input again answers Following and the partner is back inside the
  follow distance.
- **Bot 1, the automatic Attack:** it spawns a wild creature, selects it and presses the Attack **once**. The
  target's health must fall, and fall again during `OrderAutoSeconds` with no other command. Then the selection is
  dropped and the health must not fall any more.
- **The server** counts PartnerStay and UseMove with 0 rejected.

## Step 4.10 Panels (M4, 2026-10-08)
- **Bot 1** switches its input type to the gamepad and plays the moves panel and the bag the way hands would:
  `IA_Moves` opens the panel on the lead; the right stick (`IA_SwitchTarget`, injected up or down) walks to a move's
  line and `IA_Interact` opens its own lines; "put in slot" equips it in another slot; "upgrade" gives it a level;
  then, with the bag open, the stick reaches the potion's line and Interact sends it to the backpack. The step reads
  the widgets' own rows (`UPTMovesWidget::GetRows`, `UPTBagWidget::GetRows`), so it follows the panel as drawn.
  **The server** counts EquipMove, UpgradeMove and MoveItem with 0 rejected.

## Body parts and View regression steps (2026-10-08 continuation)

Screenshots use `-PerfOnly -Shots -ShotSize 1920x1080` (also 2560x1080, 1440x1080, 2400x1080).
`-ShotCulture pt-BR` is the default; use `en` explicitly for English. This forwards the existing
`-PTCulture` startup override only to screenshot clients, because unattended automation otherwise
keeps native English. It does not change ordinary unit/scenario culture. Inspect fresh PNG dimensions
and contents; a runner PASS or editor viewport alone is not visual evidence.

- `BodyPartAdd`: bot 1 uses the existing staff RPCs for own test Hair 1, palette 1 and height 200.
  Owner and observer inspect replicated values and the visible cone component attached to head; server validates
  the stored record and zero rejected/rate-limited requests.
- `BodyPartInvalid`: Hair 255 and reserved slider 1=129 are rejected twice by the server; the existing appearance
  and cone remain unchanged on both clients.
- `BodyPartRemove`: Hair 0, colour 0 and neutral height restore the base; the old rigid component is hidden.
- `ViewGesture`: a frame tap requests Dex once; repeated per-frame injection beyond MapHoldSeconds requests Map
  once without a second Dex on release. This exercises Enhanced Input, also used by touch injection; physical
  touch/gamepad feel remains manual. Native DeviceCoverage additionally checks mappings and cancellation.
- Two-bot diagnostic: `Run-Acceptance.ps1 -ScenarioRuns 1 -SkipPerf -Bots 2
  -Steps "PickBody+BodyPartAdd+BodyPartInvalid+BodyPartRemove+ViewGesture+Dye+SetBody"`.
  Keep Dye before SetBody: its checks expect the configured dye/skin precondition. PickBody waits only ActiveBots.
- Native `BodyParts.Assets` loads configured catalog/material/mesh and checks the head attachment and imported
  pitch axis; `.Rules` checks compatibility/unknown IDs/reserved sliders; `.Save` checks new and legacy JSON.
  Native JSON save tests do not replace Run-OnlineSave with an actual backend account.
