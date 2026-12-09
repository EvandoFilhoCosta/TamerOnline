"""Local only (2026-10-14): the rest of the pack's clothes, its hats and its glasses, on the two pack bodies.

The same recipe as prepare_modular_character_sample.py, for what it left out: skinned clothes are moved onto each body's
canonical rig after the rest-pose check; a hat or glasses (no usable weights) is placed at the head joint and weighted
whole to the head bone, so Unreal imports it on the body's skeleton like any piece of clothing. A piece that fails the
check is left out and listed (never forced). The pack's region maps become the project's dye masks (TGA).
Writes into docs/maps/_ThirdParty/ModularStylizedCharacter/Prepared (never committed) and wardrobe.json there.
  blender --background --factory-startup --python Tools/blender/prepare_modular_wardrobe.py
The last line is "[PT] RESULT OK ..." or a Python error.
"""
import bpy
import json
import numpy as np
from pathlib import Path
from mathutils import Matrix

ROOT = Path(__file__).resolve().parents[2]
LOCAL = ROOT / 'docs/maps/_ThirdParty/ModularStylizedCharacter'
SOURCE = LOCAL / 'Assets/Rukha93/ModularAnimeCharacter/Assets/Meshes'
TEXTURES = LOCAL / 'Assets/Rukha93/ModularAnimeCharacter/Assets/Textures'
OUTPUT = LOCAL / 'Prepared'

# Exported name (after the body letter) -> source FBX ('{g}' is the body letter). The shoes exist only as F_ files;
# the existing sneakers and boots showed they fit both bodies (the rest-pose check below says so again).
CLOTHES = {
    'top_004_shirt': '{g}_top.004_shirt', 'top_005_shirtvest': '{g}_top.005_shirtvest',
    'top_006_openshirt': '{g}_top.006_openshirt+T', 'top_008_longsleeved': '{g}_top.008_longsleeved',
    'bot_005_bigshorts': '{g}_bot.005_bigshorts',
    'shoes_003_flipflop': 'F_shoes.003_flipflop', 'shoes_004_sandals': 'F_shoes.004_sandals',
    'shoes_005_highboots': 'F_shoes.005_highboots', 'shoes_006_lowsneakers': 'F_shoes.006_lowsneakers',
    'shoes_007_chelsea': 'F_shoes.007_chelsea',
    'outfit_001_overalls': '{g}_outfit.001_overalls', 'outfit_002': '{g}_outfit.002', 'outfit_003': '{g}_outfit.003',
    'outfit_004': '{g}_outfit.004',
}
# Worn on the head: placed at the head joint, weighted whole to the head bone.
HEADWEAR = {
    'Acc_Cap': 'C_hat.001_baseballcap', 'Acc_Beanie': 'C_hat.002_beanie', 'Acc_Helmet': 'C_hat.003_racerhelmet',
    'Acc_GlassesSquare': 'C_glasses.01_square', 'Acc_GlassesRound': 'C_glasses.02_round',
}
# Dye masks: name -> (region map, project channel: 0 head, 1 body, 2 legs, 3 feet).
MASKS = {
    'top004': ('tops/mat_top.004_RGBMap.png', 1), 'vest': ('tops/mat_top.005_RGBMap.png', 1),
    'openshirt': ('tops/mat_top.006_RGBMap.png', 1), 'longsleeve': ('tops/mat_top.008_longsleevedshirt_RGBMap-FLAT.png', 1),
    'bigshorts': ('bot/mat_bot.005_shorts_RGBMap.png', 2),
    'flipflop': ('shoes/mat_shoes.003_flipflop_RGBMap.png', 3), 'sandals': ('shoes/mat_shoes.004_sandals_RGBMap.png', 3),
    'highboots': ('shoes/mat_shoes.005_boots_RGBMap.png', 3), 'lowsneaker': ('shoes/mat_shoes.006_lowsneaker_RGBMap.png', 3),
    'chelsea': ('shoes/mat_shoes.007_chelsea_RGBMap.png', 3),
    'overalls': ('outfits/mat_overalls_RGBMap.png', 1), 'outfit2': ('outfits/mat_outfit.002_RGBMap.png', 1),
    'outfit3': ('outfits/mat_outfit.003_RGBMap.png', 1), 'outfit4': ('outfits/mat_outfit.004_RGBMap.png', 1),
    'cap': ('accessories/mat_hat.01_baseballcap_RGBMap.png', 0), 'beanie': ('accessories/mat_hat.02_beanie_RGBMap.png', 0),
    'helmet': ('accessories/mat_hat.03_racerhelmet_RGBMap.png', 0),
    'glassessquare': ('accessories/mat_glasses_02_square_RGBMap.png', 0), 'glassesround': ('accessories/mat_glasses_02_round_RGBMap.png', 0),
}


def imported(name):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(SOURCE / (name + '.fbx')), use_anim=False, ignore_leaf_bones=False)
    added = set(bpy.data.objects) - before
    return next((o for o in added if o.type == 'ARMATURE'), None), sorted((o for o in added if o.type == 'MESH'), key=lambda o: o.name)


def export(name, objects):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[-1]
    bpy.ops.export_scene.fbx(filepath=str(OUTPUT / (name + '.fbx')), use_selection=True, object_types={'ARMATURE', 'MESH'},
                             add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')


def problem_with(canonical, rig, pieces):
    rest = {bone.name: bone for bone in canonical.data.bones}
    other = {bone.name: bone for bone in rig.data.bones}
    used = set()
    for piece in pieces:
        for vertex in piece.data.vertices:
            for group in vertex.groups:
                if group.weight > 0:
                    used.add(piece.vertex_groups[group.group].name)
    for name in used:
        if name not in rest or name not in other:
            return 'missing weighted bone ' + name
        delta = max(abs(rest[name].matrix_local[i][j] - other[name].matrix_local[i][j]) for i in range(4) for j in range(4))
        if delta > 0.001:
            return 'weighted rest bone ' + name + ' delta=' + str(delta)
    return None


def convert_mask(source, destination, channel):
    image = bpy.data.images.load(str(source), check_existing=False)
    pixels = np.empty(len(image.pixels), dtype=np.float32)
    image.pixels.foreach_get(pixels)
    pixels = pixels.reshape((-1, 4))
    converted = np.zeros_like(pixels)
    converted[:, channel] = np.max(pixels[:, :3], axis=1)
    result = bpy.data.images.new('PT_' + destination.stem, width=image.size[0], height=image.size[1], alpha=True)
    result.pixels.foreach_set(converted.ravel())
    result.filepath_raw = str(destination)
    result.file_format = 'TARGA'
    result.save()
    bpy.data.images.remove(result)
    bpy.data.images.remove(image)


rows, skipped = [], []
for gender in ('M', 'F'):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    canonical, meshes = imported(gender + '_body')
    for mesh in meshes:
        bpy.data.objects.remove(mesh, do_unlink=True)
    rest = {bone.name: bone for bone in canonical.data.bones}
    for suffix, source in CLOTHES.items():
        name = gender + '_' + suffix
        if not (SOURCE / (source.format(g=gender) + '.fbx')).is_file():
            skipped.append({'sample': name, 'reason': 'no source file'})
            continue
        rig, pieces = imported(source.format(g=gender))
        problem = 'no rig' if rig is None else problem_with(canonical, rig, pieces)
        if problem:
            skipped.append({'sample': name, 'reason': problem})
            for obj in pieces + ([rig] if rig else []):
                bpy.data.objects.remove(obj, do_unlink=True)
            continue
        for piece in pieces:
            for modifier in piece.modifiers:
                if modifier.type == 'ARMATURE':
                    modifier.object = canonical
            world = piece.matrix_world.copy()
            piece.parent = canonical
            piece.matrix_world = world
        bpy.data.objects.remove(rig, do_unlink=True)
        export(name, [canonical] + pieces)
        rows.append({'gender': gender, 'sample': name, 'attachment': 'skinned', 'triangles': sum(len(p.data.loop_triangles) for p in pieces)})
        for piece in pieces:
            bpy.data.objects.remove(piece, do_unlink=True)
    # Headwear: the pack models it around the origin, to hang from the head joint (as its hairs).
    head_at = canonical.matrix_world @ rest['CC_Base_Head'].head_local
    for suffix, source in HEADWEAR.items():
        name = gender + '_' + suffix
        rig, pieces = imported(source)
        bpy.context.view_layer.update()
        worlds = {piece.name: piece.matrix_world.copy() for piece in pieces}
        for piece in pieces:
            piece.parent = None
            piece.matrix_world = worlds[piece.name]
            for modifier in list(piece.modifiers):
                if modifier.type == 'ARMATURE':
                    piece.modifiers.remove(modifier)
        if rig:
            bpy.data.objects.remove(rig, do_unlink=True)
        bpy.ops.object.select_all(action='DESELECT')
        for piece in pieces:
            piece.select_set(True)
        bpy.context.view_layer.objects.active = pieces[0]
        if len(pieces) > 1:
            bpy.ops.object.join()
        wear = bpy.context.view_layer.objects.active
        bpy.context.view_layer.update()
        wear.data.transform(canonical.matrix_world.inverted() @ Matrix.Translation(head_at) @ wear.matrix_world)
        for group in list(wear.vertex_groups):
            wear.vertex_groups.remove(group)
        wear.vertex_groups.new(name='CC_Base_Head').add(list(range(len(wear.data.vertices))), 1.0, 'REPLACE')
        wear.modifiers.new('Armature', 'ARMATURE').object = canonical
        wear.parent = canonical
        wear.matrix_parent_inverse = Matrix.Identity(4)
        wear.matrix_basis = Matrix.Identity(4)
        wear.name = name
        export(name, [canonical, wear])
        rows.append({'gender': gender, 'sample': name, 'attachment': 'head', 'triangles': len(wear.data.loop_triangles)})
        bpy.data.objects.remove(wear, do_unlink=True)

for name, (relative, channel) in MASKS.items():
    convert_mask(TEXTURES / relative, OUTPUT / ('DyeMask_' + name + '.tga'), channel)
(OUTPUT / 'wardrobe.json').write_text(json.dumps({'prepared': rows, 'skipped': skipped}, indent=2), encoding='utf-8')
print(f'[PT] RESULT OK {len(rows)} pieces prepared, {len(skipped)} left out: ' + ', '.join(s['sample'] + ' (' + s['reason'] + ')' for s in skipped), flush=True)
