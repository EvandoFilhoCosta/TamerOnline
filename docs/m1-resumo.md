# M1 summary: the playable foundation

M1 (Vol. 1 ch. 8–14, Vol. 0 ch. 2) closes with tag `v0.1-m1`. This page lists:
- what exists;
- what was measured;
- what is known to be rough;
- every open follow-up, with its milestone, in one place.

Details are in the devlog, the ADRs and `docs/gdd/`. The checkpoint itself (the script, the capture and the audit) is
`docs/m1-checkpoint.md`.

## 1. What exists

| Chapter | What | Docs |
|---|---|---|
| C8 | Modules `TamerOnline` (thin), `PTCore`, `PTGameplay`, `PTUI`, `PTOnline` (stub), `PTEditor`; plugins; rendering without Lumen/Nanite/VSM, quality presets per platform, AA per preset from `UPTRenderingSettings`. | ADR-001, `budgets.md` §6 |
| C9 | Framework (GameMode, GameState, PlayerState, PlayerController); trainer and creature `ACharacter`s; Diablo camera with clamped zoom and occluder fade; Enhanced Input for KBM, gamepad and touch (virtual joystick); PC cursor and click-to-move; `L_Dev`. | ADR-002, `controles.md` |
| C10 | Every player action is a `Server, Reliable` RPC on the controller, with `UPTServerRpcGuardComponent` (a token bucket per `Net.Action.*` tag, rules in `DefaultGame.ini`, throttled rejection logs, no kick); the emote as the first replicated action. | ADR-003, `rede.md` |
| C11 | GAS: the trainer's ASC on the PlayerState, creatures own theirs. HP, MP, regen, evasion, accuracy, move speed (**F7**). Layer order (**F6**). Trainer level. Staff roles and the command log (**F17**). Damage execution and type chart. Hostility (**F9**). In-combat (**F8**). Event bus (**F11**). Death and respawn. Debug commands. | ADR-004/005/006, `combate.md` |
| C12a | Trainer appearance (**F13**): M/F pick screen, the id catalog, outfit slots, Tibia-style dye via Custom Primitive Data, the Base → Outfits → Transform → Zone stack, a server-side record, the ownership stub; the split graybox after the Blender FBX gate passed. | ADR-007, `aparencia.md`, `pipeline/trainer-fbx.md` |
| C13 | Universal interaction: one focus service (Interact/Target channels, cursor-free on gamepad and touch), interactables + handler, `Net.Action.Interact` with server checks, the per-device prompt, a sign, a once-per-character chest; the input audit (every action on every device). | ADR-008, `interacao.md`, `controles.md` |
| C14 | The checkpoint: the classic-errors audit (4 small fixes) and the content guard tests; the **acceptance battery**, which runs the 3-client script with a dedicated server and 3 bots at 150 ms / 1% loss (175 checks, twice) and the performance capture (CSV, Insights traces, a table against the budgets) from one command; net relevancy measured from the trainer's body, not the camera; the hand pass. | ADR-009, ADR-010, `m1-checkpoint.md`, `pipeline/acceptance-battery.md` |

- **Foundations delivered:** F6, F7, F8, F9, F11, F13, F17. F5 (the full creature record) is partial: attributes only;
  the rest comes in M2–M4.
- **Tests:** 45 automated tests (`StartsWith:PT.`), all passing, and a build with 0 warnings.
  - `PT.UI.Input.DeviceCoverage` guards the input rule.
  - `PT.Editor.Content.NoRedirectors` guards content moves.
  - `PT.Gameplay.Net.Relevancy` guards the body-based relevancy rule.
- **Acceptance battery:** `Tools/test/Run-Acceptance.ps1` (editor closed): build, unit tests, the scenario twice, the
  performance capture. Final run `20261001-101339`: all stages pass.
- **Not in M1:** C12b (mobile mesh merge + draw-call measurement) moved to M10.

## 2. Measured
The numbers are in `m1-checkpoint.md` §4.2, compared with `docs/budgets.md`. Short version:

Run `20261001-101339`, Ryzen 5 3600X + RTX 2060, uncooked, the server and 2 bots on the same PC:

| | Low | Epic | PC budget |
|---|---|---|---|
| Frame time p95 | 4.4 ms | 8.3 ms | 16.6 ms |
| Game thread p95 | 4.0 ms | 4.3 ms | 5.0 ms |
| GPU p95 | 1.4 ms | 8.1 ms | 10.0 ms |
| Draw calls / triangles | ~90 / 0.53 M | ~95 / 0.60 M | ~1,500 / ~2 M |
| Memory peak | 2.6 GB | 2.6 GB | 8 GB machine |
| Network per client | 2.1 KB/s down, 6.4 KB/s up | | ≤ ~10 KB/s down |

Everything is inside the PC budgets, on hardware above the PC Low reference. Movement: no correction without loss
(150 ms, 3 clients), 0–3 small ones per 10 s with 1% loss, one per server-side speed change.

## 3. Known issues (rough, not broken)
- The interaction prompt sits at a fixed HUD spot, not over the target (HUD chapter).
- There are no button icons per platform; remapping and rumble wait too (options menu chapter).
- The touch layout is a placeholder (it arrives with the combat HUD).
- The click marker is barely visible (the VFX chapter: a Niagara marker).
- The emote is a placeholder clip; the owner sees it one RTT late (not predicted).
- There is no hit react: the mannequin's reacts are rifle-pose, and a full-body slot would slide.
- Damage numbers are a placeholder actor, not pooled VFX.
- The graybox dyes by quadrant mask; real outfits get painted masks.
- A server-side speed change (the buff) costs the owner one movement correction: it isn't predicted.
- With 1% packet loss, walking costs a few small movement corrections (lost moves at turns).
- Upstream per client follows the client's frame rate (movement updates); uncapped clients send ~6 KB/s.
- The performance numbers come from an uncooked build sharing the PC with the server and two bots.
- The watch items:
  - `UGameplayEffect::StackingType` is written directly, because the setter is editor-only; check it at 5.9;
  - the "invalid bind pose" warning on the trainer FBX import is expected (`trainer-fbx.md`).

## 4. Open follow-ups, by milestone

| Milestone | Follow-up | Source |
|---|---|---|
| M2 | Trainer attributes defensive only: drop MP, regen, Attack, SpAttack, Accuracy and Speed from the trainer; decide which trainer stats replicate to everyone (today all do, `COND_None`). **Done in M2 S1** (ADR-011). | roadmap, `combate.md` §7, C14 audit |
| M2 | Trainer targeting rule: targetable only with no active creature out, next to `UPTHostility::CanDamage`. **Query done in M2 S1** (`CanTarget`); live in S5. | roadmap, `combate.md` §8 |
| M2 | Creatures on the focus `Target` channel; `IA_SelectTarget`; selection as a Server RPC (distance, line of sight, hostility). | ADR-008, ADR-002 |
| M2 | Species data: creature types, base stats with a preload (replaces the per-creature `BaseStats.LoadSynchronous`); preload the type chart in the subsystem's `Initialize`. **Type chart preload done in M2 S1**; species in S2. | C14 audit, C11 |
| M2 / M4 | LMB on a hostile target: walk into range, then attack. **To be retired in M2 S4** (approved split): LMB selects; the creature closes in (the trainer never attacks). | ADR-002 |
| M3 / M4 | Chest rewards and chest types as data; loot rolled and logged on the server (F15); mail when the bag is full (F4); random world chests (spawner, despawn, respawn). | roadmap, `interacao.md` §6 |
| M3 / M4 | **Interactables must be net-addressable before any are spawned at runtime** (`ServerInteract` only resolves objects placed in the map today). | C14 audit |
| M4 | Partner: the trainer-level layer scales the partner; moves with MP; kill credit, loot, fainting; area hits on a covered trainer; recall state. | roadmap, C11 |
| M4 | One source for the damage tuning defaults (`PTDamageMath.h` vs `UPTCombatSettings`). | C14 audit |
| M4 | Pooled damage-number VFX (budgets §4) replaces `APTCombatTextActor` and its per-hit class load. | C11, C14 audit |
| M4 | HP regen rules; hit react on an upper-body slot. | C11 |
| M5 | Per-character interaction record in the backend (quests, lifetime chests, choice groups; stable ids); the test chest's in-memory record moves there; the website quest tracker reads it. | roadmap, `interacao.md` §7 |
| M5 | Staff roles owned by the backend (today `DevStaffRole` / `-PTDevStaffRole`). | `rede.md` §6 |
| M5 | Wardrobe/shop RPC with entitlements (F16); body pick stored with the character. | ADR-007 |
| M6 | Respawn at the creature center. | C11 |
| M7 / M10 | A cheaper occluder fade for Low/mobile (translucent swap or coarser dither). | ADR-002 |
| M9 | Appearance transport layer (mount, surf, fly). | ADR-007 |
| M3 / M4 / M9 | Client-predicted speed changes (speed items, mounts) so they cost no correction. | roadmap, C14 battery |
| Before M10 | Per-part dye colors (hat vs hair, backpack vs top). | roadmap, `aparencia.md` §8 |
| M10 (optional) | Network tuning: movement corrections under loss (move resend/combining) and upstream per client (move send rate, client frame cap). | roadmap, C14 battery and capture |
| M10 (Iris / Replication Graph) | Move the body-based relevancy rule into that path: Iris doesn't call `IsNetRelevantFor`. | ADR-010 |
| Options menu | Button icons per platform, remapping UI, rumble; camera distance option on gamepad. | ADR-002, `controles.md` |
| HUD chapter | Prompt over the target; real touch HUD (skill buttons with icons and cooldowns); emote wheel (R1 hold) with String Table names. | C13, C10 |
| VFX chapter | Niagara click marker. | Stage 1b |
| Vol. 3 ch. 13 | Automatic PC device-profile selection and the first-run quality rule; a mobile options menu moves Android `sg.*` out of the profiles. | ADR-001 |
| M10 | C12b: mobile trainer mesh merge + draw-call measurement. | roadmap, ADR-007 |
| M10 | Real Android device: MSAA 4x/2x active, CPD dye, navmesh memory, Android_Low/Epic profiles. | ADR-001, ADR-007, ADR-002 |
| M10 | Tap-to-move on touch (revisit). | ADR-002 |
| M10 | Kick/ban policy on the `Invalid` counter. | C10 |
| M10 | Server target (source-built engine), CI. | CLAUDE.md |
| M10 / M11 | Insights capture on a packaged (cooked) build and on the reference hardware (GTX 1050 Ti class, Android upper-mid). | C14 |
