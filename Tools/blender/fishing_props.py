"""Procedural fishing props. Run headless with -- --out Saved/FishingProps.

Geometry is authored in centimetres, with identity transforms and grip/water pivots.
Only generated files below Saved are permitted.
"""

import argparse
import json
import math
from pathlib import Path
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector


REPO_ROOT = Path(__file__).resolve().parents[2]
LIMITS = (1200, 300, 1500)


def log(message):
    print(f"[fishing_props] {message}", flush=True)


def arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    args.out = args.out.resolve()
    if not args.out.is_relative_to((REPO_ROOT / "Saved").resolve()):
        parser.error("--out must be below this repository's Saved directory")
    args.out.mkdir(parents=True, exist_ok=True)
    return args


def material(name, color):
    result = bpy.data.materials.new(name)
    if result.node_tree is None:
        result.use_nodes = True
    shader = next(n for n in result.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = 0.72
    result.diffuse_color = (*color, 1)
    return result


class Mesh:
    """Accumulate disconnected, closed components into one export mesh."""

    def __init__(self):
        self.vertices = []
        self.faces = []
        self.colors = []

    def add(self, vertices, faces, color):
        start = len(self.vertices)
        self.vertices.extend(vertices)
        self.faces.extend(tuple(start + i for i in face) for face in faces)
        self.colors.extend([color] * len(faces))

    def tube(self, points, radii, color, sides=8):
        direction = (Vector(points[-1]) - Vector(points[0])).normalized()
        reference = Vector((0, 0, 1)) if abs(direction.z) < 0.9 else Vector((0, 1, 0))
        u = direction.cross(reference).normalized()
        v = direction.cross(u).normalized()
        vertices = [
            Vector(point) + radius * (u * math.cos(i * math.tau / sides)
                                     + v * math.sin(i * math.tau / sides))
            for point, radius in zip(points, radii) for i in range(sides)
        ]
        faces = [tuple(reversed(range(sides)))]
        for row in range(len(points) - 1):
            for i in range(sides):
                a = row * sides + i
                b = row * sides + (i + 1) % sides
                faces.append((a, b, b + sides, a + sides))
        faces.append(tuple((len(points) - 1) * sides + i for i in range(sides)))
        self.add(vertices, faces, color)

    def guide(self, center, radius, color):
        vertices = []
        for i in range(10):
            a = math.tau * i / 10
            radial = Vector((0, math.cos(a), math.sin(a)))
            for j in range(4):
                b = math.tau * j / 4
                vertices.append(Vector(center) + radial * (radius + 0.18 * math.cos(b))
                                + Vector((0.18 * math.sin(b), 0, 0)))
        faces = [(i * 4 + j, i * 4 + (j + 1) % 4,
                  ((i + 1) % 10) * 4 + (j + 1) % 4,
                  ((i + 1) % 10) * 4 + j) for i in range(10) for j in range(4)]
        self.add(vertices, faces, color)

    def pad(self, center, radius, angle, color):
        # A heart-like notch, real thickness, and shallow radial facets.
        boundary = [(0, 0)]
        boundary += [(radius * math.cos(a), radius * 0.82 * math.sin(a))
                     for a in [0.30 + i * (math.tau - 0.60) / 11 for i in range(12)]]
        vertices = []
        for z in (-0.6, 0.6):
            for x, y in boundary:
                vertices.append((center[0] + x * math.cos(angle) - y * math.sin(angle),
                                 center[1] + x * math.sin(angle) + y * math.cos(angle), z))
        n = len(boundary)
        faces = []
        for i in range(1, n - 1):
            faces.extend([(0, i + 1, i), (n, n + i, n + i + 1)])
        faces.extend((i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n))
        self.add(vertices, faces, color)

    def finish(self, name, materials):
        data = bpy.data.meshes.new(name)
        data.from_pydata(self.vertices, [], self.faces)
        for mat in materials:
            data.materials.append(mat)
        for polygon, color in zip(data.polygons, self.colors):
            polygon.material_index = color
        bm = bmesh.new()
        bm.from_mesh(data)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bmesh.ops.triangulate(bm, faces=list(bm.faces))
        bm.to_mesh(data)
        bm.free()
        colors = data.color_attributes.new(name="Color", type="BYTE_COLOR", domain="CORNER")
        for polygon in data.polygons:
            for loop in polygon.loop_indices:
                colors.data[loop].color = materials[polygon.material_index].diffuse_color
        data.color_attributes.active_color = colors
        obj = bpy.data.objects.new(name, data)
        bpy.context.collection.objects.link(obj)
        return obj


def rod():
    mats = [material("M_PT_Cork", (0.57, 0.31, 0.105)),
            material("M_PT_RodTeal", (0.025, 0.23, 0.25)),
            material("M_PT_DarkSteel", (0.045, 0.065, 0.08)),
            material("M_PT_Brass", (0.65, 0.44, 0.12))]
    mesh = Mesh()
    mesh.tube([(-10, 0, 0), (-9, 0, 0), (8, 0, 0), (9, 0, 0)],
              [1.3, 1.7, 1.7, 1.3], 0, 10)
    mesh.tube([(8, 0, 0), (40, 0, 0), (90, 0, 0.4), (150, 0, 1.1)],
              [1.15, 0.9, 0.6, 0.18], 1)
    for x in (-10, 8, 12, 68, 137):
        r = 1.75 if x < 10 else (1.2 if x == 12 else 0.8 if x == 68 else 0.4)
        mesh.tube([(x, 0, 0), (x + 0.8, 0, 0)], [r, r], 3)
    mesh.tube([(6, 0, -0.7), (6, 0, -5)], [0.7, 0.7], 2, 6)
    mesh.tube([(6, -2, -6), (6, 2, -6)], [3.6, 3.6], 2, 12)
    mesh.tube([(6, -2.3, -6), (6, -1.5, -6)], [3.0, 3.0], 3, 12)
    mesh.tube([(6, -2.5, -6), (6, -3, -6), (10, -3, -8)],
              [0.5, 0.5, 0.5], 2, 6)
    mesh.tube([(10, -3, -8), (10, -5.6, -8)], [0.9, 0.9], 0, 8)
    for x, radius, pole_z in ((69, 1.3, 0.25), (138, 0.85, 0.95)):
        mesh.tube([(x, 0, pole_z), (x, 0, pole_z - radius)], [0.22, 0.22], 2, 5)
        mesh.guide((x, 0, pole_z - radius - 0.5), radius, 3)
    return mesh.finish("SM_PT_FishingRod", mats)


def fishing_float():
    mats = [material("M_PT_FloatRed", (0.80, 0.025, 0.035)),
            material("M_PT_FloatWhite", (0.91, 0.92, 0.86))]
    mesh = Mesh()
    mesh.tube([(0, 0, -6), (0, 0, -4), (0, 0, -3.5), (0, 0, -2.2), (0, 0, 0)],
              [0.35, 0.45, 1.2, 2.5, 3.1], 1, 10)
    mesh.tube([(0, 0, 0), (0, 0, 2.2), (0, 0, 3.5), (0, 0, 4)],
              [3.1, 2.5, 1.2, 0.45], 0, 10)
    mesh.tube([(0, 0, 3.8), (0, 0, 6)], [0.4, 0.4], 0, 8)
    return mesh.finish("SM_PT_FishingFloat", mats)


def marker():
    mats = [material("M_PT_PadGreen", (0.055, 0.27, 0.09)),
            material("M_PT_PadLight", (0.19, 0.40, 0.08)),
            material("M_PT_Reed", (0.38, 0.44, 0.12)),
            material("M_PT_ReedGold", (0.58, 0.39, 0.10))]
    mesh = Mesh()
    for i in range(9):
        angle = i * math.tau / 9 + 0.08 * math.sin(i * 3)
        radius = 60 + 3 * math.sin(i * 2)
        center = (radius * math.cos(angle), radius * math.sin(angle))
        mesh.pad(center, 12 + (i % 3) * 2, angle + 0.5, i % 2)
    for i in range(15):
        a = math.tau * i / 15
        points = [(r * math.cos(a + t), r * math.sin(a + t), z)
                  for t, r, z in ((-0.16, 61, 0.3), (0, 64, 1.2), (0.18, 62, 0.4))]
        mesh.tube(points, [0.45, 1.1, 0.12], 2 + (i % 4 == 0), 5)
    for a in (0.8, 3.0, 4.8):
        for j in range(3):
            x, y = 62 * math.cos(a), 62 * math.sin(a)
            mesh.tube([(x, y, 0), (x + j * 2 - 2, y + 2, 5),
                       (x + j * 4 - 4, y + 5, 9 + j)],
                      [0.8, 0.65, 0.06], 2, 5)
    obj = mesh.finish("SM_PT_FishingSpotMarker", mats)
    # Set overall footprint to 150 cm; preserve the water-surface pivot.
    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    factor = 150 / max(max(xs) - min(xs), max(ys) - min(ys))
    obj.data.transform(Matrix.Diagonal((factor, factor, 1, 1)))
    return obj


def measure(obj):
    points = [obj.matrix_world @ v.co for v in obj.data.vertices]
    minimum = [min(p[i] for p in points) for i in range(3)]
    maximum = [max(p[i] for p in points) for i in range(3)]
    obj.data.calc_loop_triangles()
    return {"triangles": len(obj.data.loop_triangles),
            "bbox_cm": {"min": minimum, "max": maximum},
            "size_cm": [maximum[i] - minimum[i] for i in range(3)],
            "material_slots": len(obj.data.materials),
            "vertex_colors": len(obj.data.color_attributes) > 0}


def export(obj, out):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    path = out / (obj.name + ".fbx")
    bpy.ops.export_scene.fbx(
        filepath=str(path), use_selection=True, object_types={"MESH"},
        global_scale=1.0, apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Z", axis_up="Y", bake_space_transform=False,
        use_mesh_modifiers=False, mesh_smooth_type="FACE",
        add_leaf_bones=False, bake_anim=False, colors_type="SRGB", path_mode="AUTO")
    # Round-trip in Blender checks actual exported scale, topology and colour data.
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(path), use_anim=False)
    imported = set(bpy.data.objects) - before
    assert len(imported) == 1
    check = measure(next(iter(imported)))
    source = measure(obj)
    assert check["triangles"] == source["triangles"]
    assert check["material_slots"] == source["material_slots"] and check["vertex_colors"]
    for key in ("min", "max"):
        assert all(abs(a - b) < 0.001 for a, b in
                   zip(check["bbox_cm"][key], source["bbox_cm"][key]))
    for item in imported:
        bpy.data.objects.remove(item, do_unlink=True)
    return True


def preview(objects, out):
    scene = bpy.context.scene
    # The deliverable uses EEVEE; assigning it also validates availability headlessly.
    try:
        scene.render.engine = "BLENDER_EEVEE"
    except TypeError as error:
        raise RuntimeError(f"EEVEE is required for preview: {error}") from error
    scene.render.resolution_x = 1024
    scene.render.resolution_y = 512
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    if scene.world.node_tree is None:
        scene.world.use_nodes = True
    background = next(n for n in scene.world.node_tree.nodes if n.type == "BACKGROUND")
    background.inputs["Color"].default_value = (0.15, 0.15, 0.15, 1)
    background.inputs["Strength"].default_value = 0.8
    for obj in objects:
        obj.hide_render = True
    copies = []
    for obj in objects:
        copy = obj.copy()
        copy.data = obj.data.copy()
        bpy.context.collection.objects.link(copy)
        copy.hide_render = False
        copies.append(copy)
    copies[0].location = (-215, 0, -40)
    copies[0].rotation_euler.y = math.radians(-55)
    copies[1].location = (-15, 0, 12)
    copies[1].scale = (7,) * 3
    copies[1].rotation_euler.x = math.radians(-53.13)
    copies[2].location = (155, 0, 0)
    camera_data = bpy.data.cameras.new("PreviewCamera")
    camera = bpy.data.objects.new("PreviewCamera", camera_data)
    scene.collection.objects.link(camera)
    target = Vector((0, 0, 20))
    camera.location = target + Vector((0, -600, 800))
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera_data.type = "ORTHO"
    camera_data.ortho_scale = 535
    camera_data.clip_end = 3000
    scene.camera = camera
    for name, location, energy, size in (
            ("Key", (-200, -350, 500), 3500000, 400),
            ("Fill", (300, 0, 350), 1800000, 350)):
        data = bpy.data.lights.new(name, "AREA")
        data.energy = energy
        data.size = size
        light = bpy.data.objects.new(name, data)
        scene.collection.objects.link(light)
        light.location = location
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    label_mat = material("PreviewLabel", (0.8, 0.8, 0.8))
    for x, title in ((-165, "ROD  /  160 cm"), (-15, "FLOAT  /  12 cm  /  view x7"),
                     (155, "FISHING SPOT  /  150 cm")):
        data = bpy.data.curves.new("PreviewLabel", "FONT")
        data.body = title
        data.align_x = "CENTER"
        data.size = 5.5
        obj = bpy.data.objects.new("PreviewLabel", data)
        scene.collection.objects.link(obj)
        obj.location = (x, -90, -35)
        obj.rotation_euler = camera.rotation_euler
        data.materials.append(label_mat)
    scene.render.filepath = str(out / "preview.png")
    bpy.ops.render.render(write_still=True)


def main():
    args = arguments()
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 0.01
    objects = [rod(), fishing_float(), marker()]
    bpy.context.view_layer.update()
    report = {"blender_version": bpy.app.version_string,
              "units": "centimetres", "fbx_axes": {"forward": "-Z", "up": "Y"},
              "preview": "1024x512; left rod, centre float enlarged x7, right marker",
              "meshes": {}}
    for obj, limit in zip(objects, LIMITS):
        stats = measure(obj)
        assert 0 < stats["triangles"] < limit
        assert stats["material_slots"] <= 4 and stats["vertex_colors"]
        stats["budget_exclusive"] = limit
        stats["pivot_cm"] = list(obj.location)
        stats["fbx_roundtrip_pass"] = export(obj, args.out)
        report["meshes"][obj.name] = stats
        log(f"{obj.name}: {stats['triangles']} triangles, {stats['size_cm']} cm")
    preview(objects, args.out)
    report["status"] = "PASS"
    (args.out / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    log(f"PASS: FBXs, preview and report written to {args.out}")


if __name__ == "__main__":
    main()
