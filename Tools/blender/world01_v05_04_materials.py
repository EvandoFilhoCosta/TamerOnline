"""Bake deterministic tileable colour variation to images and connect FBX-safe albedo."""
import sys
sys.path.insert(0,'C:/games/TamerOnline/Tools/blender')
from world01_v05_common import *
STEP='04_materials';start(STEP)
SIZE=1024
PALETTE={'grass':(.29,.37,.16),'dirt':(.57,.49,.35),'sand':(.72,.65,.48),
         'stone':(.49,.50,.46),'stairs':(.43,.45,.46),'wood':(.35,.26,.16)}
TEX=OUT/'textures';TEX.mkdir(exist_ok=True)

def image_material(key,color):
    """A periodic multi-scale field, rasterized to a packed 1024-square PNG."""
    y,x=np.mgrid[0:SIZE,0:SIZE]/SIZE
    variation=.035*np.sin(2*math.pi*x)*np.cos(4*math.pi*y)+.018*np.sin(18*math.pi*x+8*math.pi*y)
    variation+=.009*np.sin(114*math.pi*x)*np.sin(122*math.pi*y)
    if key in ('stone','stairs'):
        row=np.floor(y*16); mortar=((y*16)%1<.045)|(((x*16+row*.5)%1)<.045)
        variation-=mortar*.12
    if key=='wood':variation+=.025*np.sin(2*math.pi*(x*40+.15*np.sin(y*math.tau)))
    pixels=np.ones((SIZE,SIZE,4),np.float32);pixels[:,:,:3]=np.clip(np.array(color)+variation[:,:,None],0,1)
    im=bpy.data.images.new('V05_'+key,width=SIZE,height=SIZE)
    im.pixels.foreach_set(pixels.ravel());im.filepath_raw=str(TEX/(key+'.png'));im.file_format='PNG';im.save();im.pack()
    m=simple_mat('V05 '+key,color);m.use_fake_user=True;n=m.node_tree.nodes;p=next(n for n in n if n.type=='BSDF_PRINCIPLED')
    tex=n.new('ShaderNodeTexImage');tex.image=im;m.node_tree.links.new(tex.outputs['Color'],p.inputs['Base Color'])
    n.active=tex
    return m

M={k:image_material(k,v) for k,v in PALETTE.items()}
changed=0
for area in ('Aurora','Route1','Verdélia'):
    for c in bpy.data.collections[area+'_Reference'].children:
        category=c.name.split(' / ')[-1]
        if category not in ('Terrain','Paths','Structures','Rocks'):continue
        for o in c.objects:
            if o.type!='MESH':continue
            name=o.name.lower(); key=None
            if category=='Terrain':key='grass'
            elif category=='Paths':key='dirt' if area=='Route1' or any(s in name for s in ('dirt','trail','woodland')) else 'stone'
            elif 'stair' in name or 'step' in name:key='stairs'
            elif 'retaining' in name:key='stone'
            if key:
                o.data.materials.clear();o.data.materials.append(M[key]);uv(o,32 if key=='grass' else 8)
                if category=='Terrain':
                    o.data.materials.append(M['sand']); a=world_vertices(o)
                    for p in o.data.polygons:
                        q=a[list(p.vertices)].mean(axis=0)
                        if area=='Aurora':
                            x=q[0]+139.5;y=q[1]+144
                            u=(x+48)*.916-(y+36)*.4;v=-(x+48)*.4-(y+36)*.916
                            if abs(u)<19 and -6<v<34:p.material_index=1
                changed+=1
# For all other used materials, make the existing image feed Base Color directly.
# Flat colours become tiny shared regions of the 1024 image rather than procedural-only FBX materials.
converted=0
for m in list(bpy.data.materials):
    if not m.use_nodes:continue
    nodes=m.node_tree.nodes;p=next((n for n in nodes if n.type=='BSDF_PRINCIPLED'),None)
    if not p:continue
    images=[n for n in nodes if n.type=='TEX_IMAGE' and n.image]
    if images:
        tex=next((n for n in images if not any(w in n.image.name.lower() for w in ('normal','orm','rough','metal'))),images[0])
        m.node_tree.links.new(tex.outputs['Color'],p.inputs['Base Color']);nodes.active=tex
    else:
        color=tuple(p.inputs['Base Color'].default_value[:3])
        # Reuse one baked swatch for each rounded colour.
        key='swatch_'+'_'.join(str(round(v*255)) for v in color)
        mat=bpy.data.materials.get('V05 '+key) or image_material(key,color)
        source=next(n for n in mat.node_tree.nodes if n.type=='TEX_IMAGE')
        tex=nodes.new('ShaderNodeTexImage');tex.image=source.image
        m.node_tree.links.new(tex.outputs['Color'],p.inputs['Base Color']);nodes.active=tex;converted+=1
save(STEP,{'ground_meshes_retextured':changed,'flat_materials_rasterized':converted,
           'texture_resolution':SIZE,'grass_world_period_m':32,'path_world_period_m':8,
           'stairs_separate_material':True})
