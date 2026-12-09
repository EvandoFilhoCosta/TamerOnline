"""Visual review corrections: water colour, clean floors, broad beach, lab dome ribs."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='08_surface_fix';start(STEP)
# Texture-only water colour; the authored water elevations and geometry remain untouched.
size=1024;y,x=np.mgrid[0:size,0:size]/size
color=np.ones((size,size,4),np.float32)
wave=.018*np.sin(math.tau*(x*11+y*7))+.012*np.cos(math.tau*(x*23-y*17))
color[:,:,:3]=np.array((.09,.34,.40))+wave[:,:,None]
im=bpy.data.images.new('V05_water_albedo',width=size,height=size);im.pixels.foreach_set(color.ravel());im.filepath_raw=str(OUT/'textures/water.png');im.file_format='PNG';im.save();im.pack()
water=simple_mat('V05 water',(.09,.34,.40));tex=water.node_tree.nodes.new('ShaderNodeTexImage');tex.image=im
p=next(n for n in water.node_tree.nodes if n.type=='BSDF_PRINCIPLED');water.node_tree.links.new(tex.outputs[0],p.inputs['Base Color']);water.node_tree.nodes.active=tex
for area in ('Aurora','Route1','Verdélia'):
    for o in col(area,'Water').objects:
        if o.type=='MESH':o.data.materials.clear();o.data.materials.append(water);uv(o,20)
# Ground must not cover the new interior floor. Flatten only the footprint under each building.
pads=[]
for area in ('Aurora','Verdélia'):
    for o in bpy.data.collections[area+'_Reference'].all_objects:
        if not o.instance_collection or 'roof' in o.instance_collection.name:continue
        if not any(k in o.instance_collection.name for k in ('house','center','mart')):continue
        src=next((q for q in o.instance_collection.objects if q.name.startswith('V05_') and 'walls' in q.name),None)
        if not src:continue
        q=np.array([o.matrix_world@Vector(v) for v in src.bound_box]);lo=q.min(axis=0);hi=q.max(axis=0)
        pads.append((area,lo[0],hi[0],lo[1]+.12,hi[1],o.location.z+.10))
pads.append(('Aurora',-152,-127,-127,-111,10.10))
for area in ('Aurora','Verdélia'):
    for o in col(area,'Terrain').objects:
        if o.type!='MESH':continue
        a=world_vertices(o)
        for ar,x0,x1,y0,y1,z in pads:
            if ar!=area:continue
            inside=(a[:,0]>x0)&(a[:,0]<x1)&(a[:,1]>y0)&(a[:,1]<y1)
            a[inside,2]=z
        set_world(o,a)
# Roof silhouette: metal meridian ribs distinguish the observatory dome.
mat=bpy.data.materials['V05 stone'];cx,cy,base=-131,-115.6,18.1
for k in range(8):
    vs=[];fs=[];angle=k*math.tau/8
    for j in range(17):
        t=j*math.pi/32;r=3.625*math.cos(t);z=base+3.625*math.sin(t)
        for da in (-.012,.012):vs.append((cx+r*math.cos(angle+da),cy+r*math.sin(angle+da),z))
    fs=[(j*2,j*2+1,j*2+3,j*2+2) for j in range(16)]
    o=mesh('V05_lab_dome_rib',vs,fs,col('Aurora','Roofs'),mat);uv(o,8)
# Mooring line, a narrow solid strip from skiff bow to the pier's outer rail.
wood=bpy.data.materials['V05 wood']
rope=mesh('V05_skiff_mooring',[(-206,-205,.45),(-205.94,-205,.45),(-201.94,-202.5,2.7),(-202,-202.5,2.7)],[(0,1,2,3)],col('Aurora','Structures'),wood);uv(rope,2)
path_inventory={}
for area in ('Aurora','Route1','Verdélia'):
    path_inventory[area]=[(o.name,o.type,o.instance_collection.name if o.instance_collection else '') for o in col(area,'Paths').objects][:12]
save(STEP,{'floor_pads':len(pads),'water_z_unchanged':True,'path_inventory':path_inventory})
