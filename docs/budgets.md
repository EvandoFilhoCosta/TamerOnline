# Budgets: performance, art and network

Source: Vol. 1, chapter 6. These are **starting numbers**. They're the yardstick, not law. After measuring the real
game, adjust them here and record why (devlog entry or ADR). Claude Code reads this file before every content
task, and the Vol. 2 asset validator reads its limits from here.

## 1. Target platforms

**From 2026-10-20 the game is planned for PC only (ADR-035).** The Android rows below are history: nothing is kept small
for a phone now; a port would cut effects, vegetation and grass then. The PC presets are the yardstick.

| Platform | Target | Reference hardware |
|---|---|---|
| PC Low | 60 FPS at 1080p on the Low preset | Entry-level GPU a few generations old (GTX 1050 Ti class), 8 GB RAM |
| PC High | 60+ FPS on the High/Epic preset | Current mid-range GPU |
| Android | Stable 30 FPS, no thermal throttling within 20 min | Upper-mid-range phone from the last 2–3 years, 6 GB RAM |
| iOS (later) | 30–60 FPS | iPhone from the last 3 years |
| Server | 30 Hz tick with headroom | Linux VPS, 4 vCPU per region process |

## 2. Frame budget

| | PC | Mobile |
|---|---|---|
| Frame time | 16.6 ms | 33.3 ms |
| Game (logic + AI + animation) | ≤ 30% of frame | ≤ 30% of frame |
| Rendering | ≤ 60% of frame | ≤ 60% of frame |
| Headroom | 10% | 10% |
| Draw calls on screen | ~1,500 | ~500 |
| Visible triangles | ~2 million | ~400 thousand |

## 3. Art budget

| Asset type | Triangles (LOD0) | Texture | Other limits |
|---|---|---|---|
| Small creature (Criatura 004, Criatura 019) | 3,000–6,000 | 1024² (512² on mobile) | up to ~60 bones; 1 material |
| Medium creature (Criatura 005, Criatura 017) | 6,000–10,000 | 1024² | up to ~75 bones per section (practical mobile limit) |
| Large creature (Criatura 006, Criatura 095) | 10,000–18,000 | 2048² (1024² on mobile) | up to 2 materials |
| Gigante / boss | 20,000–35,000 | 2048² | aggressive LODs; only 1 per area |
| Trainer (sum of outfit parts) | 12,000–20,000 | 2048² atlas | standard UE5 skeleton; parts merged on mobile |
| Small prop (rock, fence, ground item) | 50–800 | shared atlas | no cast shadow if small |
| Modular kit piece (wall, floor) | 100–1,500 | 2048² atlas / trim sheet | fixed grid; simple collision |
| Whole house (built from the kit) | 5,000–15,000 | trim sheets | separate roof (so it can hide) |

**LODs:** LOD1 ≈ 50% of LOD0 triangles, LOD2 ≈ 25%, LOD3 ≈ 10% for medium and large creatures.
On mobile, LOD0 can be skipped entirely through platform config.
Texel density and the art style rules (materials, palette, camera readability) are in `docs/gdd/arte.md`.

## 4. VFX budget

| | Mobile | PC |
|---|---|---|
| Live particles per effect | ~50 | ~300 |

- Short lifetimes; prefer meshes with animated (panning) textures.
- No GPU-simulated effects on the Low preset.
- Every effect has a defined scalability level and lives in a **pool** (not spawned/destroyed per move).

## 5. Network budget

| Item | Budget |
|---|---|
| Server tick | 30 Hz |
| Players update rate | up to 30 Hz |
| Wild creatures update rate | ~10 Hz |
| Static objects | dormant; wake only when they change |
| Bandwidth per player (crowded area) | ≤ ~10 KB/s initial target, measured in the load test |
| Private data (bag, depot) | owner only (`COND_OwnerOnly`) |

## 6. Quality presets (lighting and post)
Source: Vol. 3 ch. 3. Implemented in `Config/DefaultScalability.ini`, `Config/DefaultDeviceProfiles.ini` and `DefaultGame.ini` (anti-aliasing); see ADR-001.

| Preset | Shadows | Local lights | Post-process | AA |
|---|---|---|---|---|
| Android_Mid ("Celular Baixo") | Blob-shadow decal under characters only | None: emissive + fake glow | Tone mapping | MSAA 2x |
| Android_High ("Celular Alto") / PC Low | Directional, 1 cascade | Up to 2 on screen | Light bloom | MSAA 4x (Android) · FXAA (PC) |
| PC Medium | 2 cascades | Up to 4 | Bloom + LUT | TAA |
| PC High / Epic | 2 cascades, higher resolution | Up to 8 | Bloom + LUT + optional SSR (PC_High device) | TAA (High) · TSR (Epic) |

The texture pool (PC) is 600 / 1000 / 1500 / 1500 MB for Low / Medium / High / Epic. On Android it is 300 MB (Mid) and 500 MB (High).

## Measured (rule 8)
| Date | Run | Scene | Result |
|---|---|---|---|
| 2026-10-02 | `20261002-123713` | L_Dev, the dev test area with creatures (S4/S5) | 3 rows over: game thread Low p95 5.55 ms; render thread and GPU Epic p95 11.5 and 11.0 ms |
| 2026-10-06 | `20261005-111036` | The same view, everything up to M4 status effects (URO and pose tick only when rendered since S7) | 0 rows over: frame p95 4.55 ms Low / 9.88 ms Epic; game thread p95 4.57 / 3.96 ms; render thread p95 4.44 / 9.86 ms; GPU p95 1.41 / 9.69 ms; draw calls 99–152; triangles 505 k / 617 k; process peak 2.8 GB; net down 2.3 KB/s per client |
| 2026-10-09 | `20261006-071327` | The same view, everything up to the moods, the variants and the x10 numbers; **plus a fight window** (3 trainers with partners against 6 wild creatures) | 0 rows over: frame p95 4.80 ms Low / 9.54 ms Epic; game thread p95 4.79 / 3.73 ms; render thread p95 4.73 / 9.52 ms; GPU p95 1.43 / 9.19 ms; draw calls 98 / 119; 2.8 GB. **In combat (Epic):** frame p95 10.11 ms, game thread p95 4.17 ms, **net down per client 2,900 B/s average, 4,565 peak** (budget 10,240), up 4,323 B/s |
| 2026-10-20 | L_World01 (local map), `Saved/Perf/World01/low.utrace` and `epic.utrace` with their CSVs (night item 18) | Walking from Aurora's beach toward the town, 1920x1080, VSync off | **Epic over:** frame mean 20.4 ms, p95 49.0 (GPU mean 19.1, p95 68.3; the first Epic run also compiles shaders); **Low:** frame mean 6.0, p95 8.7 (GPU 1.9, game thread 4.3, render thread 5.5). The map's density (grass, trees, water) is what the Epic GPU pays |

The tables per run are in `docs/devlog.md`. Epic sits close to the 10 ms render and GPU lines: the next content must
be measured, not assumed.

## Change log
| Date | Change | Why |
|---|---|---|
| 2026-09-28 | Initial tables from Vol. 1 ch. 6 | M0 baseline |
| 2026-09-29 | Section 6, quality presets | Chapter 8 rendering config (ADR-001) |
| 2026-09-30 | §3 points to texel density in `docs/gdd/arte.md` | Art direction decided |
| 2026-10-06 | "Measured" section with the capture runs | The capture pending since S7 was run |
