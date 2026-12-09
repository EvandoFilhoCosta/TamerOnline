"""Add two route terraces and a four-metre city plateau with broad ramp approaches."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='02_relief';start(STEP)

def rise(area,x,y):
    if area=='Verdélia':return 4*smooth((y-62)/16)
    # Flat ledge cores, with 12 m approaches: max added slope 20.6 degrees.
    return 3*(smooth((y+65)/12)*(1-smooth((y+35)/12)))+3.5*(smooth((y+8)/14)*(1-smooth((y-19)/14)))

for area in ('Route1','Verdélia'):
    for o in bpy.data.collections[area+'_Reference'].all_objects:
        if o.parent or any(c.name.endswith(' / Water') for c in o.users_collection):continue
        deform=o.type=='MESH' and any(c.name.endswith(' / '+k) for c in o.users_collection for k in ('Terrain','Paths'))
        if deform:
            a=world_vertices(o);a[:,2]+=rise(area,a[:,0],a[:,1]);set_world(o,a)
        else:
            p=o.matrix_world.translation
            if o.type=='MESH':p=world_vertices(o).mean(axis=0)
            o.location.z+=float(rise(area,p[0],p[1]))
stone=simple_mat('V05 cliff stone',(.39,.40,.36))
# Articulated retaining faces mark the ends of the route ledges, away from the main trail.
for y,z in [(-46,9.1),(12,11.1)]:
    for x in (-193,-185,-177):
        box('V05_route_terrace_retaining', (x,y,z-1.5),(7.8,.6,3),col('Route1','Rocks'),stone)
# Lab already sits at 10 m on a 6.35 m forecourt. Retain its stairs and add side retaining walls.
for x in (-151,-122):box('V05_lab_retaining',(x,-120,8.1),(.5,19,3.8),col('Aurora','Structures'),stone)
save(STEP,{'route_ledge_rises_m':[3,3.5],'route_ramp_runs_m':[12,14],
           'city_rise_m':4,'city_ramp_run_m':16,'main_path_width_m':6,
           'lab_terrace_z_m':10,'lab_forecourt_z_m':6.35})
