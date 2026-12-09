"""Render comparable 1600x900 top and 45 degree reviews without saving the scene."""
import bpy, sys, math
from pathlib import Path
from mathutils import Vector
OUT=Path('C:/games/TamerOnline/Saved/World01Review')
VERSION=next((a.split('=')[1] for a in sys.argv if a.startswith('--version=')), 'v05')
SHIFT=0 if VERSION=='v04' else -109
VIEWS={'Aurora':((-139.5,-151,6),230),'Route1':((-140,41.5+SHIFT/2,6),300 if VERSION=='v04' else 205),'Verdélia':((-196,263+SHIFT,9),390)}
S=bpy.context.scene
S.render.engine='BLENDER_WORKBENCH'
S.render.resolution_x=1600; S.render.resolution_y=900; S.render.resolution_percentage=100
S.render.image_settings.file_format='PNG'
S.display.shading.light='STUDIO'; S.display.shading.studiolight_rotate_z=.4
S.display.shading.color_type='TEXTURE'; S.display.shading.show_shadows=True
S.display.shading.show_cavity=True; S.display.shading.cavity_type='BOTH'
S.display.shading.background_type='WORLD'; S.world.color=(.13,.20,.25)
for c in bpy.data.collections:
    if c.name in ('Pedreira','Celeste','Routes'): c.hide_render=True
camera=bpy.data.objects.new('V05_review_camera',bpy.data.cameras.new('V05_review_camera'))
S.collection.objects.link(camera); S.camera=camera; camera.data.type='ORTHO'; camera.data.clip_end=2000
for area,(target,span) in VIEWS.items():
    only=next((a.split('=')[1] for a in sys.argv if a.startswith('--only=')),None)
    if only and area!=only:continue
    for angle in ('top','45'):
        camera.location=Vector(target)+Vector((0,0,500) if angle=='top' else (0,-350,350))
        camera.rotation_euler=(Vector(target)-camera.location).to_track_quat('-Z','Y').to_euler()
        camera.data.ortho_scale=(300 if angle=='top' else span) if area=='Aurora' else (span if area!='Route1' else span*1.65)
        S.render.filepath=str(OUT/f'{VERSION}_{area}_{angle}.png')
        bpy.ops.render.render(write_still=True)
        print('RENDERED',S.render.filepath,flush=True)
