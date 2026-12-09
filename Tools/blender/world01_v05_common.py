"""Shared metric authoring helpers; no source-scene mutations on import."""
import bpy, bmesh, math, json
import numpy as np
from pathlib import Path
from mathutils import Vector
ROOT=Path('C:/games/TamerOnline')
OUT=ROOT/'Art/blender/mapa_regional_v01/world01_v05'
REVIEW=ROOT/'Saved/World01Review'
BLEND=OUT/'TamerOnline_World01_v05.blend'
SHIFT=-109.0
RATIO=150.0/259.0

def col(area, category):
    name=area+'_Reference / '+category
    c=bpy.data.collections.get(name)
    if c is None:
        c=bpy.data.collections.new(name); bpy.data.collections[area+'_Reference'].children.link(c)
    return c

def save(step, data):
    """Persist each completed step, plus its measured review metadata."""
    assert Path(bpy.data.filepath).resolve()==BLEND.resolve(), 'Only the v05 copy may be saved'
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.scene['v05_'+step]=True
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND))
    (REVIEW/(step+'.json')).write_text(json.dumps(data,indent=2))
    print('SAVED',step,flush=True)

def start(step):
    assert not bpy.context.scene.get('v05_'+step), 'Step already applied; rebuild from the source copy'

def world_vertices(o):
    a=np.empty(len(o.data.vertices)*3,dtype=np.float32)
    o.data.vertices.foreach_get('co',a)
    m=np.array(o.matrix_world)
    return a.reshape(-1,3)@m[:3,:3].T+m[:3,3]

def set_world(o,a):
    if o.data.users>1:o.data=o.data.copy()
    m=np.array(o.matrix_world.inverted())
    local=a@m[:3,:3].T+m[:3,3]
    o.data.vertices.foreach_set('co',local.astype(np.float32).ravel()); o.data.update()

def mesh(name,vs,fs,c,mat=None):
    d=bpy.data.meshes.new(name);d.from_pydata(vs,[],fs);d.update()
    o=bpy.data.objects.new(name,d);c.objects.link(o)
    if mat:d.materials.append(mat)
    bm=bmesh.new();bm.from_mesh(d);bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(d);bm.free()
    return o

def box(name, center, dims, c, mat=None):
    x,y,z=center; a,b,h=[v/2 for v in dims]
    vs=[(x+u*a,y+v*b,z+w*h) for u,v,w in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
    return mesh(name,vs,[(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],c,mat)

def uv(o,period=8):
    """Bake world-size dominant-axis UVs into the mesh for FBX portability."""
    layer=o.data.uv_layers.get('V05_UV') or o.data.uv_layers.new(name='V05_UV')
    o.data.uv_layers.active=layer
    a=world_vertices(o)
    for p in o.data.polygons:
        axis=max(range(3),key=lambda i:abs(p.normal[i])); axes=[i for i in range(3) if i!=axis]
        for li in p.loop_indices:
            q=a[o.data.loops[li].vertex_index];layer.data[li].uv=(q[axes[0]]/period,q[axes[1]]/period)

def simple_mat(name,color):
    m=bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color=(*color,1);m.use_nodes=True
    p=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    p.inputs['Base Color'].default_value=(*color,1);p.inputs['Roughness'].default_value=.82
    return m

def smooth(a):
    a=np.clip(a,0,1);return a*a*(3-2*a)
