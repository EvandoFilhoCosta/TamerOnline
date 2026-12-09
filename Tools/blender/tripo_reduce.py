"""Reduce one Tripo GLB, bake its actual material colour, and export Unreal LODs.

Run with Blender --background --factory-startup --python this_file -- --help.
All generated files must stay below the repository's Saved directory.
"""

import argparse
import json
import math
from pathlib import Path
import sys
import time

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import numpy as np


TARGET_TRIANGLES = {"house": 9000, "roof": 4000, "tree": 4000,
                    "prop": 800, "bench": 800, "ground": 1500,
                    # A whole static NPC figure (night item 17): the trainer budget of docs/budgets.md (12,000-20,000).
                    "npc": 12000}
LOD_RATIOS = (1.0, 0.5, 0.25)
BAKE_SAMPLES = 8
UV_MARGIN = 0.008
WELD_RELATIVE_DISTANCE = 0.000001
MAX_SURFACE_ERROR = 0.025
BENCH_LENGTH_METRES = 1.8
REMESH_RESOLUTION = 128
REPO_ROOT = Path(__file__).resolve().parents[2]


def log(message):
    """Print progress immediately to the headless process log."""
    print(f"[tripo_reduce] {message}", flush=True)


def arguments():
    """Parse only arguments following Blender's double dash."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--in", dest="source", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--kind", required=True, choices=TARGET_TRIANGLES)
    parser.add_argument("--tex", default=1024, type=int, choices=(1024, 2048))
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    args.source = args.source.resolve(strict=True)
    args.out = args.out.resolve()
    if not args.out.is_relative_to(REPO_ROOT / "Saved"):
        parser.error("--out must be below this repository's Saved directory")
    args.out.mkdir(parents=True, exist_ok=True)
    return args


def activate(obj):
    """Make an object the sole selected active object."""
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def triangle_count(obj):
    """Count real triangles, including triangulated n-gons."""
    obj.data.calc_loop_triangles()
    return len(obj.data.loop_triangles)


def bounds(obj):
    """Return local-space bounds after transforms have been applied."""
    points = [Vector(point) for point in obj.bound_box]
    minimum = Vector(tuple(min(p[i] for p in points) for i in range(3)))
    maximum = Vector(tuple(max(p[i] for p in points) for i in range(3)))
    return minimum, maximum


def duplicate(obj, name):
    """Make an independent mesh copy in the current collection."""
    result = obj.copy()
    result.data = obj.data.copy()
    result.name = name
    bpy.context.collection.objects.link(result)
    return result


def clean_mesh(obj):
    """Weld only near-coincident vertices and orient connected faces outward."""
    minimum, maximum = bounds(obj)
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.remove_doubles(bm, verts=list(bm.verts),
                            dist=(maximum - minimum).length * WELD_RELATIVE_DISTANCE)
    bmesh.ops.dissolve_degenerate(
        bm, edges=list(bm.edges), dist=(maximum - minimum).length * 1e-7)
    tiny_faces = [face for face in bm.faces
                  if face.calc_area() < (maximum - minimum).length_squared * 1e-14]
    bmesh.ops.delete(bm, geom=tiny_faces, context="FACES")
    loose = [v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm, geom=loose, context="VERTS")
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(obj.data)
    bm.free()
    # Collapse on disconnected foliage can leave duplicate faces. Blender's FBX
    # importer removes them; validate here so baked/exported/reported counts agree.
    obj.data.validate(verbose=False, clean_customdata=False)
    obj.data.update()


def decimate(obj, target):
    """Collapse to a measured triangle ceiling and triangulate for export."""
    activate(obj)
    for _ in range(3):
        count = triangle_count(obj)
        if count <= target:
            break
        modifier = obj.modifiers.new("BudgetCollapse", "DECIMATE")
        modifier.decimate_type = "COLLAPSE"
        modifier.ratio = max(0.000001, (target - 1) / count)
        modifier.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=modifier.name)
        clean_mesh(obj)
    triangulate = obj.modifiers.new("ExportTriangles", "TRIANGULATE")
    bpy.ops.object.modifier_apply(modifier=triangulate.name)


def quality(source, low):
    """Measure bounds retention and sampled source-to-low surface distance."""
    src_min, src_max = bounds(source)
    low_min, low_max = bounds(low)
    diagonal = (src_max - src_min).length
    size_error = max(abs(low_min[i] - src_min[i]) for i in range(3))
    size_error = max(size_error, *(abs(low_max[i] - src_max[i]) for i in range(3)))
    bm = bmesh.new()
    bm.from_mesh(low.data)
    tree = BVHTree.FromBMesh(bm)
    distances = []
    step = max(1, len(source.data.vertices) // 4096)
    for index in range(0, len(source.data.vertices), step):
        vertex = source.data.vertices[index]
        nearest = tree.find_nearest(vertex.co)
        if nearest[0] is not None:
            distances.append(nearest[3] / diagonal)
    bm.free()
    distances.sort()
    p99 = distances[int(0.99 * (len(distances) - 1))] if distances else 1.0
    finite = all(math.isfinite(c) for v in low.data.vertices for c in v.co)
    passed = (finite and triangle_count(low) > 0 and
              size_error / diagonal <= MAX_SURFACE_ERROR and p99 <= MAX_SURFACE_ERROR)
    return {"pass": passed, "bounds_error_relative": size_error / diagonal,
            "surface_error_p99_relative": p99, "sample_count": len(distances)}


def reduce_mesh(source, target, name):
    """Try collapse first; retry a broken result with voxel remesh + collapse."""
    low = duplicate(source, name)
    clean_mesh(low)
    decimate(low, target)
    clean_mesh(low)
    measured = quality(source, low)
    attempts = [{"method": "collapse", "quality": measured}]
    if not measured["pass"]:
        log("Collapse failed geometry checks; trying voxel remesh")
        fallback = duplicate(source, name + "_remesh")
        activate(fallback)
        minimum, maximum = bounds(source)
        modifier = fallback.modifiers.new("RepairVoxel", "REMESH")
        modifier.mode = "VOXEL"
        modifier.voxel_size = (maximum - minimum).length / REMESH_RESOLUTION
        modifier.use_smooth_shade = True
        bpy.ops.object.modifier_apply(modifier=modifier.name)
        clean_mesh(fallback)
        decimate(fallback, target)
        clean_mesh(fallback)
        fallback_quality = quality(source, fallback)
        attempts.append({"method": "voxel_remesh_collapse", "quality": fallback_quality})
        if fallback_quality["pass"] or (
                fallback_quality["surface_error_p99_relative"] <
                measured["surface_error_p99_relative"]):
            bpy.data.objects.remove(low, do_unlink=True)
            low = fallback
            measured = fallback_quality
        else:
            bpy.data.objects.remove(fallback, do_unlink=True)
    low.name = name
    for polygon in low.data.polygons:
        polygon.use_smooth = True
    return low, measured, attempts


def import_source(path, kind):
    """Join imported meshes, preserve materials, and establish metre units/pivot."""
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    bpy.ops.import_scene.gltf(filepath=str(path))
    meshes = [obj for obj in scene.objects if obj.type == "MESH"]
    if not meshes:
        raise RuntimeError("GLB contains no mesh")
    bpy.ops.object.select_all(action="DESELECT")
    for obj in meshes:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    source = bpy.context.object
    source.name = path.stem + "_SOURCE"
    source.matrix_world = source.matrix_world.copy()
    bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for obj in list(scene.objects):
        if obj != source:
            bpy.data.objects.remove(obj, do_unlink=True)
    minimum, maximum = bounds(source)
    imported_size = list(maximum - minimum)
    scale = 1.0
    if kind == "bench":
        length = max(imported_size[0], imported_size[1])
        if not 1.5 <= length <= 2.0:
            scale = BENCH_LENGTH_METRES / length
            source.scale = (scale,) * 3
            bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    minimum, maximum = bounds(source)
    pivot = Vector(((minimum.x + maximum.x) / 2,
                    (minimum.y + maximum.y) / 2, minimum.z))
    source.data.transform(Matrix.Translation(-pivot))
    source.data.update()
    textures = [{"name": img.name, "size": list(img.size)}
                for img in bpy.data.images if img.type == "IMAGE"]
    return source, {"triangles": triangle_count(source),
                    "vertices": len(source.data.vertices),
                    "file_mb": path.stat().st_size / 1000000,
                    "textures": textures, "imported_dimensions_m": imported_size,
                    "scale_correction": scale, "dimensions_m": list(source.dimensions),
                    "pivot_offset_m": list(pivot)}


def bake_textures(source, low, size, out, name):
    """Bake source shader diffuse colour and OpenGL tangent normals with Cycles."""
    activate(low)
    low.data.materials.clear()
    for uv_layer in list(low.data.uv_layers):
        low.data.uv_layers.remove(uv_layer)
    low.data.uv_layers.new(name="UVMap")
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=UV_MARGIN)
    bpy.ops.object.mode_set(mode="OBJECT")
    material = bpy.data.materials.new(name + "_Baked")
    if material.node_tree is None:
        material.use_nodes = True
    low.data.materials.append(material)
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    shader = nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = 0.8
    shader.inputs["Metallic"].default_value = 0.0
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = BAKE_SAMPLES
    scene.render.bake.use_selected_to_active = True
    scene.render.bake.use_clear = True
    scene.render.bake.margin = 8 if size == 1024 else 16
    minimum, maximum = bounds(low)
    ray_distance = (maximum - minimum).length * 0.04
    scene.render.bake.cage_extrusion = ray_distance
    scene.render.bake.max_ray_distance = ray_distance * 2
    scene.render.bake.use_pass_direct = False
    scene.render.bake.use_pass_indirect = False
    scene.render.bake.use_pass_color = True
    scene.render.bake.normal_space = "TANGENT"
    scene.render.bake.normal_r = "POS_X"
    scene.render.bake.normal_g = "POS_Y"
    scene.render.bake.normal_b = "POS_Z"
    images = {}
    for suffix, bake_type in (("BaseColor", "DIFFUSE"), ("Normal", "NORMAL")):
        log(f"Baking {suffix} at {size} squared")
        image = bpy.data.images.new(name + "_" + suffix, width=size, height=size,
                                    alpha=False)
        image.colorspace_settings.name = "sRGB" if suffix == "BaseColor" else "Non-Color"
        node = nodes.new("ShaderNodeTexImage")
        node.image = image
        nodes.active = node
        activate(low)
        source.select_set(True)
        bpy.ops.object.bake(type=bake_type)
        image.filepath_raw = str(out / (name + "_" + suffix + ".png"))
        image.file_format = "PNG"
        image.save()
        images[suffix] = (image, node)
    links.new(images["BaseColor"][1].outputs["Color"], shader.inputs["Base Color"])
    normal = nodes.new("ShaderNodeNormalMap")
    normal.space = "TANGENT"
    links.new(images["Normal"][1].outputs["Color"], normal.inputs["Color"])
    links.new(normal.outputs["Normal"], shader.inputs["Normal"])
    return {"size": [size, size], "normal_convention": "OpenGL (+Y); flip green in Unreal",
            "base_color": images["BaseColor"][0].filepath_raw,
            "normal": images["Normal"][0].filepath_raw,
            "cage_extrusion_m": ray_distance}


def export_lods(low, name, target, out):
    """Export three UV-preserving meshes inside a true FBX LodGroup in centimetres."""
    lods = [low]
    for level, ratio in enumerate(LOD_RATIOS[1:], 1):
        lod = duplicate(low, f"{name}_LOD{level}")
        decimate(lod, int(triangle_count(low) * ratio))
        lods.append(lod)
    parent = bpy.data.objects.new("LOD_" + name, None)
    parent["fbx_type"] = "LodGroup"
    bpy.context.collection.objects.link(parent)
    activate(parent)
    for lod in lods:
        lod.parent = parent
        lod.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=str(out / (name + ".fbx")), use_selection=True,
        object_types={"EMPTY", "MESH"}, global_scale=1.0,
        apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Y", axis_up="Z", bake_space_transform=False,
        use_mesh_modifiers=True, mesh_smooth_type="FACE", use_tspace=True,
        add_leaf_bones=False, bake_anim=False, path_mode="RELATIVE")
    return lods


def render_comparison(source, lods, name, out):
    """Render identical 512-square views and concatenate without resampling."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = 512
    scene.render.resolution_y = 512
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    if scene.world.node_tree is None:
        scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.18, 0.18, 0.18, 1)
    scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.7
    minimum, maximum = bounds(source)
    centre = (minimum + maximum) / 2
    diagonal = (maximum - minimum).length
    camera_data = bpy.data.cameras.new("CompareCamera")
    camera = bpy.data.objects.new("CompareCamera", camera_data)
    bpy.context.collection.objects.link(camera)
    camera.location = centre + Vector((1.3, -2.0, 1.1)).normalized() * diagonal * 2
    camera.rotation_euler = (centre - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera_data.type = "ORTHO"
    camera_data.ortho_scale = diagonal * 1.12
    camera_data.clip_end = diagonal * 10
    scene.camera = camera
    for label, direction, power in (("Key", (-1, -2, 3), 3), ("Fill", (2, 1, 2), 1.5)):
        data = bpy.data.lights.new(label, "AREA")
        light = bpy.data.objects.new(label, data)
        bpy.context.collection.objects.link(light)
        light.location = centre + Vector(direction) * diagonal
        light.rotation_euler = (centre - light.location).to_track_quat("-Z", "Y").to_euler()
        data.energy = power * 100 * diagonal ** 2
        data.shape = "DISK"
        data.size = diagonal * 2
    panels = []
    for label, visible in (("source", source), ("lod0", lods[0])):
        source.hide_render = visible != source
        for lod in lods:
            lod.hide_render = lod != visible
        path = out / (name + "_" + label + "_view.png")
        scene.render.filepath = str(path)
        bpy.ops.render.render(write_still=True)
        panel = bpy.data.images.load(str(path), check_existing=False)
        pixels = np.empty(512 * 512 * 4, dtype=np.float32)
        panel.pixels.foreach_get(pixels)
        panels.append(pixels.reshape(512, 512, 4))
        bpy.data.images.remove(panel)
        path.unlink()
    combined = bpy.data.images.new(name + "_compare", width=1024, height=512, alpha=True)
    combined.pixels.foreach_set(np.concatenate(panels, axis=1).ravel())
    combined.filepath_raw = str(out / (name + "_compare.png"))
    combined.file_format = "PNG"
    combined.save()


def main():
    """Process exactly one input; report measured budgets and geometry quality."""
    started = time.perf_counter()
    args = arguments()
    name = args.source.stem
    target = TARGET_TRIANGLES[args.kind]
    log(f"Importing {args.source}")
    source, source_report = import_source(args.source, args.kind)
    log(f"Source: {source_report['triangles']} triangles; reducing to {target}")
    low, geometry, attempts = reduce_mesh(source, target, name + "_LOD0")
    textures = bake_textures(source, low, args.tex, args.out, name)
    lods = export_lods(low, name, target, args.out)
    counts = [triangle_count(lod) for lod in lods]
    log(f"LODs: {counts}; rendering comparison")
    render_comparison(source, lods, name, args.out)
    passed = geometry["pass"] and all(
        0 < count <= int(target * ratio) for count, ratio in zip(counts, LOD_RATIOS))
    report = {"name": name, "kind": args.kind, "input": str(args.source),
              "blender_version": bpy.app.version_string, "source": source_report,
              "budget_triangles": target, "lod_triangles": counts,
              "textures": textures, "geometry": geometry, "attempts": attempts,
              "status": "PASS" if passed else "FAIL",
              "budget_pass": all(c <= int(target * r) for c, r in zip(counts, LOD_RATIOS)),
              "elapsed_seconds": round(time.perf_counter() - started, 2),
              "fbx_units": "metres in Blender; UnitScaleFactor=100 centimetres in FBX",
              "comparison": "source left; baked LOD0 right; same camera and lights",
              "command": sys.argv}
    (args.out / (name + "_report.json")).write_text(
        json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    log(f"{report['status']} in {report['elapsed_seconds']} s")


if __name__ == "__main__":
    main()
