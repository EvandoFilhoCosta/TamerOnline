# Roadmap

Source: Vol. 0, chapter 8 ("The new creation order"). This table **replaces** the milestone table in Vol. 1, chapter 4.
"Where" points to the volume (V) and chapter (C) of the PDF series in `docs/serie/`.

| Milestone | What exists at the end | Where | Status |
|---|---|---|---|
| **M0 — Workshop** | Tools, repository, CLAUDE.md, Claude Code in Unreal and Blender. | V1 C7 | done |
| **M1 — Playable foundation** | C++ project, camera, controls, networking; GAS with HP, MP, evasion, accuracy and speed; attribute pipeline; in-combat state; hostility; gameplay event bus; staff roles; trainer appearance layers; interaction. | V1 C8–14 · V0 C2 | **✔ done 2026-10-01, tag `v0.1-m1`** (`docs/m1-resumo.md`): C8 ✔ (modules, plugins, rendering) · C9 ✔ (framework, camera, input, touch, click-to-move) · C10 ✔ (networking patterns, RPC guard, rate limiter) · C11 ✔ (GAS, attributes, F6 layer order, trainer level, staff roles F17, damage + type chart, hostility F9, in-combat F8, event bus F11, death/respawn, mana regen F7) · C12a ✔ (trainer appearance F13: M/F pick screen, outfit slots, Tibia dye via CPD, layer stack, ownership stub; split graybox after the Blender gate passed) · C13 ✔ (universal interaction: one focus service with Interact/Target channels, interactables, Net.Action.Interact, per-device prompt, sign and once-per-character chest; input audit; world damage always hits) · C14 ✔ (checkpoint: audit, acceptance battery with the performance capture, relevancy from the body, hand pass; `m1-checkpoint.md`). C12b (mobile mesh merge + measurement) moved to M10 |
| **M2 — The first creature** | Criatura 004 end to end. | V2 C1–5 (+ parts of C6–8) | **in progress** (split approved 2026-10-01, see "M2 stages" below) |
| **M3 — Items and containers** | Single item model with binding, bag with backpacks, depot, 64-bit wallet, system mail. | V3 C7–8 · V0 C2 | **implemented 2026-10-05** (`gdd/itens.md` §8, ADR-021; manual checks pending; persistence is M5) |
| **M4 — The combat and capture loop** | Partner, 6 moves with MP and trainer level, status effects, wild creatures, variants, fainting, loot with kill credit, item catalog and drop tables, capture with potential, party, DP, dex, stone evolution, field capabilities, basic GM commands. | V2 C6–14 | — |
| **M5 — Accounts, worlds and persistence** | Account → world → character, 5 slots, account storage, diamond ledger, resets and seasons, entitlements and switches. | V4 C1–3 | — |
| **M6 — The starting city** | Creature center, Clara, Mark, creature buyer, DP, lab and starters, voiced dialogue, languages, first quest. | V3 C4–9 · V2 C13 | — |
| **M7 — The world** | Modular kit, region 1, floors, Cut/Rock Smash/Headbutt, first dungeon. | V3 C1–3, 10, 14 | — |
| **M8 — Social and economy** | Friends, chat channels, party with two modes, player-to-player mail, trade, shop mode, housing. | V3 C8, 11, 12, 15 | — |
| **M9 — Slice endgame** | Gigante, count-based mini-bosses and Shadow Captain, hordes, bike, mount, surf, fly. | V2 C9, 14 · V3 C10 | — |
| **M10 — Scale and platforms** | Linux server, worlds and channels, queue, launcher, load test, security, full staff tools and moderation, Android; mobile trainer mesh merge and draw-call measurement (was C12b), with mobile optimization and the real trainer parts. | V4 C4–9, 12 | — |
| **M11 — Vertical Slice 1.0** | Final optimization, telemetry, recording, portfolio. | V4 C10–15 | — |
| **E1 — Expansion 1** | Eggs and incubator, Essences, enhancement, mega, addons, fishing and underwater world, teleport, gyms and Região Um League, legendary dungeons, raid, duel and arena, basic guild, events, achievements, travel between regions. | V2 C15 · V3 C14–16 | — |
| **E2 — Expansion 2** | Ranked with tiers, guild boss and ranking, boss cards and collection, VIP area, second region. | V3 C15 · V4 C8 | — |

## M2 stages (approved 2026-10-01)
Each stage ends with a test stop; the acceptance battery grows with each one.

| Stage | Scope | Status |
|---|---|---|
| S1 | M1 follow-ups: defensive-only trainer, attribute replication, preloads (type chart), the trainer targeting query | **done 2026-10-01** (ADR-011) |
| S2 | F5, the creature record; species, move and archetype data (CSV, stable ids, Asset Manager, validator); the team on the PlayerState (owner only); the archetype animation slots, **including "idle break"**; `PTGiveCreature` | **done 2026-10-01** (ADR-012; manual checks pending) |
| S3 | Placeholder import (local only): `Content/_LocalPlaceholder/` (git-ignored, never cooked, never referenced by committed assets), a local override map, the per-model skeleton/animation report, generated placeholder clips (gated, procedural fallback) | **done 2026-10-01** (clip gate passed 36/36; manual checks pending) |
| S4 | The creature in the world: body and visuals from data (async, never on the server), anim instance, `M_PT_Creature` (CPD), tail flame tied to HP; the focus `Target` channel and selection as a Server RPC. Added by request: every placeholder texture, a dev test area (spawn zone as data, faint and respawn), `PTSpawnCreature` / `PTDamageTarget` | **done 2026-10-01** (ADR-013; manual checks pending) |
| S4c | Added by request: the floor bug (meter skeletons, offsets ×100; clip floor gate and a feet check in the battery), better placeholder clips and idle breaks, a test area with trees and grass, the interactable highlight (ADR-014) and a test NPC | **done 2026-10-02** (manual checks pending) |
| S5 | The active creature: release/recall on `IA_TogglePartner`, follow (server StateTree, hysteresis, rescue teleport), HP write-back, minimal fainting, the partner trainer-level layer, the dev starter | **done 2026-10-02** (ADR-015; manual checks pending) |
| S6 | Moves as GAS abilities (Melee and Projectile templates), Skills 1–6 through `Net.Action.UseMove`, MP and cooldowns, the move bar | **done 2026-10-02** (ADR-016; manual checks pending) |
| S7 | Wild creatures with basic AI (StateTree, temperament, targeting rule, leash, spawn point, respawn). **Demo point:** a playable slice to show friends (spawn, follow, a simple fight with a wild creature) | **done 2026-10-02** (ADR-017; manual checks pending) |
| S8 | Creature emotes and the emote wheel (hold `IA_Emote`: trainer and creature pages) | **done 2026-10-03** (`emotes.md`; manual checks pending) |
| S9 | Checkpoint: 20 creatures capture, mobile preview, `pipeline/criatura.md`, classic-errors audit, `m2-resumo.md`, tag `v0.2-m2` | — |

**Decisions (2026-10-01):**
1. Placeholder animations are clips generated by the import script, behind a gate, with a procedural fallback.
2. The own-art Blender pipeline (V2 C1: export/validate scripts, test biped, the "Blender to game" video) is deferred to
   the first creature we model ourselves.
3. Before capture exists, players get creatures from a non-Shipping dev starter and `PTGiveCreature`.
4. Moves run on the server only (no GAS client prediction), recorded in an ADR in S6; revisit for bosses and for the
   direct-control idea (`gdd/ideias-backlog.md` #9).
5. The local placeholder folder is `Content/_LocalPlaceholder/`.

**Stays in M4:** the party wheel and swaps, capture, the fainted body and loot, kill credit, variants, status effects,
the other four ability templates and ground markers, the full type chart, sleeping spawn zones and the spatial grid,
auto basic attack, the partner's Stay/Return commands, potions, evolution.
Added by the 2026-10-02 audit (`status-geral.md` §6): `RimStrength`/`HitFlash`/`DitherFade` on `M_PT_Creature`; the
Niagara template library, Effect Types per preset and `UPTBodyVFXComponent`; release/recall cues (throw, red beam,
materialize); "a miss doesn't spend the whole cooldown" (move data); hit flash and camera shake with pooled damage
numbers; the Animation Budget Allocator; combat bandwidth per player in a capture; the 200-wild / 20 ms server target
(measured in M10).

## Timeboxed follow-ups
Short tasks outside the milestone order. Each has a timebox; if it runs out, record what was learned and move on.

| When | Task | Timebox | Details |
|---|---|---|---|
| Right after the Stage 12a commit (M1) | Blender FBX round trip: re-run the gate with **`ignore_leaf_bones=False`** on import (the lost bones are exactly the root and the chain ends). If it passes, switch `GRAYBOX_MODE` back to `"split"`; if not, record the result and keep the whole-body graybox. | 1 session, 1 gate run | **Done (2026-09-30):** gate run 3 passed; split graybox shipped. `docs/pipeline/trainer-fbx.md` |
| Inside Stage C13 (M1) | **Input audit** under the CLAUDE.md "Input on every device" rule, together with cursor-free nearest-target focus for gamepad and touch. For each gap, propose a mapping or a "not applicable" reason: `IA_SelectTarget` (no gamepad; `IA_SwitchTarget` is the gamepad path?), `IA_SwitchTarget` (no keyboard key), `IA_Party1`-`6` (no gamepad) vs `IA_PartyPrev`/`Next` (no keyboard), `IA_Zoom` (no gamepad; touch has pinch), `IA_Emote` (no gamepad), and **R1: `IA_Skill6` vs the planned emote wheel** (`docs/gdd/emotes.md` §2), plus a button for the **party wheel** (`docs/gdd/equipe.md`) on every device. Also check which actions have on-screen touch buttons (widget assets, not scripts). Touch stays on on-screen controls (ADR-002). | Part of C13 | **Done (2026-09-30):** `docs/gdd/controles.md` (R1 = emote, Skill6 → RT, Tab/T, party wheel keys reserved, Prev/Next retired, touch buttons built from data); `PT.UI.Input.DeviceCoverage` guards it. `m1_create_input_assets.py`, ADR-002, ADR-008 |
| Before M2 (attributes) and in M4 (partner hook) | **Trainer attributes defensive only** (`combate.md` §7): the trainer keeps HP, Defense, SpDefense, Evasion and MoveSpeed. It loses MP and MP regen (MP belongs to creatures: moves cost the creature's MP), Attack, SpAttack, Accuracy and Speed. The trainer-level curve mainly scales the partner creature (an M4 hook on the partner's F6 trainer-level layer), not the trainer's attack. Also decide which trainer stats replicate to every client (today all do, `COND_None`; C14 audit). | Part of M2 / M4 | **Done in M2 S1 (2026-10-01):** five attribute sets, the trainer has vital/defense/movement only; Health, MaxHealth and MoveSpeed public, the rest owner-only (ADR-011). Left: the partner hook (M2 S5). ADR-004, ADR-005, `Tools/unreal/data/trainer_level.csv` |
| M2 (selection) and M4 (AI, partner) | **Trainer targeting rule** (F9, `combate.md` §8): a trainer is targetable only when it has no active creature out (its creature fainted with none left, or none released yet). One targeting query next to `UPTHostility::CanDamage`, used by player selection and AI. Open for M4: area hits on a covered trainer, recall state. | Part of M2 / M4 | **Query done in M2 S1:** `UPTHostility::CanTarget`; attacks never reach a covered trainer (decided 2026-10-01). Live with the active creature (M2 S5), used by selection (S4) and AI (S7). `combate.md` §8, ADR-006 |
| M3 (items) and M4 (loot) | **Chest rewards and chest types** (`interacao.md` §6): the chest type as data on the interactable; rewards from the item model (M3) and loot tables (M4), rolled and logged on the server (F15), mail when the bag is full (F4). Random world chests: spawner, loot table, despawn and respawn. Dungeon/run chests wait for dungeon instances (M7). | Part of M3 / M4 | `interacao.md` §6 |
| Before the first runtime-spawned interactable (M3/M4) | **Net-addressable interactables** (C14 audit): `APTPlayerController::ServerInteract` takes a `UPTInteractableComponent*`, which only resolves for objects placed in the map (the sign and chest don't replicate). A spawned chest would reach the server as null and be dropped. Replicate interactables or give them a stable id before the random world chest spawner. | Part of M3 / M4 | `docs/m1-checkpoint.md` §3, ADR-008 |
| M5 (persistence) | **Per-character interaction record** (`interacao.md` §7): stable ids for quests, lifetime chests and choice groups; the server writes completed quests, opened quest chests and choice-group picks with the character in the backend. The current test chest's in-memory record (keyed by net id) moves there, keyed by character id. The **website quest tracker** reads this record, read-only. | Part of M5 | `interacao.md` §6–7 |
| When speed items (M3/M4) and mounts (M9) arrive | **Client-predicted speed changes** (acceptance battery, step 1.2 Buff): today a speed change is applied by the server only (a GameplayEffect on MoveSpeed), so the owning client keeps the old `MaxWalkSpeed` for about half a round trip and each transition costs one movement correction (measured: 1 real correction per buff at 150 ms). Player-triggered speed changes (an item, mounting) should be predicted: a custom saved-move flag / movement mode on the CharacterMovementComponent, so they cost none. Server-imposed ones (a debuff from an enemy) may keep the correction. | Part of the speed-item / mount stage | `docs/pipeline/acceptance-battery.md`, `rede.md` §2 |
| M10 (network tuning), optional | **Movement corrections under packet loss**: with 1% loss each way, walking a square for 10 s costs 0–4 real corrections per bot (1.7–7.8 cm), none without loss. Likely lost ServerMove packets at turns (the movement component only resends "important" moves). Look at the resend/combining settings before raising any limit; the battery's Walk check allows `MaxWalkCorrections` meanwhile. Also **upstream per client follows the client's frame rate** (C14 capture: 4.6 KB/s at ~130 fps, 5.6 at ~240, 6.6 for uncapped headless bots, against ~2.1 KB/s down): check the movement send rate (`ClientNetSendMoveDeltaTime` and friends) and a client frame cap. | 1 session | `docs/pipeline/acceptance-battery.md` |
| When the real outfits are designed (before M10) | **Revisit per-part dye colors** (`aparencia.md` §8, ADR-007): with shared regions a hat and the hair share the Head color, and a backpack and the top share the Body color. Weigh the byte cost and the mobile mesh merge. | Design decision | `aparencia.md` §8, ADR-007 |

## Appendix: the 17 day-one foundations (Vol. 0, ch. 2)

Each one is cheap today and very expensive later. They're data formats and core rules, not big systems.

| # | Foundation | Milestone |
|---|---|---|
| F1 | Account → World → Character; multiple worlds, 5 characters per world, shared account storage | M5 |
| F2 | Money as 64-bit integer in a wallet (not an item); premium currency (diamonds) separate, in a ledger | M3 |
| F3 | Single item and container model; every item is in exactly one place; binding (tradable / character / account) | M3 |
| F4 | Reward delivery by mail when it doesn't fit in the bag | M3 |
| F5 | Full creature record: potential, enhancement, form, skin, 6 equipped moves + TM space, origin, binding | M1–M4 (record complete in M2 S2, ADR-012; the systems behind its fields come in M3–E1) |
| F6 | Attribute layer order: species base → trainer level → potential → enhancement → equipped item → form → collection bonus → temporary effects | M1 |
| F7 | Combat resources as attributes: HP, MP (with regen), evasion, accuracy, move speed | M1 |
| F8 | "In combat" state: a tag lasting a few seconds after dealing/taking damage | M1 |
| F9 | Hostility rules: who can hurt whom (wild, accepted duel, arena, ranked, party), one central function | M1 |
| F10 | Kill credit and contribution: damage recorded per attacker and per party | M4 |
| F11 | Gameplay event bus ("defeated", "captured", "evolved", "looted", "quest completed"...) | M1 |
| F12 | Species and zone capabilities (surf, fly, cut, rock, headbutt, dig, mount, dive; zone rules; VIP) | M4 |
| F13 | Trainer appearance layers: base body → outfit slots → hair → full transform → zone outfit → transport | M1 |
| F14 | Server clock, seasons and resets (fixed daily/weekly reset, scheduled backend tasks) | M5 |
| F15 | Server-side randomness with a log (capture, potential, rare drop, egg, enhancement) | M4 |
| F16 | Entitlements and on/off switches (VIP, premium pass, toggleable modes); paid content ships disabled | M5 |
| F17 | Staff roles on the account (GOD, GM, Tutor, Help) with per-role permissions and command log | M1 |
