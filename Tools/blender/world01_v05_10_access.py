"""Constrain painted walking surfaces to safe gradients after route compaction and shore lowering."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
from mathutils.bvhtree import BVHTree
STEP='10_access';start(STEP)
MAX_EDGE_SLOPE=math.tan(math.radians(17))
ITERATIONS=600
report={}
for area in ('Route1','Verdélia'):
    objects=[o for o in col(area,'Terrain').objects if o.type=='MESH'];arrays=[];weights=[];edges=[];offset=0
    for o in objects:
        a=world_vertices(o);arrays.append(a)
        mask=np.zeros(len(a),np.float32)
        for key in ('RoutePath','UrbanPave'):
            attr=o.data.color_attributes.get(key)
            if attr and attr.domain=='POINT':
                values=np.empty(len(a)*4,np.float32);attr.data.foreach_get('color',values);mask=np.maximum(mask,values.reshape(-1,4)[:,0])
        weights.append(mask)
        e=np.empty(len(o.data.edges)*2,np.int32);o.data.edges.foreach_get('vertices',e);edges.append(e.reshape(-1,2)+offset);offset+=len(a)
    a=np.concatenate(arrays);mask=np.concatenate(weights)
    xy,inverse=np.unique(np.round(a[:,:2],4),axis=0,return_inverse=True)
    counts=np.bincount(inverse);z=np.bincount(inverse,weights=a[:,2])/counts
    m=np.zeros(len(xy));np.maximum.at(m,inverse,mask)
    e=inverse[np.concatenate(edges)];e=np.unique(np.sort(e,axis=1),axis=0)
    e=e[(m[e[:,0]]>.15)&(m[e[:,1]]>.15)]
    limits=np.linalg.norm(xy[e[:,0]]-xy[e[:,1]],axis=1)*MAX_EDGE_SLOPE
    original=z.copy()
    for iteration in range(ITERATIONS):
        delta=z[e[:,1]]-z[e[:,0]];correction=(delta-np.clip(delta,-limits,limits))*.5
        moves=np.bincount(e[:,0],weights=correction,minlength=len(z))-np.bincount(e[:,1],weights=correction,minlength=len(z))
        degree=np.bincount(e.ravel(),minlength=len(z));z+=moves/np.maximum(degree,1)*1.7
        if np.max(abs(correction),initial=0)<.00005:break
    fixed=z[inverse];n=0
    for o,old in zip(objects,arrays):
        old[:,2]=fixed[n:n+len(old)];n+=len(old);set_world(o,old)
    report[area]={'iterations':iteration+1,'max_height_correction_m':float(abs(z-original).max()),'edge_slope_target_deg':17}
# Rebuild the parallel city stair as solid blocks with a landing at the ramp top.
for o in list(col('Verdélia','Structures').objects):
    if o.name.startswith('V05_Viridian_south_stair'):bpy.data.objects.remove(o,do_unlink=True)
mat=bpy.data.materials['V05 stairs']
for i in range(22):
    top=8.085+(i+1)*(4.235/22)
    o=box('V05_Viridian_south_stair',(-130.5,62+(i+.5)*16/22,(top+7.9)/2),(3.5,16/22+.01,top-7.9),col('Verdélia','Structures'),mat);uv(o,8)
# Final vegetation seating near shore bands, including the route's separate tree collections.
for area in ('Route1','Verdélia'):
    vs=[];fs=[]
    for o in col(area,'Terrain').objects:
        if o.type!='MESH':continue
        n=len(vs);vs.extend(world_vertices(o).tolist());fs.extend(tuple(n+i for i in p.vertices) for p in o.data.polygons)
    tree=BVHTree.FromPolygons(vs,fs)
    for o in bpy.data.collections[area+'_Reference'].all_objects:
        if not o.instance_collection or not any(c.name.endswith(' / '+k) for c in o.users_collection for k in ('Trees','Understory','Lake_banks','Pond_planting','Flower_groups','Grass_chunks')):continue
        x,y,z=o.location
        near=math.hypot((x+300)/16,(y-103)/11)<1.6 if area=='Verdélia' else (math.hypot((x+175)/8,(y-16.83)/13.9)<1.8 or math.hypot((x+83)/23,(y-22.04)/18.53)<1.6)
        if near:
            hit=tree.ray_cast(Vector((x,y,150)),Vector((0,0,-1)),200)[0]
            if hit:o.location.z=hit.z-.08
save(STEP,report)
