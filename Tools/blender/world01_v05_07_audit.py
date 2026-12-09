"""Read-only geometry checks for scene contracts, slopes, image nodes and entry clearance."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
from mathutils.bvhtree import BVHTree
SOURCE=json.loads((REVIEW/'inventory_v04.json').read_text())
report={'missing_collections':[],'changed_instance_scales':[],'non_image_materials':[], 'water_z_differences':[], 'buildings':[], 'main_path_slopes':{}}
for area in ('Aurora','Route1','Verdélia'):
    root=bpy.data.collections[area+'_Reference']
    for name in SOURCE[area+'_Reference']['collections']:
        if name not in bpy.data.collections:report['missing_collections'].append(name)
    for item in SOURCE[area+'_Reference']['objects']:
        o=bpy.data.objects.get(item['name'])
        if o and item['asset'] and max(abs(a-b) for a,b in zip(o.scale,item['scale']))>1e-5:report['changed_instance_scales'].append(o.name)
    for o in col(area,'Water').objects:
        if o.type!='MESH':continue
        old=next((v for v in SOURCE[area+'_Reference']['objects'] if v['name']==o.name),None)
        if old:
            z=world_vertices(o)[:,2]
            if max(abs(z.min()-old['bounds'][0][2]),abs(z.max()-old['bounds'][1][2]))>.002:report['water_z_differences'].append(o.name)
    slopes=[]
    for o in list(col(area,'Paths').objects)+list(col(area,'Terrain').objects):
        if o.type!='MESH':continue
        mask=o.data.color_attributes.get('RoutePath')
        if not mask:continue
        a=world_vertices(o)
        for p in o.data.polygons:
            if len(p.vertices)<3:continue
            if mask.domain!='POINT' or min(mask.data[i].color[0] for i in p.vertices)<.8:continue
            q=a[list(p.vertices)];n=np.cross(q[1]-q[0],q[2]-q[0]);length=np.linalg.norm(n)
            if length>1e-7:slopes.append(math.degrees(math.acos(min(1,abs(n[2])/length))))
    report['main_path_slopes'][area]={'max_degrees':max(slopes,default=0),'faces_above_30':sum(v>30 for v in slopes)}
    for o in root.all_objects:
        if not o.instance_collection or 'roof' in o.instance_collection.name:continue
        sources=[q for q in o.instance_collection.objects if q.type=='MESH' and q.name.startswith('V05_') and 'walls' in q.name]
        if not sources:continue
        source=sources[0];a=np.array([o.matrix_world@v.co for v in source.data.vertices])
        tree=BVHTree.FromPolygons(a.tolist(),[tuple(p.vertices) for p in source.data.polygons])
        x=o.location.x;y=a[:,1].min();floor=o.location.z+.125
        blocked=[]
        for dx in (-.79,0,.79):
            for h in (.05,1.2,2.39):
                hit=tree.ray_cast(Vector((x+dx,y-1,floor+h)),Vector((0,1,0)),1.7)[0]
                if hit:blocked.append([dx,h])
        report['buildings'].append({'name':o.name,'blocked_door_samples':blocked,'floor_z':floor})
used=set()
for area in ('Aurora','Route1','Verdélia'):
    for o in bpy.data.collections[area+'_Reference'].all_objects:
        objects=[o]+(list(o.instance_collection.all_objects) if o.instance_collection else [])
        for q in objects:
            if q.type=='MESH':used.update(m for m in q.data.materials if m)
for m in used:
    p=next((n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None) if m.use_nodes else None
    if not p or not p.inputs['Base Color'].is_linked or p.inputs['Base Color'].links[0].from_node.type!='TEX_IMAGE':report['non_image_materials'].append(m.name)
report['used_material_count']=len(used)
(REVIEW/'audit.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report,indent=2),flush=True)
