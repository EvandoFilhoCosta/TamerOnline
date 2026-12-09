"""Create non-destructive arms-down variants of the owner's local NPC GLBs.

Run from the repository root with Blender 5.2:
  blender --background --factory-startup --python Tools/blender/pose_npc_arms_down.py

The source GLBs are never modified. Each one is copied to ``_posed`` and an
embedded-texture ``<stem>_down.glb`` is exported beside that copy. The current
Tripo files are unrigged, so their T-pose arms are found from the silhouette and
deformed around the detected shoulders with a smooth joint blend.
"""

from pathlib import Path
import math
import shutil

import bpy
from mathutils import Vector
import numpy as np


PROJECT_DIR = Path(__file__).resolve().parents[2]
SOURCE_DIR = (
    PROJECT_DIR
    / "docs"
    / "maps"
    / "sprits"
    / "ITENS_PARA_TRIPO_148_PNG"
    / "08_Personagens_Completos"
)
POSED_DIR = SOURCE_DIR / "_posed"
ARM_ANGLE_DEGREES = 73.0
MODELS = (
    "Professor carvalho.glb",
    "Mark.glb",
    "joy.glb",
    "Comprador de creature.glb",
)


class PoseFailed(RuntimeError):
    pass


def log(message):
    print(f"[PT] {message}", flush=True)


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for datablocks in (bpy.data.meshes, bpy.data.armatures, bpy.data.materials, bpy.data.images):
        for datablock in list(datablocks):
            if datablock.users == 0:
                datablocks.remove(datablock)


def world_vertices(mesh_object):
    count = len(mesh_object.data.vertices)
    local = np.empty(count * 3, dtype=np.float64)
    mesh_object.data.vertices.foreach_get("co", local)
    local = local.reshape((-1, 3))
    matrix = np.asarray(mesh_object.matrix_world, dtype=np.float64)
    homogeneous = np.column_stack((local, np.ones(count, dtype=np.float64)))
    return (homogeneous @ matrix.T)[:, :3]


def smoothstep(values):
    values = np.clip(values, 0.0, 1.0)
    return values * values * (3.0 - 2.0 * values)


def find_shoulder_distance(vertices, center_x, shoulder_z, height, side):
    """Find where the tall torso silhouette becomes the thin horizontal arm."""
    distance = side * (vertices[:, 0] - center_x)
    bin_width = height * 0.01
    consecutive = 0
    transition = None
    for start in np.arange(height * 0.07, height * 0.31, bin_width):
        column = vertices[(distance >= start) & (distance < start + bin_width), 2]
        if len(column) < 40:
            consecutive = 0
            continue
        spread = np.percentile(column, 95.0) - np.percentile(column, 5.0)
        near_arm = abs(np.median(column) - shoulder_z) < height * 0.13
        if spread < height * 0.20 and near_arm:
            consecutive += 1
            if consecutive == 1:
                transition = start
            if consecutive >= 3:
                return float(transition)
        else:
            consecutive = 0
            transition = None
    # Anatomical fallback for an unusual topology; validation below still rejects a bad deformation.
    return height * 0.145


def detect_shoulders(vertices):
    minimum = vertices.min(axis=0)
    maximum = vertices.max(axis=0)
    height = maximum[2] - minimum[2]
    if height <= 0.0:
        raise PoseFailed("mesh has no height")
    center_x = (minimum[0] + maximum[0]) * 0.5
    distance = np.abs(vertices[:, 0] - center_x)
    likely_arms = vertices[
        (distance > height * 0.20)
        & (vertices[:, 2] > minimum[2] + height * 0.55)
        & (vertices[:, 2] < minimum[2] + height * 0.90)
    ]
    if len(likely_arms) < 200:
        raise PoseFailed("could not find enough outboard vertices for the arms")
    shoulder_z = float(np.median(likely_arms[:, 2]))
    left = find_shoulder_distance(vertices, center_x, shoulder_z, height, -1.0)
    right = find_shoulder_distance(vertices, center_x, shoulder_z, height, 1.0)
    return center_x, shoulder_z, left, right, height, minimum, maximum


def deform_mesh_arms(mesh_objects):
    per_object = [(obj, world_vertices(obj)) for obj in mesh_objects]
    all_before = np.concatenate([vertices for _, vertices in per_object])
    center_x, shoulder_z, left, right, height, minimum, maximum = detect_shoulders(all_before)
    blend_width = height * 0.055
    vertical_full = height * 0.105
    vertical_fade = height * 0.045
    total_moved = 0
    angle = math.radians(ARM_ANGLE_DEGREES)

    for mesh_object, world in per_object:
        deformed = world.copy()
        for side, shoulder_distance in ((-1.0, left), (1.0, right)):
            distance = side * (world[:, 0] - center_x)
            lateral = smoothstep(
                (distance - (shoulder_distance - blend_width * 0.5)) / blend_width
            )
            vertical = 1.0 - smoothstep(
                (np.abs(world[:, 2] - shoulder_z) - vertical_full) / vertical_fade
            )
            weight = lateral * vertical
            selected = weight > 1.0e-5
            if not np.any(selected):
                continue
            theta = side * angle * weight[selected]
            cosine = np.cos(theta)
            sine = np.sin(theta)
            relative_x = world[selected, 0] - (center_x + side * shoulder_distance)
            relative_z = world[selected, 2] - shoulder_z
            deformed[selected, 0] = (
                center_x + side * shoulder_distance + cosine * relative_x + sine * relative_z
            )
            deformed[selected, 2] = shoulder_z - sine * relative_x + cosine * relative_z
            total_moved += int(np.count_nonzero(weight[selected] > 0.01))

        inverse = np.asarray(mesh_object.matrix_world.inverted(), dtype=np.float64)
        homogeneous = np.column_stack((deformed, np.ones(len(deformed), dtype=np.float64)))
        local = (homogeneous @ inverse.T)[:, :3]
        mesh_object.data.vertices.foreach_set("co", local.ravel())
        mesh_object.data.update(calc_edges=True)

    all_after = np.concatenate([world_vertices(obj) for obj in mesh_objects])
    before_width = maximum[0] - minimum[0]
    after_width = np.ptp(all_after[:, 0])
    if total_moved < max(500, int(len(all_before) * 0.005)):
        raise PoseFailed(f"only {total_moved} vertices moved")
    if after_width > before_width * 0.82:
        raise PoseFailed(
            f"arm span did not shrink enough ({before_width:.3f} to {after_width:.3f})"
        )
    if all_after[:, 2].min() < minimum[2] - height * 0.02:
        raise PoseFailed("the deformation pushed vertices below the feet")
    log(
        "shoulders: "
        f"Z={shoulder_z:.3f}, left={left:.3f}, right={right:.3f}; "
        f"moved {total_moved}/{len(all_before)} vertices; "
        f"span {before_width:.3f} -> {after_width:.3f}"
    )


def pose_armature(armature):
    """Pose recognizable upper-arm bones downward and bake that pose as the new rest pose."""
    names = ("upperarm", "upper_arm", "upper arm", "uparm")
    upper_arms = [
        bone
        for bone in armature.pose.bones
        if any(token in bone.name.lower().replace("-", "_") for token in names)
        and "fore" not in bone.name.lower()
        and "lower" not in bone.name.lower()
    ]
    if len(upper_arms) < 2:
        raise PoseFailed(f"{armature.name} has an armature but no recognizable upper-arm pair")
    for bone in upper_arms:
        current = bone.bone.vector.normalized()
        target = Vector((0.0, 0.0, -1.0))
        bone.rotation_mode = "QUATERNION"
        bone.rotation_quaternion = current.rotation_difference(target)
    bpy.context.view_layer.objects.active = armature
    armature.select_set(True)
    bpy.ops.object.mode_set(mode="POSE")
    bpy.ops.pose.armature_apply(selected=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    log(f"{armature.name}: baked {len(upper_arms)} upper-arm bones into the rest pose")


def export_glb(destination, objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.gltf(
        filepath=str(destination),
        export_format="GLB",
        use_selection=True,
        export_cameras=False,
        export_lights=False,
    )
    if not destination.is_file() or destination.stat().st_size < 1024:
        raise PoseFailed(f"Blender did not write {destination}")


def pose_one(source):
    clear_scene()
    log(f"importing {source.name}")
    bpy.ops.import_scene.gltf(filepath=str(source))
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    armatures = [obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE"]
    if not meshes:
        raise PoseFailed(f"{source.name} contains no mesh")
    if armatures:
        for armature in armatures:
            pose_armature(armature)
    else:
        deform_mesh_arms(meshes)

    copied_source = POSED_DIR / source.name
    destination = POSED_DIR / f"{source.stem}_down.glb"
    shutil.copy2(source, copied_source)
    export_glb(destination, meshes + armatures)
    log(f"wrote {destination.relative_to(PROJECT_DIR)} ({destination.stat().st_size / 1_000_000:.1f} MB)")


def main():
    POSED_DIR.mkdir(parents=True, exist_ok=True)
    for filename in MODELS:
        source = SOURCE_DIR / filename
        if not source.is_file():
            raise PoseFailed(f"missing source: {source}")
        pose_one(source)
    log("RESULT: OK")


try:
    main()
except Exception as exc:
    log(f"RESULT: FAILED: {exc}")
    raise
