# Placeholder creatures: local import recipe (M2 S3)

What actually worked on 2026-10-01 (UE 5.8, Interchange on). The base for `pipeline/criatura.md` (S9, our own models).
**Local only:** third-party models, never committed, cooked or shown (`external-art.md`).

## Run
Editor closed, PowerShell in `C:\games\TamerOnline`:
```
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\games\TamerOnline\TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s3_import_placeholders.py" -unattended -nullrhi -abslog="C:\games\TamerOnline\Saved\Logs\m2s3_import.log"
```
- ~70 s for 3 species (import, materials, 36 clips). Idempotent: rerun after changing anything.
- Source: `PT_EXTERNAL_ART` or `C:\games\TamerOnline\docs\TamerOnline_Externos\criaturas`. The zip per species is matched by a
  pattern in the script (`SPECIES`); Mega forms are skipped.
- The last log line is `[PT] RESULT: OK | CLIPS FAILED | FAILED`. Report: `Saved/PlaceholderImport/report.md`.

## Where things go
| What | Where |
|---|---|
| Extracted FBX + base-color PNGs | `Saved/PlaceholderImport/<Key>/` |
| Mesh, skeleton, textures, material instances | `/Game/_LocalPlaceholder/Creatures/<Key>/` |
| Generated clips | `/Game/_LocalPlaceholder/Creatures/<Key>/Anim/` |
| Every PNG of the zip | `/Game/_LocalPlaceholder/Creatures/<Key>/Textures/` |
| Material instances (children of the committed `M_PT_Creature`) | `/Game/_LocalPlaceholder/Creatures/<Key>/MI_<Key>_<slot>` |
| Species → visual, archetype → clips | `/Game/_LocalPlaceholder/DA_PT_LocalCreatureVisuals` (`UPTLocalCreatureVisuals`) |

The game finds the last one by path (`UPTCreatureDataSubsystem::RequestLocalVisuals`, not in Shipping). The visual
lookup order is: local placeholder, then the species' own `Visual`, then the Blueprint's gray dummy
(`UPTLocalCreatureVisuals::ResolveVisual`). S4 uses it.

## Import settings
`FbxImportUI` + `AssetImportTask` (the M1 trainer pattern), skeletal mesh with its own new skeleton, no materials,
textures, animations, physics asset or morph targets. No unit conversion needed: the files come in at the right size.

## Numbers (report, 2026-10-01)
| Species | Bones | Triangles LOD0 | Height | Slots | Visual scale |
|---|---|---|---|---|---|
| Criatura 004 (4) | 198 | 3,786 | 59.8 cm | body, l_eye, r_eye, fire | 1.171 (→ 70 cm) |
| Criatura 005 (5) | 141 | 5,734 | 113.6 cm | body, l_eye, r_eye, fire | 1.056 (→ 120 cm) |
| Criatura 006 (6) | 200 | 6,000 | 162.6 cm | body_a, body_b, l_eye, r_eye, fire | 1.230 (→ 200 cm) |

- Bones are 2–3× the budget (~60 small / ~75 medium), mostly face bones. A report warning only: placeholders never ship.
  Our own rigs must fit the budget (`budgets.md`).
- Triangles are within budget. Each FBX has one LOD (the Criatura 005 LOD groups don't come in with `import_mesh_lods` off).
- Interchange warns "No smoothing group information" for every mesh part. That comes from the source files; it is harmless here.
- The target heights are a guess for the S4 look (trainer ~180 cm) and are judged by eye there.

## Bone map (shared by the three rigs)
`origin` (root, never keyed) → `waist` → `spine_01/02` → `head`; `left/right_leg_01`, `left/right_arm_01`;
tail = the first three bones with "tail" in the name in hierarchy order (`tail_01..` or `tail_a_01..` on
Criatura 005); Criatura 006 adds `neck_01..03` and `left/right_wing_a_01`.
The body axes come from the bones: forward = head − tail, flattened (+Y for all three); up = +Z.

## Generated clips (decision 1 of M2)
- 30 fps, keyed with `AnimationDataController.set_bone_track_keys` on every mapped bone, from rotations about the body
  axes, converted to each bone's local space. `enable_root_motion` off, `force_root_lock` on, the root never keyed.
- 10 slots plus 2 idle breaks per archetype (Idle 2 s, BattleIdle 1.2, Walk 1.0, Run 0.6, PhysicalMove 0.8,
  SpecialMove 1.0, Hit 0.4, Faint 1.2, FaintLoop 2.0, Happy 0.8; IdleBreak_Look 3.0, IdleBreak_Stretch 2.5).
- **Automatic gate (passed 36/36):** each clip has the expected length, no root motion, and the root doesn't move. At ¼,
  ½ and ¾ of the clip, some mapped bone turns at least 1°.
  - First run: 9 false failures, because the gate only sampled mid-clip, where a full sine wave is back at rest.
  - Fixed by sampling 3 points (the one allowed fix).
- How the clips look is **not** gated: you judge them in S4. Plan B if they look wrong: procedural motion in the anim
  instance (S4).

## M2 S4 additions
- **Order:** run `Tools/unreal/m2s4_creature_assets.py` first (it makes the committed `M_PT_Creature`), then this script.
- **Every PNG is imported** (38 / 37 / 45, the same count as the zips), with a table in the report:

  | Name pattern | Role | Use | Texture settings |
  |---|---|---|---|
  | `<part>_alb (Composite)` | color | `BaseColor` | sRGB |
  | `<part>_nrm` | normal | `Normal` | `TC_Normalmap`, linear |
  | `<part>_emn` | emissive | `Emissive` (eyes) | sRGB |
  | `*rare*` | shiny | kept for M4 | sRGB |
  | `<part>_alb`, `(Composite_AO)` | color_alt | kept, unused | sRGB |
  | `lym`, `msk`, `rim`, `spe`, `ao`, `plx`, `els` | mask | kept, unused (the original game's masks) | `TC_Masks`, linear |
- **The flame:** a slot named `fire` (`HP_EMISSIVE_SLOTS`) glows with its own base color ×4 and follows HP
  (`VitalityEmissive = 1`). Other glows (eyes with an `_emn`) are fixed.
- **The S3 miss, fixed:** the S3 run made the instances, but they never reached the mesh. `USkeletalMesh::Materials` is
  a transient property behind a setter, and Python edits of its struct copies are lost. Now
  `UPTPlaceholderImportLibrary::SetSkeletalMeshMaterials` (C++) assigns them. The script then **checks the saved
  `.uasset` on disk** for every `MI_<Key>_<n>` and fails if one is missing.
- **Yaw:** the models face +Y; the script writes `YawOffset = -90` (from the head − tail axis) into the local visual.
- **No physics asset:** Interchange in 5.8 ignores `create_physics_asset`, so mouse selection hits the capsule, not the
  visible body (a Criatura 006 wing doesn't select). Revisit with our own models (a physics asset is then part of the
  pipeline).
- Old S3 leftovers stay on disk, unused and local: `M_PT_LocalPlaceholder` and `T_<Key>_<part>` at each species
  folder's root. Delete them by hand if you want; nothing references them.

## M2 S4c: the floor bug and the clip gate
- **Diagnosed** (a read-only headless script, numbers in the devlog): the skeletons are in **meters** under a ×100 root
  scale. The clips added their translation offsets in centimeters, so every offset was 100× too large (Faint -15 m,
  Happy +6.5 m). Rotations and the mesh offset were right.
- **Fixed:** a translation offset is divided by the parent bone's world scale (`Rig.parent_world_scale`).
- **The floor gate:** each clip is sampled 9 times. No bone may go more than `FLOOR_TOLERANCE` (2% of the height) below
  the rest pose's lowest bone, nor more than `RISE_LIMIT` (30%) above its highest. The report says which bone breaks
  it.
- **The faint** falls forward onto the belly (a side fall put a wing under the floor). The tail turns back against the
  fall, so a long tail lies down instead of rising like a lever. The lying pose is then raised by what still sank, up to
  3 rounds:

  | Species | Lying pose raised |
  |---|---|
  | Criatura 004 | 10 cm |
  | Criatura 005 | 15 cm |
  | Criatura 006 | 61 cm (the long tail) |

- **Better clips:**
  - smooth loops and eased one-shots;
  - the waist only rises in loops (it never pushes the feet into the floor);
  - the tail is a chain (each bone swings more and later);
  - wings flap;
  - idle breaks LookAround, Stretch, Sit and Scratch, plus Roar for winged rigs.
  - All 45–49 clips pass the gate.
- **In game:** battery step 2.3 checks that a standing creature's lowest bone is within `TargetFootTolerance` (10 cm)
  of its capsule's bottom.
- **Normals and tangents (2026-10-03, the user's night block 6):** the FBX has no smoothing groups (the importer warns)
  and its split vertices along UV seams carry different normals, so the seams showed. After the import,
  `UPTPlaceholderImportLibrary::RecomputeNormalsAndTangents` turns on the rebuild of weighted normals and MikkTSpace
  tangents on every LOD and rebuilds the mesh (vertices at one position are smoothed across the seams).
- **Emote clips (2026-10-03, M2 S8):** the import also writes `Emotes` (emote id → clip) on each archetype of the local
  visuals asset: every idle break under its name without the prefix (`Wave`, `Sit`, `Hop`...) and the `Happy` clip.
  The committed `DA_PT_Emotes_Creature` picks six of those ids (`emotes.md` §2).
- **The ball (2026-10-03, the user's night block 7):** `Tools/unreal/m2n7_import_ball_placeholder.py` (run after the
  creature import) takes the standard ball from the ball zip, imports it as a **static** mesh
  (`/Game/_LocalPlaceholder/Balls/SM_Ball`, one `M_PT_Creature` instance with color and normal) and writes `BallMesh`
  and `BallScale` (14 cm) on `DA_PT_LocalCreatureVisuals`. Local only, like the creatures. The creature import keeps
  these two fields (it only writes species and archetypes).
- **Arms down, more idles (2026-10-02, the user's block 5):**
  - the rigs' bind pose holds the arms straight out (a T). Every clip now starts from a rest pose: the upper arm turns
    around the body's forward axis until it hangs `ARM_REST_BELOW_DEGREES` (70°) below the horizontal, then a little
    forward (`ARM_REST_FORWARD_DEGREES`, -10°); the clip's swings go on top. The roll is computed per rig from the
    bind pose (`Rig.find_arm_rest`: Criatura 004 70°, Criatura 005 44°, Criatura 006 33°);
  - the Idle gate also checks that each elbow ends lower than in the bind pose (a wrong sign would fail the import);
  - the arms swing against the legs while walking (25°) and running (40°);
  - four new idle breaks for every rig: Wave (one arm), TailWag, Hop (a small hop in place) and Shake.
  - All clips still pass the floor and rise gates (Hop rises 7–20 cm, under `RISE_LIMIT`).
