"""Read-only inventory of source geometry, placements and export collection contracts."""
import bpy, json
from pathlib import Path
from mathutils import Vector
OUT = Path('C:/games/TamerOnline/Saved/World01Review')
def bounds(o):
    pts = [o.matrix_world @ Vector(v) for v in o.bound_box]
    return [[round(f(p[i] for p in pts),3) for i in range(3)] for f in (min,max)]
data = {}
for name in ('Pallet_Reference','Route1_Reference','Viridian_Reference'):
    root=bpy.data.collections[name]
    data[name]={'collections':[c.name for c in root.children], 'objects':[
        {'name':o.name,'type':o.type,'loc':list(o.location),'scale':list(o.scale),'bounds':bounds(o),
         'asset':o.instance_collection.name if o.instance_collection else None,
         'materials':[m.name for m in o.data.materials if m] if o.type=='MESH' else []}
        for o in root.all_objects if o.type=='MESH' or (o.instance_collection and any(k in o.instance_collection.name for k in ('house','center','mart','bridge','boat'))) ]}
data['assets']={c.name:[{'name':o.name,'bounds':bounds(o)} for o in c.objects if o.type=='MESH'] for c in bpy.data.collections if c.name.startswith('ASSET_') and any(k in c.name for k in ('house','center','mart'))}
OUT.mkdir(exist_ok=True,parents=True)
(OUT/'inventory_v04.json').write_text(json.dumps(data,indent=2))
print('INVENTORY COMPLETE',flush=True)
