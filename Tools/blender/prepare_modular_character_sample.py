"""Prepare two complete local characters on each pack body rig, never the project mannequin."""
import bpy
import json
import numpy as np
import shutil
from pathlib import Path
from mathutils import Matrix

ROOT = Path(__file__).resolve().parents[2]
LOCAL = ROOT / 'docs/maps/_ThirdParty/ModularStylizedCharacter'
SOURCE = LOCAL / 'Assets/Rukha93/ModularAnimeCharacter/Assets/Meshes'
OUTPUT = LOCAL / 'Prepared'
OUTPUT.mkdir(exist_ok=True)

def imported(name):
    before=set(bpy.data.objects)
    # Some terminal body twist bones carry real weights. Never drop terminals by an exporter convention.
    bpy.ops.import_scene.fbx(filepath=str(SOURCE/(name+'.fbx')), use_anim=False, ignore_leaf_bones=False)
    added=set(bpy.data.objects)-before
    return next((o for o in added if o.type=='ARMATURE'),None), sorted(
        (o for o in added if o.type=='MESH'), key=lambda obj: obj.name)

def export(name, objects):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects: obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[-1]
    bpy.ops.export_scene.fbx(filepath=str(OUTPUT/(name+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'}, add_leaf_bones=False, bake_anim=False,
        mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')

def compatibility(canonical, rig, pieces):
    rest={bone.name:bone for bone in canonical.data.bones}
    other={bone.name:bone for bone in rig.data.bones}
    used=set()
    for piece in pieces:
        for vertex in piece.data.vertices:
            for group in vertex.groups:
                if group.weight>0: used.add(piece.vertex_groups[group.group].name)
    for name in used:
        if name not in rest or name not in other: return rest,'missing weighted bone '+name
        delta=max(abs(rest[name].matrix_local[i][j]-other[name].matrix_local[i][j]) for i in range(4) for j in range(4))
        if delta>0.001: return rest,'weighted rest bone '+name+' delta='+str(delta)
    return rest,None

def compatible(canonical, rig, pieces, label):
    rest,problem=compatibility(canonical,rig,pieces)
    if problem: raise ValueError('Incompatible '+label+': '+problem)
    return rest

def convert_mask(source, destination, channel, accent=None):
    """Union the pack's authored RGB regions into the project's Head/Body/Legs/Feet channel.

    accent: another channel for the pack's blue region (a shirt's tie, F33 of 18/10): a top never uses the Head
    channel, so its tie takes that dye and gets a colour of its own."""
    image=bpy.data.images.load(str(source),check_existing=False)
    source_pixels=np.empty(len(image.pixels),dtype=np.float32)
    image.pixels.foreach_get(source_pixels)
    source_pixels=source_pixels.reshape((-1,4))
    converted=np.zeros_like(source_pixels)
    converted[:,channel]=np.max(source_pixels[:,:3],axis=1)
    if accent is not None:
        tie=source_pixels[:,2]>0.2
        converted[tie,accent]=converted[tie,channel]
        converted[tie,channel]=0.0
    result=bpy.data.images.new('PT_'+destination.stem,width=image.size[0],height=image.size[1],alpha=True)
    result.pixels.foreach_set(converted.ravel())
    result.filepath_raw=str(destination);result.file_format='TARGA';result.save()
    bpy.data.images.remove(result)
    bpy.data.images.remove(image)

rows=[]
import os
HAIR_PLACEMENT=os.environ.get('PT_HAIR_PLACEMENT','joint')
hair_sources=(('Buzzcut','C_hair_buzzcut'),('Short','C_hair_short.001'),('Medium','C_hair_medium.001'),
              ('Long','C_hair_long.001'),('Bangs','C_hair_bangs.001'),('Curly','C_hair_curly.001'),
              ('Afro','C_hair_afro.001'),('Short2','C_hair_short.002'))
for gender in ('M','F'):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    canonical,meshes=imported(gender+'_body')
    # Preserve each authored body segment as a material section. Outfit visibility can name exact segments.
    for mesh in meshes:
        slot=bpy.data.materials.new(mesh.name)
        mesh.data.materials.clear(); mesh.data.materials.append(slot)
    bpy.ops.object.select_all(action='DESELECT')
    for mesh in meshes: mesh.select_set(True)
    bpy.context.view_layer.objects.active=meshes[0]
    bpy.ops.object.join()
    base=bpy.context.view_layer.objects.active
    base.name=gender+'_Base'
    export(base.name,[canonical,base])
    rest={bone.name:bone for bone in canonical.data.bones}
    samples=(('head.001',gender+'_head.001'),('top.001_shirt',gender+'_top.001_shirt'),
             ('bot.001_pants',gender+'_bot.001_pants'),('top.002_jacket',gender+'_top.002_jacket'),
             ('bot.002_shorts',gender+'_bot.002_shorts'),('shoes.002_sneakers','F_shoes.002_sneakers'),
             ('top.003_sweater',gender+'_top.003_sweater'),('top.009_hoodie',gender+'_top.009_hoodie'),
             ('top.011_blazer',gender+'_top.011_blazer'),('top.010_shirtandtie',gender+'_top.010_shirtandtie'),
             ('bot.003_shortskirt',gender+'_bot.003_shortskirt'),('bot.004_skinnyjeans',gender+'_bot.004_skinnyjeans'),
             ('shoes.001_boots','F_shoes.001_boots'))
    for suffix,source in samples:
        rig,pieces=imported(source)
        if rig is None: raise ValueError('Skinned sample without rig')
        compatible(canonical,rig,pieces,gender+' '+suffix)
        for piece in pieces:
            for modifier in piece.modifiers:
                if modifier.type=='ARMATURE': modifier.object=canonical
            world=piece.matrix_world.copy(); piece.parent=canonical; piece.matrix_world=world
        bpy.data.objects.remove(rig,do_unlink=True)
        name=gender+'_'+suffix.replace('.','_')
        export(name,[canonical]+pieces)
        rows.append({'gender':gender,'sample':name,'canonical_bones':len(rest),'triangles':sum(len(p.data.loop_triangles) for p in pieces)})
        for piece in pieces: bpy.data.objects.remove(piece,do_unlink=True)
    # Preserve compatible authored hair weights. Only an unweighted/incompatible style is baked into this
    # body's head-bone space for a rigid identity attachment.
    head_world=canonical.matrix_world @ rest['CC_Base_Head'].matrix_local
    for style,source in hair_sources:
        rig,pieces=imported(source)
        problem=None
        if rig: _,problem=compatibility(canonical,rig,pieces)
        name=gender+'_Hair_'+style
        if rig and problem is None:
            for piece in pieces:
                for modifier in piece.modifiers:
                    if modifier.type=='ARMATURE': modifier.object=canonical
                world=piece.matrix_world.copy();piece.parent=canonical;piece.matrix_world=world
            bpy.data.objects.remove(rig,do_unlink=True)
            export(name,[canonical]+pieces)
            rows.append({'gender':gender,'sample':name,'attachment':'skinned','canonical_bones':len(rest),
                         'triangles':sum(len(piece.data.loop_triangles) for piece in pieces)})
            for piece in pieces: bpy.data.objects.remove(piece,do_unlink=True)
            continue
        # The style's own rig can't drive it here: it rides the head. Its world placement is read while its rig still
        # exists (the rig carries the import scale), then every vertex is weighted to the body's head bone, so Unreal
        # imports it on the body's skeleton like any piece of clothing (no bone-space offset to guess).
        bpy.context.view_layer.update()
        worlds={piece.name:piece.matrix_world.copy() for piece in pieces}
        for piece in pieces:
            piece.parent=None;piece.matrix_world=worlds[piece.name]
            for modifier in list(piece.modifiers):
                if modifier.type=='ARMATURE': piece.modifiers.remove(modifier)
        if rig: bpy.data.objects.remove(rig,do_unlink=True)
        bpy.ops.object.select_all(action='DESELECT')
        for piece in pieces: piece.select_set(True)
        bpy.context.view_layer.objects.active=pieces[0]
        if len(pieces)>1: bpy.ops.object.join()
        hair=bpy.context.view_layer.objects.active
        bpy.context.view_layer.update()
        # The pack models a hair around the origin, to hang from the head joint: it is moved to that joint of this body
        # (HAIR_PLACEMENT picks how; the joint's position alone, or the whole bone frame).
        head_at=canonical.matrix_world @ rest['CC_Base_Head'].head_local
        placement=head_world if HAIR_PLACEMENT=='bone' else Matrix.Translation(head_at)
        hair.data.transform(canonical.matrix_world.inverted() @ placement @ hair.matrix_world)
        for group in list(hair.vertex_groups): hair.vertex_groups.remove(group)
        hair.vertex_groups.new(name='CC_Base_Head').add(list(range(len(hair.data.vertices))),1.0,'REPLACE')
        hair.modifiers.new('Armature','ARMATURE').object=canonical
        hair.parent=canonical;hair.matrix_parent_inverse=Matrix.Identity(4);hair.matrix_basis=Matrix.Identity(4)
        hair.name=name
        export(name,[canonical,hair])
        rows.append({'gender':gender,'sample':name,'attachment':'skinned','head_only':True,
                     'rigid_reason':problem or 'source has no armature/weights',
                     'triangles':len(hair.data.loop_triangles)})
        bpy.data.objects.remove(hair,do_unlink=True)

# The exact Unity material _RGB_Map properties were resolved through their GUIDs in unity-reference-audit.json.
# Convert those authored region maps, without recolouring or synthesizing pixels.
textures=LOCAL/'Assets/Rukha93/ModularAnimeCharacter/Assets/Textures'
for name,(relative,*channel) in {
    'shirt':('tops/mat_top.001_shirt_RGBMap - A.png',1),'pants':('bot/mat_bot.001_pants_RGBMap.png',2),
    'sneakers':('shoes/mat_shoes.002_sneakers_RGBMap.png',3),'jacket':('tops/mat_top.002_jacket_RGBMap.png',1),
    'shorts':('bot/mat_bot.002_shorts_RGBMap.png',2),
    'sweater':('tops/mat_top.003_RGBMap.png',1),'hoodie':('tops/mat_top.009_hoodie_RGBMap.png',1),
    'blazer':('tops/mat_top.011_blazer_RGBMap.png',1),'shirttie':('tops/mat_top.010_shirt+tie_RGBMap.png',1,0),
    'skirt':('bot/mat_bot.003_shortskirt_RGBMap.png',2),'skinny':('bot/mat_bot.004_skinny_RGBMap.png',2),
    'boots':('shoes/mat_boots_RGBMap.png',3)}.items():
    convert_mask(textures/relative,OUTPUT/('DyeMask_'+name+'.tga'),*channel)
# Unreal treats a final '.1001' token as a UDIM tile. Preserve the exact bytes under deterministic local names so
# these single-tile pack textures import as ordinary Texture2D assets rather than virtual-texture UDIM blocks.
for name,relative in {
    'Body_M_RGB.png':'body_M/mat_body_RGBMap.1002.png','Body_M_Normal.png':'body_M/mat_body_Normal.1002.png',
    'Body_F_RGB.png':'body_F/mat_body_RGBMap.1002.png','Body_F_Normal.png':'body_F/mat_body_Normal.1002.png',
    'Face_M_RGB.png':'body_M/mat_body_RGBMap.1001.png','Face_M_Normal.png':'body_M/mat_body_Normal.1001.png',
    'Face_F_RGB.png':'body_F/mat_body_RGBMap.1001.png','Face_F_Normal.png':'body_F/mat_body_Normal.1001.png',
    'Eye_RGB.png':'body/mat_eye_RGBMap.1001.png','Brows_Normal.png':'body/mat_eyebrows_Normal.1001.png',
    'Mouth_RGB.png':'body/mat_mouth_RGBMap.1001.png','Mouth_Normal.png':'body/mat_mouth_Normal.1001.png'}.items():
    shutil.copyfile(textures/relative,OUTPUT/name)
(OUTPUT/'manifest.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
print('[PT] RESULT OK prepared two bodies, six rigid hairs, five outfits and authored TGA masks',flush=True)
