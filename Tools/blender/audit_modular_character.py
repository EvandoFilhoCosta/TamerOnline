"""Read local FBX geometry/rig evidence without executing any Unity scripts. Blender background CLI."""
import bpy
from pathlib import Path
import json
import hashlib

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'docs/maps/_ThirdParty/ModularStylizedCharacter/Assets/Rukha93/ModularAnimeCharacter'
OUTPUT = ROOT / 'docs/maps/_ThirdParty/ModularStylizedCharacter/blender-audit.json'
rows = []
for path in sorted(SOURCE.rglob('*.fbx')):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path), use_anim=True, ignore_leaf_bones=False)
    meshes = []
    for obj in bpy.data.objects:
        if obj.type != 'MESH':
            continue
        mesh = obj.data
        mesh.calc_loop_triangles()
        meshes.append({'name': obj.name, 'vertices': len(mesh.vertices), 'triangles': len(mesh.loop_triangles),
                       'materials': [slot.material.name if slot.material else '' for slot in obj.material_slots],
                       'uv_layers': len(mesh.uv_layers), 'dimensions_m': list(obj.dimensions),
                       'groups': len(obj.vertex_groups),
                       'unweighted_vertices': sum(not any(g.weight > 0 for g in vertex.groups) for vertex in mesh.vertices),
                       'morphs': [key.name for key in mesh.shape_keys.key_blocks] if mesh.shape_keys else [],
                       'matrix_world': [list(row) for row in obj.matrix_world]})
    rigs = []
    for obj in bpy.data.objects:
        if obj.type != 'ARMATURE':
            continue
        bones = [{'name': bone.name, 'parent': bone.parent.name if bone.parent else None,
                  'head': [round(x, 6) for x in bone.head_local], 'tail': [round(x, 6) for x in bone.tail_local],
                  'matrix': [[round(x, 6) for x in row] for row in bone.matrix_local]}
                 for bone in obj.data.bones]
        rigs.append({'name': obj.name, 'bones': bones,
                     'signature': hashlib.sha256(json.dumps(bones, sort_keys=True).encode()).hexdigest()})
    rows.append({'path': path.relative_to(SOURCE).as_posix(), 'meshes': meshes, 'rigs': rigs,
                 'actions': [{'name': action.name, 'frames': list(action.frame_range)} for action in bpy.data.actions]})
    print('[PTAUDIT]', path.name, sum(m['triangles'] for m in meshes), 'triangles', flush=True)
OUTPUT.write_text(json.dumps({'source': str(SOURCE), 'files': rows}, indent=2), encoding='utf-8')
print('[PT] RESULT OK', len(rows), 'FBX audited', flush=True)
