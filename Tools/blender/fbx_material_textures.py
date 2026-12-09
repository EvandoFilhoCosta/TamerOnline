"""Which colour image each material of an FBX uses, as JSON: the creature importer's answer for packs whose material
slots carry no part name ("Material__10": the X Y pack). Run by m2s3_import_placeholders.py:
  blender --background --factory-startup --python Tools/blender/fbx_material_textures.py -- <file.fbx> <out.json>
Writes {material name: image file name (no folder)}; a material with no image is left out.
"""
import json
import os
import sys

import bpy

args = sys.argv[sys.argv.index("--") + 1:]
fbx_path, out_path = args[0], args[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx_path)
found = {}
for material in bpy.data.materials:
    if not material.use_nodes:
        continue
    principled = next((n for n in material.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
    image = None
    if principled is not None and principled.inputs[0].is_linked:
        node = principled.inputs[0].links[0].from_node
        image = getattr(node, "image", None)
    if image is None:
        image = next((n.image for n in material.node_tree.nodes if n.type == "TEX_IMAGE" and n.image), None)
    if image is not None:
        found[material.name] = os.path.basename(image.filepath or image.name)
with open(out_path, "w", encoding="utf-8") as out:
    json.dump(found, out, indent=1)
print(f"[PT] {len(found)} materials with an image -> {out_path}")
