"""L_World01's lab walls cut out of Aurora's plain structures, for the pirate starting island's town (pirate_town.py).

Run headless (the source FBX is the local World01 export, Saved/World01, never committed):
  blender --background --factory-startup --python Tools/blender/pirate_lab_extract.py
Writes Saved/Pirate/SM_PT_PirateLab.fbx: every loose part of Plain_Structures inside the lab roof's footprint (and a
margin), its footprint middle on the origin and its floor at 0 (the lab's front is -X, as in L_World01).
"""
import os

import bmesh
import bpy
from mathutils import Vector

PROJECT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE = os.path.join(PROJECT, "Saved", "World01", "Aurora", "Plain_Structures.fbx")
TARGET = os.path.join(PROJECT, "Saved", "Pirate", "SM_PT_PirateLab.fbx")
# The lab roof's middle in Blender metres (L_World01's (-11900, -13950) cm, its Y flipped), its half sizes, a margin.
CX, CY, HX, HY, MARGIN = -119.0, 139.5, 8.325, 12.905, 0.6

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SOURCE)
source = bpy.context.scene.objects[0]
bpy.context.view_layer.objects.active = source
source.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="DESELECT")
bm = bmesh.from_edit_mesh(source.data)
seen = set()
kept = 0
for start in bm.verts:
    if start.index in seen:
        continue
    stack, part = [start], []
    seen.add(start.index)
    while stack:
        vert = stack.pop()
        part.append(vert)
        for edge in vert.link_edges:
            other = edge.other_vert(vert)
            if other.index not in seen:
                seen.add(other.index)
                stack.append(other)
    points = [source.matrix_world @ v.co for v in part]
    low = [min(p[i] for p in points) for i in range(3)]
    high = [max(p[i] for p in points) for i in range(3)]
    if low[0] >= CX - HX - MARGIN and high[0] <= CX + HX + MARGIN and low[1] >= CY - HY - MARGIN and high[1] <= CY + HY + MARGIN:
        for v in part:
            v.select = True
        kept += 1
bm.select_flush(True)  # the faces and edges of the chosen vertices go with them
bmesh.update_edit_mesh(source.data)
bpy.ops.mesh.separate(type="SELECTED")
bpy.ops.object.mode_set(mode="OBJECT")
lab = [o for o in bpy.context.scene.objects if o != source][0]
corners = [lab.matrix_world @ Vector(c) for c in lab.bound_box]
floor = min(c[2] for c in corners)
bpy.data.objects.remove(source)
bpy.context.scene.cursor.location = (CX, CY, floor)
bpy.ops.object.select_all(action="SELECT")
bpy.context.view_layer.objects.active = lab
bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
lab.location = (0.0, 0.0, 0.0)
lab.name = "SM_PT_PirateLab"
# Faces pointing out (the cut-out walls came lit from inside: black on the shaded side in the game).
bpy.context.view_layer.objects.active = lab
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.mesh.normals_make_consistent(inside=False)
bpy.ops.object.mode_set(mode="OBJECT")
os.makedirs(os.path.dirname(TARGET), exist_ok=True)
bpy.ops.export_scene.fbx(filepath=TARGET, use_selection=True, apply_unit_scale=True, bake_space_transform=False, mesh_smooth_type="FACE")
print(f"[PT] lab: {kept} parts, {len(lab.data.polygons)} faces, floor at {floor:.3f} m, written to {TARGET}")
