# Tripo reduction sample gate

`Tools/blender/tripo_reduce.py` processes one GLB per invocation. Run from the repository root
with Blender 5.2, without opening Unreal. Outputs are restricted to `Saved/` and are git-ignored.
The original GLBs are read in place. Do not process the full collection before reviewing this gate.

| Kind | LOD0 ceiling | LOD1 | LOD2 |
|---|---:|---:|---:|
| house (walls) | 9,000 | 4,500 | 2,250 |
| roof | 4,000 | 2,000 | 1,000 |
| tree | 4,000 | 2,000 | 1,000 |
| prop | 800 | 400 | 200 |
| bench | 800 | 400 | 200 |

LOD1 and LOD2 target 50% and 25% of the measured LOD0, respectively. House walls and roof together
target 13,000 triangles, within the 15,000 whole-house ceiling in `docs/budgets.md` section 3.

## Commands

These are the four sample commands, in PowerShell. Development retries used the same inputs;
no other GLBs were processed. `--tex` defaults to 1024; 2048 is also supported.

```powershell
& 'C:\Program Files\Blender Foundation\Blender 5.2\blender.exe' --background --factory-startup --python Tools/blender/tripo_reduce.py -- --in docs/maps/sprits/ITENS_PARA_TRIPO_148_PNG/09_Estrutura/01_pallet_estrutura_sem_teto.glb --out Saved/TripoReduced --kind house --tex 1024
& 'C:\Program Files\Blender Foundation\Blender 5.2\blender.exe' --background --factory-startup --python Tools/blender/tripo_reduce.py -- --in docs/maps/sprits/ITENS_PARA_TRIPO_148_PNG/09_Estrutura/02_pallet_telhado.glb --out Saved/TripoReduced --kind roof --tex 1024
& 'C:\Program Files\Blender Foundation\Blender 5.2\blender.exe' --background --factory-startup --python Tools/blender/tripo_reduce.py -- --in docs/maps/sprits/ITENS_PARA_TRIPO_148_PNG/01_Vegetacao/001_arvore_grande.glb --out Saved/TripoReduced --kind tree --tex 1024
& 'C:\Program Files\Blender Foundation\Blender 5.2\blender.exe' --background --factory-startup --python Tools/blender/tripo_reduce.py -- --in docs/maps/sprits/ITENS_PARA_TRIPO_148_PNG/04_Objetos_Externos/049_banco_praca.glb --out Saved/TripoReduced --kind bench --tex 1024
```

## Output and interpretation

Each input produces one FBX, `_BaseColor.png`, `_Normal.png`, `_report.json`, and `_compare.png`.
The comparison is 1024x512: source on the left, textured LOD0 on the right, rendered with identical
camera, framing, lights and exposure. The normal texture uses tangent-space OpenGL (+Y): enable
Flip Green Channel when configuring it in Unreal. This gate does not import anything into Unreal.

Cycles bakes only diffuse colour (no direct or indirect illumination) and tangent normals from
the source materials. No dye mask is substituted for colour. Roughness and metallic are not baked;
the reduced material uses roughness 0.8 and metallic 0, so shiny parts look more matte.

Meshes are welded at a very small relative tolerance and normals recalculated. Collapse is tried
first; bounds drift or a sampled 99th-percentile surface error above 2.5% of the source diagonal
triggers voxel remesh plus collapse. Reports retain both attempts. PASS requires the geometry
checks and all three triangle ceilings; it is not automatic visual approval.

Blender uses metres, Z up, with a bottom-centre pivot. The FBX declares UnitScaleFactor=100
(centimetres per Blender unit) and contains a genuine `LodGroup` empty with `_LOD0`/`_LOD1`/`_LOD2`
children. The bench is normalized to 1.8 m long only if outside 1.5–2 m. Other models retain their
source scale; their physical size still needs art review (Tripo exports are approximately unit-sized).

## Measured gate (2026-10-19, Blender 5.2.2 LTS)

All source textures were 4096x4096. All output colour/normal textures are 1024x1024.
MB below is decimal file size; seconds are complete successful invocation wall times, including
import, reduction, baking, export and comparison rendering, excluding development retries.
Some invocations ran concurrently, so these times are not a sequential performance benchmark.

| Model | Source tris / vertices | GLB MB | LOD0 / LOD1 / LOD2 | Seconds | Result |
|---|---:|---:|---:|---:|---|
| `01_pallet_estrutura_sem_teto` | 1,936,400 / 1,029,777 | 66.438 | 8,998 / 4,498 / 2,248 | 94.08 | PASS |
| `02_pallet_telhado` | 1,914,029 / 995,938 | 63.443 | 3,997 / 1,997 / 997 | 92.27 | PASS |
| `001_arvore_grande` | 1,940,008 / 1,114,473 | 68.050 | 3,883 / 1,939 / 965 | 88.85 | PASS |
| `049_banco_praca` | 1,500,016 / 848,305 | 91.030 | 798 / 398 / 198 | 85.68 | PASS |

House walls plus roof total 12,995 LOD0 triangles. The tree required voxel remesh at a voxel size
of source diagonal / 128; collapse alone failed surface checks. Mesh validation removes duplicate
faces before measuring, baking and exporting, so FBX reimport and JSON counts agree.

Headless FBX reimport verified all four files: exact triangle counts, three correctly named LODs,
one real LodGroup, one material and one UV layer per LOD, zero object translations, and unit factor
100. All eight baked PNGs and four comparisons were checked for dimensions and nonconstant,
finite pixels. The reimported bench LOD0 is approximately 1.80 m long (source was 0.939 m;
normalization factor 1.91784). Evidence: `Saved/TripoReduced/final-validation.log` and per-model JSON.
The 2048 option and the prop kind were not run: they are outside this sample gate.

Comparisons inspected, source left and LOD0 right:

- `Saved/TripoReduced/01_pallet_estrutura_sem_teto_compare.png`: main structure preserved;
  stone edges and small details are softer, with some texture projection around the pergola.
- `Saved/TripoReduced/02_pallet_telhado_compare.png`: roof outline, tiles and chimney preserved;
  small tile and chimney details are softer.
- `Saved/TripoReduced/001_arvore_grande_compare.png`: outer silhouette and trunk preserved,
  but individual leaves become thicker, coarser foliage masses. This is a visible quality loss
  requiring art review before approving a wider batch, despite the numerical PASS.
- `Saved/TripoReduced/049_banco_praca_compare.png`: wood and overall shape preserved;
  metal arms are more angular and much more matte because roughness/metallic are not baked.

Stopped at these four GLBs. No Unreal import, C++ build, staging or commit was performed.


## The whole batch (2026-10-19, item 38)

`Tools/blender/tripo_reduce_all.py` runs the reduction on every Tripo model (characters left out), one Blender per
model, resumable, into `Saved/TripoReduced/all/<folder>/` with `summary.md`. Result: **131 models, all reduced
(1.5 to 2 million triangles each down to the kind's target)**; 24 marked FAIL only because their last LOD stays a
little above 25 % (the reduction stops cutting near the end). Plants lose some leaves (fine from the game's camera
above); the bench's metal turns matte. Nothing is imported into Unreal yet: L_World01 uses the map's own decimated
models (`world01_export.py` caps them).

## The four NPC figures (2026-10-20, night item 17)
Kind `npc` (12,000 triangles, the trainer budget): the arms-down figures of
`08_Personagens_Completos/_posed/*_down.glb` (professor, Mart, nurse, buyer) were reduced to
`Saved/TripoReduced/npc/` (each PASS, about a minute). `Tools/unreal/local_npc_models.py` imports the reduced FBX when
it exists (else the 1.5-million-triangle original) and dresses it with its bakes on `M_PT_LocalNpc` (local). The nurse
in Verdélia's Center was looked at in the game.
