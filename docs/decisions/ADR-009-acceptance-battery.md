# ADR-009: An automated acceptance battery (bots on Gauntlet controllers, in a dev-only module)

- **Status:** Accepted
- **Date:** 2026-10-01
- **Milestone / chapter:** M1 · Vol. 1 ch. 14 (C14 checkpoint)

## Context
The M1 checkpoint (`docs/m1-checkpoint.md` §1) is a manual script: a dedicated server, 3 clients at ~150 ms, pick a
body, walk, emote, dye, die, read a sign, open chests, try staff commands without rights. It takes a long session by
hand, it is easy to skip a line, and every later milestone will need the same regression check. Rule 8 (measure,
always) wants the numbers written down, not remembered.

## Decision
The script is automated as an **acceptance battery** that runs from one PowerShell command
(`Tools/test/Run-Acceptance.ps1`, docs: `docs/pipeline/acceptance-battery.md`): build (no warnings), unit tests, then
the multiplayer scenario twice.
- **The runner launches the scenario**: uncooked editor binaries, a `-server` and 3 `-game -nullrhi` bots with
  emulated lag and loss, run by **Gauntlet's controller framework** (`-gauntlet=<controller>`). The runner starts them
  staggered (server first, then one bot at a time), watches each reach our module, kills and restarts a process that
  hangs in engine start-up (once), and warns on low free RAM.
- **Gauntlet's launcher** (`RunUAT RunUnreal`, our node `TamerOnline.Automation.M1Acceptance` in `Build/Scripts/`) stays
  available with `-Gauntlet`. It was the first choice, but it starts every role in the same second and can't restart
  one: uncooked editors starting together hung in start-up in both runs made while memory was short.
- **A dev/test-only Runtime module, `PTTest`**, holds the Gauntlet controllers (`UPTM1ServerController`,
  `UPTM1ClientController`). It is never in Shipping: the game target adds it only outside Shipping and the
  `.uproject` denies it (and the Gauntlet plugin) for Shipping.
- **Bots play like players**: Enhanced Input injection and console commands; the server and bots talk through
  `UPTTestBotLink`, a component the server adds to each player controller. It carries the step down and the check
  results up, never gameplay state, so it sits outside ADR-003's player-action RPC rules.
- **Every number is data**: `[/Script/PTTest.PTTestSettings]` in `DefaultGame.ini`.
- **Results are files**: `Saved/Automation/PTTest/<timestamp>/server.json` has every check (step, bot, expected,
  actual) and per-step server tick; the runner prints the failures.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Keep the manual PIE script | Slow, skippable, not repeatable; the numbers end up in someone's memory. |
| Automation tests with PIE in one process (`FAutomationTestBase` + multiplayer PIE) | One process shares a CPU budget and a clock; no real dedicated server, no per-process lag emulation, no separate input per client. |
| Functional tests (`AFunctionalTest`) placed in the map | Tie the test to the map's content and still run in one process. |
| Test code inside `PTGameplay` behind `#if` | Mixes harness and game code; the module boundary keeps Shipping clean by construction. |

## Consequences
- **Positive:** the checkpoint runs unattended (about 2 minutes of scenario per run, plus start-up) and leaves a record; regressions show
  up as a named failed check. It already found real problems (net relevancy measured from the camera, ADR-010).
- **Negative / costs:** the bots' scripted paths depend on the dev map's layout (sign, chests); the scenario grows
  with every milestone. The runner owns process start-up (stagger, hang watchdog); Gauntlet's launcher needs
  `-ScriptsForProject` and a project-local `-TempDir` on a Launcher engine.
- **Follow-ups:** done in step 2: the performance capture (CSV + Insights traces, a table against the budgets) runs in
  the same battery. Later milestones add their own scenario (`-Milestone`).
