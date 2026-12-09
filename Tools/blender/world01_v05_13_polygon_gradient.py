"""Remove the last steep painted-path triangle without changing the broader landform."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='13_polygon_gradient';start(STEP)
objects=[o for o in col('Route1','Terrain').objects if o.type=='MESH']
arrays=[];faces=[];offset=0
for o in objects:
    a=world_vertices(o);arrays.append(a);mask=o.data.color_attributes.get('RoutePath')
    if mask:
        for p in o.data.polygons:
            if min(mask.data[i].color[0] for i in p.vertices)>.75:
                for j in range(1,len(p.vertices)-1):faces.append((offset+p.vertices[0],offset+p.vertices[j],offset+p.vertices[j+1]))
    offset+=len(a)
a=np.concatenate(arrays);xy,inv=np.unique(np.round(a[:,:2],4),axis=0,return_inverse=True)
z=np.bincount(inv,weights=a[:,2])/np.bincount(inv);tri=inv[np.array(faces)]
for iteration in range(250):
    q=np.dstack((xy[tri],z[tri]));normal=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]);slope=np.linalg.norm(normal[:,:2],axis=1)/np.maximum(abs(normal[:,2]),1e-12)
    bad=slope>math.tan(math.radians(27))
    if not bad.any():break
    ids=tri[bad];old=z[ids];mean=old.mean(axis=1)[:,None]
    target=mean+(old-mean)*(math.tan(math.radians(25))/slope[bad,None])
    moves=np.bincount(ids.ravel(),weights=(target-old).ravel(),minlength=len(z));counts=np.bincount(ids.ravel(),minlength=len(z));z+=moves/np.maximum(counts,1)
n=0
for o,a in zip(objects,arrays):a[:,2]=z[inv[n:n+len(a)]];n+=len(a);set_world(o,a)
save(STEP,{'iterations':iteration,'final_painted_path_max_degrees':float(np.degrees(np.arctan(slope)).max())})

