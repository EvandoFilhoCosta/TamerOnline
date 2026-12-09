"""Fit shore dressing, add moored skiff and metric stairs, and audit export invariants."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
from mathutils.bvhtree import BVHTree
STEP='06_finish';start(STEP)

def terrain_tree(area):
    vs=[];fs=[]
    for o in col(area,'Terrain').objects:
        if o.type!='MESH':continue
        n=len(vs);vs.extend(world_vertices(o).tolist());fs.extend([tuple(n+i for i in p.vertices) for p in o.data.polygons])
    return BVHTree.FromPolygons(vs,fs)

trees={a:terrain_tree(a) for a in ('Aurora','Route1','Verdélia')}
def ground(area,x,y):
    hit=trees[area].ray_cast(Vector((x,y,150)),Vector((0,0,-1)),200)[0]
    return hit.z if hit else None

# Re-seat near-water foliage after the bed edits. Sand keeps a clear playable frontage.
reseated=0;removed=0
for area in trees:
    for o in list(bpy.data.collections[area+'_Reference'].all_objects):
        if not o.instance_collection:continue
        if not any(c.name.endswith(' / '+k) for c in o.users_collection for k in ('Vegetation','Grass_chunks','Rocks')):continue
        x,y,z=o.location
        near=False
        if area=='Aurora':
            u=(x+187.5)*.916-(y+180)*.4;v=-(x+187.5)*.4-(y+180)*.916
            if abs(u)<19 and -4<v<30:
                bpy.data.objects.remove(o,do_unlink=True);removed+=1;continue
            near=math.hypot((x+90.5)/5.4,(y+140)/6.5)<1.8
        elif area=='Verdélia':near=math.hypot((x+300)/16,(y-103)/11)<1.6
        else:near=(math.hypot((x+175)/8,(y-16.83)/13.9)<1.8 or math.hypot((x+83)/23,(y-22.04)/18.53)<1.6)
        if near:
            gz=ground(area,x,y)
            if gz is not None:o.location.z=gz-.05;reseated+=1
# A small open skiff is moored beside the original wooden pier.
wood=bpy.data.materials.get('V05 wood')
if wood is None:
    wood=simple_mat('V05 wood',(.35,.26,.16))
    tex=wood.node_tree.nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str(OUT/'textures/wood.png'));tex.image.pack()
    p=next(n for n in wood.node_tree.nodes if n.type=='BSDF_PRINCIPLED');wood.node_tree.links.new(tex.outputs['Color'],p.inputs['Base Color']);wood.node_tree.nodes.active=tex
stone=bpy.data.materials['V05 stairs']
c=bpy.data.collections.new('ASSET_v05_skiff')
vs=[(-1,-2,0),(1,-2,0),(1.15,1.3,0),(0,2.4,0),(-1.15,1.3,0),(-.7,-1.8,-.65),(.7,-1.8,-.65),(.75,1,-.65),(0,1.8,-.65),(-.75,1,-.65)]
fs=[(i,(i+1)%5,(i+1)%5+5,i+5) for i in range(5)]+[(5,6,7,8,9)]
hull=mesh('V05_skiff_hull',vs,fs,c,wood);uv(hull,3)
for y in (-1,.8):uv(box('V05_skiff_seat',(0,y,-.15),(1.85,.32,.16),c,wood),3)
boat=bpy.data.objects.new('V05_moored_skiff',None);boat.instance_type='COLLECTION';boat.instance_collection=c
boat.location=(-207,-207,.45);boat.rotation_euler.z=-.4;col('Aurora','Structures').objects.link(boat)
# Stairs parallel to the city entrance ramp; the full-width main ramp remains clear.
for i in range(20):
    y=62+(i+.5)*.6;z=8.04+(i+1)*.2
    o=box('V05_Viridian_south_stair',(-130.5,y,z-.12),(3.5,.61,.24),col('Verdélia','Structures'),stone);uv(o,8)
# Entrance floors align to their existing paved approaches via short bevelled ramps.
for area in ('Aurora','Verdélia'):
    for o in list(bpy.data.collections[area+'_Reference'].all_objects):
        if not o.instance_collection or 'roof' in o.instance_collection.name:continue
        if not any(k in o.instance_collection.name for k in ('house','center','mart')):continue
        source=next((q for q in o.instance_collection.objects if q.type=='MESH'),None)
        if not source:continue
        pts=[o.matrix_world@Vector(v) for v in source.bound_box]
        x=o.location.x;y=min(p.y for p in pts)+.11;z=o.location.z+.125
        gz=ground(area,x,y-1.5)
        if gz is None:continue
        ramp=mesh('V05_door_approach',[(x-.95,y-1.5,gz+.02),(x+.95,y-1.5,gz+.02),(x+.95,y,z),(x-.95,y,z)],[(0,1,2,3)],col(area,'Paths'),bpy.data.materials['V05 stone']);uv(ramp,8)
save(STEP,{'shore_instances_reseated':reseated,'beach_vegetation_removed':removed,
           'skiff_length_m':4.4,'city_stair_width_m':3.5,'city_stair_rise_m':.2,'city_stair_tread_m':.6})
