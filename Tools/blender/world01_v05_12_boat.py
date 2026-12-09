"""Raise the skiff gunwale above the unchanged 0.65 m sea after visual review."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='12_boat';start(STEP)
boat=bpy.data.objects['V05_moored_skiff'];boat.location.z=1.05
rope=bpy.data.objects['V05_skiff_mooring']
for v in rope.data.vertices:
    if v.co.z<1:v.co.z=1.05
save(STEP,{'sea_z_m':.65,'gunwale_z_m':1.05,'hull_bottom_z_m':.40})
