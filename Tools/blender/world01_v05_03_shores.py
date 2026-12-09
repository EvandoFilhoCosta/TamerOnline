"""Lower lake beds and make continuous six-metre shore bands; never move water in Z."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='03_shores';start(STEP)
LAKES={'Aurora':[(-90.5,-140,5.4,6.5,6.45)],
       'Route1':[(-175,-88+(93+88)*RATIO,8,24*RATIO,6.35),(-83,-88+(102+88)*RATIO,23,32*RATIO,7.05)],
       'Verdélia':[(-300,103,16,11,8.6)]}
for area,lakes in LAKES.items():
    for o in col(area,'Terrain').objects:
        if o.type!='MESH':continue
        a=world_vertices(o)
        for x,y,rx,ry,water in lakes:
            r=np.sqrt(((a[:,0]-x)/rx)**2+((a[:,1]-y)/ry)**2)
            distance=(r-1)*min(rx,ry)
            # At 3 m inland blend to terrain, at 3 m offshore reach -1.5 m.
            t=np.clip((distance+3)/6,0,1)
            bed=water-1.5
            target=bed+(a[:,2]-bed)*t
            a[:,2]=np.where(distance<3,np.minimum(a[:,2],target),a[:,2])
        set_world(o,a)
# The existing outlet is a falling stream, not a flat lake. Keep its authored surface.
# Lower its bed on either bank, using closest sampled surface vertices as the level datum.
stream=bpy.data.objects.get('R1_lake_outlet_stream')
if stream:
    from mathutils import kdtree
    points=world_vertices(stream);kd=kdtree.KDTree(len(points))
    for i,p in enumerate(points):kd.insert((p[0],p[1],0),i)
    kd.balance()
    for o in col('Route1','Terrain').objects:
        if o.type!='MESH':continue
        a=world_vertices(o)
        for p in a:
            _,i,d=kd.find((p[0],p[1],0))
            if d<6:
                target=points[i,2]-1.5+(p[2]-points[i,2]+1.5)*min(d/6,1)
                p[2]=min(p[2],target)
        set_world(o,a)
save(STEP,{'shore_band_m':6,'underwater_depth_m':1.5,'lakes':LAKES,
           'water_z_unchanged':True,'outlet_note':'Source stream is sloped; original surface preserved.'})
