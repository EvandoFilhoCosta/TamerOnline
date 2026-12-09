# Trainer FBX pipeline (Blender ↔ Unreal)

Status: **working** (2026-09-30, gate run 3). The Blender round trip onto `SK_Mannequin` passes every gate check:
89/89 bones, first bone `root`, hierarchy, scale 0.00%, bind pose 0.000 cm. The fix was **`ignore_leaf_bones=False`**
on the Blender FBX import. The split graybox (`GRAYBOX_MODE = "split"`) is the default again. §2 is the exact recipe
that passed: change one setting at a time, and re-run the gate after any change.

## 1. Tools
- Blender **5.2.2 LTS** (`C:\Program Files\Blender Foundation\Blender 5.2\blender.exe`, or `PT_BLENDER`), bundled
  `io_scene_fbx` (`bpy.ops.import_scene.fbx` / `export_scene.fbx`), run headless with `--factory-startup`.
- Unreal 5.8 imports FBX through **Interchange** (`Interchange.FeatureFlags.Import.FBX` defaults to true). Python
  import tasks with the legacy `FbxImportUI` still work: Interchange converts them, skeleton included
  (`InterchangeFbxAssetImportDataConverter.cpp`).
- Interchange has two FBX parsers: the FBX SDK one (`FbxScene.cpp`) and a ufbx one (`UfbxScene.cpp`). Our imports go
  through the **FBX SDK parser**: the "invalid bind poses" flag (§3) is only set in `FbxScene.cpp`. Its skeleton root
  search is `Internal_GetRootSkeleton`: it climbs from each bone through null, mesh and skeleton parents, and skips a
  Blender null named "armature".
- Scripts: `Tools/blender/split_mannequin_graybox.py` (roundtrip / split / masks) and
  `Tools/unreal/m1_appearance_assets.py` (export, gate, import, materials, data). `GRAYBOX_MODE = "gate"` runs only
  the export and the gate, and changes nothing outside `_Gate`.

## 2. The recipe (what passed, gate run 3)
**Unreal → FBX** (`AssetExportTask`, `SkeletalMeshExporterFBX`, `FbxExportOption`): binary, LOD0 only
(`level_of_detail` off), no morph targets, vertex colors on.

**FBX → Blender:** scene in centimeters (`unit_settings.scale_length = 0.01`); `global_scale 1.0`,
`use_custom_normals`, no animation, **`ignore_leaf_bones=False`**, `automatic_bone_orientation=False`, bone axes Y/X.
- Blender makes the FBX `root` node the **armature object itself** (named `root`) and imports **88 bones** under it.
  Its log line `armature object 'root', 88 bones` is correct: 88 bones + the object = the source's 89.
- The object keeps the name `root`, and there is no `root` bone left to remove. The script's root-bone removal is a
  no-op and logs so.
- Every unweighted bone gets a **0.001 placeholder weight** on its nearest vertex (kept from run 2; whether it is still
  needed is an open item, §5).

**Blender → FBX:** selection only (armature + mesh), `global_scale 1.0`, `apply_unit_scale=True`,
`apply_scale_options='FBX_SCALE_NONE'`, forward `-Z` / up `Y`, `mesh_smooth_type='FACE'`, `add_leaf_bones=False`,
`use_armature_deform_only=False`, bone axes Y/X, `armature_nodetype='NULL'`, no animation. The `root` object is
written as a null above the bones, and UE makes it the root bone.

**FBX → Unreal (gate):** imported **without** a skeleton into `_Gate` (never onto `SK_Mannequin` until the gate
passes), no materials, textures, animations or physics asset, `update_skeleton_reference_pose` off. The same source
file is imported the same way as the reference (a mesh may use a subset of its skeleton). The split parts are then
imported onto `SK_Mannequin` with the same options, reference pose never updated.

## 3. The "invalid bind poses" warning (expected, harmless here)
Every import of a Blender file logs: *"Imported skeleton has some invalid bind poses. Skeletal mesh skinning has been
rebind using the time zero pose."* This is what it means in the 5.8 source:
- The FBX SDK parser checks the skeleton root's bind pose (`FFbxScene::IsValidBindPose`, `FbxScene.cpp:720`). If the
  check fails, it flags the root joint (`SetHasInvalidBindPose`, `FbxScene.cpp:505`).
- The pipeline then logs the warning and switches the skeleton to **time zero as the bind pose**
  (`InterchangeGenericCommonSkeletalMeshesAndAnimationsProperties.cpp:67`).
- The factory re-skins each vertex from the file's cluster bind matrices to the joints' time-zero transforms
  (`InterchangeSkeletalMeshFactory.cpp:~300-360`).

Our file has no animation, so time zero is the rest pose Blender writes, which is the same pose the clusters were bound
in. So the re-skin should be an identity, and the reference pose comes from time zero. Gate checks 4 and 5 measure
exactly that result (bounds 0.00%, world pose 0.000 cm against `SK_Mannequin`), so the warning changes nothing for us.

**Which node fails the check is not verified.** The likely one is the `root` null, which has no skin cluster.

**The rule that follows:** export in the **rest pose**: armature Pose Position = Rest, or no pose on the bones.
Otherwise time zero is the posed armature, and the mesh would be re-bound to that pose. The gate would catch it
(check 5).

## 4. Gate runs
| Run | Change | Result |
|---|---|---|
| 1 | Armature object renamed `Armature` (UE drops a Blender null named "armature" above the root bone) | **Scale PASS (0.00%), bind pose PASS (0.000 cm).** Bones FAIL: 66 imported, first bone `pelvis`; `root` lost. Warning: "Imported skeleton has some invalid bind poses... rebind using the time zero pose". |
| 2 | Armature object named `root` and Blender's `root` bone removed (the object as the root node); every unweighted bone given a **0.001 placeholder weight** on its nearest vertex so Blender writes its cluster and bind pose; gate compares with the source mesh's own bones | **Hierarchy PASS, scale PASS, bind pose PASS.** Bones FAIL: **66 vs 89** (the source mesh, imported without Blender, has 89; `SK_Mannequin` has 161). Missing: `root` and only leaf bones: `head`, finger `*_03`, `ball_l/r`, `ik_*`, `interaction`, `center_of_mass`. First bone still `pelvis`. Interchange error "cannot merge bone tree with the existing skeleton"; the validator calls `SKM_RT_M`'s skeleton incompatible; `_Gate` couldn't be fully deleted. |
| 3 | **`ignore_leaf_bones=False`** on the Blender import (everything else as run 2) | **ALL PASS:** 89 vs 89 bones, first bone `root`, hierarchy fits `SK_Mannequin`, scale 0.00%, bind pose 0.000 cm. Blender: `armature object 'root', 88 bones`. The "invalid bind poses" warning remains (§3). No "merge bone tree" error: the script now clears `_Gate` before importing. |

What this tells us:
- `ignore_leaf_bones=True` removes the last bone of every chain. It exists to strip Blender's own `_end` bones, but UE
  files have none, so it removed real bones: every chain end, and `root` along with them. How Blender's importer lost
  `root` with that option is not verified; with it off, `root` becomes the armature object and survives.
- Scale, axes, bone orientation and bind pose were right from run 1 on; the loss was only structural.
- The run 2 "cannot merge bone tree" error came from leftover `_Gate` assets; it did not come back after `_Gate` was
  cleared first.

## 5. Open items (none blocks the split graybox)
1. **Placeholder weights:** remove them in one gate run to see whether they are still needed now that the leaf bones
   survive. Keep them until that run passes.
2. **Bind-pose warning:** dump Blender's FBX (bind pose members, cluster list) to see which node fails
   `IsValidBindPose`. This is optional: §3 shows the warning is harmless while the export is in rest pose.

**For the real trainer model:** start from the mannequin skeleton imported into Blender with this recipe, export in
rest pose, and run the gate (`GRAYBOX_MODE = "gate"`) before any modeling depends on it. The gate checklist (§7) is
the self-check for every new model.

## 6. Conventions for trainer meshes (these hold regardless of the importer)
- **Skeleton:** `SK_Mannequin` (UE5 mannequin); every part is a leader-pose follower of the body, so parts must be on
  the same skeleton. Never let an import update `SK_Mannequin`'s reference pose.
- **Body material slots**, one per region, named exactly `Head`, `Body`, `Legs`, `Feet`
  (`UPTAppearanceSettings::RegionMaterialSlots`). An unsplit body (no region slots) is allowed; it is hidden whole
  when the worn outfits cover every region.
- **Outfit parts** have one material slot, `Outfit`, and UVs laid out so each region's faces sample their channel of
  the dye mask.
- **Outfit material:** an instance of `M_PT_Outfit`. The dye colors come from Custom Primitive Data (0/4/8/12 = Head,
  Body, Legs, Feet; 16 = skin), never from material parameters.
- **Dye mask:** one RGBA mask per outfit, **R = Head, G = Body, B = Legs, A = Feet**, linear, uncompressed
  (`TC_VectorDisplacementmap`), nearest filter, no mips. **Save masks as TGA, never PNG**: UE's PNG import refills
  the color of zero-alpha pixels (`FillZeroAlphaPNGData`, `EditorFactories.cpp`), which corrupts R/G/B wherever
  A = 0.
- **Naming:** `SKM_PT_Body_<M|F>`, `SKM_PT_<Outfit>_<M|F>`, `T_PT_<Outfit>_DyeMask`, `MI_PT_<Outfit>`.
- **Budget** (`docs/budgets.md`): 12,000–20,000 triangles for the sum of a trainer's parts, one 2048² atlas, merged
  on mobile (M10, was 12b). Art direction: `docs/gdd/arte.md` §4 (about 7 heads, clear color regions).

## 7. Gate checklist (`m1_appearance_assets.py`, `GRAYBOX_MODE = "gate"` or `"split"`)
1. The same bones as the source mesh (names and count; a subset of `SK_Mannequin` is fine).
2. The first bone is `root`.
3. The hierarchy fits `SK_Mannequin`: every bone exists there with the same local transform (0.1 cm, 0.5°).
4. Scale 1: bounds within 1% of the source.
5. Bind pose: world transforms within 0.1 cm and 0.5° of `SK_Mannequin`.
6. No "merge bone tree" or "incompatible skeleton" messages in the Output Log. The "invalid bind poses... time zero
   pose" warning is expected for Blender files and is fine **when checks 4 and 5 pass** (§3).
