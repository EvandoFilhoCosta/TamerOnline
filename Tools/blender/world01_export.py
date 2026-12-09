"""Export one area of the regional Blender map for the Unreal test map L_World01 (item 40 of the week's plan).

The map file (Art/blender/mapa_regional_v01, local only) builds each area from two kinds of things:
- plain meshes made in Blender (terrain, paths, structures, roofs, fences, water), exported as one FBX per collection;
- copies of the ASSET_* collections (houses, trees, flowers, rocks), exported once each as an FBX at its own origin,
  with every copy's place written to placements.json, so Unreal draws them as instances.

Everything goes to Saved/World01/<area>/ (never into Content/ or git). Coordinates in placements.json are Unreal's:
centimetres, Y flipped (Blender is right-handed, Unreal left-handed), each copy as a 4 x 4 matrix whose rows are the
X, Y and Z axes (scaled) and the location. The FBX files are written Z up, X forward, so Unreal's importer flips Y the
same way.

Run headless (it never saves the .blend):
  blender --background <map>.blend --python Tools/blender/world01_export.py -- --area Pallet_Reference --out Saved/World01/Aurora
"""
import argparse
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

# A plain mesh collection above this many triangles is decimated on export (the paths of Aurora are 1.3 million).
MAX_COLLECTION_TRIANGLES = 150000
# Collections of an area that are never exported (cameras, hidden lots, the grass chunks Unreal will make itself).
SKIPPED = ("Cameras", "Reserved_lots", "Grass_chunks")
FLIP_Y = Matrix.Diagonal((1.0, -1.0, 1.0, 1.0))
# The whole map turned on export (the owner, 19/10: start in the south and go up the screen, not to the side). The
# game's camera looks with +X up; in Blender this is a quarter turn clockwise seen from above.
TURN = Matrix.Rotation(math.radians(-90.0), 4, "Z")
# The most triangles a copied model keeps (docs/budgets.md; the copies are hundreds): a word of its name picks the cap,
# the first match wins. Aurora alone was 11.6 million triangles with the plants at 7,000 each.
ASSET_CAPS = (("flower", 1200), ("fern", 1200), ("bush", 1200), ("hibiscus", 1200), ("planter", 1500), ("log", 1500),
              ("hero_tree", 12000), ("tree", 5000), ("palm", 5000), ("pine", 5000), ("yellow", 5000), ("r1_", 5000),
              ("rock", 2500), ("cliff", 4000), ("lamp", 1500), ("bench", 1500), ("fence", 800), ("wall", 3000),
              ("roof", 8000), ("house", 15000), ("center", 15000), ("mart", 15000), ("cave", 10000), ("bridge", 8000))
DEFAULT_ASSET_CAP = 4000


def log(message):
    print(f"[world01] {message}", flush=True)


def arguments():
    parser = argparse.ArgumentParser()
    parser.add_argument("--area", required=True, help="the root collection of the area, e.g. Pallet_Reference")
    parser.add_argument("--out", required=True)
    return parser.parse_args(sys.argv[sys.argv.index("--") + 1:])


def triangles(obj):
    return sum(max(len(p.vertices) - 2, 0) for p in obj.data.polygons) if obj.type == "MESH" else 0


def unreal_matrix(world):
    """A Blender world matrix as Unreal's: Y flipped on both sides, metres to centimetres, rows = axes then location."""
    m = FLIP_Y @ world @ FLIP_Y
    rows = [[m[r][c] for r in range(3)] + [0.0] for c in range(3)]
    rows.append([m[0][3] * 100.0, m[1][3] * 100.0, m[2][3] * 100.0, 1.0])
    return [[round(v, 5) for v in row] for row in rows]


def externalize_images(out_dir):
    """Every image as a file with its extension in <out>/Textures: the map packs them without one, and an FBX that
    points at "texture_pbr_20250901" (no .png) is read by Unreal as a material with no texture."""
    folder = os.path.join(out_dir, "Textures")
    os.makedirs(folder, exist_ok=True)
    written = 0
    for image in bpy.data.images:
        if image.source != "FILE" or not image.has_data and not image.packed_file:
            continue
        extension = ".jpg" if image.file_format == "JPEG" else ".png"
        safe = "".join(ch if ch.isalnum() or ch in "_-" else "_" for ch in os.path.splitext(image.name)[0])
        path = os.path.join(folder, safe + extension)
        if not os.path.exists(path):
            image.save(filepath=path)
        image.filepath_raw = path
        if image.packed_file:
            image.unpack(method="USE_ORIGINAL")
            image.filepath_raw = path
        written += 1
    log(f"{written} images in {folder}")


def export_selected(path):
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, apply_scale_options="FBX_SCALE_ALL",
                             axis_forward="X", axis_up="Z", use_mesh_modifiers=True, mesh_smooth_type="FACE",
                             path_mode="ABSOLUTE", embed_textures=False, add_leaf_bones=False, bake_anim=False)


def select_only(objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    if objects:
        bpy.context.view_layer.objects.active = objects[0]


def export_plain(collection, out_dir, report):
    """The collection's own visible meshes (not its copies) joined into one FBX, decimated when too heavy."""
    meshes = [o for o in collection.objects if o.type == "MESH" and not o.hide_render]
    if not meshes:
        return
    if collection.name.split(" / ")[-1] == "Water":
        # Each water surface's own box (Unreal cm, Y flipped): one swim volume each in Unreal. One box around all of an
        # area's water covered dry banks between a lake and a pond (2026-10-21).
        for obj in meshes:
            corners = [TURN @ obj.matrix_world @ Vector(c) for c in obj.bound_box]
            xs, ys, zs = [c.x * 100.0 for c in corners], [-c.y * 100.0 for c in corners], [c.z * 100.0 for c in corners]
            report["water"].append({"name": obj.name, "min": [round(min(xs), 1), round(min(ys), 1), round(min(zs), 1)],
                                    "max": [round(max(xs), 1), round(max(ys), 1), round(max(zs), 1)]})
    copies = []
    for obj in meshes:
        copy = obj.copy()
        copy.data = obj.data.copy()
        copy.matrix_world = TURN @ obj.matrix_world
        bpy.context.scene.collection.objects.link(copy)
        copies.append(copy)
    select_only(copies)
    bpy.ops.object.convert(target="MESH")
    if len(copies) > 1:
        bpy.ops.object.join()
    joined = bpy.context.view_layer.objects.active
    source = triangles(joined)
    if source > MAX_COLLECTION_TRIANGLES:
        modifier = joined.modifiers.new("reduce", "DECIMATE")
        modifier.ratio = MAX_COLLECTION_TRIANGLES / source
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    # Its place stays in the map: the mesh is exported where it is (Unreal places the actor at 0).
    select_only([joined])
    name = collection.name.split(" / ")[-1]
    path = os.path.join(out_dir, f"Plain_{name}.fbx")
    export_selected(path)
    report["plain"].append({"name": name, "file": os.path.basename(path), "source_tris": source, "tris": triangles(joined)})
    log(f"plain {name}: {source} -> {triangles(joined)} triangles")
    bpy.data.objects.remove(joined, do_unlink=True)


def export_roofs(collection, out_dir, report):
    """Each roof of a plain "Roofs" collection on its own, its pivot at its middle, so Unreal can hide it while the
    player is inside the building under it (APTRoofActor). Aurora's lab roof was part of one joined mesh."""
    for obj in [o for o in collection.objects if o.type == "MESH" and not o.hide_render]:
        copy = obj.copy()
        copy.data = obj.data.copy()
        copy.matrix_world = TURN @ obj.matrix_world
        bpy.context.scene.collection.objects.link(copy)
        select_only([copy])
        bpy.ops.object.convert(target="MESH")
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        corners = [copy.matrix_world @ Vector(c) for c in copy.bound_box]
        middle = Vector((sum(c.x for c in corners) / 8.0, sum(c.y for c in corners) / 8.0, min(c.z for c in corners)))
        copy.data.transform(Matrix.Translation(-middle))
        safe = "".join(ch if ch.isalnum() else "_" for ch in obj.name)
        path = os.path.join(out_dir, f"Roof_{safe}.fbx")
        export_selected(path)
        report["roofs"].append({"file": os.path.basename(path), "at": [round(middle.x * 100.0, 1), round(-middle.y * 100.0, 1), round(middle.z * 100.0, 1)],
                                "half": [round((max(c.x for c in corners) - min(c.x for c in corners)) * 50.0, 1), round((max(c.y for c in corners) - min(c.y for c in corners)) * 50.0, 1)]})
        bpy.data.objects.remove(copy, do_unlink=True)
    log(f"roofs: {len(report['roofs'])} on their own")


def export_asset(asset, out_dir, report):
    """One ASSET_* collection at its own origin (its instance offset taken off), once."""
    objects = [o for o in asset.all_objects if o.type == "MESH"]
    copies = []
    offset = Matrix.Translation(-asset.instance_offset)
    for obj in objects:
        copy = obj.copy()
        copy.data = obj.data.copy()
        copy.matrix_world = offset @ obj.matrix_world
        bpy.context.scene.collection.objects.link(copy)
        copies.append(copy)
    if not copies:
        return
    select_only(copies)
    bpy.ops.object.convert(target="MESH")
    if len(copies) > 1:
        bpy.ops.object.join()
    joined = bpy.context.view_layer.objects.active
    source = triangles(joined)
    key = asset.name[len("ASSET_"):].lower()
    cap = next((limit for word, limit in ASSET_CAPS if word in key), DEFAULT_ASSET_CAP)
    if source > cap:
        modifier = joined.modifiers.new("reduce", "DECIMATE")
        modifier.ratio = cap / source
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    path = os.path.join(out_dir, f"Asset_{asset.name[len('ASSET_'):]}.fbx")
    export_selected(path)
    report["assets"][asset.name] = {"file": os.path.basename(path), "source_tris": source, "tris": triangles(joined)}
    log(f"asset {asset.name}: {source} -> {triangles(joined)} triangles")
    bpy.data.objects.remove(joined, do_unlink=True)


def main():
    args = arguments()
    out_dir = os.path.abspath(args.out)
    os.makedirs(out_dir, exist_ok=True)
    externalize_images(out_dir)
    root = bpy.data.collections[args.area]
    report = {"area": args.area, "plain": [], "assets": {}, "instances": [], "grass_spots": [], "roofs": [], "water": []}
    stack = [root]
    used_assets = set()
    while stack:
        collection = stack.pop()
        stack.extend(collection.children)
        if collection.name.split(" / ")[-1] == "Grass_chunks":
            # Where the tall grass is: the fixed spawn points go there (mundo.md section 20), in Unreal's centimetres.
            for obj in collection.all_objects:
                if obj.type in ("MESH", "CURVE", "CURVES") or obj.instance_type == "COLLECTION":
                    centre = (TURN @ obj.matrix_world).translation
                    report["grass_spots"].append([round(centre.x * 100.0, 1), round(-centre.y * 100.0, 1), round(centre.z * 100.0, 1)])
        if collection.name.split(" / ")[-1] in SKIPPED:
            continue
        if collection.name.split(" / ")[-1] == "Roofs":
            export_roofs(collection, out_dir, report)
        else:
            export_plain(collection, out_dir, report)
        for obj in collection.objects:
            if obj.hide_render or obj.instance_type != "COLLECTION" or not obj.instance_collection:
                continue
            asset = obj.instance_collection
            used_assets.add(asset.name)
            report["instances"].append({"asset": asset.name, "matrix": unreal_matrix(TURN @ obj.matrix_world)})
    for name in sorted(used_assets):
        export_asset(bpy.data.collections[name], out_dir, report)
    with open(os.path.join(out_dir, "placements.json"), "w", encoding="utf-8") as out:
        json.dump(report, out, indent=1)
    log(f"{len(report['plain'])} plain collections, {len(report['assets'])} assets, {len(report['instances'])} copies -> {out_dir}")
    log("RESULT: OK")


if __name__ == "__main__":
    main()
