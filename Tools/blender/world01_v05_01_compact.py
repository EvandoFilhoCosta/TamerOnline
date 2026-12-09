"""Move Verdélia intact; shorten Route 1 ground while translating its rigid props."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='01_compact';start(STEP)
for o in bpy.data.collections['Viridian_Reference'].all_objects:
    if not o.parent:o.location.y+=SHIFT
for o in bpy.data.collections['Route1_Reference'].all_objects:
    if o.parent:continue
    # Landscape and path meshes have world-space vertices. Props retain their shape.
    landscape=any(c.name.endswith(' / '+k) for c in o.users_collection for k in ('Terrain','Paths','Water'))
    if o.type=='MESH' and landscape:
        a=world_vertices(o);a[:,1]=-88+(a[:,1]+88)*RATIO;set_world(o,a)
    else:
        y=o.matrix_world.translation.y
        if o.type=='MESH':y=float(world_vertices(o)[:,1].mean())
        o.location.y+=(y+88)*(RATIO-1)
# Beach: widen the existing southwest bathing cove to a 30 m sand frontage.
for o in col('Aurora','Terrain').objects:
    if o.type!='MESH':continue
    a=world_vertices(o);x=a[:,0]+139.5;y=a[:,1]+144
    u=(x+48)*.916-(y+36)*.4;v=-(x+48)*.4-(y+36)*.916
    weight=(1-smooth((abs(u)-15)/6))*smooth((v+12)/8)*(1-smooth((v-30)/5))
    profile=np.interp(v,[-12,-4,10,24,30,35],[5.2,2.3,.65,-.85,-1.55,-3])
    a[:,2]=a[:,2]*(1-weight)+profile*weight;set_world(o,a)
save(STEP,{'pallet_center':[-139.5,-144],'viridian_center':[-120,154],
           'center_distance_m':math.hypot(19.5,298),'route_length_m':150,
           'viridian_translation_m':[0,-109,0],'beach_frontage_m':30,'building_scales_unchanged':True})
