"""Graybox trainer parts from the UE mannequin (Stage 12a, F13; docs/pipeline/trainer-fbx.md).

Headless, run by Tools/unreal/m1_appearance_assets.py (or by hand):
  blender --background --factory-startup --python Tools/blender/split_mannequin_graybox.py -- \
      --mode roundtrip|split --input <mannequin.fbx> --out-dir <dir> --tag M|F
  blender ... -- --mode masks --out-dir <dir>

STATUS (2026-09-30): the round trip passes the Unreal gate (run 3, ignore_leaf_bones=False; docs/pipeline/trainer-fbx.md).
The settings below are that recipe: change one at a time, and re-run the gate after any change.

masks:     only the TGA dye masks (no FBX): T_PT_DyeMask_None, T_PT_Graybox_DyeMask (quadrants),
           T_PT_Graybox_DyeMask_Body (all G: the whole outfit is the Body region).

roundtrip: import the UE-exported mannequin and export it again unchanged (SKM_RT_<tag>.fbx). The Unreal script imports
           that file and compares skeleton, scale and bind pose with SK_Mannequin (the gate) before anything depends on it.
split:     SKM_PT_Body_<tag>.fbx: the whole body with one material slot per region (Head, Body, Legs, Feet), so the
           game can hide what an outfit covers.
           SKM_PT_Graybox_<Part>_<tag>.fbx: graybox outfits cut from the same vertices (Top, Bottom, Shoes, Suit),
           re-UV'd so each region's faces sit in one quadrant of T_PT_Graybox_DyeMask.
           T_PT_Graybox_DyeMask.tga (quadrants R/G/B/A = Head/Body/Legs/Feet) and T_PT_DyeMask_None.tga (all zero).
           Masks are TGA, not PNG: UE's PNG import refills zero-alpha pixels and would corrupt the A channel.

All FBX settings are the constants below; keep docs/pipeline/trainer-fbx.md in sync when one changes.
"""
import argparse
import os
import sys

import addon_utils
import bmesh
import bpy

# --- Settings (the pipeline recipe) --------------------------------------------------------------------------------
SCENE_UNIT_SCALE = 0.01  # Blender scene in centimeters, like UE: no 0.01 / 100 object scales on the way in or out.

IMPORT_OPTIONS = dict(
    global_scale=1.0,
    use_custom_normals=True,
    use_anim=False,
    ignore_leaf_bones=False,           # True drops the last bone of every chain (meant for Blender's _end bones);
                                       # UE files have none, and True lost root + every chain end (gate runs 1-2)
    automatic_bone_orientation=False,  # keep bone rolls exactly as UE wrote them
    primary_bone_axis="Y",
    secondary_bone_axis="X",
)

EXPORT_OPTIONS = dict(
    use_selection=True,
    object_types={"ARMATURE", "MESH"},
    global_scale=1.0,
    apply_unit_scale=True,
    apply_scale_options="FBX_SCALE_NONE",
    axis_forward="-Z",
    axis_up="Y",
    use_mesh_modifiers=False,
    mesh_smooth_type="FACE",           # smoothing groups: no "no smoothing group" warnings in UE
    add_leaf_bones=False,              # no extra bones: must match SK_Mannequin exactly
    use_armature_deform_only=False,    # keep the IK bones (unweighted but part of SK_Mannequin)
    primary_bone_axis="Y",
    secondary_bone_axis="X",
    armature_nodetype="NULL",
    bake_anim=False,
    path_mode="AUTO",
    embed_textures=False,
)

# The armature object is written as the FBX null above the bones, and UE makes that null the skeleton root
# (UfbxScene.cpp FindSkeletonRoot climbs through nulls unless one is Blender's "armature"). So the object is named
# "root", like SK_Mannequin's root bone, and the "root" bone Blender imports is removed: its children keep their
# rest pose and hang from the object. Naming the object "Armature" instead made UE drop root (gate run 1).
# Since ignore_leaf_bones=False (gate run 3), Blender itself makes the FBX root node the armature object (named "root",
# 88 bones under it), so there is no root bone left to remove; UE gets root back from the object (89 bones, PASS).
ARMATURE_NAME = "root"
ROOT_BONE = "root"

# Blender writes a skin cluster and a bind pose only for bones with weights; UE warns about the others ("invalid bind
# poses") and dropped them (gate run 1: 66 of 75 bones). Every unweighted bone gets this weight on its nearest vertex:
# enough to be written, too small to survive UE's weight quantization, so deformation doesn't change.
PLACEHOLDER_WEIGHT = 0.001

REGIONS = ("Head", "Body", "Legs", "Feet")
# Bone name prefix -> region (first match wins). Everything else (spine, clavicles, arms, hands, twist bones) is Body.
REGION_PREFIXES = (
    ("Head", ("head", "neck")),
    ("Feet", ("foot", "ball", "ik_foot")),
    ("Legs", ("pelvis", "thigh", "calf")),
)

PARTS = {
    "Top": ("Body",),
    "Bottom": ("Legs",),
    "Shoes": ("Feet",),
    "Suit": ("Body", "Legs", "Feet"),  # one mesh occupying three slots
}

# Quadrant origin (u, v) of each region in Blender UV space (v up). Must match the mask image below.
QUADRANTS = {"Head": (0.0, 0.5), "Body": (0.5, 0.5), "Legs": (0.0, 0.0), "Feet": (0.5, 0.0)}
QUADRANT_MARGIN = 0.02
MASK_SIZE = 64


def log(message):
    print(f"[PT] {message}", flush=True)


def fail(message):
    print(f"[PT] ERROR: {message}", flush=True)
    sys.exit(1)


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", choices=("roundtrip", "split", "masks"), required=True)
    parser.add_argument("--input", default="")
    parser.add_argument("--out-dir", required=True)
    parser.add_argument("--tag", default="")
    args = parser.parse_args(argv)
    if args.mode != "masks" and (not args.input or not args.tag):
        fail(f"--input and --tag are required for --mode {args.mode}")
    return args


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = SCENE_UNIT_SCALE
    addon_utils.enable("io_scene_fbx", default_set=True)


def import_mannequin(path):
    if not os.path.isfile(path):
        fail(f"input not found: {path}")
    bpy.ops.import_scene.fbx(filepath=path, **IMPORT_OPTIONS)
    armatures = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"]
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if len(armatures) != 1 or not meshes:
        fail(f"expected 1 armature and at least 1 mesh, got {len(armatures)} armatures and {len(meshes)} meshes")
    armature = armatures[0]
    log(f"armature object '{armature.name}', {len(armature.data.bones)} bones, first bones "
        f"{[b.name for b in armature.data.bones if b.parent is None]}")
    armature.name = ARMATURE_NAME
    armature.data.name = ARMATURE_NAME
    if len(meshes) > 1:
        # Only LOD0 is exported by the Unreal script; join anything else into one mesh.
        bpy.ops.object.select_all(action="DESELECT")
        for mesh in meshes:
            mesh.select_set(True)
        bpy.context.view_layer.objects.active = meshes[0]
        bpy.ops.object.join()
    mesh = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
    remove_root_bone(armature)
    add_placeholder_weights(armature, mesh)
    log(f"prepared {os.path.basename(path)}: {len(armature.data.bones)} bones under object '{armature.name}', "
        f"{len(mesh.data.polygons)} faces, armature scale {tuple(round(s, 4) for s in armature.scale)}, "
        f"dims {tuple(round(d, 1) for d in mesh.dimensions)}")
    return armature, mesh


def remove_root_bone(armature):
    """The object stands in for the root bone (see ARMATURE_NAME). Its children keep their rest pose."""
    if ROOT_BONE not in armature.data.bones:
        log(f"no '{ROOT_BONE}' bone in Blender (the importer made the FBX root the object)")
        return
    bpy.ops.object.select_all(action="DESELECT")
    armature.select_set(True)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.object.mode_set(mode="EDIT")
    edit_bones = armature.data.edit_bones
    root = edit_bones[ROOT_BONE]
    children = [b.name for b in root.children]
    edit_bones.remove(root)
    bpy.ops.object.mode_set(mode="OBJECT")
    log(f"removed the '{ROOT_BONE}' bone; the object '{armature.name}' is the root now (children {children})")


def add_placeholder_weights(armature, mesh):
    """Gives every unweighted bone a negligible weight so Blender writes its cluster and bind pose."""
    weighted = set()
    for vertex in mesh.data.vertices:
        for group in vertex.groups:
            if group.weight > 0.0:
                weighted.add(mesh.vertex_groups[group.group].name)
    padded = []
    world_vertices = [mesh.matrix_world @ v.co for v in mesh.data.vertices]
    for bone in armature.data.bones:
        bone.use_deform = True
        if bone.name in weighted:
            continue
        head = armature.matrix_world @ bone.head_local
        nearest = min(range(len(world_vertices)), key=lambda i: (world_vertices[i] - head).length_squared)
        group = mesh.vertex_groups.get(bone.name) or mesh.vertex_groups.new(name=bone.name)
        group.add([nearest], PLACEHOLDER_WEIGHT, "REPLACE")
        padded.append(bone.name)
    log(f"placeholder weight on {len(padded)} unweighted bones: {padded}")


def export(path, armature, mesh):
    bpy.ops.object.select_all(action="DESELECT")
    armature.select_set(True)
    mesh.select_set(True)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.export_scene.fbx(filepath=path, **EXPORT_OPTIONS)
    log(f"wrote {path}")


def bone_region(bone_name):
    name = bone_name.lower()
    for region, prefixes in REGION_PREFIXES:
        if name.startswith(prefixes):
            return region
    return "Body"


def face_regions(mesh):
    """Region of every face: the majority region of its vertices, each vertex going to its heaviest bone."""
    group_region = {g.index: bone_region(g.name) for g in mesh.vertex_groups}
    vertex_region = []
    for vertex in mesh.data.vertices:
        best = max(vertex.groups, key=lambda g: g.weight, default=None)
        vertex_region.append(group_region.get(best.group, "Body") if best else "Body")
    regions = []
    for poly in mesh.data.polygons:
        votes = {}
        for index in poly.vertices:
            votes[vertex_region[index]] = votes.get(vertex_region[index], 0) + 1
        regions.append(max(REGIONS, key=lambda r: (votes.get(r, 0), -REGIONS.index(r))))
    counts = {r: regions.count(r) for r in REGIONS}
    log(f"faces per region: {counts}")
    for region, count in counts.items():
        if count == 0:
            fail(f"region {region} got no faces; check REGION_PREFIXES against the bone names")
    return regions


def set_materials(mesh, names):
    mesh.data.materials.clear()
    for name in names:
        material = bpy.data.materials.get(name) or bpy.data.materials.new(name)
        mesh.data.materials.append(material)


def build_body(mesh, regions):
    set_materials(mesh, REGIONS)
    for poly, region in zip(mesh.data.polygons, regions):
        poly.material_index = REGIONS.index(region)


def build_part(source, regions, keep, part_name, tag):
    part = source.copy()
    part.data = source.data.copy()
    part.name = f"SKM_PT_Graybox_{part_name}_{tag}"
    bpy.context.scene.collection.objects.link(part)

    bm = bmesh.new()
    bm.from_mesh(part.data)
    bm.faces.ensure_lookup_table()
    uv_layer = bm.loops.layers.uv.active
    if uv_layer is None:
        fail("the mannequin has no UV map")
    doomed = []
    span = 0.5 - 2 * QUADRANT_MARGIN
    for face in bm.faces:
        region = regions[face.index]
        if region not in keep:
            doomed.append(face)
            continue
        qu, qv = QUADRANTS[region]
        for loop in face.loops:
            u, v = loop[uv_layer].uv
            u = min(max(u, 0.0), 1.0)
            v = min(max(v, 0.0), 1.0)
            loop[uv_layer].uv = (qu + QUADRANT_MARGIN + u * span, qv + QUADRANT_MARGIN + v * span)
    bmesh.ops.delete(bm, geom=doomed, context="FACES")
    bm.to_mesh(part.data)
    bm.free()

    set_materials(part, ("Outfit",))
    for poly in part.data.polygons:
        poly.material_index = 0
    log(f"{part.name}: {len(part.data.polygons)} faces ({', '.join(keep)})")
    return part


def save_tga(path, width, height, pixel_fn):
    image = bpy.data.images.new(os.path.basename(path), width, height, alpha=True)
    image.alpha_mode = "STRAIGHT"
    pixels = []
    for y in range(height):          # Blender rows start at the bottom, like UV v
        for x in range(width):
            pixels.extend(pixel_fn(x, y))
    image.pixels = pixels
    image.filepath_raw = path
    image.file_format = "TARGA_RAW"
    image.save()
    log(f"wrote {path}")


def write_masks(out_dir):
    half = MASK_SIZE // 2

    def quadrant(x, y):
        if y >= half:
            return (1.0, 0.0, 0.0, 0.0) if x < half else (0.0, 1.0, 0.0, 0.0)  # Head (R) | Body (G)
        return (0.0, 0.0, 1.0, 0.0) if x < half else (0.0, 0.0, 0.0, 1.0)      # Legs (B) | Feet (A)

    save_tga(os.path.join(out_dir, "T_PT_Graybox_DyeMask.tga"), MASK_SIZE, MASK_SIZE, quadrant)
    save_tga(os.path.join(out_dir, "T_PT_DyeMask_None.tga"), 4, 4, lambda x, y: (0.0, 0.0, 0.0, 0.0))
    # Whole-body graybox (the fallback): the whole outfit is the Body region (G).
    save_tga(os.path.join(out_dir, "T_PT_Graybox_DyeMask_Body.tga"), 4, 4, lambda x, y: (0.0, 1.0, 0.0, 0.0))


def main():
    args = parse_args()
    os.makedirs(args.out_dir, exist_ok=True)
    log(f"Blender {bpy.app.version_string}, mode {args.mode}, tag {args.tag}")
    reset_scene()
    if args.mode == "masks":
        write_masks(args.out_dir)
        return
    armature, mesh = import_mannequin(args.input)

    if args.mode == "roundtrip":
        export(os.path.join(args.out_dir, f"SKM_RT_{args.tag}.fbx"), armature, mesh)
        return

    regions = face_regions(mesh)
    parts = [build_part(mesh, regions, keep, name, args.tag) for name, keep in PARTS.items()]
    build_body(mesh, regions)
    mesh.name = f"SKM_PT_Body_{args.tag}"
    export(os.path.join(args.out_dir, f"SKM_PT_Body_{args.tag}.fbx"), armature, mesh)
    for part in parts:
        export(os.path.join(args.out_dir, f"{part.name}.fbx"), armature, part)
    write_masks(args.out_dir)


if __name__ == "__main__":
    main()
