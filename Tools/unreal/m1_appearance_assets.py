"""Stage 12a assets: graybox trainer bodies and outfits, the outfit master material, the appearance catalog (F13, ADR-007).

Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1_appearance_assets.py"
Needs the Stage 12a C++ built. Calls Blender headless (PT_BLENDER env var, or the default install path below).

GRAYBOX_MODE (below) picks the path. "split" (the default since gate run 3 passed): phases 1-6, the Blender-split
bodies and parts. "gate": phases 1-2 only. "whole_body": the Stage 12a fallback (no gate; the unsplit mannequins and
Unreal-side suit copies), kept in case a future Blender change fails the gate (docs/pipeline/trainer-fbx.md).

Phases (each logs PASS/FAIL or what it did; the script stops at the first failure):
  1. Export SKM_Manny_Simple / SKM_Quinn_Simple to Art/graybox/source/*.fbx (only if missing).
  2. Round-trip gate: Blender re-exports Manny unchanged; the result and the source file are both imported WITHOUT a
     skeleton into _Gate (so SK_Mannequin is never touched by a bad file). Checks: the same bones as the source mesh
     (a mesh may use a subset of SK_Mannequin), 'root' first, every bone in SK_Mannequin with the same local transform
     (hierarchy), bounds within 1%, world reference pose within 0.1 cm / 0.5 degrees. Any FAIL stops here (then the
     whole-body fallback, docs/pipeline/trainer-fbx.md).
  3. Split: deletes the whole-body leftovers once, then Blender cuts bodies with region material slots and graybox
     outfits, plus the TGA dye masks; imported onto SK_Mannequin (reference pose never updated).
  4. Textures, M_PT_Outfit (dye colors from Custom Primitive Data 0/4/8/12, skin 16) and its instances.
  5. Dye palette (Tools/unreal/data/dye_palette.csv, generated from the Tibia-like HSV grid if missing) and skin palette.
  6. Outfits, looks and DA_PT_AppearanceCatalog; BP_PTPlayerController.BodySelectClass.
Idempotent: assets are created once and re-configured on every run; Blender runs again only when its inputs changed.
The _Gate folder only holds the gate import (safe to delete; it is recreated on the next run).
"""
import colorsys
import csv
import math
import os
import subprocess

import unreal

PROJECT_DIR = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
ART_DIR = os.path.join(PROJECT_DIR, "Art", "graybox")
SOURCE_DIR = os.path.join(ART_DIR, "source")
ROUNDTRIP_DIR = os.path.join(ART_DIR, "roundtrip")
DATA_CSV_DIR = os.path.join(PROJECT_DIR, "Tools", "unreal", "data")
BLENDER = os.environ.get("PT_BLENDER", r"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe")
BLENDER_SCRIPT = os.path.join(PROJECT_DIR, "Tools", "blender", "split_mannequin_graybox.py")

SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MANNEQUINS = {"M": "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple", "F": "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"}

GRAYBOX_DIR = "/Game/TamerOnline/Characters/Trainer/Graybox"
GATE_DIR = f"{GRAYBOX_DIR}/_Gate"
MATERIAL_DIR = "/Game/TamerOnline/Characters/Trainer/Materials"
DATA_DIR = "/Game/TamerOnline/Data/Appearance"
MASTER_PATH = f"{MATERIAL_DIR}/M_PT_Outfit"
CATALOG_PATH = f"{DATA_DIR}/DA_PT_AppearanceCatalog"
CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"

WHITE_TEXTURE = "/Engine/EngineResources/WhiteSquareTexture"
DEFAULT_NORMAL = "/Engine/EngineMaterials/DefaultNormal"

REGIONS = ("Head", "Body", "Legs", "Feet")          # EPTAppearanceRegion order = mask R, G, B, A
SLOTS = ("Hair", "Hat", "Top", "Bottom", "Shoes", "Accessory")  # EPTOutfitSlot order
PARTS = ("Top", "Bottom", "Shoes", "Suit")

# "whole_body": the Stage 12a fallback, used while the Blender FBX round trip failed the gate
#   (docs/pipeline/trainer-fbx.md): the bodies are the unsplit mannequins and the graybox outfits are whole-body
#   copies made in Unreal, with a flat Body mask (PTDye Body recolors the whole outfit). No gate, no FBX: Blender
#   only writes the TGA masks.
# "split": the planned path (gate, then Blender-split bodies and parts). The gate passes since run 3 (2026-09-30).
# "gate": phases 1-2 only (export, round-trip gate), then stop. Nothing outside _Gate changes.
GRAYBOX_MODE = "split"

# Outfits: (asset name, id, slots, body regions it hides, dye regions, starter, mesh name prefix, material key).
# Ids are stable forever; 1-3 stay reserved for the split Top/Bottom/Shoes.
SPLIT_OUTFITS = (
    ("DA_PT_Outfit_Top", 1, ("Top",), ("Body",), ("Body",), True, "SKM_PT_Graybox_Top", "quadrants"),
    ("DA_PT_Outfit_Bottom", 2, ("Bottom",), ("Legs",), ("Legs",), True, "SKM_PT_Graybox_Bottom", "quadrants"),
    ("DA_PT_Outfit_Shoes", 3, ("Shoes",), ("Feet",), ("Feet",), True, "SKM_PT_Graybox_Shoes", "quadrants"),
    ("DA_PT_Outfit_Suit", 4, ("Top", "Bottom", "Shoes"), ("Body", "Legs", "Feet"), ("Body", "Legs", "Feet"), False, "SKM_PT_Graybox_Suit", "quadrants"),
)
WHOLE_BODY_OUTFITS = (
    ("DA_PT_Outfit_Suit", 4, ("Top", "Bottom", "Shoes"), REGIONS, ("Body",), True, "SKM_PT_Graybox_Suit", "suit"),
    ("DA_PT_Outfit_SuitAlt", 5, ("Top", "Bottom", "Shoes"), REGIONS, ("Body",), False, "SKM_PT_Graybox_Suit", "suit_alt"),  # the F16 stub
)
BODIES = ((1, "M", "Male"), (2, "F", "Female"))

# Palette: 7 rows x 19 columns (column 0 gray, then 18 hues 20 degrees apart), Tibia-like. Index = row * 19 + column.
PALETTE_ROWS = ((0.25, 1.0), (0.5, 1.0), (0.75, 1.0), (1.0, 1.0), (1.0, 0.75), (1.0, 0.5), (1.0, 0.25))
PALETTE_GRAYS = (1.0, 0.83, 0.67, 0.5, 0.33, 0.17, 0.0)
DEFAULT_DYE = (98, 88, 95, 117)  # Head brown, Body blue, Legs dark gray, Feet dark brown
DEFAULT_SKIN = 2

GATE_BOUNDS_TOLERANCE = 0.01   # 1%
GATE_POSITION_TOLERANCE = 0.1  # cm
GATE_ROTATION_TOLERANCE = 0.5  # degrees

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def warn(msg):
    unreal.log_warning(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def split(path):
    return path.rsplit("/", 1)


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def newer_than(outputs, inputs):
    """True if every output exists and is newer than every input."""
    if not all(os.path.isfile(p) for p in outputs):
        return False
    oldest_output = min(os.path.getmtime(p) for p in outputs)
    return all(os.path.getmtime(p) <= oldest_output for p in inputs if os.path.isfile(p))


# --- 1. Mannequin FBX -----------------------------------------------------------------------------------------------
def export_mannequins():
    os.makedirs(SOURCE_DIR, exist_ok=True)
    paths = {}
    for tag, asset_path in MANNEQUINS.items():
        out = os.path.join(SOURCE_DIR, f"{split(asset_path)[1]}.fbx")
        paths[tag] = out
        if os.path.isfile(out):
            continue
        mesh = load(asset_path)
        if mesh is None:
            raise StageFailed(f"{asset_path} not found")
        options = unreal.FbxExportOption()
        options.set_editor_property("ascii", False)
        options.set_editor_property("level_of_detail", False)
        options.set_editor_property("export_morph_targets", False)
        options.set_editor_property("vertex_color", True)
        task = unreal.AssetExportTask()
        task.set_editor_property("object", mesh)
        task.set_editor_property("filename", out)
        task.set_editor_property("exporter", unreal.SkeletalMeshExporterFBX())
        task.set_editor_property("options", options)
        task.set_editor_property("automated", True)
        task.set_editor_property("prompt", False)
        task.set_editor_property("replace_identical", True)
        if not unreal.Exporter.run_asset_export_task(task) or not os.path.isfile(out):
            raise StageFailed(f"export of {asset_path} to {out} failed")
        log(f"exported {asset_path} -> {out}")
    return paths


# --- Blender ------------------------------------------------------------------------------------------------------
def run_blender(mode, out_dir, source_fbx=None, tag=None):
    if not os.path.isfile(BLENDER):
        raise StageFailed(f"Blender not found at {BLENDER} (set PT_BLENDER)")
    command = [BLENDER, "--background", "--factory-startup", "--python", BLENDER_SCRIPT, "--", "--mode", mode, "--out-dir", out_dir]
    if source_fbx:
        command += ["--input", source_fbx, "--tag", tag]
    tag = tag or ""
    log(f"Blender: {mode} {tag}")
    result = subprocess.run(command, capture_output=True, text=True, timeout=600)
    for line in (result.stdout or "").splitlines():
        if line.startswith("[PT]"):
            log(f"  blender {line[5:]}")
    if result.returncode != 0:
        tail = "\n".join(((result.stdout or "") + (result.stderr or "")).splitlines()[-25:])
        raise StageFailed(f"Blender {mode} {tag} failed (exit {result.returncode}):\n{tail}")


# --- Import -------------------------------------------------------------------------------------------------------
def import_skeletal(fbx_path, dest_dir, name, skeleton):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("create_physics_asset", False)
    if skeleton is not None:
        ui.set_editor_property("skeleton", skeleton)
    mesh_data = ui.get_editor_property("skeletal_mesh_import_data")
    mesh_data.set_editor_property("import_morph_targets", False)
    mesh_data.set_editor_property("update_skeleton_reference_pose", False)  # never change SK_Mannequin's pose

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx_path)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", ui)
    asset_tools.import_asset_tasks([task])
    mesh = load(f"{dest_dir}/{name}")
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise StageFailed(f"import of {fbx_path} as {dest_dir}/{name} failed (see the Output Log / Message Log)")
    return mesh


def import_texture(path, dest_dir, name):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    asset_tools.import_asset_tasks([task])
    texture = load(f"{dest_dir}/{name}")
    if texture is None:
        raise StageFailed(f"import of {path} failed")
    # A mask: linear, uncompressed RGBA (4 exact channels), no filtering between quadrants, no mips.
    texture.set_editor_property("srgb", False)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
    texture.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("never_stream", True)
    eal.save_asset(f"{dest_dir}/{name}", only_if_is_dirty=False)
    return texture


# --- 2. Gate --------------------------------------------------------------------------------------------------------
def reference_pose(skeleton):
    """Bone names in order, and each bone's reference transform in world and in local (parent) space."""
    pose = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
    names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(pose)]
    world = {n: unreal.AnimPoseExtensions.get_ref_bone_pose(pose, n, unreal.AnimPoseSpaces.WORLD) for n in names}
    local = {n: unreal.AnimPoseExtensions.get_ref_bone_pose(pose, n, unreal.AnimPoseSpaces.LOCAL) for n in names}
    return names, world, local


def worst_difference(names, a_poses, b_poses):
    worst_pos, worst_rot, worst_bone = 0.0, 0.0, ""
    for name in names:
        a, b = a_poses[name], b_poses[name]
        pos = (a.translation - b.translation).length()
        rot = angle_degrees(a.rotation, b.rotation)
        if pos > worst_pos or rot > worst_rot:
            worst_bone = name
        worst_pos, worst_rot = max(worst_pos, pos), max(worst_rot, rot)
    return worst_pos, worst_rot, worst_bone


def angle_degrees(a, b):
    dot = abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)
    return math.degrees(2.0 * math.acos(min(1.0, dot)))


def run_gate(source_fbx):
    os.makedirs(ROUNDTRIP_DIR, exist_ok=True)
    roundtrip_fbx = os.path.join(ROUNDTRIP_DIR, "SKM_RT_M.fbx")
    if not newer_than([roundtrip_fbx], [source_fbx, BLENDER_SCRIPT]):
        run_blender("roundtrip", ROUNDTRIP_DIR, source_fbx, "M")
    # Fresh imports only: re-importing onto an old gate mesh could reuse (and merge into) its old skeleton.
    if eal.does_directory_exist(GATE_DIR):
        eal.delete_directory(GATE_DIR)
        log(f"cleared {GATE_DIR} (gate imports only)")
    gate_mesh = import_skeletal(roundtrip_fbx, GATE_DIR, "SKM_RT_M", None)
    # The same source file imported the same way, without Blender: the bones the mesh really has. A mesh may use a
    # subset of its skeleton (SKM_Manny_Simple uses fewer bones than SK_Mannequin's 161).
    source_mesh = import_skeletal(source_fbx, GATE_DIR, "SKM_SRC_M", None)

    checks = []
    ref_names, ref_world, ref_local = reference_pose(load(SKELETON))
    src_names, _, _ = reference_pose(source_mesh.get_editor_property("skeleton"))
    gate_names, gate_world, gate_local = reference_pose(gate_mesh.get_editor_property("skeleton"))

    missing = [n for n in src_names if n not in gate_names]
    extra = [n for n in gate_names if n not in src_names]
    checks.append(("same bones as the source mesh", not missing and not extra,
                   f"{len(gate_names)} vs {len(src_names)} bones; missing {missing}; extra {extra}"))
    checks.append(("no extra root (first bone is 'root')", bool(gate_names) and gate_names[0] == "root",
                   f"first bone '{gate_names[0] if gate_names else None}'"))
    unknown = [n for n in gate_names if n not in ref_names]
    common = [n for n in gate_names if n in ref_names]
    local_pos, local_rot, local_bone = worst_difference(common, ref_local, gate_local)
    checks.append(("hierarchy fits SK_Mannequin (every bone exists there, same local transform)",
                   not unknown and local_pos <= GATE_POSITION_TOLERANCE and local_rot <= GATE_ROTATION_TOLERANCE,
                   f"unknown bones {unknown}; worst local {local_pos:.3f} cm / {local_rot:.3f} deg (e.g. {local_bone})"))

    source_extent = load(MANNEQUINS["M"]).get_bounds().box_extent
    gate_extent = gate_mesh.get_bounds().box_extent
    worst = max(abs(g - s) / max(abs(s), 1e-3) for g, s in ((gate_extent.x, source_extent.x),
                (gate_extent.y, source_extent.y), (gate_extent.z, source_extent.z)))
    checks.append(("scale 1 (bounds within 1%)", worst <= GATE_BOUNDS_TOLERANCE,
                   f"extent {gate_extent} vs {source_extent} (worst {worst:.2%})"))

    worst_pos, worst_rot, worst_bone = worst_difference(common, ref_world, gate_world)
    checks.append(("bind pose matches (0.1 cm, 0.5 deg)",
                   worst_pos <= GATE_POSITION_TOLERANCE and worst_rot <= GATE_ROTATION_TOLERANCE,
                   f"worst {worst_pos:.3f} cm / {worst_rot:.3f} deg (e.g. {worst_bone})"))

    passed = True
    for label, ok, detail in checks:
        (log if ok else error)(f"GATE {'PASS' if ok else 'FAIL'}: {label} - {detail}")
        passed = passed and ok
    if not passed:
        raise StageFailed("round-trip gate failed: SK_Mannequin was not touched. Next: one fix attempt on the Blender "
                          "settings, else the whole-body fallback (docs/pipeline/trainer-fbx.md)")
    log("GATE PASS: the Blender round trip keeps SK_Mannequin's skeleton, scale and bind pose")


# --- 3. Split -------------------------------------------------------------------------------------------------------
# What the whole-body graybox left behind (outfit id 5 is retired with it, never reused).
WHOLE_BODY_LEFTOVERS = (f"{DATA_DIR}/DA_PT_Outfit_SuitAlt", f"{GRAYBOX_DIR}/MI_PT_Graybox_Suit",
                        f"{GRAYBOX_DIR}/MI_PT_Graybox_SuitAlt", f"{GRAYBOX_DIR}/T_PT_Graybox_DyeMask_Body")


def delete_whole_body_leftovers():
    """Split parts have one 'Outfit' slot; a Suit mesh with other slots is the whole-body mannequin copy."""
    doomed = [p for p in WHOLE_BODY_LEFTOVERS if eal.does_asset_exist(p)]
    for _, tag, _ in BODIES:
        path = f"{GRAYBOX_DIR}/SKM_PT_Graybox_Suit_{tag}"
        mesh = load(path)
        if mesh is not None:
            slots = [str(m.get_editor_property("material_slot_name")) for m in mesh.get_editor_property("materials")]
            if slots != ["Outfit"]:
                doomed.append(path)
    for path in doomed:
        if eal.delete_asset(path):
            log(f"deleted whole-body leftover {path}")
        else:
            warn(f"could not delete {path} (in use?); delete it with the editor closed")


def split_and_import(sources):
    skeleton = load(SKELETON)
    meshes = {}
    for tag, source_fbx in sources.items():
        names = [f"SKM_PT_Body_{tag}"] + [f"SKM_PT_Graybox_{p}_{tag}" for p in PARTS]
        outputs = [os.path.join(ART_DIR, f"{n}.fbx") for n in names]
        outputs += [os.path.join(ART_DIR, "T_PT_Graybox_DyeMask.tga"), os.path.join(ART_DIR, "T_PT_DyeMask_None.tga")]
        if not newer_than(outputs, [source_fbx, BLENDER_SCRIPT]):
            run_blender("split", ART_DIR, source_fbx, tag)
        for name in names:
            meshes[name] = import_skeletal(os.path.join(ART_DIR, f"{name}.fbx"), GRAYBOX_DIR, name, skeleton)
            log(f"imported {GRAYBOX_DIR}/{name}")
        body = meshes[f"SKM_PT_Body_{tag}"]
        slots = [str(m.get_editor_property("material_slot_name")) for m in body.get_editor_property("materials")]
        missing = [r for r in REGIONS if r not in slots]
        if missing:
            raise StageFailed(f"SKM_PT_Body_{tag} has material slots {slots}; missing {missing}")
    return meshes


# --- 4. Materials ---------------------------------------------------------------------------------------------------
def build_master(mask_none):
    folder, name = split(MASTER_PATH)
    material = load(MASTER_PATH)
    if material is None:
        material = asset_tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
        log(f"created {MASTER_PATH}")
    mel.delete_all_material_expressions(material)

    def expr(cls, x, y):
        return mel.create_material_expression(material, cls, x, y)

    def texture_param(param, texture, sampler, x, y):
        node = expr(unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        node.set_editor_property("parameter_name", param)
        node.set_editor_property("texture", texture)
        node.set_editor_property("sampler_type", sampler)
        return node

    def vector_param(param, x, y, default=None, cpd_index=None):
        node = expr(unreal.MaterialExpressionVectorParameter, x, y)
        node.set_editor_property("parameter_name", param)
        if default is not None:
            node.set_editor_property("default_value", default)
        if cpd_index is not None:
            node.set_editor_property("use_custom_primitive_data", True)
            node.set_editor_property("primitive_data_index", cpd_index)
        return node

    def scalar_param(param, value, x, y):
        node = expr(unreal.MaterialExpressionScalarParameter, x, y)
        node.set_editor_property("parameter_name", param)
        node.set_editor_property("default_value", value)
        return node

    def multiply(a, a_out, b, b_out, x, y):
        node = expr(unreal.MaterialExpressionMultiply, x, y)
        mel.connect_material_expressions(a, a_out, node, "A")
        mel.connect_material_expressions(b, b_out, node, "B")
        return node

    base_tex = texture_param("BaseColorTex", eal.load_asset(WHITE_TEXTURE), unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -1600, -400)
    tint = vector_param("AlbedoTint", -1600, -150, default=unreal.LinearColor(0.8, 0.8, 0.8, 1.0))
    albedo = multiply(base_tex, "RGB", tint, "", -1300, -300)

    # Skin: albedo x lerp(1, SkinColor, SkinAmount). SkinColor comes from Custom Primitive Data (index 16).
    skin = vector_param("SkinColor", -1600, 50, cpd_index=16)
    skin_amount = scalar_param("SkinAmount", 0.0, -1600, 250)
    skin_lerp = expr(unreal.MaterialExpressionLinearInterpolate, -1300, 100)
    skin_lerp.set_editor_property("const_a", 1.0)
    mel.connect_material_expressions(skin, "", skin_lerp, "B")
    mel.connect_material_expressions(skin_amount, "", skin_lerp, "Alpha")
    previous = multiply(albedo, "", skin_lerp, "", -1050, -200)

    # Dye: for each region, lerp toward albedo x Dye<Region> by the mask channel. Colors from CPD 0/4/8/12.
    mask = texture_param("DyeMask", mask_none, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, -1300, 400)
    for index, (region, channel) in enumerate(zip(REGIONS, ("R", "G", "B", "A"))):
        x = -800 + index * 250
        dye = vector_param(f"Dye{region}", x, 500, cpd_index=index * 4)
        dyed = multiply(albedo, "", dye, "", x, 300)
        lerp = expr(unreal.MaterialExpressionLinearInterpolate, x + 120, -100)
        mel.connect_material_expressions(previous, "", lerp, "A")
        mel.connect_material_expressions(dyed, "", lerp, "B")
        mel.connect_material_expressions(mask, channel, lerp, "Alpha")
        previous = lerp
    mel.connect_material_property(previous, "", unreal.MaterialProperty.MP_BASE_COLOR)

    mel.connect_material_property(scalar_param("Roughness", 0.8, 200, 150), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(scalar_param("Metallic", 0.0, 200, 250), "", unreal.MaterialProperty.MP_METALLIC)
    normal = texture_param("NormalTex", eal.load_asset(DEFAULT_NORMAL), unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 200, 400)
    mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)

    material.set_editor_property("used_with_skeletal_mesh", True)
    mel.recompile_material(material)
    eal.save_asset(MASTER_PATH, only_if_is_dirty=False)
    log(f"{MASTER_PATH}: dye from CPD 0/4/8/12, skin from CPD 16, mask channels R/G/B/A = Head/Body/Legs/Feet")
    return material


def build_instance(path, parent, scalars=None, vectors=None, textures=None):
    folder, name = split(path)
    instance = load(path)
    if instance is None:
        instance = asset_tools.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        log(f"created {path}")
    mel.set_material_instance_parent(instance, parent)
    for key, value in (scalars or {}).items():
        mel.set_material_instance_scalar_parameter_value(instance, key, value)
    for key, value in (vectors or {}).items():
        mel.set_material_instance_vector_parameter_value(instance, key, value)
    for key, value in (textures or {}).items():
        mel.set_material_instance_texture_parameter_value(instance, key, value)
    mel.update_material_instance(instance)
    eal.save_asset(path, only_if_is_dirty=False)
    return instance


# --- 5. Palettes ----------------------------------------------------------------------------------------------------
def srgb_to_linear(c):
    c = c / 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def ensure_dye_palette_csv(path):
    if os.path.isfile(path):
        return
    with open(path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(["---", "Index", "R", "G", "B"])
        for row, (saturation, value) in enumerate(PALETTE_ROWS):
            for column in range(19):
                index = row * 19 + column
                if column == 0:
                    rgb = (PALETTE_GRAYS[row],) * 3
                else:
                    rgb = colorsys.hsv_to_rgb((column - 1) * 20 / 360.0, saturation, value)
                writer.writerow([index, index] + [int(round(c * 255)) for c in rgb])
    log(f"wrote {path} (133 colors; commit it: it is the palette's source of truth)")


def read_palette(path):
    colors = []
    with open(path, newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            index = int(row["Index"])
            if index != len(colors):
                raise StageFailed(f"{path}: indices must be 0..n-1 in order (found {index} at {len(colors)})")
            colors.append(unreal.LinearColor(srgb_to_linear(int(row["R"])), srgb_to_linear(int(row["G"])), srgb_to_linear(int(row["B"])), 1.0))
    if not 0 < len(colors) <= 255:
        raise StageFailed(f"{path}: {len(colors)} colors; 1..255 allowed")
    return colors


# --- 6. Data --------------------------------------------------------------------------------------------------------
def data_asset(path, cls):
    asset = load(path)
    if asset is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", cls)
        folder, name = split(path)
        asset = asset_tools.create_asset(name, folder, cls, factory)
        if asset is None:
            raise StageFailed(f"could not create {path}")
        log(f"created {path}")
    return asset


def body_mesh(body_id, mesh):
    entry = unreal.PTBodyMesh()
    entry.set_editor_property("body_id", body_id)
    entry.set_editor_property("mesh", mesh)
    return entry


def bits(names, order):
    return sum(1 << order.index(n) for n in names)


def build_outfits(specs, meshes, materials):
    outfits = []
    for asset_name, outfit_id, slots, hides, dye_regions, starter, mesh_prefix, material_key in specs:
        path = f"{DATA_DIR}/{asset_name}"
        outfit = data_asset(path, unreal.PTOutfitDefinition)
        outfit.set_editor_property("outfit_id", outfit_id)
        outfit.set_editor_property("display_name", f"Graybox {asset_name.rsplit('_', 1)[1]}")
        outfit.set_editor_property("slots", bits(slots, SLOTS))
        outfit.set_editor_property("hides_body_regions", bits(hides, REGIONS))
        outfit.set_editor_property("dye_regions", bits(dye_regions, REGIONS))
        outfit.set_editor_property("starter", starter)
        outfit.set_editor_property("meshes", [body_mesh(body_id, meshes[f"{mesh_prefix}_{tag}"]) for body_id, tag, _ in BODIES])
        outfit.set_editor_property("material", materials[material_key])
        eal.save_asset(path, only_if_is_dirty=False)
        outfits.append(outfit)
        log(f"{asset_name}: id {outfit_id}, slots {'+'.join(slots)}, {'starter' if starter else 'not starter'}")
    return outfits


def whole_body_meshes():
    """The fallback: the mannequins are the bodies; each suit is an Unreal-side copy (same skeleton, no FBX)."""
    meshes = {}
    for _, tag, _ in BODIES:
        source = MANNEQUINS[tag]
        if load(source) is None:
            raise StageFailed(f"{source} not found")
        meshes[f"SKM_PT_Body_{tag}"] = load(source)
        copy_path = f"{GRAYBOX_DIR}/SKM_PT_Graybox_Suit_{tag}"
        copy = load(copy_path)
        if copy is None:
            copy = eal.duplicate_asset(source, copy_path)
            if copy is None:
                raise StageFailed(f"could not copy {source} to {copy_path}")
            log(f"copied {source} -> {copy_path}")
        meshes[f"SKM_PT_Graybox_Suit_{tag}"] = copy
    return meshes


def write_masks():
    outputs = [os.path.join(ART_DIR, n) for n in ("T_PT_DyeMask_None.tga", "T_PT_Graybox_DyeMask.tga", "T_PT_Graybox_DyeMask_Body.tga")]
    if not newer_than(outputs, [BLENDER_SCRIPT]):
        run_blender("masks", ART_DIR)


def build_look(asset_name, look_id, layer, display_name, material, scale):
    path = f"{DATA_DIR}/{asset_name}"
    look = data_asset(path, unreal.PTLookDefinition)
    look.set_editor_property("look_id", look_id)
    look.set_editor_property("display_name", display_name)
    look.set_editor_property("allowed_layer", layer)
    look.set_editor_property("meshes", [])  # keeps the body mesh: only material and scale change
    look.set_editor_property("material", material)
    look.set_editor_property("visual_scale", scale)
    eal.save_asset(path, only_if_is_dirty=False)
    log(f"{asset_name}: id {look_id}, scale {scale}")
    return look


def build_catalog(meshes, skin_material, outfits, starters, looks, dye, skin):
    catalog = data_asset(CATALOG_PATH, unreal.PTAppearanceCatalog)
    bodies = []
    for body_id, tag, display_name in BODIES:
        entry = unreal.PTBodyEntry()
        entry.set_editor_property("body_id", body_id)
        entry.set_editor_property("display_name", display_name)
        entry.set_editor_property("mesh", meshes[f"SKM_PT_Body_{tag}"])
        entry.set_editor_property("skin_material", skin_material)
        entry.set_editor_property("starter_outfits", starters)
        bodies.append(entry)
    catalog.set_editor_property("bodies", bodies)
    catalog.set_editor_property("default_body_id", 1)
    catalog.set_editor_property("outfits", outfits)
    catalog.set_editor_property("looks", looks)
    catalog.set_editor_property("dye_palette", dye)
    catalog.set_editor_property("skin_palette", skin)
    catalog.set_editor_property("default_dye", list(DEFAULT_DYE))
    catalog.set_editor_property("default_skin_tone", DEFAULT_SKIN)
    eal.save_asset(CATALOG_PATH, only_if_is_dirty=False)
    log(f"{CATALOG_PATH}: {len(bodies)} bodies, {len(outfits)} outfits, {len(looks)} looks, {len(dye)} dye colors, {len(skin)} skin tones")
    return catalog


def wire_controller():
    bp = load(CONTROLLER_BP)
    widget_class = unreal.load_class(None, "/Script/PTUI.PTBodySelectWidget")
    if bp is None or widget_class is None:
        raise StageFailed("BP_PTPlayerController or PTBodySelectWidget not found; build the Stage 12a C++ and restart the editor")
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("body_select_class", widget_class)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log("BP_PTPlayerController.BodySelectClass = PTBodySelectWidget")


def check_settings():
    settings_class = unreal.load_class(None, "/Script/PTGameplay.PTAppearanceSettings")
    if settings_class is None:
        warn("PTAppearanceSettings not found; build the C++ and restart the editor")
        return
    settings = unreal.get_default_object(settings_class)
    for cpp_property, expected in (("Catalog", CATALOG_PATH), ("OutfitMasterMaterial", MASTER_PATH)):
        value = settings.get_editor_property(cpp_property)
        expected_full = f"{expected}.{split(expected)[1]}"
        if value is None or value.get_path_name() != expected_full:
            warn(f"PTAppearanceSettings.{cpp_property} is {value.get_path_name() if value else 'empty'}; expected {expected_full} (DefaultGame.ini)")


def main():
    try:
        log(f"graybox mode: {GRAYBOX_MODE}")
        if GRAYBOX_MODE == "gate":
            run_gate(export_mannequins()["M"])
            log("gate-only run done: nothing outside _Gate was changed")
            return
        if GRAYBOX_MODE == "split":
            sources = export_mannequins()
            run_gate(sources["M"])
            delete_whole_body_leftovers()
            meshes = split_and_import(sources)  # also writes the masks
        else:
            write_masks()
            meshes = whole_body_meshes()

        mask_none = import_texture(os.path.join(ART_DIR, "T_PT_DyeMask_None.tga"), MATERIAL_DIR, "T_PT_DyeMask_None")
        master = build_master(mask_none)
        skin_material = build_instance(f"{MATERIAL_DIR}/MI_PT_Body_Skin", master, scalars={"SkinAmount": 1.0})
        materials = {}
        if GRAYBOX_MODE == "split":
            quadrants = import_texture(os.path.join(ART_DIR, "T_PT_Graybox_DyeMask.tga"), GRAYBOX_DIR, "T_PT_Graybox_DyeMask")
            materials["quadrants"] = build_instance(f"{GRAYBOX_DIR}/MI_PT_Graybox_Outfit", master,
                                                    scalars={"SkinAmount": 0.0}, textures={"DyeMask": quadrants})
            specs = SPLIT_OUTFITS
        else:
            body_mask = import_texture(os.path.join(ART_DIR, "T_PT_Graybox_DyeMask_Body.tga"), GRAYBOX_DIR, "T_PT_Graybox_DyeMask_Body")
            materials["suit"] = build_instance(f"{GRAYBOX_DIR}/MI_PT_Graybox_Suit", master,
                                               scalars={"SkinAmount": 0.0, "Roughness": 0.85}, textures={"DyeMask": body_mask})
            materials["suit_alt"] = build_instance(f"{GRAYBOX_DIR}/MI_PT_Graybox_SuitAlt", master,
                                                   scalars={"SkinAmount": 0.0, "Roughness": 0.35},
                                                   vectors={"AlbedoTint": unreal.LinearColor(1.0, 1.0, 1.0, 1.0)},
                                                   textures={"DyeMask": body_mask})
            specs = WHOLE_BODY_OUTFITS
        giant_material = build_instance(f"{GRAYBOX_DIR}/MI_PT_Look_Test_Giant", master,
                                        scalars={"SkinAmount": 0.0}, vectors={"AlbedoTint": unreal.LinearColor(0.9, 0.45, 0.25, 1.0)})
        diving_material = build_instance(f"{GRAYBOX_DIR}/MI_PT_Look_Test_Diving", master,
                                         scalars={"SkinAmount": 0.0}, vectors={"AlbedoTint": unreal.LinearColor(0.05, 0.5, 0.6, 1.0)})

        dye_csv = os.path.join(DATA_CSV_DIR, "dye_palette.csv")
        ensure_dye_palette_csv(dye_csv)
        dye = read_palette(dye_csv)
        skin = read_palette(os.path.join(DATA_CSV_DIR, "skin_palette.csv"))

        outfits = build_outfits(specs, meshes, materials)
        starters = [o for o in outfits if o.get_editor_property("starter")]
        looks = [build_look("DA_PT_Look_Test_Giant", 1, unreal.PTAppearanceLayer.TRANSFORM, "Giant (test)", giant_material, 1.3),
                 build_look("DA_PT_Look_Test_Diving", 2, unreal.PTAppearanceLayer.ZONE, "Diving suit (test)", diving_material, 1.0)]
        build_catalog(meshes, skin_material, outfits, starters, looks, dye, skin)
        wire_controller()
        check_settings()
        log("Stage 12a appearance assets done. Next: right-click DA_PT_AppearanceCatalog > Asset Actions > Validate")
    except StageFailed as failure:
        error(str(failure))
        error("Stage 12a appearance assets stopped")


main()
